#include "LevelManager.h"

#include "raylib.h"
#include <cstdlib>
#include <cstring>
#include <string>
#include <fstream>

LevelManager::LevelManager()
{
    actCount = 0;
    totalLevelCount = 0;
    dataLoaded = false;
    lastPlayedAct = 1;
    lastPlayedLevel = 1;
    hasSavedProgress = false;
}

int LevelManager::SkipWhitespace(const char* json, int position)
{
    if (json == 0 || position < 0)
        return position;

    while (json[position] == ' ' || json[position] == '\n' ||
        json[position] == '\r' || json[position] == '\t')
    {
        position++;
    }

    return position;
}

int LevelManager::FindKeyPosition(const char* json, const char* key, int startPosition)
{
    if (json == 0 || key == 0)
        return -1;

    std::string searchKey = "\"";
    searchKey += key;
    searchKey += "\"";

    int jsonLength = (int)std::strlen(json);
    int keyLength = (int)searchKey.length();

    for (int i = startPosition; i <= jsonLength - keyLength; i++)
    {
        if (std::strncmp(json + i, searchKey.c_str(), keyLength) == 0)
        {
            int position = SkipWhitespace(json, i + keyLength);
            if (json[position] == ':')
                return SkipWhitespace(json, position + 1);
        }
    }

    return -1;
}

int LevelManager::FindMatchingCharacter(const char* json, int startPosition, char openChar, char closeChar)
{
    if (json == 0 || json[startPosition] != openChar)
        return -1;

    int depth = 0;
    bool insideString = false;
    bool escaped = false;

    for (int i = startPosition; json[i] != '\0'; i++)
    {
        char current = json[i];

        if (insideString)
        {
            if (escaped)
                escaped = false;
            else if (current == '\\')
                escaped = true;
            else if (current == '"')
                insideString = false;
            continue;
        }

        if (current == '"')
            insideString = true;
        else if (current == openChar)
            depth++;
        else if (current == closeChar)
        {
            depth--;
            if (depth == 0)
                return i;
        }
    }

    return -1;
}

std::string LevelManager::ReadStringValue(const char* json, int startPosition, int& nextPosition)
{
    nextPosition = startPosition;

    if (json == 0 || startPosition < 0)
        return "";

    int position = SkipWhitespace(json, startPosition);
    if (json[position] != '"')
        return "";

    position++;
    std::string result;

    while (json[position] != '\0' && json[position] != '"')
    {
        if (json[position] == '\\' && json[position + 1] != '\0')
        {
            position++;
            switch (json[position])
            {
            case 'n': result += '\n'; break;
            case 'r': result += '\r'; break;
            case 't': result += '\t'; break;
            case '"': result += '"'; break;
            case '\\': result += '\\'; break;
            case '/': result += '/'; break;
            default: result += json[position]; break;
            }
        }
        else
        {
            result += json[position];
        }
        position++;
    }

    if (json[position] == '"')
        position++;

    nextPosition = position;
    return result;
}

int LevelManager::ReadIntegerValue(const char* json, int startPosition, int& nextPosition)
{
    nextPosition = startPosition;
    if (json == 0)
        return 0;

    int position = SkipWhitespace(json, startPosition);
    char* endPointer = 0;
    long value = std::strtol(json + position, &endPointer, 10);

    if (endPointer == json + position)
        return 0;

    nextPosition = (int)(endPointer - json);
    return (int)value;
}

float LevelManager::ReadFloatValue(const char* json, int startPosition, int& nextPosition)
{
    nextPosition = startPosition;
    if (json == 0)
        return 0.0f;

    int position = SkipWhitespace(json, startPosition);
    char* endPointer = 0;
    float value = std::strtof(json + position, &endPointer);

    if (endPointer == json + position)
        return 0.0f;

    nextPosition = (int)(endPointer - json);
    return value;
}

bool LevelManager::ReadBooleanValue(const char* json, int startPosition, int& nextPosition)
{
    nextPosition = startPosition;
    if (json == 0)
        return false;

    int position = SkipWhitespace(json, startPosition);

    if (std::strncmp(json + position, "true", 4) == 0)
    {
        nextPosition = position + 4;
        return true;
    }

    if (std::strncmp(json + position, "false", 5) == 0)
    {
        nextPosition = position + 5;
        return false;
    }

    return false;
}

bool LevelManager::ParseGraph(const char* json, int graphStart, int graphEnd, LevelGraphData& graph)
{
    if (json == 0 || graphStart < 0 || graphEnd <= graphStart)
        return false;

    int position = FindKeyPosition(json, "vertexCount", graphStart);
    int nextPosition = 0;
    if (position >= 0 && position < graphEnd)
        graph.vertexCount = ReadIntegerValue(json, position, nextPosition);

    position = FindKeyPosition(json, "edgeCount", graphStart);
    if (position >= 0 && position < graphEnd)
        graph.edgeCount = ReadIntegerValue(json, position, nextPosition);

    position = FindKeyPosition(json, "directed", graphStart);
    if (position >= 0 && position < graphEnd)
        graph.directed = ReadBooleanValue(json, position, nextPosition);

    if (graph.vertexCount < 0 || graph.vertexCount > 20 ||
        graph.edgeCount < 0 || graph.edgeCount > 40)
        return false;

    int verticesPosition = FindKeyPosition(json, "vertices", graphStart);
    if (verticesPosition >= 0 && verticesPosition < graphEnd && json[verticesPosition] == '[')
    {
        int arrayEnd = FindMatchingCharacter(json, verticesPosition, '[', ']');
        if (arrayEnd < 0 || arrayEnd > graphEnd)
            return false;

        int itemPosition = verticesPosition + 1;
        int count = 0;

        while (itemPosition < arrayEnd && count < 20)
        {
            itemPosition = SkipWhitespace(json, itemPosition);
            if (json[itemPosition] == ',')
            {
                itemPosition++;
                continue;
            }
            if (json[itemPosition] == ']')
                break;

            if (json[itemPosition] != '{')
                return false;

            int itemEnd = FindMatchingCharacter(json, itemPosition, '{', '}');
            if (itemEnd < 0 || itemEnd > arrayEnd)
                return false;

            LevelVertexData& vertex = graph.vertices[count];

            int field = FindKeyPosition(json, "id", itemPosition);
            if (field >= 0 && field < itemEnd)
                vertex.id = ReadIntegerValue(json, field, nextPosition);

            field = FindKeyPosition(json, "label", itemPosition);
            if (field >= 0 && field < itemEnd)
                vertex.label = ReadStringValue(json, field, nextPosition);

            field = FindKeyPosition(json, "x", itemPosition);
            if (field >= 0 && field < itemEnd)
                vertex.x = ReadFloatValue(json, field, nextPosition);

            field = FindKeyPosition(json, "y", itemPosition);
            if (field >= 0 && field < itemEnd)
                vertex.y = ReadFloatValue(json, field, nextPosition);

            count++;
            itemPosition = itemEnd + 1;
        }

        graph.vertexCount = count;
    }

    int edgesPosition = FindKeyPosition(json, "edges", graphStart);
    if (edgesPosition >= 0 && edgesPosition < graphEnd && json[edgesPosition] == '[')
    {
        int arrayEnd = FindMatchingCharacter(json, edgesPosition, '[', ']');
        if (arrayEnd < 0 || arrayEnd > graphEnd)
            return false;

        int itemPosition = edgesPosition + 1;
        int count = 0;

        while (itemPosition < arrayEnd && count < 40)
        {
            itemPosition = SkipWhitespace(json, itemPosition);
            if (json[itemPosition] == ',')
            {
                itemPosition++;
                continue;
            }
            if (json[itemPosition] == ']')
                break;

            if (json[itemPosition] != '{')
                return false;

            int itemEnd = FindMatchingCharacter(json, itemPosition, '{', '}');
            if (itemEnd < 0 || itemEnd > arrayEnd)
                return false;

            LevelEdgeData& edge = graph.edges[count];
            edge.id = count;

            int field = FindKeyPosition(json, "id", itemPosition);
            if (field >= 0 && field < itemEnd)
                edge.id = ReadIntegerValue(json, field, nextPosition);

            field = FindKeyPosition(json, "from", itemPosition);
            if (field >= 0 && field < itemEnd)
                edge.from = ReadIntegerValue(json, field, nextPosition);

            field = FindKeyPosition(json, "to", itemPosition);
            if (field >= 0 && field < itemEnd)
                edge.to = ReadIntegerValue(json, field, nextPosition);

            field = FindKeyPosition(json, "weight", itemPosition);
            if (field >= 0 && field < itemEnd)
                edge.weight = ReadIntegerValue(json, field, nextPosition);

            field = FindKeyPosition(json, "capacity", itemPosition);
            if (field >= 0 && field < itemEnd)
                edge.capacity = ReadIntegerValue(json, field, nextPosition);

            field = FindKeyPosition(json, "directed", itemPosition);
            if (field >= 0 && field < itemEnd)
                edge.directed = ReadBooleanValue(json, field, nextPosition);
            else
                edge.directed = graph.directed;

            count++;
            itemPosition = itemEnd + 1;
        }

        graph.edgeCount = count;
    }

    return true;
}

bool LevelManager::ParseLevel(const char* json, int objectStart, int objectEnd, int actIndex, int levelIndex)
{
    if (actIndex < 0 || actIndex >= 5 || levelIndex < 0 || levelIndex >= 2)
        return false;

    LevelData& level = acts[actIndex].levels[levelIndex];
    int nextPosition = 0;
    int field = FindKeyPosition(json, "levelId", objectStart);

    if (field >= 0 && field < objectEnd)
        level.levelId = ReadIntegerValue(json, field, nextPosition);

    field = FindKeyPosition(json, "levelCode", objectStart);
    if (field >= 0 && field < objectEnd)
        level.levelCode = ReadStringValue(json, field, nextPosition);

    field = FindKeyPosition(json, "title", objectStart);
    if (field >= 0 && field < objectEnd)
        level.title = ReadStringValue(json, field, nextPosition);

    field = FindKeyPosition(json, "algorithm", objectStart);
    if (field >= 0 && field < objectEnd)
        level.algorithm = ReadStringValue(json, field, nextPosition);

    field = FindKeyPosition(json, "description", objectStart);
    if (field >= 0 && field < objectEnd)
        level.description = ReadStringValue(json, field, nextPosition);

    field = FindKeyPosition(json, "objective", objectStart);
    if (field >= 0 && field < objectEnd)
        level.objective = ReadStringValue(json, field, nextPosition);

    field = FindKeyPosition(json, "briefingImage", objectStart);
    if (field >= 0 && field < objectEnd)
        level.briefingImage = ReadStringValue(json, field, nextPosition);

    level.actId = acts[actIndex].actId;

    field = FindKeyPosition(json, "graph", objectStart);
    if (field >= 0 && field < objectEnd && json[field] == '{')
    {
        int graphEnd = FindMatchingCharacter(json, field, '{', '}');
        if (graphEnd < 0 || graphEnd > objectEnd)
            return false;

        if (!ParseGraph(json, field, graphEnd, level.graph))
            return false;
    }

    level.isUnlocked = (actIndex == 0 && levelIndex == 0);
    level.isCompleted = false;
    level.stars = 0;

    return true;
}

bool LevelManager::LoadFromFile(const char* filePath)
{
    if (filePath == 0)
    {
        dataLoaded = false;
        return false;
    }

    char* fileText = LoadFileText(filePath);
    if (fileText == 0)
    {
        dataLoaded = false;
        return false;
    }

    bool result = LoadFromJsonText(fileText);
    UnloadFileText(fileText);
    return result;
}

bool LevelManager::LoadFromJsonText(const char* jsonText)
{
    dataLoaded = false;
    actCount = 0;
    totalLevelCount = 0;

    for (int i = 0; i < 5; i++)
        acts[i] = ActData();

    if (jsonText == 0 || jsonText[0] == '\0')
        return false;

    int actsPosition = FindKeyPosition(jsonText, "acts", 0);
    if (actsPosition < 0 || jsonText[actsPosition] != '[')
        return false;

    int actsEnd = FindMatchingCharacter(jsonText, actsPosition, '[', ']');
    if (actsEnd < 0)
        return false;

    int position = actsPosition + 1;

    while (position < actsEnd && actCount < 5)
    {
        position = SkipWhitespace(jsonText, position);

        if (jsonText[position] == ',')
        {
            position++;
            continue;
        }

        if (jsonText[position] == ']')
            break;

        if (jsonText[position] != '{')
            return false;

        int actEnd = FindMatchingCharacter(jsonText, position, '{', '}');
        if (actEnd < 0 || actEnd > actsEnd)
            return false;

        ActData& act = acts[actCount];
        int nextPosition = 0;

        int field = FindKeyPosition(jsonText, "actId", position);
        if (field >= 0 && field < actEnd)
            act.actId = ReadIntegerValue(jsonText, field, nextPosition);

        field = FindKeyPosition(jsonText, "title", position);
        if (field >= 0 && field < actEnd)
            act.title = ReadStringValue(jsonText, field, nextPosition);

        field = FindKeyPosition(jsonText, "selectImage", position);
        if (field >= 0 && field < actEnd)
            act.selectImage = ReadStringValue(jsonText, field, nextPosition);

        int levelsPosition = FindKeyPosition(jsonText, "levels", position);
        if (levelsPosition < 0 || levelsPosition >= actEnd || jsonText[levelsPosition] != '[')
            return false;

        int levelsEnd = FindMatchingCharacter(jsonText, levelsPosition, '[', ']');
        if (levelsEnd < 0 || levelsEnd > actEnd)
            return false;

        int levelPosition = levelsPosition + 1;
        while (levelPosition < levelsEnd && act.levelCount < 2)
        {
            levelPosition = SkipWhitespace(jsonText, levelPosition);

            if (jsonText[levelPosition] == ',')
            {
                levelPosition++;
                continue;
            }

            if (jsonText[levelPosition] == ']')
                break;

            if (jsonText[levelPosition] != '{')
                return false;

            int levelEnd = FindMatchingCharacter(jsonText, levelPosition, '{', '}');
            if (levelEnd < 0 || levelEnd > levelsEnd)
                return false;

            if (!ParseLevel(jsonText, levelPosition, levelEnd, actCount, act.levelCount))
                return false;

            act.levelCount++;
            totalLevelCount++;
            levelPosition = levelEnd + 1;
        }

        if (act.levelCount != 2)
            return false;

        actCount++;
        position = actEnd + 1;
    }

    if (actCount != 5 || totalLevelCount != 10)
        return false;

    dataLoaded = true;
    return true;
}

bool LevelManager::IsLoaded() const
{
    return dataLoaded;
}

int LevelManager::GetActCount() const
{
    return actCount;
}

int LevelManager::GetTotalLevelCount() const
{
    return totalLevelCount;
}

int LevelManager::GetLevelCountInAct(int actIndex) const
{
    if (!dataLoaded || actIndex < 0 || actIndex >= actCount)
        return 0;

    return acts[actIndex].levelCount;
}

ActData* LevelManager::GetAct(int actIndex)
{
    if (!dataLoaded || actIndex < 0 || actIndex >= actCount)
        return 0;

    return &acts[actIndex];
}

LevelData* LevelManager::GetLevel(int actIndex, int levelIndex)
{
    if (!dataLoaded || actIndex < 0 || actIndex >= actCount)
        return 0;

    if (levelIndex < 0 || levelIndex >= acts[actIndex].levelCount)
        return 0;

    return &acts[actIndex].levels[levelIndex];
}

bool LevelManager::SetLevelUnlocked(int actIndex, int levelIndex, bool unlocked)
{
    LevelData* level = GetLevel(actIndex, levelIndex);
    if (level == 0)
        return false;

    level->isUnlocked = unlocked;
    return true;
}

bool LevelManager::SetLevelCompleted(int actIndex, int levelIndex, int stars)
{
    LevelData* level = GetLevel(actIndex, levelIndex);
    if (level == 0 || stars < 0 || stars > 3)
        return false;

    level->isCompleted = true;
    if (stars > level->stars)
        level->stars = stars;

    if (levelIndex + 1 < acts[actIndex].levelCount)
        acts[actIndex].levels[levelIndex + 1].isUnlocked = true;
    else if (actIndex + 1 < actCount)
        acts[actIndex + 1].levels[0].isUnlocked = true;

    return true;
}

void LevelManager::ResetProgress()
{
    if (!dataLoaded)
        return;
    lastPlayedAct = 1;
    lastPlayedLevel = 1;
    hasSavedProgress = false;

    for (int actIndex = 0; actIndex < actCount; actIndex++)
    {
        for (int levelIndex = 0; levelIndex < acts[actIndex].levelCount; levelIndex++)
        {
            LevelData& level = acts[actIndex].levels[levelIndex];
            level.isUnlocked = (actIndex == 0 && levelIndex == 0);
            level.isCompleted = false;
            level.stars = 0;
        }
    }
}

void LevelManager::SetLastPlayed(int actNumber, int levelNumber)
{
    if (actNumber < 1 || actNumber > actCount || levelNumber < 1 || levelNumber > 2) return;
    lastPlayedAct = actNumber;
    lastPlayedLevel = levelNumber;
    hasSavedProgress = true;
}

int LevelManager::GetLastPlayedAct() const { return lastPlayedAct; }
int LevelManager::GetLastPlayedLevel() const { return lastPlayedLevel; }
bool LevelManager::HasSavedProgress() const { return hasSavedProgress; }

bool LevelManager::IsActUnlocked(int actIndex) const
{
    if (!dataLoaded || actIndex < 0 || actIndex >= actCount) return false;
    return acts[actIndex].levelCount > 0 && acts[actIndex].levels[0].isUnlocked;
}

bool LevelManager::IsLevelUnlocked(int actIndex, int levelIndex) const
{
    if (!dataLoaded || actIndex < 0 || actIndex >= actCount || levelIndex < 0 || levelIndex >= acts[actIndex].levelCount) return false;
    return acts[actIndex].levels[levelIndex].isUnlocked;
}

bool LevelManager::SaveProgress(const char* filePath) const
{
    if (!dataLoaded || filePath == 0) return false;
    std::ofstream out(filePath, std::ios::out | std::ios::trunc);
    if (!out.is_open())
    {
        out.clear(); out.open("../data/save_progress.json", std::ios::out | std::ios::trunc);
    }
    if (!out.is_open())
    {
        out.clear(); out.open("../../data/save_progress.json", std::ios::out | std::ios::trunc);
    }
    if (!out.is_open())
    {
        out.clear(); out.open("../../../data/save_progress.json", std::ios::out | std::ios::trunc);
    }
    if (!out.is_open()) return false;

    out << "{\n  \"lastAct\": " << lastPlayedAct
        << ",\n  \"lastLevel\": " << lastPlayedLevel
        << ",\n  \"completed\": \"";
    for (int a = 0; a < actCount; ++a)
        for (int l = 0; l < acts[a].levelCount; ++l)
            out << (acts[a].levels[l].isCompleted ? '1' : '0');
    out << "\",\n  \"stars\": \"";
    for (int a = 0; a < actCount; ++a)
    {
        for (int l = 0; l < acts[a].levelCount; ++l)
        {
            int s = acts[a].levels[l].stars;
            if (s < 0) s = 0;
            if (s > 3) s = 3;
            out << (char)('0' + s);
        }
    }
    out << "\"\n}\n";
    return out.good();
}

bool LevelManager::LoadProgress(const char* filePath)
{
    if (!dataLoaded || filePath == 0) return false;
    char* raw = LoadFileText(filePath);
    if (!raw) raw = LoadFileText("../data/save_progress.json");
    if (!raw) raw = LoadFileText("../../data/save_progress.json");
    if (!raw) raw = LoadFileText("../../../data/save_progress.json");
    if (!raw) return false;

    int next = 0;
    int savedAct = 1;
    int savedLevel = 1;
    int pos = FindKeyPosition(raw, "lastAct", 0);
    if (pos >= 0) savedAct = ReadIntegerValue(raw, pos, next);
    pos = FindKeyPosition(raw, "lastLevel", 0);
    if (pos >= 0) savedLevel = ReadIntegerValue(raw, pos, next);
    pos = FindKeyPosition(raw, "completed", 0);
    std::string completed;
    if (pos >= 0) completed = ReadStringValue(raw, pos, next);
    pos = FindKeyPosition(raw, "stars", 0);
    std::string starsStr;
    if (pos >= 0) starsStr = ReadStringValue(raw, pos, next);
    UnloadFileText(raw);

    ResetProgress();
    lastPlayedAct = savedAct;
    lastPlayedLevel = savedLevel;
    int index = 0;
    for (int a = 0; a < actCount; ++a)
    {
        for (int l = 0; l < acts[a].levelCount; ++l, ++index)
        {
            if (index < (int)completed.size() && completed[index] == '1')
            {
                int savedStars = 0;
                if (index < (int)starsStr.size() && starsStr[index] >= '0' && starsStr[index] <= '3')
                    savedStars = starsStr[index] - '0';
                SetLevelCompleted(a, l, savedStars);
            }
        }
    }
    if (lastPlayedAct < 1 || lastPlayedAct > actCount) lastPlayedAct = 1;
    if (lastPlayedLevel < 1 || lastPlayedLevel > 2) lastPlayedLevel = 1;
    SetLevelUnlocked(lastPlayedAct - 1, lastPlayedLevel - 1, true);
    hasSavedProgress = true;
    return true;
}