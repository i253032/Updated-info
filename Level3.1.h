#pragma once

#include "Edge.h"
#include "UnionFind.h"
#include <string>

using namespace std;

class Graph;

// Level 3.1 - Build the Tunnel (Kruskal + Union-Find).
// The player drives every decision. The engine owns all algorithm state,
// mistakes, heat, verification and pass/fail logic.
class Level3_1
{
public:
    static const int PHASE_SELECT_EDGE = 0;
    static const int PHASE_DECIDE = 1;
    static const int PHASE_VERIFY_QA = 2;
    static const int PHASE_COMPLETE = 3;
    static const int PHASE_FAILED = 4;

    static const int EDGE_UNPROCESSED = 0;
    static const int EDGE_CANDIDATE = 1;
    static const int EDGE_ACCEPTED_MST = 2;
    static const int EDGE_REJECTED_CYCLE = 3;

    static const int CLICK_IGNORED = 0;
    static const int CLICK_SELECTED = 1;
    static const int CLICK_MISTAKE = 2;
    static const int CLICK_NOTICE = 3;

    static const int MAX_COMPONENT_SLOTS = 20;

private:
    Graph* graph;
    UnionFind uf;

    bool active;
    bool verified;

    int phase;
    int stepNum;
    int compCount;
    int mstWeight;
    int mistakeCount;
    int acceptedCount;
    int replayCount;

    Edge* sortedEdges;
    int* edgeStates;
    int sortedCount;

    int candidateIdx;

    int refOptimalWeight;
    int targetEdgeCount;

    int qaIndex;
    bool qaClaimTrue[2];
    int qaClaimValue[2];

    bool lastWasMistake;
    string note;
    string verifyNote;

    Level3_1(const Level3_1& other);
    Level3_1& operator=(const Level3_1& other);

    void freeArrays();
    void sortEdgesStable(Edge* arr, int count) const;
    bool checkUndirected(const Graph& target, string& err) const;
    bool computeReference(int& outWeight, int& outAccepted) const;
    void resetAlgo();
    void applyMistake(const string& message);
    void prepareQuestions();
    int indexOfEdgeId(int edgeId) const;
    int minUnprocessedIndex() const;

public:
    Level3_1();
    explicit Level3_1(const Graph& srcGraph);
    ~Level3_1();

    bool load(const Graph& srcGraph);
    bool start();
    void reset();

    // Player inputs. None of these ever auto-solve anything.
    int clickEdge(int edgeId);
    bool decide(bool acceptChoice);
    bool answerQuestion(bool yes);

    // Phase and result state.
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
    int components() const;
    int totalWeight() const;
    int targetEdges() const;
    int acceptedLen() const;
    int referenceWeight() const;

    // Edge list and states (weight sorted, ties broken by edge id).
    int sortedLen() const;
    bool sortedAt(int idx, Edge& outEdge) const;
    int stateAtSorted(int idx) const;
    int edgeState(int edgeId) const;
    bool candidateEdge(Edge& outEdge) const;
    int firstUnprocessedIndex() const;

    // Union-Find snapshot. labelByIndex[i] = 1-based component label of the
    // i-th vertex, rootIdByIndex[i] = vertex id of that vertex's find() root.
    void snapshotComponents(int* labelByIndex, int* rootIdByIndex, int cap) const;
    bool findRoots(int uId, int vId, int& outRootU, int& outRootV) const;

    // Non-solving hint: ids of valid minimum candidates. Never selects anything.
    int hintEdges(int* outIds, int cap) const;
    string hintText() const;

    // Verification questions.
    int questionNumber() const;
    string questionText() const;

    string status() const;
    bool lastActionWasMistake() const;
    bool verify(string& err) const;
    const Graph& getGraph() const;
};
