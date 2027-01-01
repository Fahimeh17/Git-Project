#include "service/ResetService.h"

#include "core/VcsException.h"
#include "datastructures/AVLTree.h"

ResetService::ResetService(IRepositoryStorage &storage, RepositoryService &repository, WorkspaceService &workspace)
    : storage(storage), repository(repository), workspace(workspace) {}

void ResetService::requireMovable() const
{
    if (repository.currentBranch().empty())
        throw VcsException("Cannot reset in detached HEAD");
    if (storage.hasMergeState())
        throw VcsException("Merge in progress, resolve the conflicts first");
}

bool ResetService::isAncestor(const std::string &ancestor, const std::string &head)
{
    Repository &repo = repository.open();
    for (std::string id = head; !id.empty(); id = repo.requireCommit(id)->getParentHash())
        if (id == ancestor)
            return true;
    return false;
}

void ResetService::requireAfterChildForks(const std::string &targetId)
{
    Repository &repo = repository.open();
    std::string headId = repository.headCommitId();
    const BranchTree::Node *node = repo.getBranches().find(repository.currentBranch());

    for (const BranchTree::Node *child = node->firstChild; child != nullptr; child = child->nextSibling)
    {
        std::string fork = storage.loadBranch(child->name).getForkCommitId();
        if (isAncestor(fork, headId) && !isAncestor(fork, targetId))
            throw VcsException("Target is before the fork point of branch: " + child->name);
    }
}

std::string ResetService::checkReset(const std::string &id)
{
    repository.open();
    requireMovable();
    Commit *target = repository.resolveCommit(id);
    if (target == nullptr)
        throw VcsException("Commit not found: " + id);
    std::string targetId = target->getId();
    if (!isAncestor(targetId, repository.headCommitId()))
        throw VcsException("Commit is not in the history of this branch");
    requireAfterChildForks(targetId);
    return targetId;
}

std::string ResetService::checkUndo()
{
    repository.open();
    MyStack<std::string> stack = storage.loadUndoStack();
    if (stack.isEmpty())
        throw VcsException("Nothing to undo");
    requireMovable();

    std::string entry = stack.peek();
    std::size_t space = entry.find(' ');
    std::string branch = entry.substr(0, space);
    std::string previous = entry.substr(space + 1);

    if (branch != repository.currentBranch())
        throw VcsException("The last operation was on branch " + branch + ", checkout it first");
    if (previous.empty())
        throw VcsException("Cannot undo the first commit of the branch");
    requireAfterChildForks(previous);
    return previous;
}

void ResetService::stageDifference(const Commit *old, const Commit *target)
{
    StagingArea staging;
    storage.loadStaging(staging);

    AVLTree<bool> paths;
    MyArrayList<std::string> list = old->getFiles().keys();
    for (int i = 0; i < list.size(); i++)
        paths.insert(list.get(i), true);
    list = target->getFiles().keys();
    for (int i = 0; i < list.size(); i++)
        paths.insert(list.get(i), true);
    list = staging.paths();
    for (int i = 0; i < list.size(); i++)
        paths.insert(list.get(i), true);

    MyArrayList<std::string> all = paths.keys();
    for (int i = 0; i < all.size(); i++)
    {
        const std::string &path = all.get(i);
        StagedEntry *entry = staging.find(path);
        const TrackedFile *before = old->getFiles().find(path);
        const TrackedFile *after = target->getFiles().find(path);

        std::string hash;
        if (entry != nullptr)
            hash = entry->getType() == ChangeType::Deleted ? "" : entry->getHash();
        else if (before != nullptr)
            hash = before->getHash();

        std::string targetHash = after == nullptr ? "" : after->getHash();

        if (hash == targetHash)
        {
            storage.removeStagedFile(path);
            staging.remove(path);
        }
        else if (hash.empty())
        {
            storage.removeStagedFile(path);
            staging.put(StagedEntry(path, "", ChangeType::Deleted));
        }
        else
        {
            if (entry == nullptr)
                storage.saveStagedFile(path, storage.readCommitFile(before->getSourceCommitId(), path));
            staging.put(StagedEntry(path, hash, after == nullptr ? ChangeType::Added : ChangeType::Modified));
        }
    }
    storage.saveStaging(staging);
}

void ResetService::replaceFiles(const Commit *old, const Commit *target)
{
    StagingArea staging;
    storage.loadStaging(staging);
    MyArrayList<std::string> staged = staging.paths();
    for (int i = 0; i < staged.size(); i++)
        storage.removeWorkingFile(staged.get(i));

    workspace.switchFiles(storage, old, target);
    storage.clearStaging();
}

void ResetService::apply(const std::string &mode, const std::string &targetId)
{
    Repository &repo = repository.open();
    const Commit *old = repo.requireCommit(repository.headCommitId());
    const Commit *target = repo.requireCommit(targetId);

    if (mode == "--soft")
        stageDifference(old, target);
    else if (mode == "--mixed")
        storage.clearStaging();
    else
        replaceFiles(old, target);

    Branch branch = storage.loadBranch(repository.currentBranch());
    branch.setHeadCommitId(targetId);
    storage.saveBranch(branch);
    repository.reload();
}

std::string ResetService::reset(const std::string &mode, const std::string &id)
{
    if (mode != "--soft" && mode != "--mixed" && mode != "--hard")
        throw VcsException("Use --soft, --mixed or --hard");

    std::string targetId = checkReset(id);
    std::string branch = repository.currentBranch();
    std::string oldId = repository.headCommitId();
    apply(mode, targetId);
    if (oldId != targetId)
        repository.recordMove(branch, oldId);
    return "HEAD is now at " + targetId.substr(0, 7);
}

std::string ResetService::undo()
{
    std::string previous = checkUndo();
    apply("--hard", previous);

    MyStack<std::string> stack = storage.loadUndoStack();
    stack.pop();
    storage.saveUndoStack(stack);
    return "Undone, HEAD is now at " + previous.substr(0, 7);
}
