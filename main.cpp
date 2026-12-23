#include <iostream>
#include <string>
#include "service/RepositoryService.h"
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
    ConsoleView view(repository);
    view.run();
    return 0;
}
