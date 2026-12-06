#include "Settngs.h"
#include "Theme.h"
#include <cmath>
#include <cstdlib>
#include <cstring>

// ============================================================================
//  Palette and small shape helpers for the red / black / silver artwork.
//  (functions only - no global variables)
// ============================================================================

static Color RedMain() { return Color{ 230, 20, 28, 255 }; }
static Color RedBright() { return Color{ 255, 84, 72, 255 }; }
static Color RedDark() { return Color{ 96, 8, 12, 255 }; }
static Color Silver() { return Color{ 190, 194, 202, 255 }; }
static Color SilverDim() { return Color{ 112, 114, 120, 255 }; }
static Color Ink() { return Color{ 245, 245, 247, 255 }; }
static Color InkMuted() { return Color{ 150, 150, 156, 255 }; }
static Color PanelBlack() { return Color{ 6, 5, 5, 255 }; }
static Color BoxFill() { return Color{ 9, 6, 6, 255 }; }

// raylib wants counter-clockwise triangles; this orders the points for us.
static void DrawTriSafe(Vector2 a, Vector2 b, Vector2 c, Color color)
{
    float cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);

    if (cross > 0.0f)
    {
        DrawTriangle(a, c, b, color);
    }
    else
    {
        DrawTriangle(a, b, c, color);
    }
}

// Filled rectangle with chamfered corners (matches the boxes in the artwork).
static void DrawCutFill(Rectangle r, float c, Color color)
{
    float x = r.x;
    float y = r.y;
    float w = r.width;
    float h = r.height;

    DrawRectangle((int)(x + c), (int)y, (int)(w - 2.0f * c), (int)h, color);
    DrawRectangle((int)x, (int)(y + c), (int)c, (int)(h - 2.0f * c), color);
    DrawRectangle((int)(x + w - c), (int)(y + c), (int)c, (int)(h - 2.0f * c), color);

    DrawTriSafe(Vector2{ x, y + c }, Vector2{ x + c, y }, Vector2{ x + c, y + c }, color);
    DrawTriSafe(Vector2{ x + w - c, y }, Vector2{ x + w, y + c }, Vector2{ x + w - c, y + c }, color);
    DrawTriSafe(Vector2{ x, y + h - c }, Vector2{ x + c, y + h - c }, Vector2{ x + c, y + h }, color);
    DrawTriSafe(Vector2{ x + w - c, y + h - c }, Vector2{ x + w, y + h - c }, Vector2{ x + w - c, y + h }, color);
}

static void DrawCutOutline(Rectangle r, float c, float thickness, Color color)
{
    float x = r.x;
    float y = r.y;
    float w = r.width;
    float h = r.height;

    Vector2 p[8] = {
        Vector2{ x + c, y },         Vector2{ x + w - c, y },
        Vector2{ x + w, y + c },     Vector2{ x + w, y + h - c },
        Vector2{ x + w - c, y + h }, Vector2{ x + c, y + h },
        Vector2{ x, y + h - c },     Vector2{ x, y + c }
    };

    for (int i = 0; i < 8; i++)
    {
        DrawLineEx(p[i], p[(i + 1) % 8], thickness, color);
    }
}

static void DrawSunIcon(float cx, float cy, float size, Color color)
{
    DrawCircleV(Vector2{ cx, cy }, size * 0.5f, color);

    for (int i = 0; i < 8; i++)
    {
        float angle = (float)i * PI / 4.0f;
        Vector2 a = Vector2{ cx + cosf(angle) * size * 0.78f, cy + sinf(angle) * size * 0.78f };
        Vector2 b = Vector2{ cx + cosf(angle) * size * 1.08f, cy + sinf(angle) * size * 1.08f };

        DrawLineEx(a, b, size * 0.15f, color);
    }
}

// Drawn with lines so it does not depend on the font having these glyphs.
static void DrawLangIcon(float cx, float cy, float size, Color color)
{
    float t = size * 0.2f;

    DrawLineEx(Vector2{ cx - size * 1.0f, cy + size * 0.8f }, Vector2{ cx - size * 0.5f, cy - size * 0.8f }, t, color);
    DrawLineEx(Vector2{ cx - size * 0.5f, cy - size * 0.8f }, Vector2{ cx, cy + size * 0.8f }, t, color);
    DrawLineEx(Vector2{ cx - size * 0.8f, cy + size * 0.25f }, Vector2{ cx - size * 0.2f, cy + size * 0.25f }, t * 0.8f, color);

    DrawLineEx(Vector2{ cx + size * 0.2f, cy - size * 0.1f }, Vector2{ cx + size * 1.0f, cy - size * 0.1f }, t * 0.8f, color);
    DrawLineEx(Vector2{ cx + size * 0.6f, cy - size * 0.5f }, Vector2{ cx + size * 0.6f, cy - size * 0.1f }, t * 0.8f, color);
    DrawLineEx(Vector2{ cx + size * 0.95f, cy + size * 0.1f }, Vector2{ cx + size * 0.3f, cy + size * 0.85f }, t * 0.8f, color);
    DrawLineEx(Vector2{ cx + size * 0.3f, cy + size * 0.1f }, Vector2{ cx + size * 0.95f, cy + size * 0.85f }, t * 0.8f, color);
}

float SettingsScreen::randomRange(float low, float high)
{
    return low + (high - low) * ((float)rand() / (float)RAND_MAX);
}

float SettingsScreen::clamp01(float value)
{
    if (value < 0.0f)
    {
        return 0.0f;
    }

    if (value > 1.0f)
    {
        return 1.0f;
    }

    return value;
}

int SettingsScreen::defaultValue(int setting)
{
    if (setting == S_MODE)
    {
        return MODE_WINDOWED;
    }

    if (setting == S_RES)
    {
        return 0;
    }

    if (setting == S_LANG)
    {
        return 0;
    }

    if (setting == S_MASTER)
    {
        return 80;
    }

    if (setting == S_MUSIC)
    {
        return 70;
    }

    if (setting == S_SFX)
    {
        return 80;
    }

    if (setting == S_MUTE)
    {
        return 0;
    }

    if (setting == S_FPS)
    {
        return 1;
    }

    if (setting == S_SHOWFPS)
    {
        return 0;
    }

    if (setting == S_BRIGHT)
    {
        return 100;
    }

    if (setting == S_KEY_FULL)
    {
        return KEY_F11;
    }

    if (setting == S_KEY_FPS)
    {
        return KEY_F3;
    }

    return KEY_F12;
}

const char* SettingsScreen::keyName(int key)
{
    if (key >= KEY_A && key <= KEY_Z)
    {
        return TextFormat("%c", 'A' + (key - KEY_A));
    }

    if (key >= KEY_ZERO && key <= KEY_NINE)
    {
        return TextFormat("%c", '0' + (key - KEY_ZERO));
    }

    if (key >= KEY_F1 && key <= KEY_F12)
    {
        return TextFormat("F%d", 1 + (key - KEY_F1));
    }

    if (key >= KEY_KP_0 && key <= KEY_KP_9)
    {
        return TextFormat("Numpad %d", key - KEY_KP_0);
    }

    if (key == KEY_SPACE)
    {
        return "Space";
    }

    if (key == KEY_ENTER)
    {
        return "Enter";
    }

    if (key == KEY_TAB)
    {
        return "Tab";
    }

    if (key == KEY_BACKSPACE)
    {
        return "Backspace";
    }

    if (key == KEY_UP)
    {
        return "Up";
    }

    if (key == KEY_DOWN)
    {
        return "Down";
    }

    if (key == KEY_LEFT)
    {
        return "Left";
    }

    if (key == KEY_RIGHT)
    {
        return "Right";
    }

    if (key == KEY_INSERT)
    {
        return "Insert";
    }

    if (key == KEY_DELETE)
    {
        return "Delete";
    }

    if (key == KEY_HOME)
    {
        return "Home";
    }

    if (key == KEY_END)
    {
        return "End";
    }

    if (key == KEY_PAGE_UP)
    {
        return "Page Up";
    }

    if (key == KEY_PAGE_DOWN)
    {
        return "Page Down";
    }

    if (key == KEY_PRINT_SCREEN)
    {
        return "Print Screen";
    }

    return TextFormat("Key %d", key);
}

SettingsScreen::SettingsScreen()
{
    background = Texture2D{ 0, 0, 0, 0, 0 };
    textureLoaded = false;
    tick = Sound{};
    tickLoaded = false;
    ownsAudio = false;

    activeTab = TAB_GENERAL;
    focusRow = -1;
    hoveredRow = -1;
    hoveredTab = -1;
    hoveredFoot = -1;
    pressedFoot = -1;
    dragRow = -1;
    openRow = -1;
    capturingRow = -1;

    noticeText = 0;
    noticeTimer = 0.0f;

    elapsed = 0.0f;
    introFade = 0.0f;

    scale = 1.0f;
    offsetX = 0.0f;
    offsetY = 0.0f;

    loadBackground();
    initAudio();
    computeLayout();
    buildLayoutData();

    loadDefaults(draft);
    loadFromFile();

    for (int i = 0; i < SETTING_COUNT; i++)
    {
        applied[i] = draft[i];
    }

    resetAnimationState();
}

SettingsScreen::SettingsScreen(const SettingsScreen& other)
{
    background = Texture2D{ 0, 0, 0, 0, 0 };
    textureLoaded = false;
    tick = Sound{};
    tickLoaded = false;
    ownsAudio = false;

    activeTab = other.activeTab;
    focusRow = -1;
    hoveredRow = -1;
    hoveredTab = -1;
    hoveredFoot = -1;
    pressedFoot = -1;
    dragRow = -1;
    openRow = -1;
    capturingRow = -1;

    noticeText = 0;
    noticeTimer = 0.0f;

    elapsed = other.elapsed;
    introFade = other.introFade;

    scale = 1.0f;
    offsetX = 0.0f;
    offsetY = 0.0f;

    loadBackground();
    initAudio();
    computeLayout();
    buildLayoutData();

    for (int i = 0; i < SETTING_COUNT; i++)
    {
        draft[i] = other.draft[i];
        applied[i] = other.applied[i];
    }

    resetAnimationState();
}

SettingsScreen::~SettingsScreen()
{
    unloadBackground();
    releaseAudio();
}

SettingsScreen& SettingsScreen::operator=(const SettingsScreen& other)
{
    if (this != &other)
    {
        for (int i = 0; i < SETTING_COUNT; i++)
        {
            draft[i] = other.draft[i];
            applied[i] = other.applied[i];
        }

        activeTab = other.activeTab;
        focusRow = -1;
        hoveredRow = -1;
        hoveredTab = -1;
        hoveredFoot = -1;
        pressedFoot = -1;
        dragRow = -1;
        openRow = -1;
        capturingRow = -1;
        elapsed = other.elapsed;
        introFade = other.introFade;
    }

    return *this;
}

void SettingsScreen::loadBackground()
{
    if (!IsWindowReady())
    {
        return;
    }

    const char* path = "assets/Settings.png";

    if (!FileExists(path))
    {
        return;
    }

    background = LoadTexture(path);

    if (background.id == 0)
    {
        return;
    }

    GenTextureMipmaps(&background);
    SetTextureFilter(background, TEXTURE_FILTER_TRILINEAR);

    textureLoaded = true;
}

void SettingsScreen::unloadBackground()
{
    if (textureLoaded && IsWindowReady())
    {
        UnloadTexture(background);
    }

    textureLoaded = false;
}

void SettingsScreen::initAudio()
{
    if (!IsWindowReady())
    {
        return;
    }

    if (!IsAudioDeviceReady())
    {
        InitAudioDevice();
        ownsAudio = true;
    }

    if (!IsAudioDeviceReady())
    {
        return;
    }

    // A short generated click sound, used as a preview for the volume sliders
    int sampleRate = 44100;
    int frames = sampleRate / 12;
    short* data = (short*)MemAlloc((unsigned int)frames * (unsigned int)sizeof(short));

    for (int i = 0; i < frames; i++)
    {
        float t = (float)i / (float)sampleRate;
        float envelope = expf(-t * 40.0f);

        data[i] = (short)(sinf(2.0f * PI * 880.0f * t) * envelope * 14000.0f);
    }

    Wave wave = Wave{};
    wave.frameCount = (unsigned int)frames;
    wave.sampleRate = (unsigned int)sampleRate;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = data;

    tick = LoadSoundFromWave(wave);
    UnloadWave(wave);

    tickLoaded = true;
}

void SettingsScreen::releaseAudio()
{
    if (tickLoaded && IsAudioDeviceReady())
    {
        UnloadSound(tick);
    }

    tickLoaded = false;

    if (ownsAudio && IsAudioDeviceReady())
    {
        CloseAudioDevice();
    }

    ownsAudio = false;
}

void SettingsScreen::computeLayout()
{
    float scaleX = (float)Theme::WINDOW_WIDTH / (float)IMAGE_WIDTH;
    float scaleY = (float)Theme::WINDOW_HEIGHT / (float)IMAGE_HEIGHT;

    scale = scaleX;

    if (scaleY > scale)
    {
        scale = scaleY;
    }

    offsetX = ((float)Theme::WINDOW_WIDTH - (float)IMAGE_WIDTH * scale) / 2.0f;
    offsetY = ((float)Theme::WINDOW_HEIGHT - (float)IMAGE_HEIGHT * scale) / 2.0f;
}

void SettingsScreen::buildLayoutData()
{
    tabLabels[TAB_GENERAL] = "General";
    tabLabels[TAB_AUDIO] = "Audio";
    tabLabels[TAB_GRAPHICS] = "Graphics";
    tabLabels[TAB_CONTROLS] = "Controls";

    tabTitles[TAB_GENERAL] = "General Settings";
    tabTitles[TAB_AUDIO] = "Audio Settings";
    tabTitles[TAB_GRAPHICS] = "Graphics Settings";
    tabTitles[TAB_CONTROLS] = "Controls";

    footLabels[FOOT_BACK] = "Back";
    footLabels[FOOT_APPLY] = "Apply";
    footLabels[FOOT_RESTORE] = "Restore Defaults";

    modeLabels[0] = "Fullscreen";
    modeLabels[1] = "Windowed";

    resLabels[0] = "1280 x 720";
    resLabels[1] = "1366 x 768";
    resLabels[2] = "1600 x 900";
    resLabels[3] = "1920 x 1080";

    resWidth[0] = 1280;
    resWidth[1] = 1366;
    resWidth[2] = 1600;
    resWidth[3] = 1920;

    resHeight[0] = 720;
    resHeight[1] = 768;
    resHeight[2] = 900;
    resHeight[3] = 1080;

    langLabels[0] = "English";
    langLabels[1] = "Urdu";
    langLabels[2] = "Hindi";

    fpsLabels[0] = "30 FPS";
    fpsLabels[1] = "60 FPS";
    fpsLabels[2] = "120 FPS";
    fpsLabels[3] = "144 FPS";
    fpsLabels[4] = "Unlimited";

    fpsValue[0] = 30;
    fpsValue[1] = 60;
    fpsValue[2] = 120;
    fpsValue[3] = 144;
    fpsValue[4] = 0;

    for (int t = 0; t < TAB_COUNT; t++)
    {
        rowCount[t] = 0;

        for (int r = 0; r < MAX_ROWS; r++)
        {
            rowSetting[t][r] = 0;
            rowKind[t][r] = KIND_TOGGLE;
            rowLabel[t][r] = "";
        }
    }

    // General
    rowCount[TAB_GENERAL] = 3;
    rowSetting[TAB_GENERAL][0] = S_MODE;
    rowKind[TAB_GENERAL][0] = KIND_SELECTOR;
    rowLabel[TAB_GENERAL][0] = "Screen Mode";
    rowSetting[TAB_GENERAL][1] = S_RES;
    rowKind[TAB_GENERAL][1] = KIND_DROPDOWN;
    rowLabel[TAB_GENERAL][1] = "Resolution";
    rowSetting[TAB_GENERAL][2] = S_LANG;
    rowKind[TAB_GENERAL][2] = KIND_DROPDOWN;
    rowLabel[TAB_GENERAL][2] = "Language";

    // Audio
    rowCount[TAB_AUDIO] = 4;
    rowSetting[TAB_AUDIO][0] = S_MASTER;
    rowKind[TAB_AUDIO][0] = KIND_SLIDER;
    rowLabel[TAB_AUDIO][0] = "Master Volume";
    rowSetting[TAB_AUDIO][1] = S_MUSIC;
    rowKind[TAB_AUDIO][1] = KIND_SLIDER;
    rowLabel[TAB_AUDIO][1] = "Music Volume";
    rowSetting[TAB_AUDIO][2] = S_SFX;
    rowKind[TAB_AUDIO][2] = KIND_SLIDER;
    rowLabel[TAB_AUDIO][2] = "Effects Volume";
    rowSetting[TAB_AUDIO][3] = S_MUTE;
    rowKind[TAB_AUDIO][3] = KIND_TOGGLE;
    rowLabel[TAB_AUDIO][3] = "Mute All";

    // Graphics
    rowCount[TAB_GRAPHICS] = 3;
    rowSetting[TAB_GRAPHICS][0] = S_FPS;
    rowKind[TAB_GRAPHICS][0] = KIND_SELECTOR;
    rowLabel[TAB_GRAPHICS][0] = "Frame Rate Limit";
    rowSetting[TAB_GRAPHICS][1] = S_SHOWFPS;
    rowKind[TAB_GRAPHICS][1] = KIND_TOGGLE;
    rowLabel[TAB_GRAPHICS][1] = "Show FPS Counter";
    rowSetting[TAB_GRAPHICS][2] = S_BRIGHT;
    rowKind[TAB_GRAPHICS][2] = KIND_SLIDER;
    rowLabel[TAB_GRAPHICS][2] = "Brightness";

    // Controls
    rowCount[TAB_CONTROLS] = 3;
    rowSetting[TAB_CONTROLS][0] = S_KEY_FULL;
    rowKind[TAB_CONTROLS][0] = KIND_KEY;
    rowLabel[TAB_CONTROLS][0] = "Toggle Fullscreen";
    rowSetting[TAB_CONTROLS][1] = S_KEY_FPS;
    rowKind[TAB_CONTROLS][1] = KIND_KEY;
    rowLabel[TAB_CONTROLS][1] = "Show / Hide FPS";
    rowSetting[TAB_CONTROLS][2] = S_KEY_SHOT;
    rowKind[TAB_CONTROLS][2] = KIND_KEY;
    rowLabel[TAB_CONTROLS][2] = "Take Screenshot";

    // Light / spark sources in the 1671 x 941 artwork:
    // left pillar light, right pillar light, glowing case, radio screen
    sourceX[0] = 50.0f;
    sourceY[0] = 360.0f;
    sourceX[1] = 1620.0f;
    sourceY[1] = 360.0f;
    sourceX[2] = 62.0f;
    sourceY[2] = 700.0f;
    sourceX[3] = 1583.0f;
    sourceY[3] = 715.0f;
}

void SettingsScreen::resetAnimationState()
{
    for (int i = 0; i < TAB_COUNT; i++)
    {
        tabHover[i] = 0.0f;
    }

    tabHover[activeTab] = 1.0f;

    for (int i = 0; i < FOOT_COUNT; i++)
    {
        footHover[i] = 0.0f;
    }

    for (int i = 0; i < MAX_ROWS; i++)
    {
        rowHover[i] = 0.0f;
    }

    for (int i = 0; i < EMBER_COUNT; i++)
    {
        spawnEmber(i, true);
    }
}

void SettingsScreen::spawnEmber(int i, bool randomLife)
{
    int source = -1;

    if (i < SOURCE_COUNT * 12)
    {
        source = i / 12;
    }

    if (source >= 0)
    {
        emberX[i] = toX(sourceX[source]) + randomRange(-10.0f, 10.0f);
        emberY[i] = toY(sourceY[source]) + randomRange(-10.0f, 6.0f);
        emberSpeed[i] = randomRange(26.0f, 58.0f);
        emberSway[i] = randomRange(5.0f, 15.0f);
        emberSize[i] = randomRange(1.0f, 2.4f);
        emberMaxLife[i] = randomRange(2.0f, 4.2f);
    }
    else
    {
        emberX[i] = randomRange(0.0f, (float)Theme::WINDOW_WIDTH);
        emberY[i] = randomRange((float)Theme::WINDOW_HEIGHT * 0.5f, (float)Theme::WINDOW_HEIGHT);
        emberSpeed[i] = randomRange(10.0f, 30.0f);
        emberSway[i] = randomRange(8.0f, 22.0f);
        emberSize[i] = randomRange(0.9f, 2.0f);
        emberMaxLife[i] = randomRange(5.0f, 10.0f);
    }

    emberLife[i] = 0.0f;

    if (randomLife)
    {
        emberLife[i] = randomRange(0.0f, emberMaxLife[i]);
    }
}

void SettingsScreen::updateEmbers(float deltaTime)
{
    for (int i = 0; i < EMBER_COUNT; i++)
    {
        emberLife[i] = emberLife[i] + deltaTime;
        emberY[i] = emberY[i] - emberSpeed[i] * deltaTime;

        if (emberLife[i] >= emberMaxLife[i])
        {
            spawnEmber(i, false);
        }
    }
}

// ---------------------------------------------------------------- settings data

void SettingsScreen::loadDefaults(int* values) const
{
    for (int i = 0; i < SETTING_COUNT; i++)
    {
        values[i] = defaultValue(i);
    }
}

void SettingsScreen::clampValues(int* values) const
{
    if (values[S_MODE] < 0 || values[S_MODE] > 1)
    {
        values[S_MODE] = defaultValue(S_MODE);
    }

    if (values[S_RES] < 0 || values[S_RES] >= RES_COUNT)
    {
        values[S_RES] = defaultValue(S_RES);
    }

    if (values[S_LANG] < 0 || values[S_LANG] >= LANG_COUNT)
    {
        values[S_LANG] = defaultValue(S_LANG);
    }

    for (int i = S_MASTER; i <= S_SFX; i++)
    {
        if (values[i] < 0)
        {
            values[i] = 0;
        }

        if (values[i] > 100)
        {
            values[i] = 100;
        }
    }

    if (values[S_MUTE] < 0 || values[S_MUTE] > 1)
    {
        values[S_MUTE] = 0;
    }

    if (values[S_FPS] < 0 || values[S_FPS] >= FPS_COUNT)
    {
        values[S_FPS] = defaultValue(S_FPS);
    }

    if (values[S_SHOWFPS] < 0 || values[S_SHOWFPS] > 1)
    {
        values[S_SHOWFPS] = 0;
    }

    if (values[S_BRIGHT] < 50)
    {
        values[S_BRIGHT] = 50;
    }

    if (values[S_BRIGHT] > 150)
    {
        values[S_BRIGHT] = 150;
    }

    for (int i = S_KEY_FULL; i <= S_KEY_SHOT; i++)
    {
        if (values[i] <= 0 || values[i] == KEY_ESCAPE)
        {
            values[i] = defaultValue(i);
        }
    }
}

void SettingsScreen::loadFromFile()
{
    if (!FileExists("settings.cfg"))
    {
        return;
    }

    char* text = LoadFileText("settings.cfg");

    if (text == 0)
    {
        return;
    }

    int lineCount = 0;
    char** lines = TextSplit(text, '\n', &lineCount);

    if (lineCount < SETTING_COUNT + 1 || strncmp(lines[0], "VHSET1", 6) != 0)
    {
        UnloadFileText(text);
        return;
    }

    int values[SETTING_COUNT] = { 0 };

    for (int i = 0; i < SETTING_COUNT; i++)
    {
        values[i] = TextToInteger(lines[i + 1]);
    }

    UnloadFileText(text);

    clampValues(values);

    for (int i = 0; i < SETTING_COUNT; i++)
    {
        draft[i] = values[i];
    }
}

void SettingsScreen::saveToFile() const
{
    char buffer[256] = { 0 };
    int position = 0;

    TextAppend(buffer, "VHSET1\n", &position);

    for (int i = 0; i < SETTING_COUNT; i++)
    {
        TextAppend(buffer, TextFormat("%d\n", applied[i]), &position);
    }

    SaveFileText("settings.cfg", buffer);
}

bool SettingsScreen::isDirty() const
{
    for (int i = 0; i < SETTING_COUNT; i++)
    {
        if (draft[i] != applied[i])
        {
            return true;
        }
    }

    return false;
}

void SettingsScreen::applyDisplay(const int* values) const
{
    if (!IsWindowReady())
    {
        return;
    }

    if (values[S_MODE] == MODE_FULLSCREEN)
    {
        if (!IsWindowFullscreen())
        {
            ToggleFullscreen();
        }

        return;
    }

    if (IsWindowFullscreen())
    {
        ToggleFullscreen();
    }

    int monitor = GetCurrentMonitor();
    int monitorW = GetMonitorWidth(monitor);
    int monitorH = GetMonitorHeight(monitor);

    int w = resWidth[values[S_RES]];
    int h = resHeight[values[S_RES]];

    if (monitorW > 0 && w > monitorW)
    {
        w = monitorW;
    }

    if (monitorH > 0 && h > monitorH)
    {
        h = monitorH;
    }

    if (GetScreenWidth() != w || GetScreenHeight() != h)
    {
        SetWindowSize(w, h);
    }

    if (monitorW > 0 && monitorH > 0)
    {
        Vector2 monitorPos = GetMonitorPosition(monitor);

        SetWindowPosition(
            (int)monitorPos.x + (monitorW - w) / 2,
            (int)monitorPos.y + (monitorH - h) / 2);
    }
}

void SettingsScreen::applyAudio(const int* values) const
{
    if (!IsAudioDeviceReady())
    {
        return;
    }

    float volume = (float)values[S_MASTER] / 100.0f;

    if (values[S_MUTE] == 1)
    {
        volume = 0.0f;
    }

    SetMasterVolume(volume);
}

void SettingsScreen::applyAll(const int* values) const
{
    applyDisplay(values);
    SetTargetFPS(fpsValue[values[S_FPS]]);
    applyAudio(values);
}

void SettingsScreen::playPreview() const
{
    if (!tickLoaded || !IsAudioDeviceReady())
    {
        return;
    }

    float master = (float)draft[S_MASTER] / 100.0f;

    if (draft[S_MUTE] == 1)
    {
        master = 0.0f;
    }

    SetMasterVolume(master);
    SetSoundVolume(tick, (float)draft[S_SFX] / 100.0f);
    PlaySound(tick);
}

// ---------------------------------------------------------------- option helpers

int SettingsScreen::optionCount(int setting) const
{
    if (setting == S_MODE)
    {
        return 2;
    }

    if (setting == S_RES)
    {
        return RES_COUNT;
    }

    if (setting == S_LANG)
    {
        return LANG_COUNT;
    }

    if (setting == S_FPS)
    {
        return FPS_COUNT;
    }

    return 1;
}

const char* SettingsScreen::optionLabel(int setting, int index) const
{
    if (setting == S_MODE)
    {
        return modeLabels[index];
    }

    if (setting == S_RES)
    {
        return resLabels[index];
    }

    if (setting == S_LANG)
    {
        return langLabels[index];
    }

    if (setting == S_FPS)
    {
        return fpsLabels[index];
    }

    return "";
}

int SettingsScreen::sliderMin(int setting) const
{
    if (setting == S_BRIGHT)
    {
        return 50;
    }

    return 0;
}

int SettingsScreen::sliderMax(int setting) const
{
    if (setting == S_BRIGHT)
    {
        return 150;
    }

    return 100;
}

bool SettingsScreen::rowEnabled(int row) const
{
    int setting = rowSetting[activeTab][row];

    if (setting == S_RES)
    {
        return draft[S_MODE] == MODE_WINDOWED;
    }

    return true;
}

void SettingsScreen::adjustRow(int row, int direction)
{
    if (row < 0 || row >= rowCount[activeTab] || !rowEnabled(row))
    {
        return;
    }

    int setting = rowSetting[activeTab][row];
    int kind = rowKind[activeTab][row];

    if (kind == KIND_SELECTOR || kind == KIND_DROPDOWN)
    {
        int n = optionCount(setting);

        draft[setting] = (draft[setting] + direction + n) % n;
    }

    if (kind == KIND_SLIDER)
    {
        int value = draft[setting] + direction * 5;

        if (value < sliderMin(setting))
        {
            value = sliderMin(setting);
        }

        if (value > sliderMax(setting))
        {
            value = sliderMax(setting);
        }

        draft[setting] = value;
        playPreview();
    }

    if (kind == KIND_TOGGLE)
    {
        toggleRow(row);
    }
}

void SettingsScreen::toggleRow(int row)
{
    int setting = rowSetting[activeTab][row];

    draft[setting] = 1 - draft[setting];

    if (setting == S_MUTE)
    {
        playPreview();
    }
}

void SettingsScreen::setSliderFromMouse(int row, float mouseX)
{
    int setting = rowSetting[activeTab][row];
    Rectangle track = trackRect(row);

    float fraction = clamp01((mouseX - track.x) / track.width);
    int low = sliderMin(setting);
    int high = sliderMax(setting);

    int steps = (int)(fraction * (float)(high - low) / 5.0f + 0.5f);

    draft[setting] = low + steps * 5;
}

void SettingsScreen::assignKey(int setting, int key)
{
    for (int i = S_KEY_FULL; i <= S_KEY_SHOT; i++)
    {
        if (i != setting && draft[i] == key)
        {
            draft[i] = draft[setting];
        }
    }

    draft[setting] = key;
}

// ---------------------------------------------------------------- geometry
//
// All numbers below are pixel positions in the 1671 x 941 artwork
// (assets/Settings.png). IMAGE_WIDTH / IMAGE_HEIGHT must be 1671 / 941.

float SettingsScreen::toX(float imageX) const
{
    return offsetX + imageX * scale;
}

float SettingsScreen::toY(float imageY) const
{
    return offsetY + imageY * scale;
}

Rectangle SettingsScreen::imageRect(float x, float y, float w, float h) const
{
    return Rectangle{ toX(x), toY(y), w * scale, h * scale };
}

float SettingsScreen::rowCenterY(int row) const
{
    return 369.0f + 82.5f * (float)row;
}

Rectangle SettingsScreen::tabRect(int tab) const
{
    return imageRect(213.0f, 309.0f + 90.3f * (float)tab, 309.0f, 77.0f);
}

Rectangle SettingsScreen::footRect(int index) const
{
    if (index == FOOT_BACK)
    {
        return imageRect(294.0f, 760.0f, 304.0f, 82.0f);
    }

    if (index == FOOT_APPLY)
    {
        return imageRect(655.0f, 760.0f, 346.0f, 82.0f);
    }

    return imageRect(1034.0f, 760.0f, 344.0f, 82.0f);
}

Rectangle SettingsScreen::rowRect(int row) const
{
    return imageRect(600.0f, rowCenterY(row) - 39.0f, 830.0f, 78.0f);
}

Rectangle SettingsScreen::boxRect(int row) const
{
    return imageRect(1091.0f, rowCenterY(row) - 25.0f, 314.0f, 50.0f);
}

Rectangle SettingsScreen::selectorBoxRect(int row) const
{
    return imageRect(1091.0f, rowCenterY(row) - 25.0f, 265.0f, 50.0f);
}

Rectangle SettingsScreen::leftArrowRect(int row) const
{
    return imageRect(1026.0f, rowCenterY(row) - 25.0f, 54.0f, 50.0f);
}

Rectangle SettingsScreen::rightArrowRect(int row) const
{
    return imageRect(1364.0f, rowCenterY(row) - 25.0f, 54.0f, 50.0f);
}

Rectangle SettingsScreen::trackRect(int row) const
{
    return imageRect(1000.0f, rowCenterY(row) - 18.0f, 300.0f, 36.0f);
}

Rectangle SettingsScreen::toggleRect(int row) const
{
    return imageRect(1313.0f, rowCenterY(row) - 22.0f, 92.0f, 44.0f);
}

Rectangle SettingsScreen::dropdownItemRect(int row, int item) const
{
    return imageRect(1091.0f, rowCenterY(row) + 28.0f + 48.0f * (float)item, 314.0f, 48.0f);
}

int SettingsScreen::findTabAt(Vector2 mouse) const
{
    for (int i = 0; i < TAB_COUNT; i++)
    {
        if (CheckCollisionPointRec(mouse, tabRect(i)))
        {
            return i;
        }
    }

    return -1;
}

int SettingsScreen::findFootAt(Vector2 mouse) const
{
    for (int i = 0; i < FOOT_COUNT; i++)
    {
        if (CheckCollisionPointRec(mouse, footRect(i)))
        {
            return i;
        }
    }

    return -1;
}

int SettingsScreen::findRowAt(Vector2 mouse) const
{
    for (int r = 0; r < rowCount[activeTab]; r++)
    {
        if (CheckCollisionPointRec(mouse, rowRect(r)))
        {
            return r;
        }
    }

    return -1;
}

int SettingsScreen::finish(int action)
{
    if (action != ACTION_NONE)
    {
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    }

    return action;
}

// ---------------------------------------------------------------- update

int SettingsScreen::update(float deltaTime)
{
    elapsed = elapsed + deltaTime;
    introFade = clamp01(elapsed / 0.8f);

    updateEmbers(deltaTime);

    if (noticeTimer > 0.0f)
    {
        noticeTimer = noticeTimer - deltaTime;

        if (noticeTimer < 0.0f)
        {
            noticeTimer = 0.0f;
        }
    }

    Vector2 mouse = GetMousePosition();
    bool pressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    bool down = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    bool released = IsMouseButtonReleased(MOUSE_BUTTON_LEFT);

    int action = ACTION_NONE;
    bool handCursor = false;

    hoveredTab = -1;
    hoveredFoot = -1;
    hoveredRow = -1;

    if (capturingRow >= 0)
    {
        // Waiting for a key to bind
        if (pressed)
        {
            capturingRow = -1;
        }
        else
        {
            int key = GetKeyPressed();

            if (key == KEY_ESCAPE)
            {
                capturingRow = -1;
            }
            else
            {
                if (key > 0)
                {
                    assignKey(rowSetting[activeTab][capturingRow], key);
                    capturingRow = -1;
                }
            }
        }
    }
    else
    {
        if (openRow >= 0)
        {
            // An open dropdown list takes all input
            int setting = rowSetting[activeTab][openRow];
            int hit = -1;

            for (int k = 0; k < optionCount(setting); k++)
            {
                if (CheckCollisionPointRec(mouse, dropdownItemRect(openRow, k)))
                {
                    hit = k;
                }
            }

            if (hit >= 0)
            {
                handCursor = true;
            }

            if (pressed)
            {
                if (hit >= 0)
                {
                    draft[setting] = hit;
                }

                openRow = -1;
            }

            if (IsKeyPressed(KEY_ESCAPE))
            {
                openRow = -1;
            }
        }
        else
        {
            hoveredTab = findTabAt(mouse);
            hoveredFoot = findFootAt(mouse);

            if (hoveredTab < 0 && hoveredFoot < 0)
            {
                hoveredRow = findRowAt(mouse);
            }

            if (hoveredTab >= 0 || hoveredFoot >= 0)
            {
                handCursor = true;
            }

            if (hoveredRow >= 0 && rowEnabled(hoveredRow))
            {
                handCursor = true;
            }

            // ---- keyboard
            if (IsKeyPressed(KEY_TAB))
            {
                int step = 1;

                if (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT))
                {
                    step = -1;
                }

                activeTab = (activeTab + step + TAB_COUNT) % TAB_COUNT;
                focusRow = -1;
            }

            if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))
            {
                focusRow = focusRow + 1;

                if (focusRow >= rowCount[activeTab])
                {
                    focusRow = 0;
                }
            }

            if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))
            {
                focusRow = focusRow - 1;

                if (focusRow < 0)
                {
                    focusRow = rowCount[activeTab] - 1;
                }
            }

            if (focusRow >= 0)
            {
                if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A))
                {
                    adjustRow(focusRow, -1);
                }

                if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D))
                {
                    adjustRow(focusRow, 1);
                }
            }

            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))
            {
                if (focusRow < 0)
                {
                    action = ACTION_NONE;
                    hoveredFoot = FOOT_APPLY;
                    released = true;
                }
                else
                {
                    int kind = rowKind[activeTab][focusRow];

                    if (kind == KIND_KEY)
                    {
                        capturingRow = focusRow;

                        while (GetKeyPressed() > 0)
                        {
                        }
                    }
                    else
                    {
                        if (kind == KIND_TOGGLE)
                        {
                            toggleRow(focusRow);
                        }
                        else
                        {
                            if (kind != KIND_SLIDER)
                            {
                                adjustRow(focusRow, 1);
                            }
                        }
                    }
                }
            }

            // ---- mouse press
            if (pressed)
            {
                if (hoveredTab >= 0)
                {
                    activeTab = hoveredTab;
                    focusRow = -1;
                }

                if (hoveredFoot >= 0)
                {
                    pressedFoot = hoveredFoot;
                }

                if (hoveredRow >= 0 && rowEnabled(hoveredRow))
                {
                    int row = hoveredRow;
                    int kind = rowKind[activeTab][row];

                    focusRow = row;

                    if (kind == KIND_SELECTOR)
                    {
                        if (CheckCollisionPointRec(mouse, leftArrowRect(row)))
                        {
                            adjustRow(row, -1);
                        }
                        else
                        {
                            if (CheckCollisionPointRec(mouse, rightArrowRect(row)) || CheckCollisionPointRec(mouse, selectorBoxRect(row)))
                            {
                                adjustRow(row, 1);
                            }
                        }
                    }

                    if (kind == KIND_DROPDOWN)
                    {
                        if (CheckCollisionPointRec(mouse, boxRect(row)))
                        {
                            openRow = row;
                        }
                    }

                    if (kind == KIND_SLIDER)
                    {
                        if (mouse.x >= trackRect(row).x - 12.0f * scale)
                        {
                            dragRow = row;
                            setSliderFromMouse(row, mouse.x);
                        }
                    }

                    if (kind == KIND_TOGGLE)
                    {
                        toggleRow(row);
                    }

                    if (kind == KIND_KEY)
                    {
                        if (CheckCollisionPointRec(mouse, boxRect(row)))
                        {
                            capturingRow = row;

                            while (GetKeyPressed() > 0)
                            {
                            }
                        }
                    }
                }
            }

            // ---- slider dragging
            if (dragRow >= 0)
            {
                if (down)
                {
                    setSliderFromMouse(dragRow, mouse.x);
                    handCursor = true;
                }

                if (released || !down)
                {
                    dragRow = -1;
                    playPreview();
                }
            }

            // ---- bottom buttons
            if (released && hoveredFoot >= 0)
            {
                if (hoveredFoot == FOOT_BACK)
                {
                    applyAudio(applied);
                    action = ACTION_BACK;
                }

                if (hoveredFoot == FOOT_APPLY)
                {
                    for (int i = 0; i < SETTING_COUNT; i++)
                    {
                        applied[i] = draft[i];
                    }

                    applyAll(applied);
                    saveToFile();
                    playPreview();

                    noticeText = "Settings applied and saved";
                    noticeTimer = 2.2f;
                }

                if (hoveredFoot == FOOT_RESTORE)
                {
                    loadDefaults(draft);

                    noticeText = "Defaults restored - press Apply to keep them";
                    noticeTimer = 2.6f;
                }
            }

            if (!down)
            {
                pressedFoot = -1;
            }

            if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE))
            {
                applyAudio(applied);
                action = ACTION_BACK;
            }
        }
    }

    if (handCursor)
    {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    }
    else
    {
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    }

    // ---- smooth hover amounts
    float blend = clamp01(10.0f * deltaTime);

    for (int i = 0; i < TAB_COUNT; i++)
    {
        float target = 0.0f;

        if (i == activeTab)
        {
            target = 1.0f;
        }
        else
        {
            if (i == hoveredTab)
            {
                target = 0.55f;
            }
        }

        tabHover[i] = tabHover[i] + (target - tabHover[i]) * blend;
    }

    for (int i = 0; i < FOOT_COUNT; i++)
    {
        float target = 0.0f;

        if (i == hoveredFoot)
        {
            target = 1.0f;
        }

        footHover[i] = footHover[i] + (target - footHover[i]) * blend;
    }

    for (int i = 0; i < MAX_ROWS; i++)
    {
        float target = 0.0f;

        if (i == hoveredRow || i == focusRow || i == dragRow)
        {
            target = 1.0f;
        }

        rowHover[i] = rowHover[i] + (target - rowHover[i]) * blend;
    }

    return finish(action);
}

void SettingsScreen::reset()
{
    for (int i = 0; i < SETTING_COUNT; i++)
    {
        draft[i] = applied[i];
    }

    activeTab = TAB_GENERAL;
    focusRow = -1;
    hoveredRow = -1;
    hoveredTab = -1;
    hoveredFoot = -1;
    pressedFoot = -1;
    dragRow = -1;
    openRow = -1;
    capturingRow = -1;

    noticeText = 0;
    noticeTimer = 0.0f;

    elapsed = 0.0f;
    introFade = 0.0f;

    SetMouseCursor(MOUSE_CURSOR_DEFAULT);

    resetAnimationState();
}

void SettingsScreen::applySaved()
{
    applyAll(applied);
}

void SettingsScreen::toggleFullscreenHotkey()
{
    int mode = 1 - applied[S_MODE];

    applied[S_MODE] = mode;
    draft[S_MODE] = mode;

    applyDisplay(applied);
    saveToFile();
}

void SettingsScreen::toggleShowFpsHotkey()
{
    int value = 1 - applied[S_SHOWFPS];

    applied[S_SHOWFPS] = value;
    draft[S_SHOWFPS] = value;

    saveToFile();
}

bool SettingsScreen::isCapturingKey() const
{
    return capturingRow >= 0;
}

bool SettingsScreen::isShowFps() const
{
    return applied[S_SHOWFPS] == 1;
}

int SettingsScreen::getBrightness() const
{
    return applied[S_BRIGHT];
}

int SettingsScreen::getKeyFullscreen() const
{
    return applied[S_KEY_FULL];
}

int SettingsScreen::getKeyShowFps() const
{
    return applied[S_KEY_FPS];
}

int SettingsScreen::getKeyScreenshot() const
{
    return applied[S_KEY_SHOT];
}

int SettingsScreen::getLanguage() const
{
    return applied[S_LANG];
}

int SettingsScreen::getMasterVolume() const
{
    return applied[S_MASTER];
}

int SettingsScreen::getMusicVolume() const
{
    return applied[S_MUSIC];
}

int SettingsScreen::getSfxVolume() const
{
    return applied[S_SFX];
}

bool SettingsScreen::isMuted() const
{
    return applied[S_MUTE] == 1;
}

bool SettingsScreen::isBackgroundLoaded() const
{
    return textureLoaded;
}

// ---------------------------------------------------------------- drawing helpers

void SettingsScreen::drawGlow(float cx, float cy, float radius, Color color, float intensity) const
{
    int layers = 8;

    for (int i = 0; i < layers; i++)
    {
        float t = (float)i / (float)layers;
        float r = radius * (1.0f - t);

        DrawCircleV(Vector2{ cx, cy }, r, Theme::withAlpha(color, intensity * 0.12f));
    }
}

void SettingsScreen::drawSweep(float cx, float top, float bottom, float width, float slant, Color color) const
{
    Vector2 topLeft = Vector2{ cx + slant - width / 2.0f, top };
    Vector2 topRight = Vector2{ cx + slant + width / 2.0f, top };
    Vector2 bottomLeft = Vector2{ cx - slant - width / 2.0f, bottom };
    Vector2 bottomRight = Vector2{ cx - slant + width / 2.0f, bottom };

    DrawTriangle(topLeft, bottomLeft, bottomRight, color);
    DrawTriangle(topLeft, bottomRight, topRight, color);
}

void SettingsScreen::drawButtonShape(Rectangle rect, float point, Color color) const
{
    float midY = rect.y + rect.height / 2.0f;

    DrawRectangle(
        (int)(rect.x + point),
        (int)rect.y,
        (int)(rect.width - point * 2.0f),
        (int)rect.height,
        color);

    DrawTriangle(
        Vector2{ rect.x + point, rect.y },
        Vector2{ rect.x, midY },
        Vector2{ rect.x + point, rect.y + rect.height },
        color);

    DrawTriangle(
        Vector2{ rect.x + rect.width - point, rect.y },
        Vector2{ rect.x + rect.width - point, rect.y + rect.height },
        Vector2{ rect.x + rect.width, midY },
        color);
}

void SettingsScreen::drawButtonOutline(Rectangle rect, float point, float thickness, Color color) const
{
    float midY = rect.y + rect.height / 2.0f;
    float right = rect.x + rect.width;
    float bottom = rect.y + rect.height;

    Vector2 p0 = Vector2{ rect.x + point, rect.y };
    Vector2 p1 = Vector2{ right - point, rect.y };
    Vector2 p2 = Vector2{ right, midY };
    Vector2 p3 = Vector2{ right - point, bottom };
    Vector2 p4 = Vector2{ rect.x + point, bottom };
    Vector2 p5 = Vector2{ rect.x, midY };

    DrawLineEx(p0, p1, thickness, color);
    DrawLineEx(p1, p2, thickness, color);
    DrawLineEx(p2, p3, thickness, color);
    DrawLineEx(p3, p4, thickness, color);
    DrawLineEx(p4, p5, thickness, color);
    DrawLineEx(p5, p0, thickness, color);
}

// Chamfered dark box with a silver border that turns red when hovered.
void SettingsScreen::drawBoxFrame(Rectangle rect, float amount, bool enabled) const
{
    float fade = 1.0f;
    float cut = 9.0f * scale;

    if (!enabled)
    {
        fade = 0.4f;
    }

    Color fill = BoxFill();
    fill.a = (unsigned char)(240.0f * fade + 25.0f * (1.0f - fade));

    DrawCutFill(rect, cut, fill);

    if (amount > 0.01f && enabled)
    {
        BeginBlendMode(BLEND_ADDITIVE);
        DrawCutFill(rect, cut, Theme::withAlpha(RedMain(), amount * 0.14f));
        EndBlendMode();
    }

    Color border = Theme::mix(Silver(), RedBright(), amount);

    DrawCutOutline(rect, cut, 2.0f, Theme::withAlpha(border, fade));
}

// Red chevron arrows, like the artwork's selector arrows.
void SettingsScreen::drawArrow(Rectangle rect, bool left, float amount, bool enabled) const
{
    float cx = rect.x + rect.width / 2.0f;
    float cy = rect.y + rect.height / 2.0f;
    float s = 12.0f * scale;
    float nudge = amount * 2.5f * sinf(elapsed * 9.0f);

    if (left)
    {
        cx = cx - nudge;
    }
    else
    {
        cx = cx + nudge;
    }

    Color color = Theme::mix(RedMain(), RedBright(), amount);

    if (!enabled)
    {
        color = Theme::withAlpha(color, 0.35f);
    }
    else
    {
        BeginBlendMode(BLEND_ADDITIVE);
        drawGlow(cx, cy, 20.0f * scale, RedMain(), 0.25f + 0.55f * amount);
        EndBlendMode();
    }

    float thick = 4.0f * scale;

    if (left)
    {
        DrawLineEx(Vector2{ cx + s * 0.5f, cy - s }, Vector2{ cx - s * 0.5f, cy }, thick, color);
        DrawLineEx(Vector2{ cx - s * 0.5f, cy }, Vector2{ cx + s * 0.5f, cy + s }, thick, color);
    }
    else
    {
        DrawLineEx(Vector2{ cx - s * 0.5f, cy - s }, Vector2{ cx + s * 0.5f, cy }, thick, color);
        DrawLineEx(Vector2{ cx + s * 0.5f, cy }, Vector2{ cx - s * 0.5f, cy + s }, thick, color);
    }
}

void SettingsScreen::drawIcon(int tab, float cx, float cy, float size, Color color) const
{
    Color dark = Color{ 8, 6, 6, 255 };

    if (tab == TAB_GENERAL)
    {
        for (int i = 0; i < 8; i++)
        {
            float angle = (float)i * PI / 4.0f;
            Vector2 a = Vector2{ cx + cosf(angle) * size * 0.6f, cy + sinf(angle) * size * 0.6f };
            Vector2 b = Vector2{ cx + cosf(angle) * size * 1.0f, cy + sinf(angle) * size * 1.0f };

            DrawLineEx(a, b, size * 0.38f, color);
        }

        DrawCircleV(Vector2{ cx, cy }, size * 0.78f, color);
        DrawCircleV(Vector2{ cx, cy }, size * 0.32f, dark);
    }

    if (tab == TAB_AUDIO)
    {
        DrawRectangle((int)(cx - size * 0.95f), (int)(cy - size * 0.35f), (int)(size * 0.5f), (int)(size * 0.7f), color);

        DrawTriangle(
            Vector2{ cx - size * 0.5f, cy - size * 0.35f },
            Vector2{ cx - size * 0.5f, cy + size * 0.35f },
            Vector2{ cx + size * 0.1f, cy + size * 0.85f },
            color);

        DrawTriangle(
            Vector2{ cx - size * 0.5f, cy - size * 0.35f },
            Vector2{ cx + size * 0.1f, cy + size * 0.85f },
            Vector2{ cx + size * 0.1f, cy - size * 0.85f },
            color);

        DrawRing(Vector2{ cx + size * 0.1f, cy }, size * 0.55f, size * 0.75f, -45.0f, 45.0f, 16, color);
        DrawRing(Vector2{ cx + size * 0.1f, cy }, size * 0.95f, size * 1.15f, -45.0f, 45.0f, 16, color);
    }

    if (tab == TAB_GRAPHICS)
    {
        Rectangle screen = Rectangle{ cx - size * 1.05f, cy - size * 0.85f, size * 2.1f, size * 1.45f };

        DrawRectangleLinesEx(screen, size * 0.22f, color);
        DrawRectangle((int)(cx - size * 0.12f), (int)(cy + size * 0.6f), (int)(size * 0.24f), (int)(size * 0.3f), color);
        DrawRectangle((int)(cx - size * 0.6f), (int)(cy + size * 0.85f), (int)(size * 1.2f), (int)(size * 0.2f), color);
    }

    if (tab == TAB_CONTROLS)
    {
        Rectangle body = Rectangle{ cx - size * 1.15f, cy - size * 0.55f, size * 2.3f, size * 1.2f };

        DrawRectangleRounded(body, 0.7f, 8, color);

        DrawRectangle((int)(cx - size * 0.72f), (int)(cy - size * 0.1f), (int)(size * 0.6f), (int)(size * 0.2f), dark);
        DrawRectangle((int)(cx - size * 0.52f), (int)(cy - size * 0.3f), (int)(size * 0.2f), (int)(size * 0.6f), dark);

        DrawCircleV(Vector2{ cx + size * 0.45f, cy - size * 0.05f }, size * 0.13f, dark);
        DrawCircleV(Vector2{ cx + size * 0.8f, cy + size * 0.12f }, size * 0.13f, dark);
    }
}

// ---------------------------------------------------------------- drawing

void SettingsScreen::drawBackgroundImage() const
{
    Rectangle source = Rectangle{ 0.0f, 0.0f, (float)background.width, (float)background.height };
    Rectangle target = Rectangle{
        offsetX,
        offsetY,
        (float)IMAGE_WIDTH * scale,
        (float)IMAGE_HEIGHT * scale };

    DrawTexturePro(background, source, target, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
}

// Used only when assets/Settings.png is missing: draws a plain version of the
// panel, the divider, the tabs and the bottom buttons so the screen still works.
void SettingsScreen::drawFallbackBackground() const
{
    DrawRectangleGradientV(
        0,
        0,
        Theme::WINDOW_WIDTH,
        Theme::WINDOW_HEIGHT,
        Color{ 22, 6, 8, 255 },
        Color{ 4, 3, 3, 255 });

    DrawText("SETTINGS", 520, 50, Theme::FONT_SUBTITLE + 16, Silver());
    DrawText("Missing asset: assets/Settings.png", 400, 110, Theme::FONT_SMALL, RedBright());

    Rectangle panel = imageRect(160.0f, 228.0f, 1350.0f, 502.0f);
    Rectangle inner = imageRect(188.0f, 252.0f, 1294.0f, 456.0f);

    DrawRectangleRec(panel, PanelBlack());
    DrawRectangleLinesEx(panel, 3.0f, Silver());
    DrawRectangleLinesEx(inner, 1.5f, RedMain());

    DrawLineEx(
        Vector2{ toX(545.0f), toY(290.0f) },
        Vector2{ toX(545.0f), toY(669.0f) },
        2.0f,
        SilverDim());

    for (int i = 0; i < TAB_COUNT; i++)
    {
        Rectangle rect = tabRect(i);
        float point = 16.0f * scale;
        int fontSize = Theme::FONT_BODY + 4;

        drawButtonShape(rect, point, Color{ 14, 8, 8, 255 });
        drawButtonOutline(rect, point, 2.0f, SilverDim());

        DrawText(
            tabLabels[i],
            (int)toX(346.0f),
            (int)(rect.y + (rect.height - (float)fontSize) / 2.0f),
            fontSize,
            Ink());
    }

    for (int i = 0; i < FOOT_COUNT; i++)
    {
        Rectangle rect = footRect(i);
        float point = 30.0f * scale;

        drawButtonShape(rect, point, RedDark());
        drawButtonOutline(rect, point, 2.0f, Silver());

        int fontSize = Theme::FONT_BUTTON - 2;
        int width = MeasureText(footLabels[i], fontSize);

        DrawText(
            footLabels[i],
            (int)(rect.x + (rect.width - (float)width) / 2.0f),
            (int)(rect.y + (rect.height - (float)fontSize) / 2.0f),
            fontSize,
            Ink());
    }
}

void SettingsScreen::drawAmbient() const
{
    for (int i = 0; i < SOURCE_COUNT; i++)
    {
        float phase = (float)i * 1.9f;

        float flicker = 0.65f
            + 0.20f * sinf(elapsed * 13.0f + phase)
            + 0.15f * sinf(elapsed * 23.7f + phase * 2.3f);

        drawGlow(toX(sourceX[i]), toY(sourceY[i]), 75.0f * scale, Color{ 255, 30, 24, 255 }, 0.45f * flicker);
        drawGlow(toX(sourceX[i]), toY(sourceY[i]), 22.0f * scale, Color{ 255, 150, 130, 255 }, 0.80f * flicker);
    }
}

// A light streak that glides across the SETTINGS banner every few seconds.
void SettingsScreen::drawTitleShimmer() const
{
    float period = 7.0f;
    float duration = 1.7f;

    float progress = fmodf(elapsed, period) / duration;

    if (progress > 1.0f)
    {
        return;
    }

    float left = toX(560.0f);
    float top = toY(125.0f);
    float width = 560.0f * scale;
    float height = 72.0f * scale;

    float cx = left - 60.0f * scale + progress * (width + 120.0f * scale);
    float slant = 24.0f * scale;

    BeginScissorMode((int)left, (int)top, (int)width, (int)height);
    BeginBlendMode(BLEND_ADDITIVE);

    drawSweep(cx, top, top + height, 90.0f * scale, slant, Theme::withAlpha(RedBright(), 0.08f));
    drawSweep(cx, top, top + height, 54.0f * scale, slant, Theme::withAlpha(RedBright(), 0.12f));
    drawSweep(cx, top, top + height, 22.0f * scale, slant, Theme::withAlpha(WHITE, 0.18f));

    EndBlendMode();
    EndScissorMode();
}

// The tab titles and the setting rows change per section, so the baked-in
// General page text is blanked out with the panel's own near-black and redrawn.
// The tab buttons on the left never change, so they are left untouched.
void SettingsScreen::drawCovers() const
{
    Rectangle right = imageRect(572.0f, 258.0f, 868.0f, 440.0f);

    DrawRectangleGradientV(
        (int)right.x,
        (int)right.y,
        (int)right.width,
        (int)right.height,
        Color{ 7, 6, 6, 255 },
        Color{ 4, 4, 4, 255 });

    // Title
    int fontSize = Theme::FONT_SUBTITLE;
    int titleX = (int)toX(606.0f);
    int titleY = (int)(toY(283.0f) - (float)fontSize / 2.0f);

    DrawText(tabTitles[activeTab], titleX + 1, titleY + 2, fontSize, Theme::withAlpha(BLACK, 0.8f));
    DrawText(tabTitles[activeTab], titleX, titleY, fontSize, Ink());

    // Red underline with a light glint running along it
    float x1 = toX(606.0f);
    float x2 = toX(1430.0f);
    float y = toY(315.0f);
    float length = x2 - x1;

    BeginBlendMode(BLEND_ADDITIVE);
    DrawRectangleGradientH((int)x1, (int)(y - 3.0f), (int)length, 6, Theme::withAlpha(RedMain(), 0.20f), Theme::withAlpha(RedMain(), 0.0f));
    EndBlendMode();

    DrawRectangleGradientH((int)x1, (int)y, (int)length, 2, RedMain(), Theme::withAlpha(RedMain(), 0.15f));

    float glint = x1 + fmodf(elapsed * 260.0f, length + 80.0f) - 40.0f;
    float g0 = glint;

    if (g0 < x1)
    {
        g0 = x1;
    }

    if (glint > g0)
    {
        BeginBlendMode(BLEND_ADDITIVE);
        DrawRectangleGradientH((int)g0, (int)(y - 1.0f), (int)(glint - g0), 4, Theme::withAlpha(RedBright(), 0.0f), RedBright());
        EndBlendMode();
    }
}

// The tab buttons are part of the artwork, so this only adds the red
// highlight for the active and hovered tab on top of them.
void SettingsScreen::drawTabs() const
{
    float pulse = 0.5f + 0.5f * sinf(elapsed * 4.0f);

    for (int i = 0; i < TAB_COUNT; i++)
    {
        Rectangle rect = tabRect(i);
        float point = 16.0f * scale;
        float amount = tabHover[i];
        bool active = (i == activeTab);

        if (amount < 0.02f && !active)
        {
            continue;
        }

        BeginBlendMode(BLEND_ADDITIVE);

        if (active)
        {
            drawButtonShape(rect, point, Theme::withAlpha(RedMain(), 0.22f + 0.08f * pulse));
        }
        else
        {
            drawButtonShape(rect, point, Theme::withAlpha(RedMain(), amount * 0.14f));
        }

        EndBlendMode();

        if (active)
        {
            drawButtonOutline(rect, point, 2.5f, Theme::withAlpha(RedBright(), 0.80f + 0.20f * pulse));
            drawButtonOutline(
                Rectangle{ rect.x + 4.0f, rect.y + 4.0f, rect.width - 8.0f, rect.height - 8.0f },
                point,
                1.0f,
                Theme::withAlpha(RedBright(), 0.35f + 0.25f * pulse));

            // little marker bar on the left edge
            DrawRectangle((int)rect.x + 1, (int)(rect.y + rect.height * 0.25f), 4, (int)(rect.height * 0.5f), RedBright());
        }
        else
        {
            drawButtonOutline(rect, point, 2.0f, Theme::withAlpha(RedBright(), amount * 0.85f));
        }

        if (i == hoveredTab)
        {
            BeginBlendMode(BLEND_ADDITIVE);
            drawGlow(rect.x + rect.width / 2.0f, rect.y + rect.height / 2.0f, rect.width * 0.55f, RedMain(), 0.14f);
            EndBlendMode();
        }
    }
}

void SettingsScreen::drawRowControl(int row, float amount) const
{
    int setting = rowSetting[activeTab][row];
    int kind = rowKind[activeTab][row];
    bool enabled = rowEnabled(row);
    Vector2 mouse = GetMousePosition();

    int fontSize = Theme::FONT_BODY;

    if (kind == KIND_SELECTOR)
    {
        Rectangle leftArrow = leftArrowRect(row);
        Rectangle rightArrow = rightArrowRect(row);
        Rectangle box = selectorBoxRect(row);

        float boxAmount = amount * 0.6f;

        if (CheckCollisionPointRec(mouse, box))
        {
            boxAmount = 1.0f;
        }

        drawBoxFrame(box, boxAmount, enabled);

        drawArrow(leftArrow, true, CheckCollisionPointRec(mouse, leftArrow) ? 1.0f : 0.0f, enabled);
        drawArrow(rightArrow, false, CheckCollisionPointRec(mouse, rightArrow) ? 1.0f : 0.0f, enabled);

        const char* text = optionLabel(setting, draft[setting]);
        int width = MeasureText(text, fontSize);

        DrawText(text, (int)(box.x + (box.width - (float)width) / 2.0f), (int)(box.y + (box.height - (float)fontSize) / 2.0f), fontSize, Ink());
    }

    if (kind == KIND_DROPDOWN)
    {
        Rectangle box = boxRect(row);

        float boxAmount = amount * 0.6f;

        if (enabled && (CheckCollisionPointRec(mouse, box) || openRow == row))
        {
            boxAmount = 1.0f;
        }

        drawBoxFrame(box, boxAmount, enabled);

        const char* text = optionLabel(setting, draft[setting]);
        int width = MeasureText(text, fontSize);

        Color textColor = Ink();

        if (!enabled)
        {
            textColor = Theme::withAlpha(textColor, 0.4f);
        }

        DrawText(text, (int)(box.x + (box.width - (float)width) / 2.0f - 8.0f), (int)(box.y + (box.height - (float)fontSize) / 2.0f), fontSize, textColor);

        // Red chevron
        float cx = box.x + box.width - 30.0f * scale;
        float cy = box.y + box.height / 2.0f;
        float s = 7.0f;

        Color chevron = Theme::mix(RedMain(), RedBright(), boxAmount);

        if (!enabled)
        {
            chevron = Theme::withAlpha(chevron, 0.35f);
        }

        if (openRow == row)
        {
            DrawLineEx(Vector2{ cx - s, cy + s * 0.5f }, Vector2{ cx, cy - s * 0.5f }, 3.0f, chevron);
            DrawLineEx(Vector2{ cx, cy - s * 0.5f }, Vector2{ cx + s, cy + s * 0.5f }, 3.0f, chevron);
        }
        else
        {
            DrawLineEx(Vector2{ cx - s, cy - s * 0.5f }, Vector2{ cx, cy + s * 0.5f }, 3.0f, chevron);
            DrawLineEx(Vector2{ cx, cy + s * 0.5f }, Vector2{ cx + s, cy - s * 0.5f }, 3.0f, chevron);
        }
    }

    if (kind == KIND_SLIDER)
    {
        Rectangle track = trackRect(row);
        float low = (float)sliderMin(setting);
        float high = (float)sliderMax(setting);
        float fraction = ((float)draft[setting] - low) / (high - low);

        float cy = track.y + track.height / 2.0f;
        float thickness = 8.0f * scale;
        float knobX = track.x + track.width * fraction;

        DrawRectangleRounded(Rectangle{ track.x, cy - thickness / 2.0f, track.width, thickness }, 1.0f, 8, BoxFill());
        DrawRectangleRoundedLinesEx(Rectangle{ track.x, cy - thickness / 2.0f, track.width, thickness }, 1.0f, 8, 1.5f, SilverDim());

        if (fraction > 0.0f)
        {
            DrawRectangleRounded(Rectangle{ track.x, cy - thickness / 2.0f, track.width * fraction, thickness }, 1.0f, 8, RedMain());
        }

        float knobAmount = amount;

        if (dragRow == row)
        {
            knobAmount = 1.0f;
        }

        BeginBlendMode(BLEND_ADDITIVE);
        drawGlow(knobX, cy, 26.0f * scale, Color{ 255, 60, 50, 255 }, knobAmount * 0.8f);
        EndBlendMode();

        DrawCircleV(Vector2{ knobX, cy }, 12.0f * scale, Theme::mix(Silver(), WHITE, knobAmount));
        DrawCircleLinesV(Vector2{ knobX, cy }, 12.0f * scale, Theme::mix(RedDark(), RedBright(), knobAmount));

        const char* text = TextFormat("%d%%", draft[setting]);
        int width = MeasureText(text, fontSize);

        DrawText(text, (int)(toX(1405.0f) - (float)width), (int)(cy - (float)fontSize / 2.0f), fontSize, Ink());
    }

    if (kind == KIND_TOGGLE)
    {
        Rectangle rect = toggleRect(row);
        bool on = (draft[setting] == 1);

        float cy = rect.y + rect.height / 2.0f;

        if (on)
        {
            DrawRectangleRounded(rect, 1.0f, 12, RedMain());
        }
        else
        {
            DrawRectangleRounded(rect, 1.0f, 12, BoxFill());
        }

        DrawRectangleRoundedLinesEx(rect, 1.0f, 12, 2.0f, Theme::mix(on ? RedBright() : Silver(), RedBright(), amount));

        float knobR = rect.height / 2.0f - 5.0f * scale;
        float knobX = rect.x + rect.height / 2.0f;

        if (on)
        {
            knobX = rect.x + rect.width - rect.height / 2.0f;
        }

        DrawCircleV(Vector2{ knobX, cy }, knobR, on ? Ink() : InkMuted());

        const char* text = on ? "ON" : "OFF";
        int width = MeasureText(text, fontSize - 4);

        DrawText(text, (int)(rect.x - (float)width - 14.0f), (int)(cy - (float)(fontSize - 4) / 2.0f), fontSize - 4, on ? RedBright() : InkMuted());
    }

    if (kind == KIND_KEY)
    {
        Rectangle box = boxRect(row);
        bool listening = (capturingRow == row);

        float boxAmount = amount * 0.6f;

        if (CheckCollisionPointRec(mouse, box) || listening)
        {
            boxAmount = 1.0f;
        }

        drawBoxFrame(box, boxAmount, true);

        const char* text = keyName(draft[setting]);
        Color textColor = Ink();

        if (listening)
        {
            text = "Press a key...";
            textColor = Theme::withAlpha(RedBright(), 0.55f + 0.45f * sinf(elapsed * 8.0f));
        }

        int width = MeasureText(text, fontSize);

        DrawText(text, (int)(box.x + (box.width - (float)width) / 2.0f), (int)(box.y + (box.height - (float)fontSize) / 2.0f), fontSize, textColor);
    }
}

void SettingsScreen::drawRows() const
{
    int fontSize = Theme::FONT_BODY + 2;

    for (int r = 0; r < rowCount[activeTab]; r++)
    {
        float amount = rowHover[r];
        Rectangle row = rowRect(r);
        float cy = row.y + row.height / 2.0f;
        bool enabled = rowEnabled(r);
        int setting = rowSetting[activeTab][r];

        if (amount > 0.01f)
        {
            BeginBlendMode(BLEND_ADDITIVE);
            drawButtonShape(row, 22.0f * scale, Theme::withAlpha(RedMain(), amount * 0.07f));
            EndBlendMode();

            DrawRectangle((int)row.x, (int)(row.y + 10.0f), 3, (int)(row.height - 20.0f), Theme::withAlpha(RedBright(), amount));
        }

        // Row icon (silver, like the artwork)
        float iconX = toX(644.0f);
        float iconSize = 18.0f * scale;
        Color iconColor = Theme::mix(Silver(), WHITE, amount);

        if (!enabled)
        {
            iconColor = Theme::withAlpha(iconColor, 0.45f);
        }

        if (setting == S_LANG)
        {
            DrawLangIcon(iconX, cy, iconSize * 0.9f, iconColor);
        }
        else
        {
            if (setting == S_BRIGHT)
            {
                DrawSunIcon(iconX, cy, iconSize * 0.9f, iconColor);
            }
            else
            {
                if (setting >= S_MASTER && setting <= S_MUTE)
                {
                    drawIcon(TAB_AUDIO, iconX, cy, iconSize, iconColor);
                }
                else
                {
                    if (setting >= S_KEY_FULL && setting <= S_KEY_SHOT)
                    {
                        drawIcon(TAB_CONTROLS, iconX, cy, iconSize, iconColor);
                    }
                    else
                    {
                        drawIcon(TAB_GRAPHICS, iconX, cy, iconSize, iconColor);
                    }
                }
            }
        }

        Color labelColor = Theme::mix(Ink(), WHITE, amount);

        if (!enabled)
        {
            labelColor = Theme::withAlpha(labelColor, 0.45f);
        }

        int textY = (int)(cy - (float)fontSize / 2.0f);

        if (!enabled)
        {
            textY = textY - 9;
        }

        DrawText(rowLabel[activeTab][r], (int)toX(716.0f), textY, fontSize, labelColor);

        if (!enabled)
        {
            DrawText("Windowed mode only", (int)toX(716.0f), textY + fontSize + 2, Theme::FONT_SMALL - 5, Theme::withAlpha(RedBright(), 0.8f));
        }

        drawRowControl(r, amount);

        // Separator (silver, fading to the right like the artwork)
        DrawRectangleGradientH(
            (int)toX(606.0f),
            (int)(row.y + row.height),
            (int)(toX(1407.0f) - toX(606.0f)),
            1,
            Theme::withAlpha(Silver(), 0.45f),
            Theme::withAlpha(Silver(), 0.10f));
    }

    if (activeTab == TAB_CONTROLS)
    {
        const char* note = "Menus: Arrows or WASD move, Enter or Space confirm, Esc back.";
        const char* note2 = "Click a key box, then press the new key. Esc cancels.";

        DrawText(note, (int)toX(640.0f), (int)toY(612.0f), Theme::FONT_SMALL - 2, InkMuted());
        DrawText(note2, (int)toX(640.0f), (int)toY(612.0f) + 22, Theme::FONT_SMALL - 2, InkMuted());
    }

    if (activeTab == TAB_GENERAL)
    {
        DrawText("Language is saved for later; game text is currently English only.", (int)toX(640.0f), (int)toY(612.0f), Theme::FONT_SMALL - 2, InkMuted());
    }
}

void SettingsScreen::drawDropdownList() const
{
    if (openRow < 0)
    {
        return;
    }

    int setting = rowSetting[activeTab][openRow];
    int count = optionCount(setting);
    Vector2 mouse = GetMousePosition();

    Rectangle first = dropdownItemRect(openRow, 0);
    Rectangle last = dropdownItemRect(openRow, count - 1);

    Rectangle panel = Rectangle{ first.x, first.y - 3.0f, first.width, last.y + last.height - first.y + 6.0f };

    DrawRectangleRec(Rectangle{ panel.x + 4.0f, panel.y + 6.0f, panel.width, panel.height }, Theme::withAlpha(BLACK, 0.55f));
    DrawRectangleRec(panel, Color{ 12, 7, 8, 250 });
    DrawRectangleLinesEx(panel, 2.0f, RedBright());

    int fontSize = Theme::FONT_BODY;

    for (int k = 0; k < count; k++)
    {
        Rectangle item = dropdownItemRect(openRow, k);
        bool over = CheckCollisionPointRec(mouse, item);
        bool current = (draft[setting] == k);

        if (over)
        {
            BeginBlendMode(BLEND_ADDITIVE);
            DrawRectangleRec(item, Theme::withAlpha(RedMain(), 0.26f));
            EndBlendMode();
        }

        Color color = Ink();

        if (current)
        {
            color = RedBright();
            DrawRectangle((int)item.x + 2, (int)item.y + 6, 3, (int)item.height - 12, RedMain());
        }

        const char* text = optionLabel(setting, k);
        int width = MeasureText(text, fontSize);

        DrawText(text, (int)(item.x + (item.width - (float)width) / 2.0f), (int)(item.y + (item.height - (float)fontSize) / 2.0f), fontSize, color);
    }
}

// The bottom buttons are part of the artwork; this adds the hover glow, the
// light sweep, the bobbing markers and the "unsaved changes" pulse on Apply.
void SettingsScreen::drawFootEffects() const
{
    float pulse = 0.5f + 0.5f * sinf(elapsed * 4.0f);
    bool dirty = isDirty();

    for (int i = 0; i < FOOT_COUNT; i++)
    {
        Rectangle rect = footRect(i);
        float point = 30.0f * scale;
        float amount = footHover[i];

        Rectangle inset = Rectangle{ rect.x + 4.0f, rect.y + 4.0f, rect.width - 8.0f, rect.height - 8.0f };

        // Apply glows softly while there are unsaved changes
        if (i == FOOT_APPLY && dirty)
        {
            BeginBlendMode(BLEND_ADDITIVE);
            drawButtonShape(rect, point, Theme::withAlpha(RedMain(), 0.06f + 0.08f * pulse));
            EndBlendMode();

            drawButtonOutline(inset, point, 2.0f, Theme::withAlpha(RedBright(), 0.35f + 0.40f * pulse));
        }

        if (amount < 0.01f)
        {
            continue;
        }

        BeginBlendMode(BLEND_ADDITIVE);
        drawButtonShape(rect, point, Theme::withAlpha(RedMain(), amount * (0.12f + 0.10f * pulse)));
        EndBlendMode();

        float phase = fmodf(elapsed * 0.9f, 1.6f);

        if (phase <= 1.0f)
        {
            float cx = rect.x - 60.0f * scale + phase * (rect.width + 120.0f * scale);

            BeginScissorMode((int)rect.x, (int)rect.y, (int)rect.width, (int)rect.height);
            BeginBlendMode(BLEND_ADDITIVE);

            drawSweep(cx, rect.y, rect.y + rect.height, 60.0f * scale, 14.0f * scale, Theme::withAlpha(RedBright(), amount * 0.12f));
            drawSweep(cx, rect.y, rect.y + rect.height, 22.0f * scale, 14.0f * scale, Theme::withAlpha(WHITE, amount * 0.22f));

            EndBlendMode();
            EndScissorMode();
        }

        drawButtonOutline(inset, point, 2.5f, Theme::withAlpha(RedBright(), amount));

        if (pressedFoot == i)
        {
            drawButtonShape(rect, point, Theme::withAlpha(BLACK, 0.30f));
        }

        float bob = 4.0f * sinf(elapsed * 5.0f);
        float midY = rect.y + rect.height / 2.0f;
        float leftX = rect.x - 14.0f + bob;
        float rightX = rect.x + rect.width + 14.0f - bob;

        Color marker = Theme::withAlpha(RedBright(), amount);

        DrawTriangle(
            Vector2{ leftX - 6.0f, midY - 9.0f },
            Vector2{ leftX - 6.0f, midY + 9.0f },
            Vector2{ leftX + 6.0f, midY },
            marker);

        DrawTriangle(
            Vector2{ rightX - 6.0f, midY },
            Vector2{ rightX + 6.0f, midY + 9.0f },
            Vector2{ rightX + 6.0f, midY - 9.0f },
            marker);
    }
}

void SettingsScreen::drawEmbers() const
{
    for (int i = 0; i < EMBER_COUNT; i++)
    {
        float life = emberLife[i] / emberMaxLife[i];
        float alpha = sinf(PI * life);

        if (alpha < 0.0f)
        {
            alpha = 0.0f;
        }

        float x = emberX[i] + sinf(emberLife[i] * 1.7f + (float)i) * emberSway[i];
        float y = emberY[i];

        DrawCircleV(Vector2{ x, y }, emberSize[i] * 2.2f, Theme::withAlpha(Color{ 255, 40, 30, 255 }, alpha * 0.24f));
        DrawCircleV(Vector2{ x, y }, emberSize[i], Theme::withAlpha(Color{ 255, 150, 120, 255 }, alpha * 0.9f));
    }
}

void SettingsScreen::drawStatusText() const
{
    const char* text = 0;
    Color color = RedBright();
    float alpha = 1.0f;

    if (noticeTimer > 0.0f && noticeText != 0)
    {
        text = noticeText;
        alpha = clamp01(noticeTimer * 2.0f);
    }
    else
    {
        if (isDirty())
        {
            text = "Unsaved changes - press Apply";
        }
    }

    if (text == 0)
    {
        return;
    }

    int fontSize = Theme::FONT_BODY - 4;
    int width = MeasureText(text, fontSize);

    // just under the three bottom buttons
    float cx = toX(836.0f);
    float cy = toY(872.0f);

    Rectangle pill = Rectangle{
        cx - (float)width / 2.0f - 14.0f,
        cy - 13.0f,
        (float)width + 28.0f,
        26.0f };

    DrawCutFill(pill, 6.0f, Theme::withAlpha(BLACK, 0.65f * alpha));
    DrawCutOutline(pill, 6.0f, 1.5f, Theme::withAlpha(color, 0.8f * alpha));
    DrawText(text, (int)(cx - (float)width / 2.0f), (int)(cy - (float)fontSize / 2.0f), fontSize, Theme::withAlpha(Ink(), alpha));
}

void SettingsScreen::drawFooter() const
{
    const char* text = "TAB: section    UP / DOWN: option    LEFT / RIGHT: change    ENTER: select    ESC: back";

    int fontSize = Theme::FONT_SMALL - 5;
    int width = MeasureText(text, fontSize);
    int x = (Theme::WINDOW_WIDTH - width) / 2;
    int y = Theme::WINDOW_HEIGHT - 16;

    DrawText(text, x + 1, y + 1, fontSize, Theme::withAlpha(BLACK, 0.8f));
    DrawText(text, x, y, fontSize, InkMuted());
}

void SettingsScreen::drawIntroFade() const
{
    if (introFade < 1.0f)
    {
        DrawRectangle(
            0,
            0,
            Theme::WINDOW_WIDTH,
            Theme::WINDOW_HEIGHT,
            Theme::withAlpha(BLACK, 1.0f - introFade));
    }
}

void SettingsScreen::draw() const
{
    if (textureLoaded)
    {
        drawBackgroundImage();

        BeginBlendMode(BLEND_ADDITIVE);
        drawAmbient();
        EndBlendMode();

        drawTitleShimmer();
    }
    else
    {
        drawFallbackBackground();
    }

    drawCovers();
    drawTabs();
    drawRows();
    drawFootEffects();

    BeginBlendMode(BLEND_ADDITIVE);
    drawEmbers();
    EndBlendMode();

    drawDropdownList();
    drawStatusText();
    drawFooter();
    drawIntroFade();
}