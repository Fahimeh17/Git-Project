#ifndef REPOSITORYSERVICE_H
#define REPOSITORYSERVICE_H

#include <string>
#include "core/IRepositoryStorage.h"

class RepositoryService
{
private:
    IRepositoryStorage &storage;

public:
    explicit RepositoryService(IRepositoryStorage &storage);

    std::string init();
    void registerUser(const std::string &name, const std::string &email);
    void requireRepository() const;
};

#endif
