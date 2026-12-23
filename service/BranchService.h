#ifndef BRANCHSERVICE_H
#define BRANCHSERVICE_H

#include <string>
#include "core/IRepositoryStorage.h"
#include "datastructures/MyArrayList.h"
#include "service/RepositoryService.h"
#include "service/WorkspaceService.h"

class BranchService
{
private:
    IRepositoryStorage &storage;
    RepositoryService &repository;
    WorkspaceService &workspace;

    std::string lower(const std::string &text) const;
    void switchFiles(const Commit *from, const Commit *to);

public:
    BranchService(IRepositoryStorage &storage, RepositoryService &repository, WorkspaceService &workspace);

    void create(const std::string &name);
    MyArrayList<std::string> list();
    std::string checkout(const std::string &target);
};

#endif
