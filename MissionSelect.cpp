#include "MissionSelect.h"
#include "MissionData.h"
#include "Theme.h"
#include <cmath>
#include <cstdio>

MissionSelect::MissionSelect()
{
    background = Texture2D{ 0, 0, 0, 0, 0 };
    textureLoaded = false;
    imagePath[0] = '\0';

    layout = MissionUi::makeLayout();

    act = 1;
    levelManager = 0;
    levelCount = 0;
    selectedLevel = 1;

    resetState();
}

MissionSelect::~MissionSelect()
{
    unloadBackground();
}

void MissionSelect::loadBackground()
{
    // Keep the original artwork path as the guaranteed fallback.
    const char* defaultImagePath = MissionData::selectImage(act);
    if (defaultImagePath != 0)
        std::snprintf(imagePath, sizeof(imagePath), "%s", defaultImagePath);
    else
        imagePath[0] = '\0';

    // JSON may override the path, but an empty or missing JSON asset never
    // removes the original project's existing artwork.
    if (levelManager != 0 && levelManager->IsLoaded())
    {
        ActData* actData = levelManager->GetAct(act - 1);
        if (actData != 0 && !actData->selectImage.empty())
        {
            if (FileExists(actData->selectImage.c_str()))
                std::snprintf(imagePath, sizeof(imagePath), "%s", actData->selectImage.c_str());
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

void MissionSelect::unloadBackground()
{
    if (textureLoaded && IsWindowReady())
    {
        UnloadTexture(background);
    }

    background = Texture2D{ 0, 0, 0, 0, 0 };
    textureLoaded = false;
}

void MissionSelect::resetState()
{
    hoveredLevel = -1;
    pressedLevel = -1;
    hoveredButton = -1;
    pressedButton = -1;

    lastClickedLevel = -1;
    sinceClick = 10.0f;

    elapsed = 0.0f;
    introFade = 0.0f;

    for (int i = 0; i < MAX_LEVELS; i++)
    {
        levelHover[i] = 0.0f;
        levelSelect[i] = 0.0f;

        if (i + 1 == selectedLevel)
        {
            levelSelect[i] = 1.0f;
        }
    }

    for (int i = 0; i < BUTTON_COUNT; i++)
    {
        buttonHover[i] = 0.0f;
    }
}

void MissionSelect::open(int actNumber, LevelManager* manager)
{
    act = actNumber;
    levelManager = manager;

    // The campaign contains five acts; keep every lookup inside that range.
    if (act < 1)
        act = 1;
    else if (act > 5)
        act = 5;

    // The artwork contains two selectable mission cards even if JSON data
    // failed to load. Keep the selection UI interactive independently from
    // the optional level-data source.
    levelCount = MAX_LEVELS;

    if (levelManager != 0 && levelManager->IsLoaded())
    {
        int loadedCount = levelManager->GetLevelCountInAct(act - 1);
        if (loadedCount > 0)
        {
            levelCount = loadedCount;
        }
    }

    if (levelCount > MAX_LEVELS)
    {
        levelCount = MAX_LEVELS;
    }

    selectedLevel = 1;
    if (levelManager != 0 && levelManager->IsLoaded())
    {
        for (int i = 0; i < levelCount; ++i)
            if (levelManager->IsLevelUnlocked(act - 1, i)) { selectedLevel = i + 1; break; }
    }

    unloadBackground();
    loadBackground();
    resetState();

    SetMouseCursor(MOUSE_CURSOR_DEFAULT);
}

Rectangle MissionSelect::cardRect(int index) const
{
    return MissionUi::mapRect(
        layout,
        (float)CARD_X,
        (float)(CARD_Y + CARD_STEP * index),
        (float)CARD_W,
        (float)CARD_H);
}

Rectangle MissionSelect::buttonRect(int index) const
{
    if (index == BUTTON_BACK)
    {
        return MissionUi::mapRect(layout, 140.0f, 817.0f, 312.0f, 78.0f);
    }

    return MissionUi::mapRect(layout, 1200.0f, 817.0f, 366.0f, 78.0f);
}

float MissionSelect::buttonPoint(int index) const
{
    return buttonRect(index).height * 0.42f;
}

int MissionSelect::findLevelAt(Vector2 mouse) const
{
    for (int i = 0; i < levelCount; i++)
    {
        if (CheckCollisionPointRec(mouse, cardRect(i)))
        {
            return i;
        }
    }

    return -1;
}

int MissionSelect::findButtonAt(Vector2 mouse) const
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

void MissionSelect::moveSelection(int step)
{
    if (levelCount <= 0)
    {
        return;
    }

    int candidate = selectedLevel;
    for (int attempt = 0; attempt < levelCount; ++attempt)
    {
        candidate += step;
        if (candidate < 1) candidate = levelCount;
        if (candidate > levelCount) candidate = 1;
        if (levelManager == 0 || !levelManager->IsLoaded() || levelManager->IsLevelUnlocked(act - 1, candidate - 1))
        {
            selectedLevel = candidate; return;
        }
    }
}

int MissionSelect::finish(int action)
{
    if (action != ACTION_NONE)
    {
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    }

    return action;
}

int MissionSelect::update(float deltaTime)
{
    elapsed = elapsed + deltaTime;
    introFade = MissionUi::clamp01(elapsed / 0.5f);
    sinceClick = sinceClick + deltaTime;

    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE))
    {
        return finish(ACTION_BACK);
    }

    int action = ACTION_NONE;

    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S) || IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D))
    {
        moveSelection(1);
    }

    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W) || IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A))
    {
        moveSelection(-1);
    }

    for (int n = 0; n < levelCount; n++)
    {
        if (IsKeyPressed(KEY_ONE + n))
        {
            if (levelManager == 0 || !levelManager->IsLoaded() || levelManager->IsLevelUnlocked(act - 1, n))
                selectedLevel = n + 1;
        }
    }

    if ((IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) && levelCount > 0 &&
        (levelManager == 0 || !levelManager->IsLoaded() || levelManager->IsLevelUnlocked(act - 1, selectedLevel - 1)))
    {
        action = ACTION_PLAY;
    }

    Vector2 mouse = GetMousePosition();

    // Hit-test the same logical coordinates used by the rendered artwork.
    hoveredButton = findButtonAt(mouse);
    hoveredLevel = findLevelAt(mouse);

    // A level card must take priority only when the pointer is actually over it.
    // Buttons are separate hit targets and do not overlap the level cards.
    if (hoveredButton >= 0)
        hoveredLevel = -1;

    if (hoveredLevel >= 0 || hoveredButton >= 0)
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    else
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);

    pressedLevel = -1;
    pressedButton = -1;

    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
    {
        pressedLevel = hoveredLevel;
        pressedButton = hoveredButton;
    }

    float blend = MissionUi::clamp01(10.0f * deltaTime);

    for (int i = 0; i < MAX_LEVELS; i++)
    {
        float hoverTarget = 0.0f;
        float selectTarget = 0.0f;

        if (i == hoveredLevel && (levelManager == 0 || !levelManager->IsLoaded() || levelManager->IsLevelUnlocked(act - 1, i)))
        {
            hoverTarget = 1.0f;
        }

        if (i + 1 == selectedLevel)
        {
            selectTarget = 1.0f;
        }

        levelHover[i] = levelHover[i] + (hoverTarget - levelHover[i]) * blend;
        levelSelect[i] = levelSelect[i] + (selectTarget - levelSelect[i]) * blend;
    }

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
        Vector2 releaseMouse = GetMousePosition();
        int releasedLevel = findLevelAt(releaseMouse);
        int releasedButton = findButtonAt(releaseMouse);

        if (releasedButton == BUTTON_BACK)
        {
            action = ACTION_BACK;
        }
        else if (releasedButton == BUTTON_PLAY && levelCount > 0 &&
            (levelManager == 0 || !levelManager->IsLoaded() || levelManager->IsLevelUnlocked(act - 1, selectedLevel - 1)))
        {
            action = ACTION_PLAY;
        }
        else if (releasedLevel >= 0 &&
            (levelManager == 0 || !levelManager->IsLoaded() || levelManager->IsLevelUnlocked(act - 1, releasedLevel)))
        {
            selectedLevel = releasedLevel + 1;
            lastClickedLevel = releasedLevel;
            sinceClick = 0.0f;
        }
    }

    return finish(action);
}

int MissionSelect::getAct() const
{
    return act;
}

int MissionSelect::getSelectedLevel() const
{
    return selectedLevel;
}

bool MissionSelect::isBackgroundLoaded() const
{
    return textureLoaded;
}

const char* MissionSelect::getLevelTitle(int levelNumber) const
{
    if (levelManager != 0 && levelManager->IsLoaded())
    {
        LevelData* level = levelManager->GetLevel(act - 1, levelNumber - 1);
        if (level != 0)
        {
            return level->title.c_str();
        }
    }

    return "Level data unavailable";
}

void MissionSelect::drawFallback() const
{
    DrawRectangleGradientV(0, 0, Theme::WINDOW_WIDTH, Theme::WINDOW_HEIGHT, Theme::backgroundAlt(), Theme::background());

    const char* title = TextFormat("ACT %d", act);
    int titleSize = Theme::FONT_SUBTITLE + 6;
    int titleWidth = MeasureText(title, titleSize);

    DrawText(title, (Theme::WINDOW_WIDTH - titleWidth) / 2, 40, titleSize, Theme::gold());
    DrawText(TextFormat("Missing asset: %s", imagePath), 40, 100, Theme::FONT_SMALL, Theme::rejected());

    for (int i = 0; i < levelCount; i++)
    {
        Rectangle card = cardRect(i);

        DrawRectangleRec(card, Theme::maroon());
        DrawRectangleLinesEx(card, 2.0f, Theme::panelBorder());

        DrawText(
            TextFormat("%d.%d  %s", act, i + 1, getLevelTitle(i + 1)),
            (int)card.x + 24,
            (int)(card.y + card.height / 2.0f - (float)Theme::FONT_BODY / 2.0f),
            Theme::FONT_BODY,
            Theme::goldLight());
    }

    MissionUi::drawFallbackButton(buttonRect(BUTTON_BACK), buttonPoint(BUTTON_BACK), "BACK");
    MissionUi::drawFallbackButton(buttonRect(BUTTON_PLAY), buttonPoint(BUTTON_PLAY), "PLAY LEVEL");
}

void MissionSelect::drawLevelEffects() const
{
    float pulse = 0.5f + 0.5f * sinf(elapsed * 3.0f);

    for (int i = 0; i < levelCount; i++)
    {
        Rectangle card = cardRect(i);
        bool unlocked = (levelManager == 0 || !levelManager->IsLoaded() || levelManager->IsLevelUnlocked(act - 1, i));
        if (!unlocked)
        {
            DrawRectangleRec(card, Theme::withAlpha(BLACK, 0.72f));
            DrawRectangleLinesEx(card, 2.0f, Theme::withAlpha(Theme::textMuted(), 0.65f));
            const char* lockedText = "LOCKED";
            int fs = Theme::FONT_BODY;
            DrawText(lockedText, (int)(card.x + card.width - MeasureText(lockedText, fs) - 28),
                (int)(card.y + card.height / 2.0f - fs / 2.0f), fs, Theme::textMuted());
        }

        float hover = unlocked ? levelHover[i] : 0.0f;
        float select = levelSelect[i];

        // Cards that are not selected are slightly dimmed
        float dim = 0.30f * (1.0f - select) * (1.0f - hover);

        if (dim > 0.005f)
        {
            DrawRectangleRec(card, Theme::withAlpha(BLACK, dim));
        }

        if (hover > 0.01f)
        {
            BeginBlendMode(BLEND_ADDITIVE);
            DrawRectangleRec(card, Theme::withAlpha(Theme::gold(), hover * (0.06f + 0.05f * pulse)));
            EndBlendMode();

            DrawRectangleLinesEx(card, 2.0f, Theme::withAlpha(Theme::goldLight(), hover * 0.8f));
        }

        if (select > 0.01f)
        {
            BeginBlendMode(BLEND_ADDITIVE);
            DrawRectangleRec(card, Theme::withAlpha(Theme::gold(), select * (0.03f + 0.04f * pulse)));
            EndBlendMode();

            DrawRectangleLinesEx(card, 3.0f, Theme::withAlpha(Theme::goldLight(), select * (0.65f + 0.35f * pulse)));
        }

        if (pressedLevel == i)
        {
            DrawRectangleRec(card, Theme::withAlpha(BLACK, 0.20f));
        }
    }
}

void MissionSelect::drawAmbient() const
{
    // Flickering glow of the lantern on the left of the artwork
    float flicker = 0.65f
        + 0.20f * sinf(elapsed * 13.0f)
        + 0.15f * sinf(elapsed * 23.7f + 2.0f);

    BeginBlendMode(BLEND_ADDITIVE);

    MissionUi::drawGlow(
        MissionUi::mapX(layout, 80.0f),
        MissionUi::mapY(layout, 300.0f),
        70.0f * layout.scale,
        Color{ 255, 170, 70, 255 },
        0.45f * flicker);

    EndBlendMode();
}

void MissionSelect::drawFooter() const
{
    const char* text = "CLICK or 1-2: choose level    ARROWS: move    ENTER: play    ESC: back";

    int fontSize = Theme::FONT_SMALL - 5;
    int width = MeasureText(text, fontSize);
    int x = (Theme::WINDOW_WIDTH - width) / 2;
    int y = Theme::WINDOW_HEIGHT - 16;

    DrawText(text, x + 1, y + 1, fontSize, Theme::withAlpha(BLACK, 0.8f));
    DrawText(text, x, y, fontSize, Theme::textMuted());
}

void MissionSelect::draw() const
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

    drawLevelEffects();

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