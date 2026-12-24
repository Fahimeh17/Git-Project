#ifndef REFTABLE_H
#define REFTABLE_H

#include <string>
#include "datastructures/MyHashMap.h"

class RefTable
{
private:
    MyHashMap<std::string> heads;

public:
    void setHead(const std::string &branch, const std::string &commitId)
    {
        heads.put(branch, commitId);
    }

    std::string headOf(const std::string &branch) const
    {
        return heads.get(branch);
    }

    void clear()
    {
        heads.clear();
    }
};

#endif
