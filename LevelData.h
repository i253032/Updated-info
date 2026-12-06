#pragma once

#include <string>

// Shared limits used by the campaign JSON loader and graph screens.
const int MAX_LEVEL_VERTICES = 20;
const int MAX_LEVEL_EDGES = 40;

struct LevelVertexData
{
    int id;
    std::string label;
    float x;
    float y;

    LevelVertexData() : id(-1), label(""), x(0.0f), y(0.0f) {}
};

struct LevelEdgeData
{
    int id;
    int from;
    int to;
    int weight;
    int capacity;
    bool directed;

    LevelEdgeData()
        : id(-1), from(-1), to(-1), weight(0), capacity(0), directed(false) {
    }
};

struct LevelGraphData
{
    int vertexCount;
    int edgeCount;
    bool directed;
    LevelVertexData vertices[MAX_LEVEL_VERTICES];
    LevelEdgeData edges[MAX_LEVEL_EDGES];

    LevelGraphData() : vertexCount(0), edgeCount(0), directed(false) {}
};

struct LevelData
{
    int actId;
    int levelId;
    std::string levelCode;
    std::string title;
    std::string algorithm;
    std::string description;
    std::string objective;
    std::string briefingImage;
    LevelGraphData graph;
    bool isUnlocked;
    bool isCompleted;
    int stars;

    LevelData()
        : actId(0),
        levelId(0),
        levelCode(""),
        title(""),
        algorithm(""),
        description(""),
        objective(""),
        briefingImage(""),
        isUnlocked(false),
        isCompleted(false),
        stars(0)
    {
    }
};

struct ActData
{
    int actId;
    std::string title;
    std::string selectImage;
    LevelData levels[2];
    int levelCount;

    ActData() : actId(0), title(""), selectImage(""), levelCount(0) {}
};

// Loads one level from the campaign JSON file.
// actNumber and levelNumber are 1-based.
bool LoadLevelData(const char* jsonFilePath, int actNumber, int levelNumber, LevelData& output);

// Resets a level object to safe default values.
void ClearLevelData(LevelData& data);