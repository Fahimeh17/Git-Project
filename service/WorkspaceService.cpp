#include "service/WorkspaceService.h"

#include <filesystem>
#include "core/VcsException.h"
#include "service/TextLines.h"
#include "datastructures/MyHashMap.h"

WorkspaceService::WorkspaceService(IRepositoryStorage &storage, RepositoryService &repository, const IHasher &hasher)
    : hasher(hasher), storage(storage), repository(repository) {}

std::string WorkspaceService::normalize(const std::string &path) const
{
    std::string text = path;
    for (char &c : text)
        if (c == '\\')
            c = '/';

    std::filesystem::path given(text);
    if (text.empty() || given.has_root_path())
        throw VcsException("Use a relative path");

    std::string result = given.lexically_normal().generic_string();
    while (!result.empty() && result.back() == '/')
        result.pop_back();
    if (result == ".")
        return "";
    if (result == ".." || result.rfind("../", 0) == 0)
        throw VcsException("Path is outside the working area");
    if (isInside(result, ".mygit"))
        throw VcsException("The .mygit folder cannot be tracked");
    return result;
}

bool WorkspaceService::isInside(const std::string &path, const std::string &target) const
{
    return target.empty() || path == target || path.rfind(target + "/", 0) == 0;
}

void WorkspaceService::stageFile(const std::string &path, const Commit *head, StagingArea &staging)
{
    std::string content = storage.readWorkingFile(path);
    std::string hash = hasher.hashBlob(content);
    TrackedFile *old = head == nullptr ? nullptr : head->getFiles().find(path);

    if (old != nullptr && old->getHash() == hash)
    {
        staging.remove(path);
        storage.removeStagedFile(path);
        return;
    }
    storage.saveStagedFile(path, content);
    staging.put(StagedEntry(path, hash, old == nullptr ? ChangeType::Added : ChangeType::Modified));
}

void WorkspaceService::stageMissing(const std::string &path, const Commit *head, StagingArea &staging)
{
    storage.removeStagedFile(path);
    if (head != nullptr && head->getFiles().find(path) != nullptr)
        staging.put(StagedEntry(path, "", ChangeType::Deleted));
    else
        staging.remove(path);
}

void WorkspaceService::add(const std::string &path)
{
    Repository &repo = repository.open();
    std::string target = normalize(path);
    const Commit *head = repo.findCommit(repository.headCommitId());

    StagingArea staging;
    storage.loadStaging(staging);

    MyArrayList<std::string> working = storage.workingFiles();
    MyHashMap<bool> present;
    bool matched = target.empty();

    for (int i = 0; i < working.size(); i++)
    {
        present.put(working.get(i), true);
        if (isInside(working.get(i), target))
        {
            stageFile(working.get(i), head, staging);
            matched = true;
        }
    }

    MyArrayList<std::string> known = staging.paths();
    if (head != nullptr)
    {
        MyArrayList<std::string> committed = head->getFiles().keys();
        for (int i = 0; i < committed.size(); i++)
            known.add(committed.get(i));
    }
    for (int i = 0; i < known.size(); i++)
    {
        if (!present.containsKey(known.get(i)) && isInside(known.get(i), target))
        {
            stageMissing(known.get(i), head, staging);
            matched = true;
        }
    }

    if (!matched)
        throw VcsException("Path did not match any file: " + path);
    storage.saveStaging(staging);
}

StatusReport WorkspaceService::status()
{
    Repository &repo = repository.open();
    StatusReport report;
    report.setBranch(repository.currentBranch());
    if (report.getBranch().empty())
        report.setDetachedCommitId(repository.headCommitId());
    report.setMergeInProgress(storage.hasMergeState());

    const Commit *head = repo.findCommit(repository.headCommitId());
    StagingArea staging;
    storage.loadStaging(staging);

    MyHashMap<std::string> reference;
    if (head != nullptr)
    {
        MyArrayList<std::string> committed = head->getFiles().keys();
        for (int i = 0; i < committed.size(); i++)
            reference.put(committed.get(i), head->getFiles().find(committed.get(i))->getHash());
    }

    MyArrayList<std::string> stagedPaths = staging.paths();
    for (int i = 0; i < stagedPaths.size(); i++)
    {
        StagedEntry *entry = staging.find(stagedPaths.get(i));
        if (entry->getType() == ChangeType::Deleted)
        {
            report.getStaged().add("deleted:  " + entry->getPath());
            reference.remove(entry->getPath());
        }
        else
        {
            std::string label = entry->getType() == ChangeType::Added ? "new:      " : "modified: ";
            report.getStaged().add(label + entry->getPath());
            reference.put(entry->getPath(), entry->getHash());
        }
    }

    MyArrayList<std::string> working = storage.workingFiles();
    MyHashMap<bool> present;
    for (int i = 0; i < working.size(); i++)
    {
        const std::string &path = working.get(i);
        present.put(path, true);
        if (reference.containsKey(path))
        {
            if (hasher.hashBlob(storage.readWorkingFile(path)) != reference.get(path))
                report.getModified().add(path);
        }
        else if (staging.find(path) == nullptr && (head == nullptr || head->getFiles().find(path) == nullptr))
        {
            report.getUntracked().add(path);
        }
    }

    MyArrayList<std::string> expected = reference.keys();
    for (int i = 0; i < expected.size(); i++)
        if (!present.containsKey(expected.get(i)))
            report.getDeleted().add(expected.get(i));

    return report;
}

void WorkspaceService::removeFile(const std::string &path)
{
    Repository &repo = repository.open();
    std::string target = normalize(path);
    const Commit *head = repo.findCommit(repository.headCommitId());

    StagingArea staging;
    storage.loadStaging(staging);
    bool committed = head != nullptr && head->getFiles().find(target) != nullptr;

    if (!committed && staging.find(target) == nullptr)
        throw VcsException("File is not tracked: " + path);

    storage.removeWorkingFile(target);
    stageMissing(target, head, staging);
    storage.saveStaging(staging);
}

std::string WorkspaceService::listFiles()
{
    Repository &repo = repository.open();
    const Commit *head = repo.findCommit(repository.headCommitId());

    StagingArea staging;
    storage.loadStaging(staging);

    AVLTree<bool> tracked;
    if (head != nullptr)
    {
        MyArrayList<std::string> committed = head->getFiles().keys();
        for (int i = 0; i < committed.size(); i++)
            tracked.insert(committed.get(i), true);
    }

    MyArrayList<std::string> staged = staging.paths();
    for (int i = 0; i < staged.size(); i++)
    {
        if (staging.find(staged.get(i))->getType() == ChangeType::Deleted)
            tracked.remove(staged.get(i));
        else
            tracked.insert(staged.get(i), true);
    }
    return joinLines(tracked.keys());
}

void WorkspaceService::restore(const std::string &path)
{
    Repository &repo = repository.open();
    std::string target = normalize(path);
    const Commit *head = repo.findCommit(repository.headCommitId());

    StagingArea staging;
    storage.loadStaging(staging);
    StagedEntry *entry = staging.find(target);

    if (entry != nullptr)
    {
        if (entry->getType() == ChangeType::Deleted)
            throw VcsException("Deletion is staged, run git restore --staged first");
        storage.writeWorkingFile(target, storage.readStagedFile(target));
        return;
    }

    TrackedFile *file = head == nullptr ? nullptr : head->getFiles().find(target);
    if (file == nullptr)
        throw VcsException("File is not tracked: " + path);
    storage.writeWorkingFile(target, storage.readCommitFile(file->getSourceCommitId(), target));
}

void WorkspaceService::unstage(const std::string &path)
{
    repository.open();
    std::string target = normalize(path);

    StagingArea staging;
    storage.loadStaging(staging);
    if (staging.find(target) == nullptr)
        throw VcsException("File is not staged: " + path);

    staging.remove(target);
    storage.removeStagedFile(target);
    storage.saveStaging(staging);
}

void WorkspaceService::requireClean()
{
    StatusReport report = status();
    if (report.getMergeInProgress())
        throw VcsException("Merge in progress, resolve the conflicts first");
    if (!report.getStaged().isEmpty() || !report.getModified().isEmpty() ||
        !report.getDeleted().isEmpty() || !report.getUntracked().isEmpty())
        throw VcsException("Working area is not clean, commit your changes first");
}

void WorkspaceService::stageCurrent(const std::string &path, const Commit *head, StagingArea &staging)
{
    if (storage.workingFileExists(path))
        stageFile(path, head, staging);
    else
        stageMissing(path, head, staging);
}

void WorkspaceService::applyVersion(const std::string &path, const TrackedFile *version, const Commit *head,
                                    StagingArea &staging)
{
    if (version == nullptr)
        storage.removeWorkingFile(path);
    else
        storage.writeWorkingFile(path, storage.readCommitFile(version->getSourceCommitId(), path));
    stageCurrent(path, head, staging);
}

void WorkspaceService::switchFiles(IRepositoryStorage &where, const Commit *from, const Commit *to)
{
    if (from != nullptr)
    {
        MyArrayList<std::string> old = from->getFiles().keys();
        for (int i = 0; i < old.size(); i++)
            where.removeWorkingFile(old.get(i));
    }

    MyArrayList<std::string> paths = to->getFiles().keys();
    for (int i = 0; i < paths.size(); i++)
    {
        TrackedFile *file = to->getFiles().find(paths.get(i));
        where.writeWorkingFile(file->getPath(), where.readCommitFile(file->getSourceCommitId(), file->getPath()));
    }
}

std::string WorkspaceService::statusText()
{
    StatusReport report = status();
    MyArrayList<std::string> lines;
    if (report.getBranch().empty())
        lines.add("HEAD detached at " + report.getDetachedCommitId());
    else
        lines.add("On branch " + report.getBranch());
    if (report.getMergeInProgress())
        lines.add("Merge in progress");

    const MyArrayList<std::string> *sections[4] = {&report.getStaged(), &report.getModified(), &report.getDeleted(), &report.getUntracked()};
    const std::string titles[4] = {"Staged", "Modified", "Deleted", "Untracked"};
    bool clean = true;
    for (int i = 0; i < 4; i++)
    {
        if (sections[i]->isEmpty())
            continue;
        clean = false;
        lines.add(titles[i] + ":");
        for (int j = 0; j < sections[i]->size(); j++)
            lines.add("    " + sections[i]->get(j));
    }
    if (clean)
        lines.add("Working area clean");
    return joinLines(lines);
}
