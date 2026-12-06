#pragma once

#include "Edge.h"
#include "MinHeap.h"
#include <string>

using namespace std;

class Graph;

// Level 3.2 - Power the District (Prim + binary Min-Heap).
// The player grows the tree one crossing edge at a time. The engine owns
// visited[], parent[], key[], the crossing-edge MinHeap, mistakes, heat,
// verification and pass/fail logic.
class Level3_2
{
public:
    static const int PHASE_SELECT_EDGE = 0;
    static const int PHASE_VERIFY_QA = 2;
    static const int PHASE_COMPLETE = 3;
    static const int PHASE_FAILED = 4;

    static const int EDGE_UNPROCESSED = 0;
    static const int EDGE_ACCEPTED_MST = 2;

    static const int CLICK_IGNORED = 0;
    static const int CLICK_ACCEPTED = 1;
    static const int CLICK_MISTAKE = 2;

    static const int INF_KEY = 1000000;

private:
    Graph* graph;
    MinHeap pq;

    bool active;
    bool verified;

    int phase;
    int startId;
    int stepNum;
    int visitedCount;
    int mstWeight;
    int mistakeCount;
    int acceptedCount;
    int replayCount;
    int lastAcceptedEdgeId;

    bool* visited;
    int* parentNode;
    int* keyVal;
    bool* edgeInMst;
    Edge* acceptedList;
    int stateSize;
    int edgeStateSize;

    int refOptimalWeight;
    int targetEdgeCount;

    int qaIndex;
    bool qaClaimTrue[2];
    int qaClaimValue[2];

    bool lastWasMistake;
    string note;
    string verifyNote;

    Level3_2(const Level3_2& other);
    Level3_2& operator=(const Level3_2& other);

    void freeState();
    bool checkUndirected(const Graph& target, string& err) const;
    bool computeReferencePrim(int& outWeight) const;
    bool computeReferenceKruskal(int& outWeight, int& outAccepted) const;
    void resetAlgo();
    void rebuildFrontier();
    bool isCrossingIndex(int edgeIdx) const;
    int minCrossingWeightValue() const;
    int indexOfEdgeId(int edgeId) const;
    void applyMistake(const string& message);
    void prepareQuestions();

public:
    Level3_2();
    explicit Level3_2(const Graph& srcGraph);
    ~Level3_2();

    bool load(const Graph& srcGraph);
    bool start(int startVertex);
    void reset();

    // Player inputs. None of these ever auto-solve anything.
    int clickEdge(int edgeId);
    bool answerQuestion(bool yes);

    int currentPhase() const;
    bool started() const;
    bool done() const;
    bool isVerified() const;
    bool isFailed() const;
    bool isPassed() const;
    string failReason() const;

    int mistakes() const;
    int heat() const;
    int stars() const;
    int steps() const;
    int totalWeight() const;
    int targetEdges() const;
    int acceptedLen() const;
    int visitedLen() const;
    int referenceWeight() const;
    int startVertexId() const;
    int lastAcceptedEdge() const;

    bool nodeVisited(int vId) const;
    bool parentOf(int vId, int& outParent) const;
    bool keyOf(int vId, int& outKey) const;

    int edgeState(int edgeId) const;
    bool isCrossingEdge(int edgeId) const;
    bool acceptedAt(int idx, Edge& outEdge) const;

    // Crossing frontier as stored in the binary min-heap (array order).
    int heapCount() const;
    bool heapAt(int idx, Edge& outEdge) const;

    // Non-solving hint: ids of the cheapest crossing edges. Never selects anything.
    int hintEdges(int* outIds, int cap) const;
    string hintText() const;

    int questionNumber() const;
    string questionText() const;

    string status() const;
    bool lastActionWasMistake() const;
    bool verify(string& err) const;
    const Graph& getGraph() const;
};
