#pragma once

#include "raylib.h"
#include "Button.h"
#include <string>

using namespace std;

class MainMenu
{
private:
    static const int IMAGE_WIDTH = 1672;
    static const int IMAGE_HEIGHT = 941;

    static const int BUTTON_COUNT = 5;
    static const int EMBER_COUNT = 64;
    static const int TORCH_COUNT = 2;
    static const int NODE_COUNT = 8;
    static const int HELP_LINE_COUNT = 8;

    static const int BUTTON_START = 0;
    static const int BUTTON_MAP = 1;
    static const int BUTTON_INSTRUCTIONS = 2;
    static const int BUTTON_SETTINGS = 3;
    static const int BUTTON_EXIT = 4;

    static const int LEGEND_CURRENT = 0;
    static const int LEGEND_FRONTIER = 1;
    static const int LEGEND_VISITED = 2;
    static const int LEGEND_ACCEPTED = 3;
    static const int LEGEND_REJECTED = 4;

    Texture2D background;
    bool textureLoaded;

    Button backButton;

    string labels[BUTTON_COUNT];
    float baseX[BUTTON_COUNT];
    float baseY[BUTTON_COUNT];
    float baseW[BUTTON_COUNT];
    float baseH[BUTTON_COUNT];
    float hover[BUTTON_COUNT];

    int selectedButton;
    int pressedButton;

    bool showInstructions;
    float instructionsAnim;

    float elapsed;
    float introFade;

    float scale;
    float offsetX;
    float offsetY;

    float torchX[TORCH_COUNT];
    float torchY[TORCH_COUNT];

    float nodeX[NODE_COUNT];
    float nodeY[NODE_COUNT];

    float emberX[EMBER_COUNT];
    float emberY[EMBER_COUNT];
    float emberSpeed[EMBER_COUNT];
    float emberSway[EMBER_COUNT];
    float emberSize[EMBER_COUNT];
    float emberLife[EMBER_COUNT];
    float emberMaxLife[EMBER_COUNT];

    string helpLines[HELP_LINE_COUNT];

    static float randomRange(float low, float high);
    static string backgroundPath();

    void loadBackground();
    void unloadBackground();
    void computeLayout();
    void buildLayoutData();
    void buildHelpText();
    void resetAnimationState();

    void spawnEmber(int i, bool randomLife);
    void updateEmbers(float deltaTime);

    int activate(int index);
    void moveSelection(int step);

    float toX(float imageX) const;
    float toY(float imageY) const;
    Rectangle buttonRect(int index) const;

    void drawGlow(float cx, float cy, float radius, Color color, float intensity) const;
    void drawButtonShape(Rectangle rect, float point, Color color) const;
    void drawButtonOutline(Rectangle rect, float point, float thickness, Color color) const;
    void drawSweep(float cx, float top, float bottom, float width, float slant, Color color) const;

    void drawBackgroundImage() const;
    void drawFallbackBackground() const;
    void drawFallbackButtons() const;
    void drawVaultGlow() const;
    void drawTorchGlow() const;
    void drawNodePulses() const;
    void drawEmbers() const;
    void drawTitleShimmer() const;
    void drawVignette() const;
    void drawButtonEffects() const;
    void drawFooter() const;
    void drawIntroFade() const;
    void drawInstructions() const;
    void drawLegendItem(int x, int y, int kind, const string& text, float alpha) const;

public:
    static const int ACTION_NONE = 0;
    static const int ACTION_START = 1;
    static const int ACTION_MAP = 2;
    static const int ACTION_SETTINGS = 3;
    static const int ACTION_EXIT = 4;

    MainMenu();
    MainMenu(const MainMenu& other);
    ~MainMenu();

    MainMenu& operator=(const MainMenu& other);

    int update(float deltaTime);
    void draw() const;
    void reset();

    bool isShowingInstructions() const;
    bool isBackgroundLoaded() const;
    int getSelectedButton() const;
};