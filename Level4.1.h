#pragma once

#include "Queue.h"
#include <string>

using namespace std;

class Graph;

class Level4_1
{
private:
    static const int MAX_MISTAKES = 4;

    Graph* graph;
    Queue zeroQueue;

    bool active;
    bool finished;
    bool orderValid;
    bool cycleFound;

    int stepNum;
    int activeNode;
    int mistakeCount;

    int* indeg;
    bool* processed;
    int* order;
    int stateSize;
    int orderSize;

    string note;

    void freeState();
    void allocState();
    void resetAlgo();

    bool checkDirected(const Graph& target, string& err) const;
    void processTask(int uId, int uIdx);
    bool removeFromQueue(int targetId);
    string intToStr(int val) const;

public:
    Level4_1();
    Level4_1(const Graph& srcGraph);
    Level4_1(const Level4_1& other);
    ~Level4_1();

    Level4_1& operator=(const Level4_1& other);

    bool load(const Graph& srcGraph);
    bool start();

    bool step();
    bool run();
    void reset();

    bool pickTask(int vId);
    bool reportCycle();

    bool started() const;
    bool done() const;
    bool validOrder() const;
    bool hasCycle() const;

    int steps() const;
    int currNode() const;
    int queueCount() const;

    bool indegreeOf(int vId, int& outDeg) const;
    bool nodeDone(int vId) const;

    int orderLen() const;
    bool orderAt(int idx, int& outId) const;

    int mistakes() const;
    int stars() const;
    string status() const;

    bool verify(string& err) const;
    const Graph& getGraph() const;
};