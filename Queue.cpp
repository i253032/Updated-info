#include "Queue.h"

Queue::Node::Node(int value)
{
    data = value;
    next = nullptr;
}

Queue::Queue()
{
    front = nullptr;
    rear = nullptr;
    size = 0;
}

Queue::Queue(const Queue& other)
{
    front = nullptr;
    rear = nullptr;
    size = 0;

    copyFrom(other);
}

Queue::~Queue()
{
    clear();
}

Queue& Queue::operator=(const Queue& other)
{
    if (this != &other)
    {
        clear();
        copyFrom(other);
    }

    return *this;
}

void Queue::copyFrom(const Queue& other)
{
    Node* current = other.front;

    while (current != nullptr)
    {
        enqueue(current->data);

        current = current->next;
    }
}

bool Queue::enqueue(int value)
{
    Node* newNode = new Node(value);

    if (rear == nullptr)
    {
        front = newNode;
        rear = newNode;
    }
    else
    {
        rear->next = newNode;
        rear = newNode;
    }

    size++;

    return true;
}

bool Queue::dequeue(int& value)
{
    if (front == nullptr)
    {
        return false;
    }

    Node* nodeToRemove = front;

    value = nodeToRemove->data;

    front = nodeToRemove->next;

    if (front == nullptr)
    {
        rear = nullptr;
    }

    delete nodeToRemove;

    size--;

    return true;
}

bool Queue::peek(int& value) const
{
    if (front == nullptr)
    {
        return false;
    }

    value = front->data;

    return true;
}

bool Queue::isEmpty() const
{
    return front == nullptr;
}

int Queue::getSize() const
{
    return size;
}

void Queue::clear()
{
    Node* current = front;

    while (current != nullptr)
    {
        Node* nextNode = current->next;

        delete current;

        current = nextNode;
    }

    front = nullptr;
    rear = nullptr;
    size = 0;
}