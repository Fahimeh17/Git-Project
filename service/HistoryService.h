#ifndef HISTORYSERVICE_H
#define HISTORYSERVICE_H

#include <string>
#include "datastructures/MyArrayList.h"
#include "service/RepositoryService.h"

class HistoryService
{
private:
    RepositoryService &repository;

    std::string formatTime(long long timestamp) const;
    std::string describe(const Commit &commit) const;

public:
    explicit HistoryService(RepositoryService &repository);

    std::string log();
    std::string show(const std::string &id);
    std::string search(const std::string &keyword);
    std::string searchPrefix(const std::string &prefix);
};

#endif
