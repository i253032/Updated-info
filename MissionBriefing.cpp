#include "MissionBriefing.h"
#include "MissionData.h"
#include "Theme.h"
#include <cmath>
#include <cstdio>
#include <string>

MissionBriefing::MissionBriefing()
{
    background = Texture2D{ 0, 0, 0, 0, 0 };
    textureLoaded = false;
    imagePath[0] = '\0';

    layout = MissionUi::makeLayout();

    act = 1;
    level = 1;
    levelManager = 0;

    // Torch positions in the artwork (image coordinates)
    torchX[0] = 62.0f;
    torchY[0] = 130.0f;
    torchX[1] = 1603.0f;
    torchY[1] = 130.0f;
    torchX[2] = 22.0f;
    torchY[2] = 555.0f;
    torchX[3] = 1645.0f;
    torchY[3] = 555.0f;

    resetState();
}

MissionBriefing::~MissionBriefing()
{
    unloadBackground();
}

LevelData* MissionBriefing::getCurrentLevel() const
{
    if (levelManager == 0 || !levelManager->IsLoaded())
    {
        return 0;
    }

    return levelManager->GetLevel(act - 1, level - 1);
}

const char* MissionBriefing::getLevelTitle() const
{
    LevelData* levelData = getCurrentLevel();
    if (levelData != 0)
    {
        return levelData->title.c_str();
    }

    return "Level data unavailable";
}

void MissionBriefing::loadBackground()
{
    // Keep the original artwork path as the guaranteed fallback.
    const char* defaultImagePath = MissionData::briefingImage(act, level);
    if (defaultImagePath != 0)
        std::snprintf(imagePath, sizeof(imagePath), "%s", defaultImagePath);
    else
        imagePath[0] = '\0';

    // Use a JSON-provided image only when it is non-empty and exists.
    if (levelManager != 0 && levelManager->IsLoaded())
    {
        LevelData* levelData = getCurrentLevel();
        if (levelData != 0 && !levelData->briefingImage.empty())
        {
            if (FileExists(levelData->briefingImage.c_str()))
                std::snprintf(imagePath, sizeof(imagePath), "%s", levelData->briefingImage.c_str());
        }
    }

    if (!IsWindowReady() || !FileExists(imagePath))
    {
        return;
    }

    background = LoadTexture(imagePath);

    if (background.id == 0)
    {
        return;
    }

    GenTextureMipmaps(&background);
    SetTextureFilter(background, TEXTURE_FILTER_TRILINEAR);
    textureLoaded = true;
}

void MissionBriefing::unloadBackground()
{
    if (textureLoaded && IsWindowReady())
    {
        UnloadTexture(background);
    }

    background = Texture2D{ 0, 0, 0, 0, 0 };
    textureLoaded = false;
}

void MissionBriefing::resetState()
{
    hoveredButton = -1;
    pressedButton = -1;

    elapsed = 0.0f;
    introFade = 0.0f;

    for (int i = 0; i < BUTTON_COUNT; i++)
    {
        buttonHover[i] = 0.0f;
    }
}

void MissionBriefing::open(int actNumber, int levelNumber, LevelManager* manager)
{
    // Clamp indices to the campaign's supported five acts and two levels.
    act = actNumber;
    level = levelNumber;

    if (act < 1)
        act = 1;
    else if (act > 5)
        act = 5;

    if (level < 1)
        level = 1;
    else if (level > 2)
        level = 2;

    levelManager = manager;

    unloadBackground();
    loadBackground();
    resetState();

    SetMouseCursor(MOUSE_CURSOR_DEFAULT);
}

Rectangle MissionBriefing::buttonRect(int index) const
{
    if (index == BUTTON_BACK)
    {
        return MissionUi::mapRect(layout, 42.0f, 825.0f, 270.0f, 68.0f);
    }

    return MissionUi::mapRect(layout, 553.0f, 745.0f, 562.0f, 105.0f);
}

float MissionBriefing::buttonPoint(int index) const
{
    return buttonRect(index).height * 0.42f;
}

int MissionBriefing::findButtonAt(Vector2 mouse) const
{
    for (int i = 0; i < BUTTON_COUNT; i++)
    {
        if (CheckCollisionPointRec(mouse, buttonRect(i)))
        {
            return i;
        }
    }

    return -1;
}

int MissionBriefing::finish(int action)
{
    if (action != ACTION_NONE)
    {
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    }

    return action;
}

int MissionBriefing::update(float deltaTime)
{
    elapsed = elapsed + deltaTime;
    introFade = MissionUi::clamp01(elapsed / 0.5f);

    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE))
    {
        return finish(ACTION_BACK);
    }

    int action = ACTION_NONE;

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))
    {
        action = ACTION_BEGIN;
    }

    Vector2 mouse = GetMousePosition();

    hoveredButton = findButtonAt(mouse);
    pressedButton = -1;

    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
    {
        pressedButton = hoveredButton;
    }

    if (hoveredButton >= 0)
    {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    }
    else
    {
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    }

    float blend = MissionUi::clamp01(10.0f * deltaTime);

    for (int i = 0; i < BUTTON_COUNT; i++)
    {
        float target = 0.0f;

        if (i == hoveredButton)
        {
            target = 1.0f;
        }

        buttonHover[i] = buttonHover[i] + (target - buttonHover[i]) * blend;
    }

    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
    {
        if (hoveredButton == BUTTON_BACK)
        {
            action = ACTION_BACK;
        }

        if (hoveredButton == BUTTON_BEGIN)
        {
            action = ACTION_BEGIN;
        }
    }

    return finish(action);
}

int MissionBriefing::getAct() const
{
    return act;
}

int MissionBriefing::getLevel() const
{
    return level;
}

bool MissionBriefing::isBackgroundLoaded() const
{
    return textureLoaded;
}

void MissionBriefing::drawFallback() const
{
    DrawRectangleGradientV(0, 0, Theme::WINDOW_WIDTH, Theme::WINDOW_HEIGHT, Theme::backgroundAlt(), Theme::background());

    const char* heading = "MISSION BRIEFING";
    int headingSize = Theme::FONT_SUBTITLE + 6;
    int headingWidth = MeasureText(heading, headingSize);

    DrawText(heading, (Theme::WINDOW_WIDTH - headingWidth) / 2, 60, headingSize, Theme::gold());

    const char* title = TextFormat("Level %d.%d - %s", act, level, getLevelTitle());
    int titleWidth = MeasureText(title, Theme::FONT_SUBTITLE);

    DrawText(title, (Theme::WINDOW_WIDTH - titleWidth) / 2, 160, Theme::FONT_SUBTITLE, Theme::goldLight());
    DrawText(TextFormat("Missing asset: %s", imagePath), 40, 240, Theme::FONT_SMALL, Theme::rejected());

    LevelData* levelData = getCurrentLevel();
    if (levelData != 0)
    {
        DrawText(TextFormat("Algorithm: %s", levelData->algorithm.c_str()),
            40, 300, Theme::FONT_BODY, Theme::goldLight());
        DrawText("DESCRIPTION", 40, 350, Theme::FONT_BODY, Theme::gold());
        DrawText(levelData->description.c_str(), 40, 385, Theme::FONT_SMALL, Theme::textMuted());
        DrawText("OBJECTIVE", 40, 445, Theme::FONT_BODY, Theme::gold());
        DrawText(levelData->objective.c_str(), 40, 480, Theme::FONT_SMALL, Theme::textMuted());
    }

    MissionUi::drawFallbackButton(buttonRect(BUTTON_BACK), buttonPoint(BUTTON_BACK), "BACK");
    MissionUi::drawFallbackButton(buttonRect(BUTTON_BEGIN), buttonPoint(BUTTON_BEGIN), "BEGIN MISSION");
}

void MissionBriefing::drawAmbient() const
{
    BeginBlendMode(BLEND_ADDITIVE);

    for (int i = 0; i < TORCH_COUNT; i++)
    {
        float phase = (float)i * 1.9f;

        float flicker = 0.65f
            + 0.20f * sinf(elapsed * 13.0f + phase)
            + 0.15f * sinf(elapsed * 23.7f + phase * 2.3f);

        float cx = MissionUi::mapX(layout, torchX[i]);
        float cy = MissionUi::mapY(layout, torchY[i]);

        MissionUi::drawGlow(cx, cy, 80.0f * layout.scale, Color{ 255, 140, 40, 255 }, 0.45f * flicker);
        MissionUi::drawGlow(cx, cy, 22.0f * layout.scale, Color{ 255, 220, 140, 255 }, 0.8f * flicker);
    }

    // Slow pulse around BEGIN MISSION to draw the eye
    Rectangle begin = buttonRect(BUTTON_BEGIN);
    float pulse = 0.5f + 0.5f * sinf(elapsed * 2.5f);

    MissionUi::hexFill(begin, buttonPoint(BUTTON_BEGIN), Theme::withAlpha(Theme::gold(), 0.03f * pulse));

    EndBlendMode();
}

void MissionBriefing::drawFooter() const
{
    const char* text = "ENTER: begin mission    ESC: back";

    int fontSize = Theme::FONT_SMALL - 5;
    int width = MeasureText(text, fontSize);
    int x = (Theme::WINDOW_WIDTH - width) / 2;
    int y = Theme::WINDOW_HEIGHT - 16;

    DrawText(text, x + 1, y + 1, fontSize, Theme::withAlpha(BLACK, 0.8f));
    DrawText(text, x, y, fontSize, Theme::textMuted());
}

void MissionBriefing::draw() const
{
    if (textureLoaded)
    {
        MissionUi::drawBackdrop(background, layout);
        drawAmbient();
    }
    else
    {
        drawFallback();
    }

    for (int i = 0; i < BUTTON_COUNT; i++)
    {
        MissionUi::drawButtonFx(buttonRect(i), buttonPoint(i), buttonHover[i], pressedButton == i, elapsed, layout.scale);
    }

    drawFooter();

    if (introFade < 1.0f)
    {
        DrawRectangle(0, 0, Theme::WINDOW_WIDTH, Theme::WINDOW_HEIGHT, Theme::withAlpha(BLACK, 1.0f - introFade));
    }
}