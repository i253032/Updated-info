#pragma once
#include "raylib.h"
#include "FontManager.h"
#include "LevelData.h"

class GraphRepresentationMission
{
public:
    enum Stage
    {
        STAGE_GRAPH = 0,
        STAGE_ADJ_LIST = 1,
        STAGE_MATRIX = 2,
        STAGE_EDGE_LIST = 3,
        STAGE_QUIZ = 4
    };

    static const int QUESTION_COUNT = 5;
    static const int OPTION_COUNT = 4;
    static const int MAX_MISTAKES = 3;

private:
    int stage;
    int selectedVertex;
    bool quizVisible;
    bool showingResult;

    int questionOrder[QUESTION_COUNT];
    int optionOrder[QUESTION_COUNT][OPTION_COUNT];
    int questionStep;
    int selectedSlot;
    int hoveredSlot;
    int mistakes;
    int firstTryCount;
    bool hadMistakeOnCurrent;
    bool questionSolved;
    bool completed;
    float finishTimeSeconds;
    float failDelayTimer;
    bool wrongSlot[OPTION_COUNT];

    mutable bool quizBuiltFromData;
    mutable char prompts[QUESTION_COUNT][160];
    mutable char options[QUESTION_COUNT][OPTION_COUNT][160];
    mutable char okNotes[QUESTION_COUNT][180];
    mutable char badNotes[QUESTION_COUNT][180];

    void buildFallbackQuiz() const;
    void syncQuizWithLevel(const LevelData* data) const;
    void shuffleQuiz();

    int activeQuestionId() const;
    int originalOptionIndex(int slot) const;
    bool isOriginalOptionCorrect(int qId, int origOpt) const;

    Rectangle optionRect(Rectangle rightPanel, int slot) const;
    Rectangle nextQuestionRect(Rectangle rightPanel) const;
    Rectangle resultActionRect(Rectangle workspace, int index) const;

    void drawAdjacencyList(const FontManager* fm, const LevelData* data, Rectangle area) const;
    void drawAdjacencyMatrix(const FontManager* fm, const LevelData* data, Rectangle area) const;
    void drawEdgeList(const FontManager* fm, const LevelData* data, Rectangle area) const;
    void drawQuizSidePanel(const FontManager* fm, Rectangle rightPanel) const;

public:
    GraphRepresentationMission();

    void reset();
    void setStage(int newStage);
    void stepStage();
    void openQuiz();
    void selectVertex(int vertexIndex);

    // Returns: 0 = None, 1 = Replay, 2 = Next Level, 3 = Back to Level Select
    int update(Rectangle graphArea, Rectangle rightPanel, Rectangle timelineArea, Vector2 mouse, bool clicked, float elapsed);

    bool overridesGraphView() const;
    bool isQuizVisible() const;
    bool isResultScreenActive() const;

    void drawView(const FontManager* fm, const LevelData* data, Rectangle graphArea) const;
    void drawGraphHint(const FontManager* fm, Rectangle graphArea) const;
    void drawRightPanelInfo(const FontManager* fm, const LevelData* data, Rectangle rightPanel) const;
    void drawResultScreen(const FontManager* fm, Rectangle graphArea, Rectangle rightPanel, float elapsed) const;

    int getStage() const;
    int getSelectedVertex() const;
    int getMistakes() const;
    int getStars() const;
    int getAccuracyPercent() const;
    bool isCompleted() const;

    const char* getStageLabel(int index) const;
    const char* getTimelineLabel(int index) const;
};