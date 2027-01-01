#ifndef IREPOSITORYSTORAGE_H
#define IREPOSITORYSTORAGE_H

#include <string>
#include "core/Branch.h"
#include "core/Commit.h"
#include "core/Config.h"
#include "core/MergeState.h"
#include "core/PullRequest.h"
#include "core/StagingArea.h"
#include "datastructures/MyArrayList.h"
#include "datastructures/MyStack.h"

class IRepositoryStorage
{
public:
    virtual ~IRepositoryStorage() {}

    virtual IRepositoryStorage *openAt(const std::string &folder) const = 0;
    virtual std::string absolutePath(const std::string &path) const = 0;
    virtual void changeWorkingArea(const std::string &folder) = 0;
    virtual bool isFolderFree() const = 0;

    virtual MyArrayList<PullRequest> loadPullRequests() const = 0;
    virtual void savePullRequest(const PullRequest &request) = 0;

    virtual bool exists() const = 0;
    virtual MyStack<std::string> loadUndoStack() const = 0;
    virtual void saveUndoStack(const MyStack<std::string> &stack) = 0;
    virtual void createRepository() = 0;
    virtual std::string repositoryPath() const = 0;
    virtual Config loadConfig() const = 0;
    virtual void saveConfig(const Config &config) = 0;

    virtual std::string readHead() const = 0;
    virtual void writeHead(const std::string &head) = 0;
    virtual bool hasMergeState() const = 0;
    virtual MergeState loadMergeState() const = 0;
    virtual void saveMergeState(const MergeState &state) = 0;
    virtual void removeMergeState() = 0;
    virtual bool workingFileExists(const std::string &path) const = 0;

    virtual MyArrayList<std::string> branchNames() const = 0;
    virtual Branch loadBranch(const std::string &name) const = 0;
    virtual void saveBranch(const Branch &branch) = 0;

    virtual MyArrayList<std::string> commitIds() const = 0;
    virtual void loadCommit(const std::string &id, Commit &commit) const = 0;
    virtual void saveCommit(const Commit &commit) = 0;
    virtual void saveCommitFile(const std::string &commitId, const std::string &path, const std::string &content) = 0;

    virtual void loadStaging(StagingArea &staging) const = 0;
    virtual void saveStaging(const StagingArea &staging) = 0;
    virtual std::string readStagedFile(const std::string &path) const = 0;
    virtual void saveStagedFile(const std::string &path, const std::string &content) = 0;
    virtual void removeStagedFile(const std::string &path) = 0;
    virtual void clearStaging() = 0;

    virtual MyArrayList<std::string> workingFiles() const = 0;
    virtual std::string readWorkingFile(const std::string &path) const = 0;
    virtual void writeWorkingFile(const std::string &path, const std::string &content) = 0;
    virtual void removeWorkingFile(const std::string &path) = 0;
    virtual std::string readCommitFile(const std::string &commitId, const std::string &path) const = 0;
};

#endif
