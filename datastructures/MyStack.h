#ifndef MYSTACK_H
#define MYSTACK_H

#include "core/VcsException.h"
#include "datastructures/MyArrayList.h"

template <typename T>
class MyStack
{
private:
    MyArrayList<T> items;

public:
    void push(const T &value)
    {
        items.add(value);
    }

    T peek() const
    {
        if (items.isEmpty())
            throw VcsException("Stack is empty");
        return items.get(items.size() - 1);
    }

    T pop()
    {
        T top = peek();
        items.removeAt(items.size() - 1);
        return top;
    }

    bool isEmpty() const
    {
        return items.isEmpty();
    }

    const MyArrayList<T> &bottomToTop() const
    {
        return items;
    }
};

#endif
