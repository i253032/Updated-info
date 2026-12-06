#include "Level4.1.h"
#include "Graph.h"
#include "Edge.h"

using namespace std;

Level4_1::Level4_1()
{
    graph = new Graph();

    active = false;
    finished = false;
    orderValid = false;
    cycleFound = false;

    stepNum = 0;
    activeNode = -1;
    mistakeCount = 0;

    indeg = nullptr;
    processed = nullptr;
    order = nullptr;
    stateSize = 0;
    orderSize = 0;

    note = "Mission not started.";
}

Level4_1::Level4_1(const Graph& srcGraph)
{
    graph = new Graph(srcGraph);

    active = false;
    finished = false;
    orderValid = false;
    cycleFound = false;

    stepNum = 0;
    activeNode = -1;
    mistakeCount = 0;

    indeg = nullptr;
    processed = nullptr;
    order = nullptr;
    stateSize = 0;
    orderSize = 0;

    string err;
    if (!checkDirected(*graph, err))
    {
        note = err;
    }
    else
    {
        resetAlgo();
        note = "Graph loaded.";
    }
}

Level4_1::Level4_1(const Level4_1& other)
{
    graph = new Graph(*other.graph);
    zeroQueue = other.zeroQueue;

    active = other.active;
    finished = other.finished;
    orderValid = other.orderValid;
    cycleFound = other.cycleFound;

    stepNum = other.stepNum;
    activeNode = other.activeNode;
    mistakeCount = other.mistakeCount;

    stateSize = other.stateSize;
    orderSize = other.orderSize;

    if (stateSize > 0)
    {
        indeg = new int[stateSize];
        processed = new bool[stateSize];
        order = new int[stateSize];

        for (int i = 0; i < stateSize; i++)
        {
            indeg[i] = other.indeg[i];
            processed[i] = other.processed[i];
        }
        for (int i = 0; i < orderSize; i++)
        {
            order[i] = other.order[i];
        }
    }
    else
    {
        indeg = nullptr;
        processed = nullptr;
        order = nullptr;
    }

    note = other.note;
}

Level4_1::~Level4_1()
{
    delete graph;
    graph = nullptr;
    freeState();
}

Level4_1& Level4_1::operator=(const Level4_1& other)
{
    if (this != &other)
    {
        Graph* nextGraph = new Graph(*other.graph);
        int* nextIndeg = (other.stateSize > 0) ? new int[other.stateSize] : nullptr;
        bool* nextProc = (other.stateSize > 0) ? new bool[other.stateSize] : nullptr;
        int* nextOrder = (other.stateSize > 0) ? new int[other.stateSize] : nullptr;

        for (int i = 0; i < other.stateSize; i++)
        {
            nextIndeg[i] = other.indeg[i];
            nextProc[i] = other.processed[i];
        }
        for (int i = 0; i < other.orderSize; i++)
        {
            nextOrder[i] = other.order[i];
        }

        delete graph;
        freeState();

        graph = nextGraph;
        zeroQueue = other.zeroQueue;

        indeg = nextIndeg;
        processed = nextProc;
        order = nextOrder;
        stateSize = other.stateSize;
        orderSize = other.orderSize;

        active = other.active;
        finished = other.finished;
        orderValid = other.orderValid;
        cycleFound = other.cycleFound;

        stepNum = other.stepNum;
        activeNode = other.activeNode;
        mistakeCount = other.mistakeCount;
        note = other.note;
    }

    return *this;
}

void Level4_1::freeState()
{
    delete[] indeg;
    delete[] processed;
    delete[] order;

    indeg = nullptr;
    processed = nullptr;
    order = nullptr;
    stateSize = 0;
    orderSize = 0;
}

void Level4_1::allocState()
{
    int vCount = (graph != nullptr) ? graph->getVertexCount() : 0;

    if (vCount != stateSize)
    {
        freeState();
        stateSize = vCount;

        if (stateSize > 0)
        {
            indeg = new int[stateSize];
            processed = new bool[stateSize];
            order = new int[stateSize];
        }
    }

    for (int i = 0; i < stateSize; i++)
    {
        indeg[i] = 0;
        processed[i] = false;
    }
    orderSize = 0;
}

void Level4_1::resetAlgo()
{
    allocState();
    zeroQueue.clear();

    activeNode = -1;
    orderValid = false;
    cycleFound = false;

    if (graph == nullptr || stateSize == 0)
    {
        return;
    }

    int eCount = graph->getEdgeListSize();
    for (int i = 0; i < eCount; i++)
    {
        Edge edge;
        if (!graph->getEdgeAtIndex(i, edge))
        {
            continue;
        }

        int toIdx = graph->findVertexIndex(edge.getTo());
        if (toIdx != -1)
        {
            indeg[toIdx]++;
        }
    }

    for (int i = 0; i < stateSize; i++)
    {
        if (indeg[i] == 0)
        {
            int vId = graph->getVertexIdAtIndex(i);
            if (vId != -1)
            {
                zeroQueue.enqueue(vId);
            }
        }
    }
}

bool Level4_1::checkDirected(const Graph& target, string& err) const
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

        if (!edge.isDirected())
        {
            err = "Topological sort requires a directed graph.";
            return false;
        }
    }

    return true;
}

void Level4_1::processTask(int uId, int uIdx)
{
    processed[uIdx] = true;
    order[orderSize] = uId;
    orderSize++;
    activeNode = uId;

    int nbCount = graph->getAdjacencyListSize(uId);
    for (int i = 0; i < nbCount; i++)
    {
        int vId = -1;
        if (!graph->getNeighbour(uId, i, vId))
        {
            note = "Failed to retrieve neighbour.";
            return;
        }

        int vIdx = graph->findVertexIndex(vId);
        if (vIdx != -1 && !processed[vIdx])
        {
            indeg[vIdx]--;
            if (indeg[vIdx] == 0)
            {
                if (!zeroQueue.enqueue(vId))
                {
                    note = "Failed to enqueue zero-indegree task.";
                    return;
                }
            }
        }
    }

    stepNum++;

    if (zeroQueue.isEmpty())
    {
        if (orderSize == stateSize)
        {
            orderValid = true;
            cycleFound = false;
            finished = true;
            note = "Kahn completed: valid topological order found.";
        }
        else
        {
            orderValid = false;
            cycleFound = true;
            finished = true;
            note = "Directed cycle detected: topological ordering impossible.";
        }
    }
    else
    {
        note = "Scheduled task " + intToStr(uId) + ".";
    }
}

bool Level4_1::removeFromQueue(int targetId)
{
    bool removed = false;
    int qSize = zeroQueue.getSize();

    for (int i = 0; i < qSize; i++)
    {
        int item = -1;
        if (zeroQueue.dequeue(item))
        {
            if (!removed && item == targetId)
            {
                removed = true;
            }
            else if (!zeroQueue.enqueue(item))
            {
                return false;
            }
        }
    }

    return removed;
}

string Level4_1::intToStr(int val) const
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

bool Level4_1::load(const Graph& srcGraph)
{
    string err;
    if (!checkDirected(srcGraph, err))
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

bool Level4_1::start()
{
    if (graph == nullptr)
    {
        note = "Graph is not available.";
        return false;
    }

    string err;
    if (!checkDirected(*graph, err))
    {
        note = err;
        return false;
    }

    active = true;
    finished = false;
    stepNum = 0;
    mistakeCount = 0;

    resetAlgo();
    note = "Schedule the Heist mission started.";

    return true;
}

bool Level4_1::step()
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

    if (zeroQueue.isEmpty())
    {
        if (orderSize == stateSize)
        {
            orderValid = true;
            cycleFound = false;
            note = "Kahn completed: valid topological order found.";
        }
        else
        {
            orderValid = false;
            cycleFound = true;
            note = "Directed cycle detected: topological ordering impossible.";
        }
        finished = true;
        return true;
    }

    int uId = -1;
    if (!zeroQueue.dequeue(uId))
    {
        note = "Queue dequeue failed.";
        return false;
    }

    int uIdx = graph->findVertexIndex(uId);
    if (uIdx == -1 || processed[uIdx])
    {
        note = "Invalid queued task.";
        return false;
    }

    int beforeStep = stepNum;
    processTask(uId, uIdx);
    return stepNum > beforeStep;
}

bool Level4_1::run()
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

void Level4_1::reset()
{
    active = false;
    finished = false;
    stepNum = 0;
    mistakeCount = 0;

    resetAlgo();
    note = "Mission reset.";
}

bool Level4_1::pickTask(int vId)
{
    if (!active || finished)
    {
        return false;
    }

    int vIdx = graph->findVertexIndex(vId);
    if (vIdx == -1)
    {
        mistakeCount++;
        note = "Selected task does not exist.";
        return false;
    }

    if (processed[vIdx])
    {
        mistakeCount++;
        note = "Task is already scheduled.";
        return false;
    }

    if (indeg[vIdx] != 0)
    {
        mistakeCount++;
        note = "Task still has unmet prerequisites (indegree > 0).";
        return false;
    }

    if (!removeFromQueue(vId))
    {
        note = "Task not found in zero-indegree queue.";
        return false;
    }

    int beforeStep = stepNum;
    processTask(vId, vIdx);
    return stepNum > beforeStep;
}

bool Level4_1::reportCycle()
{
    if (!active || finished)
    {
        return false;
    }

    if (zeroQueue.isEmpty() && orderSize < stateSize)
    {
        orderValid = false;
        cycleFound = true;
        finished = true;
        stepNum++;
        note = "Directed cycle confirmed: topological ordering impossible.";
        return true;
    }

    mistakeCount++;
    note = "Zero-indegree tasks are still available.";
    return false;
}

bool Level4_1::started() const
{
    return active;
}

bool Level4_1::done() const
{
    return finished;
}

bool Level4_1::validOrder() const
{
    return orderValid;
}

bool Level4_1::hasCycle() const
{
    return cycleFound;
}

int Level4_1::steps() const
{
    return stepNum;
}

int Level4_1::currNode() const
{
    return activeNode;
}

int Level4_1::queueCount() const
{
    return zeroQueue.getSize();
}

bool Level4_1::indegreeOf(int vId, int& outDeg) const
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

    outDeg = indeg[idx];
    return true;
}

bool Level4_1::nodeDone(int vId) const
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

    return processed[idx];
}

int Level4_1::orderLen() const
{
    return orderSize;
}

bool Level4_1::orderAt(int idx, int& outId) const
{
    if (idx < 0 || idx >= orderSize)
    {
        return false;
    }

    outId = order[idx];
    return true;
}

int Level4_1::mistakes() const
{
    return mistakeCount;
}

int Level4_1::stars() const
{
    string err;
    if (!finished || mistakeCount > MAX_MISTAKES || !verify(err))
    {
        return 0;
    }

    if (mistakeCount == 0)
    {
        return 3;
    }

    if (mistakeCount == 1)
    {
        return 2;
    }

    return 1;
}

string Level4_1::status() const
{
    return note;
}

bool Level4_1::verify(string& err) const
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

    int* pos = new int[stateSize];
    for (int i = 0; i < stateSize; i++)
    {
        pos[i] = -1;
    }

    for (int i = 0; i < orderSize; i++)
    {
        int idx = graph->findVertexIndex(order[i]);
        if (idx == -1 || pos[idx] != -1)
        {
            delete[] pos;
            err = "Ordering contains invalid or duplicate vertex.";
            return false;
        }
        if (!processed[idx])
        {
            delete[] pos;
            err = "Ordering entry is not marked processed.";
            return false;
        }
        pos[idx] = i;
    }

    int procCount = 0;
    for (int i = 0; i < stateSize; i++)
    {
        if (processed[i])
        {
            if (pos[i] == -1)
            {
                delete[] pos;
                err = "Processed vertex is missing from ordering.";
                return false;
            }
            procCount++;
        }
    }

    if (procCount != orderSize)
    {
        delete[] pos;
        err = "Processed count does not match ordering length.";
        return false;
    }

    int eCount = graph->getEdgeListSize();

    if (cycleFound)
    {
        if (orderValid || orderSize >= stateSize)
        {
            delete[] pos;
            err = "Cycle flag conflicts with completed ordering.";
            return false;
        }

        for (int i = 0; i < eCount; i++)
        {
            Edge e;
            if (!graph->getEdgeAtIndex(i, e))
            {
                delete[] pos;
                err = "Failed to retrieve graph edge during cycle verification.";
                return false;
            }

            int uIdx = graph->findVertexIndex(e.getFrom());
            int vIdx = graph->findVertexIndex(e.getTo());
            if (uIdx == -1 || vIdx == -1)
            {
                delete[] pos;
                err = "Graph contains invalid edge endpoint.";
                return false;
            }

            if (pos[vIdx] != -1)
            {
                if (pos[uIdx] == -1 || pos[uIdx] >= pos[vIdx])
                {
                    delete[] pos;
                    err = "Partial ordering violates dependency constraint.";
                    return false;
                }
            }
        }

        int* refDeg = new int[stateSize];
        for (int i = 0; i < stateSize; i++)
        {
            refDeg[i] = 0;
        }

        for (int i = 0; i < eCount; i++)
        {
            Edge e;
            if (!graph->getEdgeAtIndex(i, e))
            {
                delete[] refDeg;
                delete[] pos;
                err = "Failed to retrieve graph edge during reference check.";
                return false;
            }

            int toIdx = graph->findVertexIndex(e.getTo());
            if (toIdx == -1)
            {
                delete[] refDeg;
                delete[] pos;
                err = "Reference check encountered invalid endpoint.";
                return false;
            }
            refDeg[toIdx]++;
        }

        Queue refQ;
        for (int i = 0; i < stateSize; i++)
        {
            if (refDeg[i] == 0)
            {
                if (!refQ.enqueue(graph->getVertexIdAtIndex(i)))
                {
                    delete[] refDeg;
                    delete[] pos;
                    err = "Reference queue enqueue failed.";
                    return false;
                }
            }
        }

        int refOut = 0;
        while (!refQ.isEmpty())
        {
            int uId = -1;
            if (!refQ.dequeue(uId))
            {
                delete[] refDeg;
                delete[] pos;
                err = "Reference queue dequeue failed.";
                return false;
            }
            refOut++;

            int nbCount = graph->getAdjacencyListSize(uId);
            for (int i = 0; i < nbCount; i++)
            {
                int vId = -1;
                if (!graph->getNeighbour(uId, i, vId))
                {
                    delete[] refDeg;
                    delete[] pos;
                    err = "Failed to retrieve neighbour during reference check.";
                    return false;
                }

                int vIdx = graph->findVertexIndex(vId);
                if (vIdx != -1)
                {
                    refDeg[vIdx]--;
                    if (refDeg[vIdx] == 0)
                    {
                        if (!refQ.enqueue(vId))
                        {
                            delete[] refDeg;
                            delete[] pos;
                            err = "Reference queue enqueue failed.";
                            return false;
                        }
                    }
                }
            }
        }

        delete[] refDeg;
        delete[] pos;

        if (refOut >= stateSize)
        {
            err = "Graph is actually a DAG, but cycle was reported.";
            return false;
        }

        err = "Directed cycle verified: topological ordering impossible.";
        return true;
    }

    if (!orderValid || orderSize != stateSize)
    {
        delete[] pos;
        err = "Topological ordering does not contain all vertices.";
        return false;
    }

    for (int i = 0; i < eCount; i++)
    {
        Edge e;
        if (!graph->getEdgeAtIndex(i, e))
        {
            delete[] pos;
            err = "Failed to retrieve graph edge during DAG verification.";
            return false;
        }

        int uIdx = graph->findVertexIndex(e.getFrom());
        int vIdx = graph->findVertexIndex(e.getTo());
        if (uIdx == -1 || vIdx == -1 || pos[uIdx] >= pos[vIdx])
        {
            delete[] pos;
            err = "Dependency order violated: edge u -> v does not satisfy u before v.";
            return false;
        }
    }

    delete[] pos;
    err = "Topological ordering verified.";
    return true;
}

const Graph& Level4_1::getGraph() const
{
    return *graph;
}