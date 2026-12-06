#include "Level5.1.h"
#include "Graph.h"
#include "Queue.h"

using namespace std;

Level5_1::Level5_1()
{
    graph = new Graph();

    active = false;
    finished = false;

    stepNum = 0;
    timer = 0;
    compCount = 0;
    activeNode = -1;
    lastNb = -1;
    lastAction = ACT_NONE;
    mistakeCount = 0;

    visited = nullptr;
    disc = nullptr;
    low = nullptr;
    parentIdx = nullptr;
    childCount = nullptr;
    isArtic = nullptr;
    foundArtic = nullptr;
    stateSize = 0;

    artics = nullptr;
    articCount = 0;
    foundArticCount = 0;

    bridges = nullptr;
    bridgeCount = 0;
    bridgeCap = 0;

    foundBridge = nullptr;
    foundBridgeCount = 0;

    callStack = nullptr;
    stackTop = 0;
    stackCap = 0;

    note = "Mission not started.";
}

Level5_1::Level5_1(const Graph& srcGraph)
{
    graph = new Graph(srcGraph);

    active = false;
    finished = false;

    stepNum = 0;
    timer = 0;
    compCount = 0;
    activeNode = -1;
    lastNb = -1;
    lastAction = ACT_NONE;
    mistakeCount = 0;

    visited = nullptr;
    disc = nullptr;
    low = nullptr;
    parentIdx = nullptr;
    childCount = nullptr;
    isArtic = nullptr;
    foundArtic = nullptr;
    stateSize = 0;

    artics = nullptr;
    articCount = 0;
    foundArticCount = 0;

    bridges = nullptr;
    bridgeCount = 0;
    bridgeCap = 0;

    foundBridge = nullptr;
    foundBridgeCount = 0;

    callStack = nullptr;
    stackTop = 0;
    stackCap = 0;

    string err;
    if (!checkUndirected(*graph, err))
    {
        note = err;
    }
    else
    {
        resetAlgo();
        note = "Graph loaded.";
    }
}

Level5_1::Level5_1(const Level5_1& other)
{
    graph = new Graph(*other.graph);

    active = other.active;
    finished = other.finished;

    stepNum = other.stepNum;
    timer = other.timer;
    compCount = other.compCount;
    activeNode = other.activeNode;
    lastNb = other.lastNb;
    lastAction = other.lastAction;
    mistakeCount = other.mistakeCount;

    stateSize = other.stateSize;
    articCount = other.articCount;
    foundArticCount = other.foundArticCount;

    if (stateSize > 0)
    {
        visited = new bool[stateSize];
        disc = new int[stateSize];
        low = new int[stateSize];
        parentIdx = new int[stateSize];
        childCount = new int[stateSize];
        isArtic = new bool[stateSize];
        foundArtic = new bool[stateSize];
        artics = new int[stateSize];

        for (int i = 0; i < stateSize; i++)
        {
            visited[i] = other.visited[i];
            disc[i] = other.disc[i];
            low[i] = other.low[i];
            parentIdx[i] = other.parentIdx[i];
            childCount[i] = other.childCount[i];
            isArtic[i] = other.isArtic[i];
            foundArtic[i] = other.foundArtic[i];
        }
        for (int i = 0; i < articCount; i++)
        {
            artics[i] = other.artics[i];
        }
    }
    else
    {
        visited = nullptr;
        disc = nullptr;
        low = nullptr;
        parentIdx = nullptr;
        childCount = nullptr;
        isArtic = nullptr;
        foundArtic = nullptr;
        artics = nullptr;
    }

    bridgeCap = other.bridgeCap;
    bridgeCount = other.bridgeCount;
    foundBridgeCount = other.foundBridgeCount;

    if (bridgeCap > 0)
    {
        bridges = new Edge[bridgeCap];
        foundBridge = new bool[bridgeCap];
        for (int i = 0; i < bridgeCount; i++)
        {
            bridges[i] = other.bridges[i];
        }
        for (int i = 0; i < bridgeCap; i++)
        {
            foundBridge[i] = other.foundBridge[i];
        }
    }
    else
    {
        bridges = nullptr;
        foundBridge = nullptr;
    }

    stackCap = other.stackCap;
    stackTop = other.stackTop;
    if (stackCap > 0)
    {
        callStack = new DfsFrame[stackCap];
        for (int i = 0; i < stackTop; i++)
        {
            callStack[i] = other.callStack[i];
        }
    }
    else
    {
        callStack = nullptr;
    }

    note = other.note;
}

Level5_1::~Level5_1()
{
    delete graph;
    graph = nullptr;
    freeState();
}

Level5_1& Level5_1::operator=(const Level5_1& other)
{
    if (this != &other)
    {
        Graph* nextGraph = new Graph(*other.graph);

        int nextSize = other.stateSize;
        bool* nextVisited = (nextSize > 0) ? new bool[nextSize] : nullptr;
        int* nextDisc = (nextSize > 0) ? new int[nextSize] : nullptr;
        int* nextLow = (nextSize > 0) ? new int[nextSize] : nullptr;
        int* nextParent = (nextSize > 0) ? new int[nextSize] : nullptr;
        int* nextChild = (nextSize > 0) ? new int[nextSize] : nullptr;
        bool* nextIsArtic = (nextSize > 0) ? new bool[nextSize] : nullptr;
        bool* nextFoundArtic = (nextSize > 0) ? new bool[nextSize] : nullptr;
        int* nextArtics = (nextSize > 0) ? new int[nextSize] : nullptr;

        for (int i = 0; i < nextSize; i++)
        {
            nextVisited[i] = other.visited[i];
            nextDisc[i] = other.disc[i];
            nextLow[i] = other.low[i];
            nextParent[i] = other.parentIdx[i];
            nextChild[i] = other.childCount[i];
            nextIsArtic[i] = other.isArtic[i];
            nextFoundArtic[i] = other.foundArtic[i];
        }
        for (int i = 0; i < other.articCount; i++)
        {
            nextArtics[i] = other.artics[i];
        }

        Edge* nextBridges = (other.bridgeCap > 0) ? new Edge[other.bridgeCap] : nullptr;
        bool* nextFoundBridge = (other.bridgeCap > 0) ? new bool[other.bridgeCap] : nullptr;
        for (int i = 0; i < other.bridgeCount; i++)
        {
            nextBridges[i] = other.bridges[i];
        }
        for (int i = 0; i < other.bridgeCap; i++)
        {
            nextFoundBridge[i] = other.foundBridge[i];
        }

        DfsFrame* nextStack = (other.stackCap > 0) ? new DfsFrame[other.stackCap] : nullptr;
        for (int i = 0; i < other.stackTop; i++)
        {
            nextStack[i] = other.callStack[i];
        }

        delete graph;
        freeState();

        graph = nextGraph;
        visited = nextVisited;
        disc = nextDisc;
        low = nextLow;
        parentIdx = nextParent;
        childCount = nextChild;
        isArtic = nextIsArtic;
        foundArtic = nextFoundArtic;
        artics = nextArtics;
        stateSize = nextSize;
        articCount = other.articCount;
        foundArticCount = other.foundArticCount;

        bridges = nextBridges;
        foundBridge = nextFoundBridge;
        bridgeCap = other.bridgeCap;
        bridgeCount = other.bridgeCount;
        foundBridgeCount = other.foundBridgeCount;

        callStack = nextStack;
        stackCap = other.stackCap;
        stackTop = other.stackTop;

        active = other.active;
        finished = other.finished;
        stepNum = other.stepNum;
        timer = other.timer;
        compCount = other.compCount;
        activeNode = other.activeNode;
        lastNb = other.lastNb;
        lastAction = other.lastAction;
        mistakeCount = other.mistakeCount;
        note = other.note;
    }

    return *this;
}

void Level5_1::freeState()
{
    delete[] visited;
    delete[] disc;
    delete[] low;
    delete[] parentIdx;
    delete[] childCount;
    delete[] isArtic;
    delete[] foundArtic;
    delete[] artics;
    delete[] bridges;
    delete[] foundBridge;
    delete[] callStack;

    visited = nullptr;
    disc = nullptr;
    low = nullptr;
    parentIdx = nullptr;
    childCount = nullptr;
    isArtic = nullptr;
    foundArtic = nullptr;
    artics = nullptr;
    bridges = nullptr;
    foundBridge = nullptr;
    callStack = nullptr;

    stateSize = 0;
    articCount = 0;
    foundArticCount = 0;
    bridgeCap = 0;
    bridgeCount = 0;
    foundBridgeCount = 0;
    stackCap = 0;
    stackTop = 0;
}

void Level5_1::allocState()
{
    int vCount = (graph != nullptr) ? graph->getVertexCount() : 0;
    int eCount = (graph != nullptr) ? graph->getEdgeListSize() : 0;

    if (vCount != stateSize)
    {
        delete[] visited;
        delete[] disc;
        delete[] low;
        delete[] parentIdx;
        delete[] childCount;
        delete[] isArtic;
        delete[] foundArtic;
        delete[] artics;
        delete[] callStack;

        stateSize = vCount;
        stackCap = vCount;

        if (stateSize > 0)
        {
            visited = new bool[stateSize];
            disc = new int[stateSize];
            low = new int[stateSize];
            parentIdx = new int[stateSize];
            childCount = new int[stateSize];
            isArtic = new bool[stateSize];
            foundArtic = new bool[stateSize];
            artics = new int[stateSize];
            callStack = new DfsFrame[stackCap];
        }
        else
        {
            visited = nullptr;
            disc = nullptr;
            low = nullptr;
            parentIdx = nullptr;
            childCount = nullptr;
            isArtic = nullptr;
            foundArtic = nullptr;
            artics = nullptr;
            callStack = nullptr;
        }
    }

    if (eCount != bridgeCap)
    {
        delete[] bridges;
        delete[] foundBridge;
        bridgeCap = eCount;
        bridges = (bridgeCap > 0) ? new Edge[bridgeCap] : nullptr;
        foundBridge = (bridgeCap > 0) ? new bool[bridgeCap] : nullptr;
    }

    for (int i = 0; i < stateSize; i++)
    {
        visited[i] = false;
        disc[i] = -1;
        low[i] = -1;
        parentIdx[i] = -1;
        childCount[i] = 0;
        isArtic[i] = false;
        foundArtic[i] = false;
    }

    for (int i = 0; i < bridgeCap; i++)
    {
        foundBridge[i] = false;
    }

    articCount = 0;
    foundArticCount = 0;
    bridgeCount = 0;
    foundBridgeCount = 0;
    stackTop = 0;
}

void Level5_1::resetAlgo()
{
    allocState();

    timer = 0;
    compCount = 0;
    activeNode = -1;
    lastNb = -1;
    lastAction = ACT_NONE;
}

bool Level5_1::checkUndirected(const Graph& target, string& err) const
{
    err = "";

    if (target.isEmpty())
    {
        err = "Graph has no vertices.";
        return false;
    }

    if (!target.validateGraph(err))
    {
        return false;
    }

    int eCount = target.getEdgeListSize();
    for (int i = 0; i < eCount; i++)
    {
        Edge edge;
        if (!target.getEdgeAtIndex(i, edge))
        {
            err = "Could not retrieve edge.";
            return false;
        }

        if (edge.isDirected())
        {
            err = "Bridges and articulation points require an undirected graph.";
            return false;
        }
    }

    return true;
}

void Level5_1::pushFrame(int vIdx)
{
    if (stackTop < stackCap)
    {
        callStack[stackTop].vIdx = vIdx;
        callStack[stackTop].nbCursor = 0;
        stackTop++;
    }
}

int Level5_1::findNextUnvisited() const
{
    for (int i = 0; i < stateSize; i++)
    {
        if (!visited[i])
        {
            return i;
        }
    }
    return -1;
}

int Level5_1::findEdgeBetween(int uId, int vId, Edge& outEdge) const
{
    int eCount = graph->getEdgeListSize();
    for (int i = 0; i < eCount; i++)
    {
        Edge e;
        if (!graph->getEdgeAtIndex(i, e))
        {
            return -1;
        }

        if ((e.getFrom() == uId && e.getTo() == vId) ||
            (e.getFrom() == vId && e.getTo() == uId))
        {
            outEdge = e;
            return 1;
        }
    }

    return 0;
}

int Level5_1::findEdgeSlot(int edgeId) const
{
    int eCount = graph->getEdgeListSize();
    for (int i = 0; i < eCount; i++)
    {
        Edge e;
        if (!graph->getEdgeAtIndex(i, e))
        {
            return -1;
        }

        if (e.getId() == edgeId)
        {
            return i;
        }
    }

    return -1;
}

void Level5_1::addBridge(const Edge& edge)
{
    for (int i = 0; i < bridgeCount; i++)
    {
        if (bridges[i].getId() == edge.getId())
        {
            return;
        }
    }

    if (bridgeCount < bridgeCap)
    {
        bridges[bridgeCount] = edge;
        bridgeCount++;
    }
}

int Level5_1::countComponentsWithout(int skipVertexId, int skipEdgeId) const
{
    if (graph == nullptr || stateSize == 0)
    {
        return 0;
    }

    bool* seen = new bool[stateSize];
    for (int i = 0; i < stateSize; i++)
    {
        seen[i] = false;
    }

    int skipIdx = (skipVertexId != -1) ? graph->findVertexIndex(skipVertexId) : -1;
    if (skipVertexId != -1 && skipIdx == -1)
    {
        delete[] seen;
        return -1;
    }

    if (skipIdx != -1)
    {
        seen[skipIdx] = true;
    }

    int comps = 0;
    Queue q;

    for (int i = 0; i < stateSize; i++)
    {
        if (seen[i])
        {
            continue;
        }

        int rootId = graph->getVertexIdAtIndex(i);
        if (rootId == -1)
        {
            delete[] seen;
            return -1;
        }

        comps++;
        seen[i] = true;
        q.enqueue(rootId);

        while (!q.isEmpty())
        {
            int uId = -1;
            q.dequeue(uId);

            int nbCount = graph->getAdjacencyListSize(uId);
            if (nbCount < 0)
            {
                delete[] seen;
                return -1;
            }

            for (int j = 0; j < nbCount; j++)
            {
                int vId = -1;
                if (!graph->getNeighbour(uId, j, vId))
                {
                    delete[] seen;
                    return -1;
                }

                if (vId == skipVertexId)
                {
                    continue;
                }

                if (skipEdgeId != -1)
                {
                    Edge e;
                    int lookup = findEdgeBetween(uId, vId, e);
                    if (lookup < 0)
                    {
                        delete[] seen;
                        return -1;
                    }
                    if (lookup == 1 && e.getId() == skipEdgeId)
                    {
                        continue;
                    }
                }

                int vIdx = graph->findVertexIndex(vId);
                if (vIdx == -1)
                {
                    delete[] seen;
                    return -1;
                }

                if (!seen[vIdx])
                {
                    seen[vIdx] = true;
                    q.enqueue(vId);
                }
            }
        }
    }

    delete[] seen;
    return comps;
}

string Level5_1::intToStr(int val) const
{
    if (val == 0)
    {
        return "0";
    }

    bool neg = (val < 0);
    unsigned int mag = neg
        ? static_cast<unsigned int>(-(val + 1)) + 1U
        : static_cast<unsigned int>(val);

    string rev = "";
    while (mag > 0U)
    {
        char digit = static_cast<char>('0' + (mag % 10U));
        rev += digit;
        mag /= 10U;
    }

    string out = neg ? "-" : "";
    for (int i = static_cast<int>(rev.length()) - 1; i >= 0; i--)
    {
        out += rev[i];
    }

    return out;
}

bool Level5_1::load(const Graph& srcGraph)
{
    string err;
    if (!checkUndirected(srcGraph, err))
    {
        note = err;
        return false;
    }

    delete graph;
    graph = new Graph(srcGraph);

    active = false;
    finished = false;
    stepNum = 0;
    mistakeCount = 0;

    resetAlgo();
    note = "Graph loaded.";

    return true;
}

bool Level5_1::start()
{
    if (graph == nullptr)
    {
        note = "Graph is not available.";
        return false;
    }

    string err;
    if (!checkUndirected(*graph, err))
    {
        note = err;
        return false;
    }

    active = true;
    finished = false;
    stepNum = 0;
    mistakeCount = 0;

    resetAlgo();
    note = "Find the Weak Point mission started.";

    return true;
}

bool Level5_1::step()
{
    if (!active)
    {
        note = "Start the mission first.";
        return false;
    }

    if (finished)
    {
        note = "Mission already completed.";
        return false;
    }

    if (stackTop == 0)
    {
        int nextIdx = findNextUnvisited();
        if (nextIdx == -1)
        {
            finished = true;
            note = "DFS completed: weak points identified.";
            return true;
        }

        int rootId = graph->getVertexIdAtIndex(nextIdx);
        if (rootId == -1)
        {
            note = "Failed to resolve DFS root vertex.";
            return false;
        }

        compCount++;
        visited[nextIdx] = true;
        disc[nextIdx] = timer;
        low[nextIdx] = timer;
        timer++;
        parentIdx[nextIdx] = -1;
        childCount[nextIdx] = 0;
        pushFrame(nextIdx);

        activeNode = rootId;
        lastNb = -1;
        lastAction = ACT_DISCOVER;
        stepNum++;
        note = "Started DFS component " + intToStr(compCount) + " at vertex " + intToStr(activeNode) + ".";
        return true;
    }

    DfsFrame& top = callStack[stackTop - 1];
    int uIdx = top.vIdx;
    int uId = graph->getVertexIdAtIndex(uIdx);
    int nbCount = graph->getAdjacencyListSize(uId);

    if (uId == -1 || nbCount < 0)
    {
        note = "Failed to inspect DFS vertex neighbours.";
        return false;
    }

    while (top.nbCursor < nbCount)
    {
        int nbId = -1;
        if (!graph->getNeighbour(uId, top.nbCursor, nbId))
        {
            note = "Failed to retrieve neighbour during DFS.";
            return false;
        }
        top.nbCursor++;

        int nbIdx = graph->findVertexIndex(nbId);
        if (nbIdx == -1)
        {
            note = "Invalid neighbour index during DFS.";
            return false;
        }

        if (nbIdx == parentIdx[uIdx])
        {
            continue;
        }

        if (!visited[nbIdx])
        {
            parentIdx[nbIdx] = uIdx;
            childCount[uIdx]++;
            visited[nbIdx] = true;
            disc[nbIdx] = timer;
            low[nbIdx] = timer;
            timer++;
            childCount[nbIdx] = 0;
            pushFrame(nbIdx);

            activeNode = nbId;
            lastNb = uId;
            lastAction = ACT_TREE_EDGE;
            stepNum++;
            note = "Tree edge " + intToStr(uId) + " -> " + intToStr(nbId)
                + " (disc = " + intToStr(disc[nbIdx]) + ").";
            return true;
        }

        if (disc[nbIdx] < low[uIdx])
        {
            low[uIdx] = disc[nbIdx];
        }

        activeNode = uId;
        lastNb = nbId;
        lastAction = ACT_BACK_EDGE;
        stepNum++;
        note = "Back edge " + intToStr(uId) + " -> " + intToStr(nbId)
            + " (low = " + intToStr(low[uIdx]) + ").";
        return true;
    }

    stackTop--;
    int pIdx = parentIdx[uIdx];

    if (pIdx == -1)
    {
        if (childCount[uIdx] >= 2 && !isArtic[uIdx])
        {
            isArtic[uIdx] = true;
            artics[articCount] = uId;
            articCount++;
        }

        activeNode = uId;
        lastNb = -1;
    }
    else
    {
        int pId = graph->getVertexIdAtIndex(pIdx);
        if (pId == -1)
        {
            note = "Failed to resolve DFS parent vertex.";
            return false;
        }

        if (low[uIdx] < low[pIdx])
        {
            low[pIdx] = low[uIdx];
        }

        if (low[uIdx] > disc[pIdx])
        {
            Edge bEdge;
            int lookup = findEdgeBetween(pId, uId, bEdge);
            if (lookup != 1)
            {
                note = "Failed to retrieve bridge edge.";
                return false;
            }
            addBridge(bEdge);
        }

        if (parentIdx[pIdx] != -1 && low[uIdx] >= disc[pIdx] && !isArtic[pIdx])
        {
            isArtic[pIdx] = true;
            artics[articCount] = pId;
            articCount++;
        }

        activeNode = pId;
        lastNb = uId;
    }

    lastAction = ACT_RETURN;
    stepNum++;

    if (stackTop == 0 && findNextUnvisited() == -1)
    {
        finished = true;
        note = "DFS completed: weak points identified.";
    }
    else
    {
        note = "Returned from vertex " + intToStr(uId) + " (low = " + intToStr(low[uIdx]) + ").";
    }

    return true;
}

bool Level5_1::run()
{
    if (!active)
    {
        note = "Start the mission first.";
        return false;
    }

    if (finished)
    {
        note = "Mission already completed.";
        return false;
    }

    while (!finished)
    {
        if (!step())
        {
            return false;
        }
    }

    return true;
}

void Level5_1::reset()
{
    active = false;
    finished = false;
    stepNum = 0;
    mistakeCount = 0;

    resetAlgo();
    note = "Mission reset.";
}

bool Level5_1::pickArticulation(int vId)
{
    if (!active || graph == nullptr || !graph->containsVertex(vId))
    {
        mistakeCount++;
        note = "Selected vertex does not exist.";
        return false;
    }

    int vIdx = graph->findVertexIndex(vId);
    if (vIdx == -1 || vIdx >= stateSize)
    {
        mistakeCount++;
        note = "Selected vertex lookup failed.";
        return false;
    }

    if (foundArtic[vIdx])
    {
        note = "Articulation point " + intToStr(vId) + " already identified.";
        return true;
    }

    int baseComps = countComponentsWithout(-1, -1);
    int afterComps = countComponentsWithout(vId, -1);

    if (baseComps < 0 || afterComps < 0)
    {
        note = "Failed to verify articulation candidate.";
        return false;
    }

    if (afterComps > baseComps)
    {
        foundArtic[vIdx] = true;
        foundArticCount++;
        note = "Correct: removing vertex " + intToStr(vId) + " increases connected components.";
        return true;
    }

    mistakeCount++;
    note = "Incorrect: vertex " + intToStr(vId) + " is not an articulation point.";
    return false;
}

bool Level5_1::pickBridge(int edgeId)
{
    if (!active || graph == nullptr || !graph->containsEdge(edgeId))
    {
        mistakeCount++;
        note = "Selected edge does not exist.";
        return false;
    }

    int slot = findEdgeSlot(edgeId);
    if (slot == -1 || slot >= bridgeCap)
    {
        mistakeCount++;
        note = "Selected edge lookup failed.";
        return false;
    }

    if (foundBridge[slot])
    {
        note = "Bridge " + intToStr(edgeId) + " already identified.";
        return true;
    }

    int baseComps = countComponentsWithout(-1, -1);
    int afterComps = countComponentsWithout(-1, edgeId);

    if (baseComps < 0 || afterComps < 0)
    {
        note = "Failed to verify bridge candidate.";
        return false;
    }

    if (afterComps > baseComps)
    {
        foundBridge[slot] = true;
        foundBridgeCount++;
        note = "Correct: removing edge " + intToStr(edgeId) + " increases connected components.";
        return true;
    }

    mistakeCount++;
    note = "Incorrect: edge " + intToStr(edgeId) + " is not a bridge.";
    return false;
}

bool Level5_1::started() const
{
    return active;
}

bool Level5_1::done() const
{
    return finished;
}

int Level5_1::steps() const
{
    return stepNum;
}

int Level5_1::currNode() const
{
    return activeNode;
}

int Level5_1::currNb() const
{
    return lastNb;
}

int Level5_1::currAction() const
{
    return lastAction;
}

int Level5_1::components() const
{
    return compCount;
}

bool Level5_1::nodeVisited(int vId) const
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

    return visited[idx];
}

bool Level5_1::discOf(int vId, int& outDisc) const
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

    outDisc = disc[idx];
    return true;
}

bool Level5_1::lowOf(int vId, int& outLow) const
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

    outLow = low[idx];
    return true;
}

bool Level5_1::nodeArticulation(int vId) const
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

    return isArtic[idx];
}

int Level5_1::articulationLen() const
{
    return articCount;
}

bool Level5_1::articulationAt(int idx, int& outVertexId) const
{
    if (idx < 0 || idx >= articCount)
    {
        return false;
    }

    outVertexId = artics[idx];
    return true;
}

int Level5_1::bridgeLen() const
{
    return bridgeCount;
}

bool Level5_1::bridgeAt(int idx, Edge& outEdge) const
{
    if (idx < 0 || idx >= bridgeCount)
    {
        return false;
    }

    outEdge = bridges[idx];
    return true;
}

int Level5_1::pickedArtics() const
{
    return foundArticCount;
}

int Level5_1::pickedBridges() const
{
    return foundBridgeCount;
}

bool Level5_1::allPicked() const
{
    if (!active || graph == nullptr || stateSize == 0)
    {
        return false;
    }

    int baseComps = countComponentsWithout(-1, -1);
    if (baseComps < 0)
    {
        return false;
    }

    for (int i = 0; i < stateSize; i++)
    {
        int vId = graph->getVertexIdAtIndex(i);
        int afterComps = countComponentsWithout(vId, -1);
        if (afterComps < 0)
        {
            return false;
        }
        if (afterComps > baseComps && !foundArtic[i])
        {
            return false;
        }
    }

    int eCount = graph->getEdgeListSize();
    for (int i = 0; i < eCount; i++)
    {
        Edge e;
        if (!graph->getEdgeAtIndex(i, e))
        {
            return false;
        }
        int afterComps = countComponentsWithout(-1, e.getId());
        if (afterComps < 0)
        {
            return false;
        }
        if (afterComps > baseComps && !foundBridge[i])
        {
            return false;
        }
    }

    return true;
}

int Level5_1::mistakes() const
{
    return mistakeCount;
}

int Level5_1::mistakeLimit() const
{
    return MISTAKE_BUDGET;
}

bool Level5_1::budgetExhausted() const
{
    return mistakeCount >= MISTAKE_BUDGET;
}

int Level5_1::stars() const
{
    string err;
    if (!finished || budgetExhausted() || !verify(err))
    {
        return 0;
    }

    if (mistakeCount == 0)
    {
        return 3;
    }

    return 1;
}

string Level5_1::status() const
{
    return note;
}

bool Level5_1::verify(string& err) const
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

    for (int i = 0; i < stateSize; i++)
    {
        if (!visited[i])
        {
            err = "DFS did not visit all vertices.";
            return false;
        }
    }

    int baseComps = countComponentsWithout(-1, -1);
    if (baseComps < 0)
    {
        err = "Failed to recount base graph components.";
        return false;
    }

    if (compCount != baseComps)
    {
        err = "Reported component count does not match actual graph components.";
        return false;
    }

    for (int i = 0; i < bridgeCount; i++)
    {
        int eId = bridges[i].getId();
        if (!graph->containsEdge(eId))
        {
            err = "Reported bridge does not exist in graph.";
            return false;
        }

        for (int j = i + 1; j < bridgeCount; j++)
        {
            if (bridges[j].getId() == eId)
            {
                err = "Duplicate bridge reported.";
                return false;
            }
        }

        int afterComps = countComponentsWithout(-1, eId);
        if (afterComps < 0 || afterComps <= baseComps)
        {
            err = "Reported bridge removal does not increase connected components.";
            return false;
        }
    }

    int eCount = graph->getEdgeListSize();
    for (int i = 0; i < eCount; i++)
    {
        Edge e;
        if (!graph->getEdgeAtIndex(i, e))
        {
            err = "Failed to retrieve edge during bridge verification.";
            return false;
        }

        bool inBridges = false;
        for (int j = 0; j < bridgeCount; j++)
        {
            if (bridges[j].getId() == e.getId())
            {
                inBridges = true;
                break;
            }
        }

        int afterComps = countComponentsWithout(-1, e.getId());
        if (afterComps < 0)
        {
            err = "Failed to recount components during bridge completeness check.";
            return false;
        }

        if (!inBridges && afterComps > baseComps)
        {
            err = "Missed bridge: edge removal increases connected components.";
            return false;
        }
    }

    for (int i = 0; i < articCount; i++)
    {
        int vId = artics[i];
        int vIdx = graph->findVertexIndex(vId);
        if (vIdx == -1 || !isArtic[vIdx])
        {
            err = "Reported articulation point is invalid or inconsistent.";
            return false;
        }

        for (int j = i + 1; j < articCount; j++)
        {
            if (artics[j] == vId)
            {
                err = "Duplicate articulation point reported.";
                return false;
            }
        }

        int afterComps = countComponentsWithout(vId, -1);
        if (afterComps < 0 || afterComps <= baseComps)
        {
            err = "Reported articulation point removal does not increase components.";
            return false;
        }
    }

    for (int i = 0; i < stateSize; i++)
    {
        int vId = graph->getVertexIdAtIndex(i);
        int afterComps = countComponentsWithout(vId, -1);
        if (afterComps < 0)
        {
            err = "Failed to recount components during articulation completeness check.";
            return false;
        }

        if (isArtic[i])
        {
            bool listed = false;
            for (int j = 0; j < articCount; j++)
            {
                if (artics[j] == vId)
                {
                    listed = true;
                    break;
                }
            }
            if (!listed)
            {
                err = "Articulation flag set without list entry.";
                return false;
            }
        }
        else if (afterComps > baseComps)
        {
            err = "Missed articulation point: vertex removal increases components.";
            return false;
        }
    }

    err = "Articulation points and bridges verified.";
    return true;
}

const Graph& Level5_1::getGraph() const
{
    return *graph;
}