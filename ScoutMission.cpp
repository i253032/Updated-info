#include "ScoutMission.h"
#include "MissionUi.h"
#include "Theme.h"
#include <cmath>
#include <cstdio>
#include <cstring>

static Color SRed() { return Color{ 255, 42, 52, 255 }; }
static Color SRedSoft() { return Color{ 255, 198, 198, 255 }; }
static Color SAccent() { return Color{ 255, 72, 62, 255 }; }
static Color SViolet() { return Color{ 122, 124, 136, 255 }; }
static Color SIndigo() { return Color{ 30, 16, 20, 255 }; }
static Color SBg() { return Color{ 7, 7, 9, 255 }; }
static Color SLime() { return Color{ 116, 236, 82, 255 }; }
static Color SGold() { return Color{ 255, 206, 64, 255 }; }
static Color SAlert() { return Color{ 255, 158, 36, 255 }; }
static Color SText() { return Color{ 240, 240, 244, 255 }; }
static Color SMuted() { return Color{ 152, 152, 162, 255 }; }

static float SClamp01(float v)
{
    if (v < 0.0f) return 0.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}

static float SEaseOutCubic(float t)
{
    t = SClamp01(t);
    float inv = 1.0f - t;
    return 1.0f - inv * inv * inv;
}

static float SEaseOutBack(float t)
{
    t = SClamp01(t);
    const float c1 = 1.70158f;
    const float c3 = c1 + 1.0f;
    float u = t - 1.0f;
    return 1.0f + c3 * u * u * u + c1 * u * u;
}

// Centered tall rectangular modal aligned to the logical 1280x720 game viewport below the top header.
static Rectangle ComputeScoutModalRect(Rectangle workspace)
{
    float viewW = (float)Theme::WINDOW_WIDTH;
    float viewH = (float)Theme::WINDOW_HEIGHT;
    if (viewW <= 0.0f) viewW = workspace.x * 2.0f + workspace.width;
    if (viewH <= 0.0f) viewH = workspace.y + workspace.height + 28.0f;

    float topY = 102.0f;
    float bottomMargin = 16.0f;
    float availH = viewH - topY - bottomMargin;
    if (availH < 420.0f) availH = 420.0f;

    float modalW = 500.0f;
    if (modalW > viewW - 40.0f) modalW = viewW - 40.0f;
    float modalH = (availH < 596.0f) ? availH : 596.0f;

    return Rectangle{
        (viewW - modalW) * 0.5f,
        topY + (availH - modalH) * 0.5f,
        modalW,
        modalH
    };
}

static void DrawSTxt(const FontManager* fm, const char* text, int x, int y, int size, Color color)
{
    if (text == 0) return;
    if (fm != 0) fm->drawText(text, x, y, size, color);
    else DrawText(text, x, y, size, color);
}

static int MeasureSTxt(const FontManager* fm, const char* text, int size)
{
    if (text == 0) return 0;
    return (fm != 0) ? fm->measureText(text, size) : MeasureText(text, size);
}

static void DrawSFit(const FontManager* fm, const char* text, int x, int y, int size, int maxW, Color color)
{
    if (text == 0) return;
    if (MeasureSTxt(fm, text, size) <= maxW) { DrawSTxt(fm, text, x, y, size, color); return; }
    char buf[240] = { 0 }, out[250] = { 0 };
    snprintf(buf, sizeof(buf), "%s", text);
    int len = (int)strlen(buf);
    while (len > 0)
    {
        buf[--len] = '\0';
        snprintf(out, sizeof(out), "%s...", buf);
        if (MeasureSTxt(fm, out, size) <= maxW) break;
    }
    DrawSTxt(fm, out, x, y, size, color);
}

static void DrawSFitCentered(const FontManager* fm, const char* text, float centerX, int y, int size, int maxW, Color color)
{
    if (text == 0) return;
    int w = MeasureSTxt(fm, text, size);
    if (w <= maxW)
    {
        DrawSTxt(fm, text, (int)(centerX - w * 0.5f), y, size, color);
        return;
    }
    DrawSFit(fm, text, (int)(centerX - maxW * 0.5f), y, size, maxW, color);
}

static void DrawSWrap(const FontManager* fm, const char* text, int x, int y, int maxW, int size, int stepY, int maxLines, Color color)
{
    if (text == 0 || text[0] == '\0' || maxLines <= 0) return;
    char line[256] = { 0 };
    int idx = 0, lines = 0;
    while (text[idx] != '\0' && lines < maxLines)
    {
        while (text[idx] == ' ' || text[idx] == '\n') idx++;
        if (text[idx] == '\0') break;
        char word[96] = { 0 };
        int wLen = 0;
        while (text[idx] != '\0' && text[idx] != ' ' && text[idx] != '\n')
        {
            if (wLen < 95) word[wLen++] = text[idx];
            idx++;
        }
        char cand[256] = { 0 };
        if (line[0] == '\0') snprintf(cand, sizeof(cand), "%s", word);
        else snprintf(cand, sizeof(cand), "%s %s", line, word);

        if (line[0] != '\0' && MeasureSTxt(fm, cand, size) > maxW)
        {
            DrawSFit(fm, line, x, y + lines * stepY, size, maxW, color);
            lines++;
            snprintf(line, sizeof(line), "%s", word);
        }
        else snprintf(line, sizeof(line), "%s", cand);
    }
    if (line[0] != '\0' && lines < maxLines)
        DrawSFit(fm, line, x, y + lines * stepY, size, maxW, color);
}

static void Draw5PointStar(Vector2 center, float outerR, float innerR, float rotDeg, Color fill, Color outline)
{
    Vector2 pts[10];
    for (int i = 0; i < 10; i++)
    {
        float r = (i % 2 == 0) ? outerR : innerR;
        float ang = (rotDeg - 90.0f + 36.0f * (float)i) * DEG2RAD;
        pts[i] = Vector2{ center.x + cosf(ang) * r, center.y + sinf(ang) * r };
    }

    for (int i = 0; i < 10; i++)
    {
        Vector2 a = pts[i];
        Vector2 b = pts[(i + 1) % 10];
        float cross = (a.x - center.x) * (b.y - center.y) - (a.y - center.y) * (b.x - center.x);
        if (cross > 0.0f) DrawTriangle(center, b, a, fill);
        else DrawTriangle(center, a, b, fill);
    }

    for (int i = 0; i < 10; i++)
    {
        DrawLineEx(pts[i], pts[(i + 1) % 10], 1.8f, outline);
    }
}

static void DrawSHexOutline(Vector2 c, float r, float rotDeg, float thick, Color color)
{
    for (int k = 0; k < 6; k++)
    {
        float a1 = (rotDeg + 60.0f * (float)k) * DEG2RAD;
        float a2 = (rotDeg + 60.0f * (float)(k + 1)) * DEG2RAD;
        DrawLineEx(
            Vector2{ c.x + cosf(a1) * r, c.y + sinf(a1) * r },
            Vector2{ c.x + cosf(a2) * r, c.y + sinf(a2) * r },
            thick,
            color
        );
    }
}

static void DrawSStarGlow(Vector2 center, float radius, Color color)
{
    DrawPoly(center, 24, radius, 0.0f, Theme::withAlpha(color, 0.08f));
    DrawPoly(center, 24, radius * 0.72f, 0.0f, Theme::withAlpha(color, 0.14f));
    DrawPoly(center, 24, radius * 0.45f, 0.0f, Theme::withAlpha(color, 0.20f));
}

static void DrawModalCornerBrackets(Rectangle r, float len, Color color)
{
    float in = 7.0f;
    DrawLineEx(Vector2{ r.x + in, r.y + in }, Vector2{ r.x + in + len, r.y + in }, 1.5f, color);
    DrawLineEx(Vector2{ r.x + in, r.y + in }, Vector2{ r.x + in, r.y + in + len }, 1.5f, color);
    DrawLineEx(Vector2{ r.x + r.width - in, r.y + in }, Vector2{ r.x + r.width - in - len, r.y + in }, 1.5f, color);
    DrawLineEx(Vector2{ r.x + r.width - in, r.y + in }, Vector2{ r.x + r.width - in, r.y + in + len }, 1.5f, color);
    DrawLineEx(Vector2{ r.x + in, r.y + r.height - in }, Vector2{ r.x + in + len, r.y + r.height - in }, 1.5f, color);
    DrawLineEx(Vector2{ r.x + in, r.y + r.height - in }, Vector2{ r.x + in, r.y + r.height - in - len }, 1.5f, color);
    DrawLineEx(Vector2{ r.x + r.width - in, r.y + r.height - in }, Vector2{ r.x + r.width - in - len, r.y + r.height - in }, 1.5f, color);
    DrawLineEx(Vector2{ r.x + r.width - in, r.y + r.height - in }, Vector2{ r.x + r.width - in, r.y + r.height - in - len }, 1.5f, color);
}

ScoutMission::ScoutMission()
{
    ready = false;
    currentObjective = Level12Traversal::OBJ_BFS;
    for (int i = 0; i < Level12Traversal::OBJ_COUNT; i++)
    {
        objectiveConfirmed[i] = false;
        validationReports[i] = "";
    }

    resetQuestionState();
    firstTryCount = 0;
    mistakes = 0;
    missionPassed = false;
    missionFailed = false;
    showingResult = false;
    finishTimeSeconds = 0.0f;
    failDelayTimer = 0.0f;
    inspectedResultItem = -1;
    feedbackBanner = "Select a starting node or press STEP / RUN.";
    feedbackIsError = false;
}

void ScoutMission::resetQuestionState()
{
    questionBuilt = false;
    questionPrompt = "";
    for (int i = 0; i < OPTION_COUNT; i++)
    {
        questionOptions[i] = "";
        optionOrder[i] = i;
        wrongSlot[i] = false;
    }
    questionOkNote = "";
    questionBadNote = "";
    selectedSlot = -1;
    hoveredSlot = -1;
    questionSolved = false;
    hadMistakeOnCurrent = false;
}

void ScoutMission::shuffleOptions()
{
    for (int i = 0; i < OPTION_COUNT; i++)
    {
        optionOrder[i] = i;
    }
    for (int i = OPTION_COUNT - 1; i > 0; i--)
    {
        int j = GetRandomValue(0, i);
        int tmp = optionOrder[i];
        optionOrder[i] = optionOrder[j];
        optionOrder[j] = tmp;
    }
}

int ScoutMission::originalOptionIndex(int slot) const
{
    if (slot < 0) slot = 0;
    if (slot >= OPTION_COUNT) slot = OPTION_COUNT - 1;
    return optionOrder[slot];
}

int ScoutMission::findVertexIndex(int vertexId) const
{
    for (int i = 0; i < cachedGraph.vertexCount; i++)
    {
        if (cachedGraph.vertices[i].id == vertexId)
        {
            return i;
        }
    }
    return -1;
}

std::string ScoutMission::formatVertexName(int vertexId) const
{
    int idx = findVertexIndex(vertexId);
    if (idx >= 0 && !cachedGraph.vertices[idx].label.empty())
    {
        return cachedGraph.vertices[idx].label + " (#" + std::to_string(vertexId) + ")";
    }
    return "Node #" + std::to_string(vertexId);
}

std::string ScoutMission::formatVertexShort(int vertexId) const
{
    int idx = findVertexIndex(vertexId);
    if (idx >= 0 && !cachedGraph.vertices[idx].label.empty())
    {
        return cachedGraph.vertices[idx].label;
    }
    return std::to_string(vertexId);
}

void ScoutMission::ensureQuestionBuilt()
{
    if (questionBuilt || !ready || !engine.isComplete())
    {
        return;
    }

    int startId = engine.getStartVertexId();
    std::string startName = formatVertexShort(startId);

    if (currentObjective == Level12Traversal::OBJ_BFS)
    {
        int tCount = engine.getTraversalCount();
        std::string exactOrder;
        std::string reverseOrder;
        for (int i = 0; i < tCount; i++)
        {
            if (i > 0) exactOrder += " -> ";
            exactOrder += formatVertexShort(engine.getTraversalAt(i));
        }
        for (int i = tCount - 1; i >= 0; i--)
        {
            if (i < tCount - 1) reverseOrder += " -> ";
            reverseOrder += formatVertexShort(engine.getTraversalAt(i));
        }

        int nbBuf[32];
        int nbCount = engine.getSortedNeighbors(startId, nbBuf, 32);
        std::string oneHopOnly = startName;
        for (int i = 0; i < nbCount; i++)
        {
            oneHopOnly += " -> " + formatVertexShort(nbBuf[i]);
        }
        if (oneHopOnly == exactOrder && tCount > 1)
        {
            oneHopOnly = startName + " -> " + formatVertexShort(engine.getTraversalAt(tCount - 1));
        }

        std::string sortedOrder;
        int vCount = engine.getVertexCount();
        for (int i = 0; i < vCount; i++)
        {
            if (i > 0) sortedOrder += " -> ";
            sortedOrder += formatVertexShort(engine.getVertexIdAt(i));
        }
        if (sortedOrder == exactOrder && vCount >= 2)
        {
            sortedOrder = formatVertexShort(engine.getVertexIdAt(vCount - 1)) + " -> " + startName;
        }

        questionPrompt = "BFS from " + startName + ": which order visits nodes layer-by-layer?";
        questionOptions[0] = exactOrder;
        questionOptions[1] = reverseOrder;
        questionOptions[2] = oneHopOnly;
        questionOptions[3] = sortedOrder;
        questionOkNote = "Correct! FIFO Queue explores all 1-hop neighbors before deeper layers.";
        questionBadNote = "Check the green visited nodes on the graph: BFS visits nearest hops first.";
    }
    else if (currentObjective == Level12Traversal::OBJ_DFS)
    {
        int tCount = engine.getTraversalCount();
        std::string dfsOrder;
        std::string revDfsOrder;
        for (int i = 0; i < tCount; i++)
        {
            if (i > 0) dfsOrder += " -> ";
            dfsOrder += formatVertexShort(engine.getTraversalAt(i));
        }
        for (int i = tCount - 1; i >= 0; i--)
        {
            if (i < tCount - 1) revDfsOrder += " -> ";
            revDfsOrder += formatVertexShort(engine.getTraversalAt(i));
        }

        Level12Traversal bfsRef(engine);
        bfsRef.resetObjective(Level12Traversal::OBJ_BFS);
        bfsRef.runToEnd();
        std::string bfsOrder;
        for (int i = 0; i < bfsRef.getTraversalCount(); i++)
        {
            if (i > 0) bfsOrder += " -> ";
            bfsOrder += formatVertexShort(bfsRef.getTraversalAt(i));
        }
        if (bfsOrder == dfsOrder)
        {
            bfsOrder = startName + " (stops at first dead end)";
        }

        questionPrompt = "DFS from " + startName + ": which structure and traversal path match?";
        questionOptions[0] = "LIFO Stack: " + dfsOrder;
        questionOptions[1] = "FIFO Queue: " + bfsOrder;
        questionOptions[2] = "LIFO Stack: " + revDfsOrder;
        questionOptions[3] = "Min-Heap: " + startName + " only";
        questionOkNote = "Correct! DFS uses a LIFO Stack to dive down each branch before backtracking.";
        questionBadNote = "DFS uses a LIFO Stack and follows the deepest unvisited neighbor first.";
    }
    else if (currentObjective == Level12Traversal::OBJ_COMPONENTS)
    {
        int compCount = engine.getComponentCount();
        int vCount = engine.getVertexCount();
        std::string exactPartition = std::to_string(compCount) + " component(s): ";
        for (int c = 1; c <= compCount; c++)
        {
            if (c > 1) exactPartition += " | ";
            exactPartition += "C" + std::to_string(c) + "{";
            int mCount = engine.getComponentMemberCount(c);
            for (int m = 0; m < mCount; m++)
            {
                if (m > 0) exactPartition += ",";
                exactPartition += formatVertexShort(engine.getComponentMemberAt(c, m));
            }
            exactPartition += "}";
        }

        int altCount1 = (compCount == 1) ? 2 : 1;
        int altCount2 = compCount + 1;

        questionPrompt = "How many connected components partition this district network?";
        questionOptions[0] = exactPartition;
        questionOptions[1] = std::to_string(altCount1) + " component(s) (all vertices isolated)";
        questionOptions[2] = std::to_string(altCount2) + " component(s) (each edge is separate)";
        questionOptions[3] = std::to_string(vCount) + " components (0 connected paths)";
        questionOkNote = "Correct! Every maximal mutually reachable subgraph forms one component.";
        questionBadNote = "Count the distinct color groups on the graph after scanning all vertices.";
    }
    else
    {
        if (engine.hasUndirectedCycle())
        {
            std::string cycleStr;
            int len = engine.getCycleLength();
            for (int i = 0; i < len; i++)
            {
                if (i > 0) cycleStr += " -> ";
                cycleStr += formatVertexShort(engine.getCycleVertexAt(i));
            }

            questionPrompt = "What did the DFS back-edge scan find in this undirected graph?";
            questionOptions[0] = "Cycle found: " + cycleStr;
            questionOptions[1] = "Acyclic forest (no back-edges exist)";
            questionOptions[2] = "No cycle (parent edges are ignored)";
            questionOptions[3] = "Disconnected tree (E = V - C holds)";
            questionOkNote = "Correct! Reaching an already-visited non-parent neighbor closes a cycle.";
            questionBadNote = "Inspect the red highlighted cycle edges on the graph.";
        }
        else
        {
            questionPrompt = "What did the DFS back-edge scan conclude about this graph?";
            questionOptions[0] = "Acyclic (no back-edges; E = V - C)";
            questionOptions[1] = "Cycle found via immediate parent edge";
            questionOptions[2] = "Cycle found across every connected node";
            questionOptions[3] = "Inconclusive (undirected graphs need weights)";
            questionOkNote = "Correct! Without a non-parent back-edge, the undirected graph is acyclic.";
            questionBadNote = "Immediate parent edges do not form cycles in an undirected graph.";
        }
    }

    shuffleOptions();
    questionBuilt = true;
}

std::string ScoutMission::buildSequenceText() const
{
    if (currentObjective == Level12Traversal::OBJ_CYCLE)
    {
        if (!engine.isComplete())
        {
            return "Scanning graph edges for back-edges...";
        }
        if (!engine.hasUndirectedCycle())
        {
            return "No cycle found (graph is acyclic).";
        }
        std::string out;
        int len = engine.getCycleLength();
        for (int i = 0; i < len; i++)
        {
            if (i > 0) out += " -> ";
            out += formatVertexShort(engine.getCycleVertexAt(i));
        }
        return out;
    }

    if (currentObjective == Level12Traversal::OBJ_COMPONENTS)
    {
        int compCount = engine.getComponentCount();
        if (compCount <= 0)
        {
            return "No components mapped yet.";
        }
        std::string out;
        for (int c = 1; c <= compCount; c++)
        {
            if (c > 1) out += " | ";
            out += "C" + std::to_string(c) + ": {";
            int mCount = engine.getComponentMemberCount(c);
            for (int m = 0; m < mCount; m++)
            {
                if (m > 0) out += ",";
                out += formatVertexShort(engine.getComponentMemberAt(c, m));
            }
            out += "}";
        }
        return out;
    }

    int count = engine.getTraversalCount();
    if (count <= 0)
    {
        return "None visited yet.";
    }

    std::string out;
    for (int i = 0; i < count; i++)
    {
        if (i > 0) out += " -> ";
        out += formatVertexShort(engine.getTraversalAt(i));
    }
    return out;
}

std::string ScoutMission::buildQueueOrStackText() const
{
    if (currentObjective == Level12Traversal::OBJ_BFS || currentObjective == Level12Traversal::OBJ_COMPONENTS)
    {
        int qCount = engine.getQueueCount();
        if (qCount <= 0) return "Queue (FIFO): [ empty ]";
        std::string out = "Queue (FIFO): [ ";
        for (int i = 0; i < qCount; i++)
        {
            if (i > 0) out += ", ";
            out += formatVertexShort(engine.getQueueAt(i));
        }
        out += " ]";
        return out;
    }

    int sCount = engine.getStackCount();
    if (sCount <= 0) return "Stack (LIFO): [ empty ]";
    std::string out = "Stack (LIFO): [ ";
    for (int i = 0; i < sCount; i++)
    {
        if (i > 0) out += ", ";
        out += formatVertexShort(engine.getStackAt(i));
    }
    out += " ] (top)";
    return out;
}

std::string ScoutMission::buildSecondaryDetailText() const
{
    if (currentObjective == Level12Traversal::OBJ_BFS)
    {
        int nbCount = engine.getDiscoveredNeighborCount();
        if (nbCount > 0)
        {
            std::string out = "Enqueued neighbors: ";
            for (int i = 0; i < nbCount; i++)
            {
                if (i > 0) out += ", ";
                out += formatVertexShort(engine.getDiscoveredNeighborAt(i));
            }
            return out;
        }
        return "Visited: " + std::to_string(engine.getTraversalCount()) + " / " + std::to_string(engine.getVertexCount()) + " nodes";
    }

    if (currentObjective == Level12Traversal::OBJ_DFS)
    {
        if (engine.getBacktrackFromId() >= 0)
        {
            if (engine.getBacktrackToId() >= 0)
            {
                return "Backtrack: " + formatVertexShort(engine.getBacktrackFromId()) + " -> " + formatVertexShort(engine.getBacktrackToId());
            }
            return "Popped root " + formatVertexShort(engine.getBacktrackFromId()) + " (stack empty)";
        }
        return "Visited: " + std::to_string(engine.getTraversalCount()) + " / " + std::to_string(engine.getVertexCount()) + " nodes";
    }

    if (currentObjective == Level12Traversal::OBJ_COMPONENTS)
    {
        return "Components found: " + std::to_string(engine.getComponentCount()) +
            " | Active C" + std::to_string(engine.getCurrentComponent());
    }

    int ef = engine.getExaminedFromId();
    int et = engine.getExaminedToId();
    if (ef >= 0 && et >= 0)
    {
        std::string edgeStr = "Examined edge (" + formatVertexShort(ef) + " - " + formatVertexShort(et) + ")";
        if (engine.wasParentEdgeIgnored())
        {
            edgeStr += " [parent ignored]";
        }
        else if (engine.hasUndirectedCycle())
        {
            edgeStr += " [BACK-EDGE!]";
        }
        return edgeStr;
    }
    return "Step through edges to test for cycles.";
}

Rectangle ScoutMission::startPrevRect(Rectangle rightPanel) const
{
    return Rectangle{ rightPanel.x + 14.0f, rightPanel.y + 148.0f, 34.0f, 28.0f };
}

Rectangle ScoutMission::startNextRect(Rectangle rightPanel) const
{
    return Rectangle{ rightPanel.x + rightPanel.width - 48.0f, rightPanel.y + 148.0f, 34.0f, 28.0f };
}

Rectangle ScoutMission::optionRect(Rectangle rightPanel, int slot) const
{
    return Rectangle{
        rightPanel.x + 14.0f,
        rightPanel.y + 142.0f + (float)slot * 42.0f,
        rightPanel.width - 28.0f,
        38.0f
    };
}

Rectangle ScoutMission::confirmObjectiveRect(Rectangle rightPanel) const
{
    return Rectangle{ rightPanel.x + 14.0f, rightPanel.y + 388.0f, rightPanel.width - 28.0f, 36.0f };
}

Rectangle ScoutMission::resultStarRect(Rectangle workspace, int starIndex) const
{
    Rectangle modal = ComputeScoutModalRect(workspace);
    float sy = modal.height / 596.0f;
    float cx = modal.x + modal.width * 0.5f;
    float starY = modal.y + 94.0f * sy;
    float spacing = 112.0f;
    float sx = cx + (float)(starIndex - 1) * spacing;
    float hitR = ((starIndex == 1) ? 38.0f : 32.0f) * sy;
    return Rectangle{ sx - hitR, starY - hitR, hitR * 2.0f, hitR * 2.0f };
}

Rectangle ScoutMission::resultObjectiveRect(Rectangle workspace, int objIndex) const
{
    Rectangle modal = ComputeScoutModalRect(workspace);
    float sy = modal.height / 596.0f;
    float padX = 24.0f;
    float rowW = modal.width - padX * 2.0f;
    float rowH = 30.0f * sy;
    float gap = 6.0f * sy;
    float listTop = modal.y + 190.0f * sy;
    return Rectangle{ modal.x + padX, listTop + (float)objIndex * (rowH + gap), rowW, rowH };
}

Rectangle ScoutMission::resultStatRect(Rectangle workspace, int statIndex) const
{
    Rectangle modal = ComputeScoutModalRect(workspace);
    float sy = modal.height / 596.0f;
    float padX = 24.0f;
    float innerW = modal.width - padX * 2.0f;
    float gap = 8.0f;
    float cardW = (innerW - gap * 3.0f) / 4.0f;
    float cardH = 54.0f * sy;
    float gridTop = modal.y + 394.0f * sy;
    return Rectangle{ modal.x + padX + (float)statIndex * (cardW + gap), gridTop, cardW, cardH };
}

Rectangle ScoutMission::resultActionRect(Rectangle workspace, int index) const
{
    Rectangle modal = ComputeScoutModalRect(workspace);
    float sy = modal.height / 596.0f;
    float padX = 24.0f;
    float innerW = modal.width - padX * 2.0f;
    float row1Y = modal.y + 462.0f * sy;
    float row2Y = modal.y + 516.0f * sy;
    float btnH1 = 44.0f * sy;
    float btnH2 = 42.0f * sy;

    if (missionPassed)
    {
        if (index == 0)
            return Rectangle{ modal.x + padX, row1Y, innerW, btnH1 };
        float gap = 12.0f;
        float halfW = (innerW - gap) * 0.5f;
        if (index == 1)
            return Rectangle{ modal.x + padX, row2Y, halfW, btnH2 };
        return Rectangle{ modal.x + padX + halfW + gap, row2Y, halfW, btnH2 };
    }
    else
    {
        if (index == 1)
            return Rectangle{ modal.x + padX, row1Y, innerW, btnH1 };
        if (index == 2)
            return Rectangle{ modal.x + padX, row2Y, innerW, btnH2 };
        return Rectangle{ 0, 0, 0, 0 };
    }
}

void ScoutMission::registerMistake(const std::string& reason, float elapsed)
{
    mistakes++;
    feedbackIsError = true;
    feedbackBanner = reason;

    if (mistakes >= MAX_MISTAKES)
    {
        mistakes = MAX_MISTAKES;
        missionFailed = true;
        showingResult = false;
        failDelayTimer = 0.70f;
        finishTimeSeconds = elapsed;
    }
}

void ScoutMission::cycleStartVertex(int delta)
{
    if (!ready) return;
    int vCount = engine.getVertexCount();
    if (vCount <= 0) return;

    int currId = engine.getStartVertexId();
    int sortedPos = 0;
    for (int i = 0; i < vCount; i++)
    {
        if (engine.getVertexIdAt(i) == currId)
        {
            sortedPos = i;
            break;
        }
    }

    int nextPos = (sortedPos + delta) % vCount;
    if (nextPos < 0) nextPos += vCount;
    int nextId = engine.getVertexIdAt(nextPos);
    selectVertex(nextId);
}

bool ScoutMission::load(const LevelGraphData& graph, int startVertexId)
{
    ready = false;
    cachedGraph = graph;
    currentObjective = Level12Traversal::OBJ_BFS;
    for (int i = 0; i < Level12Traversal::OBJ_COUNT; i++)
    {
        objectiveConfirmed[i] = false;
        validationReports[i] = "";
    }

    resetQuestionState();
    firstTryCount = 0;
    mistakes = 0;
    missionPassed = false;
    missionFailed = false;
    showingResult = false;
    finishTimeSeconds = 0.0f;
    failDelayTimer = 0.0f;
    inspectedResultItem = -1;
    feedbackIsError = false;

    if (!engine.configure(graph, startVertexId))
    {
        feedbackIsError = true;
        feedbackBanner = engine.getStatusMessage();
        return false;
    }

    engine.resetObjective(Level12Traversal::OBJ_BFS);
    feedbackBanner = engine.getStatusMessage();
    ready = true;
    return true;
}

void ScoutMission::step()
{
    if (!ready || missionPassed || missionFailed) return;
    if (engine.isComplete())
    {
        ensureQuestionBuilt();
        feedbackIsError = false;
        feedbackBanner = "Stage complete! Select answer 1 to 4 to verify.";
        return;
    }

    if (engine.step())
    {
        feedbackIsError = false;
        feedbackBanner = engine.getStatusMessage();
        if (engine.isComplete())
        {
            ensureQuestionBuilt();
        }
    }
}

void ScoutMission::runAll()
{
    if (!ready || missionPassed || missionFailed) return;
    engine.runToEnd();
    ensureQuestionBuilt();
    feedbackIsError = false;
    feedbackBanner = engine.getStatusMessage();
}

bool ScoutMission::selectVertex(int vertexId)
{
    if (!ready || missionPassed || missionFailed) return false;
    if (currentObjective != Level12Traversal::OBJ_BFS && currentObjective != Level12Traversal::OBJ_DFS)
    {
        feedbackIsError = false;
        feedbackBanner = "Start vertex applies to BFS and DFS stages.";
        return false;
    }

    if (engine.selectStartVertex(vertexId))
    {
        resetQuestionState();
        feedbackIsError = false;
        feedbackBanner = "Start node set to " + formatVertexName(vertexId) + ". Press STEP or RUN.";
        return true;
    }
    return false;
}

bool ScoutMission::confirmCurrentObjective(float elapsed)
{
    if (!ready || missionPassed || missionFailed) return false;

    if (!engine.isComplete())
    {
        registerMistake("Incomplete execution! Press STEP or RUN until stage finishes first.", elapsed);
        return false;
    }

    ensureQuestionBuilt();

    if (!questionSolved)
    {
        registerMistake("Answer the verification question (options 1 to 4) before advancing!", elapsed);
        return false;
    }

    std::string report;
    if (!Level12Validator::validateObjective(engine, currentObjective, report))
    {
        registerMistake(report, elapsed);
        return false;
    }

    objectiveConfirmed[currentObjective] = true;
    validationReports[currentObjective] = report;
    feedbackIsError = false;

    if (currentObjective + 1 < Level12Traversal::OBJ_COUNT)
    {
        currentObjective++;
        engine.resetObjective(currentObjective);
        resetQuestionState();
        feedbackBanner = "Verified! Next: " + engine.getStatusMessage();
    }
    else
    {
        missionPassed = true;
        showingResult = true;
        finishTimeSeconds = elapsed;
        inspectedResultItem = -1;
        feedbackBanner = "All 4 objectives and verification questions solved!";
    }
    return true;
}

int ScoutMission::update(Rectangle graphArea, Rectangle rightPanel, Vector2 mouse, bool clicked, float elapsed)
{
    if (missionFailed && !showingResult && failDelayTimer > 0.0f)
    {
        failDelayTimer -= GetFrameTime();
        if (failDelayTimer <= 0.0f)
        {
            failDelayTimer = 0.0f;
            showingResult = true;
            inspectedResultItem = -1;
        }
        return 0;
    }

    if (showingResult && (missionPassed || missionFailed))
    {
        Rectangle workspace = Rectangle{
            graphArea.x,
            graphArea.y,
            (rightPanel.x + rightPanel.width) - graphArea.x,
            graphArea.height
        };

        if (IsKeyPressed(KEY_R)) return 1;
        if (IsKeyPressed(KEY_ENTER) && missionPassed) return 2;
        if (IsKeyPressed(KEY_ESCAPE)) return 3;

        if (clicked)
        {
            if (missionPassed && CheckCollisionPointRec(mouse, resultActionRect(workspace, 0))) return 2;
            if (CheckCollisionPointRec(mouse, resultActionRect(workspace, 1))) return 1;
            if (CheckCollisionPointRec(mouse, resultActionRect(workspace, 2))) return 3;

            // Interactive inspection clicks on Stars (0..2), Objectives (3..6), and Stats (7..10)
            for (int s = 0; s < 3; s++)
            {
                if (CheckCollisionPointRec(mouse, resultStarRect(workspace, s)))
                {
                    inspectedResultItem = (inspectedResultItem == s) ? -1 : s;
                    return 0;
                }
            }
            for (int o = 0; o < Level12Traversal::OBJ_COUNT; o++)
            {
                if (CheckCollisionPointRec(mouse, resultObjectiveRect(workspace, o)))
                {
                    inspectedResultItem = (inspectedResultItem == 3 + o) ? -1 : (3 + o);
                    return 0;
                }
            }
            for (int st = 0; st < 4; st++)
            {
                if (CheckCollisionPointRec(mouse, resultStatRect(workspace, st)))
                {
                    inspectedResultItem = (inspectedResultItem == 7 + st) ? -1 : (7 + st);
                    return 0;
                }
            }
        }
        return 0;
    }

    hoveredSlot = -1;
    if (!ready || missionPassed || missionFailed) return 0;

    if (engine.isComplete())
    {
        ensureQuestionBuilt();

        for (int i = 0; i < OPTION_COUNT; i++)
        {
            if (CheckCollisionPointRec(mouse, optionRect(rightPanel, i)))
            {
                hoveredSlot = i;
            }
        }

        if (!questionSolved)
        {
            int choiceSlot = -1;
            if (IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_KP_1)) choiceSlot = 0;
            else if (IsKeyPressed(KEY_TWO) || IsKeyPressed(KEY_KP_2)) choiceSlot = 1;
            else if (IsKeyPressed(KEY_THREE) || IsKeyPressed(KEY_KP_3)) choiceSlot = 2;
            else if (IsKeyPressed(KEY_FOUR) || IsKeyPressed(KEY_KP_4)) choiceSlot = 3;
            else if (clicked && hoveredSlot >= 0) choiceSlot = hoveredSlot;

            if (choiceSlot >= 0)
            {
                selectedSlot = choiceSlot;
                int origOpt = originalOptionIndex(choiceSlot);
                if (origOpt == 0)
                {
                    questionSolved = true;
                    feedbackIsError = false;
                    feedbackBanner = questionOkNote;
                    if (!hadMistakeOnCurrent) firstTryCount++;
                }
                else if (!wrongSlot[choiceSlot])
                {
                    wrongSlot[choiceSlot] = true;
                    hadMistakeOnCurrent = true;
                    registerMistake(questionBadNote, elapsed);
                }
                return 0;
            }
        }
        else if ((clicked && CheckCollisionPointRec(mouse, confirmObjectiveRect(rightPanel))) || IsKeyPressed(KEY_ENTER))
        {
            confirmCurrentObjective(elapsed);
            return 0;
        }
        return 0;
    }

    if (currentObjective == Level12Traversal::OBJ_BFS || currentObjective == Level12Traversal::OBJ_DFS)
    {
        if (clicked && CheckCollisionPointRec(mouse, startPrevRect(rightPanel)))
        {
            cycleStartVertex(-1);
            return 0;
        }
        if (clicked && CheckCollisionPointRec(mouse, startNextRect(rightPanel)))
        {
            cycleStartVertex(1);
            return 0;
        }
    }

    if (clicked && CheckCollisionPointRec(mouse, confirmObjectiveRect(rightPanel)))
    {
        confirmCurrentObjective(elapsed);
        return 0;
    }

    return 0;
}

bool ScoutMission::isReady() const { return ready; }
int ScoutMission::getCurrentObjective() const { return currentObjective; }
bool ScoutMission::isObjectiveComplete() const { return ready && engine.isComplete(); }
bool ScoutMission::isQuestionActive() const { return ready && engine.isComplete() && !missionPassed && !missionFailed; }
bool ScoutMission::isAllObjectivesDone() const { return missionPassed; }

bool ScoutMission::isVisited(int vertexId) const
{
    return ready && engine.isVisited(vertexId);
}

bool ScoutMission::isDiscovered(int vertexId) const
{
    return ready && engine.isDiscovered(vertexId);
}

int ScoutMission::getCurrentVertexId() const
{
    return ready ? engine.getCurrentVertexId() : -1;
}

int ScoutMission::getStartVertexId() const
{
    return ready ? engine.getStartVertexId() : -1;
}

int ScoutMission::getComponentOfVertex(int vertexId) const
{
    if (!ready || currentObjective != Level12Traversal::OBJ_COMPONENTS) return 0;
    return engine.getComponentOfVertex(vertexId);
}

bool ScoutMission::isCycleVertex(int vertexId) const
{
    if (!ready || currentObjective != Level12Traversal::OBJ_CYCLE || !engine.hasUndirectedCycle())
    {
        return false;
    }
    int len = engine.getCycleLength();
    for (int i = 0; i < len; i++)
    {
        if (engine.getCycleVertexAt(i) == vertexId)
        {
            return true;
        }
    }
    return false;
}

bool ScoutMission::isExaminedEdge(int fromId, int toId) const
{
    if (!ready) return false;
    int ef = engine.getExaminedFromId();
    int et = engine.getExaminedToId();
    if (ef < 0 || et < 0) return false;
    return (ef == fromId && et == toId) || (ef == toId && et == fromId);
}

bool ScoutMission::isCycleEdge(int fromId, int toId) const
{
    if (!ready || currentObjective != Level12Traversal::OBJ_CYCLE || !engine.hasUndirectedCycle())
    {
        return false;
    }
    int len = engine.getCycleLength();
    for (int i = 0; i < len - 1; i++)
    {
        int a = engine.getCycleVertexAt(i);
        int b = engine.getCycleVertexAt(i + 1);
        if ((a == fromId && b == toId) || (a == toId && b == fromId))
        {
            return true;
        }
    }
    return false;
}

bool ScoutMission::isResultScreenActive() const
{
    return showingResult && (missionPassed || missionFailed);
}

bool ScoutMission::isCompleted() const
{
    return missionPassed && getStars() > 0;
}

int ScoutMission::getMistakes() const
{
    return mistakes;
}

int ScoutMission::getStars() const
{
    if (mistakes == 0) return 3;
    if (mistakes == 1) return 2;
    if (mistakes == 2) return 1;
    return 0;
}

int ScoutMission::getAccuracyPercent() const
{
    int attempts = Level12Traversal::OBJ_COUNT + mistakes;
    if (attempts <= 0) return 100;
    return (Level12Traversal::OBJ_COUNT * 100) / attempts;
}

const char* ScoutMission::getTimelineLabel(int stageIndex) const
{
    static const char* labels[5] = {
        "1. BFS",
        "2. DFS",
        "3. COMPONENTS",
        "4. CYCLE CHECK",
        "5. VERIFIED"
    };
    if (stageIndex < 0) stageIndex = 0;
    if (stageIndex > 4) stageIndex = 4;
    return labels[stageIndex];
}

void ScoutMission::drawGraphHint(const FontManager* fm, Rectangle area) const
{
    Rectangle box = Rectangle{ area.x + 26.0f, area.y + area.height - 62.0f, area.width - 52.0f, 44.0f };
    MissionUi::hexFill(box, 8.0f, Theme::withAlpha(SIndigo(), 0.92f));
    MissionUi::hexOutline(box, 8.0f, 1.0f, Theme::withAlpha(SRed(), 0.65f));

    if (engine.isComplete())
    {
        DrawSFit(fm, "STAGE EXECUTED: Inspect the highlighted network on the left and answer the question (1-4) on the right.",
            (int)box.x + 14, (int)box.y + 6, 13, (int)box.width - 28, SLime());
        DrawSFit(fm, "Solve the verification question to unlock the next objective, or press RESTART (R) to reset.",
            (int)box.x + 14, (int)box.y + 23, 12, (int)box.width - 28, SMuted());
        return;
    }

    if (currentObjective == Level12Traversal::OBJ_BFS)
    {
        DrawSFit(fm, "STAGE 1/4 — BFS: Click any node to set start vertex, then STEP or RUN to explore layer by layer.",
            (int)box.x + 14, (int)box.y + 6, 13, (int)box.width - 28, SRedSoft());
        DrawSFit(fm, "Green = Visited | Amber = Discovered in Queue | Answer the BFS question once traversal completes.",
            (int)box.x + 14, (int)box.y + 23, 12, (int)box.width - 28, SMuted());
    }
    else if (currentObjective == Level12Traversal::OBJ_DFS)
    {
        DrawSFit(fm, "STAGE 2/4 — DFS: Click any node to set start vertex, then STEP or RUN to dive deep and backtrack.",
            (int)box.x + 14, (int)box.y + 6, 13, (int)box.width - 28, SRedSoft());
        DrawSFit(fm, "Watch stack pushes and backtracking, then answer the DFS verification question.",
            (int)box.x + 14, (int)box.y + 23, 12, (int)box.width - 28, SMuted());
    }
    else if (currentObjective == Level12Traversal::OBJ_COMPONENTS)
    {
        DrawSFit(fm, "STAGE 3/4 — CONNECTED COMPONENTS: Step or Run to partition all vertices into connected subgraphs.",
            (int)box.x + 14, (int)box.y + 6, 13, (int)box.width - 28, SRedSoft());
        DrawSFit(fm, "Each discovered component receives a distinct color group before answering the partition check.",
            (int)box.x + 14, (int)box.y + 23, 12, (int)box.width - 28, SMuted());
    }
    else
    {
        DrawSFit(fm, "STAGE 4/4 — CYCLE DETECTION: Step or Run DFS back-edge scan to detect undirected cycles.",
            (int)box.x + 14, (int)box.y + 6, 13, (int)box.width - 28, SRedSoft());
        DrawSFit(fm, "Parent edges are ignored; any back-edge to a visited ancestor closes a cycle in red.",
            (int)box.x + 14, (int)box.y + 23, 12, (int)box.width - 28, SMuted());
    }
}

void ScoutMission::drawRightPanelInfo(const FontManager* fm, const LevelData* data, Rectangle rightPanel) const
{
    (void)data;
    Vector2 mouse = GetMousePosition();

    // 1. Objective Progress Pills (4 stages)
    float pillGap = 6.0f;
    float pillW = (rightPanel.width - 28.0f - pillGap * 3.0f) / 4.0f;
    const char* shortNames[4] = { "BFS", "DFS", "COMP", "CYCLE" };
    for (int i = 0; i < Level12Traversal::OBJ_COUNT; i++)
    {
        Rectangle pill = Rectangle{ rightPanel.x + 14.0f + (float)i * (pillW + pillGap), rightPanel.y + 52.0f, pillW, 22.0f };
        bool isCurr = (i == currentObjective && !missionPassed);
        bool isDone = objectiveConfirmed[i];

        Color fill = isDone ? Theme::withAlpha(SLime(), 0.24f)
            : (isCurr ? Theme::withAlpha(SRed(), 0.28f) : Theme::withAlpha(SViolet(), 0.16f));
        Color line = isDone ? SLime() : (isCurr ? SRedSoft() : Theme::withAlpha(SViolet(), 0.55f));

        MissionUi::hexFill(pill, 4.0f, fill);
        MissionUi::hexOutline(pill, 4.0f, isCurr ? 1.8f : 1.0f, line);
        DrawSFitCentered(fm, shortNames[i], pill.x + pill.width * 0.5f, (int)pill.y + 5, 11, (int)pill.width - 6,
            isDone ? SLime() : (isCurr ? WHITE : SMuted()));
    }

    // 2. When stage execution has finished -> render the interactive 4-option verification question
    if (engine.isComplete() && questionBuilt)
    {
        Rectangle qBox = Rectangle{ rightPanel.x + 14.0f, rightPanel.y + 80.0f, rightPanel.width - 28.0f, 56.0f };
        MissionUi::hexFill(qBox, 6.0f, Theme::withAlpha(SIndigo(), 0.94f));
        MissionUi::hexOutline(qBox, 6.0f, 1.5f, SRed());

        const char* qHeader = TextFormat("QUESTION %d OF 4  //  VERIFY RESULT", currentObjective + 1);
        DrawSFit(fm, qHeader, (int)qBox.x + 10, (int)qBox.y + 5, 10, (int)qBox.width - 20, SRedSoft());
        DrawSWrap(fm, questionPrompt.c_str(), (int)qBox.x + 10, (int)qBox.y + 19, (int)qBox.width - 20, 12, 15, 2, WHITE);

        for (int slot = 0; slot < OPTION_COUNT; slot++)
        {
            Rectangle opt = optionRect(rightPanel, slot);
            int origOpt = originalOptionIndex(slot);
            bool hover = (!questionSolved && !missionFailed && hoveredSlot == slot);
            bool ok = questionSolved && (origOpt == 0);
            bool bad = wrongSlot[slot];

            Color fill = Theme::withAlpha(SViolet(), hover ? 0.42f : 0.22f);
            Color border = hover ? SRedSoft() : Theme::withAlpha(SRed(), 0.55f);
            const char* statusTag = "";
            Color statusCol = SMuted();

            if (ok) { fill = Theme::withAlpha(SLime(), 0.24f); border = SLime(); statusTag = "OK"; statusCol = SLime(); }
            else if (bad) { fill = Theme::withAlpha(SAccent(), 0.24f); border = SAccent(); statusTag = "NO"; statusCol = SAccent(); }

            MissionUi::hexFill(opt, 6.0f, fill);
            MissionUi::hexOutline(opt, 6.0f, (hover || ok || bad) ? 2.0f : 1.0f, border);

            DrawSTxt(fm, TextFormat("%d.", slot + 1), (int)opt.x + 8, (int)opt.y + 6, 12, SRedSoft());
            int rightReserve = (statusTag[0] != '\0') ? 54 : 30;
            DrawSWrap(fm, questionOptions[origOpt].c_str(), (int)opt.x + 24, (int)opt.y + 5,
                (int)opt.width - rightReserve, 11, 14, 2, WHITE);

            if (statusTag[0] != '\0')
            {
                DrawSTxt(fm, statusTag, (int)(opt.x + opt.width - MeasureSTxt(fm, statusTag, 11) - 8.0f),
                    (int)opt.y + 13, 11, statusCol);
            }
        }

        Rectangle fbBox = Rectangle{ rightPanel.x + 14.0f, rightPanel.y + 312.0f, rightPanel.width - 28.0f, 70.0f };
        Color fbBorder = questionSolved ? SLime() : (feedbackIsError ? SAlert() : Theme::withAlpha(SRed(), 0.65f));
        MissionUi::hexFill(fbBox, 6.0f, Theme::withAlpha(SIndigo(), 0.94f));
        MissionUi::hexOutline(fbBox, 6.0f, 1.4f, fbBorder);

        if (selectedSlot < 0 && !questionSolved)
        {
            DrawSTxt(fm, "ANSWER REQUIRED", (int)fbBox.x + 10, (int)fbBox.y + 6, 11, SRed());
            DrawSWrap(fm, "Inspect the highlighted graph on the left and select option 1 to 4 above.",
                (int)fbBox.x + 10, (int)fbBox.y + 21, (int)fbBox.width - 20, 11, 14, 3, SMuted());
        }
        else
        {
            DrawSTxt(fm, questionSolved ? "VERIFIED" : "TRY AGAIN", (int)fbBox.x + 10, (int)fbBox.y + 6, 11,
                questionSolved ? SLime() : SAlert());
            DrawSWrap(fm, questionSolved ? questionOkNote.c_str() : questionBadNote.c_str(),
                (int)fbBox.x + 10, (int)fbBox.y + 21, (int)fbBox.width - 20, 11, 14, 3, SText());
        }

        Rectangle verifyBtn = confirmObjectiveRect(rightPanel);
        bool canAdvance = questionSolved && !missionPassed && !missionFailed;
        bool verifyHover = canAdvance && CheckCollisionPointRec(mouse, verifyBtn);

        Color vFill = canAdvance
            ? Theme::mix(SIndigo(), SLime(), verifyHover ? 0.42f : 0.25f)
            : Theme::mix(SIndigo(), SViolet(), 0.16f);
        Color vLine = canAdvance ? (verifyHover ? WHITE : SLime()) : Theme::withAlpha(SViolet(), 0.45f);

        MissionUi::hexFill(verifyBtn, 6.0f, vFill);
        MissionUi::hexOutline(verifyBtn, 6.0f, canAdvance ? 2.0f : 1.0f, vLine);

        const char* verifyLbl = canAdvance
            ? ((currentObjective + 1 < Level12Traversal::OBJ_COUNT) ? "NEXT OBJECTIVE (ENTER)" : "COMPLETE MISSION (ENTER)")
            : "SOLVE QUESTION TO CONTINUE";
        DrawSFitCentered(fm, verifyLbl, verifyBtn.x + verifyBtn.width * 0.5f, (int)verifyBtn.y + 11, 12,
            (int)verifyBtn.width - 14, canAdvance ? WHITE : SMuted());
        return;
    }

    // 3. Traversal / Scan in progress -> show live algorithm telemetry & start vertex selector
    const char* objTitles[4] = {
        "OBJECTIVE 1/4: BREADTH-FIRST SEARCH",
        "OBJECTIVE 2/4: DEPTH-FIRST SEARCH",
        "OBJECTIVE 3/4: CONNECTED COMPONENTS",
        "OBJECTIVE 4/4: UNDIRECTED CYCLE CHECK"
    };
    const char* objPrompts[4] = {
        "Traverse level-by-level from start node using a FIFO Queue.",
        "Explore deepest branch first from start node using a LIFO Stack.",
        "Scan every vertex to partition disconnected network clusters.",
        "Detect any closed cycle via DFS back-edge inspection."
    };

    Rectangle objBox = Rectangle{ rightPanel.x + 14.0f, rightPanel.y + 80.0f, rightPanel.width - 28.0f, 62.0f };
    MissionUi::hexFill(objBox, 6.0f, Theme::withAlpha(SIndigo(), 0.94f));
    MissionUi::hexOutline(objBox, 6.0f, 1.2f, Theme::withAlpha(SRed(), 0.70f));
    DrawSFit(fm, objTitles[currentObjective], (int)objBox.x + 10, (int)objBox.y + 6, 12, (int)objBox.width - 20, SRedSoft());
    DrawSWrap(fm, objPrompts[currentObjective], (int)objBox.x + 10, (int)objBox.y + 23, (int)objBox.width - 20, 12, 15, 2, WHITE);

    if (currentObjective == Level12Traversal::OBJ_BFS || currentObjective == Level12Traversal::OBJ_DFS)
    {
        Rectangle prevBtn = startPrevRect(rightPanel);
        Rectangle nextBtn = startNextRect(rightPanel);
        bool prevHov = CheckCollisionPointRec(mouse, prevBtn);
        bool nextHov = CheckCollisionPointRec(mouse, nextBtn);

        MissionUi::hexFill(prevBtn, 4.0f, Theme::withAlpha(SViolet(), prevHov ? 0.45f : 0.25f));
        MissionUi::hexOutline(prevBtn, 4.0f, 1.2f, prevHov ? WHITE : SRed());
        DrawSFitCentered(fm, "<", prevBtn.x + prevBtn.width * 0.5f, (int)prevBtn.y + 6, 14, 24, WHITE);

        MissionUi::hexFill(nextBtn, 4.0f, Theme::withAlpha(SViolet(), nextHov ? 0.45f : 0.25f));
        MissionUi::hexOutline(nextBtn, 4.0f, 1.2f, nextHov ? WHITE : SRed());
        DrawSFitCentered(fm, ">", nextBtn.x + nextBtn.width * 0.5f, (int)nextBtn.y + 6, 14, 24, WHITE);

        Rectangle midBox = Rectangle{ prevBtn.x + prevBtn.width + 6.0f, prevBtn.y,
            (nextBtn.x - 6.0f) - (prevBtn.x + prevBtn.width + 6.0f), prevBtn.height };
        MissionUi::hexFill(midBox, 4.0f, Theme::withAlpha(SBg(), 0.85f));
        MissionUi::hexOutline(midBox, 4.0f, 1.0f, Theme::withAlpha(SRed(), 0.50f));

        std::string startLbl = "START: " + formatVertexName(engine.getStartVertexId());
        DrawSFitCentered(fm, startLbl.c_str(), midBox.x + midBox.width * 0.5f, (int)midBox.y + 7, 12, (int)midBox.width - 10, SLime());
    }
    else
    {
        Rectangle modeBox = Rectangle{ rightPanel.x + 14.0f, rightPanel.y + 148.0f, rightPanel.width - 28.0f, 28.0f };
        MissionUi::hexFill(modeBox, 4.0f, Theme::withAlpha(SBg(), 0.85f));
        MissionUi::hexOutline(modeBox, 4.0f, 1.0f, Theme::withAlpha(SRed(), 0.50f));
        const char* scanMode = (currentObjective == Level12Traversal::OBJ_COMPONENTS)
            ? "FULL-GRAPH COMPONENT PARTITION SCAN"
            : "FULL-GRAPH BACK-EDGE CYCLE SCAN";
        DrawSFitCentered(fm, scanMode, modeBox.x + modeBox.width * 0.5f, (int)modeBox.y + 7, 11, (int)modeBox.width - 12, SRedSoft());
    }

    Rectangle stateBox = Rectangle{ rightPanel.x + 14.0f, rightPanel.y + 182.0f, rightPanel.width - 28.0f, 140.0f };
    MissionUi::hexFill(stateBox, 6.0f, Theme::withAlpha(SBg(), 0.88f));
    MissionUi::hexOutline(stateBox, 6.0f, 1.2f, Theme::withAlpha(SViolet(), 0.70f));

    std::string seqStr = buildSequenceText();
    std::string structStr = buildQueueOrStackText();
    std::string detailStr = buildSecondaryDetailText();

    const char* seqTitle = (currentObjective == Level12Traversal::OBJ_COMPONENTS) ? "COMPONENT GROUPS:"
        : ((currentObjective == Level12Traversal::OBJ_CYCLE) ? "CYCLE PATH RESULT:" : "VISITED ORDER:");

    DrawSTxt(fm, seqTitle, (int)stateBox.x + 10, (int)stateBox.y + 7, 11, SRed());
    DrawSWrap(fm, seqStr.c_str(), (int)stateBox.x + 10, (int)stateBox.y + 22, (int)stateBox.width - 20, 12, 15, 2, WHITE);

    DrawLine((int)stateBox.x + 8, (int)stateBox.y + 58, (int)(stateBox.x + stateBox.width - 8), (int)stateBox.y + 58,
        Theme::withAlpha(SViolet(), 0.45f));

    DrawSWrap(fm, structStr.c_str(), (int)stateBox.x + 10, (int)stateBox.y + 64, (int)stateBox.width - 20, 12, 15, 2, SRedSoft());
    DrawSFit(fm, detailStr.c_str(), (int)stateBox.x + 10, (int)stateBox.y + 102, 11, (int)stateBox.width - 20, SLime());
    DrawSFit(fm, TextFormat("STEPS: %d   |   STATUS: EXECUTING", engine.getStepCount()),
        (int)stateBox.x + 10, (int)stateBox.y + 119, 11, (int)stateBox.width - 20, SMuted());

    Rectangle fbBox = Rectangle{ rightPanel.x + 14.0f, rightPanel.y + 328.0f, rightPanel.width - 28.0f, 54.0f };
    Color fbBorder = feedbackIsError ? SAccent() : Theme::withAlpha(SRed(), 0.60f);
    MissionUi::hexFill(fbBox, 6.0f, Theme::withAlpha(SIndigo(), 0.94f));
    MissionUi::hexOutline(fbBox, 6.0f, 1.3f, fbBorder);
    DrawSWrap(fm, feedbackBanner.c_str(), (int)fbBox.x + 10, (int)fbBox.y + 7, (int)fbBox.width - 20, 12, 14, 3,
        feedbackIsError ? SRedSoft() : SText());

    Rectangle verifyBtn = confirmObjectiveRect(rightPanel);
    MissionUi::hexFill(verifyBtn, 6.0f, Theme::mix(SIndigo(), SViolet(), 0.16f));
    MissionUi::hexOutline(verifyBtn, 6.0f, 1.0f, Theme::withAlpha(SViolet(), 0.45f));
    DrawSFitCentered(fm, "RUN OR STEP TO UNLOCK QUESTION", verifyBtn.x + verifyBtn.width * 0.5f, (int)verifyBtn.y + 11, 11,
        (int)verifyBtn.width - 14, SMuted());
}

void ScoutMission::drawResultScreen(const FontManager* fm, Rectangle graphArea, Rectangle rightPanel, float elapsed) const
{
    Rectangle workspace = Rectangle{
        graphArea.x,
        graphArea.y,
        (rightPanel.x + rightPanel.width) - graphArea.x,
        graphArea.height
    };

    float animT = elapsed - finishTimeSeconds;
    if (animT < 0.0f) animT = 0.0f;
    float enterT = SEaseOutCubic(animT / 0.30f);
    float countT = SEaseOutCubic(animT / 0.55f);

    Rectangle targetModal = ComputeScoutModalRect(workspace);
    float scale = 0.92f + 0.08f * enterT;
    float slideY = (1.0f - enterT) * 20.0f;
    float mw = targetModal.width * scale;
    float mh = targetModal.height * scale;
    Rectangle modal = Rectangle{
        targetModal.x + (targetModal.width - mw) * 0.5f,
        targetModal.y + (targetModal.height - mh) * 0.5f + slideY,
        mw,
        mh
    };
    float sy = modal.height / 596.0f;

    int stars = getStars();
    int accuracy = getAccuracyPercent();
    bool passed = missionPassed && (stars > 0);
    Color accent = passed ? SLime() : SRed();
    float cx = modal.x + modal.width * 0.5f;
    Vector2 mouse = GetMousePosition();

    // Tall rectangular frame styled to match VAULT HEIST HUD
    Rectangle glowRect = Rectangle{ modal.x - 5.0f, modal.y - 5.0f, modal.width + 10.0f, modal.height + 10.0f };
    DrawRectangleRounded(glowRect, 0.03f, 8, Theme::withAlpha(accent, 0.16f * enterT));
    MissionUi::hexFill(modal, 12.0f, Color{ 13, 11, 15, 255 });
    MissionUi::hexOutline(modal, 12.0f, 2.0f, Theme::withAlpha(accent, 0.92f));
    DrawModalCornerBrackets(modal, 16.0f, Theme::withAlpha(SRed(), 0.70f));

    // Top Header Banner
    float headerH = 44.0f * sy;
    DrawRectangleGradientH((int)modal.x + 8, (int)modal.y + 3, (int)modal.width - 16, (int)headerH,
        Theme::withAlpha(accent, 0.25f), Theme::withAlpha(SIndigo(), 0.95f));
    DrawRectangle((int)modal.x + 8, (int)(modal.y + headerH), (int)modal.width - 16, 2, accent);

    const char* banner = passed ? "LEVEL 1.2 // MISSION COMPLETE" : "LEVEL 1.2 // MISSION FAILED";
    DrawSFitCentered(fm, banner, cx, (int)(modal.y + 13.0f * sy), 15, (int)modal.width - 36, passed ? SLime() : SRedSoft());

    // Interactive 3-Star Showcase (centered in upper section of tall card)
    int activeItem = inspectedResultItem;
    float starY = modal.y + 94.0f * sy;
    float starSpacing = 112.0f;

    for (int s = 0; s < 3; s++)
    {
        Rectangle hitBox = resultStarRect(workspace, s);
        bool hovered = CheckCollisionPointRec(mouse, hitBox);
        if (hovered && activeItem < 0) activeItem = s;

        bool earned = (s < stars);
        bool selected = (inspectedResultItem == s);
        float starProgress = SEaseOutBack((animT - (0.12f + (float)s * 0.14f)) / 0.34f);
        float pulse = earned ? (1.0f + 0.04f * sinf(elapsed * 4.0f + (float)s)) : 1.0f;
        float hoverBoost = (hovered || selected) ? 1.14f : 1.0f;
        float baseOuter = ((s == 1) ? 31.0f : 25.0f) * sy;
        float outerR = baseOuter * starProgress * pulse * hoverBoost;
        float innerR = outerR * 0.46f;
        float sx = cx + (float)(s - 1) * starSpacing;

        if (outerR > 1.0f)
        {
            if (hovered || selected)
            {
                DrawSHexOutline(Vector2{ sx, starY }, outerR + 9.0f, elapsed * 35.0f, 1.5f,
                    earned ? SGold() : SRedSoft());
            }

            if (earned)
            {
                DrawSStarGlow(Vector2{ sx, starY }, outerR + 8.0f, SGold());
                Draw5PointStar(Vector2{ sx, starY }, outerR, innerR, 0.0f,
                    Theme::mix(SIndigo(), SGold(), 0.72f), (hovered || selected) ? WHITE : SGold());
            }
            else
            {
                Draw5PointStar(Vector2{ sx, starY }, outerR, innerR, 0.0f,
                    Theme::withAlpha(SBg(), 0.95f),
                    (hovered || selected) ? SRedSoft() : (passed ? Theme::withAlpha(SViolet(), 0.65f) : Theme::withAlpha(SRed(), 0.50f)));
            }

            const char* starTag = TextFormat("STAR %d", s + 1);
            DrawSTxt(fm, starTag, (int)(sx - MeasureSTxt(fm, starTag, 10) * 0.5f), (int)(starY + outerR + 4.0f), 10,
                earned ? SGold() : SMuted());
        }
    }

    // Outcome Title & Subtitle
    int textMaxW = (int)modal.width - 44;
    const char* outcomeTitle = passed ? "DISTRICT NETWORK RECON VERIFIED" : "MISTAKE LIMIT EXCEEDED";
    DrawSFitCentered(fm, outcomeTitle, cx, (int)(modal.y + 138.0f * sy), 18, textMaxW, accent);

    const char* outcomeSub = passed
        ? TextFormat("Earned %d of 3 Stars (%d mistake%s) — Click any star or stage to inspect",
            stars, mistakes, mistakes == 1 ? "" : "s")
        : TextFormat("Reached %d of %d mistakes — Click any star or stage to inspect", mistakes, MAX_MISTAKES);
    DrawSFitCentered(fm, outcomeSub, cx, (int)(modal.y + 162.0f * sy), 12, textMaxW, SText());

    // 4 Interactive Objective Checklist Rows
    const char* objNames[4] = {
        "1. Breadth-First Search (BFS) + Quiz",
        "2. Depth-First Search (DFS) + Quiz",
        "3. Connected Components + Quiz",
        "4. Undirected Cycle Check + Quiz"
    };

    for (int i = 0; i < Level12Traversal::OBJ_COUNT; i++)
    {
        Rectangle row = resultObjectiveRect(workspace, i);
        bool rowHov = CheckCollisionPointRec(mouse, row);
        bool rowSel = (inspectedResultItem == 3 + i);
        if (rowHov && activeItem < 0) activeItem = 3 + i;

        bool ok = objectiveConfirmed[i];
        Color rowFill = ok
            ? Theme::withAlpha(SLime(), (rowHov || rowSel) ? 0.28f : 0.15f)
            : Theme::withAlpha(SViolet(), (rowHov || rowSel) ? 0.28f : 0.15f);
        Color rowLine = (rowHov || rowSel) ? WHITE : (ok ? SLime() : Theme::withAlpha(SRed(), 0.55f));

        MissionUi::hexFill(row, 5.0f, rowFill);
        MissionUi::hexOutline(row, 5.0f, (rowHov || rowSel) ? 1.8f : 1.2f, rowLine);

        DrawSFit(fm, objNames[i], (int)row.x + 10, (int)(row.y + (row.height - 12.0f) * 0.5f), 12, (int)row.width - 96, WHITE);
        const char* tag = ok ? "SOLVED" : "LOCKED";
        DrawSTxt(fm, tag, (int)(row.x + row.width - MeasureSTxt(fm, tag, 10) - 10.0f),
            (int)(row.y + (row.height - 10.0f) * 0.5f), 10, ok ? SLime() : SRedSoft());
    }

    // 4 Interactive Telemetry Stat Cards
    int animFirstTry = (int)roundf((float)firstTryCount * countT);
    int animAcc = (int)roundf((float)accuracy * countT);
    float animSecs = finishTimeSeconds * countT;

    const char* statLabels[4] = { "FIRST-TRY", "MISTAKES", "ACCURACY", "TIME" };
    char statValues[4][24];
    snprintf(statValues[0], sizeof(statValues[0]), "%d / %d", animFirstTry, Level12Traversal::OBJ_COUNT);
    snprintf(statValues[1], sizeof(statValues[1]), "%d / %d", mistakes, MAX_MISTAKES);
    snprintf(statValues[2], sizeof(statValues[2]), "%d%%", animAcc);
    snprintf(statValues[3], sizeof(statValues[3]), "%.1fs", animSecs);

    for (int st = 0; st < 4; st++)
    {
        Rectangle card = resultStatRect(workspace, st);
        bool stHov = CheckCollisionPointRec(mouse, card);
        bool stSel = (inspectedResultItem == 7 + st);
        if (stHov && activeItem < 0) activeItem = 7 + st;

        bool isFailCard = (st == 1 && !passed);
        Color cardFill = isFailCard
            ? Theme::withAlpha(SRed(), (stHov || stSel) ? 0.30f : 0.18f)
            : Theme::withAlpha(SViolet(), (stHov || stSel) ? 0.32f : 0.18f);
        Color cardLine = (stHov || stSel) ? WHITE : (isFailCard ? SRed() : Theme::withAlpha(SRed(), 0.65f));

        MissionUi::hexFill(card, 5.0f, cardFill);
        MissionUi::hexOutline(card, 5.0f, (stHov || stSel) ? 1.8f : 1.3f, cardLine);

        float cardCx = card.x + card.width * 0.5f;
        DrawSFitCentered(fm, statLabels[st], cardCx, (int)(card.y + 7.0f * sy), 10, (int)card.width - 8, SAccent());
        DrawSFitCentered(fm, statValues[st], cardCx, (int)(card.y + 25.0f * sy), 17, (int)card.width - 8,
            isFailCard ? SRedSoft() : WHITE);
    }

    // Live Interactive Debrief Strip (updates when hovering/clicking any Star, Stage Row, or Stat Card)
    Rectangle debriefBox = Rectangle{ modal.x + 24.0f, modal.y + 340.0f * sy, modal.width - 48.0f, 44.0f * sy };
    MissionUi::hexFill(debriefBox, 5.0f, Theme::withAlpha(SIndigo(), 0.94f));
    MissionUi::hexOutline(debriefBox, 5.0f, 1.2f, Theme::withAlpha(SRed(), 0.65f));

    std::string debriefTitle = "TACTICAL DEBRIEF // RATING PROTOCOL";
    std::string debriefBody = "0 Mistakes = 3 Stars  |  1 Mistake = 2 Stars  |  2 Mistakes = 1 Star  |  3 = Fail";
    Color debriefTitleCol = SRedSoft();

    if (activeItem >= 0 && activeItem <= 2)
    {
        bool earned = (activeItem < stars);
        debriefTitle = std::string("STAR ") + std::to_string(activeItem + 1) + (earned ? " // UNLOCKED" : " // LOCKED");
        debriefTitleCol = earned ? SGold() : SAccent();
        if (activeItem == 0)
            debriefBody = "Complete all 4 district traversal stages & quizzes with fewer than 3 mistakes.";
        else if (activeItem == 1)
            debriefBody = "Complete all 4 stages & quizzes with at most 1 mistake across the mission.";
        else
            debriefBody = "Flawless run: solve all 4 stages & verification questions with 0 mistakes.";
    }
    else if (activeItem >= 3 && activeItem <= 6)
    {
        int objIdx = activeItem - 3;
        debriefTitle = std::string("STAGE ") + std::to_string(objIdx + 1) +
            (objectiveConfirmed[objIdx] ? " // VALIDATION REPORT" : " // NOT REACHED");
        debriefTitleCol = objectiveConfirmed[objIdx] ? SLime() : SAlert();
        debriefBody = objectiveConfirmed[objIdx] && !validationReports[objIdx].empty()
            ? validationReports[objIdx]
            : "Objective was not completed before the mission ended.";
    }
    else if (activeItem >= 7 && activeItem <= 10)
    {
        int stIdx = activeItem - 7;
        debriefTitleCol = SRedSoft();
        if (stIdx == 0)
        {
            debriefTitle = "FIRST-TRY PRECISION";
            debriefBody = "Solved " + std::to_string(firstTryCount) + " of 4 verification questions on the first attempt.";
        }
        else if (stIdx == 1)
        {
            debriefTitle = "ERROR BUDGET";
            debriefBody = "Recorded " + std::to_string(mistakes) + " of " + std::to_string(MAX_MISTAKES) + " allowed mistakes.";
        }
        else if (stIdx == 2)
        {
            debriefTitle = "DECISION ACCURACY";
            debriefBody = "Overall verification accuracy: " + std::to_string(accuracy) + "% across all attempts.";
        }
        else
        {
            debriefTitle = "OPERATION DURATION";
            debriefBody = std::string("Total recon & verification elapsed time: ") + TextFormat("%.1f seconds.", finishTimeSeconds);
        }
    }

    DrawSFit(fm, debriefTitle.c_str(), (int)debriefBox.x + 10, (int)(debriefBox.y + 5.0f * sy), 10,
        (int)debriefBox.width - 20, debriefTitleCol);
    DrawSFit(fm, debriefBody.c_str(), (int)debriefBox.x + 10, (int)(debriefBox.y + 21.0f * sy), 11,
        (int)debriefBox.width - 20, SText());

    // Action Buttons strictly bounded inside bottom of tall modal
    auto drawModalButton = [&](Rectangle btn, const char* label, Color baseCol, Color borderCol, int fontSize)
        {
            bool hover = CheckCollisionPointRec(mouse, btn);
            float lift = hover ? -1.5f : 0.0f;
            Rectangle r = Rectangle{ btn.x, btn.y + lift, btn.width, btn.height };

            Color fill = Theme::mix(SIndigo(), baseCol, hover ? 0.42f : 0.24f);
            Color line = hover ? WHITE : borderCol;

            MissionUi::hexFill(r, 6.0f, fill);
            MissionUi::hexOutline(r, 6.0f, hover ? 2.2f : 1.5f, line);
            DrawSFitCentered(fm, label, r.x + r.width * 0.5f, (int)(r.y + (r.height - (float)fontSize) * 0.5f),
                fontSize, (int)r.width - 16, WHITE);
        };

    if (passed)
    {
        drawModalButton(resultActionRect(workspace, 0), "NEXT LEVEL (ENTER)", SLime(), SLime(), 15);
        drawModalButton(resultActionRect(workspace, 1), "REPLAY (R)", SRed(), SRed(), 14);
        drawModalButton(resultActionRect(workspace, 2), "BACK (ESC)", SViolet(), SRedSoft(), 14);
    }
    else
    {
        drawModalButton(resultActionRect(workspace, 1), "REPLAY MISSION (R)", SRed(), SRed(), 15);
        drawModalButton(resultActionRect(workspace, 2), "BACK TO LEVELS (ESC)", SViolet(), SRedSoft(), 14);
    }
}