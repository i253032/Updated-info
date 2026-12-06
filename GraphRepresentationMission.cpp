#include "GraphRepresentationMission.h"
#include "MissionUi.h"
#include "Theme.h"
#include <cmath>
#include <cstdio>
#include <cstring>

static Color CRed() { return Color{ 255, 42, 52, 255 }; }
static Color CRedSoft() { return Color{ 255, 198, 198, 255 }; }
static Color CAccent() { return Color{ 255, 72, 62, 255 }; }
static Color CViolet() { return Color{ 122, 124, 136, 255 }; }
static Color CIndigo() { return Color{ 30, 16, 20, 255 }; }
static Color CBg() { return Color{ 7, 7, 9, 255 }; }
static Color CLime() { return Color{ 116, 236, 82, 255 }; }
static Color CGold() { return Color{ 255, 206, 64, 255 }; }
static Color CAlert() { return Color{ 255, 158, 36, 255 }; }
static Color CText() { return Color{ 240, 240, 244, 255 }; }
static Color CMuted() { return Color{ 152, 152, 162, 255 }; }

static float Clamp01(float v)
{
    if (v < 0.0f) return 0.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}

static float EaseOutCubic(float t)
{
    t = Clamp01(t);
    float inv = 1.0f - t;
    return 1.0f - inv * inv * inv;
}

static float EaseOutBack(float t)
{
    t = Clamp01(t);
    const float c1 = 1.70158f;
    const float c3 = c1 + 1.0f;
    float u = t - 1.0f;
    return 1.0f + c3 * u * u * u + c1 * u * u;
}

static Rectangle ComputeResultModalRect(Rectangle workspace)
{
    float screenW = (float)GetScreenWidth();
    float screenH = (float)GetScreenHeight();
    float topY = 104.0f;
    float availH = screenH - topY - 18.0f;
    if (availH < 360.0f) availH = workspace.height;

    float modalW = 500.0f;
    if (modalW > screenW - 40.0f) modalW = screenW - 40.0f;
    float modalH = (availH < 560.0f) ? availH : 560.0f;

    return Rectangle{
        (screenW - modalW) * 0.5f,
        topY + (availH - modalH) * 0.5f,
        modalW,
        modalH
    };
}

static void DrawTxt(const FontManager* fm, const char* text, int x, int y, int size, Color color)
{
    if (text == 0) return;
    if (fm != 0) fm->drawText(text, x, y, size, color);
    else DrawText(text, x, y, size, color);
}

static int MeasureTxt(const FontManager* fm, const char* text, int size)
{
    if (text == 0) return 0;
    return (fm != 0) ? fm->measureText(text, size) : MeasureText(text, size);
}

static void DrawFit(const FontManager* fm, const char* text, int x, int y, int size, int maxW, Color color)
{
    if (text == 0) return;
    if (MeasureTxt(fm, text, size) <= maxW) { DrawTxt(fm, text, x, y, size, color); return; }
    char buf[220] = { 0 }, out[230] = { 0 };
    snprintf(buf, sizeof(buf), "%s", text);
    int len = (int)strlen(buf);
    while (len > 0)
    {
        buf[--len] = '\0';
        snprintf(out, sizeof(out), "%s...", buf);
        if (MeasureTxt(fm, out, size) <= maxW) break;
    }
    DrawTxt(fm, out, x, y, size, color);
}

static void DrawFitCentered(const FontManager* fm, const char* text, float centerX, int y, int size, int maxW, Color color)
{
    if (text == 0) return;
    int w = MeasureTxt(fm, text, size);
    if (w <= maxW)
    {
        DrawTxt(fm, text, (int)(centerX - w * 0.5f), y, size, color);
        return;
    }
    DrawFit(fm, text, (int)(centerX - maxW * 0.5f), y, size, maxW, color);
}

static void DrawWrap(const FontManager* fm, const char* text, int x, int y, int maxW, int size, int stepY, int maxLines, Color color)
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

        if (line[0] != '\0' && MeasureTxt(fm, cand, size) > maxW)
        {
            DrawFit(fm, line, x, y + lines * stepY, size, maxW, color);
            lines++;
            snprintf(line, sizeof(line), "%s", word);
        }
        else snprintf(line, sizeof(line), "%s", cand);
    }
    if (line[0] != '\0' && lines < maxLines)
        DrawFit(fm, line, x, y + lines * stepY, size, maxW, color);
}

static int FindVertexIdx(const LevelData* data, int id)
{
    if (data == 0) return -1;
    for (int i = 0; i < data->graph.vertexCount; i++)
        if (data->graph.vertices[i].id == id) return i;
    return -1;
}

static const char* NodeLabel(const LevelVertexData& v)
{
    return v.label.empty() ? TextFormat("Node %d", v.id) : v.label.c_str();
}

static float DrawSubHeader(const FontManager* fm, Rectangle area, const char* title, const char* sub, const char* tag)
{
    int left = (int)area.x + 26;
    int right = (int)(area.x + area.width) - 26;
    DrawRectangle(left - 12, (int)area.y + 20, 4, 24, CAccent());
    DrawTxt(fm, title, left, (int)area.y + 20, 22, CRedSoft());
    DrawTxt(fm, sub, left, (int)area.y + 50, 14, CMuted());

    if (tag != 0)
    {
        int tw = MeasureTxt(fm, tag, 13);
        Rectangle plate = Rectangle{ (float)(right - tw - 16), area.y + 22.0f, (float)tw + 16.0f, 22.0f };
        MissionUi::hexOutline(plate, 5.0f, 1.0f, Theme::withAlpha(CRed(), 0.8f));
        DrawTxt(fm, tag, right - tw - 8, (int)area.y + 26, 13, CRed());
    }
    DrawLine(left, (int)area.y + 74, right, (int)area.y + 74, Theme::withAlpha(CRed(), 0.55f));
    return area.y + 88.0f;
}

static void DrawFooterNote(const FontManager* fm, Rectangle area, const char* l1, const char* l2)
{
    Rectangle box = Rectangle{ area.x + 26.0f, area.y + area.height - 62.0f, area.width - 52.0f, 44.0f };
    MissionUi::hexFill(box, 8.0f, Theme::withAlpha(CIndigo(), 0.90f));
    MissionUi::hexOutline(box, 8.0f, 1.0f, Theme::withAlpha(CRed(), 0.65f));
    DrawFit(fm, l1, (int)box.x + 14, (int)box.y + 6, 13, (int)box.width - 28, CRedSoft());
    DrawFit(fm, l2, (int)box.x + 14, (int)box.y + 23, 12, (int)box.width - 28, CMuted());
}

GraphRepresentationMission::GraphRepresentationMission()
{
    quizBuiltFromData = false;
    buildFallbackQuiz();
    reset();
}

void GraphRepresentationMission::buildFallbackQuiz() const
{
    snprintf(prompts[0], sizeof(prompts[0]), "How many locations and streets are in this city graph?");
    snprintf(options[0][0], sizeof(options[0][0]), "6 locations and 8 streets");
    snprintf(options[0][1], sizeof(options[0][1]), "6 locations and 6 streets");
    snprintf(options[0][2], sizeof(options[0][2]), "8 locations and 6 streets");
    snprintf(options[0][3], sizeof(options[0][3]), "5 locations and 10 streets");
    snprintf(okNotes[0], sizeof(okNotes[0]), "Correct! The graph has 6 locations and 8 two-way streets.");
    snprintf(badNotes[0], sizeof(badNotes[0]), "Count the hexagons (locations) and lines (streets) on the graph.");

    snprintf(prompts[1], sizeof(prompts[1]), "What is the weight of the street between Vault and Market?");
    snprintf(options[1][0], sizeof(options[1][0]), "Weight 4");
    snprintf(options[1][1], sizeof(options[1][1]), "Weight 2");
    snprintf(options[1][2], sizeof(options[1][2]), "Weight 6");
    snprintf(options[1][3], sizeof(options[1][3]), "Weight 9");
    snprintf(okNotes[1], sizeof(okNotes[1]), "Correct! The number shown on the street between Vault and Market is 4.");
    snprintf(badNotes[1], sizeof(badNotes[1]), "Look at the number badge directly on the line connecting Vault and Market.");

    snprintf(prompts[2], sizeof(prompts[2]), "How many streets connect directly to Market?");
    snprintf(options[2][0], sizeof(options[2][0]), "3 streets (Vault, Plaza, Airfield)");
    snprintf(options[2][1], sizeof(options[2][1]), "2 streets (Vault and Plaza only)");
    snprintf(options[2][2], sizeof(options[2][2]), "4 streets (Vault, Plaza, Station, Airfield)");
    snprintf(options[2][3], sizeof(options[2][3]), "1 street (Vault only)");
    snprintf(okNotes[2], sizeof(okNotes[2]), "Correct! Market connects to 3 locations: Vault, Plaza, and Airfield.");
    snprintf(badNotes[2], sizeof(badNotes[2]), "Click Market on the graph to see how many streets attach to it.");

    snprintf(prompts[3], sizeof(prompts[3]), "In an Adjacency List, how many total neighbour entries exist?");
    snprintf(options[3][0], sizeof(options[3][0]), "16 entries (8 streets x 2 endpoints)");
    snprintf(options[3][1], sizeof(options[3][1]), "8 entries (1 per street)");
    snprintf(options[3][2], sizeof(options[3][2]), "6 entries (1 per location)");
    snprintf(options[3][3], sizeof(options[3][3]), "36 entries (6 locations squared)");
    snprintf(okNotes[3], sizeof(okNotes[3]), "Correct! Each two-way street is stored in both endpoints' lists (8 x 2 = 16).");
    snprintf(badNotes[3], sizeof(badNotes[3]), "Switch to Adjacency List below: each two-way street appears twice.");

    snprintf(prompts[4], sizeof(prompts[4]), "What is the grid size of the Adjacency Matrix?");
    snprintf(options[4][0], sizeof(options[4][0]), "6 x 6 grid (36 cells)");
    snprintf(options[4][1], sizeof(options[4][1]), "8 x 8 grid (64 cells)");
    snprintf(options[4][2], sizeof(options[4][2]), "6 x 8 grid (48 cells)");
    snprintf(options[4][3], sizeof(options[4][3]), "5 x 5 grid (25 cells)");
    snprintf(okNotes[4], sizeof(okNotes[4]), "Correct! With 6 locations, the Adjacency Matrix is a 6 x 6 table.");
    snprintf(badNotes[4], sizeof(badNotes[4]), "Switch to Adjacency Matrix below and count the rows and columns.");
}

void GraphRepresentationMission::syncQuizWithLevel(const LevelData* data) const
{
    if (quizBuiltFromData || data == 0 || data->graph.vertexCount < 3 || data->graph.edgeCount < 2) return;

    const int V = data->graph.vertexCount;
    const int E = data->graph.edgeCount;

    snprintf(prompts[0], sizeof(prompts[0]), "How many locations and streets are in this city graph?");
    snprintf(options[0][0], sizeof(options[0][0]), "%d locations and %d streets", V, E);
    snprintf(options[0][1], sizeof(options[0][1]), "%d locations and %d streets", V, E - 2 > 1 ? E - 2 : E + 2);
    snprintf(options[0][2], sizeof(options[0][2]), "%d locations and %d streets", V + 2, E);
    snprintf(options[0][3], sizeof(options[0][3]), "%d locations and %d streets", V - 1, E + 3);
    snprintf(okNotes[0], sizeof(okNotes[0]), "Correct! The graph has %d locations and %d two-way streets.", V, E);
    snprintf(badNotes[0], sizeof(badNotes[0]), "Count the hexagons (locations) and lines (streets) on the graph.");

    const LevelEdgeData& e0 = data->graph.edges[0];
    int u0 = FindVertexIdx(data, e0.from);
    int v0 = FindVertexIdx(data, e0.to);
    const char* nameU = (u0 >= 0) ? NodeLabel(data->graph.vertices[u0]) : "Start";
    const char* nameV = (v0 >= 0) ? NodeLabel(data->graph.vertices[v0]) : "End";
    int w = e0.weight;
    int w1 = (w != 2) ? 2 : 5;
    int w2 = (w + 3 != w1) ? w + 3 : w + 4;
    int w3 = (w + 6 != w1 && w + 6 != w2) ? w + 6 : w + 7;

    snprintf(prompts[1], sizeof(prompts[1]), "What is the weight of the street between %s and %s?", nameU, nameV);
    snprintf(options[1][0], sizeof(options[1][0]), "Weight %d", w);
    snprintf(options[1][1], sizeof(options[1][1]), "Weight %d", w1);
    snprintf(options[1][2], sizeof(options[1][2]), "Weight %d", w2);
    snprintf(options[1][3], sizeof(options[1][3]), "Weight %d", w3);
    snprintf(okNotes[1], sizeof(okNotes[1]), "Correct! The street connecting %s and %s has weight %d.", nameU, nameV, w);
    snprintf(badNotes[1], sizeof(badNotes[1]), "Look at the number badge on the line between %s and %s.", nameU, nameV);

    int targetIdx = (V > 1) ? 1 : 0;
    int targetId = data->graph.vertices[targetIdx].id;
    const char* targetName = NodeLabel(data->graph.vertices[targetIdx]);
    char nbList[120] = { 0 };
    int deg = 0;
    for (int e = 0; e < E; e++)
    {
        const LevelEdgeData& ed = data->graph.edges[e];
        int nbIdx = -1;
        if (ed.from == targetId) nbIdx = FindVertexIdx(data, ed.to);
        else if (ed.to == targetId) nbIdx = FindVertexIdx(data, ed.from);
        if (nbIdx >= 0)
        {
            size_t curLen = strlen(nbList);
            snprintf(nbList + curLen, sizeof(nbList) - curLen, "%s%s",
                (deg > 0) ? ", " : "", NodeLabel(data->graph.vertices[nbIdx]));
            deg++;
        }
    }
    int d1 = (deg > 1) ? deg - 1 : deg + 2;
    int d2 = deg + 1;
    int d3 = deg + 2;
    if (d3 == d1) d3 = deg + 3;

    snprintf(prompts[2], sizeof(prompts[2]), "How many streets connect directly to %s?", targetName);
    snprintf(options[2][0], sizeof(options[2][0]), "%d street%s (%s)", deg, deg == 1 ? "" : "s", nbList);
    snprintf(options[2][1], sizeof(options[2][1]), "%d street%s", d1, d1 == 1 ? "" : "s");
    snprintf(options[2][2], sizeof(options[2][2]), "%d streets", d2);
    snprintf(options[2][3], sizeof(options[2][3]), "%d streets", d3);
    snprintf(okNotes[2], sizeof(okNotes[2]), "Correct! %s connects to %d street%s: %s.", targetName, deg, deg == 1 ? "" : "s", nbList);
    snprintf(badNotes[2], sizeof(badNotes[2]), "Click %s on the graph to see how many streets attach to it.", targetName);

    int listEntries = 2 * E;
    snprintf(prompts[3], sizeof(prompts[3]), "In an Adjacency List, how many total neighbour entries exist?");
    snprintf(options[3][0], sizeof(options[3][0]), "%d entries (%d streets x 2 endpoints)", listEntries, E);
    snprintf(options[3][1], sizeof(options[3][1]), "%d entries (1 per street)", E);
    snprintf(options[3][2], sizeof(options[3][2]), "%d entries (1 per location)", V);
    snprintf(options[3][3], sizeof(options[3][3]), "%d entries (%d locations squared)", V * V, V);
    snprintf(okNotes[3], sizeof(okNotes[3]), "Correct! Each two-way street is stored in both endpoints' lists (%d x 2 = %d).", E, listEntries);
    snprintf(badNotes[3], sizeof(badNotes[3]), "Switch to Adjacency List below: each two-way street appears twice.");

    snprintf(prompts[4], sizeof(prompts[4]), "What is the grid size of the Adjacency Matrix?");
    snprintf(options[4][0], sizeof(options[4][0]), "%d x %d grid (%d cells)", V, V, V * V);
    snprintf(options[4][1], sizeof(options[4][1]), "%d x %d grid (%d cells)", E, E, E * E);
    snprintf(options[4][2], sizeof(options[4][2]), "%d x %d grid (%d cells)", V, E, V * E);
    snprintf(options[4][3], sizeof(options[4][3]), "%d x %d grid (%d cells)", V - 1, V - 1, (V - 1) * (V - 1));
    snprintf(okNotes[4], sizeof(okNotes[4]), "Correct! With %d locations, the Adjacency Matrix is a %d x %d table.", V, V, V);
    snprintf(badNotes[4], sizeof(badNotes[4]), "Switch to Adjacency Matrix below and count the rows and columns.");

    quizBuiltFromData = true;
}

void GraphRepresentationMission::shuffleQuiz()
{
    for (int i = 0; i < QUESTION_COUNT; i++)
    {
        questionOrder[i] = i;
        for (int j = 0; j < OPTION_COUNT; j++)
            optionOrder[i][j] = j;
    }

    for (int i = QUESTION_COUNT - 1; i > 0; i--)
    {
        int swapIdx = GetRandomValue(0, i);
        int tmp = questionOrder[i];
        questionOrder[i] = questionOrder[swapIdx];
        questionOrder[swapIdx] = tmp;
    }

    for (int q = 0; q < QUESTION_COUNT; q++)
    {
        for (int j = OPTION_COUNT - 1; j > 0; j--)
        {
            int swapIdx = GetRandomValue(0, j);
            int tmp = optionOrder[q][j];
            optionOrder[q][j] = optionOrder[q][swapIdx];
            optionOrder[q][swapIdx] = tmp;
        }
    }
}

void GraphRepresentationMission::reset()
{
    stage = STAGE_GRAPH;
    selectedVertex = -1;
    quizVisible = false;
    showingResult = false;
    questionStep = 0;
    selectedSlot = -1;
    hoveredSlot = -1;
    mistakes = 0;
    firstTryCount = 0;
    hadMistakeOnCurrent = false;
    questionSolved = false;
    completed = false;
    finishTimeSeconds = 0.0f;
    failDelayTimer = 0.0f;
    quizBuiltFromData = false;
    for (int i = 0; i < OPTION_COUNT; i++) wrongSlot[i] = false;
    shuffleQuiz();
}

void GraphRepresentationMission::setStage(int newStage)
{
    if (showingResult) return;
    if (newStage < STAGE_GRAPH || newStage > STAGE_QUIZ) return;
    stage = newStage;
    if (stage == STAGE_QUIZ)
        quizVisible = true;
}

void GraphRepresentationMission::stepStage()
{
    if (showingResult) return;
    stage = (stage + 1) % (STAGE_QUIZ + 1);
    if (stage == STAGE_QUIZ)
        quizVisible = true;
}

void GraphRepresentationMission::openQuiz()
{
    if (showingResult) return;
    stage = STAGE_QUIZ;
    quizVisible = true;
}

void GraphRepresentationMission::selectVertex(int vertexIndex)
{
    if (showingResult) return;
    selectedVertex = vertexIndex;
}

int GraphRepresentationMission::activeQuestionId() const
{
    if (questionStep < 0) return questionOrder[0];
    if (questionStep >= QUESTION_COUNT) return questionOrder[QUESTION_COUNT - 1];
    return questionOrder[questionStep];
}

int GraphRepresentationMission::originalOptionIndex(int slot) const
{
    if (slot < 0) slot = 0;
    if (slot >= OPTION_COUNT) slot = OPTION_COUNT - 1;
    return optionOrder[activeQuestionId()][slot];
}

bool GraphRepresentationMission::isOriginalOptionCorrect(int qId, int origOpt) const
{
    (void)qId;
    return origOpt == 0;
}

Rectangle GraphRepresentationMission::optionRect(Rectangle rightPanel, int slot) const
{
    return Rectangle{ rightPanel.x + 14.0f, rightPanel.y + 150.0f + (float)slot * 44.0f, rightPanel.width - 28.0f, 39.0f };
}

Rectangle GraphRepresentationMission::nextQuestionRect(Rectangle rightPanel) const
{
    return Rectangle{ rightPanel.x + rightPanel.width - 146.0f, rightPanel.y + 394.0f, 132.0f, 30.0f };
}

// index: 0 = NEXT LEVEL (only when passed), 1 = REPLAY, 2 = BACK
Rectangle GraphRepresentationMission::resultActionRect(Rectangle workspace, int index) const
{
    Rectangle modal = ComputeResultModalRect(workspace);
    float sy = modal.height / 560.0f;
    float padX = 28.0f;
    float innerW = modal.width - padX * 2.0f;
    float row1Y = modal.y + 422.0f * sy;
    float row2Y = modal.y + 480.0f * sy;
    float btnH1 = 46.0f * sy;
    float btnH2 = 44.0f * sy;
    bool passed = (getStars() > 0);

    if (passed)
    {
        if (index == 0)
            return Rectangle{ modal.x + padX, row1Y, innerW, btnH1 };
        float gap = 14.0f;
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

int GraphRepresentationMission::update(Rectangle graphArea, Rectangle rightPanel, Rectangle timelineArea, Vector2 mouse, bool clicked, float elapsed)
{
    // Brief pause after reaching 3 mistakes so 0 -> 1 -> 2 -> 3 is visible before the result popup opens
    if (completed && !showingResult && failDelayTimer > 0.0f)
    {
        failDelayTimer -= GetFrameTime();
        if (failDelayTimer <= 0.0f)
        {
            failDelayTimer = 0.0f;
            showingResult = true;
            finishTimeSeconds = elapsed;
        }
        return 0;
    }

    if (showingResult && completed)
    {
        Rectangle workspace = Rectangle{ graphArea.x, graphArea.y, (rightPanel.x + rightPanel.width) - graphArea.x, graphArea.height };
        bool passed = (getStars() > 0);

        if (IsKeyPressed(KEY_R)) return 1;
        if (IsKeyPressed(KEY_ENTER) && passed) return 2;
        if (IsKeyPressed(KEY_ESCAPE)) return 3;

        if (clicked)
        {
            if (passed && CheckCollisionPointRec(mouse, resultActionRect(workspace, 0))) return 2;
            if (CheckCollisionPointRec(mouse, resultActionRect(workspace, 1))) return 1;
            if (CheckCollisionPointRec(mouse, resultActionRect(workspace, 2))) return 3;
        }
        return 0;
    }

    if (clicked && CheckCollisionPointRec(mouse, timelineArea))
    {
        float pad = 42.0f;
        float slotW = (timelineArea.width - pad * 2.0f) / 5.0f;
        int picked = (int)((mouse.x - (timelineArea.x + pad)) / slotW);
        if (picked >= STAGE_GRAPH && picked <= STAGE_QUIZ)
        {
            setStage(picked);
            return 0;
        }
    }

    hoveredSlot = -1;
    if (!quizVisible || completed) return 0;

    for (int i = 0; i < OPTION_COUNT; i++)
        if (CheckCollisionPointRec(mouse, optionRect(rightPanel, i))) hoveredSlot = i;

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
            int qId = activeQuestionId();
            int origOpt = originalOptionIndex(choiceSlot);
            if (isOriginalOptionCorrect(qId, origOpt))
            {
                questionSolved = true;
                if (!hadMistakeOnCurrent) firstTryCount++;
            }
            else if (!wrongSlot[choiceSlot])
            {
                wrongSlot[choiceSlot] = true;
                mistakes++;
                hadMistakeOnCurrent = true;

                // Update 0 -> 1 -> 2 -> 3 on HUD, then trigger failure result screen
                if (mistakes >= MAX_MISTAKES)
                {
                    mistakes = MAX_MISTAKES;
                    completed = true;
                    showingResult = false;
                    failDelayTimer = 0.70f;
                }
            }
        }
    }
    else if ((clicked && CheckCollisionPointRec(mouse, nextQuestionRect(rightPanel))) || IsKeyPressed(KEY_ENTER))
    {
        if (questionStep + 1 < QUESTION_COUNT)
        {
            questionStep++;
            selectedSlot = -1;
            questionSolved = false;
            hadMistakeOnCurrent = false;
            for (int i = 0; i < OPTION_COUNT; i++) wrongSlot[i] = false;
        }
        else
        {
            completed = true;
            showingResult = true;
            stage = STAGE_QUIZ;
            finishTimeSeconds = elapsed;
        }
    }
    return 0;
}

void GraphRepresentationMission::drawAdjacencyList(const FontManager* fm, const LevelData* data, Rectangle area) const
{
    int totalEntries = data->graph.edgeCount * 2;
    float top = DrawSubHeader(fm, area, "ADJACENCY LIST",
        "Each location stores a list of directly connected neighbours:  neighbour (weight)",
        TextFormat("VERTICES + EDGES SPACE | %d ENTRIES", totalEntries));

    int count = data->graph.vertexCount;
    float rowH = 44.0f;
    for (int i = 0; i < count; i++)
    {
        float y = top + (float)i * rowH;
        Rectangle strip = Rectangle{ area.x + 26.0f, y, area.width - 52.0f, rowH - 5.0f };
        DrawRectangleRec(strip, Theme::withAlpha(CViolet(), (i % 2 == 0) ? 0.20f : 0.09f));
        DrawRectangle((int)strip.x, (int)strip.y, 3, (int)strip.height, Theme::withAlpha(CRed(), 0.8f));

        DrawTxt(fm, NodeLabel(data->graph.vertices[i]), (int)strip.x + 14, (int)strip.y + 11, 15, CRedSoft());
        DrawTxt(fm, "->", (int)strip.x + 98, (int)strip.y + 11, 15, CRed());

        float cx = strip.x + 130.0f;
        int srcId = data->graph.vertices[i].id;
        for (int e = 0; e < data->graph.edgeCount; e++)
        {
            const LevelEdgeData& edge = data->graph.edges[e];
            int nb = -1;
            if (edge.from == srcId) nb = FindVertexIdx(data, edge.to);
            else if (!data->graph.directed && !edge.directed && edge.to == srcId) nb = FindVertexIdx(data, edge.from);

            if (nb >= 0)
            {
                char chipText[48] = { 0 };
                snprintf(chipText, sizeof(chipText), "%s (%d)", NodeLabel(data->graph.vertices[nb]), edge.weight);
                float cw = (float)(MeasureTxt(fm, chipText, 13) + 18);
                Rectangle chip = Rectangle{ cx, strip.y + 6.0f, cw, strip.height - 12.0f };
                MissionUi::hexFill(chip, 6.0f, Theme::withAlpha(CViolet(), 0.45f));
                MissionUi::hexOutline(chip, 6.0f, 1.0f, Theme::withAlpha(CRed(), 0.8f));
                DrawTxt(fm, chipText, (int)chip.x + 9, (int)chip.y + 6, 13, WHITE);
                cx += cw + 8.0f;
            }
        }
    }

    DrawFooterNote(fm, area,
        TextFormat("SPACE COMPLEXITY: Vertices + Edges   |   TOTAL NEIGHBOUR ENTRIES: %d (%d two-way streets x 2 endpoints)", totalEntries, data->graph.edgeCount),
        quizVisible ? "Quiz state preserved on the right! Answer directly or click 5. 5-QUESTION QUIZ to return to the graph."
        : "Because the city streets are two-way (undirected), every street appears in both endpoints' lists.");
}

void GraphRepresentationMission::drawAdjacencyMatrix(const FontManager* fm, const LevelData* data, Rectangle area) const
{
    int count = data->graph.vertexCount;
    int nonEmpty = data->graph.edgeCount * 2;
    float top = DrawSubHeader(fm, area, "ADJACENCY MATRIX",
        "Rows are source locations, columns destination locations; '-' means no direct street",
        TextFormat("%d x %d GRID | %d CELLS", count, count, count * count));

    int mat[MAX_LEVEL_VERTICES][MAX_LEVEL_VERTICES];
    for (int r = 0; r < count; r++)
        for (int c = 0; c < count; c++)
            mat[r][c] = -1;

    for (int e = 0; e < data->graph.edgeCount; e++)
    {
        const LevelEdgeData& edge = data->graph.edges[e];
        int u = FindVertexIdx(data, edge.from);
        int v = FindVertexIdx(data, edge.to);
        if (u >= 0 && v >= 0)
        {
            mat[u][v] = edge.weight;
            if (!data->graph.directed && !edge.directed) mat[v][u] = edge.weight;
        }
    }

    float labelW = 98.0f, cellW = 106.0f, cellH = 34.0f;
    float startX = area.x + (area.width - (labelW + cellW * (float)count)) / 2.0f;
    float gridX = startX + labelW;
    float gridY = top + 30.0f;

    DrawTxt(fm, "FROM \\ TO", (int)startX + 8, (int)top + 8, 12, CMuted());
    for (int c = 0; c < count; c++)
    {
        const char* lbl = NodeLabel(data->graph.vertices[c]);
        DrawTxt(fm, lbl, (int)(gridX + (float)c * cellW + (cellW - MeasureTxt(fm, lbl, 14)) / 2.0f), (int)top + 6, 14, CRedSoft());
    }

    for (int r = 0; r < count; r++)
    {
        float ry = gridY + (float)r * cellH;
        DrawTxt(fm, NodeLabel(data->graph.vertices[r]), (int)startX + 14, (int)ry + 9, 14, CRedSoft());
        for (int c = 0; c < count; c++)
        {
            Rectangle cell = Rectangle{ gridX + (float)c * cellW + 1.5f, ry + 1.5f, cellW - 3.0f, cellH - 3.0f };
            int val = mat[r][c];
            DrawRectangleRec(cell, val >= 0 ? Theme::withAlpha(Theme::mix(CIndigo(), CRed(), 0.22f), 0.95f) : Theme::withAlpha(CBg(), 0.9f));
            DrawRectangleLinesEx(cell, 1.0f, val >= 0 ? Theme::withAlpha(CRed(), 0.85f) : Theme::withAlpha(CViolet(), 0.25f));
            const char* txt = (val >= 0) ? TextFormat("%d", val) : "-";
            DrawTxt(fm, txt, (int)(cell.x + (cell.width - MeasureTxt(fm, txt, 15)) / 2.0f), (int)cell.y + 8, 15, val >= 0 ? CRedSoft() : CMuted());
        }
    }

    DrawFooterNote(fm, area,
        TextFormat("GRID SIZE: %d x %d (%d cells)   |   EDGE LOOKUP: Instant   |   NON-EMPTY CELLS: %d", count, count, count * count, nonEmpty),
        quizVisible ? "Quiz state preserved on the right! Answer directly or click 5. 5-QUESTION QUIZ to return to the graph."
        : "Symmetric across the diagonal because the streets are two-way (undirected).");
}

void GraphRepresentationMission::drawEdgeList(const FontManager* fm, const LevelData* data, Rectangle area) const
{
    char tag[48] = { 0 };
    snprintf(tag, sizeof(tag), "%d STREETS | LINEAR SPACE", data->graph.edgeCount);
    float top = DrawSubHeader(fm, area, "EDGE LIST",
        "Each undirected street is stored once as (endpoint A, endpoint B, weight)", tag);

    float x = area.x + 26.0f, w = area.width - 52.0f, rowH = 26.0f;
    DrawRectangleGradientH((int)x, (int)top, (int)w, 28, Theme::withAlpha(CViolet(), 0.75f), Theme::withAlpha(CIndigo(), 0.9f));
    DrawRectangle((int)x, (int)top + 26, (int)w, 2, CRed());

    DrawTxt(fm, "NUMBER", (int)x + 16, (int)top + 7, 13, CRedSoft());
    DrawTxt(fm, "FROM LOCATION", (int)(x + w * 0.24f), (int)top + 7, 13, CRedSoft());
    DrawTxt(fm, "TO LOCATION", (int)(x + w * 0.52f), (int)top + 7, 13, CRedSoft());
    DrawTxt(fm, "WEIGHT", (int)(x + w * 0.78f), (int)top + 7, 13, CRedSoft());

    for (int e = 0; e < data->graph.edgeCount && e < 10; e++)
    {
        const LevelEdgeData& edge = data->graph.edges[e];
        int u = FindVertexIdx(data, edge.from), v = FindVertexIdx(data, edge.to);
        if (u < 0 || v < 0) continue;
        float ry = top + 30.0f + (float)e * rowH;
        if (e % 2 == 0) DrawRectangle((int)x, (int)ry, (int)w, (int)rowH, Theme::withAlpha(CViolet(), 0.14f));
        DrawTxt(fm, TextFormat("%02d", e + 1), (int)x + 16, (int)ry + 6, 13, CMuted());
        DrawTxt(fm, NodeLabel(data->graph.vertices[u]), (int)(x + w * 0.24f), (int)ry + 6, 13, WHITE);
        DrawTxt(fm, NodeLabel(data->graph.vertices[v]), (int)(x + w * 0.52f), (int)ry + 6, 13, WHITE);
        DrawTxt(fm, TextFormat("%d", edge.weight), (int)(x + w * 0.80f), (int)ry + 6, 13, CRedSoft());
    }

    DrawFooterNote(fm, area,
        TextFormat("COMPARISON: Adjacency List = %d entries | Adjacency Matrix = %d non-empty cells | Edge List = %d entries",
            data->graph.edgeCount * 2, data->graph.edgeCount * 2, data->graph.edgeCount),
        quizVisible ? "Quiz state preserved on the right! Answer directly or click 5. 5-QUESTION QUIZ to return to the graph."
        : "All three representations describe the exact same city graph. Press STEP or QUIZ to start!");
}

void GraphRepresentationMission::drawQuizSidePanel(const FontManager* fm, Rectangle panel) const
{
    int px = (int)panel.x, py = (int)panel.y;
    int qId = activeQuestionId();

    Rectangle telemetryBar = Rectangle{ panel.x + 14.0f, panel.y + 52.0f, panel.width - 28.0f, 24.0f };
    DrawRectangleRec(telemetryBar, Theme::withAlpha(CViolet(), 0.22f));
    DrawTxt(fm, TextFormat("QUESTION %d OF %d", questionStep + 1, QUESTION_COUNT), px + 22, py + 58, 11, CRedSoft());

    // Live star calculation is NOT shown during gameplay; mistakes are shown in the top-right HUD.
    if (completed && !showingResult)
    {
        const char* failAlert = "MAX MISTAKES REACHED";
        DrawTxt(fm, failAlert, (int)(telemetryBar.x + telemetryBar.width - MeasureTxt(fm, failAlert, 11) - 8.0f), py + 58, 11, CRed());
    }

    Rectangle qBox = Rectangle{ panel.x + 14.0f, panel.y + 82.0f, panel.width - 28.0f, 60.0f };
    MissionUi::hexFill(qBox, 8.0f, Theme::withAlpha(CIndigo(), 0.94f));
    MissionUi::hexOutline(qBox, 8.0f, 1.5f, CRed());
    DrawWrap(fm, prompts[qId], (int)qBox.x + 10, (int)qBox.y + 8, (int)qBox.width - 20, 13, 17, 3, WHITE);

    for (int slot = 0; slot < OPTION_COUNT; slot++)
    {
        Rectangle opt = optionRect(panel, slot);
        int origOpt = originalOptionIndex(slot);
        bool hover = (!questionSolved && !completed && hoveredSlot == slot);
        bool ok = questionSolved && isOriginalOptionCorrect(qId, origOpt);
        bool bad = wrongSlot[slot];

        Color fill = Theme::withAlpha(CViolet(), hover ? 0.42f : 0.22f);
        Color border = hover ? CRedSoft() : Theme::withAlpha(CRed(), 0.55f);
        const char* statusTag = "";
        Color statusCol = CMuted();

        if (ok) { fill = Theme::withAlpha(CLime(), 0.24f); border = CLime(); statusTag = "CORRECT"; statusCol = CLime(); }
        else if (bad) { fill = Theme::withAlpha(CAccent(), 0.24f); border = CAccent(); statusTag = "WRONG"; statusCol = CAccent(); }

        MissionUi::hexFill(opt, 6.0f, fill);
        MissionUi::hexOutline(opt, 6.0f, (hover || ok || bad) ? 2.0f : 1.0f, border);

        DrawTxt(fm, TextFormat("%d.", slot + 1), (int)opt.x + 9, (int)opt.y + 6, 12, CRedSoft());
        int rightReserve = (statusTag[0] != '\0') ? 96 : 34;
        DrawWrap(fm, options[qId][origOpt], (int)opt.x + 26, (int)opt.y + 5, (int)opt.width - rightReserve, 12, 14, 2, WHITE);
        if (statusTag[0] != '\0')
            DrawTxt(fm, statusTag, (int)(opt.x + opt.width - MeasureTxt(fm, statusTag, 11) - 8.0f), (int)opt.y + 13, 11, statusCol);
    }

    Rectangle fb = Rectangle{ panel.x + 14.0f, panel.y + 330.0f, panel.width - 28.0f, 98.0f };
    MissionUi::hexFill(fb, 8.0f, Theme::withAlpha(CIndigo(), 0.94f));
    MissionUi::hexOutline(fb, 8.0f, 1.5f, questionSolved ? CLime() : (selectedSlot >= 0 ? CAlert() : Theme::withAlpha(CRed(), 0.6f)));

    int fbTextW = questionSolved ? (int)fb.width - 146 : (int)fb.width - 20;
    if (selectedSlot < 0 && !questionSolved)
    {
        DrawTxt(fm, "INSPECT AND ANSWER", (int)fb.x + 10, (int)fb.y + 7, 11, CRed());
        DrawWrap(fm, "Inspect the graph on the left (or switch representations below), then select option 1 to 4.",
            (int)fb.x + 10, (int)fb.y + 23, fbTextW, 12, 15, 4, CMuted());
    }
    else
    {
        DrawTxt(fm, questionSolved ? "VERIFIED" : "TRY AGAIN", (int)fb.x + 10, (int)fb.y + 7, 11, questionSolved ? CLime() : CAlert());
        DrawWrap(fm, questionSolved ? okNotes[qId] : badNotes[qId], (int)fb.x + 10, (int)fb.y + 23, fbTextW, 12, 15, 4, CText());
    }

    if (questionSolved && !completed)
    {
        Rectangle nextBtn = nextQuestionRect(panel);
        bool nextHover = CheckCollisionPointRec(GetMousePosition(), nextBtn);
        MissionUi::hexFill(nextBtn, 6.0f, Theme::mix(CIndigo(), CLime(), nextHover ? 0.35f : 0.22f));
        MissionUi::hexOutline(nextBtn, 6.0f, 2.0f, CLime());
        const char* nextLbl = (questionStep + 1 < QUESTION_COUNT) ? "NEXT QUESTION" : "VIEW RESULTS";
        DrawTxt(fm, nextLbl, (int)(nextBtn.x + (nextBtn.width - MeasureTxt(fm, nextLbl, 11)) / 2.0f), (int)nextBtn.y + 9, 11, WHITE);
    }
}

void GraphRepresentationMission::drawResultScreen(const FontManager* fm, Rectangle graphArea, Rectangle rightPanel, float elapsed) const
{
    Rectangle workspace = Rectangle{ graphArea.x, graphArea.y, (rightPanel.x + rightPanel.width) - graphArea.x, graphArea.height };

    float animT = elapsed - finishTimeSeconds;
    if (animT < 0.0f) animT = 0.0f;
    float enterT = EaseOutCubic(animT / 0.32f);
    float countT = EaseOutCubic(animT / 0.55f);

    Rectangle targetModal = ComputeResultModalRect(workspace);
    float scale = 0.90f + 0.10f * enterT;
    float slideY = (1.0f - enterT) * 26.0f;
    float mw = targetModal.width * scale;
    float mh = targetModal.height * scale;
    Rectangle modal = Rectangle{
        targetModal.x + (targetModal.width - mw) * 0.5f,
        targetModal.y + (targetModal.height - mh) * 0.5f + slideY,
        mw,
        mh
    };
    float sy = modal.height / 560.0f;

    int stars = getStars();
    int accuracy = getAccuracyPercent();
    bool passed = (stars > 0);
    Color accent = passed ? CLime() : CRed();
    float cx = modal.x + modal.width * 0.5f;

    // Outer ambient glow & solid tall rectangular card body
    Rectangle glowRect = Rectangle{ modal.x - 5.0f, modal.y - 5.0f, modal.width + 10.0f, modal.height + 10.0f };
    DrawRectangleRounded(glowRect, 0.04f, 8, Theme::withAlpha(accent, 0.15f * enterT));
    DrawRectangleRounded(modal, 0.03f, 8, Color{ 14, 11, 15, 255 });
    DrawRectangleRoundedLinesEx(modal, 0.03f, 8, 2.0f, Theme::withAlpha(accent, 0.92f));

    // Top banner inside tall rectangle
    float headerH = 50.0f * sy;
    DrawRectangleGradientH((int)modal.x + 2, (int)modal.y + 2, (int)modal.width - 4, (int)headerH,
        Theme::withAlpha(passed ? CLime() : CRed(), 0.24f), Theme::withAlpha(CIndigo(), 0.95f));
    DrawRectangle((int)modal.x + 2, (int)(modal.y + headerH), (int)modal.width - 4, 2, accent);
    const char* banner = passed ? "LEVEL 1.1 // MISSION COMPLETE" : "LEVEL 1.1 // MISSION FAILED";
    DrawFitCentered(fm, banner, cx, (int)(modal.y + 16.0f * sy), 16, (int)modal.width - 32, passed ? CLime() : CRedSoft());

    // Animated 3-Star row (stars calculated & revealed only on result screen)
    float starY = modal.y + 108.0f * sy;
    float starSpacing = 114.0f;

    for (int s = 0; s < 3; s++)
    {
        bool earned = (s < stars);
        float starProgress = EaseOutBack((animT - (0.14f + (float)s * 0.15f)) / 0.34f);
        float pulse = earned ? (1.0f + 0.05f * sinf(elapsed * 4.2f + (float)s)) : 1.0f;
        float baseR = ((s == 1) ? 33.0f : 27.0f) * sy;
        float r = baseR * starProgress * pulse;
        float sx = cx + (float)(s - 1) * starSpacing;
        float rot = earned ? (elapsed * 18.0f + (float)s * 30.0f) : 0.0f;

        if (r > 1.0f)
        {
            if (earned)
            {
                DrawPoly(Vector2{ sx, starY }, 6, r + 6.0f, rot, Theme::withAlpha(CGold(), 0.20f));
                DrawPoly(Vector2{ sx, starY }, 6, r, rot, Theme::mix(CIndigo(), CGold(), 0.42f));
                DrawPolyLinesEx(Vector2{ sx, starY }, 6, r, rot, 2.5f, CGold());
            }
            else
            {
                DrawPoly(Vector2{ sx, starY }, 6, r, 0.0f, Theme::withAlpha(CBg(), 0.95f));
                DrawPolyLinesEx(Vector2{ sx, starY }, 6, r, 0.0f, 1.5f,
                    passed ? Theme::withAlpha(CViolet(), 0.55f) : Theme::withAlpha(CRed(), 0.45f));
            }

            const char* sLbl = earned ? "STAR" : (passed ? "EMPTY" : "LOST");
            DrawTxt(fm, sLbl, (int)(sx - MeasureTxt(fm, sLbl, 11) * 0.5f), (int)starY - 5, 11,
                earned ? CGold() : (passed ? CMuted() : CAccent()));
        }
    }

    // Outcome Title & Subtitle strictly bounded inside modal width
    int textMaxW = (int)modal.width - 40;
    const char* outcomeTitle = passed ? "NETWORK REPRESENTATIONS VERIFIED" : "TOO MANY MISTAKES - LEVEL FAILED";
    DrawFitCentered(fm, outcomeTitle, cx, (int)(modal.y + 158.0f * sy), 19, textMaxW, accent);

    const char* outcomeSub = passed
        ? TextFormat("Earned %d of 3 Stars with %d mistake%s.", stars, mistakes, mistakes == 1 ? "" : "s")
        : TextFormat("Reached %d of %d mistakes. Replay to try again.", mistakes, MAX_MISTAKES);
    DrawFitCentered(fm, outcomeSub, cx, (int)(modal.y + 186.0f * sy), 14, textMaxW, CText());

    // 2x2 Stat Grid inside the tall rectangle
    int animFirstTry = (int)roundf((float)firstTryCount * countT);
    int animAcc = (int)roundf((float)accuracy * countT);
    float animSecs = finishTimeSeconds * countT;

    const char* cardTitles[4] = { "FIRST-TRY SOLVED", "MISTAKES", "ACCURACY", "TIME TAKEN" };
    char cardValues[4][32];
    snprintf(cardValues[0], sizeof(cardValues[0]), "%d / %d", animFirstTry, QUESTION_COUNT);
    snprintf(cardValues[1], sizeof(cardValues[1]), "%d / %d", mistakes, MAX_MISTAKES);
    snprintf(cardValues[2], sizeof(cardValues[2]), "%d%%", animAcc);
    snprintf(cardValues[3], sizeof(cardValues[3]), "%.1fs", animSecs);

    float padX = 28.0f;
    float gridGapX = 14.0f;
    float gridGapY = 12.0f * sy;
    float cardW = (modal.width - padX * 2.0f - gridGapX) * 0.5f;
    float cardH = 66.0f * sy;
    float gridTop = modal.y + 222.0f * sy;
    Vector2 mouse = GetMousePosition();

    for (int i = 0; i < 4; i++)
    {
        int col = i % 2;
        int row = i / 2;
        Rectangle card = Rectangle{
            modal.x + padX + (float)col * (cardW + gridGapX),
            gridTop + (float)row * (cardH + gridGapY),
            cardW,
            cardH
        };
        bool isMistakeCardFail = (i == 1 && !passed);
        bool cardHover = CheckCollisionPointRec(mouse, card);

        Color cardFill = isMistakeCardFail
            ? Theme::withAlpha(CRed(), cardHover ? 0.24f : 0.16f)
            : Theme::withAlpha(CViolet(), cardHover ? 0.28f : 0.18f);
        Color cardBorder = isMistakeCardFail ? CRed() : Theme::withAlpha(CRed(), 0.65f);

        DrawRectangleRounded(card, 0.14f, 6, cardFill);
        DrawRectangleRoundedLinesEx(card, 0.14f, 6, 1.5f, cardBorder);

        float cardCx = card.x + card.width * 0.5f;
        DrawFitCentered(fm, cardTitles[i], cardCx, (int)(card.y + 10.0f * sy), 12, (int)card.width - 14, CAccent());
        DrawFitCentered(fm, cardValues[i], cardCx, (int)(card.y + 33.0f * sy), 20, (int)card.width - 14,
            isMistakeCardFail ? CRedSoft() : WHITE);
    }

    // Star rating rules line inside card
    const char* formula = "0 Mistakes = 3 Stars  |  1 = 2 Stars  |  2 = 1 Star  |  3 = Fail";
    DrawFitCentered(fm, formula, cx, (int)(modal.y + 382.0f * sy), 12, textMaxW, CMuted());

    // Action Buttons strictly bounded inside the bottom of the tall modal
    auto drawModalButton = [&](Rectangle btn, const char* label, Color baseCol, Color borderCol, int fontSize)
        {
            bool hover = CheckCollisionPointRec(mouse, btn);
            float lift = hover ? -1.5f : 0.0f;
            Rectangle r = Rectangle{ btn.x, btn.y + lift, btn.width, btn.height };

            Color fill = Theme::mix(CIndigo(), baseCol, hover ? 0.42f : 0.24f);
            Color line = hover ? WHITE : borderCol;

            DrawRectangleRounded(r, 0.16f, 6, fill);
            DrawRectangleRoundedLinesEx(r, 0.16f, 6, hover ? 2.2f : 1.5f, line);
            DrawFitCentered(fm, label, r.x + r.width * 0.5f, (int)(r.y + (r.height - (float)fontSize) * 0.5f),
                fontSize, (int)r.width - 16, WHITE);
        };

    if (passed)
    {
        drawModalButton(resultActionRect(workspace, 0), "NEXT LEVEL (ENTER)", CLime(), CLime(), 15);
        drawModalButton(resultActionRect(workspace, 1), "REPLAY (R)", CRed(), CRed(), 14);
        drawModalButton(resultActionRect(workspace, 2), "BACK (ESC)", CViolet(), CRedSoft(), 14);
    }
    else
    {
        drawModalButton(resultActionRect(workspace, 1), "REPLAY MISSION (R)", CRed(), CRed(), 15);
        drawModalButton(resultActionRect(workspace, 2), "BACK TO LEVELS (ESC)", CViolet(), CRedSoft(), 14);
    }
}

bool GraphRepresentationMission::overridesGraphView() const
{
    return stage == STAGE_ADJ_LIST || stage == STAGE_MATRIX || stage == STAGE_EDGE_LIST;
}

bool GraphRepresentationMission::isQuizVisible() const { return quizVisible; }
bool GraphRepresentationMission::isResultScreenActive() const { return showingResult && completed; }

void GraphRepresentationMission::drawView(const FontManager* fm, const LevelData* data, Rectangle graphArea) const
{
    syncQuizWithLevel(data);
    if (data == 0) return;
    if (stage == STAGE_ADJ_LIST) drawAdjacencyList(fm, data, graphArea);
    else if (stage == STAGE_MATRIX) drawAdjacencyMatrix(fm, data, graphArea);
    else if (stage == STAGE_EDGE_LIST) drawEdgeList(fm, data, graphArea);
}

void GraphRepresentationMission::drawGraphHint(const FontManager* fm, Rectangle graphArea) const
{
    DrawFooterNote(fm, graphArea,
        "CITY NETWORK: Inspect the locations and weighted two-way streets above",
        quizVisible ? "Side-by-side Quiz active! Click any location to inspect its degree, or switch tabs below to check lists."
        : "Click any location to inspect its degree and neighbours, press STEP for Demo Mode, or press QUIZ!");
}

void GraphRepresentationMission::drawRightPanelInfo(const FontManager* fm, const LevelData* data, Rectangle rightPanel) const
{
    syncQuizWithLevel(data);
    if (quizVisible)
    {
        drawQuizSidePanel(fm, rightPanel);
        return;
    }

    int px = (int)rightPanel.x, py = (int)rightPanel.y, pw = (int)rightPanel.width;
    DrawRectangle((int)(rightPanel.x + 22.0f), py + 64, 7, 7, CAccent());
    DrawTxt(fm, "MISSION OBJECTIVE", px + 38, py + 60, 14, CRed());
    DrawLine(px + 22, py + 81, px + pw - 22, py + 81, Theme::withAlpha(CRed(), 0.75f));

    const char* stageTitle = "STAGE 1: CITY NETWORK";
    const char* stageGuide = "Click any location to inspect its connected streets, or press STEP to compare graph representations.";
    if (stage == STAGE_ADJ_LIST) { stageTitle = "STAGE 2: ADJACENCY LIST"; stageGuide = "Stores each location's neighbours and weights in linear space."; }
    else if (stage == STAGE_MATRIX) { stageTitle = "STAGE 3: ADJACENCY MATRIX"; stageGuide = "Symmetric grid with constant-time edge lookup; '-' marks absent edges."; }
    else if (stage == STAGE_EDGE_LIST) { stageTitle = "STAGE 4: EDGE LIST"; stageGuide = "Stores each undirected street once as (from, to, weight)."; }

    DrawTxt(fm, stageTitle, px + 22, py + 92, 13, CRedSoft());
    DrawWrap(fm, stageGuide, px + 22, py + 114, pw - 44, 13, 17, 5, WHITE);

    DrawRectangle((int)(rightPanel.x + 22.0f), py + 216, 7, 7, CAccent());
    DrawTxt(fm, "NETWORK TELEMETRY", px + 38, py + 212, 14, CRed());
    DrawLine(px + 22, py + 233, px + pw - 22, py + 233, Theme::withAlpha(CRed(), 0.75f));

    if (data == 0) return;
    DrawTxt(fm, TextFormat("LOCATIONS: %d   STREETS: %d", data->graph.vertexCount, data->graph.edgeCount),
        px + 22, py + 244, 12, CLime());

    if (selectedVertex >= 0 && selectedVertex < data->graph.vertexCount)
    {
        int vid = data->graph.vertices[selectedVertex].id;
        int deg = 0;
        for (int e = 0; e < data->graph.edgeCount; e++)
            if (data->graph.edges[e].from == vid || data->graph.edges[e].to == vid) deg++;
        DrawFit(fm, TextFormat("SELECTED %s: degree %d (%d street%s)",
            NodeLabel(data->graph.vertices[selectedVertex]), deg, deg, deg == 1 ? "" : "s"),
            px + 22, py + 266, 12, pw - 44, CAccent());
    }
    else
    {
        DrawTxt(fm, "DEMO MODE: Press STEP to compare views", px + 22, py + 266, 12, CRedSoft());
    }
    DrawTxt(fm, "Press QUIZ to open the side-by-side quiz", px + 22, py + 288, 12, CMuted());
}

int GraphRepresentationMission::getStage() const { return stage; }
int GraphRepresentationMission::getSelectedVertex() const { return selectedVertex; }
int GraphRepresentationMission::getMistakes() const { return mistakes; }

int GraphRepresentationMission::getStars() const
{
    if (mistakes == 0) return 3;
    if (mistakes == 1) return 2;
    if (mistakes == 2) return 1;
    return 0;
}

int GraphRepresentationMission::getAccuracyPercent() const
{
    int attempts = QUESTION_COUNT + mistakes;
    if (attempts <= 0) return 100;
    return (QUESTION_COUNT * 100) / attempts;
}

bool GraphRepresentationMission::isCompleted() const { return completed && getStars() > 0; }

const char* GraphRepresentationMission::getStageLabel(int index) const
{
    const char* labels[5] = { "CITY GRAPH", "ADJACENCY LIST", "ADJACENCY MATRIX", "EDGE LIST", "5-QUESTION QUIZ" };
    if (index < 0) index = 0;
    if (index > 4) index = 4;
    return labels[index];
}

const char* GraphRepresentationMission::getTimelineLabel(int index) const
{
    const char* labels[5] = { "1. CITY GRAPH", "2. ADJACENCY LIST", "3. ADJACENCY MATRIX", "4. EDGE LIST", "5. 5-QUESTION QUIZ" };
    if (index < 0) index = 0;
    if (index > 4) index = 4;
    return labels[index];
}