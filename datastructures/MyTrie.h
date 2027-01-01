#ifndef MYTRIE_H
#define MYTRIE_H

#include <string>
#include "datastructures/MyArrayList.h"

class MyTrie
{
private:
    struct Node
    {
        char letter;
        Node *firstChild;
        Node *nextSibling;
        MyArrayList<std::string> values;

        explicit Node(char letter) : letter(letter), firstChild(nullptr), nextSibling(nullptr) {}
    };

    Node *root;

    Node *findChild(const Node *node, char letter) const
    {
        Node *child = node->firstChild;
        while (child != nullptr && child->letter != letter)
            child = child->nextSibling;
        return child;
    }

    void collect(const Node *node, MyArrayList<std::string> &result) const
    {
        for (int i = 0; i < node->values.size(); i++)
            result.add(node->values.get(i));
        for (const Node *child = node->firstChild; child != nullptr; child = child->nextSibling)
            collect(child, result);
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
    MyTrie() : root(new Node('\0')) {}

    MyTrie(const MyTrie &) = delete;
    MyTrie &operator=(const MyTrie &) = delete;

    ~MyTrie()
    {
        destroy(root);
    }

    void insert(const std::string &word, const std::string &value)
    {
        Node *node = root;
        for (char letter : word)
        {
            Node *child = findChild(node, letter);
            if (child == nullptr)
            {
                child = new Node(letter);
                child->nextSibling = node->firstChild;
                node->firstChild = child;
            }
            node = child;
        }
        if (node->values.isEmpty() || node->values.get(node->values.size() - 1) != value)
            node->values.add(value);
    }

    MyArrayList<std::string> startingWith(const std::string &prefix) const
    {
        MyArrayList<std::string> result;
        const Node *node = root;
        for (char letter : prefix)
        {
            node = findChild(node, letter);
            if (node == nullptr)
                return result;
        }
        collect(node, result);
        return result;
    }

    void clear()
    {
        destroy(root);
        root = new Node('\0');
    }
};

#endif
