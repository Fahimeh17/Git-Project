#ifndef REPOSITORYSERVICE_H
#define REPOSITORYSERVICE_H

#include <string>
#include "core/IRepositoryStorage.h"
#include "core/Repository.h"

class RepositoryService
{
private:
    IRepositoryStorage &storage;
    Repository repository;
    bool loaded;

    void load();
    void loadBranches();

public:
    explicit RepositoryService(IRepositoryStorage &storage);

    std::string init();
    void registerUser(const std::string &name, const std::string &email);
    void requireRepository() const;
    Repository &open();
    void reload();
    void recordMove(const std::string &branch, const std::string &previousHead);
    std::string currentBranch() const;
    std::string headCommitId();
    Commit *resolveCommit(const std::string &id);
};

#endif
