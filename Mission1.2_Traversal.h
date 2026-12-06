#pragma once

#include "LevelData.h"
#include "Graph.h"
#include "Queue.h"
#include "Stack.h"
#include <string>

// Pure C++17 runtime traversal, component, and cycle detection engine for Act 01, Level 1.2.
// Independent of Raylib; uses manually implemented Graph, Queue, Stack, and owned dynamic arrays.
class Level12Traversal
{
public:
    static const int OBJ_BFS = 0;
    static const int OBJ_DFS = 1;
    static const int OBJ_COMPONENTS = 2;
    static const int OBJ_CYCLE = 3;
    static const int OBJ_COUNT = 4;

    static const int STEP_IDLE = 0;
    static const int STEP_SELECT_START = 1;
    static const int STEP_VISIT_VERTEX = 2;
    static const int STEP_DISCOVER_NEIGHBOR = 3;
    static const int STEP_ENQUEUE = 4;
    static const int STEP_PUSH = 5;
    static const int STEP_POP = 6;
    static const int STEP_BACKTRACK = 7;
    static const int STEP_NEW_COMPONENT = 8;
    static const int STEP_EXAMINE_EDGE = 9;
    static const int STEP_CYCLE_FOUND = 10;
    static const int STEP_NO_CYCLE = 11;
    static const int STEP_COMPLETE = 12;

    Level12Traversal();
    Level12Traversal(const Level12Traversal& other);
    ~Level12Traversal();

    Level12Traversal& operator=(const Level12Traversal& other);

    bool configure(const LevelGraphData& source, int initialStartVertexId);
    bool configureFromGraph(const Graph& sourceGraph, int initialStartVertexId);

    bool selectStartVertex(int vertexId);
    void resetObjective(int objectiveId);
    void resetAll();

    bool step();
    void runToEnd();

    int getObjective() const;
    int getStepEvent() const;
    int getStepCount() const;
    std::string getStatusMessage() const;

    bool isConfigured() const;
    bool isComplete() const;
    int getVertexCount() const;
    int getEdgeCount() const;
    int getVertexIdAt(int sortedIndex) const;
    int getStartVertexId() const;
    int getCurrentVertexId() const;

    // BFS & DFS state queries
    int getTraversalCount() const;
    int getTraversalAt(int index) const;
    bool isVisited(int vertexId) const;
    bool isDiscovered(int vertexId) const;

    int getQueueCount() const;
    int getQueueAt(int index) const;

    int getStackCount() const;
    int getStackAt(int index) const;

    int getDiscoveredNeighborCount() const;
    int getDiscoveredNeighborAt(int index) const;

    int getBacktrackFromId() const;
    int getBacktrackToId() const;

    // Connected Components state queries
    int getCurrentComponent() const;
    int getComponentCount() const;
    int getComponentOfVertex(int vertexId) const;
    int getComponentMemberCount(int componentNumber) const;
    int getComponentMemberAt(int componentNumber, int memberIndex) const;

    // Cycle Detection state queries
    int getParentOfVertex(int vertexId) const;
    int getExaminedFromId() const;
    int getExaminedToId() const;
    bool wasParentEdgeIgnored() const;
    bool hasUndirectedCycle() const;
    int getCycleLength() const;
    int getCycleVertexAt(int index) const;

    const Graph& getGraph() const;
    int getSortedNeighbors(int vertexId, int* outNeighbors, int maxCount) const;

private:
    Graph graph;
    Queue bfsQueue;
    Stack dfsStack;

    int* vertexIds;
    bool* visited;
    bool* discovered;
    int* traversalOrder;
    int* queueSnapshot;
    int* stackSnapshot;
    int* discoveredNeighbors;
    int* componentId;
    int* parentId;
    int* dfsCursor;
    bool* onActivePath;
    int* cyclePath;

    int capacity;
    int vertexCount;
    int objective;
    int stepEvent;
    int stepCount;
    int startVertexId;
    int currentVertexId;
    int traversalCount;
    int queueSnapshotCount;
    int stackSnapshotCount;
    int discoveredNeighborCount;

    int backtrackFromId;
    int backtrackToId;

    int currentComponent;
    int componentCount;
    int scanCursor;

    int examinedFromId;
    int examinedToId;
    bool parentEdgeIgnored;
    bool cycleFound;
    int cycleLength;

    bool configured;
    bool complete;
    std::string statusMessage;

    void allocateBuffers(int count);
    void freeBuffers();
    void copyFrom(const Level12Traversal& other);
    void clearRuntimeArrays();
    void syncQueueSnapshot();
    void syncStackSnapshot();
    int indexOf(int vertexId) const;
    void sortAscending(int* values, int count) const;

    bool stepBfs();
    bool stepDfs();
    bool stepComponents();
    bool stepCycle();
};

// Independent graph-theoretic validator for Act 01, Level 1.2 objectives.
class Level12Validator
{
public:
    static bool validateBfs(const Level12Traversal& engine, std::string& outReport);
    static bool validateDfs(const Level12Traversal& engine, std::string& outReport);
    static bool validateComponents(const Level12Traversal& engine, std::string& outReport);
    static bool validateCycle(const Level12Traversal& engine, std::string& outReport);
    static bool validateObjective(const Level12Traversal& engine, int objectiveId, std::string& outReport);
};