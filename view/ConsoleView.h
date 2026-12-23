#ifndef CONSOLEVIEW_H
#define CONSOLEVIEW_H

#include <string>
#include "datastructures/MyArrayList.h"
#include "service/BranchService.h"
#include "service/CommitService.h"
#include "service/HistoryService.h"
#include "service/MergeService.h"
#include "service/RemoteService.h"
#include "service/RepositoryService.h"
#include "service/WorkspaceService.h"

class ConsoleView
{
private:
    RepositoryService &repository;
    WorkspaceService &workspace;
    CommitService &commits;
    HistoryService &history;
    BranchService &branches;
    MergeService &merges;
    RemoteService &remotes;

    void executePullRequest(const MyArrayList<std::string> &words);

    MyArrayList<std::string> split(const std::string &line) const;
    void execute(const MyArrayList<std::string> &words);
    void printHelp() const;
    void printLines(const MyArrayList<std::string> &lines) const;
    void printStatus(const StatusReport &report) const;
    void printSection(const std::string &title, const MyArrayList<std::string> &items) const;

public:
    ConsoleView(RepositoryService &repository, WorkspaceService &workspace, CommitService &commits,
                HistoryService &history, BranchService &branches, MergeService &merges,
                RemoteService &remotes);
    void run();
};

#endif
