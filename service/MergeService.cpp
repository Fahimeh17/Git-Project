#include "service/MergeService.h"

#include "core/VcsException.h"
#include "service/TextLines.h"
#include "datastructures/MyHashMap.h"

MergeService::MergeService(IRepositoryStorage &storage, RepositoryService &repository,
                           WorkspaceService &workspace, CommitService &commits, const IDiffEngine &diff)
    : diff(diff), storage(storage), repository(repository), workspace(workspace), commits(commits) {}

std::string MergeService::findBase(const std::string &targetId, const std::string &sourceId)
{
    Repository &repo = repository.open();
    MyHashMap<bool> visited;
    for (std::string id = targetId; !id.empty(); id = repo.requireCommit(id)->getParentHash())
        visited.put(id, true);
    for (std::string id = sourceId; !id.empty(); id = repo.requireCommit(id)->getParentHash())
        if (visited.containsKey(id))
            return id;
    return "";
}

std::string MergeService::hashOf(const Commit *commit, const std::string &path) const
{
    if (commit == nullptr)
        return "";
    TrackedFile *file = commit->getFiles().find(path);
    return file == nullptr ? "" : file->getHash();
}

std::string MergeService::contentOf(const Commit *commit, const std::string &path) const
{
    if (commit == nullptr)
        return "";
    TrackedFile *file = commit->getFiles().find(path);
    return file == nullptr ? "" : storage.readCommitFile(file->getSourceCommitId(), path);
}

std::string MergeService::finish(const std::string &sourceBranch)
{
    return commits.createCommit("Merge branch '" + sourceBranch + "' into '" + repository.currentBranch() + "'");
}

std::string MergeService::merge(const std::string &sourceBranch)
{
    Repository &repo = repository.open();
    workspace.requireClean();
    if (repository.currentBranch().empty())
        throw VcsException("Cannot merge in detached HEAD");
    if (repo.getBranches().find(sourceBranch) == nullptr)
        throw VcsException("Branch not found: " + sourceBranch);
    if (sourceBranch == repository.currentBranch())
        throw VcsException("Cannot merge a branch into itself");
    if (!storage.loadConfig().isRegistered())
        throw VcsException("Run git register first");

    std::string targetId = repository.headCommitId();
    std::string sourceId = repo.getRefs().headOf(sourceBranch);
    std::string baseId = findBase(targetId, sourceId);

    MyArrayList<std::string> lines;
    if (baseId == sourceId)
    {
        lines.add("Already up to date");
        return joinLines(lines);
    }

    const Commit *target = repo.findCommit(targetId);
    const Commit *source = repo.findCommit(sourceId);
    const Commit *base = repo.findCommit(baseId);

    MyArrayList<std::string> paths = source->getFiles().keys();
    if (base != nullptr)
    {
        MyArrayList<std::string> old = base->getFiles().keys();
        for (int i = 0; i < old.size(); i++)
            if (source->getFiles().find(old.get(i)) == nullptr)
                paths.add(old.get(i));
    }

    MergeState state;
    state.setSourceBranch(sourceBranch);
    state.setBaseCommitId(baseId);
    state.setSourceCommitId(sourceId);
    MyArrayList<std::string> apply;

    for (int i = 0; i < paths.size(); i++)
    {
        const std::string &path = paths.get(i);
        std::string baseHash = hashOf(base, path);
        std::string sourceHash = hashOf(source, path);
        std::string targetHash = hashOf(target, path);

        if (sourceHash == baseHash || targetHash == sourceHash)
            continue;
        if (targetHash == baseHash)
            apply.add(path);
        else
            state.addConflict(path);
    }

    if (state.hasConflicts())
        storage.saveMergeState(state);

    StagingArea staging;
    storage.loadStaging(staging);
    for (int i = 0; i < apply.size(); i++)
        if (source->getFiles().find(apply.get(i)) == nullptr)
            workspace.applyVersion(apply.get(i), nullptr, target, staging);
    for (int i = 0; i < apply.size(); i++)
        if (source->getFiles().find(apply.get(i)) != nullptr)
            workspace.applyVersion(apply.get(i), source->getFiles().find(apply.get(i)), target, staging);
    storage.saveStaging(staging);

    for (int i = 0; i < state.conflictCount(); i++)
    {
        const std::string &path = state.conflictPath(i);
        storage.writeWorkingFile(path, diff.conflictText(contentOf(target, path), contentOf(source, path)));
        lines.add("CONFLICT: " + path);
    }

    if (!state.hasConflicts())
        lines.add(finish(sourceBranch));
    else
        lines.add("Merge stopped; resolve conflicts with \"git conflict resolve\"");
    return joinLines(lines);
}

std::string MergeService::resolve(const std::string &path, const std::string &choice)
{
    Repository &repo = repository.open();
    if (!storage.hasMergeState())
        throw VcsException("No merge in progress");
    if (choice != "ours" && choice != "theirs" && choice != "manual")
        throw VcsException("Use ours, theirs or manual");

    MergeState state = storage.loadMergeState();
    std::string target = workspace.normalize(path);
    int position = -1;
    for (int i = 0; i < state.conflictCount(); i++)
        if (state.conflictPath(i) == target)
            position = i;
    if (position < 0)
        throw VcsException("Not a conflicted file: " + path);

    const Commit *head = repo.findCommit(repository.headCommitId());
    StagingArea staging;
    storage.loadStaging(staging);

    if (choice == "manual")
    {
        if (storage.workingFileExists(target) &&
            diff.hasConflictMarkers(storage.readWorkingFile(target)))
            throw VcsException("The file still has conflict markers: " + path);
        workspace.stageCurrent(target, head, staging);
    }
    else
    {
        const Commit *chosen = choice == "ours" ? head : repo.findCommit(state.getSourceCommitId());
        workspace.applyVersion(target, chosen->getFiles().find(target), head, staging);
    }
    storage.saveStaging(staging);

    state.removeConflict(position);
    storage.saveMergeState(state);
    if (state.hasConflicts())
        return "Resolved " + target;

    std::string result = finish(state.getSourceBranch());
    storage.removeMergeState();
    return "Resolved " + target + "\n" + result;
}

void MergeService::abort()
{
    Repository &repo = repository.open();
    if (!storage.hasMergeState())
        throw VcsException("No merge in progress");

    MergeState state = storage.loadMergeState();
    const Commit *head = repo.findCommit(repository.headCommitId());
    StagingArea staging;
    storage.loadStaging(staging);

    MyArrayList<std::string> touched = staging.paths();
    for (int i = 0; i < state.conflictCount(); i++)
        touched.add(state.conflictPath(i));
    for (int i = 0; i < touched.size(); i++)
        if (head->getFiles().find(touched.get(i)) == nullptr)
            storage.removeWorkingFile(touched.get(i));

    MyArrayList<std::string> paths = head->getFiles().keys();
    for (int i = 0; i < paths.size(); i++)
    {
        TrackedFile *file = head->getFiles().find(paths.get(i));
        storage.writeWorkingFile(file->getPath(), storage.readCommitFile(file->getSourceCommitId(), file->getPath()));
    }

    storage.clearStaging();
    storage.removeMergeState();
}
