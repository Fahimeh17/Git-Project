#include "storage/RepositoryStorage.h"

#include <sstream>

RepositoryStorage::RepositoryStorage(const std::string &workingArea)
    : workingArea(workingArea), root(workingArea + "/.mygit") {}

bool RepositoryStorage::exists() const
{
    return files.isDirectory(root);
}

void RepositoryStorage::createRepository()
{
    files.createDirectories(root + "/staging");
    files.createDirectories(root + "/commits");
    files.createDirectories(root + "/refs/heads");
    files.writeText(root + "/HEAD", "ref: main\n");
    files.writeText(root + "/refs/heads/main", "\n\n\n");
    saveConfig(Config());
}

std::string RepositoryStorage::repositoryPath() const
{
    return root;
}

Config RepositoryStorage::loadConfig() const
{
    Config config;
    std::istringstream input(files.readText(root + "/config"));
    std::getline(input, config.userName);
    std::getline(input, config.userEmail);
    std::getline(input, config.remotePath);
    return config;
}

void RepositoryStorage::saveConfig(const Config &config)
{
    files.writeText(root + "/config",
                    config.userName + "\n" + config.userEmail + "\n" + config.remotePath + "\n");
}

std::string RepositoryStorage::readHead() const
{
    std::istringstream input(files.readText(root + "/HEAD"));
    std::string head;
    std::getline(input, head);
    return head;
}

void RepositoryStorage::writeHead(const std::string &head)
{
    files.writeText(root + "/HEAD", head + "\n");
}

bool RepositoryStorage::hasMergeState() const
{
    return files.isFile(root + "/MERGE_STATE");
}

MyArrayList<std::string> RepositoryStorage::branchNames() const
{
    return files.listFiles(root + "/refs/heads");
}

Branch RepositoryStorage::loadBranch(const std::string &name) const
{
    Branch branch;
    branch.name = name;
    std::istringstream input(files.readText(root + "/refs/heads/" + name));
    std::getline(input, branch.headCommitId);
    std::getline(input, branch.parentName);
    std::getline(input, branch.forkCommitId);
    return branch;
}

void RepositoryStorage::saveBranch(const Branch &branch)
{
    files.writeText(root + "/refs/heads/" + branch.name,
                    branch.headCommitId + "\n" + branch.parentName + "\n" + branch.forkCommitId + "\n");
}

MyArrayList<std::string> RepositoryStorage::commitIds() const
{
    return files.listFolders(root + "/commits");
}

void RepositoryStorage::loadCommit(const std::string &id, Commit &commit) const
{
    std::string folder = root + "/commits/" + id;
    std::istringstream meta(files.readText(folder + "/meta"));
    std::string time;
    commit.id = id;
    std::getline(meta, commit.parentHash);
    std::getline(meta, commit.authorName);
    std::getline(meta, commit.authorEmail);
    std::getline(meta, time);
    std::getline(meta, commit.message);
    std::istringstream(time) >> commit.timestamp;

    std::istringstream index(files.readText(folder + "/index"));
    TrackedFile file;
    while (std::getline(index, file.path, '\t'))
    {
        std::getline(index, file.hash, '\t');
        std::getline(index, file.sourceCommitId);
        commit.files.insert(file.path, file);
    }
}

void RepositoryStorage::saveCommit(const Commit &commit)
{
    std::string folder = root + "/commits/" + commit.id;
    std::string index;
    MyArrayList<std::string> paths = commit.files.keys();
    for (int i = 0; i < paths.size(); i++)
    {
        TrackedFile *file = commit.files.find(paths.get(i));
        index += file->path + "\t" + file->hash + "\t" + file->sourceCommitId + "\n";
    }
    files.writeText(folder + "/index", index);
    files.writeText(folder + "/meta",
                    commit.parentHash + "\n" + commit.authorName + "\n" + commit.authorEmail + "\n" +
                        std::to_string(commit.timestamp) + "\n" + commit.message + "\n");
}

void RepositoryStorage::saveCommitFile(const std::string &commitId, const std::string &path, const std::string &content)
{
    files.writeText(root + "/commits/" + commitId + "/files/" + path, content);
}

void RepositoryStorage::loadStaging(StagingArea &staging) const
{
    staging.clear();
    if (!files.isFile(root + "/staging/index"))
        return;
    std::istringstream index(files.readText(root + "/staging/index"));
    std::string type;
    while (std::getline(index, type, '\t'))
    {
        StagedEntry entry;
        std::getline(index, entry.hash, '\t');
        std::getline(index, entry.path);
        if (type == "MODIFIED")
            entry.type = ChangeType::Modified;
        else if (type == "DELETED")
            entry.type = ChangeType::Deleted;
        staging.put(entry);
    }
}

void RepositoryStorage::saveStaging(const StagingArea &staging)
{
    std::string index;
    MyArrayList<std::string> paths = staging.paths();
    for (int i = 0; i < paths.size(); i++)
    {
        StagedEntry *entry = staging.find(paths.get(i));
        std::string type = "ADDED";
        if (entry->type == ChangeType::Modified)
            type = "MODIFIED";
        else if (entry->type == ChangeType::Deleted)
            type = "DELETED";
        index += type + "\t" + entry->hash + "\t" + entry->path + "\n";
    }
    files.writeText(root + "/staging/index", index);
}

std::string RepositoryStorage::readStagedFile(const std::string &path) const
{
    return files.readText(root + "/staging/files/" + path);
}

void RepositoryStorage::saveStagedFile(const std::string &path, const std::string &content)
{
    files.writeText(root + "/staging/files/" + path, content);
}

void RepositoryStorage::removeStagedFile(const std::string &path)
{
    files.removeFile(root + "/staging/files/" + path);
}

void RepositoryStorage::clearStaging()
{
    files.removeFolder(root + "/staging");
    files.createDirectories(root + "/staging");
}

MyArrayList<std::string> RepositoryStorage::workingFiles() const
{
    return files.listFiles(workingArea);
}

std::string RepositoryStorage::readWorkingFile(const std::string &path) const
{
    return files.readText(workingArea + "/" + path);
}

void RepositoryStorage::writeWorkingFile(const std::string &path, const std::string &content)
{
    files.writeText(workingArea + "/" + path, content);
}

void RepositoryStorage::removeWorkingFile(const std::string &path)
{
    files.removeFile(workingArea + "/" + path);

    std::size_t slash = path.rfind('/');
    while (slash != std::string::npos)
    {
        std::string folder = path.substr(0, slash);
        if (!files.removeIfEmpty(workingArea + "/" + folder))
            break;
        slash = folder.rfind('/');
    }
}

std::string RepositoryStorage::readCommitFile(const std::string &commitId, const std::string &path) const
{
    return files.readText(root + "/commits/" + commitId + "/files/" + path);
}

MergeState RepositoryStorage::loadMergeState() const
{
    MergeState state;
    std::istringstream input(files.readText(root + "/MERGE_STATE"));
    std::getline(input, state.sourceBranch);
    std::getline(input, state.baseCommitId);
    std::getline(input, state.sourceCommitId);
    std::string path;
    while (std::getline(input, path))
        state.conflicts.add(path);
    return state;
}

void RepositoryStorage::saveMergeState(const MergeState &state)
{
    std::string content = state.sourceBranch + "\n" + state.baseCommitId + "\n" + state.sourceCommitId + "\n";
    for (int i = 0; i < state.conflicts.size(); i++)
        content += state.conflicts.get(i) + "\n";
    files.writeText(root + "/MERGE_STATE", content);
}

void RepositoryStorage::removeMergeState()
{
    files.removeFile(root + "/MERGE_STATE");
}

bool RepositoryStorage::workingFileExists(const std::string &path) const
{
    return files.isFile(workingArea + "/" + path);
}

std::string RepositoryStorage::absolutePath(const std::string &path) const
{
    return files.absolute(workingArea, path);
}

IRepositoryStorage *RepositoryStorage::openAt(const std::string &folder) const
{
    return new RepositoryStorage(absolutePath(folder));
}

void RepositoryStorage::changeWorkingArea(const std::string &folder)
{
    workingArea = absolutePath(folder);
    root = workingArea + "/.mygit";
}

bool RepositoryStorage::isFolderFree() const
{
    return files.isMissingOrEmpty(workingArea);
}

MyArrayList<PullRequest> RepositoryStorage::loadPullRequests() const
{
    MyArrayList<PullRequest> result;
    for (int id = 1; files.isFile(root + "/pull-requests/" + std::to_string(id)); id++)
    {
        std::istringstream input(files.readText(root + "/pull-requests/" + std::to_string(id)));
        PullRequest request;
        request.id = id;
        std::getline(input, request.status);
        std::getline(input, request.source);
        std::getline(input, request.target);
        std::getline(input, request.title);
        result.add(request);
    }
    return result;
}

void RepositoryStorage::savePullRequest(const PullRequest &request)
{
    files.writeText(root + "/pull-requests/" + std::to_string(request.id),
                    request.status + "\n" + request.source + "\n" + request.target + "\n" + request.title + "\n");
}
