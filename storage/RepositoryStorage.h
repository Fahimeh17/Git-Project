#ifndef REPOSITORYSTORAGE_H
#define REPOSITORYSTORAGE_H

#include <string>
#include "core/IRepositoryStorage.h"
#include "storage/FileManager.h"

class RepositoryStorage : public IRepositoryStorage
{
private:
    std::string workingArea;
    std::string root;
    FileManager files;

public:
    explicit RepositoryStorage(const std::string &workingArea);

    IRepositoryStorage *openAt(const std::string &folder) const override;
    std::string absolutePath(const std::string &path) const override;
    void changeWorkingArea(const std::string &folder) override;
    bool isFolderFree() const override;

    MyArrayList<PullRequest> loadPullRequests() const override;
    void savePullRequest(const PullRequest &request) override;

    bool exists() const override;
    MyStack<std::string> loadUndoStack() const override;
    void saveUndoStack(const MyStack<std::string> &stack) override;
    void createRepository() override;
    std::string repositoryPath() const override;
    Config loadConfig() const override;
    void saveConfig(const Config &config) override;

    std::string readHead() const override;
    void writeHead(const std::string &head) override;
    bool hasMergeState() const override;
    MergeState loadMergeState() const override;
    void saveMergeState(const MergeState &state) override;
    void removeMergeState() override;
    bool workingFileExists(const std::string &path) const override;

    MyArrayList<std::string> branchNames() const override;
    Branch loadBranch(const std::string &name) const override;
    void saveBranch(const Branch &branch) override;

    MyArrayList<std::string> commitIds() const override;
    void loadCommit(const std::string &id, Commit &commit) const override;
    void saveCommit(const Commit &commit) override;
    void saveCommitFile(const std::string &commitId, const std::string &path, const std::string &content) override;

    void loadStaging(StagingArea &staging) const override;
    void saveStaging(const StagingArea &staging) override;
    std::string readStagedFile(const std::string &path) const override;
    void saveStagedFile(const std::string &path, const std::string &content) override;
    void removeStagedFile(const std::string &path) override;
    void clearStaging() override;

    MyArrayList<std::string> workingFiles() const override;
    std::string readWorkingFile(const std::string &path) const override;
    void writeWorkingFile(const std::string &path, const std::string &content) override;
    void removeWorkingFile(const std::string &path) override;
    std::string readCommitFile(const std::string &commitId, const std::string &path) const override;
};

#endif
