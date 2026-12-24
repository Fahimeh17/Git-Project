#ifndef REPOSITORY_H
#define REPOSITORY_H

#include <string>
#include "core/Commit.h"
#include "core/RefTable.h"
#include "core/VcsException.h"
#include "datastructures/BST.h"
#include "datastructures/BranchTree.h"

class Repository
{
private:
    BST<Commit *> commits;
    BranchTree branches;
    RefTable refs;

public:
    Repository() {}
    Repository(const Repository &) = delete;
    Repository &operator=(const Repository &) = delete;

    ~Repository()
    {
        clear();
    }

    BranchTree &getBranches()
    {
        return branches;
    }

    RefTable &getRefs()
    {
        return refs;
    }

    void addCommit(Commit *commit)
    {
        commits.insert(commit->getId(), commit);
    }

    Commit *findCommit(const std::string &id)
    {
        Commit **found = commits.find(id);
        return found == nullptr ? nullptr : *found;
    }

    Commit *requireCommit(const std::string &id)
    {
        Commit *commit = findCommit(id);
        if (commit == nullptr)
            throw VcsException("Missing commit: " + id);
        return commit;
    }

    MyArrayList<Commit *> allCommits() const
    {
        return commits.values();
    }

    void clear()
    {
        MyArrayList<Commit *> all = commits.values();
        for (int i = 0; i < all.size(); i++)
            delete all.get(i);
        commits.clear();
        branches.clear();
        refs.clear();
    }
};

#endif
