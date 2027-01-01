#include "service/RepositoryService.h"

#include "core/VcsException.h"

RepositoryService::RepositoryService(IRepositoryStorage &storage) : storage(storage), loaded(false) {}

std::string RepositoryService::init()
{
    if (storage.exists())
        throw VcsException("Repository already exists");
    storage.createRepository();
    loaded = false;
    return storage.repositoryPath();
}

void RepositoryService::registerUser(const std::string &name, const std::string &email)
{
    requireRepository();
    if (name.empty())
        throw VcsException("Name cannot be empty");
    if (email.find('@') == std::string::npos)
        throw VcsException("Email must contain @");
    Config config = storage.loadConfig();
    config.setUserName(name);
    config.setUserEmail(email);
    storage.saveConfig(config);
}

void RepositoryService::requireRepository() const
{
    if (!storage.exists())
        throw VcsException("Not a repository. Run: git init");
}

Repository &RepositoryService::open()
{
    requireRepository();
    if (!loaded)
        load();
    return repository;
}

void RepositoryService::load()
{
    repository.clear();
    MyArrayList<std::string> ids = storage.commitIds();
    for (int i = 0; i < ids.size(); i++)
    {
        Commit *commit = new Commit();
        commit->setId(ids.get(i));
        repository.addCommit(commit);
        storage.loadCommit(ids.get(i), *commit);
        repository.indexMessage(*commit);
    }
    loadBranches();
    loaded = true;
}

void RepositoryService::loadBranches()
{
    MyArrayList<std::string> waiting = storage.branchNames();
    bool progress = true;
    while (progress)
    {
        progress = false;
        for (int i = waiting.size() - 1; i >= 0; i--)
        {
            Branch branch = storage.loadBranch(waiting.get(i));
            if (branch.getParentName().empty())
            {
                repository.getBranches().addRoot(branch.getName());
            }
            else if (repository.getBranches().find(branch.getParentName()) != nullptr)
            {
                std::string id = repository.getRefs().headOf(branch.getParentName());
                while (!id.empty() && id != branch.getForkCommitId() && repository.findCommit(id) != nullptr)
                    id = repository.requireCommit(id)->getParentHash();
                if (id != branch.getForkCommitId())
                    branch.setForkCommitId("");

                std::string own = branch.getHeadCommitId();
                while (!own.empty() && own != branch.getForkCommitId() && repository.findCommit(own) != nullptr)
                    own = repository.requireCommit(own)->getParentHash();
                if (own != branch.getForkCommitId())
                    branch.setForkCommitId("");
                repository.getBranches().addBranch(branch.getName(), branch.getParentName(), branch.getForkCommitId());
            }
            else
            {
                continue;
            }

            repository.getRefs().setHead(branch.getName(), branch.getHeadCommitId());
            MyArrayList<std::string> chain;
            std::string id = branch.getHeadCommitId();
            while (!id.empty() && id != branch.getForkCommitId())
            {
                Commit *commit = repository.findCommit(id);
                if (commit == nullptr)
                    throw VcsException("Missing commit: " + id);
                chain.add(id);
                id = commit->getParentHash();
            }
            BranchTree::Node *node = repository.getBranches().find(branch.getName());
            for (int j = chain.size() - 1; j >= 0; j--)
                node->commits.addLast(chain.get(j));

            repository.indexBranch(branch.getName());
            waiting.removeAt(i);
            progress = true;
        }
    }
}

std::string RepositoryService::currentBranch() const
{
    std::string head = storage.readHead();
    return head.rfind("ref: ", 0) == 0 ? head.substr(5) : "";
}

std::string RepositoryService::headCommitId()
{
    open();
    std::string branch = currentBranch();
    if (branch.empty())
        return storage.readHead();
    return repository.getRefs().headOf(branch);
}

Commit *RepositoryService::resolveCommit(const std::string &id)
{
    open();
    Commit *exact = repository.findCommit(id);
    if (exact != nullptr || id.size() < 4)
        return exact;

    MyArrayList<Commit *> all = repository.allCommits();
    Commit *found = nullptr;
    for (int i = 0; i < all.size(); i++)
    {
        if (all.get(i)->getId().rfind(id, 0) == 0)
        {
            if (found != nullptr)
                throw VcsException("Commit id is ambiguous: " + id);
            found = all.get(i);
        }
    }
    return found;
}

void RepositoryService::reload()
{
    loaded = false;
}

void RepositoryService::recordMove(const std::string &branch, const std::string &previousHead)
{
    MyStack<std::string> stack = storage.loadUndoStack();
    stack.push(branch + " " + previousHead);
    storage.saveUndoStack(stack);
}
