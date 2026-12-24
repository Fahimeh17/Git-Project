#ifndef HASHER_H
#define HASHER_H

#include <string>
#include "algorithms/IHasher.h"

class Hasher : public IHasher
{
private:
    static unsigned int rotateLeft(unsigned int value, int bits);
    static std::string sha1(const std::string &input);
    static std::string hashObject(const std::string &type, const std::string &content);

public:
    std::string hashBlob(const std::string &content) const override;
    std::string hashCommit(const Commit &commit) const override;
};

#endif
