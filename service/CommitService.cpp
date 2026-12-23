#include "service/CommitService.h"

#include <chrono>
#include "algorithms/Hasher.h"
#include "core/VcsException.h"

CommitService::CommitService(IRepositoryStorage &storage, RepositoryService &repository)
    : storage(storage), repository(repository) {}

std::string CommitService::commit(const std::string &message)
{
    Repository &repo = repository.open();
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
