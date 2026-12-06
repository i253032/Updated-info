#include "Vertex.h"

Vertex::Vertex()
{
    id = -1;
    label = "";
    x = 0.0f;
    y = 0.0f;
}

Vertex::Vertex(
    int vertexId,
    const string& vertexLabel,
    float positionX,
    float positionY)
{
    id = vertexId;
    label = vertexLabel;
    x = positionX;
    y = positionY;
}

Vertex::Vertex(const Vertex& other)
{
    id = other.id;
    label = other.label;
    x = other.x;
    y = other.y;
}

Vertex::~Vertex()
{
}

Vertex& Vertex::operator=(const Vertex& other)
{
    if (this != &other)
    {
        id = other.id;
        label = other.label;
        x = other.x;
        y = other.y;
    }

    return *this;
}

int Vertex::getId() const
{
    return id;
}

string Vertex::getLabel() const
{
    return label;
}

float Vertex::getX() const
{
    return x;
}

float Vertex::getY() const
{
    return y;
}

void Vertex::setLabel(const string& vertexLabel)
{
    label = vertexLabel;
}

void Vertex::setPosition(float positionX, float positionY)
{
    x = positionX;
    y = positionY;
}