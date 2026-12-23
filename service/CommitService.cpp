#include "service/CommitService.h"

#include <chrono>
#include "algorithms/Hasher.h"
#include "core/VcsException.h"

CommitService::CommitService(IRepositoryStorage &storage, RepositoryService &repository, WorkspaceService &workspace)
    : storage(storage), repository(repository), workspace(workspace) {}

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
        commit->files = parent->files;
    commit->parentHash = parentId;
    commit->authorName = config.userName;
    commit->authorEmail = config.userEmail;
    commit->message = message;
    commit->timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::system_clock::now().time_since_epoch())
                            .count();

    MyArrayList<std::string> paths = staging.paths();
    for (int i = 0; i < paths.size(); i++)
    {
        StagedEntry *entry = staging.find(paths.get(i));
        if (entry->type == ChangeType::Deleted)
            commit->files.remove(entry->path);
        else
            commit->files.insert(entry->path, TrackedFile(entry->path, entry->hash, ""));
    }
    commit->id = Hasher::hashCommit(*commit);
    repo.addCommit(commit);

    for (int i = 0; i < paths.size(); i++)
    {
        StagedEntry *entry = staging.find(paths.get(i));
        if (entry->type == ChangeType::Deleted)
            continue;
        commit->files.find(entry->path)->sourceCommitId = commit->id;
        storage.saveCommitFile(commit->id, entry->path, storage.readStagedFile(entry->path));
    }
    storage.saveCommit(*commit);

    BranchTree::Node *node = repo.branches.find(branchName);
    Branch branch;
    branch.name = branchName;
    branch.parentName = node->parent == nullptr ? "" : node->parent->name;
    branch.forkCommitId = node->forkCommitId;
    branch.headCommitId = commit->id;
    storage.saveBranch(branch);

    repo.refs.put(branchName, commit->id);
    node->commits.addLast(commit->id);
    storage.clearStaging();

    return "[" + branchName + " " + commit->id.substr(0, 7) + "] " + message;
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
    while (!current.empty() && current != commit->id)
        current = repo.findCommit(current)->parentHash;
    if (current.empty())
        throw VcsException("Commit is not in the history of this branch");

    const Commit *head = repo.findCommit(headId);
    const Commit *parent = repo.findCommit(commit->parentHash);

    MyArrayList<std::string> paths = commit->files.keys();
    if (parent != nullptr)
    {
        MyArrayList<std::string> old = parent->files.keys();
        for (int i = 0; i < old.size(); i++)
            if (commit->files.find(old.get(i)) == nullptr)
                paths.add(old.get(i));
    }

    MyArrayList<std::string> changed;
    for (int i = 0; i < paths.size(); i++)
    {
        TrackedFile *after = commit->files.find(paths.get(i));
        TrackedFile *before = parent == nullptr ? nullptr : parent->files.find(paths.get(i));
        TrackedFile *now = head->files.find(paths.get(i));
        std::string afterHash = after == nullptr ? "" : after->hash;
        std::string beforeHash = before == nullptr ? "" : before->hash;
        std::string nowHash = now == nullptr ? "" : now->hash;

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
        TrackedFile *before = parent == nullptr ? nullptr : parent->files.find(changed.get(i));
        if (before == nullptr)
            workspace.applyVersion(changed.get(i), nullptr, head, staging);
    }
    for (int i = 0; i < changed.size(); i++)
    {
        TrackedFile *before = parent == nullptr ? nullptr : parent->files.find(changed.get(i));
        if (before != nullptr)
            workspace.applyVersion(changed.get(i), before, head, staging);
    }
    storage.saveStaging(staging);

    return createCommit("Revert \"" + commit->message + "\"");
}
