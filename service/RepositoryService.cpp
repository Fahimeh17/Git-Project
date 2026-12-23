#include "service/RepositoryService.h"

#include "core/VcsException.h"

RepositoryService::RepositoryService(IRepositoryStorage &storage) : storage(storage) {}

std::string RepositoryService::init()
{
    if (storage.exists())
        throw VcsException("Repository already exists");
    storage.createRepository();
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
