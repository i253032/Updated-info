#include "UnionFind.h"

UnionFind::UnionFind()
{
    parent = nullptr;
    rank = nullptr;
    size = 0;
}

UnionFind::UnionFind(int numberOfElements)
{
    parent = nullptr;
    rank = nullptr;
    size = 0;

    initialize(numberOfElements);
}

UnionFind::UnionFind(const UnionFind& other)
{
    parent = nullptr;
    rank = nullptr;
    size = 0;

    if (other.size > 0)
    {
        parent = new int[other.size];
        rank = new int[other.size];

        size = other.size;

        for (int i = 0; i < size; i++)
        {
            parent[i] = other.parent[i];
            rank[i] = other.rank[i];
        }
    }
}

UnionFind::~UnionFind()
{
    clear();
}

UnionFind& UnionFind::operator=(const UnionFind& other)
{
    if (this != &other)
    {
        clear();

        if (other.size > 0)
        {
            parent = new int[other.size];
            rank = new int[other.size];

            size = other.size;

            for (int i = 0; i < size; i++)
            {
                parent[i] = other.parent[i];
                rank[i] = other.rank[i];
            }
        }
    }

    return *this;
}

bool UnionFind::initialize(int numberOfElements)
{
    if (numberOfElements <= 0)
    {
        return false;
    }

    clear();

    parent = new int[numberOfElements];
    rank = new int[numberOfElements];

    size = numberOfElements;

    for (int i = 0; i < size; i++)
    {
        parent[i] = i;
        rank[i] = 0;
    }

    return true;
}

int UnionFind::find(int element)
{
    if (element < 0 || element >= size)
    {
        return -1;
    }

    if (parent[element] != element)
    {
        parent[element] = find(parent[element]);
    }

    return parent[element];
}

bool UnionFind::unite(int firstElement, int secondElement)
{
    if (firstElement < 0 || firstElement >= size)
    {
        return false;
    }

    if (secondElement < 0 || secondElement >= size)
    {
        return false;
    }

    int firstRoot = find(firstElement);
    int secondRoot = find(secondElement);

    if (firstRoot == secondRoot)
    {
        return false;
    }

    if (rank[firstRoot] < rank[secondRoot])
    {
        parent[firstRoot] = secondRoot;
    }
    else if (rank[firstRoot] > rank[secondRoot])
    {
        parent[secondRoot] = firstRoot;
    }
    else
    {
        parent[secondRoot] = firstRoot;

        rank[firstRoot]++;
    }

    return true;
}

bool UnionFind::connected(int firstElement, int secondElement) const
{
    if (firstElement < 0 || firstElement >= size)
    {
        return false;
    }

    if (secondElement < 0 || secondElement >= size)
    {
        return false;
    }

    int firstRoot = firstElement;

    while (parent[firstRoot] != firstRoot)
    {
        firstRoot = parent[firstRoot];
    }

    int secondRoot = secondElement;

    while (parent[secondRoot] != secondRoot)
    {
        secondRoot = parent[secondRoot];
    }

    return firstRoot == secondRoot;
}

int UnionFind::getSize() const
{
    return size;
}

void UnionFind::clear()
{
    delete[] parent;
    delete[] rank;

    parent = nullptr;
    rank = nullptr;
    size = 0;
}