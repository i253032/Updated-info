#pragma once
#pragma once

#include "raylib.h"

class CampaignSelect
{
private:
    static const int IMAGE_WIDTH = 1672;
    static const int IMAGE_HEIGHT = 941;

    static const int ITEM_COUNT = 3;
    static const int ITEM_NEW = 0;
    static const int ITEM_CONTINUE = 1;
    static const int ITEM_BACK = 2;

    static const int CARD_COUNT = 2;
    static const int POLY_POINTS = 8;

    static const int EMBER_COUNT = 56;
    static const int SPARK_SOURCES = 2;

    Texture2D background;
    bool textureLoaded;

    const char* labels[ITEM_COUNT];

    // Item rectangles (cards for 0 and 1, back button for 2), image coordinates
    float itemX[ITEM_COUNT];
    float itemY[ITEM_COUNT];
    float itemW[ITEM_COUNT];
    float itemH[ITEM_COUNT];

    // Banner rectangles inside the cards ("NEW GAME", "CONTINUE")
    float bannerX[CARD_COUNT];
    float bannerY[CARD_COUNT];
    float bannerW[CARD_COUNT];
    float bannerH[CARD_COUNT];

    // Round emblem on top of each card
    float emblemX[CARD_COUNT];
    float emblemY[CARD_COUNT];

    // Ember / glow sources: chest sparkle (0) and torch (1)
    float sourceX[SPARK_SOURCES];
    float sourceY[SPARK_SOURCES];

    float moonX;
    float moonY;

    int focusItem;
    int pressedItem;
    float hover[ITEM_COUNT];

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
    Rectangle itemRect(int index) const;
    Rectangle bannerRect(int card) const;
    void getCardPoints(int card, Vector2* out) const;

    int findItemAt(Vector2 mouse) const;
    int activate(int index) const;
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
    void drawCardDimming() const;
    void drawCardEffects() const;
    void drawBackEffects() const;
    void drawEmbers() const;
    void drawFooter() const;
    void drawIntroFade() const;

public:
    static const int ACTION_NONE = 0;
    static const int ACTION_BACK = 1;
    static const int ACTION_NEW_GAME = 2;
    static const int ACTION_CONTINUE = 3;

    CampaignSelect();
    CampaignSelect(const CampaignSelect& other);
    ~CampaignSelect();

    CampaignSelect& operator=(const CampaignSelect& other);

    int update(float deltaTime);
    void draw() const;
    void reset();

    bool isBackgroundLoaded() const;
    int getFocusItem() const;
};