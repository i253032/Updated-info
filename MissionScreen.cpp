#include "MissionScreen.h"
#include "Graph.h"
#include "Act2Rules.h"
#include "Act3Rules.h"
#include "Theme.h"
#include <cmath>
#include <cstdio>
#include <cstring>

static float BaseNodeRadius() { return 26.0f; }
static int FinalStep() { return 4; }
static float Clock() { return (float)GetTime(); }

static Color NCyan() { return Color{ 255, 42, 52, 255 }; }
static Color NCyanSoft() { return Color{ 255, 198, 198, 255 }; }
static Color NMagenta() { return Color{ 255, 72, 62, 255 }; }
static Color NViolet() { return Color{ 122, 124, 136, 255 }; }
static Color NIndigo() { return Color{ 30, 16, 20, 255 }; }
static Color NBg() { return Color{ 7, 7, 9, 255 }; }
static Color NBgAlt() { return Color{ 22, 18, 22, 255 }; }
static Color NLime() { return Color{ 116, 236, 82, 255 }; }
static Color NAlert() { return Color{ 255, 158, 36, 255 }; }
static Color NGold() { return Color{ 255, 208, 72, 255 }; }
static Color NSky() { return Color{ 76, 196, 255, 255 }; }
static Color NText() { return Color{ 240, 240, 244, 255 }; }
static Color NMuted() { return Color{ 152, 152, 162, 255 }; }

static Color ComponentTint(int componentId)
{
    switch ((componentId - 1) % 5)
    {
    case 0: return Color{ 116, 236, 82, 255 };
    case 1: return Color{ 255, 158, 36, 255 };
    case 2: return Color{ 76, 196, 255, 255 };
    case 3: return Color{ 214, 118, 255, 255 };
    default: return Color{ 255, 82, 118, 255 };
    }
}

static const char* DefaultStageName(int index)
{
    const char* names[5] = { "BOOT", "SCAN", "PROCESS", "VERIFY", "COMPLETE" };
    if (index < 0) index = 0;
    if (index > 4) index = 4;
    return names[index];
}

static const char* Act2StageLabel(int levelNum, int index)
{
    if (index < 0) index = 0;
    if (index > 4) index = 4;
    if (levelNum == 1)
    {
        const char* names[5] = { "1. INIT SRC", "2. SELECT MIN", "3. RELAX EDGES", "4. VERIFY PATH", "5. COMPLETE" };
        return names[index];
    }
    const char* names[5] = { "1. INIT SRC", "2. RELAX PASSES", "3. CYCLE CHECK", "4. VERIFY Q&A", "5. COMPLETE" };
    return names[index];
}

static const char* MissionObjectiveSummary(int actNum, int levelNum)
{
    if (actNum == 2 && levelNum == 1) return "Find the shortest weighted escape route from source to target using Dijkstra's algorithm.";
    if (actNum == 2 && levelNum == 2) return "Detect negative toll cycles and compute shortest paths using Bellman-Ford edge relaxation.";
    if (actNum == 3 && levelNum == 1) return "Build the minimum-cost getaway relay network using Kruskal's algorithm and Union-Find.";
    if (actNum == 3 && levelNum == 2) return "Grow the minimum spanning backbone outward from the start node using Prim's algorithm.";
    if (actNum == 4 && levelNum == 1) return "Order dependent heist tasks into a valid topological execution sequence using Kahn's algorithm.";
    if (actNum == 4 && levelNum == 2) return "Partition operatives into two conflict-free teams using 2-coloring bipartite graph verification.";
    if (actNum == 5 && levelNum == 1) return "Identify critical bridges and articulation points whose failure disconnects the escape network.";
    if (actNum == 5 && levelNum == 2) return "Maximize simultaneous escape throughput from source to sink using Edmonds-Karp max flow.";
    return "Analyze the graph network and step through the algorithm to complete the mission objective.";
}

static void SanitizeAsciiText(const char* src, char* dst, int dstSize)
{
    if (dst == 0 || dstSize <= 0) return;
    if (src == 0) { dst[0] = '\0'; return; }

    int out = 0;
    const unsigned char* p = (const unsigned char*)src;
    while (*p != '\0' && out < dstSize - 4)
    {
        if (p[0] == 0xE2 && p[1] == 0x86 && p[2] == 0x92)
        {
            dst[out++] = '-';
            dst[out++] = '>';
            p += 3;
        }
        else if (p[0] == 0xE2 && p[1] == 0x80 && (p[2] == 0x93 || p[2] == 0x94))
        {
            dst[out++] = '-';
            p += 3;
        }
        else if (p[0] == 0xE2 && p[1] == 0x89 && p[2] == 0xA4)
        {
            dst[out++] = '<';
            dst[out++] = '=';
            p += 3;
        }
        else if (p[0] == 0xE2 && p[1] == 0x88 && p[2] == 0x9E)
        {
            dst[out++] = 'I';
            dst[out++] = 'N';
            dst[out++] = 'F';
            p += 3;
        }
        else if (p[0] >= 0x80)
        {
            p++;
            while ((*p & 0xC0) == 0x80) p++;
            if (out > 0 && dst[out - 1] != ' ') dst[out++] = '-';
        }
        else
        {
            dst[out++] = (char)*p++;
        }
    }
    dst[out] = '\0';
}

static void DrawLevelText(const FontManager* fm, const char* text, int x, int y, int fontSize, Color color)
{
    if (text == 0) return;
    char clean[320];
    SanitizeAsciiText(text, clean, sizeof(clean));
    // Project font only (assets/Fonts) - never raylib's DrawText.
    if (fm != 0) fm->drawText(clean, x, y, fontSize, color);
}

static int MeasureLevelText(const FontManager* fm, const char* text, int fontSize)
{
    if (text == 0) return 0;
    char clean[320];
    SanitizeAsciiText(text, clean, sizeof(clean));
    return (fm != 0) ? fm->measureText(clean, fontSize) : 0;
}

static void DrawClippedText(const FontManager* fm, const char* text, int x, int y, int maxWidth, int fontSize, Color color)
{
    if (text == 0 || maxWidth <= 8) return;
    char clean[320];
    SanitizeAsciiText(text, clean, sizeof(clean));

    if (MeasureLevelText(fm, clean, fontSize) <= maxWidth)
    {
        DrawLevelText(fm, clean, x, y, fontSize, color);
        return;
    }

    char buf[200];
    int len = (int)strlen(clean);
    if (len > 194) len = 194;
    for (int i = len; i >= 1; i--)
    {
        memcpy(buf, clean, (size_t)i);
        buf[i] = '.';
        buf[i + 1] = '.';
        buf[i + 2] = '\0';
        if (MeasureLevelText(fm, buf, fontSize) <= maxWidth)
        {
            DrawLevelText(fm, buf, x, y, fontSize, color);
            return;
        }
    }
}

static void DrawWrappedText(const FontManager* fm, const char* text, int x, int y, int maxWidth, int lineHeight, int fontSize, Color color, int maxLines = 6)
{
    if (text == 0 || text[0] == '\0' || maxWidth <= 16) return;
    char clean[320];
    SanitizeAsciiText(text, clean, sizeof(clean));

    char line[256];
    int lineLen = 0;
    int lineCount = 0;
    int cursorY = y;
    const char* p = clean;

    while (*p != '\0')
    {
        while (*p == ' ') p++;
        if (*p == '\0') break;

        char word[128];
        int wLen = 0;
        while (*p != '\0' && *p != ' ' && *p != '\n' && wLen < 126)
        {
            word[wLen++] = *p++;
        }
        word[wLen] = '\0';

        char test[256];
        if (lineLen == 0)
        {
            snprintf(test, sizeof(test), "%s", word);
        }
        else
        {
            snprintf(test, sizeof(test), "%s %s", line, word);
        }

        if (MeasureLevelText(fm, test, fontSize) <= maxWidth || lineLen == 0)
        {
            snprintf(line, sizeof(line), "%s", test);
            lineLen = (int)strlen(line);
        }
        else
        {
            if (lineCount + 1 >= maxLines)
            {
                DrawClippedText(fm, line, x, cursorY, maxWidth, fontSize, color);
                return;
            }
            DrawLevelText(fm, line, x, cursorY, fontSize, color);
            lineCount++;
            cursorY += lineHeight;
            snprintf(line, sizeof(line), "%s", word);
            lineLen = (int)strlen(line);
        }

        if (*p == '\n')
        {
            if (lineCount + 1 >= maxLines)
            {
                DrawClippedText(fm, line, x, cursorY, maxWidth, fontSize, color);
                return;
            }
            DrawLevelText(fm, line, x, cursorY, fontSize, color);
            lineCount++;
            cursorY += lineHeight;
            line[0] = '\0';
            lineLen = 0;
            p++;
        }
    }

    if (lineLen > 0 && lineCount < maxLines)
    {
        DrawLevelText(fm, line, x, cursorY, fontSize, color);
    }
}

static float Ease(float t)
{
    t = MissionUi::clamp01(t);
    return t * t * (3.0f - 2.0f * t);
}

static void DrawTriSafe(Vector2 a, Vector2 b, Vector2 c, Color color)
{
    float cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    if (cross > 0.0f) DrawTriangle(a, c, b, color);
    else DrawTriangle(a, b, c, color);
}

static void DrawDiamond(float cx, float cy, float r, Color color)
{
    DrawTriSafe(Vector2{ cx, cy - r }, Vector2{ cx - r, cy }, Vector2{ cx, cy + r }, color);
    DrawTriSafe(Vector2{ cx, cy - r }, Vector2{ cx, cy + r }, Vector2{ cx + r, cy }, color);
}

static void DrawStarShape(Vector2 center, float outerR, float innerR, Color fill, Color outline)
{
    Vector2 pts[10];
    for (int i = 0; i < 10; i++)
    {
        float angle = (-90.0f + 36.0f * (float)i) * DEG2RAD;
        float r = (i % 2 == 0) ? outerR : innerR;
        pts[i] = Vector2{ center.x + cosf(angle) * r, center.y + sinf(angle) * r };
    }
    for (int i = 0; i < 10; i++)
    {
        DrawTriSafe(center, pts[i], pts[(i + 1) % 10], fill);
    }
    for (int i = 0; i < 10; i++)
    {
        DrawLineEx(pts[i], pts[(i + 1) % 10], 1.6f, outline);
    }
}

static int MeasureSpaced(const FontManager* fm, const char* text, int fontSize, int spacing)
{
    if (text == 0) return 0;
    int len = (int)strlen(text), w = 0;
    char ch[2] = { 0, 0 };
    for (int i = 0; i < len; i++)
    {
        ch[0] = text[i];
        w += MeasureLevelText(fm, ch, fontSize) + (i < len - 1 ? spacing : 0);
    }
    return w;
}

static void DrawSpaced(const FontManager* fm, const char* text, int x, int y, int fontSize, int spacing, Color color)
{
    if (text == 0) return;
    int len = (int)strlen(text), cursor = x;
    char ch[2] = { 0, 0 };
    for (int i = 0; i < len; i++)
    {
        ch[0] = text[i];
        DrawLevelText(fm, ch, cursor, y, fontSize, color);
        cursor += MeasureLevelText(fm, ch, fontSize) + spacing;
    }
}

static void DrawSpacedCentered(const FontManager* fm, const char* text, int cx, int y, int fontSize, int spacing, Color color)
{
    DrawSpaced(fm, text, cx - MeasureSpaced(fm, text, fontSize, spacing) / 2, y, fontSize, spacing, color);
}

static void DrawTextGlow(const FontManager* fm, const char* text, int x, int y, int fontSize, Color color)
{
    int offset = (fmodf(Clock(), 5.0f) < 0.1f) ? 4 : 1;
    DrawLevelText(fm, text, x - offset, y, fontSize, Theme::withAlpha(NMagenta(), 0.55f));
    DrawLevelText(fm, text, x + offset, y, fontSize, Theme::withAlpha(NCyan(), 0.55f));
    DrawLevelText(fm, text, x, y, fontSize, color);
}

static void DrawHexOutline(Vector2 c, float r, float rot, float thick, Color color)
{
    for (int k = 0; k < 6; k++)
    {
        float a1 = (rot + 60.0f * (float)k) * DEG2RAD;
        float a2 = (rot + 60.0f * (float)(k + 1)) * DEG2RAD;
        DrawLineEx(Vector2{ c.x + cosf(a1) * r, c.y + sinf(a1) * r },
            Vector2{ c.x + cosf(a2) * r, c.y + sinf(a2) * r }, thick, color);
    }
}

static void DrawFrame(Rectangle r, bool ornate, float bracketLength)
{
    float c = ornate ? 14.0f : 8.0f;
    MissionUi::hexOutline(r, c, 1.5f, Theme::withAlpha(NCyan(), 0.45f));
    if (!ornate) return;
    Color tick = Theme::withAlpha(NCyan(), 0.5f);
    float in = 8.0f;
    DrawLineEx(Vector2{ r.x + in, r.y + in }, Vector2{ r.x + in + bracketLength, r.y + in }, 1.0f, tick);
    DrawLineEx(Vector2{ r.x + in, r.y + in }, Vector2{ r.x + in, r.y + in + bracketLength }, 1.0f, tick);
    DrawLineEx(Vector2{ r.x + r.width - in, r.y + in }, Vector2{ r.x + r.width - in - bracketLength, r.y + in }, 1.0f, tick);
    DrawLineEx(Vector2{ r.x + r.width - in, r.y + in }, Vector2{ r.x + r.width - in, r.y + in + bracketLength }, 1.0f, tick);
    DrawLineEx(Vector2{ r.x + in, r.y + r.height - in }, Vector2{ r.x + in + bracketLength, r.y + r.height - in }, 1.0f, tick);
    DrawLineEx(Vector2{ r.x + in, r.y + r.height - in }, Vector2{ r.x + in, r.y + r.height - in - bracketLength }, 1.0f, tick);
    DrawLineEx(Vector2{ r.x + r.width - in, r.y + r.height - in }, Vector2{ r.x + r.width - in - bracketLength, r.y + r.height - in }, 1.0f, tick);
    DrawLineEx(Vector2{ r.x + r.width - in, r.y + r.height - in }, Vector2{ r.x + r.width - in, r.y + r.height - in - bracketLength }, 1.0f, tick);
}

static void DrawLockReticle(const FontManager* fm, Vector2 center, float radius, float elapsed)
{
    float d = radius + 9.0f + 3.0f * sinf(elapsed * 4.0f);
    float l = 9.0f;
    for (int sx = -1; sx <= 1; sx += 2)
    {
        for (int sy = -1; sy <= 1; sy += 2)
        {
            Vector2 p = Vector2{ center.x + (float)sx * d, center.y + (float)sy * d };
            DrawLineEx(p, Vector2{ p.x - (float)sx * l, p.y }, 2.0f, NMagenta());
            DrawLineEx(p, Vector2{ p.x, p.y - (float)sy * l }, 2.0f, NMagenta());
        }
    }
    const char* tag = "LOCKED";
    int tw = MeasureSpaced(fm, tag, 11, 2);
    Rectangle plate = Rectangle{ center.x - (float)tw / 2.0f - 7.0f, center.y - d - 26.0f, (float)tw + 14.0f, 17.0f };
    MissionUi::hexFill(plate, 4.0f, Theme::withAlpha(NMagenta(), 0.25f));
    MissionUi::hexOutline(plate, 4.0f, 1.0f, NMagenta());
    DrawSpacedCentered(fm, tag, (int)center.x, (int)plate.y + 3, 11, 2, WHITE);
}

static void DrawMapDecor(const FontManager* fm, Rectangle area, const char* mapTitle)
{
    float t = Clock();
    int x = (int)area.x, y = (int)area.y, w = (int)area.width, h = (int)area.height;
    float cx = area.x + area.width / 2.0f;
    DrawRectangle(x, y, w, h, Theme::withAlpha(NViolet(), 0.05f));
    for (int i = 0; i < 10; i++)
    {
        float f = fmodf((float)i * 0.1f + t * 0.04f, 1.0f);
        DrawLine(x, (int)(area.y + area.height * f), x + w, (int)(area.y + area.height * f), Theme::withAlpha(NCyan(), 0.03f + 0.07f * f));
    }
    for (int i = -5; i <= 5; i++)
        DrawLine((int)(cx + (float)i * area.width * 0.04f), y, (int)(cx + (float)i * area.width * 0.11f), y + h, Theme::withAlpha(NCyan(), 0.05f));
    if (fmodf(t, 1.0f) < 0.65f) DrawRectangle(x + 22, y + 17, 6, 6, NMagenta());
    DrawSpaced(fm, mapTitle, x + 36, y + 14, 12, 3, Theme::withAlpha(NCyan(), 0.85f));
}

static int FindVertexIndexById(const LevelData* data, int vertexId)
{
    if (data == 0) return -1;
    for (int i = 0; i < data->graph.vertexCount; ++i)
        if (data->graph.vertices[i].id == vertexId) return i;
    return -1;
}

static bool IsValidEdge(const LevelData* data, const LevelEdgeData& edge)
{
    return data != 0 && FindVertexIndexById(data, edge.from) >= 0 && FindVertexIndexById(data, edge.to) >= 0;
}

static const char* GetVertexDisplayName(const LevelVertexData& vertex)
{
    return vertex.label.empty() ? TextFormat("Node %d", vertex.id) : vertex.label.c_str();
}

static void FormatCostValue(int costVal, int infVal, int minVal, char* outBuf, int bufSize)
{
    if (costVal >= infVal) snprintf(outBuf, (size_t)bufSize, "INF");
    else if (costVal <= minVal) snprintf(outBuf, (size_t)bufSize, "-INF");
    else snprintf(outBuf, (size_t)bufSize, "%d", costVal);
}

static float PointToSegmentDistance(Vector2 p, Vector2 a, Vector2 b)
{
    float vx = b.x - a.x;
    float vy = b.y - a.y;
    float lenSq = vx * vx + vy * vy;
    float t = (lenSq > 0.0001f) ? (((p.x - a.x) * vx + (p.y - a.y) * vy) / lenSq) : 0.0f;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    float projX = a.x + t * vx;
    float projY = a.y + t * vy;
    float dx = p.x - projX;
    float dy = p.y - projY;
    return sqrtf(dx * dx + dy * dy);
}

void MissionScreen::setFontManager(FontManager* manager) { fontManager = manager; }

MissionScreen::MissionScreen()
{
    levelManager = 0;
    fontManager = 0;
    routeReady = tollReady = kruskalReady = primReady = topologicalReady = bipartiteReady = weakPointReady = maxFlowReady = false;
    manualGroup = Level4_2::GROUP_A;
    act = 1; level = 1;
    selectedVertex = selectedEdge = hoveredButton = pressedButton = hoveredVertex = hoveredEdge = -1;
    hoveredCycleBtn = hoveredResultBtn = hoveredResultStar = -1;
    selectedResultStar = 0;
    currentStep = lastStep = 0;
    lastFeedbackIsError = false;
    autoSimulating = false;
    act2GuideFrontier = false;
    act2AutoPass = -1;
    autoStepTimer = 0.0f;
    act2RefOptimalCost = 0;
    act2PathVerified = false;
    act2PlayerPathLen = 0;
    act2GuardNotice[0] = '\0';
    hoveredAct3Btn = -1;
    act3BtnHover[0] = act3BtnHover[1] = 0.0f;
    act3HintActive = false;
    act3Notice[0] = '\0';
    elapsed = missionRunSeconds = introFade = timelineProgress = resultModalAnim = 0.0f;
    stageFade = 1.0f;

    layout = MissionUi::makeLayout();
    statusBar = Rectangle{ 28.0f, 100.0f, 1224.0f, 30.0f };
    graphArea = Rectangle{ 28.0f, 112.0f, 850.0f, 485.0f };
    rightPanel = Rectangle{ 895.0f, 112.0f, 357.0f, 485.0f };
    timelineArea = Rectangle{ 28.0f, 610.0f, 1224.0f, 82.0f };

    for (int i = 0; i < BUTTON_COUNT; i++) buttonHover[i] = 0.0f;
    for (int i = 0; i < 2; i++) cycleBtnHover[i] = 0.0f;
    for (int i = 0; i < 3; i++) resultBtnHover[i] = 0.0f;
    for (int i = 0; i < MAX_VISIBLE_VERTICES; i++) vertexHover[i] = 0.0f;
    for (int i = 0; i < MAX_VISIBLE_EDGES; i++) edgeHover[i] = 0.0f;
}

void MissionScreen::applyActLayout()
{
    statusBar = Rectangle{ 28.0f, 100.0f, 1224.0f, 30.0f };
    if (act == 2 || act == 3)
    {
        graphArea = Rectangle{ 28.0f, 136.0f, 850.0f, 464.0f };
        rightPanel = Rectangle{ 895.0f, 136.0f, 357.0f, 464.0f };
        timelineArea = Rectangle{ 28.0f, 608.0f, 1224.0f, 84.0f };
    }
    else
    {
        graphArea = Rectangle{ 28.0f, 112.0f, 850.0f, 485.0f };
        rightPanel = Rectangle{ 895.0f, 112.0f, 357.0f, 485.0f };
        timelineArea = Rectangle{ 28.0f, 610.0f, 1224.0f, 82.0f };
    }
}

// The mission engines own all Act 2 state; the screen only mirrors it.
void MissionScreen::syncAct2State()
{
    if (act != 2 || level != 1 || !routeReady) return;
    act2RefOptimalCost = routeMission.referenceCost() > 0 ? routeMission.referenceCost() : 0;
    act2PathVerified = routeMission.done() && routeMission.isVerified();
    act2PlayerPathLen = 0;
    for (int i = 0; i < routeMission.pathLen() && i < MAX_VISIBLE_VERTICES; i++)
    {
        int id = -1;
        if (routeMission.pathAt(i, id)) act2PlayerPath[act2PlayerPathLen++] = id;
    }
}

bool MissionScreen::isAct2SelectMinWaiting() const
{
    if (act != 2 || level != 1 || !routeReady) return false;
    return !routeMission.done() && routeMission.currentPhase() == RouteMission::PHASE_SELECT_VERTEX;
}

bool MissionScreen::isAct2PathVerifyActive() const
{
    if (act != 2 || level != 1 || !routeReady) return false;
    return !routeMission.done() && routeMission.currentPhase() == RouteMission::PHASE_RECONSTRUCT_PATH && !isAct2BudgetExhausted();
}

// True while STEP / RUN have algorithm work that is not a player decision.
bool MissionScreen::isAct2Stepping() const
{
    if (act != 2 || isAct2BudgetExhausted()) return false;
    if (level == 1) return routeReady && !routeMission.done() && routeMission.currentPhase() == RouteMission::PHASE_RELAX_EDGES;
    return tollReady && !tollMission.done() &&
        (tollMission.currentPhase() == TollTrapMission::PHASE_RELAX_PASSES ||
            tollMission.currentPhase() == TollTrapMission::PHASE_CYCLE_CHECK);
}

void MissionScreen::finishAct2Action(int mistakesBefore)
{
    syncAct2State();
    lastFeedbackIsError = getAct2Mistakes() > mistakesBefore;
    if (isMissionPassed() || isMissionFailed())
    {
        autoSimulating = false;
        currentStep = FinalStep();
    }
}

void MissionScreen::handleAct2Vertex(int vertexId)
{
    if (isAct2BudgetExhausted()) return;
    autoSimulating = false;
    act2GuardNotice[0] = '\0';
    int before = getAct2Mistakes();

    if (level == 1 && routeReady && !routeMission.done())
    {
        if (isAct2SelectMinWaiting() && routeMission.nodeSettled(vertexId))
        {
            snprintf(act2GuardNotice, sizeof(act2GuardNotice), "v%d is already settled -- select an unsettled vertex.", vertexId);
        }
        else if (routeMission.pickNode(vertexId))
        {
            act2GuideFrontier = false;
        }
    }
    else if (level == 2 && tollReady && tollMission.currentPhase() == TollTrapMission::PHASE_RECONSTRUCT_PATH)
    {
        tollMission.pickNode(vertexId);
    }
    finishAct2Action(before);
}

void MissionScreen::handleAct2Edge(int edgeIndex)
{
    LevelData* data = getCurrentLevel();
    if (data == 0 || level != 2 || !isAct2Stepping()) return;
    autoSimulating = false;
    act2GuardNotice[0] = '\0';
    int before = getAct2Mistakes();

    if (tollMission.currentPhase() == TollTrapMission::PHASE_CYCLE_CHECK)
    {
        snprintf(act2GuardNotice, sizeof(act2GuardNotice), "Pass V cycle scan active -- press STEP or RUN to finish checking.");
    }
    else
    {
        selectedEdge = edgeIndex;
        tollMission.checkRelaxAnswer(data->graph.edges[edgeIndex].from, data->graph.edges[edgeIndex].to);
    }
    finishAct2Action(before);
}

void MissionScreen::handleAct2Answer(bool answerYes)
{
    if (!cycleButtonsEnabled()) return;
    autoSimulating = false;
    act2GuardNotice[0] = '\0';
    int before = getAct2Mistakes();
    if (tollMission.currentQuestionStep() == 0) tollMission.checkNegCycleAnswer(answerYes);
    else tollMission.checkDestAffectedAnswer(answerYes);
    finishAct2Action(before);
}

int MissionScreen::getAct2MinUnsettledDist() const
{
    int minD = RouteMission::INF_COST;
    LevelData* data = getCurrentLevel();
    if (data == 0 || !routeReady) return minD;

    for (int i = 0; i < data->graph.vertexCount; i++)
    {
        int vid = data->graph.vertices[i].id;
        if (!routeMission.nodeSettled(vid))
        {
            int d = RouteMission::INF_COST;
            if (routeMission.distAt(vid, d) && d < minD)
            {
                minD = d;
            }
        }
    }
    return minD;
}

int MissionScreen::getAct2Mistakes() const
{
    if (act != 2) return 0;
    return level == 1 ? (routeReady ? routeMission.mistakes() : 0) : (tollReady ? tollMission.mistakes() : 0);
}

int MissionScreen::getAct2HeatBudget() const
{
    if (act != 2) return 0;
    return level == 1 ? (routeReady ? routeMission.heatBudget() : 0) : (tollReady ? tollMission.heatBudget() : 0);
}

int MissionScreen::getAct2Heat() const
{
    if (act != 2) return 0;
    return level == 1 ? (routeReady ? routeMission.heat() : 0) : (tollReady ? tollMission.heat() : 0);
}

bool MissionScreen::isAct2BudgetExhausted() const
{
    if (act != 2) return false;
    return level == 1 ? (routeReady && routeMission.isFailed()) : (tollReady && tollMission.isFailed());
}

// --- Act 3 (Kruskal / Prim): fully player-driven, zero automation ---------

bool MissionScreen::act3LevelReady() const
{
    if (act != 3) return false;
    return (level == 1) ? kruskalReady : primReady;
}

bool MissionScreen::act3LevelDone() const
{
    if (!act3LevelReady()) return false;
    return (level == 1) ? kruskalMission.done() : primMission.done();
}

bool MissionScreen::act3LevelFailed() const
{
    if (!act3LevelReady()) return false;
    return (level == 1) ? kruskalMission.isFailed() : primMission.isFailed();
}

bool MissionScreen::isAct3DecideActive() const
{
    // Only Kruskal (3.1) has an accept/reject decision step.
    return act == 3 && level == 1 && kruskalReady &&
        kruskalMission.currentPhase() == Level3_1::PHASE_DECIDE;
}

bool MissionScreen::isAct3QuestionActive() const
{
    if (act != 3 || !act3LevelReady()) return false;
    if (level == 1) return kruskalMission.currentPhase() == Level3_1::PHASE_VERIFY_QA;
    return primMission.currentPhase() == Level3_2::PHASE_VERIFY_QA;
}

bool MissionScreen::isAct3ResultActive() const
{
    return act == 3 && (act3LevelDone() || act3LevelFailed());
}

// Click a graph edge: routed straight to the mission engine's own clickEdge().
// The engine owns every rule (minimum-weight check, crossing check, cycle
// check); the screen only reports what happened.
void MissionScreen::handleAct3EdgeClick(int edgeIndex)
{
    LevelData* data = getCurrentLevel();
    if (data == 0 || !act3LevelReady() || act3LevelDone() || act3LevelFailed()) return;
    if (edgeIndex < 0 || edgeIndex >= data->graph.edgeCount) return;

    act3HintActive = false;
    act3Notice[0] = '\0';
    int edgeId = data->graph.edges[edgeIndex].id;

    if (level == 1) kruskalMission.clickEdge(edgeId);
    else primMission.clickEdge(edgeId);

    lastFeedbackIsError = (level == 1) ? kruskalMission.lastActionWasMistake() : primMission.lastActionWasMistake();
}

// ACCEPT / REJECT during Kruskal's PHASE_DECIDE. Never auto-chosen.
void MissionScreen::handleAct3Decide(bool acceptChoice)
{
    if (!isAct3DecideActive()) return;
    act3Notice[0] = '\0';
    kruskalMission.decide(acceptChoice);
    lastFeedbackIsError = kruskalMission.lastActionWasMistake();
}

// YES / NO on a post-MST verification question. Never auto-answered.
void MissionScreen::handleAct3Answer(bool yes)
{
    if (!isAct3QuestionActive()) return;
    act3Notice[0] = '\0';
    if (level == 1) kruskalMission.answerQuestion(yes);
    else primMission.answerQuestion(yes);
    lastFeedbackIsError = (level == 1) ? kruskalMission.lastActionWasMistake() : primMission.lastActionWasMistake();
}

// Shared slot for ACCEPT/REJECT (Kruskal decide) or YES/NO (verify Q&A).
Rectangle MissionScreen::act3DecisionButtonRect(int index) const
{
    float gap = 10.0f;
    float w = (rightPanel.width - 32.0f - gap) / 2.0f;
    float by = rightPanel.y + 234.0f;
    return Rectangle{ rightPanel.x + 16.0f + (float)index * (w + gap), by, w, 36.0f };
}

int MissionScreen::findAct3DecisionButtonAt(Vector2 mouse) const
{
    if (!isAct3DecideActive() && !isAct3QuestionActive()) return -1;
    for (int i = 0; i < 2; i++)
        if (CheckCollisionPointRec(mouse, act3DecisionButtonRect(i))) return i;
    return -1;
}

// High-contrast decision/question box: ACCEPT/REJECT for Kruskal's cycle
// check, or YES/NO for a post-MST verification question. Dual visual cue:
// color AND an explicit text tag, never color alone.
void MissionScreen::drawAct3DecisionBox() const
{
    bool deciding = isAct3DecideActive();
    bool questioning = isAct3QuestionActive();
    if (!deciding && !questioning) return;

    float x = rightPanel.x + 16.0f;
    float w = rightPanel.width - 32.0f;
    float y = rightPanel.y + 182.0f;
    Rectangle box = Rectangle{ x, y, w, 110.0f };

    float pulse = 0.5f + 0.5f * sinf(Clock() * 3.0f);
    MissionUi::hexFill(box, 8.0f, Theme::mix(NIndigo(), NGold(), 0.22f + 0.08f * pulse));
    MissionUi::hexOutline(box, 8.0f, 2.0f, NGold());

    if (deciding)
    {
        Edge cand;
        kruskalMission.candidateEdge(cand);
        int ru = -1, rv = -1;
        kruskalMission.findRoots(cand.getFrom(), cand.getTo(), ru, rv);
        char line[96];
        snprintf(line, sizeof(line), "[CHECK] e%d: v%d -> v%d (w=%d)", cand.getId(), cand.getFrom(), cand.getTo(), cand.getWeight());
        DrawClippedText(fontManager, line, (int)x + 10, (int)y + 8, (int)w - 20, 13, WHITE);
        char rootLine[96];
        snprintf(rootLine, sizeof(rootLine), "find(v%d)=v%d  find(v%d)=v%d  -> %s", cand.getFrom(), ru, cand.getTo(), rv,
            (ru == rv) ? "SAME [CYCLE]" : "DIFFERENT [MST]");
        DrawClippedText(fontManager, rootLine, (int)x + 10, (int)y + 28, (int)w - 20, 12, (ru == rv) ? NCyan() : NLime());

        const char* labels[2] = { "ACCEPT", "REJECT" };
        for (int i = 0; i < 2; i++)
        {
            Rectangle r = act3DecisionButtonRect(i);
            float hover = act3BtnHover[i];
            Color base = Theme::mix(NIndigo(), (i == 0) ? NLime() : NCyan(), 0.26f);
            MissionUi::hexFill(r, 6.0f, Theme::mix(base, NCyan(), hover * 0.2f));
            MissionUi::hexOutline(r, 6.0f, 1.6f, Theme::mix((i == 0) ? NLime() : NCyan(), WHITE, hover * 0.6f));
            int tw = MeasureSpaced(fontManager, labels[i], 13, 2);
            DrawSpaced(fontManager, labels[i], (int)(r.x + (r.width - (float)tw) * 0.5f), (int)(r.y + 10.0f), 13, 2, WHITE);
        }
        DrawClippedText(fontManager, "Keys: A / Y = Accept   R / N = Reject", (int)x + 10, (int)y + 94, (int)w - 20, 10, NMuted());
    }
    else
    {
        const char* qText = (level == 1) ? kruskalMission.questionText().c_str() : primMission.questionText().c_str();
        int qNum = (level == 1) ? kruskalMission.questionNumber() : primMission.questionNumber();
        char qLabel[24];
        snprintf(qLabel, sizeof(qLabel), "[CHECK] QUESTION %d / 2", qNum);
        DrawClippedText(fontManager, qLabel, (int)x + 10, (int)y + 6, (int)w - 20, 11, NGold());
        DrawWrappedText(fontManager, qText, (int)x + 10, (int)y + 22, (int)w - 20, 15, 13, WHITE, 3);

        const char* labels[2] = { "YES", "NO" };
        for (int i = 0; i < 2; i++)
        {
            Rectangle r = act3DecisionButtonRect(i);
            float hover = act3BtnHover[i];
            Color base = Theme::mix(NIndigo(), (i == 0) ? NLime() : NCyan(), 0.26f);
            MissionUi::hexFill(r, 6.0f, Theme::mix(base, NCyan(), hover * 0.2f));
            MissionUi::hexOutline(r, 6.0f, 1.6f, Theme::mix((i == 0) ? NLime() : NCyan(), WHITE, hover * 0.6f));
            int tw = MeasureSpaced(fontManager, labels[i], 13, 2);
            DrawSpaced(fontManager, labels[i], (int)(r.x + (r.width - (float)tw) * 0.5f), (int)(r.y + 10.0f), 13, 2, WHITE);
        }
        DrawClippedText(fontManager, "Keys: Y = Yes   N = No", (int)x + 10, (int)y + 94, (int)w - 20, 10, NMuted());
    }
}

void MissionScreen::open(int actNumber, int levelNumber, LevelManager* manager)
{
    act = actNumber;
    level = levelNumber;
    levelManager = manager;
    applyActLayout();
    resetMissionState();
    SetMouseCursor(MOUSE_CURSOR_DEFAULT);
}

void MissionScreen::resetMissionState()
{
    applyActLayout();
    selectedVertex = selectedEdge = hoveredButton = pressedButton = hoveredVertex = hoveredEdge = -1;
    hoveredCycleBtn = hoveredResultBtn = hoveredResultStar = -1;
    selectedResultStar = 0;
    currentStep = lastStep = 0;
    lastFeedbackIsError = false;
    autoSimulating = false;
    act2GuideFrontier = false;
    act2AutoPass = -1;
    autoStepTimer = 0.0f;
    act2RefOptimalCost = 0;
    act2PathVerified = false;
    act2PlayerPathLen = 0;
    act2GuardNotice[0] = '\0';
    hoveredAct3Btn = -1;
    act3BtnHover[0] = act3BtnHover[1] = 0.0f;
    act3HintActive = false;
    act3Notice[0] = '\0';
    elapsed = missionRunSeconds = introFade = timelineProgress = resultModalAnim = 0.0f;
    stageFade = 1.0f;
    repMission.reset();
    routeMission.reset();
    tollMission.reset();

    for (int i = 0; i < BUTTON_COUNT; i++) buttonHover[i] = 0.0f;
    for (int i = 0; i < 2; i++) cycleBtnHover[i] = 0.0f;
    for (int i = 0; i < 3; i++) resultBtnHover[i] = 0.0f;
    for (int i = 0; i < MAX_VISIBLE_VERTICES; i++) vertexHover[i] = 0.0f;
    for (int i = 0; i < MAX_VISIBLE_EDGES; i++) edgeHover[i] = 0.0f;

    routeReady = tollReady = kruskalReady = primReady = topologicalReady = bipartiteReady = weakPointReady = maxFlowReady = false;
    manualGroup = Level4_2::GROUP_A;

    LevelData* data = getCurrentLevel();
    if (data == 0 || data->graph.vertexCount <= 0) return;

    int srcVertex = data->graph.vertices[0].id;
    int destVertex = data->graph.vertices[data->graph.vertexCount - 1].id;

    if (act == 1 && level == 2) { scoutMission.load(data->graph, srcVertex); return; }
    if (act == 5 && level == 2) { if (data->graph.directed && maxFlowMission.load(data->graph)) maxFlowReady = maxFlowMission.start(srcVertex, destVertex); return; }

    Graph graph(data->graph.vertexCount, data->graph.edgeCount > 0 ? data->graph.edgeCount : 1);
    bool valid = true;
    for (int i = 0; i < data->graph.vertexCount && valid; ++i)
        valid = graph.addVertex(data->graph.vertices[i].id, data->graph.vertices[i].label, data->graph.vertices[i].x, data->graph.vertices[i].y);
    for (int i = 0; i < data->graph.edgeCount && valid; ++i)
    {
        bool dir = (act == 4 && level == 1) ? true : ((act >= 3) ? false : (data->graph.edges[i].directed || data->graph.directed));
        valid = graph.addEdge(data->graph.edges[i].id, data->graph.edges[i].from, data->graph.edges[i].to, data->graph.edges[i].weight, data->graph.edges[i].capacity, dir);
    }
    if (!valid) return;

    if (act == 2 && level == 1 && routeMission.load(graph))
    {
        routeReady = routeMission.start(srcVertex, destVertex);
        syncAct2State();
    }
    else if (act == 2 && level == 2 && tollMission.load(graph))
    {
        tollReady = tollMission.start(srcVertex, destVertex);
        syncAct2State();
    }
    else if (act == 3 && level == 1 && !data->graph.directed && kruskalMission.load(graph)) kruskalReady = kruskalMission.start();
    else if (act == 3 && level == 2 && !data->graph.directed && primMission.load(graph)) primReady = primMission.start(srcVertex);
    else if (act == 4 && level == 1 && data->graph.directed && topologicalMission.load(graph)) topologicalReady = topologicalMission.start();
    else if (act == 4 && level == 2 && !data->graph.directed && bipartiteMission.load(graph)) bipartiteReady = bipartiteMission.start();
    else if (act == 5 && level == 1 && !data->graph.directed && weakPointMission.load(graph)) weakPointReady = weakPointMission.start();
}

LevelData* MissionScreen::getCurrentLevel() const
{
    if (levelManager == 0 || !levelManager->IsLoaded()) return 0;
    return levelManager->GetLevel(act - 1, level - 1);
}

Rectangle MissionScreen::buttonRect(int index) const
{
    bool compactBar = (act == 1 && level == 1 && repMission.isQuizVisible()) ||
        (act == 1 && level == 2) ||
        (act == 2);
    if (compactBar)
    {
        float gap = 8.0f;
        float w = (rightPanel.width - 32.0f - gap * 2.0f) / 3.0f;
        float by = rightPanel.y + rightPanel.height - 46.0f;
        return Rectangle{ rightPanel.x + 16.0f + (float)index * (w + gap), by, w, 34.0f };
    }
    return Rectangle{ rightPanel.x + 25.0f, rightPanel.y + 328.0f + (float)index * 49.0f, rightPanel.width - 50.0f, 40.0f };
}

Rectangle MissionScreen::cycleAnswerRect(int index) const
{
    float gap = 8.0f;
    float w = 72.0f;
    float startX = rightPanel.x + rightPanel.width - 16.0f - (w * 2.0f + gap);
    float qy = rightPanel.y + rightPanel.height - 86.0f;
    return Rectangle{ startX + (float)index * (w + gap), qy, w, 30.0f };
}

Rectangle MissionScreen::resultButtonRect(int index, bool passed) const
{
    float modalW = 940.0f;
    float modalH = 560.0f;
    float modalX = (float)Theme::WINDOW_WIDTH * 0.5f - modalW * 0.5f;
    float modalY = 108.0f;
    float btnY = modalY + modalH - 58.0f;

    if (passed)
    {
        float gap = 18.0f;
        float w = 230.0f;
        float totalW = w * 3.0f + gap * 2.0f;
        float startX = modalX + (modalW - totalW) * 0.5f;
        return Rectangle{ startX + (float)index * (w + gap), btnY, w, 40.0f };
    }

    float gap = 24.0f;
    float w = 280.0f;
    float totalW = w * 2.0f + gap;
    float startX = modalX + (modalW - totalW) * 0.5f;
    return Rectangle{ startX + (float)index * (w + gap), btnY, w, 40.0f };
}

Vector2 MissionScreen::resultStarCenter(int index) const
{
    float centerX = (float)Theme::WINDOW_WIDTH * 0.5f;
    return Vector2{ centerX + (float)(index - 1) * 86.0f, 198.0f };
}

bool MissionScreen::buttonEnabled(int index) const
{
    // Act 3: zero automation. RUN is permanently disabled (shown as MANUAL);
    // STEP only highlights a hint and never selects/solves anything.
    if (act == 3)
    {
        if (index == BUTTON_RUN) return false;
        if (index == BUTTON_RESTART) return true;
        return act3LevelReady() && !act3LevelDone() && !act3LevelFailed();
    }
    if (index == BUTTON_RUN && isLevelCompleted() && act != 2) return true;
    if (index == BUTTON_RESTART) return true;
    if (act == 1 && level == 1) return true;
    if (act == 1 && level == 2) return scoutMission.isReady() && !scoutMission.isObjectiveComplete();
    if (act == 2)
    {
        if (isAct2ResultActive()) return false;
        if (level == 1 && index == BUTTON_STEP) return isAct2Stepping() || isAct2SelectMinWaiting();
        // Level 2.2: RUN only relaxes; the cycle check (pass V) is STEP-only.
        if (level == 2 && index == BUTTON_RUN)
            return isAct2Stepping() && tollMission.currentPhase() == TollTrapMission::PHASE_RELAX_PASSES;
        return isAct2Stepping();
    }
    if (act == 4 && level == 1) return topologicalReady && !topologicalMission.done();
    if (act == 4 && level == 2) return bipartiteReady && !bipartiteMission.done();
    if (act == 5 && level == 1) return weakPointReady && !weakPointMission.done();
    if (act == 5 && level == 2) return maxFlowReady && !maxFlowMission.done();
    return currentStep < FinalStep();
}

bool MissionScreen::cycleButtonsEnabled() const
{
    return act == 2 && level == 2 && tollReady && !tollMission.done() &&
        tollMission.currentPhase() == TollTrapMission::PHASE_QUESTIONS && !isAct2BudgetExhausted();
}

bool MissionScreen::graphIsVisible() const
{
    if (act == 1 && level == 1 && repMission.overridesGraphView()) return false;
    return true;
}

bool MissionScreen::isAct2ResultActive() const
{
    if (act != 2) return false;
    return isMissionPassed() || isMissionFailed();
}

Vector2 MissionScreen::vertexCenter(const LevelVertexData& vertex) const
{
    return Vector2{ graphArea.x + vertex.x * graphArea.width, graphArea.y + vertex.y * graphArea.height };
}

int MissionScreen::findButtonAt(Vector2 mouse) const
{
    for (int i = 0; i < BUTTON_COUNT; i++)
        if (CheckCollisionPointRec(mouse, buttonRect(i))) return i;
    return -1;
}

int MissionScreen::findCycleButtonAt(Vector2 mouse) const
{
    if (act != 2 || level != 2) return -1;
    for (int i = 0; i < 2; i++)
        if (CheckCollisionPointRec(mouse, cycleAnswerRect(i))) return i;
    return -1;
}

int MissionScreen::findResultButtonAt(Vector2 mouse, bool passed) const
{
    int count = passed ? 3 : 2;
    for (int i = 0; i < count; i++)
        if (CheckCollisionPointRec(mouse, resultButtonRect(i, passed))) return i;
    return -1;
}

int MissionScreen::findResultStarAt(Vector2 mouse) const
{
    for (int i = 0; i < 3; i++)
        if (CheckCollisionPointCircle(mouse, resultStarCenter(i), 26.0f)) return i;
    return -1;
}

int MissionScreen::findVertexAt(Vector2 mouse) const
{
    LevelData* data = getCurrentLevel();
    if (data == 0 || !graphIsVisible()) return -1;
    float radiusBase = (act == 1) ? 34.0f : BaseNodeRadius();
    for (int i = data->graph.vertexCount - 1; i >= 0; i--)
        if (CheckCollisionPointCircle(mouse, vertexCenter(data->graph.vertices[i]), radiusBase + 2.0f)) return i;
    return -1;
}

int MissionScreen::findEdgeAt(Vector2 mouse) const
{
    LevelData* data = getCurrentLevel();
    if (data == 0 || !graphIsVisible()) return -1;
    if (findVertexAt(mouse) >= 0) return -1;

    int bestIdx = -1;
    float bestDist = 15.0f;
    for (int i = 0; i < data->graph.edgeCount; i++)
    {
        const LevelEdgeData& edge = data->graph.edges[i];
        if (!IsValidEdge(data, edge)) continue;
        Vector2 a = vertexCenter(data->graph.vertices[FindVertexIndexById(data, edge.from)]);
        Vector2 b = vertexCenter(data->graph.vertices[FindVertexIndexById(data, edge.to)]);
        for (int r = 0; r < data->graph.edgeCount; r++)
        {
            if (r != i && (edge.directed || data->graph.directed) && data->graph.edges[r].from == edge.to && data->graph.edges[r].to == edge.from)
            {
                float lx = b.x - a.x, ly = b.y - a.y, len = sqrtf(lx * lx + ly * ly);
                if (len > 1.0f)
                {
                    float ox = -ly / len * 7.0f, oy = lx / len * 7.0f;
                    a.x += ox; a.y += oy; b.x += ox; b.y += oy;
                }
                break;
            }
        }
        float d = PointToSegmentDistance(mouse, a, b);
        if (d < bestDist)
        {
            bestDist = d;
            bestIdx = i;
        }
    }
    return bestIdx;
}

void MissionScreen::drawHeader() const
{
    const int W = Theme::WINDOW_WIDTH;
    const float centerX = (float)W / 2.0f;
    DrawRectangleGradientV(0, 0, W, 94, NBgAlt(), NBg());

    DrawHexOutline(Vector2{ 40.0f, 36.0f }, 17.0f, Clock() * 20.0f, 2.0f, NCyan());
    DrawTextGlow(fontManager, "VAULT HEIST", 68, 14, 30, NText());
    DrawSpaced(fontManager, "// THE ESCAPE NETWORK", 70, 52, 12, 3, NMuted());

    LevelData* data = getCurrentLevel();
    const char* title = data != 0 ? data->title.c_str() : "MISSION DATA UNAVAILABLE";

    char actText[16] = { 0 }, levelText[24] = { 0 };
    snprintf(actText, sizeof(actText), "ACT %d", act);
    snprintf(levelText, sizeof(levelText), "LEVEL %d.%d", act, level);

    int actW = MeasureSpaced(fontManager, actText, 16, 3);
    int lvlW = MeasureSpaced(fontManager, levelText, 16, 3);
    int sx = (int)centerX - (actW + 30 + lvlW) / 2;
    DrawSpaced(fontManager, actText, sx, 11, 16, 3, NCyan());
    DrawDiamond((float)(sx + actW + 15), 20.0f, 4.0f, NMagenta());
    DrawSpaced(fontManager, levelText, sx + actW + 30, 11, 16, 3, NCyan());

    int titleSize = 28;
    while (titleSize > 18 && MeasureLevelText(fontManager, title, titleSize) > 560) titleSize--;
    DrawTextGlow(fontManager, title, (int)centerX - MeasureLevelText(fontManager, title, titleSize) / 2, 36, titleSize, NText());

    if (act == 1)
    {
        int mistakes = (level == 1) ? repMission.getMistakes() : scoutMission.getMistakes();
        int maxMistakes = (level == 1) ? GraphRepresentationMission::MAX_MISTAKES : ScoutMission::MAX_MISTAKES;

        Color mistakeCol = (mistakes == 0) ? NLime() : (mistakes < maxMistakes ? NAlert() : NCyan());
        char mistakeText[28] = { 0 };
        snprintf(mistakeText, sizeof(mistakeText), "MISTAKES %d / %d", mistakes, maxMistakes);
        DrawSpaced(fontManager, mistakeText, 1252 - MeasureSpaced(fontManager, mistakeText, 14, 3), 22, 14, 3, mistakeCol);

        for (int i = 0; i < maxMistakes; i++)
        {
            Rectangle pip = Rectangle{ (float)(1146 + i * 36), 48.0f, 32.0f, 7.0f };
            if (i < mistakes) DrawRectangleRec(pip, NCyan());
            else DrawRectangleLinesEx(pip, 1.0f, Theme::withAlpha(NViolet(), 0.85f));
        }
    }
    else if (act == 2)
    {
        int mistakes = getAct2Mistakes();
        int heatUsed = getAct2Heat();
        int heatCap = getAct2HeatBudget();
        int stepCount = (level == 1) ? routeMission.steps() : tollMission.steps();

        // Swapped placement: MISTAKES / STEPS on top row (y=16), HEAT directly above heat bar (y=40)
        Color mistakeCol = (mistakes >= MAX_ACT2_MISTAKES) ? NCyan() : (mistakes > 0 ? NAlert() : NLime());
        char topMistakeText[56] = { 0 };
        snprintf(topMistakeText, sizeof(topMistakeText), "MISTAKES %d / %d   STEPS %d", mistakes, MAX_ACT2_MISTAKES, stepCount);
        DrawSpaced(fontManager, topMistakeText, 1252 - MeasureSpaced(fontManager, topMistakeText, 14, 3), 16, 14, 3, mistakeCol);

        Color heatCol = (heatCap > 0 && heatUsed > heatCap) ? NCyan() : ((mistakes > 0) ? NAlert() : NCyanSoft());
        char heatSubText[40] = { 0 };
        if (heatCap > 0) snprintf(heatSubText, sizeof(heatSubText), "HEAT %d / %d", heatUsed, heatCap);
        else snprintf(heatSubText, sizeof(heatSubText), "HEAT %d", heatUsed);
        DrawSpaced(fontManager, heatSubText, 1252 - MeasureSpaced(fontManager, heatSubText, 12, 2), 40, 12, 2, heatCol);

        int totalPips = 10;
        int filledPips = 0;
        if (heatCap > 0)
        {
            filledPips = (int)roundf(((float)heatUsed / (float)heatCap) * (float)totalPips);
            if (heatUsed > 0 && filledPips == 0) filledPips = 1;
            if (filledPips > totalPips) filledPips = totalPips;
        }
        float pipW = (180.0f - (float)(totalPips - 1) * 3.0f) / (float)totalPips;
        for (int i = 0; i < totalPips; i++)
        {
            Rectangle pip = Rectangle{ 1072.0f + (float)i * (pipW + 3.0f), 63.0f, pipW, 6.0f };
            if (i < filledPips)
                DrawRectangleRec(pip, (heatCap > 0 && heatUsed > heatCap) ? NCyan() : (mistakes > 0 ? NAlert() : NLime()));
            else
                DrawRectangleLinesEx(pip, 1.0f, Theme::withAlpha(NViolet(), 0.8f));
        }
    }
    else
    {
        char stageText[24] = { 0 };
        snprintf(stageText, sizeof(stageText), "STAGE %d / 5", currentStep + 1);
        DrawSpaced(fontManager, stageText, 1252 - MeasureSpaced(fontManager, stageText, 14, 3), 18, 14, 3, NCyan());

        const char* stageName = DefaultStageName(currentStep);
        DrawSpaced(fontManager, stageName, 1252 - MeasureSpaced(fontManager, stageName, 13, 2), 40, 13, 2, NMagenta());

        for (int i = 0; i < 5; i++)
        {
            Rectangle pip = Rectangle{ (float)(1146 + i * 22), 63.0f, 18.0f, 6.0f };
            if (i <= currentStep) DrawRectangleRec(pip, NCyan());
            else DrawRectangleLinesEx(pip, 1.0f, Theme::withAlpha(NViolet(), 0.8f));
        }
    }

    float half = centerX * Ease(elapsed / 0.8f);
    DrawRectangle((int)(centerX - half), 90, (int)(half * 2.0f), 3, NCyan());
}

void MissionScreen::drawTopStatusBar() const
{
    if (act == 3)
    {
        if (!act3LevelReady()) return;
        string rawMsg = (level == 1) ? kruskalMission.status() : primMission.status();
        bool isMistake = (level == 1) ? kruskalMission.lastActionWasMistake() : primMission.lastActionWasMistake();
        bool questioning = isAct3QuestionActive();
        bool deciding = isAct3DecideActive();

        const char* tagText = isMistake ? "WARNING" : (deciding ? "DECIDE" : (questioning ? "VERIFY" : "STATUS"));
        Color rimCol = isMistake ? NCyan() : (deciding || questioning ? NGold() : Theme::withAlpha(NCyan(), 0.65f));
        Color fillCol = isMistake ? Theme::withAlpha(NCyan(), 0.24f) : Theme::mix(NIndigo(), NBg(), 0.45f);
        Color tagCol = isMistake ? NCyan() : (deciding || questioning ? NGold() : NLime());

        MissionUi::hexFill(statusBar, 6.0f, fillCol);
        MissionUi::hexOutline(statusBar, 6.0f, 1.5f, rimCol);

        int tagW = MeasureSpaced(fontManager, tagText, 11, 2);
        Rectangle badge = Rectangle{ statusBar.x + 8.0f, statusBar.y + 5.0f, (float)tagW + 16.0f, 20.0f };
        MissionUi::hexFill(badge, 4.0f, Theme::withAlpha(tagCol, 0.22f));
        MissionUi::hexOutline(badge, 4.0f, 1.0f, tagCol);
        DrawSpaced(fontManager, tagText, (int)badge.x + 8, (int)badge.y + 4, 11, 2, WHITE);

        int msgX = (int)(badge.x + badge.width + 12.0f);
        int msgMaxW = (int)(statusBar.x + statusBar.width - 14.0f) - msgX;
        DrawClippedText(fontManager, rawMsg.c_str(), msgX, (int)statusBar.y + 8, msgMaxW, 13, isMistake ? NCyanSoft() : WHITE);
        return;
    }

    if (act != 2) return;

    string rawMsg = (act2GuardNotice[0] != '\0')
        ? string(act2GuardNotice)
        : ((level == 1) ? routeMission.status() : tollMission.status());

    if (act2GuardNotice[0] == '\0' && level == 1 && isAct2PathVerifyActive())
    {
        rawMsg = "All vertices settled! Click the shortest path vertices in order from Source to Destination.";
    }

    const char* tagText = lastFeedbackIsError ? "WARNING" : (autoSimulating ? "SIMULATING" : (isAct2PathVerifyActive() ? "VERIFY PATH" : "STATUS"));
    Color rimCol = lastFeedbackIsError ? NCyan() : (autoSimulating ? NGold() : (isAct2PathVerifyActive() ? NLime() : Theme::withAlpha(NCyan(), 0.65f)));
    Color fillCol = lastFeedbackIsError ? Theme::withAlpha(NCyan(), 0.24f) : Theme::mix(NIndigo(), NBg(), 0.45f);
    Color tagCol = lastFeedbackIsError ? NCyan() : (autoSimulating ? NGold() : NLime());

    MissionUi::hexFill(statusBar, 6.0f, fillCol);
    MissionUi::hexOutline(statusBar, 6.0f, 1.5f, rimCol);

    int tagW = MeasureSpaced(fontManager, tagText, 11, 2);
    Rectangle badge = Rectangle{ statusBar.x + 8.0f, statusBar.y + 5.0f, (float)tagW + 16.0f, 20.0f };
    MissionUi::hexFill(badge, 4.0f, Theme::withAlpha(tagCol, 0.22f));
    MissionUi::hexOutline(badge, 4.0f, 1.0f, tagCol);
    DrawSpaced(fontManager, tagText, (int)badge.x + 8, (int)badge.y + 4, 11, 2, WHITE);

    int msgX = (int)(badge.x + badge.width + 12.0f);
    int msgMaxW = (int)(statusBar.x + statusBar.width - 14.0f) - msgX;
    DrawClippedText(fontManager, rawMsg.c_str(), msgX, (int)statusBar.y + 8, msgMaxW, 13,
        lastFeedbackIsError ? NCyanSoft() : WHITE);
}

void MissionScreen::drawEmptyGraphMessage() const
{
    const char* msg = "GRAPH DATA NOT CONFIGURED";
    DrawSpaced(fontManager, msg, (int)(graphArea.x + (graphArea.width - (float)MeasureSpaced(fontManager, msg, 25, 2)) / 2.0f),
        (int)(graphArea.y + graphArea.height / 2.0f - 20.0f), 25, 2, NAlert());
}

void MissionScreen::drawGraph() const
{
    int gx = (int)graphArea.x, gy = (int)graphArea.y, gw = (int)graphArea.width, gh = (int)graphArea.height;
    DrawRectangleGradientV(gx, gy, gw, gh, NBgAlt(), Theme::mix(NBg(), BLACK, 0.35f));

    const char* mapCaption = "NETWORK GRID // LIVE";
    if (act == 1 && level == 1) mapCaption = "CITY GRID // UNDIRECTED WEIGHTED";
    else if (act == 2 && level == 1) mapCaption = "ESCAPE GRID // UNDIRECTED WEIGHTED (DIJKSTRA)";
    else if (act == 2 && level == 2) mapCaption = "TOLL NETWORK // DIRECTED WEIGHTED (BELLMAN-FORD)";

    BeginScissorMode(gx, gy, gw, gh);
    DrawMapDecor(fontManager, graphArea, mapCaption);
    EndScissorMode();

    LevelData* data = getCurrentLevel();
    if (data == 0 || data->graph.vertexCount <= 0)
    {
        drawEmptyGraphMessage();
        DrawFrame(graphArea, true, 22.0f);
        return;
    }

    if (!graphIsVisible())
    {
        if (act == 1 && level == 1) repMission.drawView(fontManager, data, graphArea);
        DrawFrame(graphArea, true, 22.0f);
        return;
    }

    const int vertexCount = data->graph.vertexCount;
    const int edgeCount = data->graph.edgeCount;
    const float radiusBase = (act == 1) ? 34.0f : BaseNodeRadius();

    for (int i = 0; i < edgeCount; i++)
    {
        const LevelEdgeData& edge = data->graph.edges[i];
        if (!IsValidEdge(data, edge)) continue;
        Vector2 a = vertexCenter(data->graph.vertices[FindVertexIndexById(data, edge.from)]);
        Vector2 b = vertexCenter(data->graph.vertices[FindVertexIndexById(data, edge.to)]);

        int selId = selectedVertex >= 0 ? data->graph.vertices[selectedVertex].id : -1;
        int hovId = hoveredVertex >= 0 ? data->graph.vertices[hoveredVertex].id : -1;
        bool lit = (edge.from == selId || edge.to == selId || edge.from == hovId || edge.to == hovId || hoveredEdge == i);
        bool cycleEdge = false;
        bool examinedEdge = false;
        bool relaxedEdge = false;
        bool pathEdge = false;
        bool negWeightEdge = (edge.weight < 0);

        if (act == 1 && level == 2)
        {
            cycleEdge = scoutMission.isCycleEdge(edge.from, edge.to);
            examinedEdge = scoutMission.isExaminedEdge(edge.from, edge.to);
            if (cycleEdge || examinedEdge) lit = true;
        }

        if (act == 2 && level == 1 && routeReady)
        {
            int cFrom = routeMission.currFrom();
            int cNb = routeMission.currNb();
            if (!isAct2SelectMinWaiting() && !routeMission.done() &&
                ((edge.from == cFrom && edge.to == cNb) || (edge.to == cFrom && edge.from == cNb)))
            {
                examinedEdge = true;
            }
            if (routeMission.isEdgeRelaxed(edge.from, edge.to))
            {
                relaxedEdge = true;
            }
            int showLen = act2PathVerified ? routeMission.pathLen() : act2PlayerPathLen;
            for (int pi = 1; pi < showLen; ++pi)
            {
                int pa = -1, pb = -1;
                if (act2PathVerified)
                {
                    routeMission.pathAt(pi - 1, pa);
                    routeMission.pathAt(pi, pb);
                }
                else
                {
                    pa = act2PlayerPath[pi - 1];
                    pb = act2PlayerPath[pi];
                }
                if ((edge.from == pa && edge.to == pb) || (edge.from == pb && edge.to == pa))
                {
                    pathEdge = true;
                    lit = true;
                }
            }
        }
        if (act == 2 && level == 2 && tollReady)
        {
            if (edge.from == tollMission.fromNode() && edge.to == tollMission.toNode())
            {
                examinedEdge = true;
                lit = true;
            }
            if (tollMission.isEdgeRelaxed(edge.from, edge.to))
            {
                relaxedEdge = true;
            }
            if (tollMission.done() && tollMission.isEdgeInCycle(edge.from, edge.to))
            {
                cycleEdge = true;
                lit = true;
            }
            for (int pi = 1; pi < tollMission.pathLen(); ++pi)
            {
                int pa = -1, pb = -1;
                tollMission.pathAt(pi - 1, pa);
                tollMission.pathAt(pi, pb);
                if (edge.from == pa && edge.to == pb)
                {
                    pathEdge = true;
                    lit = true;
                }
            }
        }
        if (act == 3 && level == 1 && kruskalReady)
        {
            Edge c; if (kruskalMission.currEdge(c) && c.getId() == edge.id) lit = true;
            for (int k = 0; k < kruskalMission.acceptedLen(); ++k) { Edge acc; if (kruskalMission.acceptedAt(k, acc) && acc.getId() == edge.id) lit = true; }
        }
        if (act == 3 && level == 2 && primReady)
        {
            Edge c; if (primMission.currEdge(c) && c.getId() == edge.id) lit = true;
            for (int k = 0; k < primMission.acceptedLen(); ++k) { Edge acc; if (primMission.acceptedAt(k, acc) && acc.getId() == edge.id) lit = true; }
        }
        if (act == 4 && level == 1 && topologicalReady && topologicalMission.nodeDone(edge.from)) lit = true;
        if (act == 4 && level == 2 && bipartiteReady && bipartiteMission.hasConflict())
        {
            Edge c; if (bipartiteMission.conflictEdgeInfo(c) && c.getId() == edge.id) lit = true;
        }
        if (act == 5 && level == 1 && weakPointReady)
        {
            for (int bi = 0; bi < weakPointMission.bridgeLen(); ++bi) { Edge br; if (weakPointMission.bridgeAt(bi, br) && br.getId() == edge.id) lit = true; }
        }
        if (act == 5 && level == 2 && maxFlowReady && maxFlowMission.isOnCurrentPath(edge.from, edge.to)) lit = true;

        Color edgeCol = lit ? Theme::mix(NMagenta(), WHITE, 0.35f) : Theme::withAlpha(NCyan(), 0.55f);
        float edgeThick = lit ? 3.0f : 1.6f;

        if (act == 2)
        {
            if (cycleEdge)
            {
                edgeCol = NCyan();
                edgeThick = 4.2f;
            }
            else if (pathEdge)
            {
                edgeCol = NLime();
                edgeThick = 4.2f;
            }
            else if (examinedEdge)
            {
                edgeCol = NGold();
                edgeThick = 3.6f;
            }
            else if (relaxedEdge)
            {
                edgeCol = NSky();
                edgeThick = 2.8f;
            }
            else if (negWeightEdge)
            {
                edgeCol = NAlert();
                edgeThick = (hoveredEdge == i) ? 3.2f : 2.2f;
            }
            else if (hoveredEdge == i)
            {
                edgeCol = NCyanSoft();
                edgeThick = 3.0f;
            }
        }
        else
        {
            if (cycleEdge)
            {
                edgeCol = NCyan();
                edgeThick = 4.0f;
            }
            else if (examinedEdge)
            {
                edgeCol = NAlert();
                edgeThick = 3.2f;
            }
        }

        Vector2 drawA = a;
        Vector2 drawB = b;
        bool hasReverseEdge = false;
        if (edge.directed || data->graph.directed)
        {
            for (int r = 0; r < edgeCount; r++)
            {
                if (r != i && data->graph.edges[r].from == edge.to && data->graph.edges[r].to == edge.from)
                {
                    hasReverseEdge = true;
                    break;
                }
            }
        }

        if (hasReverseEdge)
        {
            float dx0 = b.x - a.x;
            float dy0 = b.y - a.y;
            float len0 = sqrtf(dx0 * dx0 + dy0 * dy0);
            if (len0 > 1.0f)
            {
                float nx = -dy0 / len0;
                float ny = dx0 / len0;
                drawA.x += nx * 7.0f;
                drawA.y += ny * 7.0f;
                drawB.x += nx * 7.0f;
                drawB.y += ny * 7.0f;
            }
        }

        DrawLineEx(drawA, drawB, edgeThick, edgeCol);

        float dx = drawB.x - drawA.x, dy = drawB.y - drawA.y, length = sqrtf(dx * dx + dy * dy);
        if ((edge.directed || data->graph.directed) && length > radiusBase * 2.0f + 14.0f)
        {
            dx /= length; dy /= length;
            Vector2 tip = Vector2{ drawB.x - dx * (radiusBase + 3.0f), drawB.y - dy * (radiusBase + 3.0f) };
            Vector2 bc = Vector2{ tip.x - dx * 14.0f, tip.y - dy * 14.0f };
            DrawTriSafe(tip, Vector2{ bc.x - dy * 7.0f, bc.y + dx * 7.0f }, Vector2{ bc.x + dy * 7.0f, bc.y - dx * 7.0f }, edgeCol);
        }

        char weightText[24];
        if (act == 5 && level == 2 && maxFlowReady) snprintf(weightText, sizeof(weightText), "%d/%d", maxFlowMission.flowOn(edge.from, edge.to), edge.capacity);
        else snprintf(weightText, sizeof(weightText), "%d", edge.weight);

        int tw = MeasureLevelText(fontManager, weightText, 15);
        float plateX = (drawA.x + drawB.x) * 0.5f - ((float)tw + 16.0f) * 0.5f;
        float plateY = (drawA.y + drawB.y) * 0.5f - 11.0f;
        if (hasReverseEdge)
        {
            plateX += (drawB.x - drawA.x) * 0.14f;
            plateY += (drawB.y - drawA.y) * 0.14f;
        }
        Rectangle plate = Rectangle{ plateX, plateY, (float)tw + 16.0f, 22.0f };
        MissionUi::hexFill(plate, 6.0f, Theme::withAlpha(NBg(), 0.95f));
        Color plateRim = (act == 2 && negWeightEdge) ? NAlert() : (pathEdge ? NLime() : (lit ? NGold() : Theme::withAlpha(NCyan(), 0.6f)));
        Color plateTxt = (act == 2 && negWeightEdge) ? NAlert() : (pathEdge ? NLime() : (lit ? WHITE : NCyanSoft()));
        MissionUi::hexOutline(plate, 6.0f, 1.5f, plateRim);
        DrawLevelText(fontManager, weightText, (int)(plate.x + (plate.width - (float)tw) / 2.0f), (int)(plate.y + 3.5f), 15, plateTxt);
    }

    float pulse = 0.5f + 0.5f * sinf(elapsed * 3.2f);
    for (int i = 0; i < vertexCount; i++)
    {
        const LevelVertexData& vertex = data->graph.vertices[i];
        Vector2 center = vertexCenter(vertex);
        bool selected = (i == selectedVertex);

        bool scoutVisited = (act == 1 && level == 2 && scoutMission.isVisited(vertex.id));
        bool scoutDiscovered = (act == 1 && level == 2 && scoutMission.isDiscovered(vertex.id));
        bool activeTraversal = (act == 1 && level == 2 && scoutMission.getCurrentVertexId() == vertex.id);
        bool scoutStart = (act == 1 && level == 2 && scoutMission.getStartVertexId() == vertex.id &&
            (scoutMission.getCurrentObjective() == Level12Traversal::OBJ_BFS ||
                scoutMission.getCurrentObjective() == Level12Traversal::OBJ_DFS));
        int scoutComp = (act == 1 && level == 2) ? scoutMission.getComponentOfVertex(vertex.id) : 0;
        bool scoutCycleNode = (act == 1 && level == 2 && scoutMission.isCycleVertex(vertex.id));

        bool isAct2Source = (act == 2 && ((level == 1 && routeReady && routeMission.src() == vertex.id) ||
            (level == 2 && tollReady && tollMission.src() == vertex.id)));
        bool isAct2Dest = (act == 2 && ((level == 1 && routeReady && routeMission.dest() == vertex.id) ||
            (level == 2 && tollReady && tollMission.dest() == vertex.id)));

        bool routeSettled = (act == 2 && level == 1 && routeReady && routeMission.nodeSettled(vertex.id));
        bool routeCurrent = (act == 2 && level == 1 && routeReady && !isAct2SelectMinWaiting() && !routeMission.done() && routeMission.currNode() == vertex.id);
        bool routeFrontierCandidate = false;
        if (act == 2 && level == 1 && routeReady && isAct2SelectMinWaiting() && !routeSettled)
        {
            int vd = RouteMission::INF_COST;
            if (routeMission.distAt(vertex.id, vd) && vd < RouteMission::INF_COST)
            {
                routeFrontierCandidate = true;
            }
        }
        bool routeOnPath = false;
        if (act == 2 && level == 1 && routeReady)
        {
            int showLen = act2PathVerified ? routeMission.pathLen() : act2PlayerPathLen;
            if (showLen > 1 || isAct2PathVerifyActive())
            {
                for (int pi = 0; pi < showLen; ++pi)
                {
                    int pid = -1;
                    if (act2PathVerified) routeMission.pathAt(pi, pid);
                    else pid = act2PlayerPath[pi];
                    if (pid == vertex.id) { routeOnPath = true; break; }
                }
            }
        }

        bool tollCurrent = (act == 2 && level == 2 && tollReady && (tollMission.fromNode() == vertex.id || tollMission.toNode() == vertex.id) && isAct2Stepping());
        bool tollAffected = (act == 2 && level == 2 && tollReady && tollMission.done() && tollMission.isVertexAffected(vertex.id));
        bool tollOnPath = false;
        if (act == 2 && level == 2 && tollReady && tollMission.pathLen() > 1)
        {
            for (int pi = 0; pi < tollMission.pathLen(); ++pi)
            {
                int pid = -1;
                if (tollMission.pathAt(pi, pid) && pid == vertex.id) { tollOnPath = true; break; }
            }
        }

        bool primVisited = (act == 3 && level == 2 && primReady && primMission.nodeVisited(vertex.id));
        bool primActive = (act == 3 && level == 2 && primReady && primMission.currNode() == vertex.id && !primMission.done());
        bool topoDone = (act == 4 && level == 1 && topologicalReady && topologicalMission.nodeDone(vertex.id));
        bool topoActive = (act == 4 && level == 1 && topologicalReady && topologicalMission.currNode() == vertex.id && !topologicalMission.done());
        int crewGroup = Level4_2::GROUP_NONE;
        bool crewColored = (act == 4 && level == 2 && bipartiteReady && bipartiteMission.groupOf(vertex.id, crewGroup));
        bool weakArt = (act == 5 && level == 1 && weakPointReady && weakPointMission.nodeArticulation(vertex.id));
        bool flowSource = (act == 5 && level == 2 && maxFlowReady && maxFlowMission.done() && maxFlowMission.sourceSide(vertex.id));

        float hover = (i < MAX_VISIBLE_VERTICES) ? vertexHover[i] : 0.0f;
        float radius = radiusBase + 2.0f * hover;

        Color face = Theme::mix(NIndigo(), NBg(), 0.3f);
        Color rim = NCyan();

        if (scoutCycleNode || tollAffected)
        {
            face = Theme::mix(NIndigo(), NCyan(), 0.55f + 0.12f * pulse);
            rim = WHITE;
        }
        else if (activeTraversal || routeCurrent || tollCurrent || primActive || topoActive)
        {
            face = Theme::mix(NIndigo(), NGold(), 0.45f + 0.12f * pulse);
            rim = WHITE;
        }
        else if (routeOnPath || tollOnPath)
        {
            face = Theme::mix(NIndigo(), NLime(), 0.50f);
            rim = NLime();
        }
        else if (routeFrontierCandidate && act2GuideFrontier)
        {
            face = Theme::mix(NIndigo(), NGold(), 0.25f + 0.12f * pulse);
            rim = NGold();
        }
        else if (scoutComp > 0)
        {
            Color cTint = ComponentTint(scoutComp);
            face = Theme::mix(NIndigo(), cTint, 0.44f);
            rim = cTint;
        }
        else if (scoutVisited || routeSettled || primVisited || topoDone || flowSource)
        {
            face = Theme::mix(NIndigo(), NSky(), 0.42f);
            rim = NSky();
        }
        else if (scoutDiscovered)
        {
            face = Theme::mix(NIndigo(), NAlert(), 0.38f);
            rim = NAlert();
        }
        else if (crewColored)
        {
            face = Theme::mix(NIndigo(), crewGroup == Level4_2::GROUP_A ? NCyan() : NViolet(), 0.42f);
        }
        else if (weakArt)
        {
            face = Theme::mix(NIndigo(), NAlert(), 0.58f);
        }
        else if (selected && act != 2)
        {
            face = Theme::mix(NIndigo(), NMagenta(), 0.35f + 0.12f * pulse);
            rim = WHITE;
        }

        DrawPoly(center, 6, radius, 0.0f, face);
        DrawHexOutline(center, radius, 0.0f, 2.2f, rim);

        if (scoutStart || isAct2Source)
        {
            DrawHexOutline(center, radius + 5.0f, 0.0f, 1.8f, NLime());
        }
        if (isAct2Dest)
        {
            DrawHexOutline(center, radius + 5.0f, 30.0f, 1.8f, NAlert());
        }
        if (routeCurrent || tollCurrent)
        {
            DrawHexOutline(center, radius - 4.0f, 0.0f, 1.4f, NGold());
        }
        else if (routeSettled)
        {
            DrawHexOutline(center, radius - 4.0f, 0.0f, 1.2f, NSky());
        }

        const char* label = GetVertexDisplayName(vertex);
        int size = 13;
        int maxTextW = (int)(radiusBase * 1.54f);
        while (size > 7 && MeasureLevelText(fontManager, label, size) > maxTextW) size--;
        DrawLevelText(fontManager, label, (int)(center.x - (float)MeasureLevelText(fontManager, label, size) * 0.5f),
            (int)(center.y - (float)size * 0.52f), size, WHITE);

        if (act == 2)
        {
            int dVal = RouteMission::INF_COST;
            bool hasD = false;
            if (level == 1 && routeReady) hasD = routeMission.distAt(vertex.id, dVal);
            else if (level == 2 && tollReady) hasD = tollMission.distAt(vertex.id, dVal);

            char dStr[24];
            if (hasD) FormatCostValue(dVal, RouteMission::INF_COST, TollTrapMission::MIN_COST, dStr, sizeof(dStr));
            else snprintf(dStr, sizeof(dStr), "--");

            char badge[44];
            if (isAct2Source) snprintf(badge, sizeof(badge), "SRC | d=%s", dStr);
            else if (isAct2Dest) snprintf(badge, sizeof(badge), "DST | d=%s", dStr);
            else if (routeSettled) snprintf(badge, sizeof(badge), "v%d* | d=%s", vertex.id, dStr);
            else snprintf(badge, sizeof(badge), "v%d | d=%s", vertex.id, dStr);

            int bw = MeasureLevelText(fontManager, badge, 11);
            float by = center.y + radius + 5.0f;
            float maxBy = graphArea.y + graphArea.height - 54.0f;
            if (by > maxBy) by = maxBy;

            Rectangle dPlate = Rectangle{ center.x - ((float)bw + 10.0f) * 0.5f, by, (float)bw + 10.0f, 17.0f };
            MissionUi::hexFill(dPlate, 4.0f, Theme::withAlpha(NBg(), 0.92f));
            Color dRim = tollAffected ? NCyan() : (isAct2Source ? NLime() : (isAct2Dest ? NAlert() : (routeSettled ? NSky() : Theme::withAlpha(NCyan(), 0.55f))));
            MissionUi::hexOutline(dPlate, 4.0f, 1.0f, dRim);
            DrawLevelText(fontManager, badge, (int)(dPlate.x + 5.0f), (int)(dPlate.y + 3.0f), 11, WHITE);
        }

        if (selected && act != 2 && !(act == 1 && level == 2)) DrawLockReticle(fontManager, center, radius, elapsed);
    }

    if (act == 1 && level == 1) repMission.drawGraphHint(fontManager, graphArea);
    else if (act == 1 && level == 2) scoutMission.drawGraphHint(fontManager, graphArea);
    else if (act == 2)
    {
        Rectangle bottomStrip = Rectangle{ graphArea.x + 14.0f, graphArea.y + graphArea.height - 28.0f, graphArea.width - 28.0f, 20.0f };
        MissionUi::hexFill(bottomStrip, 4.0f, Theme::withAlpha(NBg(), 0.88f));
        MissionUi::hexOutline(bottomStrip, 4.0f, 1.0f, Theme::withAlpha(NViolet(), 0.5f));
        if (level == 1)
        {
            DrawClippedText(fontManager, "GREEN: Source   ORANGE: Dest   GOLD: Active   BLUE (*): Settled   GREEN LINE: Verified Path",
                (int)bottomStrip.x + 10, (int)bottomStrip.y + 4, (int)bottomStrip.width - 20, 11, NMuted());
        }
        else
        {
            DrawClippedText(fontManager, "ORANGE EDGE: Neg Weight   RED PULSE: Cycle / Affected   GOLD: Examined   GREEN LINE: Finite Path",
                (int)bottomStrip.x + 10, (int)bottomStrip.y + 4, (int)bottomStrip.width - 20, 11, NMuted());
        }
    }

    DrawFrame(graphArea, true, 22.0f);
}

void MissionScreen::drawButton(int index, const char* label) const
{
    if (index == BUTTON_RUN && act == 3) label = "MANUAL";
    else if (index == BUTTON_RUN && isLevelCompleted() && act != 2) label = "NEXT";
    else if (index == BUTTON_RUN && act == 2 && autoSimulating) label = "PAUSE";
    Rectangle rect = buttonRect(index);
    bool enabled = buttonEnabled(index);
    float hover = enabled ? buttonHover[index] : 0.0f;

    Color base = (index == BUTTON_RUN) ? Theme::mix(NIndigo(), autoSimulating ? NGold() : NCyan(), 0.16f) : Theme::mix(NIndigo(), NViolet(), 0.22f);
    if (!enabled) base = Theme::mix(NIndigo(), NBg(), 0.6f);

    MissionUi::hexFill(rect, 8.0f, Theme::mix(base, NCyan(), hover * 0.18f));
    MissionUi::hexOutline(rect, 8.0f, 2.0f, enabled ? Theme::mix(Theme::withAlpha(NCyan(), 0.55f), NCyanSoft(), hover) : Theme::withAlpha(NViolet(), 0.45f));

    bool compact = (rect.width < 140.0f);
    int fontSize = compact ? 13 : 18;
    int spacing = compact ? 2 : 3;
    int w = MeasureSpaced(fontManager, label, fontSize, spacing);
    Color txtCol = enabled ? Theme::mix(NCyanSoft(), WHITE, hover * 0.5f) : Theme::withAlpha(NMuted(), 0.55f);
    DrawSpaced(fontManager, label, (int)(rect.x + (rect.width - (float)w) / 2.0f),
        (int)(rect.y + (rect.height - (float)fontSize) / 2.0f), fontSize, spacing, txtCol);
}

static void DrawHeading(const FontManager* fm, const char* text, float x, float y, float width)
{
    DrawRectangle((int)x, (int)y + 4, 7, 7, NMagenta());
    DrawSpaced(fm, text, (int)x + 16, (int)y, 13, 2, NCyan());
    DrawRectangleGradientH((int)x, (int)y + 19, (int)width, 1, Theme::withAlpha(NCyan(), 0.75f), Theme::withAlpha(NCyan(), 0.0f));
}

void MissionScreen::drawDijkstraPanel(const LevelData* data) const
{
    float x = rightPanel.x + 16.0f;
    float w = rightPanel.width - 32.0f;
    float y = rightPanel.y + 50.0f;

    DrawHeading(fontManager, "DIJKSTRA STATE", x, y, w);
    y += 22.0f;

    char line1[96];
    if (isAct2PathVerifyActive())
        snprintf(line1, sizeof(line1), "SRC: v%d   DST: v%d   MODE: TRACE PATH", routeMission.src(), routeMission.dest());
    else if (isAct2SelectMinWaiting())
        snprintf(line1, sizeof(line1), "SRC: v%d   DST: v%d   MODE: SELECT MIN", routeMission.src(), routeMission.dest());
    else if (routeMission.currNode() != -1)
        snprintf(line1, sizeof(line1), "SRC: v%d   DST: v%d   ACTIVE: v%d", routeMission.src(), routeMission.dest(), routeMission.currNode());
    else
        snprintf(line1, sizeof(line1), "SRC: v%d   DST: v%d   ACTIVE: NONE", routeMission.src(), routeMission.dest());
    DrawClippedText(fontManager, line1, (int)x, (int)y, (int)w, 12, NCyanSoft());
    y += 16.0f;

    char promptBuf[180];
    if (isAct2PathVerifyActive())
    {
        snprintf(promptBuf, sizeof(promptBuf),
            "Click shortest path vertices in order (%d traced).",
            act2PlayerPathLen);
    }
    else if (isAct2SelectMinWaiting())
    {
        int minD = getAct2MinUnsettledDist();
        if (minD < RouteMission::INF_COST)
            snprintf(promptBuf, sizeof(promptBuf), "Click unsettled vertex on graph with min dist = %d.", minD);
        else
            snprintf(promptBuf, sizeof(promptBuf), "Click next unsettled vertex on graph.");
    }
    else if (!routeMission.done())
    {
        snprintf(promptBuf, sizeof(promptBuf),
            "Relaxing edges of v%d: press STEP (1 edge) or RUN (all edges of v%d).",
            routeMission.currNode(), routeMission.currNode());
    }
    else
    {
        snprintf(promptBuf, sizeof(promptBuf), "%s", routeMission.expectedActionPrompt().c_str());
    }
    DrawWrappedText(fontManager, promptBuf, (int)x, (int)y, (int)w, 14, 11, NGold(), 2);
    y += 30.0f;

    DrawHeading(fontManager, "LAST EDGE & MIN-HEAP", x, y, w);
    y += 22.0f;

    char edgeLine[120];
    if (routeMission.currFrom() != -1 && routeMission.currNb() != -1)
    {
        char candStr[20];
        FormatCostValue(routeMission.candDist(), RouteMission::INF_COST, TollTrapMission::MIN_COST, candStr, sizeof(candStr));
        snprintf(edgeLine, sizeof(edgeLine), "EDGE: v%d->v%d (w=%d)  CAND: %s  [%s]",
            routeMission.currFrom(), routeMission.currNb(), routeMission.edgeCost(),
            candStr, routeMission.relaxed() ? "RELAXED" : "NO UPDATE");
    }
    else
    {
        snprintf(edgeLine, sizeof(edgeLine), "EDGE: --   WEIGHT: --   CAND: --   [IDLE]");
    }
    DrawClippedText(fontManager, edgeLine, (int)x, (int)y, (int)w, 11,
        routeMission.relaxed() ? NLime() : WHITE);
    y += 16.0f;

    char heapBuf[160];
    int hCount = routeMission.heapCount();
    if (hCount <= 0)
    {
        snprintf(heapBuf, sizeof(heapBuf), "HEAP: [ empty ]");
    }
    else
    {
        int pos = snprintf(heapBuf, sizeof(heapBuf), "HEAP (%d): ", hCount);
        for (int i = 0; i < hCount && pos < 140; i++)
        {
            int hv = -1, hp = 0;
            if (routeMission.heapEntryAt(i, hv, hp))
            {
                pos += snprintf(heapBuf + pos, sizeof(heapBuf) - (size_t)pos, "(v%d:%d)%s", hv, hp, (i + 1 < hCount) ? " " : "");
            }
        }
    }
    DrawClippedText(fontManager, heapBuf, (int)x, (int)y, (int)w, 11, NSky());
    y += 18.0f;

    DrawHeading(fontManager, "DISTANCE / PREV / STATUS", x, y, w);
    y += 22.0f;

    DrawLevelText(fontManager, "VERTEX", (int)x, (int)y, 11, NMuted());
    DrawLevelText(fontManager, "DIST", (int)x + 138, (int)y, 11, NMuted());
    DrawLevelText(fontManager, "PREV", (int)x + 196, (int)y, 11, NMuted());
    DrawLevelText(fontManager, "STATE", (int)x + 248, (int)y, 11, NMuted());
    y += 15.0f;

    if (data != 0)
    {
        int maxRows = (data->graph.vertexCount < 8) ? data->graph.vertexCount : 8;
        for (int i = 0; i < maxRows; i++)
        {
            const LevelVertexData& v = data->graph.vertices[i];
            int dVal = RouteMission::INF_COST;
            int pVal = -1;
            routeMission.distAt(v.id, dVal);
            routeMission.prevOf(v.id, pVal);
            bool settled = routeMission.nodeSettled(v.id);

            char vCol[36];
            snprintf(vCol, sizeof(vCol), "v%d %s", v.id, v.label.c_str());
            char dCol[20];
            FormatCostValue(dVal, RouteMission::INF_COST, TollTrapMission::MIN_COST, dCol, sizeof(dCol));
            char pCol[16];
            if (pVal != -1) snprintf(pCol, sizeof(pCol), "v%d", pVal);
            else snprintf(pCol, sizeof(pCol), "-");

            bool isActive = (!isAct2SelectMinWaiting() && !routeMission.done() && routeMission.currNode() == v.id);
            Color rowCol = isActive ? NGold() : (settled ? NSky() : WHITE);
            DrawClippedText(fontManager, vCol, (int)x, (int)y, 132, 11, rowCol);
            DrawLevelText(fontManager, dCol, (int)x + 138, (int)y, 11, rowCol);
            DrawLevelText(fontManager, pCol, (int)x + 196, (int)y, 11, rowCol);
            DrawLevelText(fontManager, settled ? "SETTLED" : "UNSETTLED", (int)x + 248, (int)y, 11, settled ? NLime() : NMuted());
            y += 15.0f;
        }
    }

    y += 4.0f;
    char pathBuf[160];
    if (act2PathVerified && routeMission.pathReady())
    {
        int pos = snprintf(pathBuf, sizeof(pathBuf), "VERIFIED (COST %d / OPT %d): ", routeMission.cost(), act2RefOptimalCost);
        for (int i = 0; i < routeMission.pathLen() && pos < 145; i++)
        {
            int pid = -1;
            if (routeMission.pathAt(i, pid))
            {
                pos += snprintf(pathBuf + pos, sizeof(pathBuf) - (size_t)pos, "%d%s", pid, (i + 1 < routeMission.pathLen()) ? "->" : "");
            }
        }
        DrawClippedText(fontManager, pathBuf, (int)x, (int)y, (int)w, 12, NLime());
    }
    else if (isAct2PathVerifyActive())
    {
        int pos = snprintf(pathBuf, sizeof(pathBuf), "TRACE PATH: ");
        for (int i = 0; i < act2PlayerPathLen && pos < 140; i++)
        {
            pos += snprintf(pathBuf + pos, sizeof(pathBuf) - (size_t)pos, "v%d%s", act2PlayerPath[i], (i + 1 < act2PlayerPathLen) ? "->" : "->?");
        }
        DrawClippedText(fontManager, pathBuf, (int)x, (int)y, (int)w, 12, NGold());
    }
    else
    {
        snprintf(pathBuf, sizeof(pathBuf), "PATH: %s", routeMission.done() ? "UNREACHABLE" : "COMPUTING...");
        DrawClippedText(fontManager, pathBuf, (int)x, (int)y, (int)w, 12, NMuted());
    }
}

void MissionScreen::drawBellmanFordPanel(const LevelData* data) const
{
    float x = rightPanel.x + 16.0f;
    float w = rightPanel.width - 32.0f;
    float y = rightPanel.y + 50.0f;

    DrawHeading(fontManager, "BELLMAN-FORD STATE", x, y, w);
    y += 21.0f;

    char passLine[96];
    if (tollMission.currentPhase() == TollTrapMission::PHASE_CYCLE_CHECK)
        snprintf(passLine, sizeof(passLine), "SRC: v%d  DST: v%d  PASS: %d (CYCLE CHECK)", tollMission.src(), tollMission.dest(), tollMission.pass());
    else if (tollMission.currentPhase() != TollTrapMission::PHASE_RELAX_PASSES)
        snprintf(passLine, sizeof(passLine), "SRC: v%d  DST: v%d  PASSES COMPLETE", tollMission.src(), tollMission.dest());
    else
        snprintf(passLine, sizeof(passLine), "SRC: v%d  DST: v%d  PASS: %d / %d", tollMission.src(), tollMission.dest(), tollMission.pass(), tollMission.maxPasses());
    DrawClippedText(fontManager, passLine, (int)x, (int)y, (int)w, 11, NCyanSoft());
    y += 15.0f;

    string prompt = tollMission.expectedActionPrompt();
    DrawWrappedText(fontManager, prompt.c_str(), (int)x, (int)y, (int)w, 13, 11, NGold(), 2);
    y += 28.0f;

    char edgeLine[120];
    if (tollMission.fromNode() != -1 && tollMission.toNode() != -1)
    {
        int uDist = TollTrapMission::INF_COST;
        tollMission.distAt(tollMission.fromNode(), uDist);
        char uStr[16], prevStr[16], candStr[16];
        FormatCostValue(uDist, TollTrapMission::INF_COST, TollTrapMission::MIN_COST, uStr, sizeof(uStr));
        FormatCostValue(tollMission.prevDestDist(), TollTrapMission::INF_COST, TollTrapMission::MIN_COST, prevStr, sizeof(prevStr));
        FormatCostValue(tollMission.candDist(), TollTrapMission::INF_COST, TollTrapMission::MIN_COST, candStr, sizeof(candStr));
        snprintf(edgeLine, sizeof(edgeLine), "v%d->v%d (w=%d) d[u]=%s cand=%s old=%s [%s]",
            tollMission.fromNode(), tollMission.toNode(), tollMission.edgeCost(),
            uStr, candStr, prevStr, (tollMission.pass() > tollMission.maxPasses()) ? "CHECKED" : (tollMission.relaxed() ? "RELAXED" : "SKIP"));
    }
    else
    {
        snprintf(edgeLine, sizeof(edgeLine), "EDGE: --  d[u]=--  cand=--  old=--  [IDLE]");
    }
    DrawClippedText(fontManager, edgeLine, (int)x, (int)y, (int)w, 11,
        (tollMission.relaxed() && tollMission.pass() <= tollMission.maxPasses()) ? NLime() : WHITE);
    y += 17.0f;

    DrawHeading(fontManager, "DISTANCE & PREDECESSOR TABLE", x, y, w);
    y += 21.0f;

    DrawLevelText(fontManager, "VERTEX", (int)x, (int)y, 11, NMuted());
    DrawLevelText(fontManager, "DIST", (int)x + 142, (int)y, 11, NMuted());
    DrawLevelText(fontManager, "PREV", (int)x + 198, (int)y, 11, NMuted());
    DrawLevelText(fontManager, "CYCLE", (int)x + 252, (int)y, 11, NMuted());
    y += 14.0f;

    if (data != 0)
    {
        int maxRows = (data->graph.vertexCount < 6) ? data->graph.vertexCount : 6;
        for (int i = 0; i < maxRows; i++)
        {
            const LevelVertexData& v = data->graph.vertices[i];
            int dVal = TollTrapMission::INF_COST;
            int pVal = -1;
            tollMission.distAt(v.id, dVal);
            tollMission.prevOf(v.id, pVal);
            bool shown = tollMission.done();
            bool aff = shown && tollMission.isVertexAffected(v.id);

            char vCol[36];
            snprintf(vCol, sizeof(vCol), "v%d %s", v.id, v.label.c_str());
            char dCol[20];
            FormatCostValue(dVal, TollTrapMission::INF_COST, TollTrapMission::MIN_COST, dCol, sizeof(dCol));
            char pCol[16];
            if (pVal != -1) snprintf(pCol, sizeof(pCol), "v%d", pVal);
            else snprintf(pCol, sizeof(pCol), "-");

            Color rowCol = aff ? NCyan() : WHITE;
            DrawClippedText(fontManager, vCol, (int)x, (int)y, 136, 11, rowCol);
            DrawLevelText(fontManager, dCol, (int)x + 142, (int)y, 11, rowCol);
            DrawLevelText(fontManager, pCol, (int)x + 198, (int)y, 11, rowCol);
            DrawLevelText(fontManager, !shown ? "?" : (aff ? "AFFECTED" : "SAFE"), (int)x + 252, (int)y, 11, !shown ? NMuted() : (aff ? NCyan() : NLime()));
            y += 14.0f;
        }
    }

    y += 4.0f;
    DrawHeading(fontManager, "NEGATIVE CYCLE & DESTINATION", x, y, w);
    y += 20.0f;

    char cycLine[140];
    if (!tollMission.done())
    {
        snprintf(cycLine, sizeof(cycLine), "CHECK: %s",
            tollMission.currentPhase() == TollTrapMission::PHASE_CYCLE_CHECK ? "SCANNING PASS V..." : "PENDING PASS V");
        DrawClippedText(fontManager, cycLine, (int)x, (int)y, (int)w, 11, NAlert());
    }
    else if (tollMission.negCycle())
    {
        int pos = snprintf(cycLine, sizeof(cycLine), "CYCLE (w=%d): ", tollMission.cycleWeight());
        for (int i = 0; i < tollMission.cycleLen() && pos < 125; i++)
        {
            int cid = -1;
            if (tollMission.cycleAt(i, cid))
            {
                pos += snprintf(cycLine + pos, sizeof(cycLine) - (size_t)pos, "%d%s", cid, (i + 1 < tollMission.cycleLen()) ? "->" : "");
            }
        }
        DrawClippedText(fontManager, cycLine, (int)x, (int)y, (int)w, 11, NCyan());
    }
    else
    {
        DrawClippedText(fontManager, "CYCLE CHECK: NO REACHABLE NEGATIVE CYCLE", (int)x, (int)y, (int)w, 11, NLime());
    }
    y += 14.0f;

    char destLine[140];
    if (!tollMission.done())
    {
        if (tollMission.currentPhase() == TollTrapMission::PHASE_RECONSTRUCT_PATH)
        {
            int pos = snprintf(destLine, sizeof(destLine), "TRACE: ");
            for (int i = 0; i < tollMission.pathLen() && pos < 120; i++)
            {
                int pid = -1;
                if (tollMission.pathAt(i, pid)) pos += snprintf(destLine + pos, sizeof(destLine) - (size_t)pos, "%d->", pid);
            }
            snprintf(destLine + pos, sizeof(destLine) - (size_t)pos, "?");
        }
        else snprintf(destLine, sizeof(destLine), "DEST v%d: EVALUATING...", tollMission.dest());
        DrawClippedText(fontManager, destLine, (int)x, (int)y, (int)w, 11, NMuted());
    }
    else if (tollMission.isDestinationAffected())
    {
        snprintf(destLine, sizeof(destLine), "DEST v%d: AFFECTED (NO FINITE PATH)", tollMission.dest());
        DrawClippedText(fontManager, destLine, (int)x, (int)y, (int)w, 11, NCyan());
    }
    else if (tollMission.pathReady())
    {
        int pos = snprintf(destLine, sizeof(destLine), "DEST v%d SAFE | COST %d: ", tollMission.dest(), tollMission.cost());
        for (int i = 0; i < tollMission.pathLen() && pos < 128; i++)
        {
            int pid = -1;
            if (tollMission.pathAt(i, pid))
            {
                pos += snprintf(destLine + pos, sizeof(destLine) - (size_t)pos, "%d%s", pid, (i + 1 < tollMission.pathLen()) ? "->" : "");
            }
        }
        DrawClippedText(fontManager, destLine, (int)x, (int)y, (int)w, 11, NLime());
    }
    else
    {
        snprintf(destLine, sizeof(destLine), "DEST v%d: UNREACHABLE", tollMission.dest());
        DrawClippedText(fontManager, destLine, (int)x, (int)y, (int)w, 11, NMuted());
    }

    drawCycleAnswerButtons();
}

// Kruskal + Union-Find state panel for Level 3.1 ("Build the Tunnel").
void MissionScreen::drawKruskalPanel(const LevelData* data) const
{
    float x = rightPanel.x + 16.0f;
    float w = rightPanel.width - 32.0f;
    float y = rightPanel.y + 50.0f;

    DrawHeading(fontManager, "KRUSKAL STATE", x, y, w);
    y += 22.0f;

    if (!kruskalReady)
    {
        DrawClippedText(fontManager, "Graph is not connected: no spanning tree exists.", (int)x, (int)y, (int)w, 12, NCyan());
        return;
    }

    char line1[96];
    snprintf(line1, sizeof(line1), "EDGES: %d / %d   COMPONENTS: %d   STEPS: %d",
        kruskalMission.acceptedLen(), kruskalMission.targetEdges(), kruskalMission.components(), kruskalMission.steps());
    DrawClippedText(fontManager, line1, (int)x, (int)y, (int)w, 12, NCyanSoft());
    y += 16.0f;

    char line2[96];
    snprintf(line2, sizeof(line2), "MST WEIGHT: %d   MISTAKES: %d / %d   HEAT: %d / %d",
        kruskalMission.totalWeight(), kruskalMission.mistakes(), Act3Rules::MAX_ACT3_MISTAKES,
        kruskalMission.heat(), Act3Rules::HEAT_BUDGET);
    Color line2Col = (kruskalMission.mistakes() > 0) ? NAlert() : NLime();
    DrawClippedText(fontManager, line2, (int)x, (int)y, (int)w, 12, line2Col);
    y += 18.0f;

    if (!isAct3DecideActive() && !isAct3QuestionActive())
    {
        DrawClippedText(fontManager, kruskalMission.status().c_str(), (int)x, (int)y, (int)w, 12,
            kruskalMission.lastActionWasMistake() ? NCyanSoft() : WHITE);
        y += 18.0f;

        if (act3HintActive)
        {
            DrawClippedText(fontManager, kruskalMission.hintText().c_str(), (int)x, (int)y, (int)w, 11, NGold());
        }
    }

    drawAct3DecisionBox();

    // Component legend: pairs color with a plain-text [Cn] tag so the state
    // never relies on color alone.
    float legendY = rightPanel.y + 300.0f;
    int labelByIndex[MAX_VISIBLE_VERTICES];
    int rootIdByIndex[MAX_VISIBLE_VERTICES];
    int vCount = (data != 0) ? data->graph.vertexCount : 0;
    kruskalMission.snapshotComponents(labelByIndex, rootIdByIndex, MAX_VISIBLE_VERTICES);
    char legend[120] = { 0 };
    int lp = 0;
    for (int i = 0; i < vCount && i < MAX_VISIBLE_VERTICES && lp < 112; i++)
    {
        lp += snprintf(legend + lp, sizeof(legend) - (size_t)lp, "v%d=C%d ", data->graph.vertices[i].id, labelByIndex[i]);
    }
    DrawClippedText(fontManager, legend, (int)x, (int)legendY, (int)w, 10, NMuted());
}

// Prim + binary Min-Heap state panel for Level 3.2 ("Power the District").
void MissionScreen::drawPrimPanel(const LevelData* data) const
{
    float x = rightPanel.x + 16.0f;
    float w = rightPanel.width - 32.0f;
    float y = rightPanel.y + 50.0f;

    DrawHeading(fontManager, "PRIM STATE", x, y, w);
    y += 22.0f;

    if (!primReady)
    {
        DrawClippedText(fontManager, "Graph is not connected: no spanning tree exists.", (int)x, (int)y, (int)w, 12, NCyan());
        return;
    }

    char line1[96];
    snprintf(line1, sizeof(line1), "VISITED: %d / %d   EDGES: %d / %d   STEPS: %d",
        primMission.visitedLen(), data != 0 ? data->graph.vertexCount : 0,
        primMission.acceptedLen(), primMission.targetEdges(), primMission.steps());
    DrawClippedText(fontManager, line1, (int)x, (int)y, (int)w, 12, NCyanSoft());
    y += 16.0f;

    char line2[96];
    snprintf(line2, sizeof(line2), "MST WEIGHT: %d   MISTAKES: %d / %d   HEAT: %d / %d",
        primMission.totalWeight(), primMission.mistakes(), Act3Rules::MAX_ACT3_MISTAKES,
        primMission.heat(), Act3Rules::HEAT_BUDGET);
    Color line2Col = (primMission.mistakes() > 0) ? NAlert() : NLime();
    DrawClippedText(fontManager, line2, (int)x, (int)y, (int)w, 12, line2Col);
    y += 18.0f;

    if (!isAct3QuestionActive())
    {
        DrawClippedText(fontManager, primMission.status().c_str(), (int)x, (int)y, (int)w, 12,
            primMission.lastActionWasMistake() ? NCyanSoft() : WHITE);
        y += 18.0f;

        if (act3HintActive)
        {
            DrawClippedText(fontManager, primMission.hintText().c_str(), (int)x, (int)y, (int)w, 11, NGold());
        }
    }

    drawAct3DecisionBox();

    // Crossing-edge MinHeap snapshot (array order) - [CROSS] tagged.
    float heapY = rightPanel.y + 300.0f;
    char heapLine[140] = { 0 };
    int hp = snprintf(heapLine, sizeof(heapLine), "HEAP: ");
    int hc = primMission.heapCount();
    for (int i = 0; i < hc && i < 6 && hp < 130; i++)
    {
        Edge he;
        if (primMission.heapAt(i, he))
        {
            hp += snprintf(heapLine + hp, sizeof(heapLine) - (size_t)hp, "e%d(%d) ", he.getId(), he.getWeight());
        }
    }
    if (hc == 0) snprintf(heapLine + hp, sizeof(heapLine) - (size_t)hp, "empty");
    DrawClippedText(fontManager, heapLine, (int)x, (int)heapY, (int)w, 10, NMuted());
}

void MissionScreen::drawCycleAnswerButtons() const
{
    float x = rightPanel.x + 16.0f;
    float y = rightPanel.y + rightPanel.height - 86.0f;
    bool enabled = cycleButtonsEnabled();

    DrawLevelText(fontManager, (tollReady && tollMission.currentQuestionStep() >= 1) ? "Q2: DEST AFFECTED?" : "Q1: REACHABLE NEG CYCLE?", (int)x, (int)y + 8, 11,
        enabled ? NGold() : NMuted());

    const char* labels[2] = { "YES", "NO" };
    for (int i = 0; i < 2; i++)
    {
        Rectangle r = cycleAnswerRect(i);
        float hover = enabled ? cycleBtnHover[i] : 0.0f;
        Color base = enabled ? Theme::mix(NIndigo(), (i == 0) ? NCyan() : NSky(), 0.22f) : Theme::mix(NIndigo(), NBg(), 0.65f);
        MissionUi::hexFill(r, 6.0f, Theme::mix(base, NCyan(), hover * 0.20f));
        MissionUi::hexOutline(r, 6.0f, 1.5f, enabled ? Theme::mix(NCyan(), WHITE, hover * 0.6f) : Theme::withAlpha(NViolet(), 0.45f));

        int w = MeasureSpaced(fontManager, labels[i], 13, 2);
        DrawSpaced(fontManager, labels[i], (int)(r.x + (r.width - (float)w) * 0.5f), (int)(r.y + 8.0f), 13, 2,
            enabled ? WHITE : Theme::withAlpha(NMuted(), 0.55f));
    }
}

void MissionScreen::drawRightPanel() const
{
    int px = (int)rightPanel.x, py = (int)rightPanel.y, pw = (int)rightPanel.width, ph = (int)rightPanel.height;
    DrawRectangleGradientV(px, py, pw, ph, Theme::mix(NIndigo(), NBgAlt(), 0.5f), Theme::mix(NIndigo(), NBg(), 0.7f));
    LevelData* data = getCurrentLevel();

    DrawRectangleGradientH(px + 3, py + 3, pw - 6, 41, Theme::withAlpha(NViolet(), 0.65f), Theme::withAlpha(NIndigo(), 0.9f));
    DrawRectangle(px + 3, py + 44, pw - 6, 2, NCyan());

    const char* header = (data != 0 && !data->title.empty()) ? data->title.c_str() : "MISSION BRIEFING";
    DrawSpacedCentered(fontManager, header, px + pw / 2, py + 14, 15, 2, NCyanSoft());

    if (act == 1 && level == 1)
    {
        repMission.drawRightPanelInfo(fontManager, data, rightPanel);
        drawButton(BUTTON_RUN, repMission.isQuizVisible() ? "GRAPH" : "QUIZ");
    }
    else if (act == 1 && level == 2)
    {
        scoutMission.drawRightPanelInfo(fontManager, data, rightPanel);
        drawButton(BUTTON_RUN, "RUN");
    }
    else if (act == 2 && level == 1)
    {
        drawDijkstraPanel(data);
        drawButton(BUTTON_RUN, "RUN");
    }
    else if (act == 2 && level == 2)
    {
        drawBellmanFordPanel(data);
        drawButton(BUTTON_RUN, "RUN");
    }
    else if (act == 3 && level == 1)
    {
        drawKruskalPanel(data);
        drawButton(BUTTON_RUN, "MANUAL");
    }
    else if (act == 3 && level == 2)
    {
        drawPrimPanel(data);
        drawButton(BUTTON_RUN, "MANUAL");
    }
    else
    {
        DrawHeading(fontManager, "MISSION OBJECTIVE", rightPanel.x + 22.0f, rightPanel.y + 60.0f, rightPanel.width - 44.0f);
        DrawHeading(fontManager, "NETWORK TELEMETRY", rightPanel.x + 22.0f, rightPanel.y + 212.0f, rightPanel.width - 44.0f);
        DrawLevelText(fontManager, MissionObjectiveSummary(act, level), px + 22, py + 92, 13, WHITE);
        if (data != 0)
            DrawLevelText(fontManager, TextFormat("VERTICES: %d   EDGES: %d", data->graph.vertexCount, data->graph.edgeCount),
                px + 22, py + 242, 13, NCyanSoft());
        drawButton(BUTTON_RUN, "RUN");
    }

    drawButton(BUTTON_STEP, "STEP");
    drawButton(BUTTON_RESTART, "RESTART");
    DrawFrame(rightPanel, true, 22.0f);
}

void MissionScreen::drawTimeline() const
{
    int tx = (int)timelineArea.x, ty = (int)timelineArea.y, tw = (int)timelineArea.width, th = (int)timelineArea.height;
    DrawRectangleGradientV(tx, ty, tw, th, Theme::mix(NIndigo(), NBgAlt(), 0.45f), Theme::mix(NIndigo(), NBg(), 0.75f));

    const char* defaults[5] = { "1. BOOT", "2. SCAN", "3. PROCESS", "4. VERIFY", "5. COMPLETE" };
    int activeStep = currentStep;
    if (act == 1 && level == 1) activeStep = repMission.getStage();
    else if (act == 1 && level == 2) activeStep = scoutMission.isCompleted() ? 4 : scoutMission.getCurrentObjective();
    else if (act == 2 && level == 1)
    {
        if (isMissionPassed() || isMissionFailed()) activeStep = 4;
        else if (routeMission.done() || routeMission.currentPhase() == RouteMission::PHASE_RECONSTRUCT_PATH) activeStep = 3;
        else if (routeMission.steps() == 0) activeStep = 0;
        else if (routeMission.currentPhase() == RouteMission::PHASE_RELAX_EDGES) activeStep = 2;
        else activeStep = 1;
    }
    else if (act == 2 && level == 2)
    {
        if (isMissionPassed() || isMissionFailed()) activeStep = 4;
        else if (tollMission.done() || tollMission.currentPhase() == TollTrapMission::PHASE_QUESTIONS ||
            tollMission.currentPhase() == TollTrapMission::PHASE_RECONSTRUCT_PATH) activeStep = 3;
        else if (tollMission.currentPhase() == TollTrapMission::PHASE_CYCLE_CHECK) activeStep = 2;
        else if (tollMission.steps() > 0) activeStep = 1;
        else activeStep = 0;
    }
    else if (act == 3 && level == 1 && kruskalReady)
    {
        if (isMissionPassed() || isMissionFailed()) activeStep = 4;
        else if (kruskalMission.currentPhase() == Level3_1::PHASE_VERIFY_QA) activeStep = 3;
        else if (kruskalMission.currentPhase() == Level3_1::PHASE_DECIDE) activeStep = 2;
        else if (kruskalMission.steps() > 0) activeStep = 1;
        else activeStep = 0;
    }
    else if (act == 3 && level == 2 && primReady)
    {
        if (isMissionPassed() || isMissionFailed()) activeStep = 4;
        else if (primMission.currentPhase() == Level3_2::PHASE_VERIFY_QA) activeStep = 3;
        else if (primMission.visitedLen() * 2 >= primMission.targetEdges() + 1) activeStep = 2;
        else if (primMission.steps() > 0) activeStep = 1;
        else activeStep = 0;
    }

    float pad = 42.0f;
    float slotW = (timelineArea.width - pad * 2.0f) / 5.0f;
    for (int i = 0; i < 5; i++)
    {
        Rectangle slot = Rectangle{ timelineArea.x + pad + (float)i * slotW + 6.0f, timelineArea.y + 20.0f, slotW - 12.0f, 42.0f };
        bool active = (i == activeStep);
        bool done = (i < activeStep) || isLevelCompleted();

        MissionUi::hexFill(slot, 6.0f, active ? Theme::withAlpha(NCyan(), 0.25f) : Theme::withAlpha(NBg(), 0.8f));
        MissionUi::hexOutline(slot, 6.0f, active ? 2.0f : 1.0f, active ? NCyanSoft() : (done ? NLime() : Theme::withAlpha(NViolet(), 0.6f)));

        const char* label = defaults[i];
        if (act == 1 && level == 1) label = repMission.getTimelineLabel(i);
        else if (act == 1 && level == 2) label = scoutMission.getTimelineLabel(i);
        else if (act == 2) label = Act2StageLabel(level, i);
        else if (act == 3 && level == 1)
        {
            const char* names[5] = { "1. SORT EDGES", "2. SELECT EDGE", "3. UNION-FIND", "4. VERIFY Q&A", "5. COMPLETE" };
            label = names[i];
        }
        else if (act == 3 && level == 2)
        {
            const char* names[5] = { "1. INIT START", "2. SELECT CROSS", "3. GROW TREE", "4. VERIFY Q&A", "5. COMPLETE" };
            label = names[i];
        }

        int lw = MeasureLevelText(fontManager, label, 13);
        DrawLevelText(fontManager, label, (int)(slot.x + (slot.width - (float)lw) * 0.5f), (int)(slot.y + 14.0f), 13,
            active ? WHITE : (done ? NLime() : NMuted()));
    }
    DrawFrame(timelineArea, false, 14.0f);
}

void MissionScreen::drawAct2ResultScreen() const
{
    bool passed = isMissionPassed();
    int earnedStars = getEarnedStars();
    int mistakes = getAct2Mistakes();
    int heatUsed = getAct2Heat();
    int heatCap = getAct2HeatBudget();
    float anim = Ease(resultModalAnim);

    DrawRectangle(0, 94, Theme::WINDOW_WIDTH, Theme::WINDOW_HEIGHT - 94, Theme::withAlpha(BLACK, 0.80f * anim));

    float modalW = 940.0f;
    float modalH = 560.0f;
    float modalX = (float)Theme::WINDOW_WIDTH * 0.5f - modalW * 0.5f;
    float modalY = 108.0f + (1.0f - anim) * 24.0f;
    Rectangle modal = Rectangle{ modalX, modalY, modalW, modalH };

    MissionUi::hexFill(modal, 16.0f, Theme::mix(NIndigo(), NBg(), 0.55f));
    DrawFrame(modal, true, 26.0f);

    Color accent = passed ? NLime() : NCyan();
    DrawRectangleGradientH((int)modalX + 4, (int)modalY + 4, (int)modalW - 8, 46,
        Theme::withAlpha(accent, 0.30f), Theme::withAlpha(NIndigo(), 0.92f));
    DrawRectangle((int)modalX + 4, (int)modalY + 50, (int)modalW - 8, 2, accent);

    const char* reason = (mistakes >= MAX_ACT2_MISTAKES) ? "3 MISTAKES"
        : (heatUsed > heatCap ? "HEAT EXCEEDED" : "INVALID RESULT");
    char headerText[80];
    if (passed) snprintf(headerText, sizeof(headerText), "LEVEL 2.%d // MISSION COMPLETE", level);
    else snprintf(headerText, sizeof(headerText), "LEVEL 2.%d // MISSION FAILED - %s", level, reason);
    DrawSpacedCentered(fontManager, headerText, (int)(modalX + modalW * 0.5f), (int)modalY + 16, 20, 3,
        passed ? NLime() : NCyanSoft());

    for (int i = 0; i < 3; i++)
    {
        Vector2 sc = resultStarCenter(i);
        sc.y += (1.0f - anim) * 24.0f;
        bool unlocked = (i < earnedStars);
        bool focused = (hoveredResultStar == i || selectedResultStar == i);
        float outerR = focused ? 24.0f : 21.0f;
        DrawHexOutline(sc, outerR + 7.0f, Clock() * 18.0f * (i % 2 == 0 ? 1.0f : -1.0f),
            focused ? 2.0f : 1.2f, unlocked ? Theme::withAlpha(NGold(), 0.75f) : Theme::withAlpha(NViolet(), 0.45f));
        DrawStarShape(sc, outerR, outerR * 0.46f,
            unlocked ? NGold() : Theme::withAlpha(NBgAlt(), 0.9f),
            unlocked ? WHITE : Theme::withAlpha(NMuted(), 0.6f));
    }

    const char* starHint = "STAR 1: Valid Completion Before Mistake/Heat Budget Exhausted";
    if (selectedResultStar == 1) starHint = "STAR 2: Valid Result Within 1.25x Ref Cost & <= 1 Mistake";
    else if (selectedResultStar == 2) starHint = "STAR 3: Valid Optimal Result With 0 Mistakes";
    if (!passed) starHint = "NO STARS: Replay with fewer than 3 mistakes and stay within the heat budget";
    DrawSpacedCentered(fontManager, starHint, (int)(modalX + modalW * 0.5f), (int)modalY + 122, 11, 2, NGold());

    float colGap = 22.0f;
    float colW = (modalW - 64.0f - colGap) * 0.5f;
    float leftX = modalX + 32.0f;
    float rightX = leftX + colW + colGap;
    float bodyY = modalY + 148.0f;

    Rectangle leftBox = Rectangle{ leftX, bodyY, colW, 240.0f };
    Rectangle rightBox = Rectangle{ rightX, bodyY, colW, 240.0f };
    MissionUi::hexFill(leftBox, 10.0f, Theme::withAlpha(NBg(), 0.72f));
    MissionUi::hexOutline(leftBox, 10.0f, 1.2f, Theme::withAlpha(NCyan(), 0.4f));
    MissionUi::hexFill(rightBox, 10.0f, Theme::withAlpha(NBg(), 0.72f));
    MissionUi::hexOutline(rightBox, 10.0f, 1.2f, Theme::withAlpha(NCyan(), 0.4f));

    DrawHeading(fontManager, "MISSION OBJECTIVES", leftX + 14.0f, bodyY + 12.0f, colW - 28.0f);
    DrawHeading(fontManager, "EXECUTION TELEMETRY", rightX + 14.0f, bodyY + 12.0f, colW - 28.0f);

    if (level == 1)
    {
        int srcDist = RouteMission::INF_COST;
        routeMission.distAt(routeMission.src(), srcDist);
        bool objDone[5] = {
            routeMission.started() && srcDist == 0,
            routeMission.done() || routeMission.currentPhase() == RouteMission::PHASE_RECONSTRUCT_PATH,
            routeMission.done() || routeMission.currentPhase() == RouteMission::PHASE_RECONSTRUCT_PATH,
            act2PathVerified && routeMission.pathReady() && !isAct2BudgetExhausted(),
            routeMission.isVerified() && passed
        };
        const char* objLabels[5] = {
            "1. Source vertex initialized (dist = 0)",
            "2. Minimum tentative vertex selections",
            "3. Edge relaxation passes completed",
            "4. Shortest path verified by player",
            "5. Independent verification & heat budget"
        };

        float oy = bodyY + 42.0f;
        for (int i = 0; i < 5; i++)
        {
            const char* tag = objDone[i] ? "[DONE]" : (passed ? "[PENDING]" : "[FAILED]");
            Color col = objDone[i] ? NLime() : (passed ? NMuted() : NCyan());
            DrawClippedText(fontManager, objLabels[i], (int)leftX + 14, (int)oy, (int)colW - 86, 12, WHITE);
            DrawLevelText(fontManager, tag, (int)(leftX + colW - 68.0f), (int)oy, 12, col);
            oy += 26.0f;
        }

        char pathStr[120];
        if (act2PathVerified && routeMission.pathReady())
        {
            int pos = 0;
            for (int i = 0; i < routeMission.pathLen() && pos < 105; i++)
            {
                int pid = -1;
                if (routeMission.pathAt(i, pid))
                    pos += snprintf(pathStr + pos, sizeof(pathStr) - (size_t)pos, "%d%s", pid, (i + 1 < routeMission.pathLen()) ? " -> " : "");
            }
        }
        else
        {
            snprintf(pathStr, sizeof(pathStr), "Incomplete");
        }

        float sy = bodyY + 40.0f;
        DrawClippedText(fontManager, "Mission: Fastest Escape  |  Algorithm: Dijkstra", (int)rightX + 14, (int)sy, (int)colW - 28, 12, NCyanSoft()); sy += 22.0f;
        DrawClippedText(fontManager, TextFormat("Shortest Path: %s", pathStr), (int)rightX + 14, (int)sy, (int)colW - 28, 12, NLime()); sy += 22.0f;
        DrawClippedText(fontManager, TextFormat("Path Cost: %d  (Ref Optimal: %d)", routeMission.cost(), act2RefOptimalCost), (int)rightX + 14, (int)sy, (int)colW - 28, 12, WHITE); sy += 22.0f;
        DrawClippedText(fontManager, TextFormat("Mistakes: %d / %d   |   Steps: %d   |   Time: %.1fs", mistakes, MAX_ACT2_MISTAKES, routeMission.steps(), missionRunSeconds),
            (int)rightX + 14, (int)sy, (int)colW - 28, 12, mistakes >= MAX_ACT2_MISTAKES ? NCyan() : WHITE); sy += 22.0f;
        DrawClippedText(fontManager, TextFormat("Heat Used: %d / %d   |   Stars Earned: %d / 3", heatUsed, heatCap, earnedStars),
            (int)rightX + 14, (int)sy, (int)colW - 28, 12, passed ? NGold() : NCyan());
    }
    else
    {
        int srcDist = TollTrapMission::INF_COST;
        tollMission.distAt(tollMission.src(), srcDist);
        bool objDone[6] = {
            tollMission.started() && srcDist == 0,
            tollMission.done() || tollMission.currentPhase() != TollTrapMission::PHASE_RELAX_PASSES,
            tollMission.done() || tollMission.currentPhase() == TollTrapMission::PHASE_QUESTIONS || tollMission.currentPhase() == TollTrapMission::PHASE_RECONSTRUCT_PATH,
            tollMission.isCycleAnswerCorrect(),
            tollMission.isDestAffectedAnswerCorrect(),
            tollMission.isVerified() && passed
        };
        const char* objLabels[6] = {
            "1. Source vertex initialized (dist = 0)",
            "2. Bellman-Ford relaxation passes",
            "3. Negative-cycle check (Pass V)",
            "4. Negative-cycle result answered",
            "5. Destination affected status verified",
            "6. Independent verification & heat budget"
        };

        float oy = bodyY + 40.0f;
        for (int i = 0; i < 6; i++)
        {
            const char* tag = objDone[i] ? "[DONE]" : (passed ? "[PENDING]" : "[FAILED]");
            Color col = objDone[i] ? NLime() : (passed ? NMuted() : NCyan());
            DrawClippedText(fontManager, objLabels[i], (int)leftX + 14, (int)oy, (int)colW - 86, 11, WHITE);
            DrawLevelText(fontManager, tag, (int)(leftX + colW - 68.0f), (int)oy, 11, col);
            oy += 22.0f;
        }

        char cycStr[100];
        if (!tollMission.done())
        {
            snprintf(cycStr, sizeof(cycStr), "Hidden until solved");
        }
        else if (tollMission.negCycle())
        {
            int pos = 0;
            for (int i = 0; i < tollMission.cycleLen() && pos < 80; i++)
            {
                int cid = -1;
                if (tollMission.cycleAt(i, cid))
                    pos += snprintf(cycStr + pos, sizeof(cycStr) - (size_t)pos, "%d%s", cid, (i + 1 < tollMission.cycleLen()) ? "->" : "");
            }
            snprintf(cycStr + pos, sizeof(cycStr) - (size_t)pos, " (w=%d)", tollMission.cycleWeight());
        }
        else
        {
            snprintf(cycStr, sizeof(cycStr), "None detected");
        }

        char pathStr[100];
        if (tollMission.isDestinationAffected())
            snprintf(pathStr, sizeof(pathStr), "Undefined (affected by cycle)");
        else if (tollMission.pathReady())
        {
            int pos = 0;
            for (int i = 0; i < tollMission.pathLen() && pos < 80; i++)
            {
                int pid = -1;
                if (tollMission.pathAt(i, pid))
                    pos += snprintf(pathStr + pos, sizeof(pathStr) - (size_t)pos, "%d%s", pid, (i + 1 < tollMission.pathLen()) ? "->" : "");
            }
            snprintf(pathStr + pos, sizeof(pathStr) - (size_t)pos, " (cost=%d)", tollMission.cost());
        }
        else
        {
            snprintf(pathStr, sizeof(pathStr), "Unreachable");
        }

        float sy = bodyY + 38.0f;
        DrawClippedText(fontManager, "Mission: Toll Trap  |  Algorithm: Bellman-Ford", (int)rightX + 14, (int)sy, (int)colW - 28, 11, NCyanSoft()); sy += 20.0f;
        DrawClippedText(fontManager, !tollMission.done() ? "Negative Cycle: Hidden until solved" : TextFormat("Negative Cycle: %s (%s)", tollMission.negCycle() ? "DETECTED" : "NONE", cycStr),
            (int)rightX + 14, (int)sy, (int)colW - 28, 11, !tollMission.done() ? NMuted() : (tollMission.negCycle() ? NCyan() : NLime())); sy += 20.0f;
        DrawClippedText(fontManager, !tollMission.done() ? "Destination Status: Hidden until solved" : TextFormat("Dest v%d Status: %s", tollMission.dest(),
            tollMission.isDestinationAffected() ? "AFFECTED" : "UNAFFECTED (FINITE)"),
            (int)rightX + 14, (int)sy, (int)colW - 28, 11, !tollMission.done() ? NMuted() : (tollMission.isDestinationAffected() ? NCyan() : NLime())); sy += 20.0f;
        DrawClippedText(fontManager, TextFormat("Destination Path: %s", tollMission.done() ? pathStr : "Hidden until solved"), (int)rightX + 14, (int)sy, (int)colW - 28, 11, WHITE); sy += 20.0f;
        DrawClippedText(fontManager, TextFormat("Mistakes: %d / %d   |   Steps: %d   |   Time: %.1fs", mistakes, MAX_ACT2_MISTAKES, tollMission.steps(), missionRunSeconds),
            (int)rightX + 14, (int)sy, (int)colW - 28, 11, mistakes >= MAX_ACT2_MISTAKES ? NCyan() : WHITE); sy += 20.0f;
        DrawClippedText(fontManager, TextFormat("Heat Used: %d / %d   |   Stars Earned: %d / 3", heatUsed, heatCap, earnedStars),
            (int)rightX + 14, (int)sy, (int)colW - 28, 11, passed ? NGold() : NCyan());
    }

    Rectangle debriefBox = Rectangle{ leftX, bodyY + 250.0f, modalW - 64.0f, 84.0f };
    MissionUi::hexFill(debriefBox, 10.0f, Theme::withAlpha(NBg(), 0.72f));
    MissionUi::hexOutline(debriefBox, 10.0f, 1.2f, Theme::withAlpha(NViolet(), 0.55f));
    DrawHeading(fontManager, "TACTICAL DEBRIEF", leftX + 14.0f, debriefBox.y + 8.0f, debriefBox.width - 28.0f);

    char debrief[300];
    if (level == 1)
        snprintf(debrief, sizeof(debrief), "Heat = route cost %d + %d mistake(s) x %d = %d (budget %d). Dijkstra settles the minimum unsettled vertex; with non-negative weights that distance is final.",
            heatUsed - mistakes * Act2Rules::MISTAKE_HEAT, mistakes, Act2Rules::MISTAKE_HEAT, heatUsed, heatCap);
    else
        snprintf(debrief, sizeof(debrief), "Heat = %d mistake(s) x %d = %d (budget %d). %s",
            mistakes, Act2Rules::MISTAKE_HEAT, heatUsed, heatCap,
            !tollMission.done() ? "Bellman-Ford needs V-1 relaxation passes, then one more pass to detect a negative cycle."
            : (!tollMission.negCycle() ? "No reachable negative cycle, so every finite distance is a true shortest path."
                : (tollMission.isDestinationAffected() ? "The destination is reachable from a negative cycle, so it has no finite shortest path."
                    : "A negative cycle exists but cannot reach the destination, so its shortest path stays valid.")));
    DrawWrappedText(fontManager, debrief, (int)leftX + 14, (int)debriefBox.y + 34, (int)debriefBox.width - 28, 16, 12, NCyanSoft(), 3);

    int btnCount = passed ? 3 : 2;
    const char* passLabels[3] = { "NEXT LEVEL", "REPLAY", "BACK" };
    const char* failLabels[2] = { "REPLAY MISSION", "BACK TO LEVELS" };

    for (int i = 0; i < btnCount; i++)
    {
        Rectangle br = resultButtonRect(i, passed);
        br.y += (1.0f - anim) * 24.0f;
        float hover = resultBtnHover[i];
        const char* label = passed ? passLabels[i] : failLabels[i];

        Color base = (i == 0)
            ? Theme::mix(NIndigo(), passed ? NLime() : NCyan(), 0.24f)
            : Theme::mix(NIndigo(), NViolet(), 0.26f);
        MissionUi::hexFill(br, 8.0f, Theme::mix(base, NCyan(), hover * 0.20f));
        MissionUi::hexOutline(br, 8.0f, 2.0f, Theme::mix(i == 0 ? accent : NCyan(), WHITE, hover * 0.6f));

        int w = MeasureSpaced(fontManager, label, 15, 2);
        DrawSpaced(fontManager, label, (int)(br.x + (br.width - (float)w) * 0.5f), (int)(br.y + 12.0f), 15, 2, WHITE);
    }
}

int MissionScreen::update(float deltaTime)
{
    elapsed += deltaTime;
    introFade = MissionUi::clamp01(elapsed / 0.5f);
    if (stageFade < 1.0f) stageFade = MissionUi::clamp01(stageFade + deltaTime * 3.5f);

    if (act == 2)
    {
        syncAct2State();
        if (!isAct2ResultActive())
        {
            missionRunSeconds += deltaTime;
        }
    }

    if (act == 2 && autoSimulating)
    {
        autoStepTimer += deltaTime;
        if (autoStepTimer >= 0.38f && isAct2Stepping())
        {
            autoStepTimer = 0.0f;
            int before = getAct2Mistakes();
            if (level == 1) routeMission.step();
            else tollMission.step();
            finishAct2Action(before);
        }
        if (!isAct2Stepping()) autoSimulating = false;
        // Level 2.2: auto-run relaxes the rest of the current pass only, then pauses.
        if (level == 2 && tollReady &&
            (tollMission.currentPhase() != TollTrapMission::PHASE_RELAX_PASSES || tollMission.pass() != act2AutoPass))
            autoSimulating = false;
    }

    Vector2 mouse = GetMousePosition();
    bool clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

    bool act2Modal = isAct2ResultActive();
    if (act2Modal)
    {
        autoSimulating = false;
        resultModalAnim = MissionUi::clamp01(resultModalAnim + deltaTime * 4.0f);
        bool passed = isMissionPassed();
        int btnCount = passed ? 3 : 2;

        hoveredResultBtn = findResultButtonAt(mouse, passed);
        hoveredResultStar = findResultStarAt(mouse);
        if (clicked && hoveredResultStar >= 0) selectedResultStar = hoveredResultStar;

        for (int i = 0; i < 3; i++)
        {
            float target = (i < btnCount && hoveredResultBtn == i) ? 1.0f : 0.0f;
            resultBtnHover[i] += (target - resultBtnHover[i]) * MissionUi::clamp01(deltaTime * 14.0f);
        }

        if (IsKeyPressed(KEY_ESCAPE)) return ACTION_BACK;
        if (IsKeyPressed(KEY_R)) { resetMissionState(); return ACTION_NONE; }
        if (IsKeyPressed(KEY_ENTER) && passed) return ACTION_NEXT;

        if (clicked && hoveredResultBtn >= 0)
        {
            if (passed)
            {
                if (hoveredResultBtn == 0) return ACTION_NEXT;
                if (hoveredResultBtn == 1) { resetMissionState(); return ACTION_NONE; }
                if (hoveredResultBtn == 2) return ACTION_BACK;
            }
            else
            {
                if (hoveredResultBtn == 0) { resetMissionState(); return ACTION_NONE; }
                if (hoveredResultBtn == 1) return ACTION_BACK;
            }
        }
        return ACTION_NONE;
    }

    bool resultActive = (act == 1 && level == 1 && repMission.isResultScreenActive()) ||
        (act == 1 && level == 2 && scoutMission.isResultScreenActive());

    if (!resultActive)
    {
        hoveredButton = findButtonAt(mouse);
        for (int i = 0; i < BUTTON_COUNT; i++)
        {
            float target = (hoveredButton == i && buttonEnabled(i)) ? 1.0f : 0.0f;
            buttonHover[i] += (target - buttonHover[i]) * MissionUi::clamp01(deltaTime * 14.0f);
        }

        hoveredCycleBtn = findCycleButtonAt(mouse);
        for (int i = 0; i < 2; i++)
        {
            float target = (cycleButtonsEnabled() && hoveredCycleBtn == i) ? 1.0f : 0.0f;
            cycleBtnHover[i] += (target - cycleBtnHover[i]) * MissionUi::clamp01(deltaTime * 14.0f);
        }

        hoveredVertex = findVertexAt(mouse);
        hoveredEdge = (act == 2 && level == 2) ? findEdgeAt(mouse) : -1;

        LevelData* data = getCurrentLevel();
        int vCount = (data != 0 && data->graph.vertexCount < MAX_VISIBLE_VERTICES) ? data->graph.vertexCount : MAX_VISIBLE_VERTICES;
        for (int i = 0; i < vCount; i++)
        {
            float target = (hoveredVertex == i) ? 1.0f : 0.0f;
            vertexHover[i] += (target - vertexHover[i]) * MissionUi::clamp01(deltaTime * 14.0f);
        }

        int eCount = (data != 0 && data->graph.edgeCount < MAX_VISIBLE_EDGES) ? data->graph.edgeCount : MAX_VISIBLE_EDGES;
        for (int i = 0; i < eCount; i++)
        {
            float target = (hoveredEdge == i) ? 1.0f : 0.0f;
            edgeHover[i] += (target - edgeHover[i]) * MissionUi::clamp01(deltaTime * 14.0f);
        }

        if (clicked && hoveredVertex >= 0 && data != 0)
        {
            selectedVertex = hoveredVertex;
            int clickedVertexId = data->graph.vertices[hoveredVertex].id;
            if (act == 1 && level == 1) repMission.selectVertex(hoveredVertex);
            else if (act == 1 && level == 2) scoutMission.selectVertex(clickedVertexId);
            else if (act == 2) handleAct2Vertex(clickedVertexId);
        }
        else if (clicked && hoveredEdge >= 0 && act == 2) handleAct2Edge(hoveredEdge);
        else if (clicked && hoveredCycleBtn >= 0) handleAct2Answer(hoveredCycleBtn == 0);
    }
    else
    {
        hoveredButton = -1;
        hoveredVertex = -1;
        hoveredEdge = -1;
        hoveredCycleBtn = -1;
    }

    if (act == 1 && level == 1)
    {
        int res = repMission.update(graphArea, rightPanel, timelineArea, mouse, clicked, elapsed);
        currentStep = repMission.getStage();
        if (res == 1) { resetMissionState(); return ACTION_NONE; }
        if (res == 2) return ACTION_NEXT;
        if (res == 3) return ACTION_BACK;
        if (repMission.isResultScreenActive()) return ACTION_NONE;
    }
    else if (act == 1 && level == 2)
    {
        int res = scoutMission.update(graphArea, rightPanel, mouse, clicked, elapsed);
        currentStep = scoutMission.isCompleted() ? FinalStep() : scoutMission.getCurrentObjective();
        if (res == 1) { resetMissionState(); return ACTION_NONE; }
        if (res == 2) return ACTION_NEXT;
        if (res == 3) return ACTION_BACK;
        if (scoutMission.isResultScreenActive()) return ACTION_NONE;
    }

    if (IsKeyPressed(KEY_ESCAPE)) return ACTION_BACK;
    if (IsKeyPressed(KEY_R)) { resetMissionState(); return ACTION_NONE; }
    if (IsKeyPressed(KEY_ENTER) && isLevelCompleted()) return ACTION_NEXT;

    if (act == 2 && level == 2)
    {
        if (IsKeyPressed(KEY_Y)) handleAct2Answer(true);
        else if (IsKeyPressed(KEY_N)) handleAct2Answer(false);
    }

    if (clicked && hoveredButton >= 0 && buttonEnabled(hoveredButton))
    {
        pressedButton = hoveredButton;
        if (hoveredButton == BUTTON_RESTART) resetMissionState();
        else if (hoveredButton == BUTTON_RUN && isLevelCompleted() && act != 2) return ACTION_NEXT;
        else if (act == 1 && level == 1)
        {
            if (hoveredButton == BUTTON_STEP) repMission.stepStage();
            else if (hoveredButton == BUTTON_RUN)
            {
                if (repMission.isQuizVisible()) repMission.setStage(GraphRepresentationMission::STAGE_GRAPH);
                else repMission.openQuiz();
            }
            currentStep = repMission.getStage();
        }
        else if (act == 1 && level == 2)
        {
            if (hoveredButton == BUTTON_STEP) scoutMission.step();
            else if (hoveredButton == BUTTON_RUN) scoutMission.runAll();
            currentStep = scoutMission.isCompleted() ? FinalStep() : scoutMission.getCurrentObjective();
        }
        else if (act == 2)
        {
            int before = getAct2Mistakes();
            act2GuardNotice[0] = '\0';
            if (hoveredButton == BUTTON_STEP)
            {
                autoSimulating = false;
                if (isAct2SelectMinWaiting())
                {
                    act2GuideFrontier = true;
                    snprintf(act2GuardNotice, sizeof(act2GuardNotice), "Your decision: compare the gold frontier vertices and click the minimum.");
                }
                else if (level == 1) routeMission.step();
                else tollMission.step();
            }
            else if (hoveredButton == BUTTON_RUN)
            {
                autoSimulating = !autoSimulating;
                autoStepTimer = 0.38f;
                if (autoSimulating && level == 2)
                {
                    act2AutoPass = tollMission.pass();
                    tollMission.markAutoSimulated();
                    snprintf(act2GuardNotice, sizeof(act2GuardNotice), "Auto-run used: this attempt can earn at most 1 star.");
                }
            }
            if (hoveredButton != BUTTON_RESTART) finishAct2Action(before);
        }
        else if (act == 3 && level == 1 && kruskalReady)
        {
            if (hoveredButton == BUTTON_STEP) kruskalMission.step();
            else if (hoveredButton == BUTTON_RUN) { int g = 0; while (!kruskalMission.done() && g++ < 128) kruskalMission.step(); }
            if (kruskalMission.done()) currentStep = FinalStep();
        }
        else if (act == 3 && level == 2 && primReady)
        {
            if (hoveredButton == BUTTON_STEP) primMission.step();
            else if (hoveredButton == BUTTON_RUN) { int g = 0; while (!primMission.done() && g++ < 128) primMission.step(); }
            if (primMission.done()) currentStep = FinalStep();
        }
        else if (act == 4 && level == 1 && topologicalReady)
        {
            if (hoveredButton == BUTTON_STEP) topologicalMission.step();
            else if (hoveredButton == BUTTON_RUN) { int g = 0; while (!topologicalMission.done() && g++ < 128) topologicalMission.step(); }
            if (topologicalMission.done()) currentStep = FinalStep();
        }
        else if (act == 4 && level == 2 && bipartiteReady)
        {
            if (hoveredButton == BUTTON_STEP) bipartiteMission.step();
            else if (hoveredButton == BUTTON_RUN) { int g = 0; while (!bipartiteMission.done() && g++ < 128) bipartiteMission.step(); }
            if (bipartiteMission.done()) currentStep = FinalStep();
        }
        else if (act == 5 && level == 1 && weakPointReady)
        {
            if (hoveredButton == BUTTON_STEP) weakPointMission.step();
            else if (hoveredButton == BUTTON_RUN) { int g = 0; while (!weakPointMission.done() && g++ < 128) weakPointMission.step(); }
            if (weakPointMission.done()) currentStep = FinalStep();
        }
        else if (act == 5 && level == 2 && maxFlowReady)
        {
            if (hoveredButton == BUTTON_STEP) maxFlowMission.step();
            else if (hoveredButton == BUTTON_RUN) { int g = 0; while (!maxFlowMission.done() && g++ < 128) maxFlowMission.step(); }
            if (maxFlowMission.done()) currentStep = FinalStep();
        }
    }
    else if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT))
    {
        pressedButton = -1;
    }

    return ACTION_NONE;
}

void MissionScreen::draw() const
{
    ClearBackground(NBg());
    drawHeader();

    if (act == 1 && level == 1 && repMission.isResultScreenActive())
    {
        repMission.drawResultScreen(fontManager, graphArea, rightPanel, elapsed);
        return;
    }
    if (act == 1 && level == 2 && scoutMission.isResultScreenActive())
    {
        scoutMission.drawResultScreen(fontManager, graphArea, rightPanel, elapsed);
        return;
    }

    drawTopStatusBar();
    drawGraph();
    drawRightPanel();
    drawTimeline();

    if (isAct2ResultActive())
    {
        drawAct2ResultScreen();
    }
}

bool MissionScreen::isMissionPassed() const
{
    if (act == 1 && level == 1) return repMission.isCompleted();
    if (act == 1 && level == 2) return scoutMission.isCompleted();
    if (act == 2 && level == 1)
    {
        return routeReady && routeMission.isPassed();
    }
    if (act == 2 && level == 2) return tollReady && tollMission.isPassed();
    if (act == 3 && level == 1) return kruskalReady && kruskalMission.isPassed();
    if (act == 3 && level == 2) return primReady && primMission.isPassed();
    if (act == 4 && level == 1) return topologicalReady && topologicalMission.done();
    if (act == 4 && level == 2) return bipartiteReady && bipartiteMission.done();
    if (act == 5 && level == 1) return weakPointReady && weakPointMission.done();
    if (act == 5 && level == 2) return maxFlowReady && maxFlowMission.done();
    return currentStep >= FinalStep();
}

bool MissionScreen::isMissionFailed() const
{
    if (act == 2) return isAct2BudgetExhausted();
    if (act == 3) return act3LevelFailed();
    return false;
}

int MissionScreen::getEarnedStars() const
{
    if (!isMissionPassed() || isMissionFailed()) return 0;
    if (act == 1 && level == 1) return repMission.getStars();
    if (act == 1 && level == 2) return scoutMission.getStars();
    if (act == 2) return level == 1 ? routeMission.stars() : tollMission.stars();
    if (act == 3) return level == 1 ? kruskalMission.stars() : primMission.stars();
    return 3;
}

bool MissionScreen::isLevelCompleted() const
{
    return isMissionPassed();
}
