#include "Level4.2.h"
#include "Graph.h"

using namespace std;

Level4_2::Level4_2()
{
    graph = new Graph();

    runMode = MODE_NONE;
    active = false;
    finished = false;
    bipartiteOk = false;
    conflictFound = false;

    stepNum = 0;
    compCount = 0;
    activeNode = -1;
    lastNb = -1;
    conflictU = -1;
    conflictV = -1;
    mistakeCount = 0;

    color = nullptr;
    parentIdx = nullptr;
    stateSize = 0;

    note = "Mission not started.";
}

Level4_2::Level4_2(const Graph& srcGraph)
{
    graph = new Graph(srcGraph);

    runMode = MODE_NONE;
    active = false;
    finished = false;
    bipartiteOk = false;
    conflictFound = false;

    stepNum = 0;
    compCount = 0;
    activeNode = -1;
    lastNb = -1;
    conflictU = -1;
    conflictV = -1;
    mistakeCount = 0;

    color = nullptr;
    parentIdx = nullptr;
    stateSize = 0;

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

Level4_2::Level4_2(const Level4_2& other)
{
    graph = new Graph(*other.graph);
    bfsQueue = other.bfsQueue;

    runMode = other.runMode;
    active = other.active;
    finished = other.finished;
    bipartiteOk = other.bipartiteOk;
    conflictFound = other.conflictFound;

    stepNum = other.stepNum;
    compCount = other.compCount;
    activeNode = other.activeNode;
    lastNb = other.lastNb;
    conflictU = other.conflictU;
    conflictV = other.conflictV;
    conflictEdge = other.conflictEdge;
    mistakeCount = other.mistakeCount;

    stateSize = other.stateSize;
    if (stateSize > 0)
    {
        color = new int[stateSize];
        parentIdx = new int[stateSize];
        for (int i = 0; i < stateSize; i++)
        {
            color[i] = other.color[i];
            parentIdx[i] = other.parentIdx[i];
        }
    }
    else
    {
        color = nullptr;
        parentIdx = nullptr;
    }

    note = other.note;
}

Level4_2::~Level4_2()
{
    delete graph;
    graph = nullptr;
    freeState();
}

Level4_2& Level4_2::operator=(const Level4_2& other)
{
    if (this != &other)
    {
        Graph* nextGraph = new Graph(*other.graph);
        int* nextColor = (other.stateSize > 0) ? new int[other.stateSize] : nullptr;
        int* nextParent = (other.stateSize > 0) ? new int[other.stateSize] : nullptr;

        for (int i = 0; i < other.stateSize; i++)
        {
            nextColor[i] = other.color[i];
            nextParent[i] = other.parentIdx[i];
        }

        delete graph;
        freeState();

        graph = nextGraph;
        bfsQueue = other.bfsQueue;

        color = nextColor;
        parentIdx = nextParent;
        stateSize = other.stateSize;

        runMode = other.runMode;
        active = other.active;
        finished = other.finished;
        bipartiteOk = other.bipartiteOk;
        conflictFound = other.conflictFound;

        stepNum = other.stepNum;
        compCount = other.compCount;
        activeNode = other.activeNode;
        lastNb = other.lastNb;
        conflictU = other.conflictU;
        conflictV = other.conflictV;
        conflictEdge = other.conflictEdge;
        mistakeCount = other.mistakeCount;
        note = other.note;
    }

    return *this;
}

void Level4_2::freeState()
{
    delete[] color;
    delete[] parentIdx;

    color = nullptr;
    parentIdx = nullptr;
    stateSize = 0;
}

void Level4_2::allocState()
{
    int vCount = (graph != nullptr) ? graph->getVertexCount() : 0;

    if (vCount != stateSize)
    {
        freeState();
        stateSize = vCount;

        if (stateSize > 0)
        {
            color = new int[stateSize];
            parentIdx = new int[stateSize];
        }
    }

    for (int i = 0; i < stateSize; i++)
    {
        color[i] = GROUP_NONE;
        parentIdx[i] = -1;
    }
}

void Level4_2::resetAlgo()
{
    allocState();
    bfsQueue.clear();

    runMode = MODE_NONE;
    compCount = 0;
    activeNode = -1;
    lastNb = -1;
    conflictU = -1;
    conflictV = -1;
    conflictEdge = Edge();
    bipartiteOk = false;
    conflictFound = false;
}

bool Level4_2::checkUndirected(const Graph& target, string& err) const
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
            err = "Bipartite check requires an undirected graph.";
            return false;
        }
    }

    return true;
}

int Level4_2::findNextUncolored() const
{
    for (int i = 0; i < stateSize; i++)
    {
        if (color[i] == GROUP_NONE)
        {
            return i;
        }
    }
    return -1;
}

int Level4_2::findEdgeBetween(int uId, int vId, Edge& outEdge) const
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

bool Level4_2::checkGraphBipartiteRef(bool& outIsBipartite) const
{
    outIsBipartite = true;
    if (graph == nullptr || stateSize == 0)
    {
        return false;
    }

    int* refColor = new int[stateSize];
    for (int i = 0; i < stateSize; i++)
    {
        refColor[i] = GROUP_NONE;
    }

    Queue q;
    for (int i = 0; i < stateSize; i++)
    {
        if (refColor[i] != GROUP_NONE)
        {
            continue;
        }

        int rootId = graph->getVertexIdAtIndex(i);
        if (rootId == -1)
        {
            delete[] refColor;
            return false;
        }

        refColor[i] = GROUP_A;
        if (!q.enqueue(rootId))
        {
            delete[] refColor;
            return false;
        }

        while (!q.isEmpty())
        {
            int uId = -1;
            if (!q.dequeue(uId))
            {
                delete[] refColor;
                return false;
            }

            int uIdx = graph->findVertexIndex(uId);
            int nbCount = graph->getAdjacencyListSize(uId);

            if (uIdx == -1 || nbCount < 0)
            {
                delete[] refColor;
                return false;
            }

            for (int j = 0; j < nbCount; j++)
            {
                int vId = -1;
                if (!graph->getNeighbour(uId, j, vId))
                {
                    delete[] refColor;
                    return false;
                }

                int vIdx = graph->findVertexIndex(vId);
                if (vIdx == -1)
                {
                    delete[] refColor;
                    return false;
                }

                if (refColor[vIdx] == GROUP_NONE)
                {
                    refColor[vIdx] = 1 - refColor[uIdx];
                    if (!q.enqueue(vId))
                    {
                        delete[] refColor;
                        return false;
                    }
                }
                else if (refColor[vIdx] == refColor[uIdx])
                {
                    outIsBipartite = false;
                    delete[] refColor;
                    return true;
                }
            }
        }
    }

    delete[] refColor;
    return true;
}

bool Level4_2::edgeInOddCycle(int edgeId, bool& outInCycle) const
{
    outInCycle = false;
    Edge target;
    if (graph == nullptr || !graph->getEdge(edgeId, target))
    {
        return false;
    }

    int startId = target.getFrom();
    int endId = target.getTo();
    int startIdx = graph->findVertexIndex(startId);
    int endIdx = graph->findVertexIndex(endId);
    if (startIdx == -1 || endIdx == -1)
    {
        return false;
    }

    int totalStates = stateSize * 2;
    bool* seen = new bool[totalStates];
    for (int i = 0; i < totalStates; i++)
    {
        seen[i] = false;
    }

    Queue q;
    seen[startIdx * 2] = true;
    if (!q.enqueue(startIdx * 2))
    {
        delete[] seen;
        return false;
    }

    while (!q.isEmpty())
    {
        int code = -1;
        if (!q.dequeue(code))
        {
            delete[] seen;
            return false;
        }

        int uIdx = code / 2;
        int parity = code % 2;
        int uId = graph->getVertexIdAtIndex(uIdx);
        int nbCount = graph->getAdjacencyListSize(uId);

        if (uId == -1 || nbCount < 0)
        {
            delete[] seen;
            return false;
        }

        for (int i = 0; i < nbCount; i++)
        {
            int vId = -1;
            if (!graph->getNeighbour(uId, i, vId))
            {
                delete[] seen;
                return false;
            }

            if ((uId == startId && vId == endId) || (uId == endId && vId == startId))
            {
                continue;
            }

            int vIdx = graph->findVertexIndex(vId);
            if (vIdx == -1)
            {
                delete[] seen;
                return false;
            }

            int nextCode = vIdx * 2 + (1 - parity);
            if (!seen[nextCode])
            {
                seen[nextCode] = true;
                if (!q.enqueue(nextCode))
                {
                    delete[] seen;
                    return false;
                }
            }
        }
    }

    outInCycle = seen[endIdx * 2];
    delete[] seen;
    return true;
}

string Level4_2::intToStr(int val) const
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

bool Level4_2::load(const Graph& srcGraph)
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

bool Level4_2::start()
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
    note = "Crew Assignment mission started.";
    return true;
}

bool Level4_2::step()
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

    if (runMode == MODE_MANUAL)
    {
        note = "Manual mode is active. Reset before running automatic BFS.";
        return false;
    }

    runMode = MODE_AUTO;

    if (bfsQueue.isEmpty())
    {
        int nextIdx = findNextUncolored();
        if (nextIdx == -1)
        {
            bipartiteOk = true;
            conflictFound = false;
            finished = true;
            note = "BFS completed: graph is bipartite.";
            return true;
        }

        int nextId = graph->getVertexIdAtIndex(nextIdx);
        if (nextId == -1)
        {
            note = "Failed to resolve next component root.";
            return false;
        }

        compCount++;
        color[nextIdx] = GROUP_A;
        parentIdx[nextIdx] = -1;
        if (!bfsQueue.enqueue(nextId))
        {
            note = "Queue enqueue failed.";
            return false;
        }
    }

    int uId = -1;
    if (!bfsQueue.dequeue(uId))
    {
        note = "Queue dequeue failed.";
        return false;
    }

    int uIdx = graph->findVertexIndex(uId);
    int nbCount = graph->getAdjacencyListSize(uId);
    if (uIdx == -1 || nbCount < 0)
    {
        note = "Failed to inspect vertex neighbours.";
        return false;
    }

    activeNode = uId;
    lastNb = -1;

    for (int i = 0; i < nbCount; i++)
    {
        int vId = -1;
        if (!graph->getNeighbour(uId, i, vId))
        {
            note = "Failed to retrieve neighbour during BFS.";
            return false;
        }

        int vIdx = graph->findVertexIndex(vId);
        if (vIdx == -1)
        {
            note = "Invalid neighbour index during BFS.";
            return false;
        }

        if (color[vIdx] == GROUP_NONE)
        {
            color[vIdx] = 1 - color[uIdx];
            parentIdx[vIdx] = uIdx;
            if (!bfsQueue.enqueue(vId))
            {
                note = "Queue enqueue failed.";
                return false;
            }
            lastNb = vId;
        }
        else if (color[vIdx] == color[uIdx])
        {
            Edge cEdge;
            int lookup = findEdgeBetween(uId, vId, cEdge);
            if (lookup != 1)
            {
                note = "Failed to retrieve conflict edge.";
                return false;
            }

            bipartiteOk = false;
            conflictFound = true;
            conflictU = uId;
            conflictV = vId;
            conflictEdge = cEdge;
            lastNb = vId;
            finished = true;
            stepNum++;
            note = "Conflict: edge (" + intToStr(uId) + ", " + intToStr(vId)
                + ") connects two vertices in Group " + intToStr(color[uIdx]) + ".";
            return true;
        }
    }

    stepNum++;

    if (bfsQueue.isEmpty() && findNextUncolored() == -1)
    {
        bipartiteOk = true;
        conflictFound = false;
        finished = true;
        note = "BFS completed: graph is bipartite.";
    }
    else
    {
        note = "Processed vertex " + intToStr(uId) + " (Group " + intToStr(color[uIdx]) + ").";
    }

    return true;
}

bool Level4_2::run()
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

    if (runMode == MODE_MANUAL)
    {
        note = "Manual mode is active. Reset before running automatic BFS.";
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

void Level4_2::reset()
{
    active = false;
    finished = false;
    stepNum = 0;
    mistakeCount = 0;

    resetAlgo();
    note = "Mission reset.";
}

bool Level4_2::pickGroup(int vId, int group)
{
    if (!active || finished)
    {
        return false;
    }

    if (runMode == MODE_AUTO)
    {
        note = "Automatic BFS mode is active. Reset before manual assignment.";
        return false;
    }

    runMode = MODE_MANUAL;
    bfsQueue.clear();

    if (group != GROUP_A && group != GROUP_B)
    {
        mistakeCount++;
        note = "Invalid group selection.";
        return false;
    }

    int vIdx = graph->findVertexIndex(vId);
    if (vIdx == -1)
    {
        mistakeCount++;
        note = "Selected vertex does not exist.";
        return false;
    }

    if (color[vIdx] != GROUP_NONE)
    {
        if (color[vIdx] == group)
        {
            note = "Vertex " + intToStr(vId) + " is already in Group " + intToStr(group) + ".";
            return true;
        }

        mistakeCount++;
        note = "Incorrect: vertex " + intToStr(vId) + " already belongs to the opposite group.";
        return false;
    }

    int nbCount = graph->getAdjacencyListSize(vId);
    if (nbCount < 0)
    {
        return false;
    }

    for (int i = 0; i < nbCount; i++)
    {
        int nbId = -1;
        if (!graph->getNeighbour(vId, i, nbId))
        {
            return false;
        }

        int nbIdx = graph->findVertexIndex(nbId);
        if (nbIdx == -1)
        {
            return false;
        }

        if (color[nbIdx] == group)
        {
            mistakeCount++;
            note = "Conflict: neighbour " + intToStr(nbId) + " is already in Group " + intToStr(group) + ".";
            return false;
        }
    }

    color[vIdx] = group;
    activeNode = vId;
    stepNum++;

    if (findNextUncolored() == -1)
    {
        bipartiteOk = true;
        conflictFound = false;
        finished = true;
        note = "All vertices assigned without conflict: graph is bipartite.";
    }
    else
    {
        note = "Assigned vertex " + intToStr(vId) + " to Group " + intToStr(group) + ".";
    }

    return true;
}

bool Level4_2::reportConflict(int edgeId)
{
    if (!active || finished)
    {
        return false;
    }

    if (runMode == MODE_AUTO)
    {
        note = "Automatic BFS mode is active. Reset before manual reporting.";
        return false;
    }

    runMode = MODE_MANUAL;
    bfsQueue.clear();

    Edge e;
    if (!graph->getEdge(edgeId, e))
    {
        mistakeCount++;
        note = "Selected edge does not exist.";
        return false;
    }

    bool refBipartite = true;
    if (!checkGraphBipartiteRef(refBipartite))
    {
        return false;
    }

    if (refBipartite)
    {
        mistakeCount++;
        note = "Incorrect: graph is bipartite and has no odd-cycle conflict.";
        return false;
    }

    bool inOddCycle = false;
    if (!edgeInOddCycle(edgeId, inOddCycle))
    {
        return false;
    }

    if (!inOddCycle)
    {
        mistakeCount++;
        note = "Selected edge does not lie on an odd cycle.";
        return false;
    }

    bipartiteOk = false;
    conflictFound = true;
    conflictU = e.getFrom();
    conflictV = e.getTo();
    conflictEdge = e;
    finished = true;
    stepNum++;
    note = "Conflict confirmed on edge " + intToStr(edgeId) + ".";
    return true;
}

bool Level4_2::started() const
{
    return active;
}

bool Level4_2::done() const
{
    return finished;
}

bool Level4_2::bipartite() const
{
    return bipartiteOk;
}

bool Level4_2::hasConflict() const
{
    return conflictFound;
}

int Level4_2::mode() const
{
    return runMode;
}

int Level4_2::steps() const
{
    return stepNum;
}

int Level4_2::components() const
{
    return compCount;
}

int Level4_2::currNode() const
{
    return activeNode;
}

int Level4_2::currNb() const
{
    return lastNb;
}

int Level4_2::queueCount() const
{
    return bfsQueue.getSize();
}

bool Level4_2::groupOf(int vId, int& outGroup) const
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

    outGroup = color[idx];
    return true;
}

bool Level4_2::conflictNodes(int& outU, int& outV) const
{
    if (!conflictFound)
    {
        return false;
    }

    outU = conflictU;
    outV = conflictV;
    return true;
}

bool Level4_2::conflictEdgeInfo(Edge& outEdge) const
{
    if (!conflictFound)
    {
        return false;
    }

    outEdge = conflictEdge;
    return true;
}

int Level4_2::mistakes() const
{
    return mistakeCount;
}

int Level4_2::mistakeLimit() const
{
    return MISTAKE_BUDGET;
}

bool Level4_2::budgetExhausted() const
{
    return mistakeCount >= MISTAKE_BUDGET;
}

int Level4_2::stars() const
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

string Level4_2::status() const
{
    return note;
}

bool Level4_2::verify(string& err) const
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

    bool refBipartite = true;
    if (!checkGraphBipartiteRef(refBipartite))
    {
        err = "Reference bipartite check failed.";
        return false;
    }

    int eCount = graph->getEdgeListSize();

    if (bipartiteOk)
    {
        if (conflictFound || !refBipartite)
        {
            err = "Graph is not bipartite or conflict flag disagrees.";
            return false;
        }

        for (int i = 0; i < stateSize; i++)
        {
            if (color[i] != GROUP_A && color[i] != GROUP_B)
            {
                err = "Not all vertices are assigned to Group 0 or Group 1.";
                return false;
            }
        }

        for (int i = 0; i < eCount; i++)
        {
            Edge e;
            if (!graph->getEdgeAtIndex(i, e))
            {
                err = "Failed to retrieve edge during bipartite verification.";
                return false;
            }

            int uIdx = graph->findVertexIndex(e.getFrom());
            int vIdx = graph->findVertexIndex(e.getTo());
            if (uIdx == -1 || vIdx == -1)
            {
                err = "Edge contains invalid endpoint.";
                return false;
            }

            if (color[uIdx] == color[vIdx])
            {
                err = "Bipartite violation: edge connects two vertices in the same group.";
                return false;
            }
        }

        err = "Bipartite two-colouring verified.";
        return true;
    }

    if (!conflictFound || refBipartite)
    {
        err = "Non-bipartite result disagrees with graph structure.";
        return false;
    }

    if (!graph->containsEdge(conflictEdge.getId()))
    {
        err = "Reported conflict edge does not exist.";
        return false;
    }

    if (runMode == MODE_AUTO)
    {
        int cuIdx = graph->findVertexIndex(conflictEdge.getFrom());
        int cvIdx = graph->findVertexIndex(conflictEdge.getTo());
        if (cuIdx == -1 || cvIdx == -1 || color[cuIdx] == GROUP_NONE || color[cuIdx] != color[cvIdx])
        {
            err = "Reported conflict edge endpoints do not share the same assigned group.";
            return false;
        }
    }
    else
    {
        bool inCycle = false;
        if (!edgeInOddCycle(conflictEdge.getId(), inCycle) || !inCycle)
        {
            err = "Reported conflict edge does not lie on an odd cycle.";
            return false;
        }
    }

    err = "Non-bipartite conflict verified.";
    return true;
}

const Graph& Level4_2::getGraph() const
{
    return *graph;
}