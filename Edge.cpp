#include "Edge.h"

Edge::Edge()
{
    id = -1;
    from = -1;
    to = -1;
    weight = 0;
    capacity = 0;
    directed = false;
}

Edge::Edge(
    int edgeId,
    int sourceVertex,
    int destinationVertex,
    int edgeWeight,
    int edgeCapacity,
    bool isDirected)
{
    id = edgeId;
    from = sourceVertex;
    to = destinationVertex;
    weight = edgeWeight;
    capacity = edgeCapacity;
    directed = isDirected;
}

Edge::Edge(const Edge& other)
{
    id = other.id;
    from = other.from;
    to = other.to;
    weight = other.weight;
    capacity = other.capacity;
    directed = other.directed;
}

Edge::~Edge()
{
}

Edge& Edge::operator=(const Edge& other)
{
    if (this != &other)
    {
        id = other.id;
        from = other.from;
        to = other.to;
        weight = other.weight;
        capacity = other.capacity;
        directed = other.directed;
    }

    return *this;
}

int Edge::getId() const
{
    return id;
}

int Edge::getFrom() const
{
    return from;
}

int Edge::getTo() const
{
    return to;
}

int Edge::getWeight() const
{
    return weight;
}

int Edge::getCapacity() const
{
    return capacity;
}

bool Edge::isDirected() const
{
    return directed;
}

void Edge::setWeight(int edgeWeight)
{
    weight = edgeWeight;
}

void Edge::setCapacity(int edgeCapacity)
{
    capacity = edgeCapacity;
}