#ifndef WORKSPACESERVICE_H
#define WORKSPACESERVICE_H

#include <string>
#include "algorithms/IHasher.h"
#include "core/IRepositoryStorage.h"
#include "core/StatusReport.h"
#include "service/RepositoryService.h"

class WorkspaceService
{
private:
    const IHasher &hasher;
    IRepositoryStorage &storage;
    RepositoryService &repository;

    bool isInside(const std::string &path, const std::string &target) const;
    void stageFile(const std::string &path, const Commit *head, StagingArea &staging);
    void stageMissing(const std::string &path, const Commit *head, StagingArea &staging);

public:
    WorkspaceService(IRepositoryStorage &storage, RepositoryService &repository, const IHasher &hasher);

    std::string normalize(const std::string &path) const;
    void requireClean();
    void switchFiles(IRepositoryStorage &where, const Commit *from, const Commit *to);
    void stageCurrent(const std::string &path, const Commit *head, StagingArea &staging);
    void applyVersion(const std::string &path, const TrackedFile *version, const Commit *head, StagingArea &staging);
    void add(const std::string &path);
    StatusReport status();
    std::string statusText();
    void removeFile(const std::string &path);
    std::string listFiles();
    void restore(const std::string &path);
    void unstage(const std::string &path);
};

#endif
