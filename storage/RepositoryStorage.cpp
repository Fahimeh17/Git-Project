#include "storage/RepositoryStorage.h"

#include <sstream>

RepositoryStorage::RepositoryStorage(const std::string &workingArea) : root(workingArea + "/.mygit") {}

bool RepositoryStorage::exists() const
{
    return files.isDirectory(root);
}

void RepositoryStorage::createRepository()
{
    files.createDirectories(root + "/staging");
    files.createDirectories(root + "/commits");
    files.createDirectories(root + "/refs/heads");
    files.writeText(root + "/HEAD", "ref: main\n");
    files.writeText(root + "/refs/heads/main", "\n\n\n");
    saveConfig(Config());
}

std::string RepositoryStorage::repositoryPath() const
{
    return root;
}

Config RepositoryStorage::loadConfig() const
{
    Config config;
    std::istringstream input(files.readText(root + "/config"));
    std::getline(input, config.userName);
    std::getline(input, config.userEmail);
    std::getline(input, config.remotePath);
    return config;
}

void RepositoryStorage::saveConfig(const Config &config)
{
    files.writeText(root + "/config",
                    config.userName + "\n" + config.userEmail + "\n" + config.remotePath + "\n");
}
