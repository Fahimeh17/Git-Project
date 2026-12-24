#ifndef COMMIT_H
#define COMMIT_H

#include <string>
#include "core/TrackedFile.h"
#include "datastructures/AVLTree.h"

class Commit
{
private:
    std::string id;
    std::string parentHash;
    std::string authorName;
    std::string authorEmail;
    long long timestamp;
    std::string message;
    AVLTree<TrackedFile> files;

public:
    Commit() : timestamp(0) {}

    const std::string &getId() const
    {
        return id;
    }

    void setId(const std::string &value)
    {
        id = value;
    }

    const std::string &getParentHash() const
    {
        return parentHash;
    }

    void setParentHash(const std::string &value)
    {
        parentHash = value;
    }

    const std::string &getAuthorName() const
    {
        return authorName;
    }

    void setAuthorName(const std::string &value)
    {
        authorName = value;
    }

    const std::string &getAuthorEmail() const
    {
        return authorEmail;
    }

    void setAuthorEmail(const std::string &value)
    {
        authorEmail = value;
    }

    long long getTimestamp() const
    {
        return timestamp;
    }

    void setTimestamp(long long value)
    {
        timestamp = value;
    }

    const std::string &getMessage() const
    {
        return message;
    }

    void setMessage(const std::string &value)
    {
        message = value;
    }

    void setFiles(const AVLTree<TrackedFile> &value)
    {
        files = value;
    }

    AVLTree<TrackedFile> &getFiles()
    {
        return files;
    }

    const AVLTree<TrackedFile> &getFiles() const
    {
        return files;
    }
};

#endif
