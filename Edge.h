#pragma once

using namespace std;

class Edge
{
private:
    int id;
    int from;
    int to;
    int weight;
    int capacity;
    bool directed;

public:
    Edge();
    Edge(
        int edgeId,
        int sourceVertex,
        int destinationVertex,
        int edgeWeight,
        int edgeCapacity,
        bool isDirected);

    Edge(const Edge& other);
    ~Edge();

    Edge& operator=(const Edge& other);

    int getId() const;
    int getFrom() const;
    int getTo() const;
    int getWeight() const;
    int getCapacity() const;
    bool isDirected() const;

    void setWeight(int edgeWeight);
    void setCapacity(int edgeCapacity);
};