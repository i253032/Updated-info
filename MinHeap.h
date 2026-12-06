#pragma once

using namespace std;

class MinHeap
{
private:
    struct HeapNode
    {
        int value;
        int priority;
    };

    HeapNode* data;
    int size;
    int capacity;

    bool resize(int newCapacity);

    void swapNodes(int firstIndex, int secondIndex);
    void heapifyUp(int index);
    void heapifyDown(int index);

public:
    MinHeap();
    MinHeap(int initialCapacity);
    MinHeap(const MinHeap& other);
    ~MinHeap();

    MinHeap& operator=(const MinHeap& other);

    bool insert(int value, int priority);
    bool extractMin(int& value, int& priority);
    bool peekMin(int& value, int& priority) const;
    bool nodeAt(int index, int& value, int& priority) const;

    bool isEmpty() const;
    int getSize() const;
    int getCapacity() const;

    void clear();
};