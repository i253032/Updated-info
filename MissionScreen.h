#pragma once
#include "FontManager.h"
#include "raylib.h"
#include "MissionUi.h"
#include "LevelManager.h"
#include "GraphRepresentationMission.h"
#include "ScoutMission.h"
#include "RouteMission.h"
#include "TollTrapMission.h"
#include "Level3.1.h"
#include "Level3.2.h"
#include "Level4.1.h"
#include "Level4.2.h"
#include "Level5.1.h"
#include "Level5.2.h"

class MissionScreen
{
private:
    static const int BUTTON_COUNT = 3;
    static const int BUTTON_RUN = 0;
    static const int BUTTON_STEP = 1;
    static const int BUTTON_RESTART = 2;
    static const int MAX_VISIBLE_VERTICES = 20;
    static const int MAX_VISIBLE_EDGES = 40;
    static const int MAX_ACT2_MISTAKES = 3;
    static const int ACT2_MISTAKE_HEAT_PENALTY = 3;

    LevelManager* levelManager;
    FontManager* fontManager;
    GraphRepresentationMission repMission;
    ScoutMission scoutMission;
    RouteMission routeMission;
    TollTrapMission tollMission;
    Level3_1 kruskalMission;
    Level3_2 primMission;
    Level4_1 topologicalMission;
    Level4_2 bipartiteMission;
    Level5_1 weakPointMission;
    EdmondsKarpMission maxFlowMission;
    bool routeReady;
    bool tollReady;
    bool kruskalReady;
    bool primReady;
    bool topologicalReady;
    bool bipartiteReady;
    bool weakPointReady;
    bool maxFlowReady;
    int manualGroup;
    int act;
    int level;
    int selectedVertex;
    int selectedEdge;
    int currentStep;
    int hoveredButton;
    int pressedButton;
    int hoveredVertex;
    int hoveredEdge;
    int hoveredCycleBtn;
    int hoveredResultBtn;
    int hoveredResultStar;
    int selectedResultStar;
    int lastStep;
    bool lastFeedbackIsError;
    bool autoSimulating;
    bool act2GuideFrontier;
    int act2AutoPass;
    float autoStepTimer;

    int act2RefOptimalCost;
    bool act2PathVerified;
    int act2PlayerPath[MAX_VISIBLE_VERTICES];
    int act2PlayerPathLen;
    char act2GuardNotice[140];

    float elapsed;
    float missionRunSeconds;
    float introFade;
    float stageFade;
    float timelineProgress;
    float resultModalAnim;
    float buttonHover[BUTTON_COUNT];
    float cycleBtnHover[2];
    float resultBtnHover[3];
    float vertexHover[MAX_VISIBLE_VERTICES];
    float edgeHover[MAX_VISIBLE_EDGES];

    MissionUi::Layout layout;
    Rectangle statusBar;
    Rectangle graphArea;
    Rectangle rightPanel;
    Rectangle timelineArea;

    LevelData* getCurrentLevel() const;
    void applyActLayout();
    void syncAct2State();
    void finishAct2Action(int mistakesBefore);
    void handleAct2Vertex(int vertexId);
    void handleAct2Edge(int edgeIndex);
    void handleAct2Answer(bool answerYes);
    bool isAct2Stepping() const;
    bool isAct2SelectMinWaiting() const;
    bool isAct2PathVerifyActive() const;
    int getAct2MinUnsettledDist() const;
    int getAct2Mistakes() const;
    int getAct2Heat() const;
    int getAct2HeatBudget() const;
    bool isAct2BudgetExhausted() const;

    Rectangle buttonRect(int index) const;
    Rectangle cycleAnswerRect(int index) const;
    Rectangle resultButtonRect(int index, bool passed) const;
    Vector2 resultStarCenter(int index) const;
    bool buttonEnabled(int index) const;
    bool cycleButtonsEnabled() const;
    bool graphIsVisible() const;
    bool isAct2ResultActive() const;
    Vector2 vertexCenter(const LevelVertexData& vertex) const;
    int findButtonAt(Vector2 mouse) const;
    int findCycleButtonAt(Vector2 mouse) const;
    int findResultButtonAt(Vector2 mouse, bool passed) const;
    int findResultStarAt(Vector2 mouse) const;
    int findVertexAt(Vector2 mouse) const;
    int findEdgeAt(Vector2 mouse) const;
    void resetMissionState();

    void drawHeader() const;
    void drawTopStatusBar() const;
    void drawGraph() const;
    void drawRightPanel() const;
    void drawDijkstraPanel(const LevelData* data) const;
    void drawBellmanFordPanel(const LevelData* data) const;
    void drawCycleAnswerButtons() const;
    void drawTimeline() const;
    void drawButton(int index, const char* label) const;
    void drawEmptyGraphMessage() const;
    void drawAct2ResultScreen() const;

public:
    static const int ACTION_NONE = 0;
    static const int ACTION_BACK = 1;
    static const int ACTION_NEXT = 2;

    void setFontManager(FontManager* manager);
    MissionScreen();

    void open(int actNumber, int levelNumber, LevelManager* manager);
    int update(float deltaTime);
    void draw() const;
    bool isLevelCompleted() const;
    bool isMissionPassed() const;
    bool isMissionFailed() const;
    int getEarnedStars() const;
};