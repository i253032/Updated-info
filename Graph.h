#pragma once

#include "Vertex.h"
#include "Edge.h"
#include "LinkedList.h"
#include <string>

using namespace std;

class Graph
{
private:
    Vertex* vertices;
    Edge* edges;
    LinkedList* adjacencyList;
    int** adjacencyMatrix;

    int vertexCount;
    int vertexCapacity;

    int edgeCount;
    int edgeCapacity;

    bool resizeVertices(int newCap);
    bool resizeEdges(int newCap);

    void deleteAdjacencyMatrix();
    void initializeAdjacencyMatrix();
    void rebuildAdjacencyMatrix();
    void rebuildAdjacencyList();

    int findVertexIndexById(int vertexId) const;
    int findEdgeIndexById(int edgeId) const;

    bool edgeAlreadyExists(int from, int to, bool directed) const;

public:
    Graph();
    Graph(int initVertCap, int initEdgeCap);
    Graph(const Graph& other);
    ~Graph();

    Graph& operator=(const Graph& other);

    bool addVertex(int vertexId, const string& label, float x, float y);
    bool addEdge(int edgeId, int from, int to, int weight, int capacity, bool directed);

    bool removeVertex(int vertexId);
    bool removeEdge(int edgeId);

    int getVertexCount() const;
    int getEdgeCount() const;

    bool containsVertex(int vertexId) const;
    bool containsEdge(int edgeId) const;

    bool getVertex(int vertexId, Vertex& outVert) const;
    bool getEdge(int edgeId, Edge& outEdge) const;
    bool getEdgeAtIndex(int idx, Edge& outEdge) const;

    int getEdgeListSize() const;

    bool getNeighbour(int vertexId, int nbIdx, int& outNbId) const;
    int getDegree(int vertexId) const;
    int getAdjacencyListSize(int vertexId) const;

    bool hasEdgeBetween(int from, int to) const;
    bool isDirectedEdge(int edgeId) const;

    int getAdjacencyMatrixValue(int from, int to) const;
    int getAdjacencyMatrixSize() const;

    void printAdjacencyMatrix() const;
    void printEdgeList() const;

    bool validateGraph(string& errMsg) const;

    void clear();
    int findVertexIndex(int vertexId) const;
    int getVertexIdAtIndex(int idx) const;
    bool isEmpty() const;
};