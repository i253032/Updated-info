#pragma once

struct LevelLimits
{
    static const int MAX_VERTICES = 32;
    static const int MAX_EDGES = 64;
    static const int LABEL_SIZE = 32;
    static const int TEXT_SIZE = 128;
};

struct LevelVertex
{
    int id;
    char label[LevelLimits::LABEL_SIZE];
    float x;
    float y;
};

struct LevelEdge
{
    int id;
    int from;
    int to;
    int weight;
    int capacity;
    bool directed;
};

struct LevelData
{
    int act;
    int level;
    char title[LevelLimits::TEXT_SIZE];
    char mission[LevelLimits::TEXT_SIZE];

    LevelVertex vertices[LevelLimits::MAX_VERTICES];
    int vertexCount;

    LevelEdge edges[LevelLimits::MAX_EDGES];
    int edgeCount;

    int startVertex; // used by level 1.2 only, -1 otherwise
};

// On failure returns false and writes a readable message into error.
// out must only be used when the function returns true.
bool loadLevel(int act, int level, LevelData& out, char* error, int errorSize);