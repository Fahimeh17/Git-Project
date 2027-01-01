#ifndef CONSOLEVIEW_H
#define CONSOLEVIEW_H

#include <string>
#include "service/BranchService.h"
#include "service/CommitService.h"
#include "service/HistoryService.h"
#include "service/MergeService.h"
#include "service/RemoteService.h"
#include "service/RepositoryService.h"
#include "service/ResetService.h"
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
    ResetService &resets;

    bool confirm() const;

    void executePullRequest(const std::string words[], int count);

    static const int maxWords = 8;

    int split(const std::string &line, std::string words[]) const;
    void execute(const std::string words[], int count);
    void printHelp() const;

public:
    ConsoleView(RepositoryService &repository, WorkspaceService &workspace, CommitService &commits,
                HistoryService &history, BranchService &branches, MergeService &merges,
                RemoteService &remotes, ResetService &resets);
    void run();
};

#endif
