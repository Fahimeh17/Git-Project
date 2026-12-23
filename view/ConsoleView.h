#ifndef CONSOLEVIEW_H
#define CONSOLEVIEW_H

#include <string>
#include "datastructures/MyArrayList.h"
#include "service/RepositoryService.h"

class ConsoleView
{
private:
    RepositoryService &repository;

    MyArrayList<std::string> split(const std::string &line) const;
    void execute(const MyArrayList<std::string> &words);
    void printHelp() const;

public:
    explicit ConsoleView(RepositoryService &repository);
    void run();
};

#endif
