#ifndef MERGESERVICE_H
#define MERGESERVICE_H

#include <string>
#include "algorithms/IDiffEngine.h"
#include "core/IRepositoryStorage.h"
#include "datastructures/MyArrayList.h"
#include "service/CommitService.h"
#include "service/RepositoryService.h"
#include "service/WorkspaceService.h"

class MergeService
{
private:
    const IDiffEngine &diff;
    IRepositoryStorage &storage;
    RepositoryService &repository;
    WorkspaceService &workspace;
    CommitService &commits;

    std::string findBase(const std::string &targetId, const std::string &sourceId);
    std::string hashOf(const Commit *commit, const std::string &path) const;
    std::string contentOf(const Commit *commit, const std::string &path) const;
    std::string finish(const std::string &sourceBranch);

public:
    MergeService(IRepositoryStorage &storage, RepositoryService &repository,
                 WorkspaceService &workspace, CommitService &commits, const IDiffEngine &diff);

    std::string merge(const std::string &sourceBranch);
    std::string resolve(const std::string &path, const std::string &choice);
    void abort();
};

#endif
