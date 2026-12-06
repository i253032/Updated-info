#pragma once

using namespace std;

class LinkedList
{
private:
    struct Node
    {
        int data;
        Node* next;

        Node(int value);
    };

    Node* head;
    Node* tail;
    int size;

    void copyFrom(const LinkedList& other);

public:
    LinkedList();
    LinkedList(const LinkedList& other);
    ~LinkedList();

    LinkedList& operator=(const LinkedList& other);

    bool add(int value);
    bool insert(int index, int value);
    bool removeAt(int index);

    bool get(int index, int& value) const;
    bool set(int index, int value);

    bool contains(int value) const;

    int getSize() const;
    bool isEmpty() const;

    void clear();
};