#include "Level3.2.h"
#include "Graph.h"
#include "UnionFind.h"
#include "Act3Rules.h"

using namespace std;

Level3_2::Level3_2()
{
    graph = new Graph();

    active = false;
    verified = false;
    phase = PHASE_SELECT_EDGE;
    startId = -1;
    stepNum = 0;
    visitedCount = 0;
    mstWeight = 0;
    mistakeCount = 0;
    acceptedCount = 0;
    replayCount = 0;
    lastAcceptedEdgeId = -1;

    visited = nullptr;
    parentNode = nullptr;
    keyVal = nullptr;
    edgeInMst = nullptr;
    acceptedList = nullptr;
    stateSize = 0;
    edgeStateSize = 0;

    refOptimalWeight = 0;
    targetEdgeCount = 0;

    qaIndex = 0;
    qaClaimTrue[0] = qaClaimTrue[1] = true;
    qaClaimValue[0] = qaClaimValue[1] = 0;

    lastWasMistake = false;
    note = "Mission not started.";
    verifyNote = "";
}

Level3_2::Level3_2(const Graph& srcGraph)
{
    graph = new Graph(srcGraph);

    active = false;
    verified = false;
    phase = PHASE_SELECT_EDGE;
    startId = -1;
    stepNum = 0;
    visitedCount = 0;
    mstWeight = 0;
    mistakeCount = 0;
    acceptedCount = 0;
    replayCount = 0;
    lastAcceptedEdgeId = -1;

    visited = nullptr;
    parentNode = nullptr;
    keyVal = nullptr;
    edgeInMst = nullptr;
    acceptedList = nullptr;
    stateSize = 0;
    edgeStateSize = 0;

    refOptimalWeight = 0;
    targetEdgeCount = 0;

    qaIndex = 0;
    qaClaimTrue[0] = qaClaimTrue[1] = true;
    qaClaimValue[0] = qaClaimValue[1] = 0;

    lastWasMistake = false;
    verifyNote = "";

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

Level3_2::~Level3_2()
{
    delete graph;
    graph = nullptr;
    freeState();
}

void Level3_2::freeState()
{
    delete[] visited;
    delete[] parentNode;
    delete[] keyVal;
    delete[] edgeInMst;
    delete[] acceptedList;

    visited = nullptr;
    parentNode = nullptr;
    keyVal = nullptr;
    edgeInMst = nullptr;
    acceptedList = nullptr;
    stateSize = 0;
    edgeStateSize = 0;
}

bool Level3_2::checkUndirected(const Graph& target, string& err) const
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
            err = "Prim requires an undirected graph.";
            return false;
        }
    }

    return true;
}

// Reference Prim: scan-based, independent of the live heap and visited state.
bool Level3_2::computeReferencePrim(int& outWeight) const
{
    outWeight = 0;
    if (graph == nullptr)
    {
        return false;
    }

    int vCount = graph->getVertexCount();
    int eCount = graph->getEdgeListSize();
    if (vCount <= 0)
    {
        return false;
    }

    bool* seen = new bool[vCount];
    for (int i = 0; i < vCount; i++)
    {
        seen[i] = false;
    }
    seen[0] = true;

    bool ok = true;
    for (int round = 1; round < vCount && ok; round++)
    {
        int bestWeight = 0;
        int bestNew = -1;
        for (int i = 0; i < eCount; i++)
        {
            Edge e;
            if (!graph->getEdgeAtIndex(i, e))
            {
                continue;
            }
            int a = graph->findVertexIndex(e.getFrom());
            int b = graph->findVertexIndex(e.getTo());
            if (a == -1 || b == -1 || seen[a] == seen[b])
            {
                continue;
            }
            if (bestNew == -1 || e.getWeight() < bestWeight)
            {
                bestWeight = e.getWeight();
                bestNew = seen[a] ? b : a;
            }
        }

        if (bestNew == -1)
        {
            ok = false;
        }
        else
        {
            seen[bestNew] = true;
            outWeight += bestWeight;
        }
    }

    delete[] seen;
    return ok;
}

bool Level3_2::computeReferenceKruskal(int& outWeight, int& outAccepted) const
{
    outWeight = 0;
    outAccepted = 0;
    if (graph == nullptr)
    {
        return false;
    }

    int vCount = graph->getVertexCount();
    int eCount = graph->getEdgeListSize();
    if (vCount <= 0)
    {
        return false;
    }

    Edge* refEdges = (eCount > 0) ? new Edge[eCount] : nullptr;
    for (int i = 0; i < eCount; i++)
    {
        graph->getEdgeAtIndex(i, refEdges[i]);
    }

    for (int i = 1; i < eCount; i++)
    {
        Edge key = refEdges[i];
        int j = i - 1;
        while (j >= 0 &&
            (refEdges[j].getWeight() > key.getWeight() ||
                (refEdges[j].getWeight() == key.getWeight() && refEdges[j].getId() > key.getId())))
        {
            refEdges[j + 1] = refEdges[j];
            j--;
        }
        refEdges[j + 1] = key;
    }

    UnionFind refUf(vCount);
    for (int i = 0; i < eCount; i++)
    {
        int uIdx = graph->findVertexIndex(refEdges[i].getFrom());
        int vIdx = graph->findVertexIndex(refEdges[i].getTo());
        if (uIdx != -1 && vIdx != -1 && refUf.unite(uIdx, vIdx))
        {
            outWeight += refEdges[i].getWeight();
            outAccepted++;
        }
    }

    delete[] refEdges;
    return true;
}

void Level3_2::resetAlgo()
{
    freeState();
    pq.clear();

    int vCount = (graph != nullptr) ? graph->getVertexCount() : 0;
    int eCount = (graph != nullptr) ? graph->getEdgeListSize() : 0;

    stateSize = vCount;
    edgeStateSize = eCount;

    if (stateSize > 0)
    {
        visited = new bool[stateSize];
        parentNode = new int[stateSize];
        keyVal = new int[stateSize];
        acceptedList = new Edge[stateSize];
        for (int i = 0; i < stateSize; i++)
        {
            visited[i] = false;
            parentNode[i] = -1;
            keyVal[i] = INF_KEY;
        }
    }

    if (edgeStateSize > 0)
    {
        edgeInMst = new bool[edgeStateSize];
        for (int i = 0; i < edgeStateSize; i++)
        {
            edgeInMst[i] = false;
        }
    }

    verified = false;
    phase = PHASE_SELECT_EDGE;
    stepNum = 0;
    visitedCount = 0;
    mstWeight = 0;
    mistakeCount = 0;
    acceptedCount = 0;
    lastAcceptedEdgeId = -1;
    qaIndex = 0;
    lastWasMistake = false;
    verifyNote = "";
    targetEdgeCount = (vCount > 0) ? vCount - 1 : 0;
}

bool Level3_2::isCrossingIndex(int edgeIdx) const
{
    if (graph == nullptr || visited == nullptr || edgeIdx < 0 || edgeIdx >= edgeStateSize)
    {
        return false;
    }

    Edge e;
    if (!graph->getEdgeAtIndex(edgeIdx, e))
    {
        return false;
    }

    int a = graph->findVertexIndex(e.getFrom());
    int b = graph->findVertexIndex(e.getTo());
    if (a == -1 || b == -1)
    {
        return false;
    }

    return visited[a] != visited[b];
}

// Rebuilds the crossing-edge MinHeap and the key[] of every unvisited vertex.
void Level3_2::rebuildFrontier()
{
    pq.clear();

    for (int i = 0; i < stateSize; i++)
    {
        if (!visited[i])
        {
            keyVal[i] = INF_KEY;
        }
    }

    for (int i = 0; i < edgeStateSize; i++)
    {
        if (!isCrossingIndex(i))
        {
            continue;
        }

        Edge e;
        graph->getEdgeAtIndex(i, e);
        pq.insert(i, e.getWeight());

        int a = graph->findVertexIndex(e.getFrom());
        int b = graph->findVertexIndex(e.getTo());
        int outside = visited[a] ? b : a;
        if (e.getWeight() < keyVal[outside])
        {
            keyVal[outside] = e.getWeight();
        }
    }
}

int Level3_2::minCrossingWeightValue() const
{
    int minW = INF_KEY;
    for (int i = 0; i < edgeStateSize; i++)
    {
        if (!isCrossingIndex(i))
        {
            continue;
        }
        Edge e;
        graph->getEdgeAtIndex(i, e);
        if (e.getWeight() < minW)
        {
            minW = e.getWeight();
        }
    }
    return minW;
}

int Level3_2::indexOfEdgeId(int edgeId) const
{
    if (graph == nullptr)
    {
        return -1;
    }

    int eCount = graph->getEdgeListSize();
    for (int i = 0; i < eCount; i++)
    {
        Edge e;
        if (graph->getEdgeAtIndex(i, e) && e.getId() == edgeId)
        {
            return i;
        }
    }
    return -1;
}

void Level3_2::applyMistake(const string& message)
{
    mistakeCount++;
    lastWasMistake = true;
    note = message;

    if (Act3Rules::isFailed(mistakeCount, Act3Rules::heatFor(mistakeCount)))
    {
        phase = PHASE_FAILED;
        note = message + " Mission failed: " + string(Act3Rules::failReason(mistakeCount, Act3Rules::heatFor(mistakeCount))) + ".";
    }
}

void Level3_2::prepareQuestions()
{
    int vCount = graph->getVertexCount();
    int eCount = graph->getEdgeListSize();

    qaClaimTrue[0] = (((vCount + eCount + replayCount) % 2) == 1);
    qaClaimValue[0] = qaClaimTrue[0] ? (vCount - 1) : vCount;

    qaClaimTrue[1] = ((((vCount * 2) + eCount + replayCount) % 3) != 0);
    int delta = 1 + ((vCount + replayCount) % 3);
    qaClaimValue[1] = qaClaimTrue[1] ? mstWeight : (mstWeight + delta);
}

bool Level3_2::load(const Graph& srcGraph)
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
    resetAlgo();
    note = "Graph loaded.";
    return true;
}

bool Level3_2::start(int startVertex)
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

    if (graph->getVertexCount() < 2)
    {
        note = "Prim mission needs at least two vertices.";
        return false;
    }

    if (!graph->containsVertex(startVertex))
    {
        note = "Starting vertex does not exist.";
        return false;
    }

    resetAlgo();

    if (!computeReferencePrim(refOptimalWeight))
    {
        active = false;
        note = "Graph is not connected: no spanning tree exists.";
        return false;
    }

    startId = startVertex;
    int startIdx = graph->findVertexIndex(startId);
    visited[startIdx] = true;
    parentNode[startIdx] = -1;
    keyVal[startIdx] = 0;
    visitedCount = 1;

    rebuildFrontier();

    active = true;
    note = "Start vertex v" + to_string(startId) + " is VISITED. Click the cheapest crossing edge.";
    return true;
}

void Level3_2::reset()
{
    replayCount++;
    if (graph != nullptr && graph->getVertexCount() >= 2)
    {
        int firstId = graph->getVertexIdAtIndex(0);
        start(firstId);
    }
    else
    {
        active = false;
        resetAlgo();
        note = "Mission reset.";
    }
}

int Level3_2::clickEdge(int edgeId)
{
    if (!active || phase != PHASE_SELECT_EDGE)
    {
        return CLICK_IGNORED;
    }

    int edgeIdx = indexOfEdgeId(edgeId);
    if (edgeIdx == -1)
    {
        return CLICK_IGNORED;
    }

    Edge chosen;
    graph->getEdgeAtIndex(edgeIdx, chosen);

    int a = graph->findVertexIndex(chosen.getFrom());
    int b = graph->findVertexIndex(chosen.getTo());
    if (a == -1 || b == -1)
    {
        return CLICK_IGNORED;
    }

    lastWasMistake = false;

    if (!visited[a] && !visited[b])
    {
        applyMistake("Not a crossing edge -- must connect a VISITED node to an UNVISITED node.");
        return CLICK_MISTAKE;
    }

    if (visited[a] && visited[b])
    {
        applyMistake("Cycle risk -- both endpoints are already in the MST.");
        return CLICK_MISTAKE;
    }

    if (chosen.getWeight() > minCrossingWeightValue())
    {
        applyMistake("Suboptimal crossing edge -- a cheaper frontier edge exists.");
        return CLICK_MISTAKE;
    }

    int treeIdx = visited[a] ? a : b;
    int newIdx = visited[a] ? b : a;

    visited[newIdx] = true;
    parentNode[newIdx] = graph->getVertexIdAtIndex(treeIdx);
    keyVal[newIdx] = chosen.getWeight();
    visitedCount++;

    edgeInMst[edgeIdx] = true;
    acceptedList[acceptedCount] = chosen;
    acceptedCount++;
    mstWeight += chosen.getWeight();
    lastAcceptedEdgeId = chosen.getId();
    stepNum++;

    rebuildFrontier();

    if (visitedCount >= stateSize && acceptedCount == targetEdgeCount)
    {
        pq.clear();
        phase = PHASE_VERIFY_QA;
        qaIndex = 0;
        prepareQuestions();
        note = "All districts powered. Answer the verification questions.";
    }
    else
    {
        note = "Accepted e" + to_string(chosen.getId()) + ": v" +
            to_string(graph->getVertexIdAtIndex(newIdx)) + " is now VISITED.";
    }

    return CLICK_ACCEPTED;
}

bool Level3_2::answerQuestion(bool yes)
{
    if (!active || phase != PHASE_VERIFY_QA || qaIndex < 0 || qaIndex > 1)
    {
        return false;
    }

    bool correct = (yes == qaClaimTrue[qaIndex]);
    if (!correct)
    {
        applyMistake("Wrong answer: recheck the accepted [MST] edges and try again.");
        return false;
    }

    lastWasMistake = false;
    stepNum++;
    qaIndex++;

    if (qaIndex >= 2)
    {
        string err;
        verified = verify(err);
        verifyNote = err;
        if (verified)
        {
            phase = PHASE_COMPLETE;
            note = "Level complete: " + err;
        }
        else
        {
            phase = PHASE_FAILED;
            note = "Verification failed: " + err;
        }
    }
    else
    {
        note = "Correct. Answer verification question 2.";
    }

    return true;
}

int Level3_2::currentPhase() const { return phase; }
bool Level3_2::started() const { return active; }
bool Level3_2::done() const { return phase == PHASE_COMPLETE; }
bool Level3_2::isVerified() const { return verified; }
bool Level3_2::isFailed() const { return phase == PHASE_FAILED; }

bool Level3_2::isPassed() const
{
    return Act3Rules::isPassed(phase == PHASE_COMPLETE, verified, mistakeCount, Act3Rules::heatFor(mistakeCount));
}

string Level3_2::failReason() const
{
    return string(Act3Rules::failReason(mistakeCount, Act3Rules::heatFor(mistakeCount)));
}

int Level3_2::mistakes() const { return mistakeCount; }
int Level3_2::heat() const { return Act3Rules::heatFor(mistakeCount); }
int Level3_2::stars() const { return Act3Rules::starsFor(isPassed(), mistakeCount); }
int Level3_2::steps() const { return stepNum; }
int Level3_2::totalWeight() const { return mstWeight; }
int Level3_2::targetEdges() const { return targetEdgeCount; }
int Level3_2::acceptedLen() const { return acceptedCount; }
int Level3_2::visitedLen() const { return visitedCount; }
int Level3_2::referenceWeight() const { return refOptimalWeight; }
int Level3_2::startVertexId() const { return startId; }
int Level3_2::lastAcceptedEdge() const { return lastAcceptedEdgeId; }

bool Level3_2::nodeVisited(int vId) const
{
    if (graph == nullptr || visited == nullptr)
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

bool Level3_2::parentOf(int vId, int& outParent) const
{
    if (graph == nullptr || parentNode == nullptr)
    {
        return false;
    }

    int idx = graph->findVertexIndex(vId);
    if (idx == -1 || idx >= stateSize)
    {
        return false;
    }
    outParent = parentNode[idx];
    return true;
}

bool Level3_2::keyOf(int vId, int& outKey) const
{
    if (graph == nullptr || keyVal == nullptr)
    {
        return false;
    }

    int idx = graph->findVertexIndex(vId);
    if (idx == -1 || idx >= stateSize)
    {
        return false;
    }
    outKey = keyVal[idx];
    return true;
}

int Level3_2::edgeState(int edgeId) const
{
    int idx = indexOfEdgeId(edgeId);
    if (idx == -1 || edgeInMst == nullptr)
    {
        return EDGE_UNPROCESSED;
    }
    return edgeInMst[idx] ? EDGE_ACCEPTED_MST : EDGE_UNPROCESSED;
}

bool Level3_2::isCrossingEdge(int edgeId) const
{
    if (!active || phase != PHASE_SELECT_EDGE)
    {
        return false;
    }
    return isCrossingIndex(indexOfEdgeId(edgeId));
}

bool Level3_2::acceptedAt(int idx, Edge& outEdge) const
{
    if (idx < 0 || idx >= acceptedCount || acceptedList == nullptr)
    {
        return false;
    }
    outEdge = acceptedList[idx];
    return true;
}

int Level3_2::heapCount() const
{
    return pq.getSize();
}

bool Level3_2::heapAt(int idx, Edge& outEdge) const
{
    int edgeIdx = -1;
    int priority = 0;
    if (!pq.nodeAt(idx, edgeIdx, priority))
    {
        return false;
    }
    return graph->getEdgeAtIndex(edgeIdx, outEdge);
}

int Level3_2::hintEdges(int* outIds, int cap) const
{
    if (outIds == nullptr || cap <= 0 || !active || phase != PHASE_SELECT_EDGE)
    {
        return 0;
    }

    int minW = minCrossingWeightValue();
    if (minW >= INF_KEY)
    {
        return 0;
    }

    int count = 0;
    for (int i = 0; i < edgeStateSize && count < cap; i++)
    {
        if (!isCrossingIndex(i))
        {
            continue;
        }
        Edge e;
        graph->getEdgeAtIndex(i, e);
        if (e.getWeight() == minW)
        {
            outIds[count++] = e.getId();
        }
    }
    return count;
}

string Level3_2::hintText() const
{
    if (phase == PHASE_SELECT_EDGE)
    {
        int minW = minCrossingWeightValue();
        if (minW >= INF_KEY)
        {
            return "Hint: no crossing edges remain.";
        }
        return "Hint: the cheapest crossing weight is " + to_string(minW) +
            ". Highlighted edges are valid picks - click one yourself.";
    }
    if (phase == PHASE_VERIFY_QA)
    {
        return "Hint: count the [MST] edges on the graph and add up their weights.";
    }
    return "Hint: nothing left to do here.";
}

int Level3_2::questionNumber() const
{
    if (phase != PHASE_VERIFY_QA)
    {
        return 0;
    }
    return qaIndex + 1;
}

string Level3_2::questionText() const
{
    if (phase != PHASE_VERIFY_QA)
    {
        return "";
    }
    if (qaIndex == 0)
    {
        return "All " + to_string(stateSize) + " districts are powered by " + to_string(qaClaimValue[0]) +
            " acyclic edges. Is this correct?";
    }
    return "The total power-grid MST weight equals " + to_string(qaClaimValue[1]) + ". Is this correct?";
}

string Level3_2::status() const { return note; }
bool Level3_2::lastActionWasMistake() const { return lastWasMistake; }

// Independent verifier: rebuilds from the accepted edge list with a fresh
// Union-Find and compares with reference Prim and reference Kruskal weights.
bool Level3_2::verify(string& err) const
{
    err = "";

    if (!active || graph == nullptr)
    {
        err = "Mission has not been started.";
        return false;
    }

    int vCount = graph->getVertexCount();
    if (visitedCount != vCount || acceptedCount != vCount - 1)
    {
        err = "Not all vertices were reached by V - 1 edges.";
        return false;
    }

    UnionFind checkUf(vCount);
    int checkComps = vCount;
    int sum = 0;

    for (int i = 0; i < acceptedCount; i++)
    {
        const Edge& e = acceptedList[i];
        if (!graph->containsEdge(e.getId()) || e.isDirected())
        {
            err = "Accepted edge is invalid or directed.";
            return false;
        }

        int uIdx = graph->findVertexIndex(e.getFrom());
        int vIdx = graph->findVertexIndex(e.getTo());
        if (uIdx == -1 || vIdx == -1)
        {
            err = "Accepted edge has invalid endpoints.";
            return false;
        }

        if (!checkUf.unite(uIdx, vIdx))
        {
            err = "Accepted edges contain a cycle.";
            return false;
        }

        checkComps--;
        sum += e.getWeight();
    }

    if (checkComps != 1)
    {
        err = "Accepted edges do not connect all vertices.";
        return false;
    }

    int primWeight = 0;
    int kruskalWeight = 0;
    int kruskalAccepted = 0;
    if (!computeReferencePrim(primWeight) ||
        !computeReferenceKruskal(kruskalWeight, kruskalAccepted) ||
        kruskalAccepted != vCount - 1)
    {
        err = "Reference spanning tree could not be computed.";
        return false;
    }

    if (sum != mstWeight || mstWeight != primWeight || primWeight != kruskalWeight || primWeight != refOptimalWeight)
    {
        err = "Total weight is not the minimum spanning tree weight.";
        return false;
    }

    err = "Prim Minimum Spanning Tree verified.";
    return true;
}

const Graph& Level3_2::getGraph() const
{
    return *graph;
}
