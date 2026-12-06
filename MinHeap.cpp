#include "MinHeap.h"

MinHeap::MinHeap()
{
    size = 0;
    capacity = 10;

    data = new HeapNode[capacity];
}

MinHeap::MinHeap(int initialCapacity)
{
    if (initialCapacity <= 0)
    {
        capacity = 10;
    }
    else
    {
        capacity = initialCapacity;
    }

    size = 0;

    data = new HeapNode[capacity];
}

MinHeap::MinHeap(const MinHeap& other)
{
    size = other.size;
    capacity = other.capacity;

    data = new HeapNode[capacity];

    for (int i = 0; i < size; i++)
    {
        data[i].value = other.data[i].value;
        data[i].priority = other.data[i].priority;
    }
}

MinHeap::~MinHeap()
{
    delete[] data;

    data = nullptr;
    size = 0;
    capacity = 0;
}

MinHeap& MinHeap::operator=(const MinHeap& other)
{
    if (this != &other)
    {
        HeapNode* newData = new HeapNode[other.capacity];

        for (int i = 0; i < other.size; i++)
        {
            newData[i].value = other.data[i].value;
            newData[i].priority = other.data[i].priority;
        }

        delete[] data;

        data = newData;
        size = other.size;
        capacity = other.capacity;
    }

    return *this;
}

bool MinHeap::resize(int newCapacity)
{
    if (newCapacity <= capacity)
    {
        return false;
    }

    HeapNode* newData = new HeapNode[newCapacity];

    for (int i = 0; i < size; i++)
    {
        newData[i].value = data[i].value;
        newData[i].priority = data[i].priority;
    }

    delete[] data;

    data = newData;
    capacity = newCapacity;

    return true;
}

void MinHeap::swapNodes(int firstIndex, int secondIndex)
{
    HeapNode temporary = data[firstIndex];

    data[firstIndex] = data[secondIndex];
    data[secondIndex] = temporary;
}

void MinHeap::heapifyUp(int index)
{
    while (index > 0)
    {
        int parentIndex = (index - 1) / 2;

        if (data[parentIndex].priority <= data[index].priority)
        {
            break;
        }

        swapNodes(parentIndex, index);

        index = parentIndex;
    }
}

void MinHeap::heapifyDown(int index)
{
    while (true)
    {
        int leftChild = (index * 2) + 1;
        int rightChild = (index * 2) + 2;

        int smallest = index;

        if (leftChild < size &&
            data[leftChild].priority < data[smallest].priority)
        {
            smallest = leftChild;
        }

        if (rightChild < size &&
            data[rightChild].priority < data[smallest].priority)
        {
            smallest = rightChild;
        }

        if (smallest == index)
        {
            break;
        }

        swapNodes(index, smallest);

        index = smallest;
    }
}

bool MinHeap::insert(int value, int priority)
{
    if (size >= capacity)
    {
        int newCapacity = capacity * 2;

        if (!resize(newCapacity))
        {
            return false;
        }
    }

    data[size].value = value;
    data[size].priority = priority;

    int insertedIndex = size;

    size++;

    heapifyUp(insertedIndex);

    return true;
}

bool MinHeap::extractMin(int& value, int& priority)
{
    if (size == 0)
    {
        return false;
    }

    value = data[0].value;
    priority = data[0].priority;

    size--;

    if (size > 0)
    {
        data[0] = data[size];

        heapifyDown(0);
    }

    return true;
}

bool MinHeap::peekMin(int& value, int& priority) const
{
    if (size == 0)
    {
        return false;
    }

    value = data[0].value;
    priority = data[0].priority;

    return true;
}

bool MinHeap::nodeAt(int index, int& value, int& priority) const
{
    if (index < 0 || index >= size)
    {
        return false;
    }

    value = data[index].value;
    priority = data[index].priority;

    return true;
}

bool MinHeap::isEmpty() const
{
    return size == 0;
}

int MinHeap::getSize() const
{
    return size;
}

int MinHeap::getCapacity() const
{
    return capacity;
}

void MinHeap::clear()
{
    size = 0;
}