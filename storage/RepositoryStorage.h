#ifndef REPOSITORYSTORAGE_H
#define REPOSITORYSTORAGE_H

#include <string>
#include "core/IRepositoryStorage.h"
#include "storage/FileManager.h"

class RepositoryStorage : public IRepositoryStorage
{
private:
    std::string root;
    FileManager files;

public:
    explicit RepositoryStorage(const std::string &workingArea);

    bool exists() const override;
    void createRepository() override;
    std::string repositoryPath() const override;
    Config loadConfig() const override;
    void saveConfig(const Config &config) override;
};

#endif
