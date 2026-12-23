#include "service/MergeService.h"

#include "algorithms/DiffEngine.h"
#include "core/VcsException.h"
#include "service/TextLines.h"
#include "datastructures/MyHashMap.h"

MergeService::MergeService(IRepositoryStorage &storage, RepositoryService &repository,
                           WorkspaceService &workspace, CommitService &commits)
    : storage(storage), repository(repository), workspace(workspace), commits(commits) {}

std::string MergeService::findBase(const std::string &targetId, const std::string &sourceId)
{
    Repository &repo = repository.open();
    MyHashMap<bool> visited;
    for (std::string id = targetId; !id.empty(); id = repo.findCommit(id)->parentHash)
        visited.put(id, true);
    for (std::string id = sourceId; !id.empty(); id = repo.findCommit(id)->parentHash)
        if (visited.containsKey(id))
            return id;
    return "";
}

std::string MergeService::hashOf(const Commit *commit, const std::string &path) const
{
    if (commit == nullptr)
        return "";
    TrackedFile *file = commit->files.find(path);
    return file == nullptr ? "" : file->hash;
}

std::string MergeService::contentOf(const Commit *commit, const std::string &path) const
{
    if (commit == nullptr)
        return "";
    TrackedFile *file = commit->files.find(path);
    return file == nullptr ? "" : storage.readCommitFile(file->sourceCommitId, path);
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
    if (repo.branches.find(sourceBranch) == nullptr)
        throw VcsException("Branch not found: " + sourceBranch);
    if (sourceBranch == repository.currentBranch())
        throw VcsException("Cannot merge a branch into itself");
    if (!storage.loadConfig().isRegistered())
        throw VcsException("Run git register first");

    std::string targetId = repository.headCommitId();
    std::string sourceId = repo.refs.get(sourceBranch);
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

    MyArrayList<std::string> paths = source->files.keys();
    if (base != nullptr)
    {
        MyArrayList<std::string> old = base->files.keys();
        for (int i = 0; i < old.size(); i++)
            if (source->files.find(old.get(i)) == nullptr)
                paths.add(old.get(i));
    }

    MergeState state;
    state.sourceBranch = sourceBranch;
    state.baseCommitId = baseId;
    state.sourceCommitId = sourceId;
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
            state.conflicts.add(path);
    }

    if (!state.conflicts.isEmpty())
        storage.saveMergeState(state);

    StagingArea staging;
    storage.loadStaging(staging);
    for (int i = 0; i < apply.size(); i++)
        if (source->files.find(apply.get(i)) == nullptr)
            workspace.applyVersion(apply.get(i), nullptr, target, staging);
    for (int i = 0; i < apply.size(); i++)
        if (source->files.find(apply.get(i)) != nullptr)
            workspace.applyVersion(apply.get(i), source->files.find(apply.get(i)), target, staging);
    storage.saveStaging(staging);

    for (int i = 0; i < state.conflicts.size(); i++)
    {
        const std::string &path = state.conflicts.get(i);
        storage.writeWorkingFile(path, DiffEngine::conflictText(contentOf(target, path), contentOf(source, path)));
        lines.add("CONFLICT: " + path);
    }

    if (state.conflicts.isEmpty())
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
    for (int i = 0; i < state.conflicts.size(); i++)
        if (state.conflicts.get(i) == target)
            position = i;
    if (position < 0)
        throw VcsException("Not a conflicted file: " + path);

    const Commit *head = repo.findCommit(repository.headCommitId());
    StagingArea staging;
    storage.loadStaging(staging);

    if (choice == "manual")
    {
        if (storage.workingFileExists(target) &&
            DiffEngine::hasConflictMarkers(storage.readWorkingFile(target)))
            throw VcsException("The file still has conflict markers: " + path);
        workspace.stageCurrent(target, head, staging);
    }
    else
    {
        const Commit *chosen = choice == "ours" ? head : repo.findCommit(state.sourceCommitId);
        workspace.applyVersion(target, chosen->files.find(target), head, staging);
    }
    storage.saveStaging(staging);

    state.conflicts.removeAt(position);
    storage.saveMergeState(state);
    if (!state.conflicts.isEmpty())
        return "Resolved " + target;

    std::string result = finish(state.sourceBranch);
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
    for (int i = 0; i < state.conflicts.size(); i++)
        touched.add(state.conflicts.get(i));
    for (int i = 0; i < touched.size(); i++)
        if (head->files.find(touched.get(i)) == nullptr)
            storage.removeWorkingFile(touched.get(i));

    MyArrayList<std::string> paths = head->files.keys();
    for (int i = 0; i < paths.size(); i++)
    {
        TrackedFile *file = head->files.find(paths.get(i));
        storage.writeWorkingFile(file->path, storage.readCommitFile(file->sourceCommitId, file->path));
    }

    storage.clearStaging();
    storage.removeMergeState();
}
