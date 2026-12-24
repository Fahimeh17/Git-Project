#include "service/CommitService.h"

#include <chrono>
#include "core/VcsException.h"

CommitService::CommitService(IRepositoryStorage &storage, RepositoryService &repository, WorkspaceService &workspace, const IHasher &hasher)
    : hasher(hasher), storage(storage), repository(repository), workspace(workspace) {}

std::string CommitService::commit(const std::string &message)
{
    repository.open();
    StagingArea staging;
    storage.loadStaging(staging);
    Config config = storage.loadConfig();
    std::string branchName = repository.currentBranch();

    if (message.empty())
        throw VcsException("Commit message cannot be empty");
    if (staging.isEmpty())
        throw VcsException("Nothing to commit");
    if (!config.isRegistered())
        throw VcsException("Run git register first");
    if (branchName.empty())
        throw VcsException("Cannot commit in detached HEAD");
    if (storage.hasMergeState())
        throw VcsException("Merge in progress, resolve the conflicts first");

    return createCommit(message);
}

std::string CommitService::createCommit(const std::string &message)
{
    Repository &repo = repository.open();
    StagingArea staging;
    storage.loadStaging(staging);
    Config config = storage.loadConfig();
    std::string branchName = repository.currentBranch();

    std::string parentId = repository.headCommitId();
    const Commit *parent = repo.findCommit(parentId);

    Commit *commit = new Commit();
    if (parent != nullptr)
        commit->setFiles(parent->getFiles());
    commit->setParentHash(parentId);
    commit->setAuthorName(config.getUserName());
    commit->setAuthorEmail(config.getUserEmail());
    commit->setMessage(message);
    commit->setTimestamp(std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::system_clock::now().time_since_epoch())
                            .count());

    MyArrayList<std::string> paths = staging.paths();
    for (int i = 0; i < paths.size(); i++)
    {
        StagedEntry *entry = staging.find(paths.get(i));
        if (entry->getType() == ChangeType::Deleted)
            commit->getFiles().remove(entry->getPath());
        else
            commit->getFiles().insert(entry->getPath(), TrackedFile(entry->getPath(), entry->getHash(), ""));
    }
    commit->setId(hasher.hashCommit(*commit));
    repo.addCommit(commit);

    for (int i = 0; i < paths.size(); i++)
    {
        StagedEntry *entry = staging.find(paths.get(i));
        if (entry->getType() == ChangeType::Deleted)
            continue;
        commit->getFiles().find(entry->getPath())->setSourceCommitId(commit->getId());
        storage.saveCommitFile(commit->getId(), entry->getPath(), storage.readStagedFile(entry->getPath()));
    }
    storage.saveCommit(*commit);

    BranchTree::Node *node = repo.getBranches().find(branchName);
    Branch branch;
    branch.setName(branchName);
    branch.setParentName(node->parent == nullptr ? "" : node->parent->name);
    branch.setForkCommitId(node->forkCommitId);
    branch.setHeadCommitId(commit->getId());
    storage.saveBranch(branch);

    repo.getRefs().setHead(branchName, commit->getId());
    node->commits.addLast(commit->getId());
    storage.clearStaging();

    return "[" + branchName + " " + commit->getId().substr(0, 7) + "] " + message;
}

std::string CommitService::revert(const std::string &id)
{
    Repository &repo = repository.open();
    Commit *commit = repository.resolveCommit(id);
    if (commit == nullptr)
        throw VcsException("Commit not found: " + id);
    workspace.requireClean();
    if (repository.currentBranch().empty())
        throw VcsException("Cannot revert in detached HEAD");
    if (!storage.loadConfig().isRegistered())
        throw VcsException("Run git register first");

    std::string headId = repository.headCommitId();
    std::string current = headId;
    while (!current.empty() && current != commit->getId())
        current = repo.requireCommit(current)->getParentHash();
    if (current.empty())
        throw VcsException("Commit is not in the history of this branch");

    const Commit *head = repo.findCommit(headId);
    const Commit *parent = repo.findCommit(commit->getParentHash());

    MyArrayList<std::string> paths = commit->getFiles().keys();
    if (parent != nullptr)
    {
        MyArrayList<std::string> old = parent->getFiles().keys();
        for (int i = 0; i < old.size(); i++)
            if (commit->getFiles().find(old.get(i)) == nullptr)
                paths.add(old.get(i));
    }

    MyArrayList<std::string> changed;
    for (int i = 0; i < paths.size(); i++)
    {
        TrackedFile *after = commit->getFiles().find(paths.get(i));
        TrackedFile *before = parent == nullptr ? nullptr : parent->getFiles().find(paths.get(i));
        TrackedFile *now = head->getFiles().find(paths.get(i));
        std::string afterHash = after == nullptr ? "" : after->getHash();
        std::string beforeHash = before == nullptr ? "" : before->getHash();
        std::string nowHash = now == nullptr ? "" : now->getHash();

        if (afterHash == beforeHash)
            continue;
        if (nowHash != afterHash)
            throw VcsException("Cannot revert, file changed in later commits: " + paths.get(i));
        changed.add(paths.get(i));
    }
    if (changed.isEmpty())
        throw VcsException("Nothing to revert");

    StagingArea staging;
    storage.loadStaging(staging);
    for (int i = 0; i < changed.size(); i++)
    {
        TrackedFile *before = parent == nullptr ? nullptr : parent->getFiles().find(changed.get(i));
        if (before == nullptr)
            workspace.applyVersion(changed.get(i), nullptr, head, staging);
    }
    for (int i = 0; i < changed.size(); i++)
    {
        TrackedFile *before = parent == nullptr ? nullptr : parent->getFiles().find(changed.get(i));
        if (before != nullptr)
            workspace.applyVersion(changed.get(i), before, head, staging);
    }
    storage.saveStaging(staging);

    return createCommit("Revert \"" + commit->getMessage() + "\"");
}
