#ifndef MERGESTATE_H
#define MERGESTATE_H

#include <string>
#include "datastructures/MyArrayList.h"

struct MergeState
{
    std::string sourceBranch;
    std::string baseCommitId;
    std::string sourceCommitId;
    MyArrayList<std::string> conflicts;
};

#endif
