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
    std::istringstream input(files.readText(root + "/config"));
    std::string name, email, remote;
    std::getline(input, name);
    std::getline(input, email);
    std::getline(input, remote);

    Config config;
    config.setUserName(name);
    config.setUserEmail(email);
    config.setRemotePath(remote);
    return config;
}

void RepositoryStorage::saveConfig(const Config &config)
{
    files.writeText(root + "/config",
                    config.getUserName() + "\n" + config.getUserEmail() + "\n" + config.getRemotePath() + "\n");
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
    std::istringstream input(files.readText(root + "/refs/heads/" + name));
    std::string head, parent, fork;
    std::getline(input, head);
    std::getline(input, parent);
    std::getline(input, fork);

    Branch branch;
    branch.setName(name);
    branch.setHeadCommitId(head);
    branch.setParentName(parent);
    branch.setForkCommitId(fork);
    return branch;
}

void RepositoryStorage::saveBranch(const Branch &branch)
{
    files.writeText(root + "/refs/heads/" + branch.getName(),
                    branch.getHeadCommitId() + "\n" + branch.getParentName() + "\n" + branch.getForkCommitId() + "\n");
}

MyArrayList<std::string> RepositoryStorage::commitIds() const
{
    return files.listFolders(root + "/commits");
}

void RepositoryStorage::loadCommit(const std::string &id, Commit &commit) const
{
    std::string folder = root + "/commits/" + id;
    std::istringstream meta(files.readText(folder + "/meta"));
    std::string parent, name, email, time, message;
    std::getline(meta, parent);
    std::getline(meta, name);
    std::getline(meta, email);
    std::getline(meta, time);
    std::getline(meta, message);

    long long timestamp = 0;
    std::istringstream(time) >> timestamp;
    commit.setId(id);
    commit.setParentHash(parent);
    commit.setAuthorName(name);
    commit.setAuthorEmail(email);
    commit.setTimestamp(timestamp);
    commit.setMessage(message);

    std::istringstream index(files.readText(folder + "/index"));
    std::string path, hash, source;
    while (std::getline(index, path, '\t'))
    {
        std::getline(index, hash, '\t');
        std::getline(index, source);
        commit.getFiles().insert(path, TrackedFile(path, hash, source));
    }
}

void RepositoryStorage::saveCommit(const Commit &commit)
{
    std::string folder = root + "/commits/" + commit.getId();
    std::string index;
    MyArrayList<std::string> paths = commit.getFiles().keys();
    for (int i = 0; i < paths.size(); i++)
    {
        TrackedFile *file = commit.getFiles().find(paths.get(i));
        index += file->getPath() + "\t" + file->getHash() + "\t" + file->getSourceCommitId() + "\n";
    }
    files.writeText(folder + "/index", index);
    files.writeText(folder + "/meta",
                    commit.getParentHash() + "\n" + commit.getAuthorName() + "\n" + commit.getAuthorEmail() + "\n" +
                        std::to_string(commit.getTimestamp()) + "\n" + commit.getMessage() + "\n");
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
    std::string type, hash, path;
    while (std::getline(index, type, '\t'))
    {
        std::getline(index, hash, '\t');
        std::getline(index, path);
        ChangeType change = ChangeType::Added;
        if (type == "MODIFIED")
            change = ChangeType::Modified;
        else if (type == "DELETED")
            change = ChangeType::Deleted;
        staging.put(StagedEntry(path, hash, change));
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
        if (entry->getType() == ChangeType::Modified)
            type = "MODIFIED";
        else if (entry->getType() == ChangeType::Deleted)
            type = "DELETED";
        index += type + "\t" + entry->getHash() + "\t" + entry->getPath() + "\n";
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
    std::istringstream input(files.readText(root + "/MERGE_STATE"));
    std::string branch, base, source, path;
    std::getline(input, branch);
    std::getline(input, base);
    std::getline(input, source);

    MergeState state;
    state.setSourceBranch(branch);
    state.setBaseCommitId(base);
    state.setSourceCommitId(source);
    while (std::getline(input, path))
        state.addConflict(path);
    return state;
}

void RepositoryStorage::saveMergeState(const MergeState &state)
{
    std::string content = state.getSourceBranch() + "\n" + state.getBaseCommitId() + "\n" + state.getSourceCommitId() + "\n";
    for (int i = 0; i < state.getConflicts().size(); i++)
        content += state.getConflicts().get(i).getPath() + "\n";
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
        std::string status, source, target, title;
        std::getline(input, status);
        std::getline(input, source);
        std::getline(input, target);
        std::getline(input, title);

        PullRequest request;
        request.setId(id);
        request.setStatus(status);
        request.setSource(source);
        request.setTarget(target);
        request.setTitle(title);
        result.add(request);
    }
    return result;
}

void RepositoryStorage::savePullRequest(const PullRequest &request)
{
    files.writeText(root + "/pull-requests/" + std::to_string(request.getId()),
                    request.getStatus() + "\n" + request.getSource() + "\n" + request.getTarget() + "\n" + request.getTitle() + "\n");
}

MyStack<std::string> RepositoryStorage::loadUndoStack() const
{
    MyStack<std::string> stack;
    if (!files.isFile(root + "/UNDO_STACK"))
        return stack;
    std::istringstream input(files.readText(root + "/UNDO_STACK"));
    std::string line;
    while (std::getline(input, line))
        stack.push(line);
    return stack;
}

void RepositoryStorage::saveUndoStack(const MyStack<std::string> &stack)
{
    std::string content;
    for (int i = 0; i < stack.bottomToTop().size(); i++)
        content += stack.bottomToTop().get(i) + "\n";
    files.writeText(root + "/UNDO_STACK", content);
}
