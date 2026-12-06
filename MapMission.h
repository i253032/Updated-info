#pragma once

#include <string>

using namespace std;

class Graph;
class Edge;
class Vertex;

class MapMission
{
private:
    Graph* graph;

    int representation;
    int selectedVertexId;

    bool started;
    bool completed;

    int stepNumber;
    int mistakes;
    string status;

    bool validSelectedVertex() const;

public:
    static const int ADJ_LIST = 1;
    static const int ADJ_MATRIX = 2;
    static const int EDGE_LIST = 3;

    MapMission();
    MapMission(const Graph& srcGraph);
    MapMission(const MapMission& other);
    ~MapMission();

    MapMission& operator=(const MapMission& other);

    bool loadGraph(const Graph& srcGraph);
    bool start();

    bool selectVertex(int vertexId);
    bool selectRepresentation(int value);

    int getRepresentation() const;
    string getRepresentationName() const;

    int getSelectedVertexId() const;
    bool getSelectedVertex(Vertex& outVert) const;
    int getSelectedDegree() const;
    int getNeighbourCount() const;
    bool getNeighbour(int idx, int& outNbId) const;

    bool getMatrixValue(int from, int to, int& outVal) const;
    int getEdgeCount() const;
    bool getEdge(int idx, Edge& outEdge) const;
    int getVertexCount() const;

    bool isNeighbour(int vertexId, int nbId) const;
    bool checkDegree(int vertexId, int expectedDeg) const;
    bool checkMatrix(int from, int to, int expectedVal) const;
    bool checkEdge(int idx, int expectedFrom, int expectedTo) const;

    bool submitNeighbour(int vertexId, int nbId);
    bool submitDegree(int vertexId, int expectedDeg);
    bool submitMatrix(int from, int to, int expectedVal);
    bool submitEdge(int idx, int expectedFrom, int expectedTo);

    bool validate(string& errMsg) const;

    bool step();
    bool run();
    void reset();

    bool isStarted() const;
    bool isCompleted() const;
    int getStepNumber() const;
    int getMistakes() const;
    int getStars() const;
    string getStatus() const;

    const Graph& getGraph() const;
    bool validGraph() const;
};