#ifndef BRANCH_H
#define BRANCH_H

#include <string>

struct Branch
{
    std::string name;
    std::string parentName;
    std::string forkCommitId;
    std::string headCommitId;
};

#endif
