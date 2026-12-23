#ifndef MYLINKEDLIST_H
#define MYLINKEDLIST_H

#include "core/VcsException.h"

template <typename T>
class MyLinkedList
{
public:
    struct Node
    {
        T value;
        Node *prev;
        Node *next;

        Node(const T &value) : value(value), prev(nullptr), next(nullptr) {}
    };

private:
    Node *head;
    Node *tail;
    int count;

public:
    MyLinkedList() : head(nullptr), tail(nullptr), count(0) {}

    MyLinkedList(const MyLinkedList &) = delete;
    MyLinkedList &operator=(const MyLinkedList &) = delete;

    ~MyLinkedList()
    {
        clear();
    }

    void addLast(const T &value)
    {
        Node *node = new Node(value);
        if (tail == nullptr)
        {
            head = node;
            tail = node;
        }
        else
        {
            node->prev = tail;
            tail->next = node;
            tail = node;
        }
        count++;
    }

    void removeLast()
    {
        if (tail == nullptr)
            throw VcsException("List is empty");
        Node *old = tail;
        tail = tail->prev;
        if (tail == nullptr)
            head = nullptr;
        else
            tail->next = nullptr;
        delete old;
        count--;
    }

    void clear()
    {
        while (tail != nullptr)
            removeLast();
    }

    Node *getHead() const
    {
        return head;
    }

    Node *getTail() const
    {
        return tail;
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
