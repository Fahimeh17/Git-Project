#ifndef MYHASHMAP_H
#define MYHASHMAP_H

#include <string>
#include "core/VcsException.h"
#include "datastructures/MyArrayList.h"

template <typename V>
class MyHashMap
{
private:
    struct Entry
    {
        std::string key;
        V value;
        Entry *next;

        Entry(const std::string &key, const V &value, Entry *next)
            : key(key), value(value), next(next) {}
    };

    Entry **buckets;
    int capacity;
    int count;

    int indexOf(const std::string &key, int size) const
    {
        unsigned long long hash = 5381;
        for (char c : key)
            hash = hash * 33 + static_cast<unsigned char>(c);
        return static_cast<int>(hash % size);
    }

    Entry *find(const std::string &key) const
    {
        Entry *current = buckets[indexOf(key, capacity)];
        while (current != nullptr && current->key != key)
            current = current->next;
        return current;
    }

    void rehash()
    {
        int newCapacity = capacity * 2;
        Entry **newBuckets = new Entry *[newCapacity]();
        for (int i = 0; i < capacity; i++)
        {
            Entry *current = buckets[i];
            while (current != nullptr)
            {
                Entry *next = current->next;
                int index = indexOf(current->key, newCapacity);
                current->next = newBuckets[index];
                newBuckets[index] = current;
                current = next;
            }
        }
        delete[] buckets;
        buckets = newBuckets;
        capacity = newCapacity;
    }

public:
    MyHashMap() : buckets(new Entry *[16]()), capacity(16), count(0) {}

    MyHashMap(const MyHashMap &) = delete;
    MyHashMap &operator=(const MyHashMap &) = delete;

    ~MyHashMap()
    {
        clear();
        delete[] buckets;
    }

    void put(const std::string &key, const V &value)
    {
        Entry *entry = find(key);
        if (entry != nullptr)
        {
            entry->value = value;
            return;
        }
        if ((count + 1) * 4 > capacity * 3)
            rehash();
        int index = indexOf(key, capacity);
        buckets[index] = new Entry(key, value, buckets[index]);
        count++;
    }

    bool containsKey(const std::string &key) const
    {
        return find(key) != nullptr;
    }

    V get(const std::string &key) const
    {
        Entry *entry = find(key);
        if (entry == nullptr)
            throw VcsException("Key not found: " + key);
        return entry->value;
    }

    void remove(const std::string &key)
    {
        int index = indexOf(key, capacity);
        Entry *current = buckets[index];
        Entry *previous = nullptr;
        while (current != nullptr)
        {
            if (current->key == key)
            {
                if (previous == nullptr)
                    buckets[index] = current->next;
                else
                    previous->next = current->next;
                delete current;
                count--;
                return;
            }
            previous = current;
            current = current->next;
        }
    }

    MyArrayList<std::string> keys() const
    {
        MyArrayList<std::string> result;
        for (int i = 0; i < capacity; i++)
            for (Entry *e = buckets[i]; e != nullptr; e = e->next)
                result.add(e->key);
        return result;
    }

    void clear()
    {
        for (int i = 0; i < capacity; i++)
        {
            Entry *current = buckets[i];
            while (current != nullptr)
            {
                Entry *next = current->next;
                delete current;
                current = next;
            }
            buckets[i] = nullptr;
        }
        count = 0;
    }

    int size() const
    {
        return count;
    }
};

#endif
