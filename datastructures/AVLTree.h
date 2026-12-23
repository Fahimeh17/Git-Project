#ifndef AVLTREE_H
#define AVLTREE_H

#include <string>
#include "datastructures/MyArrayList.h"

template <typename V>
class AVLTree
{
private:
    struct Node
    {
        std::string key;
        V value;
        Node *left;
        Node *right;
        int height;

        Node(const std::string &key, const V &value)
            : key(key), value(value), left(nullptr), right(nullptr), height(1) {}
    };

    Node *root;
    int count;

    int heightOf(Node *node) const
    {
        return node == nullptr ? 0 : node->height;
    }

    void updateHeight(Node *node)
    {
        int left = heightOf(node->left);
        int right = heightOf(node->right);
        node->height = 1 + (left > right ? left : right);
    }

    int balanceOf(Node *node) const
    {
        return heightOf(node->left) - heightOf(node->right);
    }

    Node *rotateRight(Node *node)
    {
        Node *top = node->left;
        node->left = top->right;
        top->right = node;
        updateHeight(node);
        updateHeight(top);
        return top;
    }

    Node *rotateLeft(Node *node)
    {
        Node *top = node->right;
        node->right = top->left;
        top->left = node;
        updateHeight(node);
        updateHeight(top);
        return top;
    }

    Node *balance(Node *node)
    {
        updateHeight(node);
        if (balanceOf(node) > 1)
        {
            if (balanceOf(node->left) < 0)
                node->left = rotateLeft(node->left);
            return rotateRight(node);
        }
        if (balanceOf(node) < -1)
        {
            if (balanceOf(node->right) > 0)
                node->right = rotateRight(node->right);
            return rotateLeft(node);
        }
        return node;
    }

    Node *insertNode(Node *node, const std::string &key, const V &value)
    {
        if (node == nullptr)
        {
            count++;
            return new Node(key, value);
        }
        if (key < node->key)
            node->left = insertNode(node->left, key, value);
        else if (key > node->key)
            node->right = insertNode(node->right, key, value);
        else
        {
            node->value = value;
            return node;
        }
        return balance(node);
    }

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
        return balance(node);
    }

    Node *copyNode(Node *node) const
    {
        if (node == nullptr)
            return nullptr;
        Node *result = new Node(node->key, node->value);
        result->height = node->height;
        result->left = copyNode(node->left);
        result->right = copyNode(node->right);
        return result;
    }

    void collectKeys(Node *node, MyArrayList<std::string> &result) const
    {
        if (node == nullptr)
            return;
        collectKeys(node->left, result);
        result.add(node->key);
        collectKeys(node->right, result);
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
    AVLTree() : root(nullptr), count(0) {}

    AVLTree(const AVLTree &other) : root(other.copyNode(other.root)), count(other.count) {}

    AVLTree &operator=(const AVLTree &other)
    {
        if (this != &other)
        {
            destroy(root);
            root = copyNode(other.root);
            count = other.count;
        }
        return *this;
    }

    ~AVLTree()
    {
        destroy(root);
    }

    void insert(const std::string &key, const V &value)
    {
        root = insertNode(root, key, value);
    }

    void remove(const std::string &key)
    {
        root = removeNode(root, key);
    }

    V *find(const std::string &key) const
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

    MyArrayList<std::string> keys() const
    {
        MyArrayList<std::string> result;
        collectKeys(root, result);
        return result;
    }

    void clear()
    {
        destroy(root);
        root = nullptr;
        count = 0;
    }

    int height() const
    {
        return heightOf(root);
    }

    int size() const
    {
        return count;
    }

    bool isEmpty() const
    {
        return count == 0;
    }
};

#endif
