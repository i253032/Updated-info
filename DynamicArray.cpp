#include "DynamicArray.h"

DynamicArray::DynamicArray()
{
    size = 0;
    capacity = 4;

    data = new int[capacity];
}

DynamicArray::DynamicArray(int initialCapacity)
{
    if (initialCapacity <= 0)
    {
        capacity = 4;
    }
    else
    {
        capacity = initialCapacity;
    }

    size = 0;
    data = new int[capacity];
}

DynamicArray::DynamicArray(const DynamicArray& other)
{
    size = other.size;
    capacity = other.capacity;

    data = new int[capacity];

    for (int i = 0; i < size; i++)
    {
        data[i] = other.data[i];
    }
}

DynamicArray::~DynamicArray()
{
    delete[] data;

    data = nullptr;
    size = 0;
    capacity = 0;
}

DynamicArray& DynamicArray::operator=(const DynamicArray& other)
{
    if (this != &other)
    {
        int* newData = new int[other.capacity];

        for (int i = 0; i < other.size; i++)
        {
            newData[i] = other.data[i];
        }

        delete[] data;

        data = newData;
        size = other.size;
        capacity = other.capacity;
    }

    return *this;
}

bool DynamicArray::resize(int newCapacity)
{
    if (newCapacity <= capacity)
    {
        return false;
    }

    int* newData = new int[newCapacity];

    for (int i = 0; i < size; i++)
    {
        newData[i] = data[i];
    }

    delete[] data;

    data = newData;
    capacity = newCapacity;

    return true;
}

bool DynamicArray::add(int value)
{
    if (size >= capacity)
    {
        int newCapacity = capacity * 2;

        if (!resize(newCapacity))
        {
            return false;
        }
    }

    data[size] = value;
    size++;

    return true;
}

bool DynamicArray::insert(int index, int value)
{
    if (index < 0 || index > size)
    {
        return false;
    }

    if (size >= capacity)
    {
        int newCapacity = capacity * 2;

        if (!resize(newCapacity))
        {
            return false;
        }
    }

    for (int i = size; i > index; i--)
    {
        data[i] = data[i - 1];
    }

    data[index] = value;
    size++;

    return true;
}

bool DynamicArray::removeAt(int index)
{
    if (index < 0 || index >= size)
    {
        return false;
    }

    for (int i = index; i < size - 1; i++)
    {
        data[i] = data[i + 1];
    }

    size--;

    return true;
}

bool DynamicArray::get(int index, int& value) const
{
    if (index < 0 || index >= size)
    {
        return false;
    }

    value = data[index];

    return true;
}

bool DynamicArray::set(int index, int value)
{
    if (index < 0 || index >= size)
    {
        return false;
    }

    data[index] = value;

    return true;
}

int DynamicArray::getSize() const
{
    return size;
}

int DynamicArray::getCapacity() const
{
    return capacity;
}

bool DynamicArray::isEmpty() const
{
    return size == 0;
}

void DynamicArray::clear()
{
    size = 0;
}