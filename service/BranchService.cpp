#include "service/BranchService.h"

#include <cctype>
#include "core/VcsException.h"

BranchService::BranchService(IRepositoryStorage &storage, RepositoryService &repository, WorkspaceService &workspace)
    : storage(storage), repository(repository), workspace(workspace) {}

std::string BranchService::lower(const std::string &text) const
{
    std::string result = text;
    for (char &c : result)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return result;
}

void BranchService::create(const std::string &name)
{
    Repository &repo = repository.open();
    for (char c : name)
    {
        bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
        bool digit = c >= '0' && c <= '9';
        if (!letter && !digit && c != '-' && c != '_')
            throw VcsException("Invalid branch name: " + name);
    }
    if (name.empty())
        throw VcsException("Branch name cannot be empty");

    std::string current = repository.currentBranch();
    if (current.empty())
        throw VcsException("Cannot create a branch in detached HEAD");
    std::string head = repository.headCommitId();
    if (head.empty())
        throw VcsException("No commits yet");

    MyArrayList<std::string> names = repo.branches.names();
    for (int i = 0; i < names.size(); i++)
        if (lower(names.get(i)) == lower(name))
            throw VcsException("Branch already exists: " + names.get(i));

    Branch branch;
    branch.name = name;
    branch.parentName = current;
    branch.forkCommitId = head;
    branch.headCommitId = head;
    storage.saveBranch(branch);

    repo.branches.addBranch(name, current, head);
    repo.refs.put(name, head);
}

MyArrayList<std::string> BranchService::list()
{
    Repository &repo = repository.open();
    if (repository.headCommitId().empty())
        throw VcsException("No commits yet");

    std::string current = repository.currentBranch();
    MyArrayList<std::string> names = repo.branches.names();
    for (int i = 0; i < names.size(); i++)
        names.set(i, (names.get(i) == current ? "* " : "  ") + names.get(i));
    return names;
}

std::string BranchService::checkout(const std::string &target)
{
    Repository &repo = repository.open();
    const Commit *from = repo.findCommit(repository.headCommitId());
    if (from == nullptr)
        throw VcsException("No commits yet");

    workspace.requireClean();

    const Commit *to = nullptr;
    std::string head;
    std::string result;
    if (repo.branches.find(target) != nullptr)
    {
        to = repo.findCommit(repo.refs.get(target));
        head = "ref: " + target;
        result = "Switched to branch '" + target + "'";
    }
    else
    {
        to = repository.resolveCommit(target);
        if (to == nullptr)
            throw VcsException("No branch or commit named: " + target);
        head = to->id;
        result = "HEAD detached at " + to->id;
    }

    switchFiles(from, to);
    storage.writeHead(head);
    return result;
}

void BranchService::switchFiles(const Commit *from, const Commit *to)
{
    MyArrayList<std::string> old = from->files.keys();
    for (int i = 0; i < old.size(); i++)
        storage.removeWorkingFile(old.get(i));

    MyArrayList<std::string> paths = to->files.keys();
    for (int i = 0; i < paths.size(); i++)
    {
        TrackedFile *file = to->files.find(paths.get(i));
        storage.writeWorkingFile(file->path, storage.readCommitFile(file->sourceCommitId, file->path));
    }
}
