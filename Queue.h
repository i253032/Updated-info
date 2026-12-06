#pragma once

using namespace std;

class Queue
{
private:
    struct Node
    {
        int data;
        Node* next;

        Node(int value);
    };

    Node* front;
    Node* rear;
    int size;

    void copyFrom(const Queue& other);

public:
    Queue();
    Queue(const Queue& other);
    ~Queue();

    Queue& operator=(const Queue& other);

    bool enqueue(int value);
    bool dequeue(int& value);
    bool peek(int& value) const;

    bool isEmpty() const;
    int getSize() const;

    void clear();
};