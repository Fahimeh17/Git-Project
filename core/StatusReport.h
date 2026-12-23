#ifndef STATUSREPORT_H
#define STATUSREPORT_H

#include <string>
#include "datastructures/MyArrayList.h"

struct StatusReport
{
    std::string branch;
    std::string detachedCommitId;
    bool mergeInProgress;
    MyArrayList<std::string> staged;
    MyArrayList<std::string> modified;
    MyArrayList<std::string> deleted;
    MyArrayList<std::string> untracked;

    StatusReport() : mergeInProgress(false) {}
};

#endif
