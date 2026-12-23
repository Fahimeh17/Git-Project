#include <iostream>
#include <string>
#include "datastructures/BST.h"
#include "datastructures/AVLTree.h"
#include "datastructures/MyPriorityQueue.h"
#include "datastructures/BranchTree.h"

bool bigger(const int &first, const int &second)
{
    return first > second;
}

int main()
{
    BST<int> commits;
    commits.insert("m", 1);
    commits.insert("c", 2);
    commits.insert("x", 3);
    commits.remove("m");
    std::cout << commits.size() << " " << *commits.find("x") << std::endl;

    AVLTree<int> files;
    for (int i = 100; i < 200; i++)
        files.insert("file" + std::to_string(i), i);
    for (int i = 100; i < 150; i++)
        files.remove("file" + std::to_string(i));
    std::cout << files.size() << " " << files.keys().get(0) << " " << (files.height() <= 7) << std::endl;

    MyPriorityQueue<int> queue(bigger);
    queue.push(3);
    queue.push(9);
    queue.push(1);
    queue.push(5);
    while (!queue.isEmpty())
        std::cout << queue.pop() << " ";
    std::cout << std::endl;

    BranchTree branches;
    branches.addRoot("main");
    branches.addBranch("feature", "main", "c1");
    branches.addBranch("test", "feature", "c2");
    MyArrayList<std::string> names = branches.names();
    for (int i = 0; i < names.size(); i++)
        std::cout << names.get(i) << " ";
    std::cout << std::endl;
    return 0;
}
