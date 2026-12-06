#pragma once

using namespace std;

class UnionFind
{
private:
    int* parent;
    int* rank;
    int size;

public:
    UnionFind();
    UnionFind(int numberOfElements);
    UnionFind(const UnionFind& other);
    ~UnionFind();

    UnionFind& operator=(const UnionFind& other);

    bool initialize(int numberOfElements);
    int find(int element);
    bool unite(int firstElement, int secondElement);
    bool connected(int firstElement, int secondElement) const;

    int getSize() const;
    void clear();
};