#ifndef BRANCH_H
#define BRANCH_H

#include <string>

class Branch
{
private:
    std::string name;
    std::string parentName;
    std::string forkCommitId;
    std::string headCommitId;

public:
    Branch() {}

    const std::string &getName() const
    {
        return name;
    }

    void setName(const std::string &value)
    {
        name = value;
    }

    const std::string &getParentName() const
    {
        return parentName;
    }

    void setParentName(const std::string &value)
    {
        parentName = value;
    }

    const std::string &getForkCommitId() const
    {
        return forkCommitId;
    }

    void setForkCommitId(const std::string &value)
    {
        forkCommitId = value;
    }

    const std::string &getHeadCommitId() const
    {
        return headCommitId;
    }

    void setHeadCommitId(const std::string &value)
    {
        headCommitId = value;
    }
};

#endif
