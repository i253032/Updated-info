#pragma once

using namespace std;

class Stack
{
private:
    struct Node
    {
        int data;
        Node* next;

        Node(int value);
    };

    Node* top;
    int size;

    void copyFrom(const Stack& other);

public:
    Stack();
    Stack(const Stack& other);
    ~Stack();

    Stack& operator=(const Stack& other);

    bool push(int value);
    bool pop(int& value);
    bool peek(int& value) const;

    bool isEmpty() const;
    int getSize() const;

    void clear();
};