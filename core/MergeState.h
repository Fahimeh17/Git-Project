#ifndef MERGESTATE_H
#define MERGESTATE_H

#include <string>
#include "core/Conflict.h"
#include "datastructures/MyArrayList.h"

class MergeState
{
private:
    std::string sourceBranch;
    std::string baseCommitId;
    std::string sourceCommitId;
    MyArrayList<Conflict> conflicts;

public:
    MergeState() {}

    const std::string &getSourceBranch() const
    {
        return sourceBranch;
    }

    void setSourceBranch(const std::string &value)
    {
        sourceBranch = value;
    }

    const std::string &getBaseCommitId() const
    {
        return baseCommitId;
    }

    void setBaseCommitId(const std::string &value)
    {
        baseCommitId = value;
    }

    const std::string &getSourceCommitId() const
    {
        return sourceCommitId;
    }

    void setSourceCommitId(const std::string &value)
    {
        sourceCommitId = value;
    }

    void addConflict(const std::string &path)
    {
        conflicts.add(Conflict(path, "", ""));
    }

    bool hasConflicts() const
    {
        return !conflicts.isEmpty();
    }

    int conflictCount() const
    {
        return conflicts.size();
    }

    const std::string &conflictPath(int index) const
    {
        return conflicts.get(index).getPath();
    }

    void removeConflict(int index)
    {
        conflicts.removeAt(index);
    }

    MyArrayList<Conflict> &getConflicts()
    {
        return conflicts;
    }

    const MyArrayList<Conflict> &getConflicts() const
    {
        return conflicts;
    }
};

#endif
