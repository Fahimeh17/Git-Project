#include "service/BranchService.h"

#include <cctype>
#include "core/VcsException.h"
#include "service/TextLines.h"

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

    MyArrayList<std::string> names = repo.getBranches().names();
    for (int i = 0; i < names.size(); i++)
        if (lower(names.get(i)) == lower(name))
            throw VcsException("Branch already exists: " + names.get(i));

    Branch branch;
    branch.setName(name);
    branch.setParentName(current);
    branch.setForkCommitId(head);
    branch.setHeadCommitId(head);
    storage.saveBranch(branch);

    repo.getBranches().addBranch(name, current, head);
    repo.indexBranch(name);
    repo.getRefs().setHead(name, head);
}

std::string BranchService::label(const BranchTree::Node *node, const std::string &current) const
{
    std::string text = node->name;
    if (node->name == current)
        text += " *";
    std::string fork = storage.loadBranch(node->name).getForkCommitId();
    if (!fork.empty())
        text += "  (from " + fork.substr(0, 7) + ")";
    return text;
}

void BranchService::drawChildren(const BranchTree::Node *node, const std::string &prefix,
                                 const std::string &current, MyArrayList<std::string> &lines) const
{
    for (const BranchTree::Node *child = node->firstChild; child != nullptr; child = child->nextSibling)
    {
        bool last = child->nextSibling == nullptr;
        lines.add(prefix + (last ? "`-- " : "|-- ") + label(child, current));
        drawChildren(child, prefix + (last ? "    " : "|   "), current, lines);
    }
}

std::string BranchService::list()
{
    Repository &repo = repository.open();
    if (repo.allCommits().isEmpty())
        throw VcsException("No commits yet");

    std::string current = repository.currentBranch();
    const BranchTree::Node *root = repo.getBranches().getRoot();
    MyArrayList<std::string> lines;
    lines.add(label(root, current));
    drawChildren(root, "", current, lines);
    return joinLines(lines);
}

std::string BranchService::checkout(const std::string &target)
{
    Repository &repo = repository.open();
    const Commit *from = repo.findCommit(repository.headCommitId());
    if (repo.allCommits().isEmpty())
        throw VcsException("No commits yet");

    workspace.requireClean();

    const Commit *to = nullptr;
    std::string head;
    std::string result;
    if (repo.getBranches().find(target) != nullptr)
    {
        to = repo.findCommit(repo.getRefs().headOf(target));
        if (to == nullptr)
            throw VcsException("Branch has no commits yet: " + target);
        head = "ref: " + target;
        result = "Switched to branch '" + target + "'";
    }
    else
    {
        to = repository.resolveCommit(target);
        if (to == nullptr)
            throw VcsException("No branch or commit named: " + target);
        head = to->getId();
        result = "HEAD detached at " + to->getId();
    }

    workspace.switchFiles(storage, from, to);
    storage.writeHead(head);
    return result;
}
