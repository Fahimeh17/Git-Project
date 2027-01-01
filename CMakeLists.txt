cmake_minimum_required(VERSION 3.16)
project(MyGit CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(MyGit
    main.cpp
    algorithms/Hasher.cpp
    storage/FileManager.cpp
    storage/RepositoryStorage.cpp
    service/RepositoryService.cpp
    service/WorkspaceService.cpp
    service/CommitService.cpp
    service/HistoryService.cpp
    service/BranchService.cpp
    service/MergeService.cpp
    service/RemoteService.cpp
    service/ResetService.cpp
    algorithms/DiffEngine.cpp
    view/ConsoleView.cpp
)
target_include_directories(MyGit PRIVATE ${CMAKE_SOURCE_DIR})
