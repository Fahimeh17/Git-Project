#ifndef BRANCHTREE_H
#define BRANCHTREE_H

#include <string>
#include "core/VcsException.h"
#include "datastructures/MyArrayList.h"
#include "datastructures/MyLinkedList.h"

class BranchTree
{
public:
    struct Node
    {
        std::string name;
        std::string forkCommitId;
        MyLinkedList<std::string> commits;
        Node *parent;
        Node *firstChild;
        Node *nextSibling;

        Node(const std::string &name, const std::string &forkCommitId, Node *parent)
            : name(name), forkCommitId(forkCommitId), parent(parent),
              firstChild(nullptr), nextSibling(nullptr) {}
    };

private:
    Node *root;

    Node *findFrom(Node *node, const std::string &name) const
    {
        if (node == nullptr)
            return nullptr;
        if (node->name == name)
            return node;
        Node *found = findFrom(node->firstChild, name);
        if (found != nullptr)
            return found;
        return findFrom(node->nextSibling, name);
    }

    void collect(Node *node, MyArrayList<std::string> &result) const
    {
        if (node == nullptr)
            return;
        result.add(node->name);
        collect(node->firstChild, result);
        collect(node->nextSibling, result);
    }

    void destroy(Node *node)
    {
        if (node == nullptr)
            return;
        destroy(node->firstChild);
        destroy(node->nextSibling);
        delete node;
    }

public:
    BranchTree() : root(nullptr) {}

    BranchTree(const BranchTree &) = delete;
    BranchTree &operator=(const BranchTree &) = delete;

    ~BranchTree()
    {
        destroy(root);
    }

    void addRoot(const std::string &name)
    {
        if (root != nullptr)
            throw VcsException("Root branch already exists");
        root = new Node(name, "", nullptr);
    }

    void addBranch(const std::string &name, const std::string &parentName, const std::string &forkCommitId)
    {
        if (find(name) != nullptr)
            throw VcsException("Branch already exists: " + name);
        Node *parent = find(parentName);
        if (parent == nullptr)
            throw VcsException("Branch not found: " + parentName);
        Node *node = new Node(name, forkCommitId, parent);
        node->nextSibling = parent->firstChild;
        parent->firstChild = node;
    }

    Node *find(const std::string &name) const
    {
        return findFrom(root, name);
    }

    Node *getRoot() const
    {
        return root;
    }

    MyArrayList<std::string> names() const
    {
        MyArrayList<std::string> result;
        collect(root, result);
        return result;
    }

    void clear()
    {
        destroy(root);
        root = nullptr;
    }
};

#endif
