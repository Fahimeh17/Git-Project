#ifndef BST_H
#define BST_H

#include <string>
#include "datastructures/MyArrayList.h"

template <typename V>
class BST
{
private:
    struct Node
    {
        std::string key;
        V value;
        Node *left;
        Node *right;

        Node(const std::string &key, const V &value)
            : key(key), value(value), left(nullptr), right(nullptr) {}
    };

    Node *root;
    int count;

    Node *removeNode(Node *node, const std::string &key)
    {
        if (node == nullptr)
            return nullptr;
        if (key < node->key)
            node->left = removeNode(node->left, key);
        else if (key > node->key)
            node->right = removeNode(node->right, key);
        else if (node->left != nullptr && node->right != nullptr)
        {
            Node *next = node->right;
            while (next->left != nullptr)
                next = next->left;
            node->key = next->key;
            node->value = next->value;
            node->right = removeNode(node->right, node->key);
        }
        else
        {
            Node *child = node->left != nullptr ? node->left : node->right;
            delete node;
            count--;
            return child;
        }
        return node;
    }

    void collect(Node *node, MyArrayList<V> &result) const
    {
        if (node == nullptr)
            return;
        collect(node->left, result);
        result.add(node->value);
        collect(node->right, result);
    }

    void destroy(Node *node)
    {
        if (node == nullptr)
            return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

public:
    BST() : root(nullptr), count(0) {}

    BST(const BST &) = delete;
    BST &operator=(const BST &) = delete;

    ~BST()
    {
        destroy(root);
    }

    void insert(const std::string &key, const V &value)
    {
        Node **link = &root;
        while (*link != nullptr)
        {
            if (key == (*link)->key)
            {
                (*link)->value = value;
                return;
            }
            link = key < (*link)->key ? &(*link)->left : &(*link)->right;
        }
        *link = new Node(key, value);
        count++;
    }

    V *find(const std::string &key)
    {
        Node *node = root;
        while (node != nullptr)
        {
            if (key == node->key)
                return &node->value;
            node = key < node->key ? node->left : node->right;
        }
        return nullptr;
    }

    void remove(const std::string &key)
    {
        root = removeNode(root, key);
    }

    MyArrayList<V> values() const
    {
        MyArrayList<V> result;
        collect(root, result);
        return result;
    }

    void clear()
    {
        destroy(root);
        root = nullptr;
        count = 0;
    }

    int size() const
    {
        return count;
    }
};

#endif
