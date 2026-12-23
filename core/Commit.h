#ifndef COMMIT_H
#define COMMIT_H

#include <string>
#include "core/TrackedFile.h"
#include "datastructures/AVLTree.h"

struct Commit
{
    std::string id;
    std::string parentHash;
    std::string authorName;
    std::string authorEmail;
    long long timestamp;
    std::string message;
    AVLTree<TrackedFile> files;

    Commit() : timestamp(0) {}
};

#endif
