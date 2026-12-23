#include <iostream>
#include <string>
#include "datastructures/MyArrayList.h"
#include "datastructures/MyLinkedList.h"
#include "datastructures/MyHashMap.h"

int main()
{
    MyArrayList<std::string> files;
    for (int i = 0; i < 20; i++)
        files.add("file" + std::to_string(i));
    files.removeAt(0);
    std::cout << files.size() << " " << files.get(0) << std::endl;

    MyLinkedList<std::string> commits;
    commits.addLast("c1");
    commits.addLast("c2");
    commits.addLast("c3");
    commits.removeLast();
    for (auto node = commits.getTail(); node != nullptr; node = node->prev)
        std::cout << node->value << " ";
    std::cout << std::endl;

    MyHashMap<std::string> refs;
    for (int i = 0; i < 40; i++)
        refs.put("branch" + std::to_string(i), "id" + std::to_string(i));
    refs.put("branch5", "new");
    refs.remove("branch0");
    std::cout << refs.size() << " " << refs.get("branch5") << std::endl;

    try
    {
        refs.get("nothing");
    }
    catch (const VcsException &error)
    {
        std::cout << error.what() << std::endl;
    }
    return 0;
}
