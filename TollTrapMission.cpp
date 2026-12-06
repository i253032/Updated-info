#include "TollTrapMission.h"
#include "Act2Rules.h"
#include "Graph.h"
#include "Edge.h"

using namespace std;

TollTrapMission::TollTrapMission()
{
    graph = new Graph();

    srcId = -1;
    destId = -1;
    active = false;
    finished = false;
    foundPath = false;
    expectedFoundPath = false;
    negCycleFound = false;
    destAffected = false;
    verified = false;
    autoRunUsed = false;

    questionStep = 0;
    cycleAnswered = false;
    cycleAnswerCorrect = false;
    destAffectedAnswered = false;
    destAffectedAnswerCorrect = false;

    phase = PHASE_RELAX_PASSES;
    stepNum = 0;
    passNum = 1;
    edgeCursor = 0;
    dirPhase = 0;
    passChanged = false;

    lastFrom = -1;
    lastTo = -1;
    lastCost = 0;
    lastPrevDestDist = INF_COST;
    lastCand = INF_COST;
    lastRelaxed = false;
    cycleVertex = -1;

    totalCost = -1;
    mistakeCount = 0;
    heatCap = DEFAULT_HEAT_CAP;

    dist = nullptr;
    prevNode = nullptr;
    cycleAffected = nullptr;
    distToDest = nullptr;
    edgeRelaxedFlags = nullptr;
    edgeCycleFlags = nullptr;
    edgeFlagCount = 0;
    stateSize = 0;

    pathCap = 4;
    pathSize = 0;
    path = new int[pathCap];

    expectedPathCap = 4;
    expectedPathSize = 0;
    expectedPath = new int[expectedPathCap];

    cyclePathCap = 4;
    cyclePathSize = 0;
    cyclePath = new int[cyclePathCap];
    cycleTotalWeight = 0;

    note = "Mission not started.";
    verifyNote = "Not verified.";
    calcFormula = "Awaiting mission start.";
}

TollTrapMission::TollTrapMission(const Graph& srcGraph)
{
    graph = new Graph(srcGraph);

    srcId = -1;
    destId = -1;
    active = false;
    finished = false;
    foundPath = false;
    expectedFoundPath = false;
    negCycleFound = false;
    destAffected = false;
    verified = false;
    autoRunUsed = false;

    questionStep = 0;
    cycleAnswered = false;
    cycleAnswerCorrect = false;
    destAffectedAnswered = false;
    destAffectedAnswerCorrect = false;

    phase = PHASE_RELAX_PASSES;
    stepNum = 0;
    passNum = 1;
    edgeCursor = 0;
    dirPhase = 0;
    passChanged = false;

    lastFrom = -1;
    lastTo = -1;
    lastCost = 0;
    lastPrevDestDist = INF_COST;
    lastCand = INF_COST;
    lastRelaxed = false;
    cycleVertex = -1;

    totalCost = -1;
    mistakeCount = 0;
    heatCap = DEFAULT_HEAT_CAP;

    dist = nullptr;
    prevNode = nullptr;
    cycleAffected = nullptr;
    distToDest = nullptr;
    edgeRelaxedFlags = nullptr;
    edgeCycleFlags = nullptr;
    edgeFlagCount = 0;
    stateSize = 0;

    pathCap = 4;
    pathSize = 0;
    path = new int[pathCap];

    expectedPathCap = 4;
    expectedPathSize = 0;
    expectedPath = new int[expectedPathCap];

    cyclePathCap = 4;
    cyclePathSize = 0;
    cyclePath = new int[cyclePathCap];
    cycleTotalWeight = 0;

    allocState();
    note = "Graph loaded.";
    verifyNote = "Not verified.";
    calcFormula = "Graph loaded.";
}

TollTrapMission::TollTrapMission(const TollTrapMission& other)
{
    graph = new Graph(*other.graph);

    srcId = other.srcId;
    destId = other.destId;
    active = other.active;
    finished = other.finished;
    foundPath = other.foundPath;
    expectedFoundPath = other.expectedFoundPath;
    negCycleFound = other.negCycleFound;
    destAffected = other.destAffected;
    verified = other.verified;
    autoRunUsed = other.autoRunUsed;

    questionStep = other.questionStep;
    cycleAnswered = other.cycleAnswered;
    cycleAnswerCorrect = other.cycleAnswerCorrect;
    destAffectedAnswered = other.destAffectedAnswered;
    destAffectedAnswerCorrect = other.destAffectedAnswerCorrect;

    phase = other.phase;
    stepNum = other.stepNum;
    passNum = other.passNum;
    edgeCursor = other.edgeCursor;
    dirPhase = other.dirPhase;
    passChanged = other.passChanged;

    lastFrom = other.lastFrom;
    lastTo = other.lastTo;
    lastCost = other.lastCost;
    lastPrevDestDist = other.lastPrevDestDist;
    lastCand = other.lastCand;
    lastRelaxed = other.lastRelaxed;
    cycleVertex = other.cycleVertex;

    totalCost = other.totalCost;
    mistakeCount = other.mistakeCount;
    heatCap = other.heatCap;

    stateSize = other.stateSize;
    if (stateSize > 0)
    {
        dist = new int[stateSize];
        prevNode = new int[stateSize];
        cycleAffected = new bool[stateSize];
        distToDest = new int[stateSize];

        for (int i = 0; i < stateSize; i++)
        {
            dist[i] = other.dist[i];
            prevNode[i] = other.prevNode[i];
            cycleAffected[i] = other.cycleAffected[i];
            distToDest[i] = other.distToDest[i];
        }
    }
    else
    {
        dist = nullptr;
        prevNode = nullptr;
        cycleAffected = nullptr;
        distToDest = nullptr;
    }

    edgeFlagCount = other.edgeFlagCount;
    if (edgeFlagCount > 0)
    {
        edgeRelaxedFlags = new bool[edgeFlagCount];
        edgeCycleFlags = new bool[edgeFlagCount];
        for (int i = 0; i < edgeFlagCount; i++)
        {
            edgeRelaxedFlags[i] = other.edgeRelaxedFlags[i];
            edgeCycleFlags[i] = other.edgeCycleFlags[i];
        }
    }
    else
    {
        edgeRelaxedFlags = nullptr;
        edgeCycleFlags = nullptr;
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

    cyclePathCap = other.cyclePathCap;
    cyclePathSize = other.cyclePathSize;
    cyclePath = new int[cyclePathCap];
    for (int i = 0; i < cyclePathSize; i++)
    {
        cyclePath[i] = other.cyclePath[i];
    }
    cycleTotalWeight = other.cycleTotalWeight;

    note = other.note;
    verifyNote = other.verifyNote;
    calcFormula = other.calcFormula;
}

TollTrapMission::~TollTrapMission()
{
    delete graph;
    graph = nullptr;

    freeState();

    delete[] path;
    path = nullptr;

    delete[] expectedPath;
    expectedPath = nullptr;

    delete[] cyclePath;
    cyclePath = nullptr;
}

TollTrapMission& TollTrapMission::operator=(const TollTrapMission& other)
{
    if (this != &other)
    {
        Graph* nextGraph = new Graph(*other.graph);

        int* nextDist = (other.stateSize > 0) ? new int[other.stateSize] : nullptr;
        int* nextPrev = (other.stateSize > 0) ? new int[other.stateSize] : nullptr;
        bool* nextAffected = (other.stateSize > 0) ? new bool[other.stateSize] : nullptr;
        int* nextDistToDest = (other.stateSize > 0) ? new int[other.stateSize] : nullptr;
        bool* nextRelaxedFlags = (other.edgeFlagCount > 0) ? new bool[other.edgeFlagCount] : nullptr;
        bool* nextCycleFlags = (other.edgeFlagCount > 0) ? new bool[other.edgeFlagCount] : nullptr;
        int* nextPath = new int[other.pathCap];
        int* nextExpectedPath = new int[other.expectedPathCap];
        int* nextCyclePath = new int[other.cyclePathCap];

        for (int i = 0; i < other.stateSize; i++)
        {
            nextDist[i] = other.dist[i];
            nextPrev[i] = other.prevNode[i];
            nextAffected[i] = other.cycleAffected[i];
            nextDistToDest[i] = other.distToDest[i];
        }

        for (int i = 0; i < other.edgeFlagCount; i++)
        {
            nextRelaxedFlags[i] = other.edgeRelaxedFlags[i];
            nextCycleFlags[i] = other.edgeCycleFlags[i];
        }

        for (int i = 0; i < other.pathSize; i++)
        {
            nextPath[i] = other.path[i];
        }

        for (int i = 0; i < other.expectedPathSize; i++)
        {
            nextExpectedPath[i] = other.expectedPath[i];
        }

        for (int i = 0; i < other.cyclePathSize; i++)
        {
            nextCyclePath[i] = other.cyclePath[i];
        }

        delete graph;
        freeState();
        delete[] path;
        delete[] expectedPath;
        delete[] cyclePath;

        graph = nextGraph;
        dist = nextDist;
        prevNode = nextPrev;
        cycleAffected = nextAffected;
        distToDest = nextDistToDest;
        stateSize = other.stateSize;

        edgeRelaxedFlags = nextRelaxedFlags;
        edgeCycleFlags = nextCycleFlags;
        edgeFlagCount = other.edgeFlagCount;

        path = nextPath;
        pathCap = other.pathCap;
        pathSize = other.pathSize;

        expectedPath = nextExpectedPath;
        expectedPathCap = other.expectedPathCap;
        expectedPathSize = other.expectedPathSize;

        cyclePath = nextCyclePath;
        cyclePathCap = other.cyclePathCap;
        cyclePathSize = other.cyclePathSize;
        cycleTotalWeight = other.cycleTotalWeight;

        srcId = other.srcId;
        destId = other.destId;
        active = other.active;
        finished = other.finished;
        foundPath = other.foundPath;
        expectedFoundPath = other.expectedFoundPath;
        negCycleFound = other.negCycleFound;
        destAffected = other.destAffected;
        verified = other.verified;
        autoRunUsed = other.autoRunUsed;

        questionStep = other.questionStep;
        cycleAnswered = other.cycleAnswered;
        cycleAnswerCorrect = other.cycleAnswerCorrect;
        destAffectedAnswered = other.destAffectedAnswered;
        destAffectedAnswerCorrect = other.destAffectedAnswerCorrect;

        phase = other.phase;
        stepNum = other.stepNum;
        passNum = other.passNum;
        edgeCursor = other.edgeCursor;
        dirPhase = other.dirPhase;
        passChanged = other.passChanged;

        lastFrom = other.lastFrom;
        lastTo = other.lastTo;
        lastCost = other.lastCost;
        lastPrevDestDist = other.lastPrevDestDist;
        lastCand = other.lastCand;
        lastRelaxed = other.lastRelaxed;
        cycleVertex = other.cycleVertex;

        totalCost = other.totalCost;
        mistakeCount = other.mistakeCount;
        heatCap = other.heatCap;

        note = other.note;
        verifyNote = other.verifyNote;
        calcFormula = other.calcFormula;
    }

    return *this;
}

void TollTrapMission::freeState()
{
    delete[] dist;
    delete[] prevNode;
    delete[] cycleAffected;
    delete[] distToDest;
    delete[] edgeRelaxedFlags;
    delete[] edgeCycleFlags;

    dist = nullptr;
    prevNode = nullptr;
    cycleAffected = nullptr;
    distToDest = nullptr;
    edgeRelaxedFlags = nullptr;
    edgeCycleFlags = nullptr;
    edgeFlagCount = 0;
    stateSize = 0;
}

void TollTrapMission::allocState()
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
            prevNode = new int[stateSize];
            cycleAffected = new bool[stateSize];
            distToDest = new int[stateSize];
        }

        if (edgeFlagCount > 0)
        {
            edgeRelaxedFlags = new bool[edgeFlagCount];
            edgeCycleFlags = new bool[edgeFlagCount];
        }
    }

    for (int i = 0; i < stateSize; i++)
    {
        dist[i] = INF_COST;
        prevNode[i] = -1;
        cycleAffected[i] = false;
        distToDest[i] = INF_COST;
    }

    for (int i = 0; i < edgeFlagCount; i++)
    {
        edgeRelaxedFlags[i] = false;
        edgeCycleFlags[i] = false;
    }
}

void TollTrapMission::resetAlgo()
{
    allocState();

    phase = PHASE_RELAX_PASSES;
    passNum = 1;
    edgeCursor = 0;
    dirPhase = 0;
    passChanged = false;

    lastFrom = -1;
    lastTo = -1;
    lastCost = 0;
    lastPrevDestDist = INF_COST;
    lastCand = INF_COST;
    lastRelaxed = false;
    cycleVertex = -1;

    foundPath = false;
    expectedFoundPath = false;
    negCycleFound = false;
    destAffected = false;
    verified = false;
    autoRunUsed = false;

    questionStep = 0;
    cycleAnswered = false;
    cycleAnswerCorrect = false;
    destAffectedAnswered = false;
    destAffectedAnswerCorrect = false;

    pathSize = 0;
    expectedPathSize = 0;
    totalCost = -1;

    cyclePathSize = 0;
    cycleTotalWeight = 0;
    verifyNote = "Not verified.";
    calcFormula = "Init: d[src] = 0, all other d[v] = INF.";
}

int TollTrapMission::findDirectedEdgeIndex(int fromId, int toId) const
{
    if (graph == nullptr)
    {
        return -1;
    }

    int eCount = graph->getEdgeListSize();
    int bestIdx = -1;
    int bestCost = INF_COST;

    for (int i = 0; i < eCount; i++)
    {
        Edge edge;
        if (!graph->getEdgeAtIndex(i, edge))
        {
            continue;
        }

        bool match = (edge.getFrom() == fromId && edge.getTo() == toId) ||
            (!edge.isDirected() && edge.getFrom() == toId && edge.getTo() == fromId);

        if (match && edge.getWeight() < bestCost)
        {
            bestCost = edge.getWeight();
            bestIdx = i;
        }
    }

    return bestIdx;
}

bool TollTrapMission::edgeWeight(int fromId, int toId, int& outCost) const
{
    int idx = findDirectedEdgeIndex(fromId, toId);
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

int TollTrapMission::safeAdd(int baseDist, int weight) const
{
    if (baseDist >= INF_COST)
    {
        return INF_COST;
    }

    if (weight > 0 && baseDist > INF_COST - weight)
    {
        return INF_COST;
    }

    if (weight < 0 && baseDist < MIN_COST - weight)
    {
        return MIN_COST;
    }

    return baseDist + weight;
}

void TollTrapMission::computeExpectedPathAndReverseDist()
{
    expectedPathSize = 0;
    expectedFoundPath = false;

    for (int i = 0; i < stateSize; i++)
    {
        distToDest[i] = INF_COST;
    }

    if (destAffected)
    {
        return;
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
            if (uIdx != -1 && vIdx != -1 && !cycleAffected[uIdx] && !cycleAffected[vIdx])
            {
                if (distToDest[vIdx] < INF_COST && safeAdd(distToDest[vIdx], w) < distToDest[uIdx])
                {
                    distToDest[uIdx] = safeAdd(distToDest[vIdx], w);
                    changed = true;
                }
                if (!edge.isDirected() && distToDest[uIdx] < INF_COST && safeAdd(distToDest[uIdx], w) < distToDest[vIdx])
                {
                    distToDest[vIdx] = safeAdd(distToDest[uIdx], w);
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
        expectedFoundPath = true;
    }

    delete[] rev;
}

void TollTrapMission::buildPath()
{
    if (destAffected)
    {
        pathSize = 0;
        foundPath = false;
        totalCost = -1;
        return;
    }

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

    for (int i = 0; i < expectedPathSize; i++)
    {
        path[pathSize] = expectedPath[i];
        pathSize++;
    }

    if (pathSize >= 2 && path[0] == srcId && path[pathSize - 1] == destId)
    {
        foundPath = true;
        totalCost = dist[destIdx];
    }
}

void TollTrapMission::reconstructNegativeCycle()
{
    cyclePathSize = 0;
    cycleTotalWeight = 0;

    if (!negCycleFound || stateSize <= 0)
    {
        return;
    }

    // Independent Bellman-Ford with its own predecessors, so the witness cycle
    // is always found, whatever order the player relaxed edges in.
    long long* d = new long long[stateSize];
    int* pre = new int[stateSize];
    bool* seen = new bool[stateSize];
    for (int i = 0; i < stateSize; i++) { d[i] = 0; pre[i] = -1; seen[i] = false; }
    seen[graph->findVertexIndex(srcId)] = true;

    int last = -1;
    for (int pass = 0; pass < stateSize; pass++)
    {
        last = -1;
        for (int i = 0; i < graph->getEdgeListSize(); i++)
        {
            Edge e;
            if (!graph->getEdgeAtIndex(i, e)) continue;
            for (int dir = 0; dir < (e.isDirected() ? 1 : 2); dir++)
            {
                int u = graph->findVertexIndex(dir == 0 ? e.getFrom() : e.getTo());
                int v = graph->findVertexIndex(dir == 0 ? e.getTo() : e.getFrom());
                if (u < 0 || v < 0 || !seen[u]) continue;
                if (!seen[v] || d[u] + e.getWeight() < d[v])
                {
                    seen[v] = true;
                    d[v] = d[u] + e.getWeight();
                    pre[v] = u;
                    last = v;
                }
            }
        }
    }

    for (int i = 0; i < stateSize && last >= 0; i++) last = pre[last];
    int cur = (last >= 0) ? graph->getVertexIdAtIndex(last) : -1;
    int* preId = new int[stateSize];
    for (int i = 0; i < stateSize; i++) preId[i] = (pre[i] >= 0) ? graph->getVertexIdAtIndex(pre[i]) : -1;
    delete[] d;
    delete[] pre;
    delete[] seen;

    if (cur == -1)
    {
        delete[] preId;
        return;
    }

    int* rev = new int[stateSize + 2];
    int revLen = 0;
    int walk = cur;

    for (int step = 0; step <= stateSize + 1; step++)
    {
        rev[revLen] = walk;
        revLen++;

        int foundRepeat = -1;
        for (int k = 0; k < revLen - 1; k++)
        {
            if (rev[k] == walk)
            {
                foundRepeat = k;
                break;
            }
        }

        if (foundRepeat != -1)
        {
            int cycleLenCount = revLen - foundRepeat;
            if (cycleLenCount > cyclePathCap)
            {
                delete[] cyclePath;
                cyclePathCap = cycleLenCount + 2;
                cyclePath = new int[cyclePathCap];
            }

            cyclePathSize = 0;
            for (int k = revLen - 1; k >= foundRepeat; k--)
            {
                cyclePath[cyclePathSize] = rev[k];
                cyclePathSize++;
            }

            cycleTotalWeight = 0;
            for (int k = 0; k < cyclePathSize - 1; k++)
            {
                int uId = cyclePath[k];
                int vId = cyclePath[k + 1];
                int w = 0;
                if (edgeWeight(uId, vId, w))
                {
                    cycleTotalWeight += w;
                }

                int eIdx = findDirectedEdgeIndex(uId, vId);
                if (eIdx >= 0 && eIdx < edgeFlagCount)
                {
                    edgeCycleFlags[eIdx] = true;
                }

                int uIdx = graph->findVertexIndex(uId);
                if (uIdx != -1)
                {
                    cycleAffected[uIdx] = true;
                }
            }

            break;
        }

        int walkIdx = graph->findVertexIndex(walk);
        if (walkIdx == -1 || preId[walkIdx] == -1)
        {
            break;
        }
        walk = preId[walkIdx];
    }

    delete[] rev;
    delete[] preId;
}

void TollTrapMission::propagateCycleAffected()
{
    destAffected = false;

    if (!negCycleFound || stateSize <= 0)
    {
        return;
    }

    int* queue = new int[stateSize];
    int head = 0;
    int tail = 0;

    for (int i = 0; i < stateSize; i++)
    {
        if (cycleAffected[i])
        {
            queue[tail] = i;
            tail++;
        }
    }

    int eCount = graph->getEdgeListSize();
    while (head < tail)
    {
        int uIdx = queue[head];
        head++;
        int uId = graph->getVertexIdAtIndex(uIdx);

        for (int i = 0; i < eCount; i++)
        {
            Edge edge;
            if (!graph->getEdgeAtIndex(i, edge))
            {
                continue;
            }

            int nextId = -1;
            if (edge.getFrom() == uId)
            {
                nextId = edge.getTo();
            }
            else if (!edge.isDirected() && edge.getTo() == uId)
            {
                nextId = edge.getFrom();
            }

            if (nextId != -1)
            {
                int vIdx = graph->findVertexIndex(nextId);
                if (vIdx != -1 && !cycleAffected[vIdx])
                {
                    cycleAffected[vIdx] = true;
                    queue[tail] = vIdx;
                    tail++;
                }
            }
        }
    }

    delete[] queue;

    int destIdx = graph->findVertexIndex(destId);
    if (destIdx != -1 && cycleAffected[destIdx])
    {
        destAffected = true;
    }
}

void TollTrapMission::enterQuestionsPhase()
{
    if (negCycleFound)
    {
        reconstructNegativeCycle();
        propagateCycleAffected();
    }
    else
    {
        destAffected = false;
        cyclePathSize = 0;
        cycleTotalWeight = 0;
    }

    computeExpectedPathAndReverseDist();

    phase = PHASE_QUESTIONS;
    finished = false;
    questionStep = 0;
    cycleAnswered = false;
    cycleAnswerCorrect = false;
    destAffectedAnswered = false;
    destAffectedAnswerCorrect = false;
    pathSize = 0;
    foundPath = false;
    totalCost = -1;

    note = "Passes complete! Question 1: Does a source-reachable negative cycle exist? (YES / NO)";
    calcFormula = "All relaxation passes finished. Inspect the distance table to answer Q1.";
}

void TollTrapMission::finalizeMission()
{
    phase = PHASE_COMPLETE;
    finished = true;

    buildPath();
    verified = verify(verifyNote);

    if (negCycleFound)
    {
        if (destAffected)
        {
            note = "Verified: reachable negative cycle affects destination v" + to_string(destId) + " (no finite path).";
            calcFormula = "Cycle weight = " + to_string(cycleTotalWeight) + " reaches v" + to_string(destId) + " -> cost = -INF.";
        }
        else if (foundPath)
        {
            note = "Verified: negative cycle isolated; safe shortest path cost = " + to_string(totalCost) + ".";
            calcFormula = "Cycle weight = " + to_string(cycleTotalWeight) + " does not reach v" + to_string(destId) + "; path cost = " + to_string(totalCost) + ".";
        }
        else
        {
            note = "Verified: reachable negative cycle detected; destination unreachable.";
            calcFormula = "Cycle weight = " + to_string(cycleTotalWeight) + "; v" + to_string(destId) + " unreachable.";
        }
    }
    else
    {
        if (foundPath)
        {
            note = "Verified: no negative cycle; shortest path cost = " + to_string(totalCost) + ".";
            calcFormula = "No negative cycle; shortest path total cost = " + to_string(totalCost) + ".";
        }
        else
        {
            note = "Verified: no negative cycle; destination unreachable.";
            calcFormula = "No negative cycle; destination v" + to_string(destId) + " unreachable.";
        }
    }
}

bool TollTrapMission::advanceCursor()
{
    int eCount = graph->getEdgeListSize();
    Edge edge;
    if (!graph->getEdgeAtIndex(edgeCursor, edge))
    {
        return false;
    }

    if (!edge.isDirected() && dirPhase == 0)
    {
        dirPhase = 1;
        return true;
    }

    dirPhase = 0;
    edgeCursor++;

    if (edgeCursor >= eCount)
    {
        if (passNum < stateSize - 1)
        {
            edgeCursor = 0;
            if (!passChanged)
            {
                // Converged early: jump to the cycle-check pass. Skipping it would reveal Q1.
                passNum = stateSize;
                passChanged = false;
                phase = PHASE_CYCLE_CHECK;
                return true;
            }
            passNum++;
            passChanged = false;
            phase = PHASE_RELAX_PASSES;
            return true;
        }
        else if (passNum == stateSize - 1)
        {
            // Always run pass V, whether or not the last relaxation pass changed anything.
            passNum = stateSize;
            edgeCursor = 0;
            passChanged = false;
            phase = PHASE_CYCLE_CHECK;
            return true;
        }
        return false;
    }

    return true;
}

bool TollTrapMission::load(const Graph& srcGraph)
{
    delete graph;
    graph = new Graph(srcGraph);

    srcId = -1;
    destId = -1;
    active = false;
    finished = false;
    stepNum = 0;
    mistakeCount = 0;
    heatCap = DEFAULT_HEAT_CAP;

    resetAlgo();
    note = "Graph loaded.";

    return true;
}

bool TollTrapMission::start(int srcVertex, int destVertex)
{
    if (graph == nullptr || graph->isEmpty())
    {
        note = "Cannot start: graph is empty.";
        return false;
    }

    string err;
    if (!graph->validateGraph(err))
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
    heatCap = DEFAULT_HEAT_CAP;

    resetAlgo();

    int srcIdx = graph->findVertexIndex(srcId);
    dist[srcIdx] = 0;

    if (stateSize <= 1 || graph->getEdgeListSize() == 0)
    {
        enterQuestionsPhase();
        return true;
    }

    note = "Bellman-Ford ready. Click a relaxable directed edge or press STEP.";
    calcFormula = "Init: d[v" + to_string(srcId) + "] = 0, all other vertices = INF.";
    return true;
}

bool TollTrapMission::step()
{
    if (!active)
    {
        note = "Start the mission first.";
        return false;
    }

    if (finished)
    {
        note = "Bellman-Ford verified.";
        return false;
    }

    if (phase == PHASE_QUESTIONS)
    {
        note = (questionStep == 0)
            ? "Answer Question 1 (YES or NO): Does a source-reachable negative cycle exist?"
            : "Answer Question 2 (YES or NO): Is destination v" + to_string(destId) + " affected by a negative cycle?";
        return false;
    }

    if (phase == PHASE_RECONSTRUCT_PATH || isFailed())
    {
        // No auto bypass: the player traces the path.
        note = expectedActionPrompt();
        return false;
    }

    int eCount = graph->getEdgeListSize();
    if (eCount == 0 || stateSize <= 1)
    {
        stepNum++;
        enterQuestionsPhase();
        return true;
    }

    Edge edge;
    if (!graph->getEdgeAtIndex(edgeCursor, edge))
    {
        note = "Edge lookup failed.";
        return false;
    }

    int uId = (dirPhase == 0) ? edge.getFrom() : edge.getTo();
    int vId = (dirPhase == 0) ? edge.getTo() : edge.getFrom();
    int w = edge.getWeight();

    int uIdx = graph->findVertexIndex(uId);
    int vIdx = graph->findVertexIndex(vId);

    lastFrom = uId;
    lastTo = vId;
    lastCost = w;
    lastPrevDestDist = (vIdx != -1) ? dist[vIdx] : INF_COST;
    lastCand = INF_COST;
    lastRelaxed = false;

    string oldVStr = (lastPrevDestDist >= INF_COST) ? "INF" : to_string(lastPrevDestDist);

    if (uIdx != -1 && vIdx != -1 && dist[uIdx] < INF_COST)
    {
        int cand = safeAdd(dist[uIdx], w);
        lastCand = cand;

        if (cand < dist[vIdx])
        {
            if (passNum == stateSize)
            {
                // Cycle-check pass: record silently; the player must decide Q1 from the numbers.
                negCycleFound = true;
                cycleAffected[vIdx] = true;
                if (cycleVertex == -1)
                {
                    cycleVertex = vId;
                }
            }
            else
            {
                dist[vIdx] = cand;
                prevNode[vIdx] = uId;
                passChanged = true;
                lastRelaxed = true;
                if (edgeCursor >= 0 && edgeCursor < edgeFlagCount)
                {
                    edgeRelaxedFlags[edgeCursor] = true;
                }
            }
        }

        if (passNum == stateSize)
        {
            // No verdict text in the cycle-check pass (would expose the Q1 answer).
            calcFormula = "Pass " + to_string(passNum) + " check: d[v" + to_string(uId) + "] + (" + to_string(w) + ") = " + to_string(cand) + "  vs  d[v" + to_string(vId) + "] = " + oldVStr + ". Compare the two values.";
        }
        else if (cand < dist[vIdx] || lastRelaxed)
        {
            calcFormula = "Pass " + to_string(passNum) + ": d[v" + to_string(uId) + "] + (" + to_string(w) + ") = " + to_string(cand) + " < d[v" + to_string(vId) + "] (" + oldVStr + ") -> RELAX!";
        }
        else
        {
            calcFormula = "Pass " + to_string(passNum) + ": d[v" + to_string(uId) + "] + (" + to_string(w) + ") = " + to_string(cand) + " >= d[v" + to_string(vId) + "] (" + oldVStr + ") -> NO UPDATE";
        }
    }
    else
    {
        calcFormula = (passNum == stateSize)
            ? "Pass " + to_string(passNum) + " check: d[v" + to_string(uId) + "] = INF, so edge v" + to_string(uId) + " -> v" + to_string(vId) + " is not usable yet."
            : "Pass " + to_string(passNum) + ": d[v" + to_string(uId) + "] = INF -> edge v" + to_string(uId) + " -> v" + to_string(vId) + " cannot relax.";
    }

    stepNum++;

    int executedPass = passNum;
    if (!advanceCursor())
    {
        enterQuestionsPhase();
        return true;
    }

    if (executedPass == stateSize)
    {
        note = "Pass " + to_string(stateSize) + " check: examined v" + to_string(uId) + " -> v" + to_string(vId) + ". Keep stepping through every edge.";
    }
    else
    {
        note = lastRelaxed
            ? "Pass " + to_string(executedPass) + ": relaxed v" + to_string(uId) + " -> v" + to_string(vId) + " (d = " + to_string(lastCand) + ")."
            : "Pass " + to_string(executedPass) + ": checked v" + to_string(uId) + " -> v" + to_string(vId) + " (no update).";
    }

    return true;
}

bool TollTrapMission::run()
{
    if (!active)
    {
        note = "Start the mission first.";
        return false;
    }

    if (finished || isFailed() || phase != PHASE_RELAX_PASSES)
    {
        // RUN only relaxes. The cycle check, Q1/Q2 and the trace belong to the player.
        note = (phase == PHASE_CYCLE_CHECK)
            ? "Cycle check: press STEP for each edge of Pass " + to_string(stateSize) + " (RUN does not run the check)."
            : expectedActionPrompt();
        return false;
    }

    autoRunUsed = true;
    int startPass = passNum;
    while (!finished && phase == PHASE_RELAX_PASSES && passNum == startPass)
    {
        if (!step())
        {
            return false;
        }
    }

    return true;
}

void TollTrapMission::reset()
{
    srcId = -1;
    destId = -1;
    active = false;
    finished = false;
    stepNum = 0;
    mistakeCount = 0;
    heatCap = DEFAULT_HEAT_CAP;

    resetAlgo();
    note = "Mission reset.";
}

void TollTrapMission::markAutoSimulated()
{
    autoRunUsed = true;
}

bool TollTrapMission::isAutoSimulated() const
{
    return autoRunUsed;
}

bool TollTrapMission::checkNegCycleAnswer(bool playerAnswer)
{
    if (isFailed())
    {
        return false;
    }

    if (!active)
    {
        return false;
    }

    if (phase != PHASE_QUESTIONS && !finished)
    {
        note = "Complete the Bellman-Ford relaxation passes before answering.";
        return false;
    }

    if (cycleAnswered && cycleAnswerCorrect)
    {
        return true;
    }

    if (playerAnswer != negCycleFound)
    {
        mistakeCount++;
        cycleAnswered = true;
        cycleAnswerCorrect = false;
        note = "Mistake: incorrect answer for Question 1. Check whether any edge relaxed in Pass " + to_string(stateSize) + ".";
        return false;
    }

    cycleAnswered = true;
    cycleAnswerCorrect = true;
    questionStep = 1;
    note = "Correct! Question 2: Is destination v" + to_string(destId) + " affected by a negative cycle? (YES / NO)";
    calcFormula = "Q1 verified. Now check whether any negative cycle has a path to v" + to_string(destId) + ".";
    return true;
}

bool TollTrapMission::checkDestAffectedAnswer(bool playerAnswer)
{
    if (isFailed())
    {
        return false;
    }

    if (!active || phase != PHASE_QUESTIONS || !cycleAnswerCorrect)
    {
        return false;
    }

    if (destAffectedAnswered && destAffectedAnswerCorrect)
    {
        return true;
    }

    if (playerAnswer != destAffected)
    {
        mistakeCount++;
        destAffectedAnswered = true;
        destAffectedAnswerCorrect = false;
        note = "Mistake: incorrect answer for Question 2. Trace directed paths from any negative cycle to v" + to_string(destId) + ".";
        return false;
    }

    destAffectedAnswered = true;
    destAffectedAnswerCorrect = true;

    if (!destAffected && expectedFoundPath)
    {
        int destIdx = graph->findVertexIndex(destId);
        questionStep = 2;
        phase = PHASE_RECONSTRUCT_PATH;
        if (stateSize > pathCap)
        {
            delete[] path;
            pathCap = stateSize;
            path = new int[pathCap];
        }
        path[0] = srcId;
        pathSize = 1;
        note = "Correct! Question 3: Click the shortest path vertices from v" + to_string(srcId) + " to v" + to_string(destId) + ".";
        calcFormula = "Target shortest distance to v" + to_string(destId) + " = " + to_string(dist[destIdx]) + ". Click next path vertex from v" + to_string(srcId) + ".";
        return true;
    }

    finalizeMission();
    return true;
}

bool TollTrapMission::pickNode(int vId)
{
    if (isFailed())
    {
        return false;
    }

    if (!active || finished || phase != PHASE_RECONSTRUCT_PATH)
    {
        return false;
    }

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
        if (!cycleAffected[idx] && dist[curTailIdx] < INF_COST &&
            safeAdd(dist[curTailIdx], w) == dist[idx] &&
            distToDest[idx] < INF_COST &&
            safeAdd(dist[idx], distToDest[idx]) == dist[destIdx])
        {
            validStep = true;
        }
    }

    if (!validStep)
    {
        mistakeCount++;
        note = "Mistake: v" + to_string(vId) + " is not the next shortest-path vertex from v" + to_string(curTail) + ".";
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
    calcFormula = "Path edge v" + to_string(curTail) + " -> v" + to_string(vId) + " (" + to_string(w) + "): cumulative cost = " + to_string(dist[idx]) + ".";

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

bool TollTrapMission::checkRelaxAnswer(int fromId, int toId)
{
    if (isFailed())
    {
        return false;
    }

    if (!active || finished || phase == PHASE_QUESTIONS || phase == PHASE_RECONSTRUCT_PATH)
    {
        return false;
    }

    if (phase == PHASE_CYCLE_CHECK)
    {
        note = "Cycle check: press STEP to examine each edge of Pass " + to_string(stateSize) + ".";
        return false;
    }

    int edgeIdx = findDirectedEdgeIndex(fromId, toId);
    int uIdx = graph->findVertexIndex(fromId);
    int vIdx = graph->findVertexIndex(toId);
    int w = 0;

    if (edgeIdx == -1 || uIdx == -1 || vIdx == -1 || !edgeWeight(fromId, toId, w))
    {
        mistakeCount++;
        note = "Mistake: no directed edge v" + to_string(fromId) + " -> v" + to_string(toId) + ".";
        return false;
    }

    if (dist[uIdx] >= INF_COST)
    {
        mistakeCount++;
        note = "Mistake: vertex v" + to_string(fromId) + " is currently unreachable (INF).";
        calcFormula = "d[v" + to_string(fromId) + "] = INF -> cannot relax edge v" + to_string(fromId) + " -> v" + to_string(toId) + ".";
        return false;
    }

    int oldV = dist[vIdx];
    string oldVStr = (oldV >= INF_COST) ? "INF" : to_string(oldV);
    int cand = safeAdd(dist[uIdx], w);
    if (cand >= dist[vIdx])
    {
        mistakeCount++;
        note = "Mistake: edge v" + to_string(fromId) + " -> v" + to_string(toId) + " does not improve d[v" + to_string(toId) + "] = " + oldVStr + ".";
        calcFormula = "d[v" + to_string(fromId) + "] + (" + to_string(w) + ") = " + to_string(dist[uIdx]) + " + (" + to_string(w) + ") = " + to_string(cand) + " >= d[v" + to_string(toId) + "] (" + oldVStr + ") -> NO IMPROVEMENT";
        return false;
    }

    lastFrom = fromId;
    lastTo = toId;
    lastCost = w;
    lastPrevDestDist = oldV;
    lastCand = cand;
    lastRelaxed = true;
    stepNum++;

    calcFormula = "d[v" + to_string(fromId) + "] + (" + to_string(w) + ") = " + to_string(dist[uIdx]) + " + (" + to_string(w) + ") = " + to_string(cand) + " < d[v" + to_string(toId) + "] (" + oldVStr + ") -> RELAXED!";

    if (passNum == stateSize)
    {
        negCycleFound = true;
        cycleAffected[vIdx] = true;
        if (cycleVertex == -1)
        {
            cycleVertex = toId;
        }
        note = "Cycle check: edge v" + to_string(fromId) + " -> v" + to_string(toId) + " relaxes in Pass " + to_string(stateSize) + "!";
    }
    else
    {
        dist[vIdx] = cand;
        prevNode[vIdx] = fromId;
        passChanged = true;
        if (edgeIdx >= 0 && edgeIdx < edgeFlagCount)
        {
            edgeRelaxedFlags[edgeIdx] = true;
        }
        note = "Relaxed v" + to_string(fromId) + " -> v" + to_string(toId) + ": updated d[v" + to_string(toId) + "] = " + to_string(cand) + ".";
    }

    return true;
}

int TollTrapMission::src() const
{
    return srcId;
}

int TollTrapMission::dest() const
{
    return destId;
}

int TollTrapMission::currentPhase() const
{
    return phase;
}

int TollTrapMission::currentQuestionStep() const
{
    return questionStep;
}

int TollTrapMission::pass() const
{
    return passNum;
}

int TollTrapMission::maxPasses() const
{
    return (stateSize > 1) ? (stateSize - 1) : 0;
}

int TollTrapMission::fromNode() const
{
    return lastFrom;
}

int TollTrapMission::toNode() const
{
    return lastTo;
}

int TollTrapMission::edgeCost() const
{
    return lastCost;
}

int TollTrapMission::prevDestDist() const
{
    return lastPrevDestDist;
}

int TollTrapMission::candDist() const
{
    return lastCand;
}

bool TollTrapMission::relaxed() const
{
    return lastRelaxed;
}

bool TollTrapMission::negCycle() const
{
    return negCycleFound;
}

int TollTrapMission::cycleNode() const
{
    return cycleVertex;
}

int TollTrapMission::cycleLen() const
{
    return cyclePathSize;
}

bool TollTrapMission::cycleAt(int idx, int& outId) const
{
    if (idx < 0 || idx >= cyclePathSize)
    {
        return false;
    }
    outId = cyclePath[idx];
    return true;
}

int TollTrapMission::cycleWeight() const
{
    return cycleTotalWeight;
}

bool TollTrapMission::isVertexAffected(int vId) const
{
    if (graph == nullptr || cycleAffected == nullptr)
    {
        return false;
    }
    int idx = graph->findVertexIndex(vId);
    if (idx < 0 || idx >= stateSize)
    {
        return false;
    }
    return cycleAffected[idx];
}

bool TollTrapMission::isDestinationAffected() const
{
    return destAffected;
}

bool TollTrapMission::isEdgeRelaxed(int fromId, int toId) const
{
    int idx = findDirectedEdgeIndex(fromId, toId);
    if (idx < 0 || idx >= edgeFlagCount)
    {
        return false;
    }
    return edgeRelaxedFlags[idx];
}

bool TollTrapMission::isEdgeInCycle(int fromId, int toId) const
{
    int idx = findDirectedEdgeIndex(fromId, toId);
    if (idx < 0 || idx >= edgeFlagCount)
    {
        return false;
    }
    return edgeCycleFlags[idx];
}

bool TollTrapMission::isCycleAnswered() const
{
    return cycleAnswered;
}

bool TollTrapMission::isCycleAnswerCorrect() const
{
    return cycleAnswered && cycleAnswerCorrect;
}

bool TollTrapMission::isDestAffectedAnswered() const
{
    return destAffectedAnswered;
}

bool TollTrapMission::isDestAffectedAnswerCorrect() const
{
    return destAffectedAnswered && destAffectedAnswerCorrect;
}

bool TollTrapMission::areAnswersRevealed() const
{
    return finished;
}

int TollTrapMission::steps() const
{
    return stepNum;
}

string TollTrapMission::status() const
{
    return note;
}

string TollTrapMission::validationStatus() const
{
    return verifyNote;
}

string TollTrapMission::calculationText() const
{
    return calcFormula;
}

string TollTrapMission::expectedActionPrompt() const
{
    if (!active)
    {
        return "Click a relaxable edge or press STEP to start Bellman-Ford.";
    }
    if (phase == PHASE_QUESTIONS)
    {
        if (questionStep == 0)
        {
            return "Q1/3: Does a source-reachable negative cycle exist? (YES / NO)";
        }
        return "Q2/3: Is destination v" + to_string(destId) + " affected by a negative cycle? (YES / NO)";
    }
    if (phase == PHASE_RECONSTRUCT_PATH)
    {
        int curTail = (pathSize > 0) ? path[pathSize - 1] : srcId;
        return "Q3/3: Click next shortest-path vertex from v" + to_string(curTail) + " to v" + to_string(destId) + ".";
    }
    if (!finished)
    {
        if (phase == PHASE_CYCLE_CHECK)
        {
            return "Negative-cycle check (Pass " + to_string(stateSize) + "): press STEP or click an edge.";
        }
        return "Pass " + to_string(passNum) + "/" + to_string(maxPasses()) + ": click a relaxable edge or press STEP.";
    }
    return "Bellman-Ford verified.";
}

bool TollTrapMission::started() const
{
    return active;
}

bool TollTrapMission::done() const
{
    return finished;
}

bool TollTrapMission::pathReady() const
{
    return foundPath;
}

bool TollTrapMission::isVerified() const
{
    return verified;
}

bool TollTrapMission::isPassed() const
{
    return finished && isCycleAnswerCorrect() && isDestAffectedAnswerCorrect() && verified && !isFailed();
}

bool TollTrapMission::isFailed() const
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

int TollTrapMission::cost() const
{
    return totalCost;
}

bool TollTrapMission::distAt(int vId, int& outDist) const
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

bool TollTrapMission::prevOf(int vId, int& outPrev) const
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

int TollTrapMission::pathLen() const
{
    return pathSize;
}

bool TollTrapMission::pathAt(int idx, int& outId) const
{
    if (idx < 0 || idx >= pathSize)
    {
        return false;
    }

    outId = path[idx];
    return true;
}

int TollTrapMission::mistakes() const
{
    return mistakeCount;
}

int TollTrapMission::heat() const
{
    // Negative edge weights are never changed: heat counts mistake penalties only.
    return mistakeCount * Act2Rules::MISTAKE_HEAT;
}

int TollTrapMission::heatBudget() const
{
    return heatCap;
}

int TollTrapMission::stars() const
{
    return isPassed() ? Act2Rules::penaltyStars(mistakeCount, autoRunUsed) : 0;
}

bool TollTrapMission::verify(string& err) const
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

    int eCount = graph->getEdgeListSize();

    if (negCycleFound)
    {
        bool witnessFound = false;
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
                if (dist[uIdx] < INF_COST && safeAdd(dist[uIdx], w) < dist[vIdx])
                {
                    witnessFound = true;
                    break;
                }
                if (!edge.isDirected() && dist[vIdx] < INF_COST && safeAdd(dist[vIdx], w) < dist[uIdx])
                {
                    witnessFound = true;
                    break;
                }
            }
        }

        if (!witnessFound)
        {
            err = "Negative cycle flag set, but no witness edge was found.";
            return false;
        }

        if (cyclePathSize < 2 || cyclePath[0] != cyclePath[cyclePathSize - 1])
        {
            err = "Negative-cycle witness path is not a closed cycle.";
            return false;
        }

        int cycleSum = 0;
        for (int i = 0; i < cyclePathSize - 1; i++)
        {
            int w = 0;
            if (!edgeWeight(cyclePath[i], cyclePath[i + 1], w))
            {
                err = "Negative-cycle witness contains an invalid edge.";
                return false;
            }
            cycleSum += w;
        }

        if (cycleSum >= 0 || cycleSum != cycleTotalWeight)
        {
            err = "Negative-cycle witness weight is not negative.";
            return false;
        }

        if (destAffected)
        {
            if (foundPath || totalCost != -1 || pathSize != 0)
            {
                err = "No finite shortest path may be reported for an affected destination.";
                return false;
            }
            err = "Reachable negative cycle verified; destination is affected (no finite shortest path).";
            return true;
        }
    }
    else
    {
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
                if (dist[uIdx] < INF_COST && safeAdd(dist[uIdx], w) < dist[vIdx])
                {
                    err = "Bellman-Ford optimality violated (unrelaxed edge or undetected negative cycle).";
                    return false;
                }
                if (!edge.isDirected() && dist[vIdx] < INF_COST && safeAdd(dist[vIdx], w) < dist[uIdx])
                {
                    err = "Undirected Bellman-Ford optimality violated.";
                    return false;
                }
            }
        }
    }

    for (int i = 0; i < stateSize; i++)
    {
        if (negCycleFound && cycleAffected[i])
        {
            continue;
        }

        int vId = graph->getVertexIdAtIndex(i);
        int pId = prevNode[i];
        if (pId != -1)
        {
            int pIdx = graph->findVertexIndex(pId);
            int w = 0;
            if (pIdx == -1 || !edgeWeight(pId, vId, w) || safeAdd(dist[pIdx], w) != dist[i])
            {
                err = "Predecessor link does not match distance table.";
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
        sum = safeAdd(sum, w);
    }

    if (sum != totalCost || totalCost != dist[destIdx])
    {
        err = "Path total weight does not match reported shortest distance.";
        return false;
    }

    err = negCycleFound
        ? "Reachable negative cycle verified; destination unaffected (finite path verified)."
        : "Bellman-Ford shortest path verified.";
    return true;
}

const Graph& TollTrapMission::getGraph() const
{
    return *graph;
}