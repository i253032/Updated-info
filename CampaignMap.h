#pragma once
#pragma once

#include "raylib.h"
#include "LevelManager.h"

class CampaignMap
{
private:
    static const int IMAGE_WIDTH = 1672;
    static const int IMAGE_HEIGHT = 941;

    static const int ACT_COUNT = 5;
    static const int POLY_POINTS = 8;
    static const int STARS_PER_ACT = 2;

    static const int BUTTON_COUNT = 2;
    static const int BUTTON_BACK = 0;
    static const int BUTTON_SELECT = 1;

    static const int NODE_COUNT = 3;
    static const int WATER_COUNT = 4;
    static const int TORCH_COUNT = 2;
    static const int EMBER_COUNT = 48;

    Texture2D background;
    bool textureLoaded;
    LevelManager* levelManager;

    // Act zones (hover areas) in image coordinates
    float zoneX[ACT_COUNT][POLY_POINTS];
    float zoneY[ACT_COUNT][POLY_POINTS];

    // Act banner, emblem and stars in image coordinates
    float bannerX[ACT_COUNT];
    float bannerY[ACT_COUNT];
    float bannerW[ACT_COUNT];
    float bannerH[ACT_COUNT];
    float emblemX[ACT_COUNT];
    float emblemY[ACT_COUNT];
    float starX[ACT_COUNT][STARS_PER_ACT];
    float starY[ACT_COUNT][STARS_PER_ACT];

    const char* actNames[ACT_COUNT];

    // Bottom buttons in image coordinates
    const char* buttonLabels[BUTTON_COUNT];
    float buttonX[BUTTON_COUNT];
    float buttonY[BUTTON_COUNT];
    float buttonW[BUTTON_COUNT];
    float buttonH[BUTTON_COUNT];

    // Decorations in image coordinates
    float nodeX[NODE_COUNT];
    float nodeY[NODE_COUNT];
    float waterX[WATER_COUNT];
    float waterY[WATER_COUNT];
    float torchX[TORCH_COUNT];
    float torchY[TORCH_COUNT];

    // Interaction state
    int hoveredAct;
    int pressedAct;
    int selectedAct;
    int hoveredButton;
    int pressedButton;

    float actHover[ACT_COUNT];
    float actSelect[ACT_COUNT];
    float buttonHover[BUTTON_COUNT];

    int lastClickedAct;
    float sinceClick;
    float noticeTimer;

    float elapsed;
    float introFade;

    float scale;
    float offsetX;
    float offsetY;

    float emberX[EMBER_COUNT];
    float emberY[EMBER_COUNT];
    float emberSpeed[EMBER_COUNT];
    float emberSway[EMBER_COUNT];
    float emberSize[EMBER_COUNT];
    float emberLife[EMBER_COUNT];
    float emberMaxLife[EMBER_COUNT];

    static float randomRange(float low, float high);
    static float clamp01(float value);

    void loadBackground();
    void unloadBackground();
    void computeLayout();
    void buildLayoutData();
    void resetAnimationState();

    void spawnEmber(int i, bool randomLife);
    void updateEmbers(float deltaTime);

    float toX(float imageX) const;
    float toY(float imageY) const;
    Rectangle buttonRect(int index) const;
    Rectangle bannerRect(int act) const;
    void getZonePoints(int act, Vector2* out) const;
    Vector2 zoneCenter(int act) const;

    int findActAt(Vector2 mouse) const;
    int findButtonAt(Vector2 mouse) const;
    void moveSelection(int step);
    int finish(int action);

    void drawGlow(float cx, float cy, float radius, Color color, float intensity) const;
    void drawSweep(float cx, float top, float bottom, float width, float slant, Color color) const;
    void drawPolygonFill(const Vector2* points, int count, Color color) const;
    void drawPolygonOutline(const Vector2* points, int count, float thickness, Color color) const;
    void drawButtonShape(Rectangle rect, float point, Color color) const;
    void drawButtonOutline(Rectangle rect, float point, float thickness, Color color) const;

    void drawBackgroundImage() const;
    void drawFallbackBackground() const;
    void drawAmbient() const;
    void drawTitleShimmer() const;
    void drawActDimming() const;
    void drawActEffects() const;
    void drawSelectedEffects() const;
    void drawButtonEffects() const;
    void drawEmbers() const;
    void drawTooltip() const;
    void drawStatusText() const;
    void drawFooter() const;
    void drawIntroFade() const;

public:
    static const int ACTION_NONE = 0;
    static const int ACTION_BACK = 1;
    static const int ACTION_SELECT = 2;

    CampaignMap();
    CampaignMap(const CampaignMap& other);
    ~CampaignMap();

    CampaignMap& operator=(const CampaignMap& other);

    int update(float deltaTime);
    void draw() const;
    void reset();
    void setLevelManager(LevelManager* manager);

    int getSelectedAct() const;
    bool isBackgroundLoaded() const;
};