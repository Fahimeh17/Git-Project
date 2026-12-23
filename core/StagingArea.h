#ifndef STAGINGAREA_H
#define STAGINGAREA_H

#include <string>
#include "datastructures/AVLTree.h"

enum class ChangeType
{
    Added,
    Modified,
    Deleted
};

struct StagedEntry
{
    std::string path;
    std::string hash;
    ChangeType type;

    StagedEntry() : type(ChangeType::Added) {}

    StagedEntry(const std::string &path, const std::string &hash, ChangeType type)
        : path(path), hash(hash), type(type) {}
};

class StagingArea
{
private:
    AVLTree<StagedEntry> entries;

public:
    void put(const StagedEntry &entry)
    {
        entries.insert(entry.path, entry);
    }

    void remove(const std::string &path)
    {
        entries.remove(path);
    }

    StagedEntry *find(const std::string &path) const
    {
        return entries.find(path);
    }

    MyArrayList<std::string> paths() const
    {
        return entries.keys();
    }

    bool isEmpty() const
    {
        return entries.isEmpty();
    }

    void clear()
    {
        entries.clear();
    }
};

#endif
