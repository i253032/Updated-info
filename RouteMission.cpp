#include "RouteMission.h"
#include "Act2Rules.h"
#include "Graph.h"
#include "Edge.h"

using namespace std;

RouteMission::RouteMission()
{
    graph = new Graph();

    srcId = -1;
    destId = -1;
    active = false;
    finished = false;
    foundPath = false;
    verified = false;
    autoRunUsed = false;

    phase = PHASE_SELECT_VERTEX;
    stepNum = 0;
    activeNode = -1;
    activeDist = INF_COST;
    nbCursor = 0;

    lastFrom = -1;
    lastNb = -1;
    lastEdgeCost = 0;
    lastCandDist = INF_COST;
    lastRelaxed = false;

    totalCost = -1;
    mistakeCount = 0;
    heatCap = 0;
    refCost = -1;

    dist = nullptr;
    settledFlags = nullptr;
    prevNode = nullptr;
    nbCheckedFlags = nullptr;
    distToDest = nullptr;
    edgeRelaxedFlags = nullptr;
    edgeFlagCount = 0;
    stateSize = 0;

    pathCap = 4;
    pathSize = 0;
    path = new int[pathCap];

    expectedPathCap = 4;
    expectedPathSize = 0;
    expectedPath = new int[expectedPathCap];

    note = "Mission not started.";
    verifyNote = "Not verified.";
    calcFormula = "Awaiting mission start.";
}

RouteMission::RouteMission(const Graph& srcGraph)
{
    graph = new Graph(srcGraph);

    srcId = -1;
    destId = -1;
    active = false;
    finished = false;
    foundPath = false;
    verified = false;
    autoRunUsed = false;

    phase = PHASE_SELECT_VERTEX;
    stepNum = 0;
    activeNode = -1;
    activeDist = INF_COST;
    nbCursor = 0;

    lastFrom = -1;
    lastNb = -1;
    lastEdgeCost = 0;
    lastCandDist = INF_COST;
    lastRelaxed = false;

    totalCost = -1;
    mistakeCount = 0;
    heatCap = 0;
    refCost = -1;

    dist = nullptr;
    settledFlags = nullptr;
    prevNode = nullptr;
    nbCheckedFlags = nullptr;
    distToDest = nullptr;
    edgeRelaxedFlags = nullptr;
    edgeFlagCount = 0;
    stateSize = 0;

    pathCap = 4;
    pathSize = 0;
    path = new int[pathCap];

    expectedPathCap = 4;
    expectedPathSize = 0;
    expectedPath = new int[expectedPathCap];

    allocState();
    note = "Graph loaded.";
    verifyNote = "Not verified.";
    calcFormula = "Graph loaded.";
}

RouteMission::RouteMission(const RouteMission& other)
{
    graph = new Graph(*other.graph);

    srcId = other.srcId;
    destId = other.destId;
    active = other.active;
    finished = other.finished;
    foundPath = other.foundPath;
    verified = other.verified;
    autoRunUsed = other.autoRunUsed;

    phase = other.phase;
    stepNum = other.stepNum;
    activeNode = other.activeNode;
    activeDist = other.activeDist;
    nbCursor = other.nbCursor;

    lastFrom = other.lastFrom;
    lastNb = other.lastNb;
    lastEdgeCost = other.lastEdgeCost;
    lastCandDist = other.lastCandDist;
    lastRelaxed = other.lastRelaxed;

    totalCost = other.totalCost;
    mistakeCount = other.mistakeCount;
    heatCap = other.heatCap;
    refCost = other.refCost;

    stateSize = other.stateSize;
    if (stateSize > 0)
    {
        dist = new int[stateSize];
        settledFlags = new bool[stateSize];
        prevNode = new int[stateSize];
        nbCheckedFlags = new bool[stateSize];
        distToDest = new int[stateSize];

        for (int i = 0; i < stateSize; i++)
        {
            dist[i] = other.dist[i];
            settledFlags[i] = other.settledFlags[i];
            prevNode[i] = other.prevNode[i];
            nbCheckedFlags[i] = other.nbCheckedFlags[i];
            distToDest[i] = other.distToDest[i];
        }
    }
    else
    {
        dist = nullptr;
        settledFlags = nullptr;
        prevNode = nullptr;
        nbCheckedFlags = nullptr;
        distToDest = nullptr;
    }

    edgeFlagCount = other.edgeFlagCount;
    if (edgeFlagCount > 0)
    {
        edgeRelaxedFlags = new bool[edgeFlagCount];
        for (int i = 0; i < edgeFlagCount; i++)
        {
            edgeRelaxedFlags[i] = other.edgeRelaxedFlags[i];
        }
    }
    else
    {
        edgeRelaxedFlags = nullptr;
    }

    pathCap = other.pathCap;
    pathSize = other.pathSize;
    path = new int[pathCap];
    for (int i = 0; i < pathSize; i++)
    {
        path[i] = other.path[i];
    }

    expectedPathCap = other.expectedPathCap;
    expectedPathSize = other.expectedPathSize;
    expectedPath = new int[expectedPathCap];
    for (int i = 0; i < expectedPathSize; i++)
    {
        expectedPath[i] = other.expectedPath[i];
    }

    pq = other.pq;
    note = other.note;
    verifyNote = other.verifyNote;
    calcFormula = other.calcFormula;
}

RouteMission::~RouteMission()
{
    delete graph;
    graph = nullptr;

    freeState();

    delete[] path;
    path = nullptr;

    delete[] expectedPath;
    expectedPath = nullptr;
}

RouteMission& RouteMission::operator=(const RouteMission& other)
{
    if (this != &other)
    {
        Graph* nextGraph = new Graph(*other.graph);

        int* nextDist = (other.stateSize > 0) ? new int[other.stateSize] : nullptr;
        bool* nextSettled = (other.stateSize > 0) ? new bool[other.stateSize] : nullptr;
        int* nextPrev = (other.stateSize > 0) ? new int[other.stateSize] : nullptr;
        bool* nextNbChecked = (other.stateSize > 0) ? new bool[other.stateSize] : nullptr;
        int* nextDistToDest = (other.stateSize > 0) ? new int[other.stateSize] : nullptr;
        bool* nextEdgeFlags = (other.edgeFlagCount > 0) ? new bool[other.edgeFlagCount] : nullptr;
        int* nextPath = new int[other.pathCap];
        int* nextExpectedPath = new int[other.expectedPathCap];

        for (int i = 0; i < other.stateSize; i++)
        {
            nextDist[i] = other.dist[i];
            nextSettled[i] = other.settledFlags[i];
            nextPrev[i] = other.prevNode[i];
            nextNbChecked[i] = other.nbCheckedFlags[i];
            nextDistToDest[i] = other.distToDest[i];
        }

        for (int i = 0; i < other.edgeFlagCount; i++)
        {
            nextEdgeFlags[i] = other.edgeRelaxedFlags[i];
        }

        for (int i = 0; i < other.pathSize; i++)
        {
            nextPath[i] = other.path[i];
        }

        for (int i = 0; i < other.expectedPathSize; i++)
        {
            nextExpectedPath[i] = other.expectedPath[i];
        }

        delete graph;
        freeState();
        delete[] path;
        delete[] expectedPath;

        graph = nextGraph;
        dist = nextDist;
        settledFlags = nextSettled;
        prevNode = nextPrev;
        nbCheckedFlags = nextNbChecked;
        distToDest = nextDistToDest;
        stateSize = other.stateSize;

        edgeRelaxedFlags = nextEdgeFlags;
        edgeFlagCount = other.edgeFlagCount;

        path = nextPath;
        pathCap = other.pathCap;
        pathSize = other.pathSize;

        expectedPath = nextExpectedPath;
        expectedPathCap = other.expectedPathCap;
        expectedPathSize = other.expectedPathSize;

        srcId = other.srcId;
        destId = other.destId;
        active = other.active;
        finished = other.finished;
        foundPath = other.foundPath;
        verified = other.verified;
        autoRunUsed = other.autoRunUsed;

        phase = other.phase;
        stepNum = other.stepNum;
        activeNode = other.activeNode;
        activeDist = other.activeDist;
        nbCursor = other.nbCursor;

        lastFrom = other.lastFrom;
        lastNb = other.lastNb;
        lastEdgeCost = other.lastEdgeCost;
        lastCandDist = other.lastCandDist;
        lastRelaxed = other.lastRelaxed;

        totalCost = other.totalCost;
        mistakeCount = other.mistakeCount;
        heatCap = other.heatCap;
        refCost = other.refCost;

        pq = other.pq;
        note = other.note;
        verifyNote = other.verifyNote;
        calcFormula = other.calcFormula;
    }

    return *this;
}

void RouteMission::freeState()
{
    delete[] dist;
    delete[] settledFlags;
    delete[] prevNode;
    delete[] nbCheckedFlags;
    delete[] distToDest;
    delete[] edgeRelaxedFlags;

    dist = nullptr;
    settledFlags = nullptr;
    prevNode = nullptr;
    nbCheckedFlags = nullptr;
    distToDest = nullptr;
    edgeRelaxedFlags = nullptr;
    edgeFlagCount = 0;
    stateSize = 0;
}

void RouteMission::allocState()
{
    int vCount = (graph != nullptr) ? graph->getVertexCount() : 0;
    int eCount = (graph != nullptr) ? graph->getEdgeListSize() : 0;

    if (vCount != stateSize || eCount != edgeFlagCount)
    {
        freeState();
        stateSize = vCount;
        edgeFlagCount = eCount;

        if (stateSize > 0)
        {
            dist = new int[stateSize];
            settledFlags = new bool[stateSize];
            prevNode = new int[stateSize];
            nbCheckedFlags = new bool[stateSize];
            distToDest = new int[stateSize];
        }

        if (edgeFlagCount > 0)
        {
            edgeRelaxedFlags = new bool[edgeFlagCount];
        }
    }

    for (int i = 0; i < stateSize; i++)
    {
        dist[i] = INF_COST;
        settledFlags[i] = false;
        prevNode[i] = -1;
        nbCheckedFlags[i] = false;
        distToDest[i] = INF_COST;
    }

    for (int i = 0; i < edgeFlagCount; i++)
    {
        edgeRelaxedFlags[i] = false;
    }
}

void RouteMission::resetAlgo()
{
    allocState();
    pq.clear();

    phase = PHASE_SELECT_VERTEX;
    activeNode = -1;
    activeDist = INF_COST;
    nbCursor = 0;

    lastFrom = -1;
    lastNb = -1;
    lastEdgeCost = 0;
    lastCandDist = INF_COST;
    lastRelaxed = false;

    foundPath = false;
    verified = false;
    autoRunUsed = false;
    pathSize = 0;
    expectedPathSize = 0;
    totalCost = -1;
    verifyNote = "Not verified.";
    calcFormula = "Init: d[src] = 0, all other d[v] = INF.";
}

int RouteMission::findEdgeIndexBetween(int fromId, int toId) const
{
    if (graph == nullptr)
    {
        return -1;
    }

    int eCount = graph->getEdgeListSize();
    int bestIdx = -1;
    int bestWeight = INF_COST;

    for (int i = 0; i < eCount; i++)
    {
        Edge edge;
        if (!graph->getEdgeAtIndex(i, edge))
        {
            continue;
        }

        bool match = (edge.getFrom() == fromId && edge.getTo() == toId) ||
            (!edge.isDirected() && edge.getFrom() == toId && edge.getTo() == fromId);

        if (match && edge.getWeight() < bestWeight)
        {
            bestWeight = edge.getWeight();
            bestIdx = i;
        }
    }

    return bestIdx;
}

bool RouteMission::edgeWeight(int fromId, int toId, int& outCost) const
{
    int idx = findEdgeIndexBetween(fromId, toId);
    if (idx == -1)
    {
        return false;
    }

    Edge edge;
    if (!graph->getEdgeAtIndex(idx, edge))
    {
        return false;
    }

    outCost = edge.getWeight();
    return true;
}

bool RouteMission::checkGraph(string& err) const
{
    err = "";

    if (graph == nullptr)
    {
        err = "Graph is not available.";
        return false;
    }

    if (graph->isEmpty())
    {
        err = "Graph has no vertices.";
        return false;
    }

    if (!graph->validateGraph(err))
    {
        return false;
    }

    int eCount = graph->getEdgeListSize();
    for (int i = 0; i < eCount; i++)
    {
        Edge edge;
        if (!graph->getEdgeAtIndex(i, edge))
        {
            err = "Could not retrieve edge.";
            return false;
        }

        if (edge.getWeight() < 0)
        {
            err = "Dijkstra requires non-negative edge weights.";
            return false;
        }
    }

    return true;
}

void RouteMission::computeExpectedPathAndReverseDist()
{
    expectedPathSize = 0;
    for (int i = 0; i < stateSize; i++)
    {
        distToDest[i] = INF_COST;
    }

    int destIdx = graph->findVertexIndex(destId);
    if (destIdx == -1 || dist[destIdx] >= INF_COST)
    {
        return;
    }

    distToDest[destIdx] = 0;
    int eCount = graph->getEdgeListSize();
    for (int iter = 0; iter < stateSize - 1; iter++)
    {
        bool changed = false;
        for (int i = 0; i < eCount; i++)
        {
            Edge edge;
            if (!graph->getEdgeAtIndex(i, edge))
            {
                continue;
            }
            int uIdx = graph->findVertexIndex(edge.getFrom());
            int vIdx = graph->findVertexIndex(edge.getTo());
            int w = edge.getWeight();
            if (uIdx != -1 && vIdx != -1)
            {
                if (distToDest[vIdx] < INF_COST && w <= INF_COST - distToDest[vIdx] && distToDest[vIdx] + w < distToDest[uIdx])
                {
                    distToDest[uIdx] = distToDest[vIdx] + w;
                    changed = true;
                }
                if (!edge.isDirected() && distToDest[uIdx] < INF_COST && w <= INF_COST - distToDest[uIdx] && distToDest[uIdx] + w < distToDest[vIdx])
                {
                    distToDest[vIdx] = distToDest[uIdx] + w;
                    changed = true;
                }
            }
        }
        if (!changed)
        {
            break;
        }
    }

    if (stateSize > expectedPathCap)
    {
        delete[] expectedPath;
        expectedPathCap = stateSize;
        expectedPath = new int[expectedPathCap];
    }

    int* rev = new int[stateSize];
    int revLen = 0;
    int cur = destId;

    while (cur != -1 && revLen < stateSize)
    {
        rev[revLen] = cur;
        revLen++;

        if (cur == srcId)
        {
            break;
        }

        int curIdx = graph->findVertexIndex(cur);
        if (curIdx == -1)
        {
            break;
        }

        cur = prevNode[curIdx];
    }

    if (revLen > 0 && rev[revLen - 1] == srcId)
    {
        for (int i = revLen - 1; i >= 0; i--)
        {
            expectedPath[expectedPathSize] = rev[i];
            expectedPathSize++;
        }
    }

    delete[] rev;
}

void RouteMission::enterPathReconstructionOrFinalize()
{
    int destIdx = graph->findVertexIndex(destId);
    if (destIdx == -1 || dist[destIdx] >= INF_COST)
    {
        finalizeMission();
        return;
    }

    computeExpectedPathAndReverseDist();
    if (expectedPathSize <= 1)
    {
        finalizeMission();
        return;
    }

    if (stateSize > pathCap)
    {
        delete[] path;
        pathCap = stateSize;
        path = new int[pathCap];
    }

    activeNode = -1;
    activeDist = INF_COST;
    nbCursor = 0;

    path[0] = srcId;
    pathSize = 1;
    foundPath = false;
    totalCost = -1;
    phase = PHASE_RECONSTRUCT_PATH;

    note = "All nodes settled! Click the shortest path vertices in order from v" + to_string(srcId) + " to v" + to_string(destId) + ".";
    calcFormula = "Optimal cost to v" + to_string(destId) + " = " + to_string(dist[destIdx]) + ". Click next vertex from v" + to_string(srcId) + ".";
}

void RouteMission::buildPath()
{
    int destIdx = graph->findVertexIndex(destId);
    if (destIdx == -1 || dist[destIdx] >= INF_COST)
    {
        pathSize = 0;
        foundPath = false;
        totalCost = -1;
        return;
    }

    if (pathSize >= 2 && path[0] == srcId && path[pathSize - 1] == destId)
    {
        foundPath = true;
        totalCost = dist[destIdx];
        return;
    }

    pathSize = 0;
    foundPath = false;
    totalCost = -1;

    if (stateSize > pathCap)
    {
        delete[] path;
        pathCap = stateSize;
        path = new int[pathCap];
    }

    int* rev = new int[stateSize];
    int revLen = 0;
    int cur = destId;

    while (cur != -1 && revLen < stateSize)
    {
        rev[revLen] = cur;
        revLen++;

        if (cur == srcId)
        {
            break;
        }

        int curIdx = graph->findVertexIndex(cur);
        if (curIdx == -1)
        {
            break;
        }

        cur = prevNode[curIdx];
    }

    if (revLen > 0 && rev[revLen - 1] == srcId)
    {
        for (int i = revLen - 1; i >= 0; i--)
        {
            path[pathSize] = rev[i];
            pathSize++;
        }

        foundPath = true;
        totalCost = dist[destIdx];
    }
    else
    {
    }

    delete[] rev;
}

void RouteMission::computeHeatCap()
{
    // Reference optimal cost, computed up front (separately from the player's state)
    // so the budget is fixed from the first click.
    refCost = -1;
    int* ref = new int[stateSize];
    for (int i = 0; i < stateSize; i++) ref[i] = INF_COST;
    ref[graph->findVertexIndex(srcId)] = 0;

    for (int pass = 1; pass < stateSize; pass++)
    {
        for (int i = 0; i < graph->getEdgeListSize(); i++)
        {
            Edge e;
            if (!graph->getEdgeAtIndex(i, e)) continue;
            int u = graph->findVertexIndex(e.getFrom());
            int v = graph->findVertexIndex(e.getTo());
            int w = e.getWeight();
            if (u < 0 || v < 0) continue;
            if (ref[u] < INF_COST && ref[u] + w < ref[v]) ref[v] = ref[u] + w;
            if (!e.isDirected() && ref[v] < INF_COST && ref[v] + w < ref[u]) ref[u] = ref[v] + w;
        }
    }

    int d = ref[graph->findVertexIndex(destId)];
    delete[] ref;

    if (d < INF_COST)
    {
        refCost = d;
        heatCap = Act2Rules::routeBudget(d);
    }
    else
    {
        heatCap = Act2Rules::PENALTY_ONLY_BUDGET;
    }
}

int RouteMission::travelCost() const
{
    if (finished) return foundPath ? totalCost : 0;
    if (phase == PHASE_RECONSTRUCT_PATH && pathSize > 0)
    {
        int idx = graph->findVertexIndex(path[pathSize - 1]);
        if (idx >= 0) return dist[idx];
    }
    return 0;
}

int RouteMission::referenceCost() const
{
    return refCost;
}

void RouteMission::finalizeMission()
{
    activeNode = -1;
    activeDist = INF_COST;
    nbCursor = 0;
    phase = PHASE_COMPLETE;
    buildPath();
    finished = true;
    verified = verify(verifyNote);

    if (foundPath)
    {
        note = "Dijkstra complete: shortest path cost = " + to_string(totalCost) + ".";
        calcFormula = "Verified shortest path total cost = " + to_string(totalCost) + ".";
    }
    else
    {
        note = "Dijkstra complete: destination unreachable.";
        calcFormula = "Destination v" + to_string(destId) + " is unreachable (d = INF).";
    }
}

int RouteMission::findMinUnsettledCost() const
{
    int minCost = INF_COST;
    for (int i = 0; i < stateSize; i++)
    {
        if (!settledFlags[i] && dist[i] < minCost)
        {
            minCost = dist[i];
        }
    }
    return minCost;
}

int RouteMission::findDeterministicNextNode() const
{
    int minCost = findMinUnsettledCost();
    if (minCost >= INF_COST)
    {
        return -1;
    }

    int bestId = -1;
    for (int i = 0; i < stateSize; i++)
    {
        if (!settledFlags[i] && dist[i] == minCost)
        {
            int candId = graph->getVertexIdAtIndex(i);
            if (bestId == -1 || candId < bestId)
            {
                bestId = candId;
            }
        }
    }

    return bestId;
}

bool RouteMission::hasUnsettledNeighbours(int vId) const
{
    int nbCount = graph->getAdjacencyListSize(vId);
    for (int i = 0; i < nbCount; i++)
    {
        int nbId = -1;
        if (graph->getNeighbour(vId, i, nbId))
        {
            int nbIdx = graph->findVertexIndex(nbId);
            if (nbIdx != -1 && !settledFlags[nbIdx])
            {
                return true;
            }
        }
    }
    return false;
}

bool RouteMission::hasUncheckedUnsettledNeighbours(int vId) const
{
    int nbCount = graph->getAdjacencyListSize(vId);
    for (int i = 0; i < nbCount; i++)
    {
        int nbId = -1;
        if (graph->getNeighbour(vId, i, nbId))
        {
            int nbIdx = graph->findVertexIndex(nbId);
            if (nbIdx != -1 && !settledFlags[nbIdx] && !nbCheckedFlags[nbIdx])
            {
                return true;
            }
        }
    }
    return false;
}

bool RouteMission::settleVertex(int vId)
{
    int idx = graph->findVertexIndex(vId);
    if (idx == -1 || settledFlags[idx] || dist[idx] >= INF_COST)
    {
        return false;
    }

    while (!pq.isEmpty())
    {
        int topId = -1;
        int topCost = INF_COST;
        pq.peekMin(topId, topCost);
        int topIdx = graph->findVertexIndex(topId);
        if (topIdx == -1 || settledFlags[topIdx] || topCost != dist[topIdx])
        {
            pq.extractMin(topId, topCost);
        }
        else
        {
            break;
        }
    }

    settledFlags[idx] = true;
    activeNode = vId;
    activeDist = dist[idx];
    nbCursor = 0;
    stepNum++;

    for (int i = 0; i < stateSize; i++)
    {
        nbCheckedFlags[i] = false;
    }

    while (!pq.isEmpty())
    {
        int topId = -1;
        int topCost = INF_COST;
        pq.peekMin(topId, topCost);
        int topIdx = graph->findVertexIndex(topId);
        if (topIdx == -1 || settledFlags[topIdx] || topCost != dist[topIdx])
        {
            pq.extractMin(topId, topCost);
        }
        else
        {
            break;
        }
    }

    if (hasUnsettledNeighbours(activeNode))
    {
        phase = PHASE_RELAX_EDGES;
        note = "Settled v" + to_string(activeNode) + " (d=" + to_string(activeDist) + "). Click each incident edge or unsettled neighbor to relax.";
        calcFormula = "Settled min vertex v" + to_string(activeNode) + " with d[v" + to_string(activeNode) + "] = " + to_string(activeDist) + ".";
    }
    else
    {
        if (findMinUnsettledCost() >= INF_COST)
        {
            enterPathReconstructionOrFinalize();
        }
        else
        {
            phase = PHASE_SELECT_VERTEX;
            note = "Settled v" + to_string(activeNode) + " (no unsettled neighbors). Select next min vertex.";
            calcFormula = "Settled v" + to_string(activeNode) + " (d=" + to_string(activeDist) + "); no unsettled neighbors.";
        }
    }

    return true;
}

bool RouteMission::load(const Graph& srcGraph)
{
    delete graph;
    graph = new Graph(srcGraph);

    srcId = -1;
    destId = -1;
    active = false;
    finished = false;
    stepNum = 0;
    mistakeCount = 0;
    heatCap = 0;
    refCost = -1;

    resetAlgo();
    note = "Graph loaded.";

    return true;
}

bool RouteMission::start(int srcVertex, int destVertex)
{
    string err;
    if (!checkGraph(err))
    {
        note = err;
        return false;
    }

    if (!graph->containsVertex(srcVertex) || !graph->containsVertex(destVertex))
    {
        note = "Source or destination vertex does not exist.";
        return false;
    }

    srcId = srcVertex;
    destId = destVertex;
    active = true;
    finished = false;
    stepNum = 0;
    mistakeCount = 0;
    heatCap = 0;
    refCost = -1;

    resetAlgo();

    int srcIdx = graph->findVertexIndex(srcId);
    dist[srcIdx] = 0;
    pq.insert(srcId, 0);
    computeHeatCap();
    phase = PHASE_SELECT_VERTEX;

    note = "Click source vertex v" + to_string(srcId) + " (d = 0) to begin.";
    calcFormula = "Init: d[v" + to_string(srcId) + "] = 0, all other vertices = INF.";
    return true;
}

bool RouteMission::step()
{
    if (!active || finished || isFailed())
    {
        return false;
    }

    // No auto bypass: vertex selection and path tracing belong to the player.
    if (phase != PHASE_RELAX_EDGES || activeNode == -1)
    {
        note = expectedActionPrompt();
        return false;
    }

    lastFrom = -1;
    lastNb = -1;
    lastEdgeCost = 0;
    lastCandDist = INF_COST;
    lastRelaxed = false;

    int nbCount = graph->getAdjacencyListSize(activeNode);
    while (nbCursor < nbCount)
    {
        int nbId = -1;
        if (!graph->getNeighbour(activeNode, nbCursor, nbId))
        {
            nbCursor++;
            continue;
        }
        nbCursor++;

        int nbIdx = graph->findVertexIndex(nbId);
        if (nbIdx == -1 || settledFlags[nbIdx] || nbCheckedFlags[nbIdx])
        {
            continue;
        }

        return pickEdge(activeNode, nbId);
    }

    if (findMinUnsettledCost() >= INF_COST)
    {
        enterPathReconstructionOrFinalize();
    }
    else
    {
        phase = PHASE_SELECT_VERTEX;
        note = "Finished edges of v" + to_string(activeNode) + ". Select next min vertex.";
    }

    return true;
}

bool RouteMission::run()
{
    // Finishes the edges of the current vertex, then pauses at the next decision.
    if (!active || finished || phase != PHASE_RELAX_EDGES)
    {
        return false;
    }

    while (!finished && phase == PHASE_RELAX_EDGES)
    {
        if (!step())
        {
            return false;
        }
    }

    return true;
}

void RouteMission::reset()
{
    srcId = -1;
    destId = -1;
    active = false;
    finished = false;
    stepNum = 0;
    mistakeCount = 0;
    heatCap = 0;
    refCost = -1;

    resetAlgo();
    note = "Mission reset.";
}

void RouteMission::markAutoSimulated()
{
    autoRunUsed = true;
}

bool RouteMission::isAutoSimulated() const
{
    return autoRunUsed;
}

bool RouteMission::pickEdge(int fromId, int toId)
{
    if (!active || finished || isFailed())
    {
        return false;
    }

    if (phase != PHASE_RELAX_EDGES || activeNode == -1)
    {
        mistakeCount++;
        note = (phase == PHASE_SELECT_VERTEX)
            ? "Mistake: select the minimum-distance unsettled vertex first."
            : "Mistake: click the shortest-path vertices in order.";
        return false;
    }

    if (fromId != activeNode && toId != activeNode)
    {
        mistakeCount++;
        note = "Mistake: edge (" + to_string(fromId) + ", " + to_string(toId) + ") is not connected to active v" + to_string(activeNode) + ".";
        return false;
    }

    int nbId = (fromId == activeNode) ? toId : fromId;
    int edgeIdx = findEdgeIndexBetween(activeNode, nbId);
    int w = 0;
    if (edgeIdx == -1 || !edgeWeight(activeNode, nbId, w))
    {
        mistakeCount++;
        note = "Mistake: no valid edge from v" + to_string(activeNode) + " to v" + to_string(nbId) + ".";
        return false;
    }

    int nbIdx = graph->findVertexIndex(nbId);
    if (nbIdx == -1)
    {
        mistakeCount++;
        note = "Mistake: no valid edge from v" + to_string(activeNode) + " to v" + to_string(nbId) + ".";
        return false;
    }

    // Adjacent but settled / already relaxed: not a listed mistake, so ignore safely.
    if (settledFlags[nbIdx])
    {
        note = "v" + to_string(nbId) + " is already settled; nothing to relax on that edge.";
        return false;
    }

    if (nbCheckedFlags[nbIdx])
    {
        note = "Edge v" + to_string(activeNode) + " -> v" + to_string(nbId) + " was already checked.";
        return false;
    }

    nbCheckedFlags[nbIdx] = true;
    lastFrom = activeNode;
    lastNb = nbId;
    lastEdgeCost = w;
    lastCandDist = INF_COST;
    lastRelaxed = false;

    int oldDist = dist[nbIdx];
    string oldDistStr = (oldDist >= INF_COST) ? "INF" : to_string(oldDist);

    if (activeDist < INF_COST && w <= INF_COST - activeDist)
    {
        int alt = activeDist + w;
        lastCandDist = alt;

        if (alt < dist[nbIdx])
        {
            dist[nbIdx] = alt;
            prevNode[nbIdx] = activeNode;
            pq.insert(nbId, alt);
            lastRelaxed = true;
            if (edgeIdx >= 0 && edgeIdx < edgeFlagCount)
            {
                edgeRelaxedFlags[edgeIdx] = true;
            }
            calcFormula = "d[v" + to_string(activeNode) + "] + w = " + to_string(activeDist) + " + " + to_string(w) + " = " + to_string(alt) + " < d[v" + to_string(nbId) + "] (" + oldDistStr + ") -> UPDATE d[v" + to_string(nbId) + "] = " + to_string(alt);
        }
        else
        {
            calcFormula = "d[v" + to_string(activeNode) + "] + w = " + to_string(activeDist) + " + " + to_string(w) + " = " + to_string(alt) + " >= d[v" + to_string(nbId) + "] (" + oldDistStr + ") -> NO UPDATE";
        }
    }

    stepNum++;

    if (!hasUncheckedUnsettledNeighbours(activeNode))
    {
        if (findMinUnsettledCost() >= INF_COST)
        {
            enterPathReconstructionOrFinalize();
            return true;
        }
        phase = PHASE_SELECT_VERTEX;
        note = (lastRelaxed
            ? "Relaxed v" + to_string(activeNode) + " -> v" + to_string(nbId) + " (d=" + to_string(lastCandDist) + "). "
            : "Checked v" + to_string(activeNode) + " -> v" + to_string(nbId) + " (no update). ")
            + "All edges done - select next min vertex.";
    }
    else
    {
        note = lastRelaxed
            ? "Relaxed v" + to_string(activeNode) + " -> v" + to_string(nbId) + " (new d = " + to_string(lastCandDist) + "). Relax remaining edges."
            : "Checked v" + to_string(activeNode) + " -> v" + to_string(nbId) + " (cand = " + to_string(lastCandDist) + ", no update). Relax remaining edges.";
    }

    return true;
}

bool RouteMission::pickNode(int vId)
{
    if (!active || finished || isFailed())
    {
        return false;
    }

    if (phase == PHASE_RECONSTRUCT_PATH)
    {
        int idx = graph->findVertexIndex(vId);
        if (idx == -1 || pathSize <= 0)
        {
            mistakeCount++;
            note = "Mistake: invalid vertex selected.";
            return false;
        }

        int curTail = path[pathSize - 1];
        if (vId == curTail)
        {
            note = "Vertex v" + to_string(vId) + " is already selected. Click the next vertex on the shortest path.";
            return false;
        }

        int w = 0;
        int curTailIdx = graph->findVertexIndex(curTail);
        int destIdx = graph->findVertexIndex(destId);
        bool validStep = false;

        if (curTailIdx != -1 && destIdx != -1 && edgeWeight(curTail, vId, w))
        {
            if (dist[curTailIdx] < INF_COST && dist[curTailIdx] + w == dist[idx] &&
                distToDest[idx] < INF_COST && dist[idx] + distToDest[idx] == dist[destIdx])
            {
                validStep = true;
            }
        }

        if (!validStep)
        {
            mistakeCount++;
            note = "Mistake: v" + to_string(vId) + " is not the next shortest-path step from v" + to_string(curTail) + ".";
            calcFormula = "Invalid path step v" + to_string(curTail) + " -> v" + to_string(vId) + ": check d[u] + w(u,v) = d[v].";
            return false;
        }

        if (pathSize >= pathCap)
        {
            int nextCap = pathCap * 2;
            int* nextArr = new int[nextCap];
            for (int i = 0; i < pathSize; i++)
            {
                nextArr[i] = path[i];
            }
            delete[] path;
            path = nextArr;
            pathCap = nextCap;
        }

        path[pathSize] = vId;
        pathSize++;
        stepNum++;

        calcFormula = "Path edge v" + to_string(curTail) + " -> v" + to_string(vId) + " (+" + to_string(w) + "): cumulative cost = " + to_string(dist[idx]) + ".";

        if (vId == destId)
        {
            finalizeMission();
        }
        else
        {
            note = "Good! Path so far ends at v" + to_string(vId) + " (cost " + to_string(dist[idx]) + "). Click next vertex toward v" + to_string(destId) + ".";
        }
        return true;
    }

    if (phase == PHASE_RELAX_EDGES)
    {
        if (vId == activeNode)
        {
            note = "Vertex v" + to_string(vId) + " is active. Click an incident edge or neighbor vertex to relax it.";
            return false;
        }

        if (findEdgeIndexBetween(activeNode, vId) != -1)
        {
            return pickEdge(activeNode, vId);
        }

        mistakeCount++;
        note = "Mistake: v" + to_string(vId) + " is not an adjacent neighbor of active v" + to_string(activeNode) + ".";
        return false;
    }

    int minCost = findMinUnsettledCost();
    int idx = graph->findVertexIndex(vId);

    if (idx == -1)
    {
        mistakeCount++;
        note = "Mistake: invalid vertex selected.";
        return false;
    }

    if (settledFlags[idx])
    {
        // Spec: clicking an already-settled vertex during SELECT MIN is ignored safely (no penalty).
        note = "v" + to_string(vId) + " is already settled. Select an unsettled vertex with min dist = " + to_string(minCost) + ".";
        return false;
    }

    if (minCost >= INF_COST || dist[idx] != minCost)
    {
        mistakeCount++;
        string dStr = (dist[idx] >= INF_COST) ? "INF" : to_string(dist[idx]);
        note = "Mistake: v" + to_string(vId) + " has d=" + dStr + ", but minimum unsettled distance is " + to_string(minCost) + ".";
        return false;
    }

    lastFrom = -1;
    lastNb = -1;
    lastEdgeCost = 0;
    lastCandDist = INF_COST;
    lastRelaxed = false;

    return settleVertex(vId);
}

int RouteMission::src() const
{
    return srcId;
}

int RouteMission::dest() const
{
    return destId;
}

int RouteMission::currentPhase() const
{
    return phase;
}

int RouteMission::currNode() const
{
    return activeNode;
}

int RouteMission::currDist() const
{
    return activeDist;
}

int RouteMission::currFrom() const
{
    return lastFrom;
}

int RouteMission::currNb() const
{
    return lastNb;
}

int RouteMission::edgeCost() const
{
    return lastEdgeCost;
}

int RouteMission::candDist() const
{
    return lastCandDist;
}

bool RouteMission::relaxed() const
{
    return lastRelaxed;
}

int RouteMission::steps() const
{
    return stepNum;
}

string RouteMission::status() const
{
    return note;
}

string RouteMission::validationStatus() const
{
    return verifyNote;
}

string RouteMission::calculationText() const
{
    return calcFormula;
}

string RouteMission::expectedActionPrompt() const
{
    if (!active)
    {
        return "Click source vertex or STEP to begin.";
    }
    if (finished)
    {
        return foundPath ? "Shortest path verified. Review results." : "Traversal finished (destination unreachable).";
    }
    if (phase == PHASE_RECONSTRUCT_PATH)
    {
        int curTail = (pathSize > 0) ? path[pathSize - 1] : srcId;
        return "Click next vertex on shortest path from v" + to_string(curTail) + " to v" + to_string(destId) + ".";
    }
    if (phase == PHASE_SELECT_VERTEX)
    {
        int minCost = findMinUnsettledCost();
        if (minCost >= INF_COST)
        {
            return "Press STEP to finalize unreachable vertices.";
        }
        return "Click an unsettled vertex with min dist = " + to_string(minCost) + " (or press STEP).";
    }
    return "Click an incident edge or neighbor of v" + to_string(activeNode) + " to relax (or press STEP).";
}

bool RouteMission::started() const
{
    return active;
}

bool RouteMission::done() const
{
    return finished;
}

bool RouteMission::pathReady() const
{
    return foundPath;
}

bool RouteMission::isVerified() const
{
    return verified;
}

bool RouteMission::isPassed() const
{
    return finished && verified && !isFailed();
}

bool RouteMission::isFailed() const
{
    if (!active)
    {
        return false;
    }
    if (finished && !verified)
    {
        return true;
    }
    return Act2Rules::isFailed(mistakeCount, heat(), heatCap);
}

int RouteMission::cost() const
{
    return totalCost;
}

bool RouteMission::distAt(int vId, int& outDist) const
{
    if (graph == nullptr)
    {
        return false;
    }

    int idx = graph->findVertexIndex(vId);
    if (idx == -1 || idx >= stateSize)
    {
        return false;
    }

    outDist = dist[idx];
    return true;
}

bool RouteMission::nodeSettled(int vId) const
{
    if (graph == nullptr)
    {
        return false;
    }

    int idx = graph->findVertexIndex(vId);
    if (idx == -1 || idx >= stateSize)
    {
        return false;
    }

    return settledFlags[idx];
}

bool RouteMission::prevOf(int vId, int& outPrev) const
{
    if (graph == nullptr)
    {
        return false;
    }

    int idx = graph->findVertexIndex(vId);
    if (idx == -1 || idx >= stateSize)
    {
        return false;
    }

    outPrev = prevNode[idx];
    return true;
}

bool RouteMission::isEdgeRelaxed(int fromId, int toId) const
{
    int idx = findEdgeIndexBetween(fromId, toId);
    if (idx < 0 || idx >= edgeFlagCount)
    {
        return false;
    }
    return edgeRelaxedFlags[idx];
}

int RouteMission::pathLen() const
{
    return pathSize;
}

bool RouteMission::pathAt(int idx, int& outId) const
{
    if (idx < 0 || idx >= pathSize)
    {
        return false;
    }

    outId = path[idx];
    return true;
}

int RouteMission::heapCount() const
{
    return pq.getSize();
}

bool RouteMission::heapEntryAt(int idx, int& outVertexId, int& outPriority) const
{
    return pq.nodeAt(idx, outVertexId, outPriority);
}

int RouteMission::mistakes() const
{
    return mistakeCount;
}

int RouteMission::heat() const
{
    return active ? travelCost() + mistakeCount * Act2Rules::MISTAKE_HEAT : 0;
}

int RouteMission::heatBudget() const
{
    return heatCap;
}

int RouteMission::stars() const
{
    if (!isPassed())
    {
        return 0;
    }
    if (!foundPath)
    {
        return Act2Rules::penaltyStars(mistakeCount, autoRunUsed);
    }
    return Act2Rules::routeStars(totalCost, refCost, mistakeCount);
}

bool RouteMission::verify(string& err) const
{
    err = "";

    if (!active)
    {
        err = "Mission has not been started.";
        return false;
    }

    if (!finished)
    {
        err = "Mission is not completed.";
        return false;
    }

    int srcIdx = graph->findVertexIndex(srcId);
    int destIdx = graph->findVertexIndex(destId);
    if (srcIdx == -1 || destIdx == -1)
    {
        err = "Source or destination vertex is invalid.";
        return false;
    }

    if (dist[srcIdx] != 0)
    {
        err = "Source vertex distance is not zero.";
        return false;
    }

    int eCount = graph->getEdgeListSize();
    for (int i = 0; i < eCount; i++)
    {
        Edge edge;
        if (!graph->getEdgeAtIndex(i, edge))
        {
            err = "Edge inspection failed during validation.";
            return false;
        }
        if (edge.getWeight() < 0)
        {
            err = "Negative edge weight detected in Dijkstra validation.";
            return false;
        }
    }

    for (int i = 0; i < stateSize; i++)
    {
        int vId = graph->getVertexIdAtIndex(i);
        int pId = prevNode[i];
        if (pId != -1)
        {
            int pIdx = graph->findVertexIndex(pId);
            int w = 0;
            if (pIdx == -1 || !edgeWeight(pId, vId, w) || dist[pIdx] >= INF_COST || dist[pIdx] + w != dist[i])
            {
                err = "Predecessor link does not match distance table.";
                return false;
            }
        }
    }

    for (int i = 0; i < eCount; i++)
    {
        Edge edge;
        if (!graph->getEdgeAtIndex(i, edge))
        {
            continue;
        }

        int uIdx = graph->findVertexIndex(edge.getFrom());
        int vIdx = graph->findVertexIndex(edge.getTo());
        int w = edge.getWeight();

        if (uIdx != -1 && vIdx != -1)
        {
            if (dist[uIdx] < INF_COST && w <= INF_COST - dist[uIdx] && dist[uIdx] + w < dist[vIdx])
            {
                err = "Shortest-path optimality violated.";
                return false;
            }
            if (!edge.isDirected() && dist[vIdx] < INF_COST && w <= INF_COST - dist[vIdx] && dist[vIdx] + w < dist[uIdx])
            {
                err = "Undirected shortest-path optimality violated.";
                return false;
            }
        }
    }

    if (!foundPath)
    {
        if (dist[destIdx] < INF_COST)
        {
            err = "Destination is reachable, but no path was reconstructed.";
            return false;
        }
        err = "Destination is unreachable (verified).";
        return true;
    }

    if (pathSize <= 0 || path[0] != srcId || path[pathSize - 1] != destId)
    {
        err = "Reconstructed path endpoints do not match source and destination.";
        return false;
    }

    int sum = 0;
    for (int i = 0; i < pathSize - 1; i++)
    {
        int w = 0;
        if (!edgeWeight(path[i], path[i + 1], w))
        {
            err = "Reconstructed path contains a non-existent edge.";
            return false;
        }
        if (w > INF_COST - sum)
        {
            err = "Path cost overflow.";
            return false;
        }
        sum += w;
    }

    if (sum != totalCost || totalCost != dist[destIdx])
    {
        err = "Path total weight does not match reported shortest distance.";
        return false;
    }

    err = "Shortest path and optimality verified.";
    return true;
}

const Graph& RouteMission::getGraph() const
{
    return *graph;
}