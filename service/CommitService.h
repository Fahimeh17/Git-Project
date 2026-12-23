#ifndef COMMITSERVICE_H
#define COMMITSERVICE_H

#include <string>
#include "core/IRepositoryStorage.h"
#include "service/RepositoryService.h"

class CommitService
{
private:
    IRepositoryStorage &storage;
    RepositoryService &repository;

public:
    CommitService(IRepositoryStorage &storage, RepositoryService &repository);

    std::string commit(const std::string &message);
};

#endif
