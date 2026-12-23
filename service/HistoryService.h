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

    MyArrayList<std::string> log();
    MyArrayList<std::string> show(const std::string &id);
    MyArrayList<std::string> search(const std::string &keyword);
};

#endif
