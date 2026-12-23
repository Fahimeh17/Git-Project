#ifndef REMOTESERVICE_H
#define REMOTESERVICE_H

#include <memory>
#include <string>
#include "core/IRepositoryStorage.h"
#include "datastructures/MyArrayList.h"
#include "datastructures/MyHashMap.h"
#include "service/RepositoryService.h"
#include "service/WorkspaceService.h"

class RemoteService
{
private:
    IRepositoryStorage &storage;
    RepositoryService &repository;
    WorkspaceService &workspace;

    std::unique_ptr<IRepositoryStorage> openRemote() const;
    std::unique_ptr<IRepositoryStorage> requireRemote() const;
    bool hasBranch(const IRepositoryStorage &where, const std::string &name) const;
    bool isAncestor(const IRepositoryStorage &where, const std::string &ancestor, const std::string &head) const;
    void copyCommit(const IRepositoryStorage &from, IRepositoryStorage &to, const std::string &id) const;
    PullRequest findOpenRequest(const IRepositoryStorage &remote, const std::string &id) const;

public:
    RemoteService(IRepositoryStorage &storage, RepositoryService &repository, WorkspaceService &workspace);

    void setRemote(const std::string &path);
    std::string clone(const std::string &source, const std::string &destination);
    std::string push(const std::string &branchName);
    std::string pull(const std::string &branchName);

    int createRequest(const std::string &source, const std::string &target, const std::string &title);
    MyArrayList<std::string> listRequests();
    void rejectRequest(const std::string &id);
    void acceptRequest(const std::string &id);
};

#endif
