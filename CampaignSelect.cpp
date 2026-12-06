#include "CampaignSelect.h"
#include "Theme.h"
#include <cmath>
#include <cstdlib>

// NOTE: CampaignSelect.h mein IMAGE_WIDTH = 1672 aur IMAGE_HEIGHT = 941 hona chahiye.

float CampaignSelect::randomRange(float low, float high)
{
    return low + (high - low) * ((float)rand() / (float)RAND_MAX);
}

float CampaignSelect::clamp01(float value)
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

CampaignSelect::CampaignSelect()
{
    background = Texture2D{ 0, 0, 0, 0, 0 };
    textureLoaded = false;

    focusItem = ITEM_NEW;
    pressedItem = -1;

    elapsed = 0.0f;
    introFade = 0.0f;

    scale = 1.0f;
    offsetX = 0.0f;
    offsetY = 0.0f;

    loadBackground();
    computeLayout();
    buildLayoutData();
    resetAnimationState();
}

CampaignSelect::CampaignSelect(const CampaignSelect& other)
{
    background = Texture2D{ 0, 0, 0, 0, 0 };
    textureLoaded = false;

    focusItem = other.focusItem;
    pressedItem = -1;

    elapsed = other.elapsed;
    introFade = other.introFade;

    scale = 1.0f;
    offsetX = 0.0f;
    offsetY = 0.0f;

    loadBackground();
    computeLayout();
    buildLayoutData();
    resetAnimationState();
}

CampaignSelect::~CampaignSelect()
{
    unloadBackground();
}

CampaignSelect& CampaignSelect::operator=(const CampaignSelect& other)
{
    if (this != &other)
    {
        focusItem = other.focusItem;
        pressedItem = -1;
        elapsed = other.elapsed;
        introFade = other.introFade;

        for (int i = 0; i < ITEM_COUNT; i++)
        {
            hover[i] = other.hover[i];
        }
    }

    return *this;
}

void CampaignSelect::loadBackground()
{
    if (!IsWindowReady())
    {
        return;
    }

    const char* path = "assets/Campaignselect.png";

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

void CampaignSelect::unloadBackground()
{
    if (textureLoaded && IsWindowReady())
    {
        UnloadTexture(background);
    }

    textureLoaded = false;
}

void CampaignSelect::computeLayout()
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

void CampaignSelect::buildLayoutData()
{
    labels[ITEM_NEW] = "NEW GAME";
    labels[ITEM_CONTINUE] = "CONTINUE";
    labels[ITEM_BACK] = "BACK";

    // Full card hitboxes (golden frame ke outer edge ke mutabiq)
    float ix[ITEM_COUNT] = { 248.0f, 862.0f, 650.0f };
    float iy[ITEM_COUNT] = { 378.0f, 378.0f, 802.0f };
    float iw[ITEM_COUNT] = { 564.0f, 571.0f, 368.0f };
    float ih[ITEM_COUNT] = { 379.0f, 379.0f,  88.0f };

    for (int i = 0; i < ITEM_COUNT; i++)
    {
        itemX[i] = ix[i];
        itemY[i] = iy[i];
        itemW[i] = iw[i];
        itemH[i] = ih[i];
    }

    // Banners (NEW GAME / CONTINUE plates)
    bannerX[0] = 318.0f;  bannerY[0] = 575.0f;  bannerW[0] = 427.0f;  bannerH[0] = 75.0f;
    bannerX[1] = 938.0f;  bannerY[1] = 575.0f;  bannerW[1] = 424.0f;  bannerH[1] = 75.0f;

    // Circular emblems (swords / refresh)
    emblemX[0] = 523.0f;   emblemY[0] = 390.0f;
    emblemX[1] = 1152.0f;  emblemY[1] = 390.0f;

    // Ambient lights: [0] = desk lamp bulb, [1] = lantern
    sourceX[0] = 1558.0f;  sourceY[0] = 492.0f;
    sourceX[1] = 1347.0f;  sourceY[1] = 535.0f;

    // Moon inside New Game artwork
    moonX = 717.0f;
    moonY = 417.0f;
}

void CampaignSelect::resetAnimationState()
{
    for (int i = 0; i < ITEM_COUNT; i++)
    {
        hover[i] = 0.0f;
    }

    if (focusItem >= 0 && focusItem < ITEM_COUNT)
    {
        hover[focusItem] = 1.0f;
    }

    for (int i = 0; i < EMBER_COUNT; i++)
    {
        spawnEmber(i, true);
    }
}

void CampaignSelect::spawnEmber(int i, bool randomLife)
{
    int source = -1;

    if (i < 16)
    {
        source = 0;
    }
    else
    {
        if (i < 32)
        {
            source = 1;
        }
    }

    if (source >= 0)
    {
        emberX[i] = toX(sourceX[source]) + randomRange(-14.0f, 14.0f);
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

void CampaignSelect::updateEmbers(float deltaTime)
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

float CampaignSelect::toX(float imageX) const
{
    return offsetX + imageX * scale;
}

float CampaignSelect::toY(float imageY) const
{
    return offsetY + imageY * scale;
}

Rectangle CampaignSelect::itemRect(int index) const
{
    return Rectangle{
        toX(itemX[index]),
        toY(itemY[index]),
        itemW[index] * scale,
        itemH[index] * scale };
}

Rectangle CampaignSelect::bannerRect(int card) const
{
    return Rectangle{
        toX(bannerX[card]),
        toY(bannerY[card]),
        bannerW[card] * scale,
        bannerH[card] * scale };
}

void CampaignSelect::getCardPoints(int card, Vector2* out) const
{
    Rectangle r = itemRect(card);
    float c = 22.0f * scale;
    float right = r.x + r.width;
    float bottom = r.y + r.height;

    out[0] = Vector2{ r.x, r.y + c };
    out[1] = Vector2{ r.x + c, r.y };
    out[2] = Vector2{ right - c, r.y };
    out[3] = Vector2{ right, r.y + c };
    out[4] = Vector2{ right, bottom - c };
    out[5] = Vector2{ right - c, bottom };
    out[6] = Vector2{ r.x + c, bottom };
    out[7] = Vector2{ r.x, bottom - c };
}

int CampaignSelect::findItemAt(Vector2 mouse) const
{
    for (int i = 0; i < ITEM_COUNT; i++)
    {
        if (CheckCollisionPointRec(mouse, itemRect(i)))
        {
            return i;
        }
    }

    return -1;
}

int CampaignSelect::activate(int index) const
{
    if (index == ITEM_NEW)
    {
        return ACTION_NEW_GAME;
    }

    if (index == ITEM_CONTINUE)
    {
        return ACTION_CONTINUE;
    }

    if (index == ITEM_BACK)
    {
        return ACTION_BACK;
    }

    return ACTION_NONE;
}

int CampaignSelect::finish(int action)
{
    if (action != ACTION_NONE)
    {
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    }

    return action;
}

int CampaignSelect::update(float deltaTime)
{
    elapsed = elapsed + deltaTime;
    introFade = clamp01(elapsed / 0.8f);

    updateEmbers(deltaTime);

    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE))
    {
        return finish(ACTION_BACK);
    }

    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A))
    {
        if (focusItem == ITEM_CONTINUE)
        {
            focusItem = ITEM_NEW;
        }
        else
        {
            if (focusItem == ITEM_BACK)
            {
                focusItem = ITEM_NEW;
            }
        }
    }

    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D))
    {
        if (focusItem == ITEM_NEW)
        {
            focusItem = ITEM_CONTINUE;
        }
        else
        {
            if (focusItem == ITEM_BACK)
            {
                focusItem = ITEM_CONTINUE;
            }
        }
    }

    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))
    {
        focusItem = ITEM_BACK;
    }

    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))
    {
        if (focusItem == ITEM_BACK)
        {
            focusItem = ITEM_NEW;
        }
    }

    Vector2 mouse = GetMousePosition();
    Vector2 delta = GetMouseDelta();

    int overItem = findItemAt(mouse);

    if (overItem >= 0 && (delta.x != 0.0f || delta.y != 0.0f))
    {
        focusItem = overItem;
    }

    if (overItem >= 0)
    {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    }
    else
    {
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    }

    pressedItem = -1;

    if (overItem >= 0 && IsMouseButtonDown(MOUSE_BUTTON_LEFT))
    {
        pressedItem = overItem;
    }

    float blend = clamp01(10.0f * deltaTime);

    for (int i = 0; i < ITEM_COUNT; i++)
    {
        float target = 0.0f;

        if (i == focusItem)
        {
            target = 1.0f;
        }

        hover[i] = hover[i] + (target - hover[i]) * blend;
    }

    int action = ACTION_NONE;

    if (overItem >= 0 && IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
    {
        focusItem = overItem;
        action = activate(overItem);
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))
    {
        action = activate(focusItem);
    }

    return finish(action);
}

void CampaignSelect::reset()
{
    focusItem = ITEM_NEW;
    pressedItem = -1;
    elapsed = 0.0f;
    introFade = 0.0f;

    SetMouseCursor(MOUSE_CURSOR_DEFAULT);

    resetAnimationState();
}

bool CampaignSelect::isBackgroundLoaded() const
{
    return textureLoaded;
}

int CampaignSelect::getFocusItem() const
{
    return focusItem;
}

void CampaignSelect::drawGlow(float cx, float cy, float radius, Color color, float intensity) const
{
    int layers = 8;

    for (int i = 0; i < layers; i++)
    {
        float t = (float)i / (float)layers;
        float r = radius * (1.0f - t);

        DrawCircleV(Vector2{ cx, cy }, r, Theme::withAlpha(color, intensity * 0.12f));
    }
}

void CampaignSelect::drawSweep(float cx, float top, float bottom, float width, float slant, Color color) const
{
    Vector2 topLeft = Vector2{ cx + slant - width / 2.0f, top };
    Vector2 topRight = Vector2{ cx + slant + width / 2.0f, top };
    Vector2 bottomLeft = Vector2{ cx - slant - width / 2.0f, bottom };
    Vector2 bottomRight = Vector2{ cx - slant + width / 2.0f, bottom };

    DrawTriangle(topLeft, bottomLeft, bottomRight, color);
    DrawTriangle(topLeft, bottomRight, topRight, color);
}

void CampaignSelect::drawPolygonFill(const Vector2* points, int count, Color color) const
{
    for (int i = 1; i < count - 1; i++)
    {
        Vector2 a = points[0];
        Vector2 b = points[i];
        Vector2 c = points[i + 1];

        float cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);

        if (cross < 0.0f)
        {
            DrawTriangle(a, b, c, color);
        }
        else
        {
            DrawTriangle(a, c, b, color);
        }
    }
}

void CampaignSelect::drawPolygonOutline(const Vector2* points, int count, float thickness, Color color) const
{
    for (int i = 0; i < count; i++)
    {
        int next = (i + 1) % count;

        DrawLineEx(points[i], points[next], thickness, color);
        DrawCircleV(points[i], thickness / 2.0f, color);
    }
}

void CampaignSelect::drawButtonShape(Rectangle rect, float point, Color color) const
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

void CampaignSelect::drawButtonOutline(Rectangle rect, float point, float thickness, Color color) const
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

void CampaignSelect::drawBackgroundImage() const
{
    Rectangle source = Rectangle{ 0.0f, 0.0f, (float)background.width, (float)background.height };
    Rectangle target = Rectangle{
        offsetX,
        offsetY,
        (float)IMAGE_WIDTH * scale,
        (float)IMAGE_HEIGHT * scale };

    DrawTexturePro(background, source, target, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
}

void CampaignSelect::drawFallbackBackground() const
{
    DrawRectangleGradientV(
        0,
        0,
        Theme::WINDOW_WIDTH,
        Theme::WINDOW_HEIGHT,
        Theme::backgroundAlt(),
        Theme::background());

    DrawText("CAMPAIGN", 500, 60, Theme::FONT_SUBTITLE + 20, Theme::gold());
    DrawText("Choose how you want to continue your heist.", 400, 130, Theme::FONT_BODY, Theme::textMuted());
    DrawText("Missing asset: assets/Campaignselect.png", 360, 170, Theme::FONT_SMALL, Theme::rejected());

    Vector2 points[POLY_POINTS];

    for (int c = 0; c < CARD_COUNT; c++)
    {
        getCardPoints(c, points);

        drawPolygonFill(points, POLY_POINTS, Theme::maroon());
        drawPolygonOutline(points, POLY_POINTS, 2.0f, Theme::panelBorder());

        Rectangle banner = bannerRect(c);
        int fontSize = Theme::FONT_BUTTON;
        int width = MeasureText(labels[c], fontSize);

        DrawText(
            labels[c],
            (int)(banner.x + (banner.width - (float)width) / 2.0f),
            (int)(banner.y + (banner.height - (float)fontSize) / 2.0f),
            fontSize,
            Theme::goldLight());
    }

    Rectangle back = itemRect(ITEM_BACK);
    float point = 30.0f * scale;

    drawButtonShape(back, point, Theme::maroon());
    drawButtonOutline(back, point, 2.0f, Theme::panelBorder());

    int fontSize = Theme::FONT_BUTTON - 2;
    int width = MeasureText(labels[ITEM_BACK], fontSize);

    DrawText(
        labels[ITEM_BACK],
        (int)(back.x + (back.width - (float)width) / 2.0f),
        (int)(back.y + (back.height - (float)fontSize) / 2.0f),
        fontSize,
        Theme::goldLight());
}

void CampaignSelect::drawAmbient() const
{
    // Desk lamp bulb and lantern flame
    for (int i = 0; i < SPARK_SOURCES; i++)
    {
        float phase = (float)i * 1.9f;

        float flicker = 0.65f
            + 0.20f * sinf(elapsed * 13.0f + phase)
            + 0.15f * sinf(elapsed * 23.7f + phase * 2.3f);

        drawGlow(toX(sourceX[i]), toY(sourceY[i]), 85.0f * scale, Color{ 255, 140, 40, 255 }, 0.50f * flicker);
        drawGlow(toX(sourceX[i]), toY(sourceY[i]), 24.0f * scale, Color{ 255, 220, 140, 255 }, 0.85f * flicker);
    }

    // Moon glow
    float breathe = 0.5f + 0.5f * sinf(elapsed * 0.9f);

    drawGlow(toX(moonX), toY(moonY), 80.0f * scale, Color{ 170, 200, 255, 255 }, 0.25f + 0.20f * breathe);
}

void CampaignSelect::drawTitleShimmer() const
{
    float period = 7.0f;
    float duration = 1.7f;

    float progress = fmodf(elapsed, period) / duration;

    if (progress > 1.0f)
    {
        return;
    }

    // VAULT HEIST logo area
    float left = toX(555.0f);
    float top = toY(20.0f);
    float width = 550.0f * scale;
    float height = 135.0f * scale;

    float cx = left - 60.0f * scale + progress * (width + 120.0f * scale);
    float slant = 26.0f * scale;

    BeginScissorMode((int)left, (int)top, (int)width, (int)height);
    BeginBlendMode(BLEND_ADDITIVE);

    drawSweep(cx, top, top + height, 90.0f * scale, slant, Theme::withAlpha(Theme::goldLight(), 0.07f));
    drawSweep(cx, top, top + height, 54.0f * scale, slant, Theme::withAlpha(Theme::goldLight(), 0.10f));
    drawSweep(cx, top, top + height, 22.0f * scale, slant, Theme::withAlpha(WHITE, 0.16f));

    EndBlendMode();
    EndScissorMode();
}

void CampaignSelect::drawCardDimming() const
{
    float strongest = 0.0f;

    for (int c = 0; c < CARD_COUNT; c++)
    {
        if (hover[c] > strongest)
        {
            strongest = hover[c];
        }
    }

    Vector2 points[POLY_POINTS];

    for (int c = 0; c < CARD_COUNT; c++)
    {
        float dim = strongest * (1.0f - hover[c]) * 0.30f;

        if (dim < 0.005f)
        {
            continue;
        }

        getCardPoints(c, points);
        drawPolygonFill(points, POLY_POINTS, Theme::withAlpha(BLACK, dim));
    }
}

void CampaignSelect::drawCardEffects() const
{
    float pulse = 0.5f + 0.5f * sinf(elapsed * 4.0f);

    Vector2 points[POLY_POINTS];

    for (int c = 0; c < CARD_COUNT; c++)
    {
        float amount = hover[c];

        if (amount < 0.01f)
        {
            continue;
        }

        getCardPoints(c, points);

        Rectangle card = itemRect(c);
        float cx = card.x + card.width / 2.0f;
        float cy = card.y + card.height / 2.0f;

        // Card fill + inner glow (card ke andar hi clip)
        BeginScissorMode((int)card.x, (int)card.y, (int)card.width, (int)card.height);
        BeginBlendMode(BLEND_ADDITIVE);

        drawPolygonFill(points, POLY_POINTS, Theme::withAlpha(Theme::gold(), amount * (0.05f + 0.05f * pulse)));
        drawGlow(cx, cy, 230.0f * scale, Color{ 255, 190, 80, 255 }, amount * 0.18f);

        EndBlendMode();
        EndScissorMode();

        // Outer soft glow + sharp border
        BeginBlendMode(BLEND_ADDITIVE);
        drawPolygonOutline(points, POLY_POINTS, 10.0f * scale, Theme::withAlpha(Theme::gold(), amount * (0.14f + 0.08f * pulse)));
        EndBlendMode();

        drawPolygonOutline(points, POLY_POINTS, 3.0f * scale, Theme::withAlpha(Theme::goldLight(), amount));

        if (pressedItem == c)
        {
            drawPolygonFill(points, POLY_POINTS, Theme::withAlpha(BLACK, 0.22f));
        }

        // Banner highlight + light sweep
        Rectangle banner = bannerRect(c);
        float point = 28.0f * scale;

        BeginBlendMode(BLEND_ADDITIVE);
        drawButtonShape(banner, point, Theme::withAlpha(Theme::gold(), amount * (0.14f + 0.10f * pulse)));
        EndBlendMode();

        float phase = fmodf(elapsed * 0.9f, 1.6f);

        if (phase <= 1.0f)
        {
            float sx = banner.x - 50.0f * scale + phase * (banner.width + 100.0f * scale);

            BeginScissorMode((int)banner.x, (int)banner.y, (int)banner.width, (int)banner.height);
            BeginBlendMode(BLEND_ADDITIVE);

            drawSweep(sx, banner.y, banner.y + banner.height, 50.0f * scale, 12.0f * scale, Theme::withAlpha(Theme::goldLight(), amount * 0.14f));
            drawSweep(sx, banner.y, banner.y + banner.height, 18.0f * scale, 12.0f * scale, Theme::withAlpha(WHITE, amount * 0.26f));

            EndBlendMode();
            EndScissorMode();
        }

        drawButtonOutline(
            Rectangle{ banner.x + 2.0f * scale, banner.y + 2.0f * scale, banner.width - 4.0f * scale, banner.height - 4.0f * scale },
            point,
            2.5f * scale,
            Theme::withAlpha(Theme::goldLight(), amount));

        // Emblem glow + rings
        float ex = toX(emblemX[c]);
        float ey = toY(emblemY[c]);

        BeginBlendMode(BLEND_ADDITIVE);
        drawGlow(ex, ey, 58.0f * scale, Color{ 255, 205, 100, 255 }, amount * (0.45f + 0.25f * pulse));
        EndBlendMode();

        float cycle = fmodf(elapsed * 0.9f, 1.0f);

        DrawCircleLinesV(Vector2{ ex, ey }, (46.0f + 18.0f * cycle) * scale,
            Theme::withAlpha(Theme::goldLight(), amount * (1.0f - cycle) * 0.9f));
        DrawCircleLinesV(Vector2{ ex, ey }, (46.0f + 3.0f * pulse) * scale,
            Theme::withAlpha(Theme::goldLight(), amount * 0.85f));

        // Side arrows (scaled)
        float bob = 4.0f * scale * sinf(elapsed * 5.0f);
        float midY = banner.y + banner.height / 2.0f;
        float gap = 16.0f * scale;
        float a = 6.0f * scale;
        float b = 9.0f * scale;
        float leftX = card.x - gap + bob;
        float rightX = card.x + card.width + gap - bob;

        Color marker = Theme::withAlpha(Theme::gold(), amount);

        DrawTriangle(Vector2{ leftX - a, midY - b }, Vector2{ leftX - a, midY + b }, Vector2{ leftX + a, midY }, marker);
        DrawTriangle(Vector2{ rightX - a, midY }, Vector2{ rightX + a, midY + b }, Vector2{ rightX + a, midY - b }, marker);
    }
}

void CampaignSelect::drawBackEffects() const
{
    float pulse = 0.5f + 0.5f * sinf(elapsed * 4.0f);
    float amount = hover[ITEM_BACK];

    if (amount < 0.01f)
    {
        return;
    }

    Rectangle rect = itemRect(ITEM_BACK);
    float point = 30.0f * scale;

    BeginBlendMode(BLEND_ADDITIVE);
    drawButtonShape(rect, point, Theme::withAlpha(Theme::gold(), amount * (0.10f + 0.10f * pulse)));
    EndBlendMode();

    float phase = fmodf(elapsed * 0.9f, 1.6f);

    if (phase <= 1.0f)
    {
        float cx = rect.x - 60.0f * scale + phase * (rect.width + 120.0f * scale);

        BeginScissorMode((int)rect.x, (int)rect.y, (int)rect.width, (int)rect.height);
        BeginBlendMode(BLEND_ADDITIVE);

        drawSweep(cx, rect.y, rect.y + rect.height, 60.0f * scale, 14.0f * scale, Theme::withAlpha(Theme::goldLight(), amount * 0.10f));
        drawSweep(cx, rect.y, rect.y + rect.height, 22.0f * scale, 14.0f * scale, Theme::withAlpha(WHITE, amount * 0.20f));

        EndBlendMode();
        EndScissorMode();
    }

    drawButtonOutline(
        Rectangle{ rect.x + 2.0f * scale, rect.y + 2.0f * scale, rect.width - 4.0f * scale, rect.height - 4.0f * scale },
        point,
        2.5f * scale,
        Theme::withAlpha(Theme::goldLight(), amount));

    if (pressedItem == ITEM_BACK)
    {
        drawButtonShape(rect, point, Theme::withAlpha(BLACK, 0.25f));
    }

    // Side arrows (scaled)
    float bob = 4.0f * scale * sinf(elapsed * 5.0f);
    float midY = rect.y + rect.height / 2.0f;
    float gap = 18.0f * scale;
    float a = 6.0f * scale;
    float b = 9.0f * scale;
    float leftX = rect.x - gap + bob;
    float rightX = rect.x + rect.width + gap - bob;

    Color marker = Theme::withAlpha(Theme::gold(), amount);

    DrawTriangle(Vector2{ leftX - a, midY - b }, Vector2{ leftX - a, midY + b }, Vector2{ leftX + a, midY }, marker);
    DrawTriangle(Vector2{ rightX - a, midY }, Vector2{ rightX + a, midY + b }, Vector2{ rightX + a, midY - b }, marker);
}

void CampaignSelect::drawEmbers() const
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

        DrawCircleV(Vector2{ x, y }, emberSize[i] * 2.2f, Theme::withAlpha(Color{ 255, 140, 50, 255 }, alpha * 0.22f));
        DrawCircleV(Vector2{ x, y }, emberSize[i], Theme::withAlpha(Color{ 255, 215, 130, 255 }, alpha * 0.9f));
    }
}

void CampaignSelect::drawFooter() const
{
    const char* text = "LEFT / RIGHT: choose    ENTER: confirm    MOUSE: click    ESC: back";

    int fontSize = Theme::FONT_SMALL - 5;
    int width = MeasureText(text, fontSize);
    int x = (Theme::WINDOW_WIDTH - width) / 2;
    int y = Theme::WINDOW_HEIGHT - 16;

    DrawText(text, x + 1, y + 1, fontSize, Theme::withAlpha(BLACK, 0.8f));
    DrawText(text, x, y, fontSize, Theme::textMuted());
}

void CampaignSelect::drawIntroFade() const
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

void CampaignSelect::draw() const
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

    drawCardDimming();
    drawCardEffects();
    drawBackEffects();

    BeginBlendMode(BLEND_ADDITIVE);
    drawEmbers();
    EndBlendMode();

    drawFooter();
    drawIntroFade();
}