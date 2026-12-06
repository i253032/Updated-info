#include "Level3.1.h"
#include "Graph.h"
#include "Act3Rules.h"

using namespace std;

Level3_1::Level3_1()
{
    graph = new Graph();

    active = false;
    verified = false;
    phase = PHASE_SELECT_EDGE;
    stepNum = 0;
    compCount = 0;
    mstWeight = 0;
    mistakeCount = 0;
    acceptedCount = 0;
    replayCount = 0;

    sortedEdges = nullptr;
    edgeStates = nullptr;
    sortedCount = 0;
    candidateIdx = -1;

    refOptimalWeight = 0;
    targetEdgeCount = 0;

    qaIndex = 0;
    qaClaimTrue[0] = qaClaimTrue[1] = true;
    qaClaimValue[0] = qaClaimValue[1] = 0;

    lastWasMistake = false;
    note = "Mission not started.";
    verifyNote = "";
}

Level3_1::Level3_1(const Graph& srcGraph)
{
    graph = new Graph(srcGraph);

    active = false;
    verified = false;
    phase = PHASE_SELECT_EDGE;
    stepNum = 0;
    compCount = 0;
    mstWeight = 0;
    mistakeCount = 0;
    acceptedCount = 0;
    replayCount = 0;

    sortedEdges = nullptr;
    edgeStates = nullptr;
    sortedCount = 0;
    candidateIdx = -1;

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

Level3_1::~Level3_1()
{
    delete graph;
    graph = nullptr;
    freeArrays();
}

void Level3_1::freeArrays()
{
    delete[] sortedEdges;
    delete[] edgeStates;
    sortedEdges = nullptr;
    edgeStates = nullptr;
    sortedCount = 0;
}

// Stable insertion sort: nondecreasing weight, ties broken by edge id.
void Level3_1::sortEdgesStable(Edge* arr, int count) const
{
    for (int i = 1; i < count; i++)
    {
        Edge key = arr[i];
        int j = i - 1;
        while (j >= 0 &&
            (arr[j].getWeight() > key.getWeight() ||
                (arr[j].getWeight() == key.getWeight() && arr[j].getId() > key.getId())))
        {
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = key;
    }
}

bool Level3_1::checkUndirected(const Graph& target, string& err) const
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
            err = "Kruskal requires an undirected graph.";
            return false;
        }
    }

    return true;
}

// Independent reference Kruskal over a fresh copy of the edge list.
bool Level3_1::computeReference(int& outWeight, int& outAccepted) const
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
    sortEdgesStable(refEdges, eCount);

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

void Level3_1::resetAlgo()
{
    freeArrays();

    int vCount = (graph != nullptr) ? graph->getVertexCount() : 0;
    int eCount = (graph != nullptr) ? graph->getEdgeListSize() : 0;

    verified = false;
    phase = PHASE_SELECT_EDGE;
    stepNum = 0;
    mstWeight = 0;
    mistakeCount = 0;
    acceptedCount = 0;
    candidateIdx = -1;
    qaIndex = 0;
    lastWasMistake = false;
    verifyNote = "";
    compCount = vCount;
    targetEdgeCount = (vCount > 0) ? vCount - 1 : 0;

    uf.clear();
    if (vCount > 0)
    {
        uf.initialize(vCount);
    }

    if (eCount > 0)
    {
        sortedCount = eCount;
        sortedEdges = new Edge[sortedCount];
        edgeStates = new int[sortedCount];
        for (int i = 0; i < sortedCount; i++)
        {
            graph->getEdgeAtIndex(i, sortedEdges[i]);
            edgeStates[i] = EDGE_UNPROCESSED;
        }
        sortEdgesStable(sortedEdges, sortedCount);
    }
}

bool Level3_1::load(const Graph& srcGraph)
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

bool Level3_1::start()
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
        note = "Kruskal mission needs at least two vertices.";
        return false;
    }

    resetAlgo();

    int refAccepted = 0;
    if (!computeReference(refOptimalWeight, refAccepted) || refAccepted != targetEdgeCount)
    {
        active = false;
        note = "Graph is not connected: no spanning tree exists.";
        return false;
    }

    active = true;
    note = "Select the cheapest unprocessed edge on the graph.";
    return true;
}

void Level3_1::reset()
{
    replayCount++;
    if (graph != nullptr && graph->getVertexCount() >= 2)
    {
        start();
    }
    else
    {
        active = false;
        resetAlgo();
        note = "Mission reset.";
    }
}

int Level3_1::indexOfEdgeId(int edgeId) const
{
    for (int i = 0; i < sortedCount; i++)
    {
        if (sortedEdges[i].getId() == edgeId)
        {
            return i;
        }
    }
    return -1;
}

int Level3_1::minUnprocessedIndex() const
{
    for (int i = 0; i < sortedCount; i++)
    {
        if (edgeStates[i] == EDGE_UNPROCESSED)
        {
            return i;
        }
    }
    return -1;
}

void Level3_1::applyMistake(const string& message)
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

void Level3_1::prepareQuestions()
{
    int vCount = graph->getVertexCount();
    int eCount = graph->getEdgeListSize();

    qaClaimTrue[0] = (((vCount + eCount + replayCount) % 2) == 0);
    qaClaimValue[0] = qaClaimTrue[0] ? (vCount - 1) : vCount;

    qaClaimTrue[1] = ((((vCount * 3) + eCount + replayCount) % 3) != 0);
    int delta = 1 + ((vCount + replayCount) % 3);
    qaClaimValue[1] = qaClaimTrue[1] ? mstWeight : (mstWeight + delta);
}

int Level3_1::clickEdge(int edgeId)
{
    if (!active || (phase != PHASE_SELECT_EDGE && phase != PHASE_DECIDE))
    {
        return CLICK_IGNORED;
    }

    int idx = indexOfEdgeId(edgeId);
    if (idx == -1)
    {
        return CLICK_IGNORED;
    }

    lastWasMistake = false;

    if (phase == PHASE_DECIDE)
    {
        if (idx == candidateIdx)
        {
            note = "Edge e" + to_string(edgeId) + " is the active candidate: choose ACCEPT or REJECT.";
        }
        else
        {
            note = "Finish the current decision first: choose ACCEPT or REJECT.";
        }
        return CLICK_NOTICE;
    }

    if (edgeStates[idx] == EDGE_ACCEPTED_MST || edgeStates[idx] == EDGE_REJECTED_CYCLE)
    {
        note = "Edge e" + to_string(edgeId) + " is already processed. Pick an unprocessed edge.";
        return CLICK_NOTICE;
    }

    int minIdx = minUnprocessedIndex();
    if (minIdx == -1)
    {
        return CLICK_IGNORED;
    }

    if (sortedEdges[idx].getWeight() > sortedEdges[minIdx].getWeight())
    {
        applyMistake("Not the minimum: a cheaper unprocessed edge remains.");
        return CLICK_MISTAKE;
    }

    edgeStates[idx] = EDGE_CANDIDATE;
    candidateIdx = idx;
    phase = PHASE_DECIDE;
    note = "Edge e" + to_string(edgeId) + " selected. Compare find(u) and find(v), then ACCEPT or REJECT.";
    return CLICK_SELECTED;
}

bool Level3_1::decide(bool acceptChoice)
{
    if (!active || phase != PHASE_DECIDE || candidateIdx < 0 || candidateIdx >= sortedCount)
    {
        return false;
    }

    const Edge& cand = sortedEdges[candidateIdx];
    int uIdx = graph->findVertexIndex(cand.getFrom());
    int vIdx = graph->findVertexIndex(cand.getTo());
    if (uIdx == -1 || vIdx == -1)
    {
        note = "Invalid edge endpoint.";
        return false;
    }

    bool sameSet = uf.connected(uIdx, vIdx);
    bool correct = (acceptChoice && !sameSet) || (!acceptChoice && sameSet);

    if (!correct)
    {
        if (acceptChoice)
        {
            applyMistake("Wrong: find(u) == find(v), accepting would form a cycle.");
        }
        else
        {
            applyMistake("Wrong: find(u) != find(v), rejecting discards a valid MST edge.");
        }
        return false;
    }

    lastWasMistake = false;

    if (acceptChoice)
    {
        uf.unite(uIdx, vIdx);
        edgeStates[candidateIdx] = EDGE_ACCEPTED_MST;
        mstWeight += cand.getWeight();
        compCount--;
        acceptedCount++;
        note = "Accepted e" + to_string(cand.getId()) + ": sets merged.";
    }
    else
    {
        edgeStates[candidateIdx] = EDGE_REJECTED_CYCLE;
        note = "Rejected e" + to_string(cand.getId()) + ": it would close a cycle.";
    }

    candidateIdx = -1;
    stepNum++;

    if (compCount == 1 && acceptedCount == targetEdgeCount)
    {
        phase = PHASE_VERIFY_QA;
        qaIndex = 0;
        prepareQuestions();
        note = "Spanning tree built. Answer the verification questions.";
    }
    else
    {
        phase = PHASE_SELECT_EDGE;
    }

    return true;
}

bool Level3_1::answerQuestion(bool yes)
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

int Level3_1::currentPhase() const { return phase; }
bool Level3_1::started() const { return active; }
bool Level3_1::done() const { return phase == PHASE_COMPLETE; }
bool Level3_1::isVerified() const { return verified; }
bool Level3_1::isFailed() const { return phase == PHASE_FAILED; }

bool Level3_1::isPassed() const
{
    return Act3Rules::isPassed(phase == PHASE_COMPLETE, verified, mistakeCount, Act3Rules::heatFor(mistakeCount));
}

string Level3_1::failReason() const
{
    return string(Act3Rules::failReason(mistakeCount, Act3Rules::heatFor(mistakeCount)));
}

int Level3_1::mistakes() const { return mistakeCount; }
int Level3_1::heat() const { return Act3Rules::heatFor(mistakeCount); }
int Level3_1::stars() const { return Act3Rules::starsFor(isPassed(), mistakeCount); }
int Level3_1::steps() const { return stepNum; }
int Level3_1::components() const { return compCount; }
int Level3_1::totalWeight() const { return mstWeight; }
int Level3_1::targetEdges() const { return targetEdgeCount; }
int Level3_1::acceptedLen() const { return acceptedCount; }
int Level3_1::referenceWeight() const { return refOptimalWeight; }
int Level3_1::sortedLen() const { return sortedCount; }

bool Level3_1::sortedAt(int idx, Edge& outEdge) const
{
    if (idx < 0 || idx >= sortedCount)
    {
        return false;
    }
    outEdge = sortedEdges[idx];
    return true;
}

int Level3_1::stateAtSorted(int idx) const
{
    if (idx < 0 || idx >= sortedCount)
    {
        return EDGE_UNPROCESSED;
    }
    return edgeStates[idx];
}

int Level3_1::edgeState(int edgeId) const
{
    int idx = indexOfEdgeId(edgeId);
    if (idx == -1)
    {
        return EDGE_UNPROCESSED;
    }
    return edgeStates[idx];
}

bool Level3_1::candidateEdge(Edge& outEdge) const
{
    if (phase != PHASE_DECIDE || candidateIdx < 0 || candidateIdx >= sortedCount)
    {
        return false;
    }
    outEdge = sortedEdges[candidateIdx];
    return true;
}

int Level3_1::firstUnprocessedIndex() const
{
    int idx = minUnprocessedIndex();
    return (idx == -1) ? sortedCount : idx;
}

void Level3_1::snapshotComponents(int* labelByIndex, int* rootIdByIndex, int cap) const
{
    if (labelByIndex == nullptr || rootIdByIndex == nullptr || graph == nullptr)
    {
        return;
    }

    int vCount = graph->getVertexCount();
    if (vCount > cap)
    {
        vCount = cap;
    }

    UnionFind copy = uf;
    int roots[MAX_COMPONENT_SLOTS];
    if (vCount > MAX_COMPONENT_SLOTS)
    {
        vCount = MAX_COMPONENT_SLOTS;
    }

    for (int i = 0; i < vCount; i++)
    {
        roots[i] = copy.find(i);
    }

    int nextLabel = 1;
    for (int i = 0; i < vCount; i++)
    {
        int label = 0;
        for (int j = 0; j < i; j++)
        {
            if (roots[j] == roots[i])
            {
                label = labelByIndex[j];
                break;
            }
        }
        if (label == 0)
        {
            label = nextLabel++;
        }
        labelByIndex[i] = label;
        rootIdByIndex[i] = graph->getVertexIdAtIndex(roots[i]);
    }
}

bool Level3_1::findRoots(int uId, int vId, int& outRootU, int& outRootV) const
{
    if (graph == nullptr)
    {
        return false;
    }

    int uIdx = graph->findVertexIndex(uId);
    int vIdx = graph->findVertexIndex(vId);
    if (uIdx == -1 || vIdx == -1)
    {
        return false;
    }

    UnionFind copy = uf;
    int ru = copy.find(uIdx);
    int rv = copy.find(vIdx);
    outRootU = graph->getVertexIdAtIndex(ru);
    outRootV = graph->getVertexIdAtIndex(rv);
    return true;
}

int Level3_1::hintEdges(int* outIds, int cap) const
{
    if (outIds == nullptr || cap <= 0 || !active || phase != PHASE_SELECT_EDGE)
    {
        return 0;
    }

    int minIdx = minUnprocessedIndex();
    if (minIdx == -1)
    {
        return 0;
    }

    int minW = sortedEdges[minIdx].getWeight();
    int count = 0;
    for (int i = minIdx; i < sortedCount && count < cap; i++)
    {
        if (edgeStates[i] == EDGE_UNPROCESSED && sortedEdges[i].getWeight() == minW)
        {
            outIds[count++] = sortedEdges[i].getId();
        }
    }
    return count;
}

string Level3_1::hintText() const
{
    if (phase == PHASE_SELECT_EDGE)
    {
        int minIdx = minUnprocessedIndex();
        if (minIdx == -1)
        {
            return "Hint: no unprocessed edges remain.";
        }
        return "Hint: the cheapest remaining weight is " + to_string(sortedEdges[minIdx].getWeight()) +
            ". Highlighted edges are valid picks - click one yourself.";
    }
    if (phase == PHASE_DECIDE)
    {
        return "Hint: same find() root means a cycle (REJECT); different roots means ACCEPT.";
    }
    if (phase == PHASE_VERIFY_QA)
    {
        return "Hint: count the [MST] edges on the graph and add up their weights.";
    }
    return "Hint: nothing left to do here.";
}

int Level3_1::questionNumber() const
{
    if (phase != PHASE_VERIFY_QA)
    {
        return 0;
    }
    return qaIndex + 1;
}

string Level3_1::questionText() const
{
    if (phase != PHASE_VERIFY_QA)
    {
        return "";
    }
    if (qaIndex == 0)
    {
        return "The finished tree has " + to_string(qaClaimValue[0]) + " edges and contains no cycle. Is this correct?";
    }
    return "The minimum spanning tree total weight equals " + to_string(qaClaimValue[1]) + ". Is this correct?";
}

string Level3_1::status() const { return note; }
bool Level3_1::lastActionWasMistake() const { return lastWasMistake; }

// Independent verifier: rebuilds everything from the accepted edge set and a
// fresh reference Kruskal run. It does not trust the live Union-Find state.
bool Level3_1::verify(string& err) const
{
    err = "";

    if (!active || graph == nullptr)
    {
        err = "Mission has not been started.";
        return false;
    }

    int vCount = graph->getVertexCount();
    if (acceptedCount != vCount - 1)
    {
        err = "Accepted edge count is not V - 1.";
        return false;
    }

    UnionFind checkUf(vCount);
    int checkComps = vCount;
    int sum = 0;
    int seen = 0;

    for (int i = 0; i < sortedCount; i++)
    {
        if (edgeStates[i] != EDGE_ACCEPTED_MST)
        {
            continue;
        }

        const Edge& e = sortedEdges[i];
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
        seen++;
    }

    if (seen != vCount - 1 || checkComps != 1)
    {
        err = "Accepted edges do not connect all vertices.";
        return false;
    }

    int refWeight = 0;
    int refAccepted = 0;
    if (!computeReference(refWeight, refAccepted) || refAccepted != vCount - 1)
    {
        err = "Reference spanning tree could not be computed.";
        return false;
    }

    if (sum != mstWeight || mstWeight != refWeight || refWeight != refOptimalWeight)
    {
        err = "Total weight is not the minimum spanning tree weight.";
        return false;
    }

    err = "Minimum Spanning Tree verified.";
    return true;
}

const Graph& Level3_1::getGraph() const
{
    return *graph;
}
