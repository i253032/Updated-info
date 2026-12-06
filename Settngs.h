#pragma once
#pragma once

#include "raylib.h"

class SettingsScreen
{
private:
    static const int IMAGE_WIDTH = 1672;
    static const int IMAGE_HEIGHT = 941;

    // Tabs
    static const int TAB_COUNT = 4;
    static const int TAB_GENERAL = 0;
    static const int TAB_AUDIO = 1;
    static const int TAB_GRAPHICS = 2;
    static const int TAB_CONTROLS = 3;

    // Bottom buttons
    static const int FOOT_COUNT = 3;
    static const int FOOT_BACK = 0;
    static const int FOOT_APPLY = 1;
    static const int FOOT_RESTORE = 2;

    // Setting indexes (values are stored as ints in draft[] / applied[])
    static const int SETTING_COUNT = 13;
    static const int S_MODE = 0;
    static const int S_RES = 1;
    static const int S_LANG = 2;
    static const int S_MASTER = 3;
    static const int S_MUSIC = 4;
    static const int S_SFX = 5;
    static const int S_MUTE = 6;
    static const int S_FPS = 7;
    static const int S_SHOWFPS = 8;
    static const int S_BRIGHT = 9;
    static const int S_KEY_FULL = 10;
    static const int S_KEY_FPS = 11;
    static const int S_KEY_SHOT = 12;

    // Row kinds
    static const int MAX_ROWS = 4;
    static const int KIND_SELECTOR = 0;
    static const int KIND_DROPDOWN = 1;
    static const int KIND_SLIDER = 2;
    static const int KIND_TOGGLE = 3;
    static const int KIND_KEY = 4;

    static const int MODE_FULLSCREEN = 0;
    static const int MODE_WINDOWED = 1;

    static const int RES_COUNT = 4;
    static const int LANG_COUNT = 3;
    static const int FPS_COUNT = 5;

    static const int EMBER_COUNT = 64;
    static const int SOURCE_COUNT = 4;

    Texture2D background;
    bool textureLoaded;

    Sound tick;
    bool tickLoaded;
    bool ownsAudio;

    int draft[SETTING_COUNT];
    int applied[SETTING_COUNT];

    const char* tabLabels[TAB_COUNT];
    const char* tabTitles[TAB_COUNT];
    const char* footLabels[FOOT_COUNT];

    int rowCount[TAB_COUNT];
    int rowSetting[TAB_COUNT][MAX_ROWS];
    int rowKind[TAB_COUNT][MAX_ROWS];
    const char* rowLabel[TAB_COUNT][MAX_ROWS];

    const char* modeLabels[2];
    const char* resLabels[RES_COUNT];
    int resWidth[RES_COUNT];
    int resHeight[RES_COUNT];
    const char* langLabels[LANG_COUNT];
    const char* fpsLabels[FPS_COUNT];
    int fpsValue[FPS_COUNT];

    // Glow / ember sources in image coordinates
    float sourceX[SOURCE_COUNT];
    float sourceY[SOURCE_COUNT];

    int activeTab;
    int focusRow;
    int hoveredRow;
    int hoveredTab;
    int hoveredFoot;
    int pressedFoot;

    int dragRow;
    int openRow;
    int capturingRow;

    const char* noticeText;
    float noticeTimer;

    float tabHover[TAB_COUNT];
    float footHover[FOOT_COUNT];
    float rowHover[MAX_ROWS];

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
    static int defaultValue(int setting);
    static const char* keyName(int key);

    void loadBackground();
    void unloadBackground();
    void initAudio();
    void releaseAudio();
    void computeLayout();
    void buildLayoutData();
    void resetAnimationState();

    void spawnEmber(int i, bool randomLife);
    void updateEmbers(float deltaTime);

    // Settings data
    void loadDefaults(int* values) const;
    void clampValues(int* values) const;
    void loadFromFile();
    void saveToFile() const;
    bool isDirty() const;
    void applyDisplay(const int* values) const;
    void applyAudio(const int* values) const;
    void applyAll(const int* values) const;
    void playPreview() const;

    // Option helpers
    int optionCount(int setting) const;
    const char* optionLabel(int setting, int index) const;
    int sliderMin(int setting) const;
    int sliderMax(int setting) const;
    bool rowEnabled(int row) const;
    void adjustRow(int row, int direction);
    void toggleRow(int row);
    void setSliderFromMouse(int row, float mouseX);
    void assignKey(int setting, int key);

    // Geometry
    float toX(float imageX) const;
    float toY(float imageY) const;
    Rectangle imageRect(float x, float y, float w, float h) const;
    float rowCenterY(int row) const;
    Rectangle tabRect(int tab) const;
    Rectangle footRect(int index) const;
    Rectangle rowRect(int row) const;
    Rectangle boxRect(int row) const;
    Rectangle selectorBoxRect(int row) const;
    Rectangle leftArrowRect(int row) const;
    Rectangle rightArrowRect(int row) const;
    Rectangle trackRect(int row) const;
    Rectangle toggleRect(int row) const;
    Rectangle dropdownItemRect(int row, int item) const;

    int findTabAt(Vector2 mouse) const;
    int findFootAt(Vector2 mouse) const;
    int findRowAt(Vector2 mouse) const;
    int finish(int action);

    // Drawing
    void drawGlow(float cx, float cy, float radius, Color color, float intensity) const;
    void drawSweep(float cx, float top, float bottom, float width, float slant, Color color) const;
    void drawButtonShape(Rectangle rect, float point, Color color) const;
    void drawButtonOutline(Rectangle rect, float point, float thickness, Color color) const;
    void drawBoxFrame(Rectangle rect, float amount, bool enabled) const;
    void drawArrow(Rectangle rect, bool left, float amount, bool enabled) const;

    void drawIcon(int tab, float cx, float cy, float size, Color color) const;

    void drawBackgroundImage() const;
    void drawFallbackBackground() const;
    void drawAmbient() const;
    void drawTitleShimmer() const;
    void drawCovers() const;
    void drawTabs() const;
    void drawRows() const;
    void drawRowControl(int row, float amount) const;
    void drawDropdownList() const;
    void drawFootEffects() const;
    void drawEmbers() const;
    void drawStatusText() const;
    void drawFooter() const;
    void drawIntroFade() const;

public:
    static const int ACTION_NONE = 0;
    static const int ACTION_BACK = 1;

    SettingsScreen();
    SettingsScreen(const SettingsScreen& other);
    ~SettingsScreen();

    SettingsScreen& operator=(const SettingsScreen& other);

    int update(float deltaTime);
    void draw() const;
    void reset();

    // Call once after InitWindow to apply the saved settings
    void applySaved();

    // Global hotkey actions used by main
    void toggleFullscreenHotkey();
    void toggleShowFpsHotkey();

    bool isCapturingKey() const;
    bool isShowFps() const;
    int getBrightness() const;
    int getKeyFullscreen() const;
    int getKeyShowFps() const;
    int getKeyScreenshot() const;
    int getLanguage() const;
    int getMasterVolume() const;
    int getMusicVolume() const;
    int getSfxVolume() const;
    bool isMuted() const;
    bool isBackgroundLoaded() const;
};