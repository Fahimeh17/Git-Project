#ifndef REPOSITORY_H
#define REPOSITORY_H

#include <string>
#include "core/Commit.h"
#include "datastructures/BST.h"
#include "datastructures/BranchTree.h"
#include "datastructures/MyHashMap.h"

class Repository
{
private:
    BST<Commit *> commits;

public:
    BranchTree branches;
    MyHashMap<std::string> refs;

    Repository() {}
    Repository(const Repository &) = delete;
    Repository &operator=(const Repository &) = delete;

    ~Repository()
    {
        clear();
    }

    void addCommit(Commit *commit)
    {
        commits.insert(commit->id, commit);
    }

    Commit *findCommit(const std::string &id)
    {
        Commit **found = commits.find(id);
        return found == nullptr ? nullptr : *found;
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
