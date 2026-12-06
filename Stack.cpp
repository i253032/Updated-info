#include "Stack.h"

Stack::Node::Node(int value)
{
    data = value;
    next = nullptr;
}

Stack::Stack()
{
    top = nullptr;
    size = 0;
}

Stack::Stack(const Stack& other)
{
    top = nullptr;
    size = 0;

    copyFrom(other);
}

Stack::~Stack()
{
    clear();
}

Stack& Stack::operator=(const Stack& other)
{
    if (this != &other)
    {
        clear();
        copyFrom(other);
    }

    return *this;
}

void Stack::copyFrom(const Stack& other)
{
    Node* current = other.top;
    Node* temporary = nullptr;

    while (current != nullptr)
    {
        Node* newNode = new Node(current->data);

        newNode->next = temporary;
        temporary = newNode;

        current = current->next;
    }

    current = temporary;

    while (current != nullptr)
    {
        push(current->data);

        Node* nextNode = current->next;

        delete current;

        current = nextNode;
    }
}

bool Stack::push(int value)
{
    Node* newNode = new Node(value);

    newNode->next = top;
    top = newNode;

    size++;

    return true;
}

bool Stack::pop(int& value)
{
    if (top == nullptr)
    {
        return false;
    }

    Node* nodeToRemove = top;

    value = nodeToRemove->data;

    top = nodeToRemove->next;

    delete nodeToRemove;

    size--;

    return true;
}

bool Stack::peek(int& value) const
{
    if (top == nullptr)
    {
        return false;
    }

    value = top->data;

    return true;
}

bool Stack::isEmpty() const
{
    return top == nullptr;
}

int Stack::getSize() const
{
    return size;
}

void Stack::clear()
{
    Node* current = top;

    while (current != nullptr)
    {
        Node* nextNode = current->next;

        delete current;

        current = nextNode;
    }

    top = nullptr;
    size = 0;
}