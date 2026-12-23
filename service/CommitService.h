#ifndef COMMITSERVICE_H
#define COMMITSERVICE_H

#include <string>
#include "core/IRepositoryStorage.h"
#include "service/RepositoryService.h"
#include "service/WorkspaceService.h"

class CommitService
{
private:
    IRepositoryStorage &storage;
    RepositoryService &repository;
    WorkspaceService &workspace;

public:
    CommitService(IRepositoryStorage &storage, RepositoryService &repository, WorkspaceService &workspace);

    std::string commit(const std::string &message);
    std::string createCommit(const std::string &message);
    std::string revert(const std::string &id);
};

#endif
