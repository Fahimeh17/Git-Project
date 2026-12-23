#ifndef CONSOLEVIEW_H
#define CONSOLEVIEW_H

#include <string>
#include "datastructures/MyArrayList.h"
#include "service/CommitService.h"
#include "service/RepositoryService.h"
#include "service/WorkspaceService.h"

class ConsoleView
{
private:
    RepositoryService &repository;
    WorkspaceService &workspace;
    CommitService &commits;

    MyArrayList<std::string> split(const std::string &line) const;
    void execute(const MyArrayList<std::string> &words);
    void printHelp() const;
    void printStatus(const StatusReport &report) const;
    void printSection(const std::string &title, const MyArrayList<std::string> &items) const;

public:
    ConsoleView(RepositoryService &repository, WorkspaceService &workspace, CommitService &commits);
    void run();
};

#endif
