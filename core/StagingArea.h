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

class StagedEntry
{
private:
    std::string path;
    std::string hash;
    ChangeType type;

public:
    StagedEntry() : type(ChangeType::Added) {}

    StagedEntry(const std::string &path, const std::string &hash, ChangeType type)
        : path(path), hash(hash), type(type) {}

    const std::string &getPath() const
    {
        return path;
    }

    void setPath(const std::string &value)
    {
        path = value;
    }

    const std::string &getHash() const
    {
        return hash;
    }

    void setHash(const std::string &value)
    {
        hash = value;
    }

    ChangeType getType() const
    {
        return type;
    }

    void setType(ChangeType value)
    {
        type = value;
    }
};

class StagingArea
{
private:
    AVLTree<StagedEntry> entries;

public:
    void put(const StagedEntry &entry)
    {
        entries.insert(entry.getPath(), entry);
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
