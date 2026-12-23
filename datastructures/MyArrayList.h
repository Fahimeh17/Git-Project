#ifndef MYARRAYLIST_H
#define MYARRAYLIST_H

#include "core/VcsException.h"

template <typename T>
class MyArrayList
{
private:
    T *data;
    int count;
    int capacity;

    void grow()
    {
        capacity *= 2;
        T *bigger = new T[capacity];
        for (int i = 0; i < count; i++)
            bigger[i] = data[i];
        delete[] data;
        data = bigger;
    }

    void checkIndex(int index) const
    {
        if (index < 0 || index >= count)
            throw VcsException("List index out of range");
    }

    void copyFrom(const MyArrayList &other)
    {
        count = other.count;
        capacity = other.capacity;
        data = new T[capacity];
        for (int i = 0; i < count; i++)
            data[i] = other.data[i];
    }

public:
    MyArrayList() : data(new T[8]), count(0), capacity(8) {}

    MyArrayList(const MyArrayList &other)
    {
        copyFrom(other);
    }

    MyArrayList &operator=(const MyArrayList &other)
    {
        if (this != &other)
        {
            delete[] data;
            copyFrom(other);
        }
        return *this;
    }

    ~MyArrayList()
    {
        delete[] data;
    }

    void add(const T &value)
    {
        T copy = value;
        if (count == capacity)
            grow();
        data[count] = copy;
        count++;
    }

    T &get(int index)
    {
        checkIndex(index);
        return data[index];
    }

    const T &get(int index) const
    {
        checkIndex(index);
        return data[index];
    }

    void set(int index, const T &value)
    {
        checkIndex(index);
        data[index] = value;
    }

    void removeAt(int index)
    {
        checkIndex(index);
        for (int i = index; i < count - 1; i++)
            data[i] = data[i + 1];
        count--;
    }

    bool contains(const T &value) const
    {
        for (int i = 0; i < count; i++)
            if (data[i] == value)
                return true;
        return false;
    }

    void clear()
    {
        count = 0;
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
