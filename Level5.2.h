#pragma once

#include "LevelData.h"

// Fixed-array Edmonds-Karp engine. No STL containers are used.
class EdmondsKarpMission
{
private:
    static const int MAX_N = MAX_LEVEL_VERTICES;
    int count;
    int ids[MAX_N];
    int capacity[MAX_N][MAX_N];
    int residual[MAX_N][MAX_N];
    int flow[MAX_N][MAX_N];
    int parent[MAX_N];
    bool reachable[MAX_N];
    int sourceIndex;
    int sinkIndex;
    int totalFlow;
    int augmentations;
    int currentPath[MAX_N];
    int currentPathLength;
    int bottleneck;
    bool complete;
    char message[160];

    int indexOf(int vertexId) const;
    bool findAugmentingPath();
    void computeMinCut();

public:
    EdmondsKarpMission();
    bool load(const LevelGraphData& graph);
    bool start(int sourceId, int sinkId);
    bool step();
    void run();
    void reset();

    bool done() const { return complete; }
    int maxFlow() const { return totalFlow; }
    int augmentationCount() const { return augmentations; }
    int pathLength() const { return currentPathLength; }
    int pathVertexAt(int i) const { return (i >= 0 && i < currentPathLength) ? ids[currentPath[i]] : -1; }
    int bottleneckCapacity() const { return bottleneck; }
    int flowOn(int fromId, int toId) const;
    int capacityOn(int fromId, int toId) const;
    int residualOn(int fromId, int toId) const;
    bool isOnCurrentPath(int fromId, int toId) const;
    bool sourceSide(int vertexId) const;
    int minCutCapacity() const;
    const char* status() const { return message; }
};