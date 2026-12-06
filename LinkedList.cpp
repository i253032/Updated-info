#include "LinkedList.h"

LinkedList::Node::Node(int value)
{
    data = value;
    next = nullptr;
}

LinkedList::LinkedList()
{
    head = nullptr;
    tail = nullptr;
    size = 0;
}

LinkedList::LinkedList(const LinkedList& other)
{
    head = nullptr;
    tail = nullptr;
    size = 0;

    copyFrom(other);
}

LinkedList::~LinkedList()
{
    clear();
}

LinkedList& LinkedList::operator=(const LinkedList& other)
{
    if (this != &other)
    {
        clear();
        copyFrom(other);
    }

    return *this;
}

void LinkedList::copyFrom(const LinkedList& other)
{
    Node* current = other.head;

    while (current != nullptr)
    {
        add(current->data);
        current = current->next;
    }
}

bool LinkedList::add(int value)
{
    Node* newNode = new Node(value);

    if (head == nullptr)
    {
        head = newNode;
        tail = newNode;
    }
    else
    {
        tail->next = newNode;
        tail = newNode;
    }

    size++;

    return true;
}

bool LinkedList::insert(int index, int value)
{
    if (index < 0 || index > size)
    {
        return false;
    }

    if (index == size)
    {
        return add(value);
    }

    Node* newNode = new Node(value);

    if (index == 0)
    {
        newNode->next = head;
        head = newNode;

        if (tail == nullptr)
        {
            tail = newNode;
        }

        size++;

        return true;
    }

    Node* previous = head;

    for (int i = 0; i < index - 1; i++)
    {
        previous = previous->next;
    }

    newNode->next = previous->next;
    previous->next = newNode;

    size++;

    return true;
}

bool LinkedList::removeAt(int index)
{
    if (index < 0 || index >= size)
    {
        return false;
    }

    Node* nodeToRemove = nullptr;

    if (index == 0)
    {
        nodeToRemove = head;
        head = head->next;

        if (head == nullptr)
        {
            tail = nullptr;
        }
    }
    else
    {
        Node* previous = head;

        for (int i = 0; i < index - 1; i++)
        {
            previous = previous->next;
        }

        nodeToRemove = previous->next;
        previous->next = nodeToRemove->next;

        if (nodeToRemove == tail)
        {
            tail = previous;
        }
    }

    delete nodeToRemove;
    size--;

    return true;
}

bool LinkedList::get(int index, int& value) const
{
    if (index < 0 || index >= size)
    {
        return false;
    }

    Node* current = head;

    for (int i = 0; i < index; i++)
    {
        current = current->next;
    }

    value = current->data;

    return true;
}

bool LinkedList::set(int index, int value)
{
    if (index < 0 || index >= size)
    {
        return false;
    }

    Node* current = head;

    for (int i = 0; i < index; i++)
    {
        current = current->next;
    }

    current->data = value;

    return true;
}

bool LinkedList::contains(int value) const
{
    Node* current = head;

    while (current != nullptr)
    {
        if (current->data == value)
        {
            return true;
        }

        current = current->next;
    }

    return false;
}

int LinkedList::getSize() const
{
    return size;
}

bool LinkedList::isEmpty() const
{
    return size == 0;
}

void LinkedList::clear()
{
    Node* current = head;

    while (current != nullptr)
    {
        Node* nextNode = current->next;

        delete current;

        current = nextNode;
    }

    head = nullptr;
    tail = nullptr;
    size = 0;
}