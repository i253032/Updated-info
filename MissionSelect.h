#pragma once

#include "raylib.h"
#include "MissionUi.h"
#include "LevelManager.h"

// "Select Level" screen shown after an Act is chosen on the campaign map.
// Artwork: assets/Mission_Selection.png (Act 1)
//          assets/Mission_Selection_Act2.png ... Act5.png (other acts)
class MissionSelect
{
private:
    static const int MAX_LEVELS = 2;

    static const int BUTTON_COUNT = 2;
    static const int BUTTON_BACK = 0;
    static const int BUTTON_PLAY = 1;

    // Level cards (image coordinates)
    static const int CARD_X = 473;
    static const int CARD_Y = 365;
    static const int CARD_W = 714;
    static const int CARD_H = 158;
    static const int CARD_STEP = 182;

    Texture2D background;
    bool textureLoaded;
    char imagePath[96];

    MissionUi::Layout layout;

    int act;
    LevelManager* levelManager;
    int levelCount;
    int selectedLevel;   // 1-based

    int hoveredLevel;    // 0-based, -1 = none
    int pressedLevel;
    int hoveredButton;
    int pressedButton;

    int lastClickedLevel;
    float sinceClick;

    float levelHover[MAX_LEVELS];
    float levelSelect[MAX_LEVELS];
    float buttonHover[BUTTON_COUNT];

    float elapsed;
    float introFade;

    const char* getLevelTitle(int levelNumber) const;
    void loadBackground();
    void unloadBackground();
    void resetState();

    Rectangle cardRect(int index) const;
    Rectangle buttonRect(int index) const;
    float buttonPoint(int index) const;

    int findLevelAt(Vector2 mouse) const;
    int findButtonAt(Vector2 mouse) const;
    void moveSelection(int step);
    int finish(int action);

    void drawFallback() const;
    void drawLevelEffects() const;
    void drawAmbient() const;
    void drawFooter() const;

    MissionSelect(const MissionSelect&);
    MissionSelect& operator=(const MissionSelect&);

public:
    static const int ACTION_NONE = 0;
    static const int ACTION_BACK = 1;
    static const int ACTION_PLAY = 2;

    MissionSelect();
    ~MissionSelect();

    void open(int actNumber, LevelManager* manager);
    int update(float deltaTime);
    void draw() const;

    int getAct() const;
    int getSelectedLevel() const;
    bool isBackgroundLoaded() const;
};