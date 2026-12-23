#ifndef STORAGEEXCEPTION_H
#define STORAGEEXCEPTION_H

#include <string>
#include "core/VcsException.h"

class StorageException : public VcsException
{
public:
    explicit StorageException(const std::string &message) : VcsException(message) {}
};

#endif
