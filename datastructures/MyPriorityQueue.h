#ifndef MYPRIORITYQUEUE_H
#define MYPRIORITYQUEUE_H

#include "core/VcsException.h"
#include "datastructures/MyArrayList.h"

template <typename T>
class MyPriorityQueue
{
private:
    MyArrayList<T> heap;
    bool (*higher)(const T &, const T &);

    void swapItems(int first, int second)
    {
        T temp = heap.get(first);
        heap.set(first, heap.get(second));
        heap.set(second, temp);
    }

    void moveUp(int index)
    {
        while (index > 0)
        {
            int parent = (index - 1) / 2;
            if (!higher(heap.get(index), heap.get(parent)))
                break;
            swapItems(index, parent);
            index = parent;
        }
    }

    void moveDown(int index)
    {
        while (true)
        {
            int left = 2 * index + 1;
            int right = left + 1;
            int best = index;
            if (left < heap.size() && higher(heap.get(left), heap.get(best)))
                best = left;
            if (right < heap.size() && higher(heap.get(right), heap.get(best)))
                best = right;
            if (best == index)
                return;
            swapItems(index, best);
            index = best;
        }
    }

public:
    explicit MyPriorityQueue(bool (*higher)(const T &, const T &)) : higher(higher) {}

    void push(const T &value)
    {
        heap.add(value);
        moveUp(heap.size() - 1);
    }

    T pop()
    {
        if (heap.isEmpty())
            throw VcsException("Priority queue is empty");
        T top = heap.get(0);
        heap.set(0, heap.get(heap.size() - 1));
        heap.removeAt(heap.size() - 1);
        if (!heap.isEmpty())
            moveDown(0);
        return top;
    }

    bool isEmpty() const
    {
        return heap.isEmpty();
    }

    int size() const
    {
        return heap.size();
    }
};

#endif
