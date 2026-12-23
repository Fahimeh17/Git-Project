#include <iostream>
#include <string>
#include "service/CommitService.h"
#include "service/RepositoryService.h"
#include "service/WorkspaceService.h"
#include "storage/FileManager.h"
#include "storage/RepositoryStorage.h"
#include "view/ConsoleView.h"

int main(int argc, char *argv[])
{
    std::string workingArea = argc > 1 ? argv[1] : ".";

    FileManager files;
    if (!files.isDirectory(workingArea))
    {
        std::cout << "Error: folder not found: " << workingArea << std::endl;
        return 1;
    }

    RepositoryStorage storage(workingArea);
    RepositoryService repository(storage);
    WorkspaceService workspace(storage, repository);
    CommitService commits(storage, repository);
    ConsoleView view(repository, workspace, commits);
    view.run();
    return 0;
}
