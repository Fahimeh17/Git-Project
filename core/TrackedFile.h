#ifndef TRACKEDFILE_H
#define TRACKEDFILE_H

#include <string>

class TrackedFile
{
private:
    std::string path;
    std::string hash;
    std::string sourceCommitId;

public:
    TrackedFile() {}

    TrackedFile(const std::string &path, const std::string &hash, const std::string &sourceCommitId)
        : path(path), hash(hash), sourceCommitId(sourceCommitId) {}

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

    const std::string &getSourceCommitId() const
    {
        return sourceCommitId;
    }

    void setSourceCommitId(const std::string &value)
    {
        sourceCommitId = value;
    }
};

#endif
