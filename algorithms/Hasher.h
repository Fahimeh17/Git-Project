#ifndef HASHER_H
#define HASHER_H

#include <string>
#include "core/Commit.h"

class Hasher
{
private:
    static unsigned int rotateLeft(unsigned int value, int bits);
    static std::string sha1(const std::string &input);
    static std::string hashObject(const std::string &type, const std::string &content);

public:
    static std::string hashBlob(const std::string &content);
    static std::string hashCommit(const Commit &commit);
};

#endif
