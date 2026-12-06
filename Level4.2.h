#pragma once

#include "Edge.h"
#include "Queue.h"
#include <string>

using namespace std;

class Graph;

class Level4_2
{
private:
    static const int MISTAKE_BUDGET = 4;

    Graph* graph;
    Queue bfsQueue;

    int runMode;
    bool active;
    bool finished;
    bool bipartiteOk;
    bool conflictFound;

    int stepNum;
    int compCount;
    int activeNode;
    int lastNb;
    int conflictU;
    int conflictV;
    Edge conflictEdge;
    int mistakeCount;

    int* color;
    int* parentIdx;
    int stateSize;

    string note;

    void freeState();
    void allocState();
    void resetAlgo();

    bool checkUndirected(const Graph& target, string& err) const;
    int findNextUncolored() const;
    int findEdgeBetween(int uId, int vId, Edge& outEdge) const;
    bool checkGraphBipartiteRef(bool& outIsBipartite) const;
    bool edgeInOddCycle(int edgeId, bool& outInCycle) const;
    string intToStr(int val) const;

public:
    static const int GROUP_NONE = -1;
    static const int GROUP_A = 0;
    static const int GROUP_B = 1;

    static const int MODE_NONE = 0;
    static const int MODE_AUTO = 1;
    static const int MODE_MANUAL = 2;

    Level4_2();
    Level4_2(const Graph& srcGraph);
    Level4_2(const Level4_2& other);
    ~Level4_2();

    Level4_2& operator=(const Level4_2& other);

    bool load(const Graph& srcGraph);
    bool start();

    bool step();
    bool run();
    void reset();

    bool pickGroup(int vId, int group);
    bool reportConflict(int edgeId);

    bool started() const;
    bool done() const;
    bool bipartite() const;
    bool hasConflict() const;
    int mode() const;

    int steps() const;
    int components() const;
    int currNode() const;
    int currNb() const;
    int queueCount() const;

    bool groupOf(int vId, int& outGroup) const;
    bool conflictNodes(int& outU, int& outV) const;
    bool conflictEdgeInfo(Edge& outEdge) const;

    int mistakes() const;
    int mistakeLimit() const;
    bool budgetExhausted() const;
    int stars() const;
    string status() const;

    bool verify(string& err) const;
    const Graph& getGraph() const;
};