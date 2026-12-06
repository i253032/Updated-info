#include "Mission1.2_Traversal.h"

Level12Traversal::Level12Traversal()
{
    vertexIds = nullptr;
    visited = nullptr;
    discovered = nullptr;
    traversalOrder = nullptr;
    queueSnapshot = nullptr;
    stackSnapshot = nullptr;
    discoveredNeighbors = nullptr;
    componentId = nullptr;
    parentId = nullptr;
    dfsCursor = nullptr;
    onActivePath = nullptr;
    cyclePath = nullptr;

    capacity = 0;
    vertexCount = 0;
    objective = OBJ_BFS;
    stepEvent = STEP_IDLE;
    stepCount = 0;
    startVertexId = -1;
    currentVertexId = -1;
    traversalCount = 0;
    queueSnapshotCount = 0;
    stackSnapshotCount = 0;
    discoveredNeighborCount = 0;

    backtrackFromId = -1;
    backtrackToId = -1;

    currentComponent = 0;
    componentCount = 0;
    scanCursor = 0;

    examinedFromId = -1;
    examinedToId = -1;
    parentEdgeIgnored = false;
    cycleFound = false;
    cycleLength = 0;

    configured = false;
    complete = false;
    statusMessage = "Network not loaded.";
}

Level12Traversal::Level12Traversal(const Level12Traversal& other)
{
    vertexIds = nullptr;
    visited = nullptr;
    discovered = nullptr;
    traversalOrder = nullptr;
    queueSnapshot = nullptr;
    stackSnapshot = nullptr;
    discoveredNeighbors = nullptr;
    componentId = nullptr;
    parentId = nullptr;
    dfsCursor = nullptr;
    onActivePath = nullptr;
    cyclePath = nullptr;
    capacity = 0;

    copyFrom(other);
}

Level12Traversal::~Level12Traversal()
{
    freeBuffers();
}

Level12Traversal& Level12Traversal::operator=(const Level12Traversal& other)
{
    if (this != &other)
    {
        copyFrom(other);
    }
    return *this;
}

void Level12Traversal::allocateBuffers(int count)
{
    freeBuffers();
    if (count <= 0)
    {
        capacity = 0;
        return;
    }

    capacity = count;
    vertexIds = new int[capacity];
    visited = new bool[capacity];
    discovered = new bool[capacity];
    traversalOrder = new int[capacity];
    queueSnapshot = new int[capacity];
    stackSnapshot = new int[capacity];
    discoveredNeighbors = new int[capacity];
    componentId = new int[capacity];
    parentId = new int[capacity];
    dfsCursor = new int[capacity];
    onActivePath = new bool[capacity];
    cyclePath = new int[capacity + 1];
}

void Level12Traversal::freeBuffers()
{
    delete[] vertexIds;
    delete[] visited;
    delete[] discovered;
    delete[] traversalOrder;
    delete[] queueSnapshot;
    delete[] stackSnapshot;
    delete[] discoveredNeighbors;
    delete[] componentId;
    delete[] parentId;
    delete[] dfsCursor;
    delete[] onActivePath;
    delete[] cyclePath;

    vertexIds = nullptr;
    visited = nullptr;
    discovered = nullptr;
    traversalOrder = nullptr;
    queueSnapshot = nullptr;
    stackSnapshot = nullptr;
    discoveredNeighbors = nullptr;
    componentId = nullptr;
    parentId = nullptr;
    dfsCursor = nullptr;
    onActivePath = nullptr;
    cyclePath = nullptr;
    capacity = 0;
}

void Level12Traversal::copyFrom(const Level12Traversal& other)
{
    graph = other.graph;
    bfsQueue = other.bfsQueue;
    dfsStack = other.dfsStack;

    allocateBuffers(other.capacity);
    vertexCount = other.vertexCount;
    objective = other.objective;
    stepEvent = other.stepEvent;
    stepCount = other.stepCount;
    startVertexId = other.startVertexId;
    currentVertexId = other.currentVertexId;
    traversalCount = other.traversalCount;
    queueSnapshotCount = other.queueSnapshotCount;
    stackSnapshotCount = other.stackSnapshotCount;
    discoveredNeighborCount = other.discoveredNeighborCount;

    backtrackFromId = other.backtrackFromId;
    backtrackToId = other.backtrackToId;

    currentComponent = other.currentComponent;
    componentCount = other.componentCount;
    scanCursor = other.scanCursor;

    examinedFromId = other.examinedFromId;
    examinedToId = other.examinedToId;
    parentEdgeIgnored = other.parentEdgeIgnored;
    cycleFound = other.cycleFound;
    cycleLength = other.cycleLength;

    configured = other.configured;
    complete = other.complete;
    statusMessage = other.statusMessage;

    for (int i = 0; i < capacity; i++)
    {
        vertexIds[i] = other.vertexIds[i];
        visited[i] = other.visited[i];
        discovered[i] = other.discovered[i];
        traversalOrder[i] = other.traversalOrder[i];
        queueSnapshot[i] = other.queueSnapshot[i];
        stackSnapshot[i] = other.stackSnapshot[i];
        discoveredNeighbors[i] = other.discoveredNeighbors[i];
        componentId[i] = other.componentId[i];
        parentId[i] = other.parentId[i];
        dfsCursor[i] = other.dfsCursor[i];
        onActivePath[i] = other.onActivePath[i];
    }

    for (int i = 0; i <= capacity; i++)
    {
        cyclePath[i] = other.cyclePath[i];
    }
}

void Level12Traversal::sortAscending(int* values, int count) const
{
    for (int i = 1; i < count; i++)
    {
        int key = values[i];
        int j = i - 1;
        while (j >= 0 && values[j] > key)
        {
            values[j + 1] = values[j];
            j--;
        }
        values[j + 1] = key;
    }
}

int Level12Traversal::indexOf(int vertexId) const
{
    for (int i = 0; i < vertexCount; i++)
    {
        if (vertexIds[i] == vertexId)
        {
            return i;
        }
    }
    return -1;
}

void Level12Traversal::clearRuntimeArrays()
{
    bfsQueue.clear();
    dfsStack.clear();

    traversalCount = 0;
    queueSnapshotCount = 0;
    stackSnapshotCount = 0;
    discoveredNeighborCount = 0;
    currentVertexId = -1;
    stepEvent = STEP_IDLE;
    stepCount = 0;
    complete = false;

    backtrackFromId = -1;
    backtrackToId = -1;

    currentComponent = 0;
    componentCount = 0;
    scanCursor = 0;

    examinedFromId = -1;
    examinedToId = -1;
    parentEdgeIgnored = false;
    cycleFound = false;
    cycleLength = 0;

    for (int i = 0; i < capacity; i++)
    {
        visited[i] = false;
        discovered[i] = false;
        traversalOrder[i] = -1;
        queueSnapshot[i] = -1;
        stackSnapshot[i] = -1;
        discoveredNeighbors[i] = -1;
        componentId[i] = 0;
        parentId[i] = -1;
        dfsCursor[i] = 0;
        onActivePath[i] = false;
    }

    for (int i = 0; i <= capacity; i++)
    {
        cyclePath[i] = -1;
    }
}

void Level12Traversal::syncQueueSnapshot()
{
    queueSnapshotCount = 0;
    if (capacity <= 0)
    {
        return;
    }

    Queue temp(bfsQueue);
    int val = -1;
    while (!temp.isEmpty() && queueSnapshotCount < capacity)
    {
        if (temp.dequeue(val))
        {
            queueSnapshot[queueSnapshotCount++] = val;
        }
    }
}

void Level12Traversal::syncStackSnapshot()
{
    stackSnapshotCount = 0;
    if (capacity <= 0)
    {
        return;
    }

    // Store stack bottom-to-top so index 0 is bottom and index (count - 1) is top.
    Stack temp(dfsStack);
    int rawCount = 0;
    int* raw = new int[capacity];
    int val = -1;
    while (!temp.isEmpty() && rawCount < capacity)
    {
        if (temp.pop(val))
        {
            raw[rawCount++] = val;
        }
    }

    for (int i = rawCount - 1; i >= 0; i--)
    {
        stackSnapshot[stackSnapshotCount++] = raw[i];
    }

    delete[] raw;
}

bool Level12Traversal::configure(const LevelGraphData& source, int initialStartVertexId)
{
    Graph built(source.vertexCount > 0 ? source.vertexCount : 4,
        source.edgeCount > 0 ? source.edgeCount : 4);

    for (int i = 0; i < source.vertexCount; i++)
    {
        if (!built.addVertex(source.vertices[i].id,
            source.vertices[i].label,
            source.vertices[i].x,
            source.vertices[i].y))
        {
            configured = false;
            statusMessage = "Invalid vertex configuration in level graph.";
            return false;
        }
    }

    for (int i = 0; i < source.edgeCount; i++)
    {
        const LevelEdgeData& edge = source.edges[i];
        int cap = (edge.capacity < 0) ? 0 : edge.capacity;
        if (!built.addEdge(edge.id, edge.from, edge.to, edge.weight, cap, false))
        {
            configured = false;
            statusMessage = "Invalid undirected edge configuration in level graph.";
            return false;
        }
    }

    return configureFromGraph(built, initialStartVertexId);
}

bool Level12Traversal::configureFromGraph(const Graph& sourceGraph, int initialStartVertexId)
{
    std::string errMsg;
    if (!sourceGraph.isEmpty() && !sourceGraph.validateGraph(errMsg))
    {
        configured = false;
        statusMessage = errMsg;
        return false;
    }

    graph = sourceGraph;
    vertexCount = graph.getVertexCount();
    allocateBuffers(vertexCount);

    for (int i = 0; i < vertexCount; i++)
    {
        vertexIds[i] = graph.getVertexIdAtIndex(i);
    }
    sortAscending(vertexIds, vertexCount);

    if (vertexCount == 0)
    {
        startVertexId = -1;
    }
    else if (indexOf(initialStartVertexId) >= 0)
    {
        startVertexId = initialStartVertexId;
    }
    else
    {
        startVertexId = vertexIds[0];
    }

    configured = true;
    resetObjective(OBJ_BFS);
    return true;
}

bool Level12Traversal::selectStartVertex(int vertexId)
{
    if (!configured || vertexCount <= 0)
    {
        statusMessage = "Graph has no valid vertices.";
        return false;
    }

    if (indexOf(vertexId) < 0)
    {
        statusMessage = "Invalid vertex ID selected.";
        return false;
    }

    startVertexId = vertexId;
    if (objective == OBJ_BFS || objective == OBJ_DFS)
    {
        resetObjective(objective);
        statusMessage = "Start vertex set to " + std::to_string(startVertexId) + ". Press STEP or RUN.";
    }
    return true;
}

void Level12Traversal::resetObjective(int objectiveId)
{
    if (objectiveId < OBJ_BFS || objectiveId >= OBJ_COUNT)
    {
        objectiveId = OBJ_BFS;
    }

    objective = objectiveId;
    clearRuntimeArrays();

    if (!configured)
    {
        statusMessage = "Graph not configured.";
        return;
    }

    if (objective == OBJ_BFS)
    {
        statusMessage = "BFS ready from vertex " + std::to_string(startVertexId) + ". Press STEP or RUN.";
    }
    else if (objective == OBJ_DFS)
    {
        statusMessage = "DFS ready from vertex " + std::to_string(startVertexId) + ". Press STEP or RUN.";
    }
    else if (objective == OBJ_COMPONENTS)
    {
        statusMessage = "Connected Components ready. Press STEP or RUN.";
    }
    else if (objective == OBJ_CYCLE)
    {
        statusMessage = "Cycle Detection ready. Press STEP or RUN.";
    }
}

void Level12Traversal::resetAll()
{
    if (configured && vertexCount > 0 && indexOf(startVertexId) < 0)
    {
        startVertexId = vertexIds[0];
    }
    resetObjective(OBJ_BFS);
}

int Level12Traversal::getSortedNeighbors(int vertexId, int* outNeighbors, int maxCount) const
{
    if (!configured || outNeighbors == nullptr || maxCount <= 0)
    {
        return 0;
    }

    int deg = graph.getDegree(vertexId);
    if (deg <= 0)
    {
        return 0;
    }

    int* temp = new int[deg];
    int count = 0;
    for (int i = 0; i < deg; i++)
    {
        int nbId = -1;
        if (graph.getNeighbour(vertexId, i, nbId))
        {
            temp[count++] = nbId;
        }
    }

    sortAscending(temp, count);

    int copied = (count < maxCount) ? count : maxCount;
    for (int i = 0; i < copied; i++)
    {
        outNeighbors[i] = temp[i];
    }

    delete[] temp;
    return copied;
}

bool Level12Traversal::step()
{
    if (!configured || complete)
    {
        return false;
    }

    if (objective == OBJ_BFS)
    {
        return stepBfs();
    }
    if (objective == OBJ_DFS)
    {
        return stepDfs();
    }
    if (objective == OBJ_COMPONENTS)
    {
        return stepComponents();
    }
    if (objective == OBJ_CYCLE)
    {
        return stepCycle();
    }
    return false;
}

void Level12Traversal::runToEnd()
{
    if (!configured)
    {
        return;
    }

    int maxIterations = (vertexCount + 1) * (vertexCount + 4) + 16;
    int guard = 0;
    while (!complete && guard < maxIterations)
    {
        if (!step())
        {
            break;
        }
        guard++;
    }
}

bool Level12Traversal::stepBfs()
{
    discoveredNeighborCount = 0;

    if (vertexCount <= 0)
    {
        complete = true;
        stepEvent = STEP_COMPLETE;
        statusMessage = "BFS complete: graph is empty.";
        return true;
    }

    int startIdx = indexOf(startVertexId);
    if (startIdx < 0)
    {
        statusMessage = "Invalid BFS start vertex.";
        return false;
    }

    if (bfsQueue.isEmpty() && traversalCount == 0)
    {
        discovered[startIdx] = true;
        bfsQueue.enqueue(startVertexId);
        syncQueueSnapshot();
        currentVertexId = startVertexId;
        stepCount++;
        stepEvent = STEP_SELECT_START;
        statusMessage = "Selected start vertex " + std::to_string(startVertexId) + " and enqueued it.";
        return true;
    }

    int u = -1;
    if (!bfsQueue.dequeue(u))
    {
        complete = true;
        stepEvent = STEP_COMPLETE;
        statusMessage = "BFS traversal complete.";
        return true;
    }

    int uIdx = indexOf(u);
    currentVertexId = u;
    if (uIdx >= 0 && !visited[uIdx])
    {
        visited[uIdx] = true;
        traversalOrder[traversalCount++] = u;
    }

    int* neighbors = new int[vertexCount];
    int nbCount = getSortedNeighbors(u, neighbors, vertexCount);

    for (int i = 0; i < nbCount; i++)
    {
        int v = neighbors[i];
        int vIdx = indexOf(v);
        if (vIdx >= 0 && !discovered[vIdx])
        {
            discovered[vIdx] = true;
            bfsQueue.enqueue(v);
            discoveredNeighbors[discoveredNeighborCount++] = v;
        }
    }

    delete[] neighbors;
    syncQueueSnapshot();
    stepCount++;

    if (bfsQueue.isEmpty())
    {
        complete = true;
        stepEvent = STEP_COMPLETE;
        statusMessage = "Visited " + std::to_string(u) + ". Queue empty — BFS complete.";
    }
    else if (discoveredNeighborCount > 0)
    {
        stepEvent = STEP_ENQUEUE;
        statusMessage = "Visited " + std::to_string(u) + "; enqueued " + std::to_string(discoveredNeighborCount) + " neighbor(s).";
    }
    else
    {
        stepEvent = STEP_VISIT_VERTEX;
        statusMessage = "Visited " + std::to_string(u) + "; no new unvisited neighbors.";
    }

    return true;
}

bool Level12Traversal::stepDfs()
{
    discoveredNeighborCount = 0;
    backtrackFromId = -1;
    backtrackToId = -1;

    if (vertexCount <= 0)
    {
        complete = true;
        stepEvent = STEP_COMPLETE;
        statusMessage = "DFS complete: graph is empty.";
        return true;
    }

    int startIdx = indexOf(startVertexId);
    if (startIdx < 0)
    {
        statusMessage = "Invalid DFS start vertex.";
        return false;
    }

    if (dfsStack.isEmpty() && traversalCount == 0)
    {
        visited[startIdx] = true;
        discovered[startIdx] = true;
        dfsCursor[startIdx] = 0;
        traversalOrder[traversalCount++] = startVertexId;
        dfsStack.push(startVertexId);
        syncStackSnapshot();
        currentVertexId = startVertexId;
        stepCount++;
        stepEvent = STEP_SELECT_START;
        statusMessage = "Selected start vertex " + std::to_string(startVertexId) + " and pushed onto stack.";
        return true;
    }

    int u = -1;
    if (!dfsStack.peek(u))
    {
        complete = true;
        stepEvent = STEP_COMPLETE;
        statusMessage = "DFS traversal complete.";
        return true;
    }

    int uIdx = indexOf(u);
    int* neighbors = new int[vertexCount];
    int nbCount = getSortedNeighbors(u, neighbors, vertexCount);

    int nextUnvisited = -1;
    while (dfsCursor[uIdx] < nbCount)
    {
        int candidate = neighbors[dfsCursor[uIdx]];
        dfsCursor[uIdx]++;
        int candIdx = indexOf(candidate);
        if (candIdx >= 0 && !visited[candIdx])
        {
            nextUnvisited = candidate;
            break;
        }
    }

    delete[] neighbors;
    stepCount++;

    if (nextUnvisited != -1)
    {
        int vIdx = indexOf(nextUnvisited);
        visited[vIdx] = true;
        discovered[vIdx] = true;
        dfsCursor[vIdx] = 0;
        parentId[vIdx] = u;
        traversalOrder[traversalCount++] = nextUnvisited;
        dfsStack.push(nextUnvisited);
        syncStackSnapshot();

        currentVertexId = nextUnvisited;
        examinedFromId = u;
        examinedToId = nextUnvisited;
        discoveredNeighbors[discoveredNeighborCount++] = nextUnvisited;
        stepEvent = STEP_PUSH;
        statusMessage = "Explored edge " + std::to_string(u) + " -> " + std::to_string(nextUnvisited) + " (pushed " + std::to_string(nextUnvisited) + ").";
        return true;
    }

    int popped = -1;
    dfsStack.pop(popped);
    syncStackSnapshot();

    int newTop = -1;
    if (dfsStack.peek(newTop))
    {
        backtrackFromId = popped;
        backtrackToId = newTop;
        currentVertexId = newTop;
        stepEvent = STEP_BACKTRACK;
        statusMessage = "Dead end at " + std::to_string(popped) + "; backtracked to " + std::to_string(newTop) + ".";
    }
    else
    {
        backtrackFromId = popped;
        backtrackToId = -1;
        currentVertexId = popped;
        complete = true;
        stepEvent = STEP_COMPLETE;
        statusMessage = "Popped " + std::to_string(popped) + ". Stack empty — DFS complete.";
    }

    return true;
}

bool Level12Traversal::stepComponents()
{
    discoveredNeighborCount = 0;

    if (vertexCount <= 0)
    {
        complete = true;
        stepEvent = STEP_COMPLETE;
        statusMessage = "Connected Components complete: 0 components in empty graph.";
        return true;
    }

    if (!bfsQueue.isEmpty())
    {
        int u = -1;
        bfsQueue.dequeue(u);
        int uIdx = indexOf(u);
        currentVertexId = u;
        if (uIdx >= 0)
        {
            visited[uIdx] = true;
            componentId[uIdx] = currentComponent;
            traversalOrder[traversalCount++] = u;
        }

        int* neighbors = new int[vertexCount];
        int nbCount = getSortedNeighbors(u, neighbors, vertexCount);
        for (int i = 0; i < nbCount; i++)
        {
            int v = neighbors[i];
            int vIdx = indexOf(v);
            if (vIdx >= 0 && !discovered[vIdx])
            {
                discovered[vIdx] = true;
                componentId[vIdx] = currentComponent;
                bfsQueue.enqueue(v);
                discoveredNeighbors[discoveredNeighborCount++] = v;
            }
        }
        delete[] neighbors;
        syncQueueSnapshot();
        stepCount++;

        if (bfsQueue.isEmpty())
        {
            bool anyRemaining = false;
            for (int i = 0; i < vertexCount; i++)
            {
                if (!discovered[i])
                {
                    anyRemaining = true;
                    break;
                }
            }

            if (!anyRemaining)
            {
                complete = true;
                stepEvent = STEP_COMPLETE;
                statusMessage = "Assigned " + std::to_string(u) + " to Component " + std::to_string(currentComponent) +
                    ". Total components: " + std::to_string(componentCount) + ".";
                return true;
            }
        }

        stepEvent = STEP_VISIT_VERTEX;
        statusMessage = "Assigned vertex " + std::to_string(u) + " to Component " + std::to_string(currentComponent) + ".";
        return true;
    }

    while (scanCursor < vertexCount && discovered[scanCursor])
    {
        scanCursor++;
    }

    if (scanCursor < vertexCount)
    {
        componentCount++;
        currentComponent = componentCount;
        int rootId = vertexIds[scanCursor];
        discovered[scanCursor] = true;
        componentId[scanCursor] = currentComponent;
        bfsQueue.enqueue(rootId);
        syncQueueSnapshot();
        currentVertexId = rootId;
        stepCount++;
        stepEvent = STEP_NEW_COMPONENT;
        statusMessage = "Discovered Component " + std::to_string(currentComponent) + " starting at vertex " + std::to_string(rootId) + ".";
        return true;
    }

    complete = true;
    currentVertexId = -1;
    stepCount++;
    stepEvent = STEP_COMPLETE;
    statusMessage = "All components mapped. Total connected components: " + std::to_string(componentCount) + ".";
    return true;
}

bool Level12Traversal::stepCycle()
{
    parentEdgeIgnored = false;
    backtrackFromId = -1;
    backtrackToId = -1;

    if (vertexCount <= 0)
    {
        cycleFound = false;
        cycleLength = 0;
        complete = true;
        stepEvent = STEP_NO_CYCLE;
        statusMessage = "Empty graph contains no cycles.";
        return true;
    }

    if (dfsStack.isEmpty())
    {
        while (scanCursor < vertexCount && visited[scanCursor])
        {
            scanCursor++;
        }

        if (scanCursor >= vertexCount)
        {
            cycleFound = false;
            cycleLength = 0;
            complete = true;
            currentVertexId = -1;
            examinedFromId = -1;
            examinedToId = -1;
            stepCount++;
            stepEvent = STEP_NO_CYCLE;
            statusMessage = "Checked all components: graph is acyclic (no cycle exists).";
            return true;
        }

        int rootId = vertexIds[scanCursor];
        visited[scanCursor] = true;
        onActivePath[scanCursor] = true;
        parentId[scanCursor] = -1;
        dfsCursor[scanCursor] = 0;
        dfsStack.push(rootId);
        syncStackSnapshot();

        currentVertexId = rootId;
        examinedFromId = -1;
        examinedToId = -1;
        stepCount++;
        stepEvent = STEP_SELECT_START;
        statusMessage = "Starting cycle scan in component at vertex " + std::to_string(rootId) + ".";
        return true;
    }

    int u = -1;
    dfsStack.peek(u);
    int uIdx = indexOf(u);

    int* neighbors = new int[vertexCount];
    int nbCount = getSortedNeighbors(u, neighbors, vertexCount);

    if (dfsCursor[uIdx] < nbCount)
    {
        int v = neighbors[dfsCursor[uIdx]];
        dfsCursor[uIdx]++;
        delete[] neighbors;

        int vIdx = indexOf(v);
        currentVertexId = u;
        examinedFromId = u;
        examinedToId = v;
        stepCount++;

        if (v == parentId[uIdx])
        {
            parentEdgeIgnored = true;
            stepEvent = STEP_EXAMINE_EDGE;
            statusMessage = "Ignored parent edge (" + std::to_string(u) + " - " + std::to_string(v) + ").";
            return true;
        }

        if (vIdx >= 0 && !visited[vIdx])
        {
            visited[vIdx] = true;
            onActivePath[vIdx] = true;
            parentId[vIdx] = u;
            dfsCursor[vIdx] = 0;
            dfsStack.push(v);
            syncStackSnapshot();
            stepEvent = STEP_PUSH;
            statusMessage = "Tree edge (" + std::to_string(u) + " -> " + std::to_string(v) + "), parent[" + std::to_string(v) + "] = " + std::to_string(u) + ".";
            return true;
        }

        if (vIdx >= 0 && visited[vIdx])
        {
            // Reconstruct cycle path: v -> ... -> u -> v
            int* reverseChain = new int[vertexCount + 1];
            int chainLen = 0;
            int curr = u;
            while (curr != -1 && chainLen < vertexCount)
            {
                reverseChain[chainLen++] = curr;
                if (curr == v)
                {
                    break;
                }
                int cIdx = indexOf(curr);
                curr = (cIdx >= 0) ? parentId[cIdx] : -1;
            }

            cycleLength = 0;
            for (int i = chainLen - 1; i >= 0; i--)
            {
                cyclePath[cycleLength++] = reverseChain[i];
            }
            cyclePath[cycleLength++] = v;

            delete[] reverseChain;

            cycleFound = true;
            complete = true;
            stepEvent = STEP_CYCLE_FOUND;
            statusMessage = "Cycle detected via back-edge (" + std::to_string(u) + " - " + std::to_string(v) + ")!";
            return true;
        }
    }
    else
    {
        delete[] neighbors;
    }

    int popped = -1;
    dfsStack.pop(popped);
    int pIdx = indexOf(popped);
    if (pIdx >= 0)
    {
        onActivePath[pIdx] = false;
    }
    syncStackSnapshot();
    stepCount++;

    int newTop = -1;
    if (dfsStack.peek(newTop))
    {
        backtrackFromId = popped;
        backtrackToId = newTop;
        currentVertexId = newTop;
        stepEvent = STEP_BACKTRACK;
        statusMessage = "Finished neighbors of " + std::to_string(popped) + "; backtracked to " + std::to_string(newTop) + ".";
    }
    else
    {
        backtrackFromId = popped;
        backtrackToId = -1;
        currentVertexId = popped;
        stepEvent = STEP_POP;
        statusMessage = "Component rooted at " + std::to_string(popped) + " has no cycle.";
    }

    return true;
}

int Level12Traversal::getObjective() const { return objective; }
int Level12Traversal::getStepEvent() const { return stepEvent; }
int Level12Traversal::getStepCount() const { return stepCount; }
std::string Level12Traversal::getStatusMessage() const { return statusMessage; }
bool Level12Traversal::isConfigured() const { return configured; }
bool Level12Traversal::isComplete() const { return complete; }
int Level12Traversal::getVertexCount() const { return vertexCount; }
int Level12Traversal::getEdgeCount() const { return graph.getEdgeCount(); }

int Level12Traversal::getVertexIdAt(int sortedIndex) const
{
    if (sortedIndex < 0 || sortedIndex >= vertexCount)
    {
        return -1;
    }
    return vertexIds[sortedIndex];
}

int Level12Traversal::getStartVertexId() const { return startVertexId; }
int Level12Traversal::getCurrentVertexId() const { return currentVertexId; }
int Level12Traversal::getTraversalCount() const { return traversalCount; }

int Level12Traversal::getTraversalAt(int index) const
{
    if (index < 0 || index >= traversalCount)
    {
        return -1;
    }
    return traversalOrder[index];
}

bool Level12Traversal::isVisited(int vertexId) const
{
    int idx = indexOf(vertexId);
    return (idx >= 0) ? visited[idx] : false;
}

bool Level12Traversal::isDiscovered(int vertexId) const
{
    int idx = indexOf(vertexId);
    return (idx >= 0) ? discovered[idx] : false;
}

int Level12Traversal::getQueueCount() const { return queueSnapshotCount; }

int Level12Traversal::getQueueAt(int index) const
{
    if (index < 0 || index >= queueSnapshotCount)
    {
        return -1;
    }
    return queueSnapshot[index];
}

int Level12Traversal::getStackCount() const { return stackSnapshotCount; }

int Level12Traversal::getStackAt(int index) const
{
    if (index < 0 || index >= stackSnapshotCount)
    {
        return -1;
    }
    return stackSnapshot[index];
}

int Level12Traversal::getDiscoveredNeighborCount() const { return discoveredNeighborCount; }

int Level12Traversal::getDiscoveredNeighborAt(int index) const
{
    if (index < 0 || index >= discoveredNeighborCount)
    {
        return -1;
    }
    return discoveredNeighbors[index];
}

int Level12Traversal::getBacktrackFromId() const { return backtrackFromId; }
int Level12Traversal::getBacktrackToId() const { return backtrackToId; }
int Level12Traversal::getCurrentComponent() const { return currentComponent; }
int Level12Traversal::getComponentCount() const { return componentCount; }

int Level12Traversal::getComponentOfVertex(int vertexId) const
{
    int idx = indexOf(vertexId);
    return (idx >= 0) ? componentId[idx] : 0;
}

int Level12Traversal::getComponentMemberCount(int componentNumber) const
{
    if (componentNumber <= 0)
    {
        return 0;
    }
    int count = 0;
    for (int i = 0; i < vertexCount; i++)
    {
        if (componentId[i] == componentNumber)
        {
            count++;
        }
    }
    return count;
}

int Level12Traversal::getComponentMemberAt(int componentNumber, int memberIndex) const
{
    if (componentNumber <= 0 || memberIndex < 0)
    {
        return -1;
    }
    int seen = 0;
    for (int i = 0; i < vertexCount; i++)
    {
        if (componentId[i] == componentNumber)
        {
            if (seen == memberIndex)
            {
                return vertexIds[i];
            }
            seen++;
        }
    }
    return -1;
}

int Level12Traversal::getParentOfVertex(int vertexId) const
{
    int idx = indexOf(vertexId);
    return (idx >= 0) ? parentId[idx] : -1;
}

int Level12Traversal::getExaminedFromId() const { return examinedFromId; }
int Level12Traversal::getExaminedToId() const { return examinedToId; }
bool Level12Traversal::wasParentEdgeIgnored() const { return parentEdgeIgnored; }
bool Level12Traversal::hasUndirectedCycle() const { return cycleFound; }
int Level12Traversal::getCycleLength() const { return cycleLength; }

int Level12Traversal::getCycleVertexAt(int index) const
{
    if (index < 0 || index >= cycleLength)
    {
        return -1;
    }
    return cyclePath[index];
}

const Graph& Level12Traversal::getGraph() const { return graph; }

// ============================================================================
// Independent Graph-Theoretic Validator
// ============================================================================

static int FindSortedIndex(const Level12Traversal& engine, int vertexId)
{
    int n = engine.getVertexCount();
    for (int i = 0; i < n; i++)
    {
        if (engine.getVertexIdAt(i) == vertexId)
        {
            return i;
        }
    }
    return -1;
}

bool Level12Validator::validateBfs(const Level12Traversal& engine, std::string& outReport)
{
    if (!engine.isConfigured() || engine.getObjective() != Level12Traversal::OBJ_BFS || !engine.isComplete())
    {
        outReport = "BFS is not yet complete.";
        return false;
    }

    int vCount = engine.getVertexCount();
    if (vCount == 0)
    {
        outReport = "Empty graph BFS verified.";
        return engine.getTraversalCount() == 0;
    }

    int startId = engine.getStartVertexId();
    int startIdx = FindSortedIndex(engine, startId);
    if (startIdx < 0)
    {
        outReport = "Invalid starting vertex.";
        return false;
    }

    int tCount = engine.getTraversalCount();
    if (tCount <= 0 || engine.getTraversalAt(0) != startId)
    {
        outReport = "BFS traversal did not begin at the selected starting vertex.";
        return false;
    }

    // 1. Verify no duplicates and compute shortest hop distances independently via adjacency matrix.
    bool* seenInOrder = new bool[vCount];
    int* hopDist = new int[vCount];
    for (int i = 0; i < vCount; i++)
    {
        seenInOrder[i] = false;
        hopDist[i] = -1;
    }

    const Graph& g = engine.getGraph();
    Queue distQueue;
    hopDist[startIdx] = 0;
    distQueue.enqueue(startId);

    int reachableCount = 0;
    while (!distQueue.isEmpty())
    {
        int curr = -1;
        distQueue.dequeue(curr);
        int cIdx = FindSortedIndex(engine, curr);
        reachableCount++;

        for (int j = 0; j < vCount; j++)
        {
            int candId = engine.getVertexIdAt(j);
            if (hopDist[j] == -1 && g.getAdjacencyMatrixValue(curr, candId) == 1)
            {
                hopDist[j] = hopDist[cIdx] + 1;
                distQueue.enqueue(candId);
            }
        }
    }

    if (tCount != reachableCount)
    {
        delete[] seenInOrder;
        delete[] hopDist;
        outReport = "BFS traversal count does not match reachable vertex count.";
        return false;
    }

    int prevLayer = 0;
    for (int k = 0; k < tCount; k++)
    {
        int vid = engine.getTraversalAt(k);
        int idx = FindSortedIndex(engine, vid);
        if (idx < 0 || seenInOrder[idx])
        {
            delete[] seenInOrder;
            delete[] hopDist;
            outReport = "BFS visited an invalid or duplicate vertex.";
            return false;
        }
        seenInOrder[idx] = true;

        if (hopDist[idx] < 0)
        {
            delete[] seenInOrder;
            delete[] hopDist;
            outReport = "BFS visited an unreachable vertex.";
            return false;
        }

        if (hopDist[idx] < prevLayer)
        {
            delete[] seenInOrder;
            delete[] hopDist;
            outReport = "BFS violated level-by-level distance ordering.";
            return false;
        }
        prevLayer = hopDist[idx];

        if (k > 0)
        {
            bool hasEarlierParent = false;
            for (int p = 0; p < k; p++)
            {
                int prevId = engine.getTraversalAt(p);
                int prevIdx = FindSortedIndex(engine, prevId);
                if (hopDist[prevIdx] + 1 == hopDist[idx] && g.getAdjacencyMatrixValue(prevId, vid) == 1)
                {
                    hasEarlierParent = true;
                    break;
                }
            }
            if (!hasEarlierParent)
            {
                delete[] seenInOrder;
                delete[] hopDist;
                outReport = "BFS vertex is not connected to a previous layer vertex.";
                return false;
            }
        }
    }

    delete[] seenInOrder;
    delete[] hopDist;
    outReport = "BFS verified: level-order reachability and uniqueness confirmed.";
    return true;
}

bool Level12Validator::validateDfs(const Level12Traversal& engine, std::string& outReport)
{
    if (!engine.isConfigured() || engine.getObjective() != Level12Traversal::OBJ_DFS || !engine.isComplete())
    {
        outReport = "DFS is not yet complete.";
        return false;
    }

    int vCount = engine.getVertexCount();
    if (vCount == 0)
    {
        outReport = "Empty graph DFS verified.";
        return engine.getTraversalCount() == 0;
    }

    int startId = engine.getStartVertexId();
    int startIdx = FindSortedIndex(engine, startId);
    if (startIdx < 0)
    {
        outReport = "Invalid starting vertex.";
        return false;
    }

    int tCount = engine.getTraversalCount();
    if (tCount <= 0 || engine.getTraversalAt(0) != startId)
    {
        outReport = "DFS traversal did not begin at the selected starting vertex.";
        return false;
    }

    const Graph& g = engine.getGraph();
    bool* reachable = new bool[vCount];
    for (int i = 0; i < vCount; i++)
    {
        reachable[i] = false;
    }

    Stack reachStack;
    reachable[startIdx] = true;
    reachStack.push(startId);
    int reachableCount = 0;

    while (!reachStack.isEmpty())
    {
        int curr = -1;
        reachStack.pop(curr);
        reachableCount++;
        for (int j = 0; j < vCount; j++)
        {
            int candId = engine.getVertexIdAt(j);
            if (!reachable[j] && g.getAdjacencyMatrixValue(curr, candId) == 1)
            {
                reachable[j] = true;
                reachStack.push(candId);
            }
        }
    }

    if (tCount != reachableCount)
    {
        delete[] reachable;
        outReport = "DFS traversal count does not match reachable vertex count.";
        return false;
    }

    bool* seen = new bool[vCount];
    for (int i = 0; i < vCount; i++)
    {
        seen[i] = false;
    }

    for (int k = 0; k < tCount; k++)
    {
        int vid = engine.getTraversalAt(k);
        int idx = FindSortedIndex(engine, vid);
        if (idx < 0 || seen[idx] || !reachable[idx])
        {
            delete[] reachable;
            delete[] seen;
            outReport = "DFS visited an invalid, duplicate, or unreachable vertex.";
            return false;
        }

        if (k > 0)
        {
            // In DFS, vertex k must connect to the most recent prior vertex that still had an unvisited neighbor.
            int expectedParent = -1;
            for (int p = k - 1; p >= 0; p--)
            {
                int candParent = engine.getTraversalAt(p);
                bool hasUnvisitedNeighbor = false;
                for (int j = 0; j < vCount; j++)
                {
                    int nbId = engine.getVertexIdAt(j);
                    if (!seen[j] && g.getAdjacencyMatrixValue(candParent, nbId) == 1)
                    {
                        hasUnvisitedNeighbor = true;
                        break;
                    }
                }
                if (hasUnvisitedNeighbor)
                {
                    expectedParent = candParent;
                    break;
                }
            }

            if (expectedParent < 0 || g.getAdjacencyMatrixValue(expectedParent, vid) != 1)
            {
                delete[] reachable;
                delete[] seen;
                outReport = "DFS transition did not follow deepest active branch edge.";
                return false;
            }
        }

        seen[idx] = true;
    }

    delete[] reachable;
    delete[] seen;
    outReport = "DFS verified: depth-first tree transitions and reachability confirmed.";
    return true;
}

bool Level12Validator::validateComponents(const Level12Traversal& engine, std::string& outReport)
{
    if (!engine.isConfigured() || engine.getObjective() != Level12Traversal::OBJ_COMPONENTS || !engine.isComplete())
    {
        outReport = "Connected Components analysis is not yet complete.";
        return false;
    }

    int vCount = engine.getVertexCount();
    int compCount = engine.getComponentCount();
    if (vCount == 0)
    {
        outReport = "Empty graph components verified.";
        return compCount == 0;
    }

    if (compCount <= 0 || compCount > vCount)
    {
        outReport = "Invalid total component count.";
        return false;
    }

    // 1. Verify every vertex has a valid component ID in [1..compCount] and every component is non-empty.
    int* counts = new int[compCount + 1];
    for (int c = 0; c <= compCount; c++)
    {
        counts[c] = 0;
    }

    for (int i = 0; i < vCount; i++)
    {
        int vid = engine.getVertexIdAt(i);
        int cid = engine.getComponentOfVertex(vid);
        if (cid < 1 || cid > compCount)
        {
            delete[] counts;
            outReport = "Vertex assigned outside valid component range.";
            return false;
        }
        counts[cid]++;
    }

    for (int c = 1; c <= compCount; c++)
    {
        if (counts[c] <= 0)
        {
            delete[] counts;
            outReport = "Empty component ID detected.";
            return false;
        }
    }
    delete[] counts;

    // 2. Verify no edge crosses between two different components.
    const Graph& g = engine.getGraph();
    for (int i = 0; i < vCount; i++)
    {
        int u = engine.getVertexIdAt(i);
        int cu = engine.getComponentOfVertex(u);
        for (int j = i + 1; j < vCount; j++)
        {
            int v = engine.getVertexIdAt(j);
            int cv = engine.getComponentOfVertex(v);
            if (g.getAdjacencyMatrixValue(u, v) == 1 && cu != cv)
            {
                outReport = "Edge bridges two distinct reported components.";
                return false;
            }
        }
    }

    // 3. Verify vertices within each component are mutually reachable.
    for (int c = 1; c <= compCount; c++)
    {
        int memberTotal = engine.getComponentMemberCount(c);
        int rootId = engine.getComponentMemberAt(c, 0);
        int rootIdx = FindSortedIndex(engine, rootId);
        if (rootIdx < 0)
        {
            outReport = "Invalid component member.";
            return false;
        }

        bool* reached = new bool[vCount];
        for (int i = 0; i < vCount; i++)
        {
            reached[i] = false;
        }

        Queue q;
        reached[rootIdx] = true;
        q.enqueue(rootId);
        int reachedInComp = 0;

        while (!q.isEmpty())
        {
            int curr = -1;
            q.dequeue(curr);
            reachedInComp++;
            for (int j = 0; j < vCount; j++)
            {
                int candId = engine.getVertexIdAt(j);
                if (!reached[j] && g.getAdjacencyMatrixValue(curr, candId) == 1)
                {
                    reached[j] = true;
                    q.enqueue(candId);
                }
            }
        }

        delete[] reached;
        if (reachedInComp != memberTotal)
        {
            outReport = "Vertices within a reported component are not mutually reachable.";
            return false;
        }
    }

    outReport = "Connected Components verified: partition and reachability confirmed.";
    return true;
}

bool Level12Validator::validateCycle(const Level12Traversal& engine, std::string& outReport)
{
    if (!engine.isConfigured() || engine.getObjective() != Level12Traversal::OBJ_CYCLE || !engine.isComplete())
    {
        outReport = "Cycle Detection is not yet complete.";
        return false;
    }

    int vCount = engine.getVertexCount();
    const Graph& g = engine.getGraph();

    if (engine.hasUndirectedCycle())
    {
        int len = engine.getCycleLength();
        if (len < 4)
        {
            outReport = "Reported cycle has fewer than 3 distinct vertices.";
            return false;
        }

        if (engine.getCycleVertexAt(0) != engine.getCycleVertexAt(len - 1))
        {
            outReport = "Reported cycle does not start and end at the same vertex.";
            return false;
        }

        // Verify all intermediate vertices are distinct and every step is a valid undirected edge.
        for (int i = 0; i < len - 1; i++)
        {
            int u = engine.getCycleVertexAt(i);
            int v = engine.getCycleVertexAt(i + 1);
            if (u == v || g.getAdjacencyMatrixValue(u, v) != 1)
            {
                outReport = "Reported cycle contains a non-existent edge or self-loop.";
                return false;
            }

            for (int j = i + 1; j < len - 1; j++)
            {
                if (u == engine.getCycleVertexAt(j))
                {
                    outReport = "Reported cycle repeats intermediate vertices.";
                    return false;
                }
            }
        }

        outReport = "Cycle verified: closed simple cycle confirmed on graph edges.";
        return true;
    }

    // Independent forest theorem check: an undirected simple graph is acyclic iff E == V - C.
    if (vCount == 0)
    {
        outReport = "Acyclic verified: empty graph.";
        return true;
    }

    bool* seen = new bool[vCount];
    for (int i = 0; i < vCount; i++)
    {
        seen[i] = false;
    }

    int independentComponents = 0;
    for (int i = 0; i < vCount; i++)
    {
        if (!seen[i])
        {
            independentComponents++;
            Queue q;
            seen[i] = true;
            q.enqueue(engine.getVertexIdAt(i));
            while (!q.isEmpty())
            {
                int curr = -1;
                q.dequeue(curr);
                for (int j = 0; j < vCount; j++)
                {
                    int candId = engine.getVertexIdAt(j);
                    if (!seen[j] && g.getAdjacencyMatrixValue(curr, candId) == 1)
                    {
                        seen[j] = true;
                        q.enqueue(candId);
                    }
                }
            }
        }
    }
    delete[] seen;

    int undirectedEdges = 0;
    for (int i = 0; i < vCount; i++)
    {
        int u = engine.getVertexIdAt(i);
        for (int j = i + 1; j < vCount; j++)
        {
            int v = engine.getVertexIdAt(j);
            if (g.getAdjacencyMatrixValue(u, v) == 1)
            {
                undirectedEdges++;
            }
        }
    }

    if (undirectedEdges != vCount - independentComponents)
    {
        outReport = "Graph contains a cycle (E != V - C) that was missed.";
        return false;
    }

    outReport = "Acyclic verified: forest invariant (E = V - C) holds across all components.";
    return true;
}

bool Level12Validator::validateObjective(const Level12Traversal& engine, int objectiveId, std::string& outReport)
{
    if (objectiveId == Level12Traversal::OBJ_BFS)
    {
        return validateBfs(engine, outReport);
    }
    if (objectiveId == Level12Traversal::OBJ_DFS)
    {
        return validateDfs(engine, outReport);
    }
    if (objectiveId == Level12Traversal::OBJ_COMPONENTS)
    {
        return validateComponents(engine, outReport);
    }
    if (objectiveId == Level12Traversal::OBJ_CYCLE)
    {
        return validateCycle(engine, outReport);
    }
    outReport = "Unknown objective.";
    return false;
}