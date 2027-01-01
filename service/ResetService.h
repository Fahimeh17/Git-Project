#ifndef RESETSERVICE_H
#define RESETSERVICE_H

#include <string>
#include "core/IRepositoryStorage.h"
#include "service/RepositoryService.h"
#include "service/WorkspaceService.h"

class ResetService
{
private:
    IRepositoryStorage &storage;
    RepositoryService &repository;
    WorkspaceService &workspace;

    void requireMovable() const;
    bool isAncestor(const std::string &ancestor, const std::string &head);
    void requireAfterChildForks(const std::string &targetId);
    void stageDifference(const Commit *old, const Commit *target);
    void replaceFiles(const Commit *old, const Commit *target);
    void apply(const std::string &mode, const std::string &targetId);

public:
    ResetService(IRepositoryStorage &storage, RepositoryService &repository, WorkspaceService &workspace);

    std::string checkReset(const std::string &id);
    std::string reset(const std::string &mode, const std::string &id);
    std::string checkUndo();
    std::string undo();
};

#endif
