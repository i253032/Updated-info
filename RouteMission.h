#pragma once

#include "MinHeap.h"
#include <string>

using namespace std;

class Graph;

class RouteMission
{
public:
    static const int INF_COST = 1000000000;

    static const int PHASE_SELECT_VERTEX = 0;
    static const int PHASE_RELAX_EDGES = 1;
    static const int PHASE_COMPLETE = 2;
    static const int PHASE_RECONSTRUCT_PATH = 3;

private:
    Graph* graph;

    int srcId;
    int destId;

    bool active;
    bool finished;
    bool foundPath;
    bool verified;
    bool autoRunUsed;

    int phase;
    int stepNum;
    int activeNode;
    int activeDist;
    int nbCursor;

    int lastFrom;
    int lastNb;
    int lastEdgeCost;
    int lastCandDist;
    bool lastRelaxed;

    int totalCost;
    int mistakeCount;
    int refCost;
    int heatCap;

    int* dist;
    bool* settledFlags;
    int* prevNode;
    bool* nbCheckedFlags;
    int* distToDest;
    bool* edgeRelaxedFlags;
    int edgeFlagCount;
    int stateSize;

    int* path;
    int pathSize;
    int pathCap;

    int* expectedPath;
    int expectedPathSize;
    int expectedPathCap;

    MinHeap pq;
    string note;
    string verifyNote;
    string calcFormula;

    void freeState();
    void allocState();
    void resetAlgo();

    bool edgeWeight(int fromId, int toId, int& outCost) const;
    int findEdgeIndexBetween(int fromId, int toId) const;
    bool checkGraph(string& err) const;
    void computeExpectedPathAndReverseDist();
    void enterPathReconstructionOrFinalize();
    void buildPath();
    void computeHeatCap();
    int travelCost() const;
    void finalizeMission();

    int findMinUnsettledCost() const;
    int findDeterministicNextNode() const;
    bool hasUnsettledNeighbours(int vId) const;
    bool hasUncheckedUnsettledNeighbours(int vId) const;
    bool settleVertex(int vId);

public:
    RouteMission();
    RouteMission(const Graph& srcGraph);
    RouteMission(const RouteMission& other);
    ~RouteMission();

    RouteMission& operator=(const RouteMission& other);

    bool load(const Graph& srcGraph);
    bool start(int srcVertex, int destVertex);

    bool step();
    bool run();
    void reset();

    bool pickNode(int vId);
    bool pickEdge(int fromId, int toId);
    void markAutoSimulated();
    bool isAutoSimulated() const;

    int src() const;
    int dest() const;
    int currentPhase() const;
    int currNode() const;
    int currDist() const;
    int currFrom() const;
    int currNb() const;
    int edgeCost() const;
    int candDist() const;
    bool relaxed() const;

    int steps() const;
    string status() const;
    string validationStatus() const;
    string expectedActionPrompt() const;
    string calculationText() const;

    bool started() const;
    bool done() const;
    bool pathReady() const;
    bool isVerified() const;
    bool isPassed() const;
    bool isFailed() const;
    int cost() const;

    bool distAt(int vId, int& outDist) const;
    bool nodeSettled(int vId) const;
    bool prevOf(int vId, int& outPrev) const;
    bool isEdgeRelaxed(int fromId, int toId) const;

    int pathLen() const;
    bool pathAt(int idx, int& outId) const;

    int heapCount() const;
    bool heapEntryAt(int idx, int& outVertexId, int& outPriority) const;

    int mistakes() const;
    int heat() const;
    int heatBudget() const;
    int referenceCost() const;
    int stars() const;

    bool verify(string& err) const;
    const Graph& getGraph() const;
};