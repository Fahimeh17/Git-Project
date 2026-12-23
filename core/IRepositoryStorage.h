#ifndef IREPOSITORYSTORAGE_H
#define IREPOSITORYSTORAGE_H

#include <string>
#include "core/Config.h"

class IRepositoryStorage
{
public:
    virtual ~IRepositoryStorage() {}
    virtual bool exists() const = 0;
    virtual void createRepository() = 0;
    virtual std::string repositoryPath() const = 0;
    virtual Config loadConfig() const = 0;
    virtual void saveConfig(const Config &config) = 0;
};

#endif
