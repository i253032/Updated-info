#include "Level5.2.h"
#include <cstdio>
#include <cstring>

EdmondsKarpMission::EdmondsKarpMission()
{
    count = sourceIndex = sinkIndex = totalFlow = augmentations = currentPathLength = bottleneck = 0;
    complete = false;
    message[0] = '\0';
    for (int i = 0; i < MAX_N; ++i)
    {
        ids[i] = 0; parent[i] = -1; reachable[i] = false;
        for (int j = 0; j < MAX_N; ++j)
            capacity[i][j] = residual[i][j] = flow[i][j] = 0;
    }
}

int EdmondsKarpMission::indexOf(int id) const
{
    for (int i = 0; i < count; ++i) if (ids[i] == id) return i;
    return -1;
}

bool EdmondsKarpMission::load(const LevelGraphData& graph)
{
    if (!graph.directed || graph.vertexCount < 2 || graph.vertexCount > MAX_N) return false;
    count = graph.vertexCount;
    for (int i = 0; i < MAX_N; ++i)
        for (int j = 0; j < MAX_N; ++j)
            capacity[i][j] = residual[i][j] = flow[i][j] = 0;
    for (int i = 0; i < count; ++i) ids[i] = graph.vertices[i].id;
    for (int e = 0; e < graph.edgeCount; ++e)
    {
        const LevelEdgeData& edge = graph.edges[e];
        int u = indexOf(edge.from), v = indexOf(edge.to);
        if (u < 0 || v < 0 || edge.capacity < 0 || !(edge.directed || graph.directed)) return false;
        capacity[u][v] += edge.capacity;
        residual[u][v] += edge.capacity;
    }
    return true;
}

bool EdmondsKarpMission::start(int sourceId, int sinkId)
{
    sourceIndex = indexOf(sourceId); sinkIndex = indexOf(sinkId);
    if (sourceIndex < 0 || sinkIndex < 0 || sourceIndex == sinkIndex) return false;
    totalFlow = augmentations = currentPathLength = bottleneck = 0;
    complete = false;
    for (int i = 0; i < count; ++i)
    {
        parent[i] = -1; reachable[i] = false;
        for (int j = 0; j < count; ++j) { residual[i][j] = capacity[i][j]; flow[i][j] = 0; }
    }
    std::snprintf(message, sizeof(message), "Edmonds-Karp started: Source to Exit.");
    return true;
}

bool EdmondsKarpMission::findAugmentingPath()
{
    int queue[MAX_N], head = 0, tail = 0;
    for (int i = 0; i < count; ++i) parent[i] = -1;
    parent[sourceIndex] = sourceIndex;
    queue[tail++] = sourceIndex;
    while (head < tail && parent[sinkIndex] < 0)
    {
        int u = queue[head++];
        for (int v = 0; v < count; ++v)
        {
            if (parent[v] < 0 && residual[u][v] > 0)
            {
                parent[v] = u;
                queue[tail++] = v;
                if (v == sinkIndex) break;
            }
        }
    }
    currentPathLength = 0;
    if (parent[sinkIndex] < 0) return false;
    int reversePath[MAX_N], length = 0, v = sinkIndex;
    bottleneck = 2147483647;
    while (v != sourceIndex && length < MAX_N)
    {
        reversePath[length++] = v;
        int u = parent[v];
        if (residual[u][v] < bottleneck) bottleneck = residual[u][v];
        v = u;
    }
    reversePath[length++] = sourceIndex;
    for (int i = length - 1; i >= 0; --i) currentPath[currentPathLength++] = reversePath[i];
    return true;
}

bool EdmondsKarpMission::step()
{
    if (complete) return false;
    if (!findAugmentingPath())
    {
        complete = true;
        computeMinCut();
        std::snprintf(message, sizeof(message), "No augmenting path remains. Maximum flow = %d.", totalFlow);
        return false;
    }
    for (int i = 0; i < currentPathLength - 1; ++i)
    {
        int u = currentPath[i], v = currentPath[i + 1];
        residual[u][v] -= bottleneck;
        residual[v][u] += bottleneck;
        flow[u][v] += bottleneck;
        flow[v][u] -= bottleneck;
    }
    totalFlow += bottleneck;
    ++augmentations;
    std::snprintf(message, sizeof(message), "Augmented %d units along path %d -> %d -> ... -> %d.", bottleneck,
        ids[sourceIndex], currentPathLength > 2 ? ids[currentPath[1]] : ids[sinkIndex], ids[sinkIndex]);
    return true;
}

void EdmondsKarpMission::run()
{
    int guard = 0;
    while (!complete && guard++ < MAX_N * MAX_N) step();
    if (!complete) { complete = true; computeMinCut(); }
}

void EdmondsKarpMission::reset()
{
    if (sourceIndex >= 0 && sinkIndex >= 0 && count > 0) start(ids[sourceIndex], ids[sinkIndex]);
}

void EdmondsKarpMission::computeMinCut()
{
    for (int i = 0; i < count; ++i) reachable[i] = false;
    int q[MAX_N], head = 0, tail = 0;
    reachable[sourceIndex] = true; q[tail++] = sourceIndex;
    while (head < tail)
    {
        int u = q[head++];
        for (int v = 0; v < count; ++v)
            if (!reachable[v] && residual[u][v] > 0) { reachable[v] = true; q[tail++] = v; }
    }
}

int EdmondsKarpMission::flowOn(int fromId, int toId) const
{
    int u = indexOf(fromId), v = indexOf(toId); return (u < 0 || v < 0) ? 0 : flow[u][v];
}
int EdmondsKarpMission::capacityOn(int fromId, int toId) const
{
    int u = indexOf(fromId), v = indexOf(toId); return (u < 0 || v < 0) ? 0 : capacity[u][v];
}
int EdmondsKarpMission::residualOn(int fromId, int toId) const
{
    int u = indexOf(fromId), v = indexOf(toId); return (u < 0 || v < 0) ? 0 : residual[u][v];
}
bool EdmondsKarpMission::isOnCurrentPath(int fromId, int toId) const
{
    for (int i = 0; i + 1 < currentPathLength; ++i)
        if (ids[currentPath[i]] == fromId && ids[currentPath[i + 1]] == toId) return true;
    return false;
}
bool EdmondsKarpMission::sourceSide(int id) const
{
    int i = indexOf(id); return i >= 0 && reachable[i];
}
int EdmondsKarpMission::minCutCapacity() const
{
    int sum = 0;
    for (int i = 0; i < count; ++i)
        if (reachable[i])
            for (int j = 0; j < count; ++j)
                if (!reachable[j]) sum += capacity[i][j];
    return sum;
}