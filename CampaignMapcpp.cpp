#include "CampaignMap.h"
#include "Theme.h"
#include <cmath>
#include <cstdlib>

// All coordinates below are measured on Vault_Heist_Campaign_Map.png (1670 x 941).
// Nothing here needs a change in CampaignMap.h.
namespace
{
    const float MAP_IMAGE_W = 1670.0f;
    const float MAP_IMAGE_H = 941.0f;

    const int IMAGE_STARS = 3;
    const float STAR_GAP = 39.0f;
    const float STAR_CENTER_X[5] = { 374.0f, 830.0f, 1260.0f, 573.0f, 1080.0f };
    const float STAR_CENTER_Y[5] = { 488.0f, 487.0f, 487.0f, 758.0f, 765.0f };

    const char* const ACT_SUBTITLES[5] = {
        "THE STRONGHOLD",
        "THE HIDDEN CITY",
        "THE ANCIENT MINES",
        "THE LOST RUINS",
        "THE FINAL VAULT"
    };

    // Reddish accent palette (replaces the old golden accents, matches the red HUD style)
    Color accentRed() { return Color{ 230, 30, 40, 255 }; }
    Color accentRedLight() { return Color{ 255, 90, 85, 255 }; }
    Color redBorder() { return Color{ 200, 30, 40, 255 }; }
    Color redPanel() { return Color{ 24, 6, 9, 255 }; }
    Color redDeep() { return Color{ 95, 12, 20, 255 }; }
    Color redMuted() { return Color{ 205, 140, 140, 255 }; }
    Color redAlert() { return Color{ 255, 60, 60, 255 }; }

    float distanceBetween(Vector2 a, Vector2 b)
    {
        float dx = a.x - b.x;
        float dy = a.y - b.y;

        return sqrtf(dx * dx + dy * dy);
    }

    // Six point "pointed" plate used by the banners and the buttons
    void makeHexagon(Rectangle r, float point, Vector2* out)
    {
        float midY = r.y + r.height / 2.0f;

        out[0] = Vector2{ r.x + point, r.y };
        out[1] = Vector2{ r.x + r.width - point, r.y };
        out[2] = Vector2{ r.x + r.width, midY };
        out[3] = Vector2{ r.x + r.width - point, r.y + r.height };
        out[4] = Vector2{ r.x + point, r.y + r.height };
        out[5] = Vector2{ r.x, midY };
    }

    // Soft glow that fades outwards from a circle's edge
    void drawRingHalo(Vector2 c, float radius, float spread, float strength, Color color)
    {
        int layers = 7;

        for (int j = 0; j < layers; j++)
        {
            float t = (float)j / (float)layers;
            float inner = radius + spread * t;
            float outer = radius + spread * (t + 1.0f / (float)layers);

            DrawRing(c, inner, outer, 0.0f, 360.0f, 72, Theme::withAlpha(color, strength * (1.0f - t) * (1.0f - t)));
        }
    }
}

float CampaignMap::randomRange(float low, float high)
{
    return low + (high - low) * ((float)rand() / (float)RAND_MAX);
}

float CampaignMap::clamp01(float value)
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

CampaignMap::CampaignMap()
{
    background = Texture2D{ 0, 0, 0, 0, 0 };
    textureLoaded = false;
    levelManager = 0;

    hoveredAct = -1;
    pressedAct = -1;
    selectedAct = 0;
    if (levelManager != 0 && levelManager->IsLoaded())
    {
        for (int i = 0; i < ACT_COUNT; ++i)
            if (levelManager->IsActUnlocked(i)) { selectedAct = i + 1; break; }
    }
    hoveredButton = -1;
    pressedButton = -1;

    lastClickedAct = -1;
    sinceClick = 10.0f;
    noticeTimer = 0.0f;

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

CampaignMap::CampaignMap(const CampaignMap& other)
{
    background = Texture2D{ 0, 0, 0, 0, 0 };
    textureLoaded = false;
    levelManager = other.levelManager;

    hoveredAct = -1;
    pressedAct = -1;
    selectedAct = other.selectedAct;
    hoveredButton = -1;
    pressedButton = -1;

    lastClickedAct = -1;
    sinceClick = 10.0f;
    noticeTimer = 0.0f;

    elapsed = other.elapsed;
    introFade = other.introFade;

    scale = 1.0f;
    offsetX = 0.0f;
    offsetY = 0.0f;

    loadBackground();
    computeLayout();
    buildLayoutData();
    resetAnimationState();

    for (int i = 0; i < ACT_COUNT; i++)
    {
        actSelect[i] = other.actSelect[i];
    }
}

CampaignMap::~CampaignMap()
{
    unloadBackground();
}

CampaignMap& CampaignMap::operator=(const CampaignMap& other)
{
    if (this != &other)
    {
        levelManager = other.levelManager;
        selectedAct = other.selectedAct;
        hoveredAct = -1;
        pressedAct = -1;
        hoveredButton = -1;
        pressedButton = -1;
        lastClickedAct = -1;
        sinceClick = 10.0f;
        noticeTimer = 0.0f;
        elapsed = other.elapsed;
        introFade = other.introFade;

        for (int i = 0; i < ACT_COUNT; i++)
        {
            actHover[i] = other.actHover[i];
            actSelect[i] = other.actSelect[i];
        }

        for (int i = 0; i < BUTTON_COUNT; i++)
        {
            buttonHover[i] = other.buttonHover[i];
        }
    }

    return *this;
}

void CampaignMap::loadBackground()
{
    if (!IsWindowReady())
    {
        return;
    }

    const char* path = "assets/campaign_map_background.png";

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

void CampaignMap::unloadBackground()
{
    if (textureLoaded && IsWindowReady())
    {
        UnloadTexture(background);
    }

    textureLoaded = false;
}

void CampaignMap::computeLayout()
{
    float scaleX = (float)Theme::WINDOW_WIDTH / MAP_IMAGE_W;
    float scaleY = (float)Theme::WINDOW_HEIGHT / MAP_IMAGE_H;

    scale = scaleX;

    if (scaleY > scale)
    {
        scale = scaleY;
    }

    offsetX = ((float)Theme::WINDOW_WIDTH - MAP_IMAGE_W * scale) / 2.0f;
    offsetY = ((float)Theme::WINDOW_HEIGHT - MAP_IMAGE_H * scale) / 2.0f;
}

void CampaignMap::buildLayoutData()
{
    actNames[0] = "ACT I";
    actNames[1] = "ACT II";
    actNames[2] = "ACT III";
    actNames[3] = "ACT IV";
    actNames[4] = "ACT V";

    // The five round islands: centre and outer ring radius (image coordinates).
    // The 8 zone points sit on the ring, so centre and radius can be rebuilt from them.
    float cx[ACT_COUNT] = { 374.0f, 830.0f, 1262.0f, 572.0f, 1082.0f };
    float cy[ACT_COUNT] = { 364.0f, 364.0f, 364.0f, 636.0f, 636.0f };
    float cr[ACT_COUNT] = { 136.0f, 130.0f, 128.0f, 128.0f, 130.0f };

    for (int a = 0; a < ACT_COUNT; a++)
    {
        for (int p = 0; p < POLY_POINTS; p++)
        {
            float angle = 2.0f * PI * (float)p / (float)POLY_POINTS;

            zoneX[a][p] = cx[a] + cr[a] * cosf(angle);
            zoneY[a][p] = cy[a] + cr[a] * sinf(angle);
        }
    }

    // Name plates under each island
    float bx[ACT_COUNT] = { 263.0f, 731.0f, 1157.0f, 467.0f, 970.0f };
    float by[ACT_COUNT] = { 403.0f, 404.0f, 404.0f, 677.0f, 677.0f };
    float bw[ACT_COUNT] = { 224.0f, 204.0f, 209.0f, 216.0f, 220.0f };
    float bh[ACT_COUNT] = { 58.0f, 58.0f, 58.0f, 58.0f, 58.0f };

    for (int a = 0; a < ACT_COUNT; a++)
    {
        bannerX[a] = bx[a];
        bannerY[a] = by[a];
        bannerW[a] = bw[a];
        bannerH[a] = bh[a];

        emblemX[a] = cx[a];
        emblemY[a] = cy[a];

        // Star medals (act V shows a padlock instead, so its "stars" sit on the lock)
        for (int k = 0; k < STARS_PER_ACT; k++)
        {
            int slot = k;

            if (slot >= IMAGE_STARS)
            {
                slot = IMAGE_STARS - 1;
            }

            float offset = ((float)slot - (float)(IMAGE_STARS - 1) / 2.0f) * STAR_GAP;

            if (a == 4)
            {
                offset = 0.0f;
            }

            starX[a][k] = STAR_CENTER_X[a] + offset;
            starY[a][k] = STAR_CENTER_Y[a];
        }
    }

    buttonLabels[BUTTON_BACK] = "BACK";
    buttonLabels[BUTTON_SELECT] = "SELECT ACT";

    buttonX[BUTTON_BACK] = 76.0f;
    buttonY[BUTTON_BACK] = 826.0f;
    buttonW[BUTTON_BACK] = 258.0f;
    buttonH[BUTTON_BACK] = 69.0f;

    buttonX[BUTTON_SELECT] = 575.0f;
    buttonY[BUTTON_SELECT] = 817.0f;
    buttonW[BUTTON_SELECT] = 523.0f;
    buttonH[BUTTON_SELECT] = 91.0f;

    // Route nodes: the three large hubs first, then the small ring junctions
    float nx[11] = { 602.0f, 1053.0f, 827.0f, 520.0f, 693.0f, 963.0f, 1125.0f, 582.0f, 1070.0f, 712.0f, 936.0f };
    float ny[11] = { 399.0f, 399.0f, 675.0f, 359.0f, 358.0f, 358.0f, 358.0f, 495.0f, 495.0f, 636.0f, 636.0f };

    for (int i = 0; i < NODE_COUNT; i++)
    {
        nodeX[i] = (i < 11) ? nx[i] : -1000.0f;
        nodeY[i] = (i < 11) ? ny[i] : -1000.0f;
    }

    // Red glow spots on the outer dashed orbit (replaces the old cyan water glow)
    float wx[4] = { 84.0f, 1571.0f, 203.0f, 1521.0f };
    float wy[4] = { 492.0f, 488.0f, 583.0f, 637.0f };

    for (int i = 0; i < WATER_COUNT; i++)
    {
        waterX[i] = (i < 4) ? wx[i] : -1000.0f;
        waterY[i] = (i < 4) ? wy[i] : -1000.0f;
    }

    // Ember sources: glowing rock edges in the bottom corners
    torchX[0] = 30.0f;
    torchY[0] = 790.0f;
    torchX[1] = 1500.0f;
    torchY[1] = 810.0f;
}

void CampaignMap::resetAnimationState()
{
    for (int i = 0; i < ACT_COUNT; i++)
    {
        actHover[i] = 0.0f;
        actSelect[i] = 0.0f;

        if (i + 1 == selectedAct)
        {
            actSelect[i] = 1.0f;
        }
    }

    for (int i = 0; i < BUTTON_COUNT; i++)
    {
        buttonHover[i] = 0.0f;
    }

    for (int i = 0; i < EMBER_COUNT; i++)
    {
        spawnEmber(i, true);
    }
}

void CampaignMap::spawnEmber(int i, bool randomLife)
{
    int torch = -1;

    if (i < 16)
    {
        torch = 0;
    }
    else
    {
        if (i < 32)
        {
            torch = 1;
        }
    }

    if (torch >= 0)
    {
        emberX[i] = toX(torchX[torch]) + randomRange(-45.0f, 45.0f) * scale;
        emberY[i] = toY(torchY[torch]) + randomRange(-20.0f, 10.0f) * scale;
        emberSpeed[i] = randomRange(26.0f, 58.0f);
        emberSway[i] = randomRange(5.0f, 15.0f);
        emberSize[i] = randomRange(1.0f, 2.4f);
        emberMaxLife[i] = randomRange(2.0f, 4.2f);
    }
    else
    {
        emberX[i] = randomRange(0.0f, (float)Theme::WINDOW_WIDTH);
        emberY[i] = randomRange((float)Theme::WINDOW_HEIGHT * 0.45f, (float)Theme::WINDOW_HEIGHT);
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

void CampaignMap::updateEmbers(float deltaTime)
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

float CampaignMap::toX(float imageX) const
{
    return offsetX + imageX * scale;
}

float CampaignMap::toY(float imageY) const
{
    return offsetY + imageY * scale;
}

Rectangle CampaignMap::buttonRect(int index) const
{
    return Rectangle{
        toX(buttonX[index]),
        toY(buttonY[index]),
        buttonW[index] * scale,
        buttonH[index] * scale };
}

Rectangle CampaignMap::bannerRect(int act) const
{
    return Rectangle{
        toX(bannerX[act]),
        toY(bannerY[act]),
        bannerW[act] * scale,
        bannerH[act] * scale };
}

void CampaignMap::getZonePoints(int act, Vector2* out) const
{
    for (int p = 0; p < POLY_POINTS; p++)
    {
        out[p] = Vector2{ toX(zoneX[act][p]), toY(zoneY[act][p]) };
    }
}

Vector2 CampaignMap::zoneCenter(int act) const
{
    float sumX = 0.0f;
    float sumY = 0.0f;

    for (int p = 0; p < POLY_POINTS; p++)
    {
        sumX = sumX + zoneX[act][p];
        sumY = sumY + zoneY[act][p];
    }

    return Vector2{
        toX(sumX / (float)POLY_POINTS),
        toY(sumY / (float)POLY_POINTS) };
}

int CampaignMap::findActAt(Vector2 mouse) const
{
    Vector2 points[POLY_POINTS];

    for (int a = 0; a < ACT_COUNT; a++)
    {
        getZonePoints(a, points);

        Vector2 center = zoneCenter(a);
        float radius = distanceBetween(points[0], center) + 3.0f * scale;

        if (CheckCollisionPointCircle(mouse, center, radius))
        {
            return a;
        }
    }

    return -1;
}

int CampaignMap::findButtonAt(Vector2 mouse) const
{
    Vector2 hex[6];

    for (int i = 0; i < BUTTON_COUNT; i++)
    {
        Rectangle rect = buttonRect(i);

        makeHexagon(rect, rect.height * 0.42f, hex);

        if (CheckCollisionPointPoly(mouse, hex, 6))
        {
            return i;
        }
    }

    return -1;
}

void CampaignMap::moveSelection(int step)
{
    int candidate = selectedAct;
    for (int attempt = 0; attempt < ACT_COUNT; ++attempt)
    {
        candidate += step;
        if (candidate < 1) candidate = ACT_COUNT;
        if (candidate > ACT_COUNT) candidate = 1;
        if (levelManager == 0 || !levelManager->IsLoaded() || levelManager->IsActUnlocked(candidate - 1))
        {
            selectedAct = candidate; return;
        }
    }
}

int CampaignMap::finish(int action)
{
    if (action != ACTION_NONE)
    {
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    }

    return action;
}

int CampaignMap::update(float deltaTime)
{
    elapsed = elapsed + deltaTime;
    introFade = clamp01(elapsed / 0.8f);
    sinceClick = sinceClick + deltaTime;

    if (noticeTimer > 0.0f)
    {
        noticeTimer = noticeTimer - deltaTime;

        if (noticeTimer < 0.0f)
        {
            noticeTimer = 0.0f;
        }
    }

    updateEmbers(deltaTime);

    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE))
    {
        return finish(ACTION_BACK);
    }

    int action = ACTION_NONE;

    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_D) || IsKeyPressed(KEY_S))
    {
        moveSelection(1);
    }

    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_A) || IsKeyPressed(KEY_W))
    {
        moveSelection(-1);
    }

    for (int n = 0; n < ACT_COUNT; n++)
    {
        if (IsKeyPressed(KEY_ONE + n))
        {
            if (levelManager == 0 || !levelManager->IsLoaded() || levelManager->IsActUnlocked(n))
                selectedAct = n + 1;
        }
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))
    {
        if (selectedAct > 0 && (levelManager == 0 || !levelManager->IsLoaded() || levelManager->IsActUnlocked(selectedAct - 1)))
        {
            action = ACTION_SELECT;
        }
        else
        {
            noticeTimer = 1.6f;
        }
    }

    Vector2 mouse = GetMousePosition();

    hoveredButton = findButtonAt(mouse);
    hoveredAct = -1;

    if (hoveredButton < 0)
    {
        hoveredAct = findActAt(mouse);
        if (hoveredAct >= 0 && levelManager != 0 && levelManager->IsLoaded() && !levelManager->IsActUnlocked(hoveredAct))
            hoveredAct = -1;
    }

    pressedAct = -1;
    pressedButton = -1;

    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
    {
        pressedAct = hoveredAct;
        pressedButton = hoveredButton;
    }

    if (hoveredAct >= 0 || hoveredButton >= 0)
    {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    }
    else
    {
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    }

    float blend = clamp01(10.0f * deltaTime);

    for (int i = 0; i < ACT_COUNT; i++)
    {
        float hoverTarget = 0.0f;
        float selectTarget = 0.0f;

        if (i == hoveredAct)
        {
            hoverTarget = 1.0f;
        }

        if (i + 1 == selectedAct)
        {
            selectTarget = 1.0f;
        }

        actHover[i] = actHover[i] + (hoverTarget - actHover[i]) * blend;
        actSelect[i] = actSelect[i] + (selectTarget - actSelect[i]) * blend;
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
        if (hoveredButton == BUTTON_BACK)
        {
            action = ACTION_BACK;
        }

        if (hoveredButton == BUTTON_SELECT)
        {
            if (selectedAct > 0 && (levelManager == 0 || !levelManager->IsLoaded() || levelManager->IsActUnlocked(selectedAct - 1)))
            {
                action = ACTION_SELECT;
            }
            else
            {
                noticeTimer = 1.6f;
            }
        }

        if (hoveredAct >= 0 && (levelManager == 0 || !levelManager->IsLoaded() || levelManager->IsActUnlocked(hoveredAct)))
        {
            if (selectedAct == hoveredAct + 1 && lastClickedAct == hoveredAct && sinceClick < 0.35f)
            {
                action = ACTION_SELECT;
            }

            selectedAct = hoveredAct + 1;
            lastClickedAct = hoveredAct;
            sinceClick = 0.0f;
        }
    }

    return finish(action);
}

void CampaignMap::reset()
{
    hoveredAct = -1;
    pressedAct = -1;
    selectedAct = 0;
    if (levelManager != 0 && levelManager->IsLoaded())
    {
        for (int i = 0; i < ACT_COUNT; ++i)
            if (levelManager->IsActUnlocked(i)) { selectedAct = i + 1; break; }
    }
    hoveredButton = -1;
    pressedButton = -1;

    lastClickedAct = -1;
    sinceClick = 10.0f;
    noticeTimer = 0.0f;

    elapsed = 0.0f;
    introFade = 0.0f;

    SetMouseCursor(MOUSE_CURSOR_DEFAULT);

    resetAnimationState();
}


void CampaignMap::setLevelManager(LevelManager* manager)
{
    levelManager = manager;
    selectedAct = 0;
    if (levelManager != 0 && levelManager->IsLoaded())
    {
        for (int i = 0; i < ACT_COUNT; ++i)
            if (levelManager->IsActUnlocked(i)) { selectedAct = i + 1; break; }
    }
}

int CampaignMap::getSelectedAct() const
{
    return selectedAct;
}

bool CampaignMap::isBackgroundLoaded() const
{
    return textureLoaded;
}

void CampaignMap::drawGlow(float cx, float cy, float radius, Color color, float intensity) const
{
    int layers = 8;

    for (int i = 0; i < layers; i++)
    {
        float t = (float)i / (float)layers;
        float r = radius * (1.0f - t);

        DrawCircleV(Vector2{ cx, cy }, r, Theme::withAlpha(color, intensity * 0.12f));
    }
}

void CampaignMap::drawSweep(float cx, float top, float bottom, float width, float slant, Color color) const
{
    Vector2 topLeft = Vector2{ cx + slant - width / 2.0f, top };
    Vector2 topRight = Vector2{ cx + slant + width / 2.0f, top };
    Vector2 bottomLeft = Vector2{ cx - slant - width / 2.0f, bottom };
    Vector2 bottomRight = Vector2{ cx - slant + width / 2.0f, bottom };

    DrawTriangle(topLeft, bottomLeft, bottomRight, color);
    DrawTriangle(topLeft, bottomRight, topRight, color);
}

void CampaignMap::drawPolygonFill(const Vector2* points, int count, Color color) const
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

void CampaignMap::drawPolygonOutline(const Vector2* points, int count, float thickness, Color color) const
{
    for (int i = 0; i < count; i++)
    {
        int next = (i + 1) % count;

        DrawLineEx(points[i], points[next], thickness, color);
        DrawCircleV(points[i], thickness / 2.0f, color);
    }
}

void CampaignMap::drawButtonShape(Rectangle rect, float point, Color color) const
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

void CampaignMap::drawButtonOutline(Rectangle rect, float point, float thickness, Color color) const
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

void CampaignMap::drawBackgroundImage() const
{
    Rectangle source = Rectangle{ 0.0f, 0.0f, (float)background.width, (float)background.height };
    Rectangle target = Rectangle{
        offsetX,
        offsetY,
        MAP_IMAGE_W * scale,
        MAP_IMAGE_H * scale };

    DrawTexturePro(background, source, target, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
}

void CampaignMap::drawFallbackBackground() const
{
    DrawRectangleGradientV(
        0,
        0,
        Theme::WINDOW_WIDTH,
        Theme::WINDOW_HEIGHT,
        Theme::backgroundAlt(),
        Theme::background());

    DrawText("CAMPAIGN MAP", 400, 40, Theme::FONT_SUBTITLE + 20, accentRed());
    DrawText("Missing asset: assets/campaign_map_background.png", 380, 100, Theme::FONT_SMALL, redAlert());

    Vector2 points[POLY_POINTS];

    for (int a = 0; a < ACT_COUNT; a++)
    {
        getZonePoints(a, points);

        drawPolygonFill(points, POLY_POINTS, redDeep());
        drawPolygonOutline(points, POLY_POINTS, 2.0f, redBorder());

        Vector2 c = zoneCenter(a);
        int width = MeasureText(actNames[a], Theme::FONT_SUBTITLE);

        DrawText(actNames[a], (int)(c.x - (float)width / 2.0f), (int)c.y - 14, Theme::FONT_SUBTITLE, accentRedLight());
    }

    for (int i = 0; i < BUTTON_COUNT; i++)
    {
        Rectangle rect = buttonRect(i);
        float point = rect.height * 0.42f;

        drawButtonShape(rect, point, redDeep());
        drawButtonOutline(rect, point, 2.0f, redBorder());

        int fontSize = Theme::FONT_BUTTON - 2;
        int width = MeasureText(buttonLabels[i], fontSize);

        DrawText(
            buttonLabels[i],
            (int)(rect.x + (rect.width - (float)width) / 2.0f),
            (int)(rect.y + (rect.height - (float)fontSize) / 2.0f),
            fontSize,
            accentRedLight());
    }
}

void CampaignMap::drawAmbient() const
{
    Color amber = Color{ 255, 70, 60, 255 };
    Color warm = Color{ 255, 130, 120, 255 };

    for (int i = 0; i < WATER_COUNT; i++)
    {
        float pulse = 0.5f + 0.5f * sinf(elapsed * 1.3f + (float)i * 1.7f);

        drawGlow(toX(waterX[i]), toY(waterY[i]), 40.0f * scale, amber, 0.30f + 0.30f * pulse);
    }

    for (int i = 0; i < TORCH_COUNT; i++)
    {
        float phase = (float)i * 1.9f;

        float flicker = 0.65f
            + 0.20f * sinf(elapsed * 13.0f + phase)
            + 0.15f * sinf(elapsed * 23.7f + phase * 2.3f);

        drawGlow(toX(torchX[i]), toY(torchY[i]), 90.0f * scale, Color{ 230, 30, 40, 255 }, 0.25f * flicker);
        drawGlow(toX(torchX[i]), toY(torchY[i]), 24.0f * scale, Color{ 255, 120, 110, 255 }, 0.45f * flicker);
    }

    for (int i = 0; i < NODE_COUNT; i++)
    {
        float phase = (float)i * 0.37f;
        float cycle = fmodf(elapsed * 0.8f + phase, 1.0f);
        float beat = 0.5f + 0.5f * sinf(elapsed * 3.0f + phase * 6.0f);

        // The three big hubs pulse a little stronger than the small junctions
        float size = (i < 3) ? 1.0f : 0.6f;

        float cx = toX(nodeX[i]);
        float cy = toY(nodeY[i]);

        drawGlow(cx, cy, 26.0f * scale * size, warm, 0.30f + 0.25f * beat);

        float ringRadius = (10.0f + 30.0f * cycle) * scale * size;

        DrawCircleLinesV(Vector2{ cx, cy }, ringRadius, Theme::withAlpha(warm, (1.0f - cycle) * 0.6f));
    }
}

void CampaignMap::drawTitleShimmer() const
{
    float period = 7.0f;
    float duration = 1.7f;

    float progress = fmodf(elapsed, period) / duration;

    if (progress > 1.0f)
    {
        return;
    }

    // Logo, "VAULT HEIST" and the CAMPAIGN MAP plaque
    float left = toX(565.0f);
    float top = toY(62.0f);
    float width = 540.0f * scale;
    float height = 156.0f * scale;

    float cx = left - 60.0f * scale + progress * (width + 120.0f * scale);
    float slant = 24.0f * scale;

    BeginScissorMode((int)left, (int)top, (int)width, (int)height);
    BeginBlendMode(BLEND_ADDITIVE);

    drawSweep(cx, top, top + height, 90.0f * scale, slant, Theme::withAlpha(accentRedLight(), 0.07f));
    drawSweep(cx, top, top + height, 54.0f * scale, slant, Theme::withAlpha(accentRedLight(), 0.10f));
    drawSweep(cx, top, top + height, 22.0f * scale, slant, Theme::withAlpha(WHITE, 0.16f));

    EndBlendMode();
    EndScissorMode();
}

void CampaignMap::drawActDimming() const
{
    float strongest = 0.0f;

    for (int i = 0; i < ACT_COUNT; i++)
    {
        if (actHover[i] > strongest)
        {
            strongest = actHover[i];
        }
    }

    if (strongest < 0.01f)
    {
        return;
    }

    Vector2 points[POLY_POINTS];

    for (int i = 0; i < ACT_COUNT; i++)
    {
        float dim = strongest * (1.0f - actHover[i]) * (1.0f - actSelect[i]) * 0.30f;

        if (dim < 0.005f)
        {
            continue;
        }

        getZonePoints(i, points);

        Vector2 center = zoneCenter(i);
        float radius = distanceBetween(points[0], center);

        DrawCircleV(center, radius, Theme::withAlpha(BLACK, dim));
    }
}

void CampaignMap::drawActEffects() const
{
    float pulse = 0.5f + 0.5f * sinf(elapsed * 4.0f);

    Color amber = Color{ 255, 75, 65, 255 };

    Vector2 points[POLY_POINTS];
    Vector2 plate[6];

    for (int i = 0; i < ACT_COUNT; i++)
    {
        float amount = actHover[i];

        if (amount < 0.01f)
        {
            continue;
        }

        getZonePoints(i, points);

        Vector2 center = zoneCenter(i);
        float radius = distanceBetween(points[0], center);

        // Red tint inside the island and a soft halo around its ring
        BeginBlendMode(BLEND_ADDITIVE);

        DrawCircleV(center, radius, Theme::withAlpha(accentRed(), amount * (0.05f + 0.05f * pulse)));
        drawRingHalo(center, radius, 28.0f * scale, amount * (0.24f + 0.10f * pulse), amber);

        EndBlendMode();

        // Crisp bright ring exactly on the island's metal frame
        DrawRing(center, radius - 1.5f * scale, radius + 2.5f * scale, 0.0f, 360.0f, 96, Theme::withAlpha(accentRedLight(), amount));

        // Three sparks travelling around the ring
        BeginBlendMode(BLEND_ADDITIVE);

        for (int k = 0; k < 3; k++)
        {
            float angle = elapsed * 1.4f + (float)k * 2.0944f;
            Vector2 spark = Vector2{ center.x + cosf(angle) * radius, center.y + sinf(angle) * radius };

            DrawCircleV(spark, 9.0f * scale, Theme::withAlpha(amber, amount * 0.45f));
            DrawCircleV(spark, 3.2f * scale, Theme::withAlpha(WHITE, amount));
        }

        EndBlendMode();

        if (pressedAct == i)
        {
            DrawCircleV(center, radius, Theme::withAlpha(BLACK, 0.22f));
        }

        // Name plate: highlight, light sweep and outline follow the plate's pointed shape
        Rectangle banner = bannerRect(i);

        makeHexagon(banner, banner.height * 0.45f, plate);

        BeginBlendMode(BLEND_ADDITIVE);
        drawPolygonFill(plate, 6, Theme::withAlpha(accentRed(), amount * (0.16f + 0.10f * pulse)));
        EndBlendMode();

        float phase = fmodf(elapsed * 0.9f + (float)i * 0.3f, 1.6f);

        if (phase <= 1.0f)
        {
            float cx = banner.x - 40.0f * scale + phase * (banner.width + 80.0f * scale);

            BeginScissorMode((int)banner.x, (int)banner.y, (int)banner.width, (int)banner.height);
            BeginBlendMode(BLEND_ADDITIVE);

            drawSweep(cx, banner.y, banner.y + banner.height, 40.0f * scale, 10.0f * scale, Theme::withAlpha(accentRedLight(), amount * 0.16f));
            drawSweep(cx, banner.y, banner.y + banner.height, 14.0f * scale, 10.0f * scale, Theme::withAlpha(WHITE, amount * 0.30f));

            EndBlendMode();
            EndScissorMode();
        }

        drawPolygonOutline(plate, 6, 2.0f, Theme::withAlpha(accentRedLight(), amount));

        bool locked = levelManager != 0 && levelManager->IsLoaded() && !levelManager->IsActUnlocked(i);
        if (locked)
        {
            DrawText("LOCKED", (int)(banner.x + banner.width - 84.0f * scale),
                (int)(banner.y + banner.height / 2.0f - 8.0f * scale), (int)(16.0f * scale),
                Theme::withAlpha(Theme::textMuted(), 0.95f));
        }

        // Star medals
        int starCount = locked ? 1 : IMAGE_STARS;

        for (int k = 0; k < starCount; k++)
        {
            float imageX = STAR_CENTER_X[i] + ((float)k - (float)(starCount - 1) / 2.0f) * STAR_GAP;

            float sx = toX(imageX);
            float sy = toY(STAR_CENTER_Y[i]);
            float cycle = fmodf(elapsed * 1.1f + (float)k * 0.5f, 1.0f);

            BeginBlendMode(BLEND_ADDITIVE);
            drawGlow(sx, sy, 30.0f * scale, Color{ 255, 120, 110, 255 }, amount * (0.45f + 0.25f * pulse));
            EndBlendMode();

            DrawCircleLinesV(Vector2{ sx, sy }, (14.0f + 14.0f * cycle) * scale, Theme::withAlpha(accentRedLight(), amount * (1.0f - cycle) * 0.9f));
        }
    }
}

void CampaignMap::drawSelectedEffects() const
{
    float pulse = 0.5f + 0.5f * sinf(elapsed * 3.0f);

    Color selected = Color{ 255, 50, 50, 255 };

    Vector2 points[POLY_POINTS];

    for (int i = 0; i < ACT_COUNT; i++)
    {
        float amount = actSelect[i];

        if (amount < 0.01f)
        {
            continue;
        }

        getZonePoints(i, points);

        Vector2 center = zoneCenter(i);
        float radius = distanceBetween(points[0], center);

        BeginBlendMode(BLEND_ADDITIVE);
        drawRingHalo(center, radius, 22.0f * scale, amount * (0.20f + 0.14f * pulse), selected);
        EndBlendMode();

        // Steady ring on the frame plus four arcs slowly turning around it
        DrawRing(center, radius - 1.0f * scale, radius + 2.0f * scale, 0.0f, 360.0f, 96, Theme::withAlpha(selected, amount * (0.55f + 0.30f * pulse)));

        float spin = elapsed * 40.0f;

        for (int k = 0; k < 4; k++)
        {
            float start = spin + (float)k * 90.0f;

            DrawRing(center, radius + 6.0f * scale, radius + 9.0f * scale, start, start + 50.0f, 24, Theme::withAlpha(selected, amount * (0.65f + 0.30f * pulse)));
        }

        // Check badge on the upper-right of the ring
        Vector2 c = Vector2{ center.x + radius * 0.7071f, center.y - radius * 0.7071f };
        float r = 13.0f * scale;
        float s = scale;
        Color dark = Theme::withAlpha(Theme::background(), amount);

        DrawCircleV(c, r + 2.0f * s, Theme::withAlpha(Theme::background(), amount));
        DrawCircleV(c, r, Theme::withAlpha(accentRedLight(), amount));
        DrawLineEx(Vector2{ c.x - 5.0f * s, c.y }, Vector2{ c.x - 1.0f * s, c.y + 5.0f * s }, 3.0f * s, dark);
        DrawLineEx(Vector2{ c.x - 1.0f * s, c.y + 5.0f * s }, Vector2{ c.x + 6.0f * s, c.y - 5.0f * s }, 3.0f * s, dark);
    }
}

void CampaignMap::drawButtonEffects() const
{
    float pulse = 0.5f + 0.5f * sinf(elapsed * 4.0f);

    for (int i = 0; i < BUTTON_COUNT; i++)
    {
        Rectangle rect = buttonRect(i);
        float point = rect.height * 0.42f;
        float amount = buttonHover[i];
        float inset = 3.0f * scale;

        Rectangle inner = Rectangle{ rect.x + inset, rect.y + inset, rect.width - inset * 2.0f, rect.height - inset * 2.0f };

        // Red flash when SELECT ACT is used with nothing chosen
        if (i == BUTTON_SELECT && noticeTimer > 0.0f)
        {
            float flash = clamp01(noticeTimer * 2.0f);

            drawButtonOutline(inner, point - inset * 0.5f, 3.0f * scale + 0.5f, Theme::withAlpha(redAlert(), flash));
        }

        if (amount < 0.01f)
        {
            continue;
        }

        // Red fill and a soft halo just outside the frame
        BeginBlendMode(BLEND_ADDITIVE);

        drawButtonShape(rect, point, Theme::withAlpha(accentRed(), amount * (0.08f + 0.07f * pulse)));

        Rectangle halo = Rectangle{ rect.x - 3.0f * scale, rect.y - 3.0f * scale, rect.width + 6.0f * scale, rect.height + 6.0f * scale };

        drawButtonOutline(halo, point + 3.0f * scale, 6.0f * scale, Theme::withAlpha(accentRed(), amount * (0.10f + 0.08f * pulse)));

        EndBlendMode();

        float phase = fmodf(elapsed * 0.9f, 1.6f);

        if (phase <= 1.0f)
        {
            float cx = rect.x - 60.0f * scale + phase * (rect.width + 120.0f * scale);

            BeginScissorMode((int)rect.x, (int)rect.y, (int)rect.width, (int)rect.height);
            BeginBlendMode(BLEND_ADDITIVE);

            drawSweep(cx, rect.y, rect.y + rect.height, 60.0f * scale, 14.0f * scale, Theme::withAlpha(accentRedLight(), amount * 0.10f));
            drawSweep(cx, rect.y, rect.y + rect.height, 22.0f * scale, 14.0f * scale, Theme::withAlpha(WHITE, amount * 0.20f));

            EndBlendMode();
            EndScissorMode();
        }

        drawButtonOutline(inner, point - inset * 0.5f, 2.5f * scale + 0.5f, Theme::withAlpha(accentRedLight(), amount));

        if (pressedButton == i)
        {
            drawButtonShape(rect, point, Theme::withAlpha(BLACK, 0.25f));
        }

        // Side arrows just outside the pointed ends
        float bob = 4.0f * scale * sinf(elapsed * 5.0f);
        float midY = rect.y + rect.height / 2.0f;
        float leftX = rect.x - 16.0f * scale + bob;
        float rightX = rect.x + rect.width + 16.0f * scale - bob;
        float s = 7.0f * scale;

        Color marker = Theme::withAlpha(accentRed(), amount);

        DrawTriangle(
            Vector2{ leftX - s, midY - s * 1.4f },
            Vector2{ leftX - s, midY + s * 1.4f },
            Vector2{ leftX + s, midY },
            marker);

        DrawTriangle(
            Vector2{ rightX - s, midY },
            Vector2{ rightX + s, midY + s * 1.4f },
            Vector2{ rightX + s, midY - s * 1.4f },
            marker);
    }
}

void CampaignMap::drawEmbers() const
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

        DrawCircleV(Vector2{ x, y }, emberSize[i] * 2.2f, Theme::withAlpha(Color{ 230, 30, 40, 255 }, alpha * 0.22f));
        DrawCircleV(Vector2{ x, y }, emberSize[i], Theme::withAlpha(Color{ 255, 120, 110, 255 }, alpha * 0.9f));
    }
}

void CampaignMap::drawTooltip() const
{
    int act = -1;
    float strongest = 0.05f;

    for (int i = 0; i < ACT_COUNT; i++)
    {
        if (actHover[i] > strongest)
        {
            strongest = actHover[i];
            act = i;
        }
    }

    if (act < 0)
    {
        return;
    }

    const char* hint = "Click to select this act";

    if (selectedAct == act + 1)
    {
        hint = "Selected - click again to enter";
    }

    int titleSize = Theme::FONT_BODY + 2;
    int hintSize = Theme::FONT_SMALL - 3;

    const char* title = TextFormat("%s - %s", actNames[act], ACT_SUBTITLES[act]);

    int titleWidth = MeasureText(title, titleSize);
    int hintWidth = MeasureText(hint, hintSize);

    float width = (float)titleWidth;

    if (hintWidth > titleWidth)
    {
        width = (float)hintWidth;
    }

    width = width + 28.0f;

    float height = 62.0f;

    Vector2 mouse = GetMousePosition();

    float x = mouse.x + 20.0f;
    float y = mouse.y + 26.0f;

    if (x + width > (float)Theme::WINDOW_WIDTH - 8.0f)
    {
        x = mouse.x - width - 14.0f;
    }

    if (y + height > (float)Theme::WINDOW_HEIGHT - 8.0f)
    {
        y = mouse.y - height - 14.0f;
    }

    if (x < 8.0f)
    {
        x = 8.0f;
    }

    if (y < 8.0f)
    {
        y = 8.0f;
    }

    Rectangle panel = Rectangle{ x, y, width, height };
    float alpha = strongest;

    DrawRectangleRec(panel, Theme::withAlpha(redPanel(), alpha * 0.96f));
    DrawRectangleLinesEx(panel, 2.0f, Theme::withAlpha(redBorder(), alpha));
    DrawRectangle((int)panel.x, (int)panel.y, (int)panel.width, 4, Theme::withAlpha(accentRed(), alpha));

    DrawText(title, (int)panel.x + 14, (int)panel.y + 11, titleSize, Theme::withAlpha(accentRed(), alpha));
    DrawText(hint, (int)panel.x + 14, (int)panel.y + 40, hintSize, Theme::withAlpha(redMuted(), alpha));
}

void CampaignMap::drawStatusText() const
{
    const char* text = 0;
    Color color = accentRedLight();
    float alpha = 1.0f;

    if (noticeTimer > 0.0f)
    {
        text = "Choose an act first";
        color = redAlert();
        alpha = clamp01(noticeTimer * 2.0f);
    }
    else
    {
        if (selectedAct > 0)
        {
            text = TextFormat("Selected: %s - %s", actNames[selectedAct - 1], ACT_SUBTITLES[selectedAct - 1]);
        }
    }

    if (text == 0)
    {
        return;
    }

    int fontSize = Theme::FONT_BODY - 2;
    int width = MeasureText(text, fontSize);

    float cx = toX(836.0f);
    float cy = toY(786.0f);

    Rectangle pill = Rectangle{
        cx - (float)width / 2.0f - 16.0f,
        cy - 16.0f,
        (float)width + 32.0f,
        32.0f };

    DrawRectangleRec(pill, Theme::withAlpha(BLACK, 0.55f * alpha));
    DrawRectangleLinesEx(pill, 1.0f, Theme::withAlpha(color, 0.7f * alpha));
    DrawText(text, (int)(cx - (float)width / 2.0f), (int)(cy - (float)fontSize / 2.0f), fontSize, Theme::withAlpha(color, alpha));
}

void CampaignMap::drawFooter() const
{
    const char* text = "CLICK or 1-5: choose act    ARROWS: move    ENTER: select    ESC: back";

    int fontSize = Theme::FONT_SMALL - 5;
    int width = MeasureText(text, fontSize);
    int x = (Theme::WINDOW_WIDTH - width) / 2;
    int y = Theme::WINDOW_HEIGHT - 16;

    DrawText(text, x + 1, y + 1, fontSize, Theme::withAlpha(BLACK, 0.8f));
    DrawText(text, x, y, fontSize, redMuted());
}

void CampaignMap::drawIntroFade() const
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

void CampaignMap::draw() const
{
    if (textureLoaded)
    {
        drawBackgroundImage();

        BeginBlendMode(BLEND_ADDITIVE);
        drawAmbient();
        EndBlendMode();

        drawTitleShimmer();
        drawActDimming();
        drawActEffects();
        if (levelManager != 0 && levelManager->IsLoaded())
        {
            for (int i = 0; i < ACT_COUNT; ++i)
            {
                if (!levelManager->IsActUnlocked(i))
                {
                    Rectangle b = bannerRect(i);
                    DrawRectangleRec(b, Theme::withAlpha(BLACK, 0.38f));
                    DrawRectangleLinesEx(b, 2.0f, Theme::withAlpha(Theme::textMuted(), 0.75f));
                    const char* lockLabel = "LOCKED";
                    int fs = Theme::FONT_SMALL;
                    DrawText(lockLabel, (int)(b.x + (b.width - MeasureText(lockLabel, fs)) / 2.0f),
                        (int)(b.y + (b.height - fs) / 2.0f), fs, Theme::withAlpha(Theme::textMuted(), 0.95f));
                }
            }
        }
        drawSelectedEffects();
    }
    else
    {
        drawFallbackBackground();
        drawActDimming();
        drawActEffects();
        if (levelManager != 0 && levelManager->IsLoaded())
        {
            for (int i = 0; i < ACT_COUNT; ++i)
            {
                if (!levelManager->IsActUnlocked(i))
                {
                    Rectangle b = bannerRect(i);
                    DrawRectangleRec(b, Theme::withAlpha(BLACK, 0.38f));
                    DrawRectangleLinesEx(b, 2.0f, Theme::withAlpha(Theme::textMuted(), 0.75f));
                    const char* lockLabel = "LOCKED";
                    int fs = Theme::FONT_SMALL;
                    DrawText(lockLabel, (int)(b.x + (b.width - MeasureText(lockLabel, fs)) / 2.0f),
                        (int)(b.y + (b.height - fs) / 2.0f), fs, Theme::withAlpha(Theme::textMuted(), 0.95f));
                }
            }
        }
        drawSelectedEffects();
    }

    drawButtonEffects();

    BeginBlendMode(BLEND_ADDITIVE);
    drawEmbers();
    EndBlendMode();

    drawStatusText();
    drawTooltip();
    drawFooter();
    drawIntroFade();
}