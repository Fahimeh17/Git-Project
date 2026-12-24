#ifndef IHASHER_H
#define IHASHER_H

#include <string>
#include "core/Commit.h"

class IHasher
{
public:
    virtual ~IHasher() {}
    virtual std::string hashBlob(const std::string &content) const = 0;
    virtual std::string hashCommit(const Commit &commit) const = 0;
};

#endif
