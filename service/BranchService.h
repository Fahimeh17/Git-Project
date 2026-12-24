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
    std::string label(const BranchTree::Node *node, const std::string &current) const;
    void drawChildren(const BranchTree::Node *node, const std::string &prefix, const std::string &current,
                      MyArrayList<std::string> &lines) const;

public:
    BranchService(IRepositoryStorage &storage, RepositoryService &repository, WorkspaceService &workspace);

    void create(const std::string &name);
    std::string list();
    std::string checkout(const std::string &target);
};

#endif
