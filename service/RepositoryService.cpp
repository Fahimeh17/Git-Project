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
    config.userName = name;
    config.userEmail = email;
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
        commit->id = ids.get(i);
        repository.addCommit(commit);
        storage.loadCommit(ids.get(i), *commit);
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
            if (branch.parentName.empty())
            {
                repository.branches.addRoot(branch.name);
            }
            else if (repository.branches.find(branch.parentName) != nullptr)
            {
                std::string id = repository.refs.get(branch.parentName);
                while (!id.empty() && id != branch.forkCommitId && repository.findCommit(id) != nullptr)
                    id = repository.findCommit(id)->parentHash;
                if (id != branch.forkCommitId)
                    branch.forkCommitId = "";
                repository.branches.addBranch(branch.name, branch.parentName, branch.forkCommitId);
            }
            else
            {
                continue;
            }

            repository.refs.put(branch.name, branch.headCommitId);
            MyArrayList<std::string> chain;
            std::string id = branch.headCommitId;
            while (!id.empty() && id != branch.forkCommitId)
            {
                Commit *commit = repository.findCommit(id);
                if (commit == nullptr)
                    throw VcsException("Missing commit: " + id);
                chain.add(id);
                id = commit->parentHash;
            }
            BranchTree::Node *node = repository.branches.find(branch.name);
            for (int j = chain.size() - 1; j >= 0; j--)
                node->commits.addLast(chain.get(j));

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
    return repository.refs.get(branch);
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
        if (all.get(i)->id.rfind(id, 0) == 0)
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
