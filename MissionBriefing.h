#pragma once

#include "raylib.h"
#include "MissionUi.h"
#include "LevelManager.h"

// "Mission Briefing" screen shown after a level is chosen.
// Artwork: assets/Mission<act>_<level>.png   (e.g. Mission1_1.png, Mission1_2.png)
class MissionBriefing
{
private:
    static const int BUTTON_COUNT = 2;
    static const int BUTTON_BACK = 0;
    static const int BUTTON_BEGIN = 1;

    static const int TORCH_COUNT = 4;

    Texture2D background;
    bool textureLoaded;
    char imagePath[96];

    MissionUi::Layout layout;

    int act;
    int level;
    LevelManager* levelManager;

    int hoveredButton;
    int pressedButton;
    float buttonHover[BUTTON_COUNT];

    float elapsed;
    float introFade;

    float torchX[TORCH_COUNT];
    float torchY[TORCH_COUNT];

    LevelData* getCurrentLevel() const;
    const char* getLevelTitle() const;
    void loadBackground();
    void unloadBackground();
    void resetState();

    Rectangle buttonRect(int index) const;
    float buttonPoint(int index) const;
    int findButtonAt(Vector2 mouse) const;
    int finish(int action);

    void drawFallback() const;
    void drawAmbient() const;
    void drawFooter() const;

    MissionBriefing(const MissionBriefing&);
    MissionBriefing& operator=(const MissionBriefing&);

public:
    static const int ACTION_NONE = 0;
    static const int ACTION_BACK = 1;
    static const int ACTION_BEGIN = 2;

    MissionBriefing();
    ~MissionBriefing();

    void open(int actNumber, int levelNumber, LevelManager* manager);
    int update(float deltaTime);
    void draw() const;

    int getAct() const;
    int getLevel() const;
    bool isBackgroundLoaded() const;
};