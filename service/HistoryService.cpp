#include "service/HistoryService.h"

#include <ctime>
#include "core/VcsException.h"
#include "service/TextLines.h"
#include "datastructures/MyHashMap.h"
#include "datastructures/MyPriorityQueue.h"

namespace
{
struct Match
{
    int score;
    const Commit *commit;

    Match() : score(0), commit(nullptr) {}
    Match(int score, const Commit *commit) : score(score), commit(commit) {}
};

bool newer(const Commit *const &first, const Commit *const &second)
{
    return first->getTimestamp() > second->getTimestamp();
}

bool moreRelevant(const Match &first, const Match &second)
{
    if (first.score != second.score)
        return first.score > second.score;
    return first.commit->getTimestamp() > second.commit->getTimestamp();
}
}

HistoryService::HistoryService(RepositoryService &repository) : repository(repository) {}

std::string HistoryService::formatTime(long long timestamp) const
{
    std::time_t seconds = static_cast<std::time_t>(timestamp / 1000);
    char buffer[32];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", std::localtime(&seconds));
    return buffer;
}

std::string HistoryService::describe(const Commit &commit) const
{
    return "commit " + commit.getId() + "\n    " + commit.getAuthorName() + " <" + commit.getAuthorEmail() + ">  " +
           formatTime(commit.getTimestamp()) + "\n    " + commit.getMessage();
}

std::string HistoryService::log()
{
    Repository &repo = repository.open();
    MyArrayList<std::string> lines;
    std::string branch = repository.currentBranch();

    if (branch.empty())
    {
        std::string id = repository.headCommitId();
        while (!id.empty())
        {
            Commit *commit = repo.findCommit(id);
            if (commit == nullptr)
                throw VcsException("Missing commit: " + id);
            lines.add(describe(*commit));
            id = commit->getParentHash();
        }
    }
    else
    {
        BranchTree::Node *node = repo.getBranches().find(branch);
        std::string stopId;
        bool first = true;
        while (node != nullptr)
        {
            auto item = node->commits.getTail();
            if (!first)
                while (item != nullptr && item->value != stopId)
                    item = item->prev;

            if (first || item != nullptr)
            {
                for (; item != nullptr; item = item->prev)
                    lines.add(describe(*repo.findCommit(item->value)));
                stopId = node->forkCommitId;
                first = false;
            }
            node = node->parent;
        }
    }

    if (lines.isEmpty())
        lines.add("No commits yet");
    return joinLines(lines);
}

std::string HistoryService::show(const std::string &id)
{
    Commit *commit = repository.resolveCommit(id);
    if (commit == nullptr)
        throw VcsException("Commit not found: " + id);

    MyArrayList<std::string> lines;
    lines.add(describe(*commit));

    const Commit *parent = repository.open().findCommit(commit->getParentHash());
    MyArrayList<std::string> paths = commit->getFiles().keys();
    for (int i = 0; i < paths.size(); i++)
    {
        if (commit->getFiles().find(paths.get(i))->getSourceCommitId() != commit->getId())
            continue;
        bool existed = parent != nullptr && parent->getFiles().find(paths.get(i)) != nullptr;
        lines.add((existed ? "modified: " : "new:      ") + paths.get(i));
    }
    if (parent != nullptr)
    {
        MyArrayList<std::string> old = parent->getFiles().keys();
        for (int i = 0; i < old.size(); i++)
            if (commit->getFiles().find(old.get(i)) == nullptr)
                lines.add("deleted:  " + old.get(i));
    }
    return joinLines(lines);
}

std::string HistoryService::search(const std::string &keyword)
{
    if (keyword.empty())
        throw VcsException("Keyword cannot be empty");

    Repository &repo = repository.open();
    MyArrayList<Commit *> all = repo.allCommits();
    MyPriorityQueue<Match> queue(moreRelevant);

    for (int i = 0; i < all.size(); i++)
    {
        int score = 0;
        std::size_t position = all.get(i)->getMessage().find(keyword);
        while (position != std::string::npos)
        {
            score++;
            position = all.get(i)->getMessage().find(keyword, position + keyword.size());
        }
        if (score > 0)
            queue.push(Match(score, all.get(i)));
    }

    MyArrayList<std::string> lines;
    while (!queue.isEmpty())
        lines.add(describe(*queue.pop().commit));
    if (lines.isEmpty())
        lines.add("No matching commits");
    return joinLines(lines);
}

std::string HistoryService::searchPrefix(const std::string &prefix)
{
    if (prefix.empty())
        throw VcsException("Prefix cannot be empty");

    Repository &repo = repository.open();
    MyArrayList<std::string> lines;

    MyArrayList<std::string> names = repo.branchesWithPrefix(prefix);
    if (!names.isEmpty())
        lines.add("Branches:");
    for (int i = 0; i < names.size(); i++)
        lines.add("    " + names.get(i));

    MyArrayList<std::string> ids = repo.commitsWithPrefix(prefix);
    MyHashMap<bool> seen;
    MyPriorityQueue<const Commit *> queue(newer);
    for (int i = 0; i < ids.size(); i++)
    {
        if (seen.containsKey(ids.get(i)))
            continue;
        seen.put(ids.get(i), true);
        queue.push(repo.requireCommit(ids.get(i)));
    }

    if (!queue.isEmpty())
        lines.add("Commits:");
    while (!queue.isEmpty())
    {
        const Commit *commit = queue.pop();
        lines.add("    " + commit->getId() + "  " + commit->getMessage());
    }

    if (lines.isEmpty())
        lines.add("No matches");
    return joinLines(lines);
}
