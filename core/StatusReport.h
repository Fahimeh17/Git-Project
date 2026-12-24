#ifndef STATUSREPORT_H
#define STATUSREPORT_H

#include <string>
#include "datastructures/MyArrayList.h"

class StatusReport
{
private:
    std::string branch;
    std::string detachedCommitId;
    bool mergeInProgress;
    MyArrayList<std::string> staged;
    MyArrayList<std::string> modified;
    MyArrayList<std::string> deleted;
    MyArrayList<std::string> untracked;

public:
    StatusReport() : mergeInProgress(false) {}

    const std::string &getBranch() const
    {
        return branch;
    }

    void setBranch(const std::string &value)
    {
        branch = value;
    }

    const std::string &getDetachedCommitId() const
    {
        return detachedCommitId;
    }

    void setDetachedCommitId(const std::string &value)
    {
        detachedCommitId = value;
    }

    bool getMergeInProgress() const
    {
        return mergeInProgress;
    }

    void setMergeInProgress(bool value)
    {
        mergeInProgress = value;
    }

    MyArrayList<std::string> &getStaged()
    {
        return staged;
    }

    const MyArrayList<std::string> &getStaged() const
    {
        return staged;
    }

    MyArrayList<std::string> &getModified()
    {
        return modified;
    }

    const MyArrayList<std::string> &getModified() const
    {
        return modified;
    }

    MyArrayList<std::string> &getDeleted()
    {
        return deleted;
    }

    const MyArrayList<std::string> &getDeleted() const
    {
        return deleted;
    }

    MyArrayList<std::string> &getUntracked()
    {
        return untracked;
    }

    const MyArrayList<std::string> &getUntracked() const
    {
        return untracked;
    }
};

#endif
