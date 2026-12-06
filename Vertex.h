#pragma once

#include <string>

using namespace std;

class Vertex
{
private:
    int id;
    string label;
    float x;
    float y;

public:
    Vertex();
    Vertex(int vertexId, const string& vertexLabel, float positionX, float positionY);
    Vertex(const Vertex& other);
    ~Vertex();

    Vertex& operator=(const Vertex& other);

    int getId() const;
    string getLabel() const;
    float getX() const;
    float getY() const;

    void setLabel(const string& vertexLabel);
    void setPosition(float positionX, float positionY);
};