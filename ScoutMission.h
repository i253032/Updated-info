#pragma once

#include "raylib.h"
#include "FontManager.h"
#include "LevelData.h"
#include "Mission1.2_Traversal.h"
#include <string>

// Act 01 — Level 1.2: Scout the Districts.
// Integrates BFS, DFS, Connected Components, and Cycle Detection with
// a live graph-generated verification question for each of the 4 stages
// and an interactive centered star-rating debrief screen.
class ScoutMission
{
public:
    static const int MAX_MISTAKES = 3;
    static const int OPTION_COUNT = 4;

private:
    Level12Traversal engine;
    LevelGraphData cachedGraph;
    bool ready;

    int currentObjective;
    bool objectiveConfirmed[Level12Traversal::OBJ_COUNT];
    std::string validationReports[Level12Traversal::OBJ_COUNT];

    // Per-stage verification question state (unlocked once traversal/scan finishes)
    bool questionBuilt;
    std::string questionPrompt;
    std::string questionOptions[OPTION_COUNT]; // Index 0 is always the canonical correct answer
    std::string questionOkNote;
    std::string questionBadNote;
    int optionOrder[OPTION_COUNT];
    bool wrongSlot[OPTION_COUNT];
    int selectedSlot;
    int hoveredSlot;
    bool questionSolved;
    bool hadMistakeOnCurrent;
    int firstTryCount;

    int mistakes;
    bool missionPassed;
    bool missionFailed;
    bool showingResult;
    float finishTimeSeconds;
    float failDelayTimer;
    int inspectedResultItem; // -1 = none, 0..2 = Stars 1..3, 3..6 = Objectives 1..4, 7..10 = Stats
    std::string feedbackBanner;
    bool feedbackIsError;

    int findVertexIndex(int vertexId) const;
    std::string formatVertexName(int vertexId) const;
    std::string formatVertexShort(int vertexId) const;
    std::string buildSequenceText() const;
    std::string buildQueueOrStackText() const;
    std::string buildSecondaryDetailText() const;

    void resetQuestionState();
    void ensureQuestionBuilt();
    void shuffleOptions();
    int originalOptionIndex(int slot) const;

    Rectangle startPrevRect(Rectangle rightPanel) const;
    Rectangle startNextRect(Rectangle rightPanel) const;
    Rectangle optionRect(Rectangle rightPanel, int slot) const;
    Rectangle confirmObjectiveRect(Rectangle rightPanel) const;

    Rectangle resultStarRect(Rectangle workspace, int starIndex) const;
    Rectangle resultObjectiveRect(Rectangle workspace, int objIndex) const;
    Rectangle resultStatRect(Rectangle workspace, int statIndex) const;
    Rectangle resultActionRect(Rectangle workspace, int index) const;

    void registerMistake(const std::string& reason, float elapsed);
    void cycleStartVertex(int delta);

public:
    ScoutMission();

    bool load(const LevelGraphData& graph, int startVertexId);
    void step();
    void runAll();
    bool selectVertex(int vertexId);
    bool confirmCurrentObjective(float elapsed);

    // Returns: 0 = None, 1 = Replay, 2 = Next Level, 3 = Back to Level Select
    int update(Rectangle graphArea, Rectangle rightPanel, Vector2 mouse, bool clicked, float elapsed);

    bool isReady() const;
    int getCurrentObjective() const;
    bool isObjectiveComplete() const;
    bool isQuestionActive() const;
    bool isAllObjectivesDone() const;

    bool isVisited(int vertexId) const;
    bool isDiscovered(int vertexId) const;
    int getCurrentVertexId() const;
    int getStartVertexId() const;
    int getComponentOfVertex(int vertexId) const;
    bool isCycleVertex(int vertexId) const;
    bool isExaminedEdge(int fromId, int toId) const;
    bool isCycleEdge(int fromId, int toId) const;

    bool isResultScreenActive() const;
    bool isCompleted() const;
    int getMistakes() const;
    int getStars() const;
    int getAccuracyPercent() const;
    const char* getTimelineLabel(int stageIndex) const;

    void drawGraphHint(const FontManager* fm, Rectangle graphArea) const;
    void drawRightPanelInfo(const FontManager* fm, const LevelData* data, Rectangle rightPanel) const;
    void drawResultScreen(const FontManager* fm, Rectangle graphArea, Rectangle rightPanel, float elapsed) const;
};