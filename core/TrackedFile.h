#ifndef TRACKEDFILE_H
#define TRACKEDFILE_H

#include <string>

struct TrackedFile
{
    std::string path;
    std::string hash;
    std::string sourceCommitId;

    TrackedFile() {}

    TrackedFile(const std::string &path, const std::string &hash, const std::string &sourceCommitId)
        : path(path), hash(hash), sourceCommitId(sourceCommitId) {}
};

#endif
