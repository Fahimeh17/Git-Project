#include <iostream>
#include "algorithms/Hasher.h"
#include "core/Branch.h"
#include "core/Config.h"
#include "core/StagingArea.h"

int main()
{
    std::cout << Hasher::hashBlob("") << std::endl;
    std::cout << Hasher::hashBlob("hello\n") << std::endl;

    StagingArea staging;
    staging.put(StagedEntry("b.txt", Hasher::hashBlob("b"), ChangeType::Added));
    staging.put(StagedEntry("a.txt", Hasher::hashBlob("a"), ChangeType::Added));
    std::cout << staging.paths().get(0) << std::endl;

    Commit commit;
    commit.message = "first";
    commit.files.insert("a.txt", TrackedFile("a.txt", Hasher::hashBlob("a"), ""));
    std::cout << Hasher::hashCommit(commit).size() << std::endl;
    return 0;
}
