#include "service/RemoteService.h"

#include "core/VcsException.h"
#include "service/TextLines.h"

RemoteService::RemoteService(IRepositoryStorage &storage, RepositoryService &repository, WorkspaceService &workspace)
    : storage(storage), repository(repository), workspace(workspace) {}

std::unique_ptr<IRepositoryStorage> RemoteService::openRemote() const
{
    repository.requireRepository();
    Config config = storage.loadConfig();
    if (config.getRemotePath().empty())
        throw VcsException("No remote set. Run: git remote <path>");
    return std::unique_ptr<IRepositoryStorage>(storage.openAt(config.getRemotePath()));
}

std::unique_ptr<IRepositoryStorage> RemoteService::requireRemote() const
{
    std::unique_ptr<IRepositoryStorage> remote = openRemote();
    if (!remote->exists())
        throw VcsException("Remote repository not found, push first");
    return remote;
}

bool RemoteService::hasBranch(const IRepositoryStorage &where, const std::string &name) const
{
    return where.branchNames().contains(name) && !where.loadBranch(name).getHeadCommitId().empty();
}

bool RemoteService::isAncestor(const IRepositoryStorage &where, const std::string &ancestor,
                               const std::string &head) const
{
    std::string id = head;
    while (!id.empty())
    {
        if (id == ancestor)
            return true;
        Commit commit;
        where.loadCommit(id, commit);
        id = commit.getParentHash();
    }
    return false;
}

void RemoteService::copyCommit(const IRepositoryStorage &from, IRepositoryStorage &to, const std::string &id) const
{
    Commit commit;
    from.loadCommit(id, commit);
    MyArrayList<std::string> paths = commit.getFiles().keys();
    for (int i = 0; i < paths.size(); i++)
        if (commit.getFiles().find(paths.get(i))->getSourceCommitId() == id)
            to.saveCommitFile(id, paths.get(i), from.readCommitFile(id, paths.get(i)));
    to.saveCommit(commit);
}

void RemoteService::setRemote(const std::string &path)
{
    repository.requireRepository();
    if (path.empty())
        throw VcsException("Remote path cannot be empty");
    Config config = storage.loadConfig();
    config.setRemotePath(storage.absolutePath(path));
    storage.saveConfig(config);
}

std::string RemoteService::clone(const std::string &source, const std::string &destination)
{
    std::unique_ptr<IRepositoryStorage> from(storage.openAt(source));
    if (!from->exists())
        throw VcsException("No repository at: " + source);
    std::unique_ptr<IRepositoryStorage> to(storage.openAt(destination));
    if (!to->isFolderFree())
        throw VcsException("Destination is not empty: " + destination);

    to->createRepository();
    MyArrayList<std::string> ids = from->commitIds();
    for (int i = 0; i < ids.size(); i++)
        copyCommit(*from, *to, ids.get(i));

    MyArrayList<std::string> names = from->branchNames();
    for (int i = 0; i < names.size(); i++)
        to->saveBranch(from->loadBranch(names.get(i)));

    Config config;
    config.setRemotePath(storage.absolutePath(source));
    to->saveConfig(config);

    std::string head = to->loadBranch("main").getHeadCommitId();
    if (!head.empty())
    {
        Commit commit;
        to->loadCommit(head, commit);
        workspace.switchFiles(*to, nullptr, &commit);
    }

    storage.changeWorkingArea(destination);
    repository.reload();
    return storage.repositoryPath();
}

std::string RemoteService::push(const std::string &branchName)
{
    Repository &repo = repository.open();
    std::unique_ptr<IRepositoryStorage> remote = openRemote();
    if (storage.hasMergeState())
        throw VcsException("Merge in progress, resolve the conflicts first");

    BranchTree::Node *node = repo.getBranches().find(branchName);
    if (node == nullptr)
        throw VcsException("Branch not found: " + branchName);
    std::string head = repo.getRefs().headOf(branchName);
    if (head.empty())
        throw VcsException("No commits yet");

    if (!remote->exists())
    {
        if (!remote->isFolderFree())
            throw VcsException("Remote folder is not empty and is not a repository");
        remote->createRepository();
    }

    if (hasBranch(*remote, branchName))
    {
        std::string remoteHead = remote->loadBranch(branchName).getHeadCommitId();
        if (remoteHead == head)
            return "Already up to date";
        if (!isAncestor(storage, remoteHead, head))
            throw VcsException("Push rejected: the remote has new commits");
    }

    MyHashMap<bool> existing;
    MyArrayList<std::string> ids = remote->commitIds();
    for (int i = 0; i < ids.size(); i++)
        existing.put(ids.get(i), true);

    MyArrayList<std::string> fresh;
    for (std::string id = head; !id.empty() && !existing.containsKey(id); id = repo.requireCommit(id)->getParentHash())
        fresh.add(id);
    for (int i = fresh.size() - 1; i >= 0; i--)
        copyCommit(storage, *remote, fresh.get(i));

    Branch branch;
    branch.setName(branchName);
    branch.setParentName(node->parent == nullptr ? "" : node->parent->name);
    branch.setForkCommitId(node->forkCommitId);
    branch.setHeadCommitId(head);
    remote->saveBranch(branch);

    return "Pushed " + std::to_string(fresh.size()) + " commit(s) to " + branchName;
}

std::string RemoteService::pull(const std::string &branchName)
{
    Repository &repo = repository.open();
    std::unique_ptr<IRepositoryStorage> remote = requireRemote();
    if (!hasBranch(*remote, branchName))
        throw VcsException("Branch not found on remote: " + branchName);
    workspace.requireClean();

    Branch incoming = remote->loadBranch(branchName);
    bool local = repo.getBranches().find(branchName) != nullptr;
    std::string oldHead = local ? repo.getRefs().headOf(branchName) : "";

    if (!oldHead.empty())
    {
        if (oldHead == incoming.getHeadCommitId())
            return "Already up to date";
        if (!isAncestor(*remote, oldHead, incoming.getHeadCommitId()))
            throw VcsException("Pull rejected: you have unpushed commits");
    }

    MyArrayList<std::string> fresh;
    std::string id = incoming.getHeadCommitId();
    while (!id.empty() && repo.findCommit(id) == nullptr)
    {
        fresh.add(id);
        Commit commit;
        remote->loadCommit(id, commit);
        id = commit.getParentHash();
    }
    for (int i = fresh.size() - 1; i >= 0; i--)
        copyCommit(*remote, storage, fresh.get(i));

    Branch branch = incoming;
    if (local)
    {
        branch = storage.loadBranch(branchName);
        branch.setHeadCommitId(incoming.getHeadCommitId());
    }
    storage.saveBranch(branch);
    if (local)
        repository.recordMove(branchName, oldHead);

    if (branchName == repository.currentBranch())
    {
        Commit next;
        storage.loadCommit(incoming.getHeadCommitId(), next);
        workspace.switchFiles(storage, repo.findCommit(oldHead), &next);
    }
    repository.reload();
    return "Pulled " + std::to_string(fresh.size()) + " commit(s) into " + branchName;
}

int RemoteService::createRequest(const std::string &source, const std::string &target, const std::string &title)
{
    std::unique_ptr<IRepositoryStorage> remote = requireRemote();
    if (title.empty())
        throw VcsException("Title cannot be empty");
    if (source == target)
        throw VcsException("Source and target must be different");
    if (!hasBranch(*remote, source) || !hasBranch(*remote, target))
        throw VcsException("Both branches must be pushed first");

    MyArrayList<PullRequest> requests = remote->loadPullRequests();
    for (int i = 0; i < requests.size(); i++)
        if (requests.get(i).getStatus() == "OPEN")
            throw VcsException("There is already an open pull request");

    if (!isAncestor(*remote, remote->loadBranch(target).getHeadCommitId(), remote->loadBranch(source).getHeadCommitId()))
        throw VcsException("Not a fast-forward: the target has new commits");

    PullRequest request;
    request.setId(requests.size() + 1);
    request.setStatus("OPEN");
    request.setSource(source);
    request.setTarget(target);
    request.setTitle(title);
    remote->savePullRequest(request);
    return request.getId();
}

std::string RemoteService::listRequests()
{
    std::unique_ptr<IRepositoryStorage> remote = requireRemote();
    MyArrayList<PullRequest> requests = remote->loadPullRequests();
    MyArrayList<std::string> lines;
    for (int i = 0; i < requests.size(); i++)
    {
        const PullRequest &request = requests.get(i);
        lines.add("#" + std::to_string(request.getId()) + " [" + request.getStatus() + "] " + request.getSource() +
                  " -> " + request.getTarget() + ": " + request.getTitle());
    }
    if (lines.isEmpty())
        lines.add("No pull requests");
    return joinLines(lines);
}

PullRequest RemoteService::findOpenRequest(const IRepositoryStorage &remote, const std::string &id) const
{
    MyArrayList<PullRequest> requests = remote.loadPullRequests();
    for (int i = 0; i < requests.size(); i++)
    {
        if (std::to_string(requests.get(i).getId()) == id)
        {
            if (requests.get(i).getStatus() != "OPEN")
                throw VcsException("Pull request is not open");
            return requests.get(i);
        }
    }
    throw VcsException("Pull request not found: " + id);
}

void RemoteService::rejectRequest(const std::string &id)
{
    std::unique_ptr<IRepositoryStorage> remote = requireRemote();
    PullRequest request = findOpenRequest(*remote, id);
    request.setStatus("REJECTED");
    remote->savePullRequest(request);
}

void RemoteService::acceptRequest(const std::string &id)
{
    std::unique_ptr<IRepositoryStorage> remote = requireRemote();
    PullRequest request = findOpenRequest(*remote, id);
    Branch target = remote->loadBranch(request.getTarget());
    std::string sourceHead = remote->loadBranch(request.getSource()).getHeadCommitId();

    if (!isAncestor(*remote, target.getHeadCommitId(), sourceHead))
        throw VcsException("Not a fast-forward: the target has new commits");

    target.setHeadCommitId(sourceHead);
    remote->saveBranch(target);
    request.setStatus("MERGED");
    remote->savePullRequest(request);
}
