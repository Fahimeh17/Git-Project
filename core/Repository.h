#ifndef REPOSITORY_H
#define REPOSITORY_H

#include <string>
#include "core/Commit.h"
#include "core/RefTable.h"
#include "core/VcsException.h"
#include "datastructures/BST.h"
#include "datastructures/BranchTree.h"
#include "datastructures/MyTrie.h"

class Repository
{
private:
    BST<Commit *> commits;
    BranchTree branches;
    RefTable refs;
    MyTrie messageWords;
    MyTrie branchNames;

    static std::string lower(const std::string &text)
    {
        std::string result = text;
        for (char &c : result)
            if (c >= 'A' && c <= 'Z')
                c = static_cast<char>(c - 'A' + 'a');
        return result;
    }

    static bool isWordLetter(char c)
    {
        unsigned char code = static_cast<unsigned char>(c);
        return code >= 128 || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
    }

public:
    Repository() {}
    Repository(const Repository &) = delete;
    Repository &operator=(const Repository &) = delete;

    ~Repository()
    {
        clear();
    }

    void indexMessage(const Commit &commit)
    {
        std::string message = lower(commit.getMessage()) + " ";
        std::string word;
        for (char c : message)
        {
            if (isWordLetter(c))
            {
                word += c;
            }
            else if (!word.empty())
            {
                messageWords.insert(word, commit.getId());
                word.clear();
            }
        }
    }

    void indexBranch(const std::string &name)
    {
        branchNames.insert(lower(name), name);
    }

    MyArrayList<std::string> commitsWithPrefix(const std::string &prefix) const
    {
        return messageWords.startingWith(lower(prefix));
    }

    MyArrayList<std::string> branchesWithPrefix(const std::string &prefix) const
    {
        return branchNames.startingWith(lower(prefix));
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
        messageWords.clear();
        branchNames.clear();
    }
};

#endif
