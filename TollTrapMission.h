#pragma once

#include <string>

using namespace std;

class Graph;

class TollTrapMission
{
public:
    static const int INF_COST = 1000000000;
    static const int MIN_COST = -1000000000;
    static const int DEFAULT_HEAT_CAP = 9;

    static const int PHASE_RELAX_PASSES = 0;
    static const int PHASE_CYCLE_CHECK = 1;
    static const int PHASE_COMPLETE = 2;
    static const int PHASE_QUESTIONS = 3;
    static const int PHASE_RECONSTRUCT_PATH = 4;

private:
    Graph* graph;

    int srcId;
    int destId;

    bool active;
    bool finished;
    bool foundPath;
    bool expectedFoundPath;
    bool negCycleFound;
    bool destAffected;
    bool verified;
    bool autoRunUsed;

    int questionStep;
    bool cycleAnswered;
    bool cycleAnswerCorrect;
    bool destAffectedAnswered;
    bool destAffectedAnswerCorrect;

    int phase;
    int stepNum;
    int passNum;
    int edgeCursor;
    int dirPhase;
    bool passChanged;

    int lastFrom;
    int lastTo;
    int lastCost;
    int lastPrevDestDist;
    int lastCand;
    bool lastRelaxed;
    int cycleVertex;

    int totalCost;
    int mistakeCount;
    int heatCap;

    int* dist;
    int* prevNode;
    bool* cycleAffected;
    int* distToDest;
    bool* edgeRelaxedFlags;
    bool* edgeCycleFlags;
    int edgeFlagCount;
    int stateSize;

    int* path;
    int pathSize;
    int pathCap;

    int* expectedPath;
    int expectedPathSize;
    int expectedPathCap;

    int* cyclePath;
    int cyclePathSize;
    int cyclePathCap;
    int cycleTotalWeight;

    string note;
    string verifyNote;
    string calcFormula;

    void freeState();
    void allocState();
    void resetAlgo();

    int findDirectedEdgeIndex(int fromId, int toId) const;
    bool edgeWeight(int fromId, int toId, int& outCost) const;
    int safeAdd(int baseDist, int weight) const;
    void computeExpectedPathAndReverseDist();
    void buildPath();
    void reconstructNegativeCycle();
    void propagateCycleAffected();
    void enterQuestionsPhase();
    void finalizeMission();
    bool advanceCursor();

public:
    TollTrapMission();
    TollTrapMission(const Graph& srcGraph);
    TollTrapMission(const TollTrapMission& other);
    ~TollTrapMission();

    TollTrapMission& operator=(const TollTrapMission& other);

    bool load(const Graph& srcGraph);
    bool start(int srcVertex, int destVertex);

    bool step();
    bool run();
    void reset();

    bool checkNegCycleAnswer(bool playerAnswer);
    bool checkDestAffectedAnswer(bool playerAnswer);
    bool pickNode(int vId);
    bool checkRelaxAnswer(int fromId, int toId);
    void markAutoSimulated();
    bool isAutoSimulated() const;

    int src() const;
    int dest() const;
    int currentPhase() const;
    int currentQuestionStep() const;
    int pass() const;
    int maxPasses() const;
    int fromNode() const;
    int toNode() const;
    int edgeCost() const;
    int prevDestDist() const;
    int candDist() const;
    bool relaxed() const;

    bool negCycle() const;
    int cycleNode() const;
    int cycleLen() const;
    bool cycleAt(int idx, int& outId) const;
    int cycleWeight() const;

    bool isVertexAffected(int vId) const;
    bool isDestinationAffected() const;
    bool isEdgeRelaxed(int fromId, int toId) const;
    bool isEdgeInCycle(int fromId, int toId) const;

    bool isCycleAnswered() const;
    bool isCycleAnswerCorrect() const;
    bool isDestAffectedAnswered() const;
    bool isDestAffectedAnswerCorrect() const;
    bool areAnswersRevealed() const;

    int steps() const;
    string status() const;
    string validationStatus() const;
    string expectedActionPrompt() const;
    string calculationText() const;

    bool started() const;
    bool done() const;
    bool pathReady() const;
    bool isVerified() const;
    bool isPassed() const;
    bool isFailed() const;
    int cost() const;

    bool distAt(int vId, int& outDist) const;
    bool prevOf(int vId, int& outPrev) const;

    int pathLen() const;
    bool pathAt(int idx, int& outId) const;

    int mistakes() const;
    int heat() const;
    int heatBudget() const;
    int stars() const;

    bool verify(string& err) const;
    const Graph& getGraph() const;
};