#pragma once

#include "Edge.h"
#include <string>

using namespace std;

class Graph;

class Level5_1
{
private:
    static const int MISTAKE_BUDGET = 4;

    struct DfsFrame
    {
        int vIdx;
        int nbCursor;
    };

    Graph* graph;

    bool active;
    bool finished;

    int stepNum;
    int timer;
    int compCount;
    int activeNode;
    int lastNb;
    int lastAction;
    int mistakeCount;

    bool* visited;
    int* disc;
    int* low;
    int* parentIdx;
    int* childCount;
    bool* isArtic;
    bool* foundArtic;
    int stateSize;

    int* artics;
    int articCount;
    int foundArticCount;

    Edge* bridges;
    int bridgeCount;
    int bridgeCap;

    bool* foundBridge;
    int foundBridgeCount;

    DfsFrame* callStack;
    int stackTop;
    int stackCap;

    string note;

    void freeState();
    void allocState();
    void resetAlgo();

    bool checkUndirected(const Graph& target, string& err) const;
    void pushFrame(int vIdx);
    int findNextUnvisited() const;
    int findEdgeBetween(int uId, int vId, Edge& outEdge) const;
    int findEdgeSlot(int edgeId) const;
    void addBridge(const Edge& edge);
    int countComponentsWithout(int skipVertexId, int skipEdgeId) const;
    string intToStr(int val) const;

public:
    static const int ACT_NONE = 0;
    static const int ACT_DISCOVER = 1;
    static const int ACT_TREE_EDGE = 2;
    static const int ACT_BACK_EDGE = 3;
    static const int ACT_RETURN = 4;

    Level5_1();
    Level5_1(const Graph& srcGraph);
    Level5_1(const Level5_1& other);
    ~Level5_1();

    Level5_1& operator=(const Level5_1& other);

    bool load(const Graph& srcGraph);
    bool start();

    bool step();
    bool run();
    void reset();

    bool pickArticulation(int vId);
    bool pickBridge(int edgeId);

    bool started() const;
    bool done() const;

    int steps() const;
    int currNode() const;
    int currNb() const;
    int currAction() const;
    int components() const;

    bool nodeVisited(int vId) const;
    bool discOf(int vId, int& outDisc) const;
    bool lowOf(int vId, int& outLow) const;
    bool nodeArticulation(int vId) const;

    int articulationLen() const;
    bool articulationAt(int idx, int& outVertexId) const;

    int bridgeLen() const;
    bool bridgeAt(int idx, Edge& outEdge) const;

    int pickedArtics() const;
    int pickedBridges() const;
    bool allPicked() const;

    int mistakes() const;
    int mistakeLimit() const;
    bool budgetExhausted() const;
    int stars() const;
    string status() const;

    bool verify(string& err) const;
    const Graph& getGraph() const;
};