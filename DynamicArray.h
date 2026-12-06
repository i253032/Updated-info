#pragma once

using namespace std;

class DynamicArray
{
private:
    int* data;
    int size;
    int capacity;

    bool resize(int newCapacity);

public:
    DynamicArray();
    DynamicArray(int initialCapacity);
    DynamicArray(const DynamicArray& other);
    ~DynamicArray();

    DynamicArray& operator=(const DynamicArray& other);

    bool add(int value);
    bool insert(int index, int value);
    bool removeAt(int index);

    bool get(int index, int& value) const;
    bool set(int index, int value);

    int getSize() const;
    int getCapacity() const;

    bool isEmpty() const;

    void clear();
};