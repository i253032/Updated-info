#include "LevelLoader.h"
#include "raylib.h"
#include <iostream>
#include <cstring>
#include <cstdio>
#include <cstdlib>

using namespace std;

// ---------------- small JSON reader ----------------

struct JsonType
{
    static const int OBJECT = 1;
    static const int ARRAY = 2;
    static const int STRING = 3;
    static const int NUMBER = 4;
    static const int BOOLEAN = 5;
    static const int NOTHING = 6;
};

struct JsonLimits
{
    static const int MAX_NODES = 1024;
    static const int MAX_DEPTH = 16;
};

struct JsonNode
{
    int type;
    char key[LevelLimits::LABEL_SIZE];
    char text[LevelLimits::TEXT_SIZE];
    double number;
    bool flag;
    int firstChild;
    int next;
};

struct JsonDoc
{
    JsonNode nodes[JsonLimits::MAX_NODES];
    int count;
    const char* pos;
};

// safe replacement for strcpy: never writes past the end of the buffer
static void copyText(char* out, const char* source, int size)
{
    int i = 0;
    while (i < size - 1 && source[i] != '\0')
    {
        out[i] = source[i];
        i++;
    }
    out[i] = '\0';
}

static void skipSpace(JsonDoc& doc)
{
    while (*doc.pos == ' ' || *doc.pos == '\n' || *doc.pos == '\r' || *doc.pos == '\t')
    {
        doc.pos++;
    }
}

static bool readString(JsonDoc& doc, char* out, int size)
{
    if (*doc.pos != '"')
    {
        return false;
    }
    doc.pos++;

    int length = 0;
    while (*doc.pos != '"')
    {
        char c = *doc.pos;

        if ((unsigned char)c < 32)
        {
            return false; // also catches end of file
        }

        if (c == '\\')
        {
            doc.pos++;
            c = *doc.pos;
            if (c == 'n') c = '\n';
            else if (c == 't') c = '\t';
            else if (c != '"' && c != '\\' && c != '/') return false;
        }

        if (length >= size - 1)
        {
            return false; // too long for the buffer
        }

        out[length++] = c;
        doc.pos++;
    }

    out[length] = '\0';
    doc.pos++;
    return true;
}

static bool isDigit(char c)
{
    return c >= '0' && c <= '9';
}

static bool readNumber(JsonDoc& doc, double& out)
{
    const char* p = doc.pos;

    if (*p == '-') p++;
    if (!isDigit(*p)) return false;
    if (*p == '0') p++;
    else while (isDigit(*p)) p++;

    if (*p == '.')
    {
        p++;
        if (!isDigit(*p)) return false;
        while (isDigit(*p)) p++;
    }

    if (*p == 'e' || *p == 'E')
    {
        p++;
        if (*p == '+' || *p == '-') p++;
        if (!isDigit(*p)) return false;
        while (isDigit(*p)) p++;
    }

    out = atof(doc.pos);
    doc.pos = p;
    return true;
}

// returns the index of the new node, or -1 on error
static int readValue(JsonDoc& doc, int depth)
{
    if (depth > JsonLimits::MAX_DEPTH || doc.count >= JsonLimits::MAX_NODES)
    {
        return -1;
    }

    int index = doc.count++;
    JsonNode& node = doc.nodes[index];
    node.key[0] = '\0';
    node.text[0] = '\0';
    node.number = 0;
    node.flag = false;
    node.firstChild = -1;
    node.next = -1;

    skipSpace(doc);
    char c = *doc.pos;

    if (c == '{' || c == '[')
    {
        bool isObject = (c == '{');
        char closing = isObject ? '}' : ']';
        node.type = isObject ? JsonType::OBJECT : JsonType::ARRAY;
        doc.pos++;
        skipSpace(doc);

        if (*doc.pos == closing)
        {
            doc.pos++;
            return index;
        }

        int last = -1;
        while (true)
        {
            char key[LevelLimits::LABEL_SIZE] = {};

            if (isObject)
            {
                skipSpace(doc);
                if (!readString(doc, key, LevelLimits::LABEL_SIZE)) return -1;
                skipSpace(doc);
                if (*doc.pos != ':') return -1;
                doc.pos++;
            }

            int child = readValue(doc, depth + 1);
            if (child == -1) return -1;
            copyText(doc.nodes[child].key, key, LevelLimits::LABEL_SIZE);

            if (last == -1) node.firstChild = child;
            else doc.nodes[last].next = child;
            last = child;

            skipSpace(doc);
            if (*doc.pos == ',')
            {
                doc.pos++;
                continue;
            }
            if (*doc.pos != closing) return -1;
            doc.pos++;
            return index;
        }
    }

    if (c == '"')
    {
        node.type = JsonType::STRING;
        return readString(doc, node.text, LevelLimits::TEXT_SIZE) ? index : -1;
    }

    if (strncmp(doc.pos, "true", 4) == 0)
    {
        node.type = JsonType::BOOLEAN;
        node.flag = true;
        doc.pos += 4;
        return index;
    }

    if (strncmp(doc.pos, "false", 5) == 0)
    {
        node.type = JsonType::BOOLEAN;
        doc.pos += 5;
        return index;
    }

    if (strncmp(doc.pos, "null", 4) == 0)
    {
        node.type = JsonType::NOTHING;
        doc.pos += 4;
        return index;
    }

    node.type = JsonType::NUMBER;
    return readNumber(doc, node.number) ? index : -1;
}

// ---------------- field helpers ----------------

static bool fail(char* error, int size, const char* message)
{
    snprintf(error, size, "%s", message);
    return false;
}

static int findField(const JsonDoc& doc, int object, const char* key, int type)
{
    if (object < 0 || doc.nodes[object].type != JsonType::OBJECT) return -1;

    for (int i = doc.nodes[object].firstChild; i != -1; i = doc.nodes[i].next)
    {
        if (strcmp(doc.nodes[i].key, key) == 0)
        {
            return doc.nodes[i].type == type ? i : -1;
        }
    }
    return -1;
}

static bool getInt(const JsonDoc& doc, int object, const char* key, int& out)
{
    int i = findField(doc, object, key, JsonType::NUMBER);
    if (i == -1) return false;

    double value = doc.nodes[i].number;
    if (!(value >= -1000000 && value <= 1000000)) return false;
    if (value != (double)(int)value) return false;

    out = (int)value;
    return true;
}

static bool getText(const JsonDoc& doc, int object, const char* key, char* out, int size)
{
    int i = findField(doc, object, key, JsonType::STRING);
    if (i == -1 || (int)strlen(doc.nodes[i].text) >= size || doc.nodes[i].text[0] == '\0') return false;

    copyText(out, doc.nodes[i].text, size);
    return true;
}

static int vertexIndex(const LevelData& data, int id)
{
    for (int i = 0; i < data.vertexCount; i++)
    {
        if (data.vertices[i].id == id) return i;
    }
    return -1;
}

static int findRoot(int* parent, int i)
{
    while (parent[i] != i) i = parent[i];
    return i;
}

// ---------------- level checks ----------------

static bool readGraph(const JsonDoc& doc, int root, LevelData& out, char* error, int size)
{
    int graph = findField(doc, root, "graph", JsonType::OBJECT);
    if (graph == -1) return fail(error, size, "Missing graph.");

    int directed = findField(doc, graph, "directed", JsonType::BOOLEAN);
    if (directed == -1 || doc.nodes[directed].flag) return fail(error, size, "Act 1 graph must be undirected.");

    int vertices = findField(doc, graph, "vertices", JsonType::ARRAY);
    int edges = findField(doc, graph, "edges", JsonType::ARRAY);
    if (vertices == -1 || edges == -1) return fail(error, size, "Missing vertices or edges.");

    for (int i = doc.nodes[vertices].firstChild; i != -1; i = doc.nodes[i].next)
    {
        if (out.vertexCount >= LevelLimits::MAX_VERTICES) return fail(error, size, "Too many vertices.");

        LevelVertex v = {};
        int x = 0;
        int y = 0;
        if (!getInt(doc, i, "id", v.id) || !getText(doc, i, "label", v.label, LevelLimits::LABEL_SIZE) ||
            !getInt(doc, i, "x", x) || !getInt(doc, i, "y", y))
        {
            return fail(error, size, "Vertex has a missing or invalid field.");
        }
        if (v.id < 0 || x < 0 || y < 0 || x > 4000 || y > 4000) return fail(error, size, "Vertex value out of range.");
        if (vertexIndex(out, v.id) != -1) return fail(error, size, "Duplicate vertex ID.");

        v.x = (float)x;
        v.y = (float)y;
        out.vertices[out.vertexCount++] = v;
    }

    if (out.vertexCount == 0) return fail(error, size, "Graph is empty.");

    for (int i = doc.nodes[edges].firstChild; i != -1; i = doc.nodes[i].next)
    {
        if (out.edgeCount >= LevelLimits::MAX_EDGES) return fail(error, size, "Too many edges.");

        LevelEdge e = {};
        int flag = findField(doc, i, "directed", JsonType::BOOLEAN);
        if (!getInt(doc, i, "id", e.id) || !getInt(doc, i, "from", e.from) || !getInt(doc, i, "to", e.to) ||
            !getInt(doc, i, "weight", e.weight) || !getInt(doc, i, "capacity", e.capacity) || flag == -1)
        {
            return fail(error, size, "Edge has a missing or invalid field.");
        }
        e.directed = doc.nodes[flag].flag;

        if (e.directed) return fail(error, size, "Directed edges are not allowed in Act 1.");
        if (e.id < 0 || e.weight < 0 || e.capacity < 0) return fail(error, size, "Edge value out of range.");
        if (vertexIndex(out, e.from) == -1 || vertexIndex(out, e.to) == -1)
        {
            return fail(error, size, "Edge refers to a vertex that does not exist.");
        }
        if (e.from == e.to) return fail(error, size, "Self-loop edge is not allowed.");

        for (int j = 0; j < out.edgeCount; j++)
        {
            const LevelEdge& other = out.edges[j];
            if (other.id == e.id) return fail(error, size, "Duplicate edge ID.");
            if ((other.from == e.from && other.to == e.to) || (other.from == e.to && other.to == e.from))
            {
                return fail(error, size, "Two edges join the same pair of vertices.");
            }
        }
        out.edges[out.edgeCount++] = e;
    }

    return true;
}

static bool checkDegrees(const JsonDoc& doc, int reference, const LevelData& data, char* error, int size)
{
    int list = findField(doc, reference, "degrees", JsonType::ARRAY);
    if (list == -1) return fail(error, size, "Missing reference degrees.");

    for (int i = doc.nodes[list].firstChild; i != -1; i = doc.nodes[i].next)
    {
        int id = 0;
        int expected = 0;
        if (!getInt(doc, i, "vertex", id) || !getInt(doc, i, "degree", expected) || vertexIndex(data, id) == -1)
        {
            return fail(error, size, "Invalid reference degree entry.");
        }

        int degree = 0;
        for (int j = 0; j < data.edgeCount; j++)
        {
            if (data.edges[j].from == id || data.edges[j].to == id) degree++;
        }
        if (degree != expected) return fail(error, size, "Reference degree does not match the graph.");
    }
    return true;
}

static bool checkTraversal(const JsonDoc& doc, int root, int reference, LevelData& data, char* error, int size)
{
    int settings = findField(doc, root, "settings", JsonType::OBJECT);
    if (!getInt(doc, settings, "startVertex", data.startVertex) || vertexIndex(data, data.startVertex) == -1)
    {
        return fail(error, size, "Missing or invalid start vertex.");
    }

    // count components and detect a cycle by joining the ends of each edge
    int parent[LevelLimits::MAX_VERTICES] = {};
    for (int i = 0; i < data.vertexCount; i++) parent[i] = i;

    int components = data.vertexCount;
    bool cycle = false;
    for (int i = 0; i < data.edgeCount; i++)
    {
        int a = findRoot(parent, vertexIndex(data, data.edges[i].from));
        int b = findRoot(parent, vertexIndex(data, data.edges[i].to));
        if (a == b)
        {
            cycle = true;
        }
        else
        {
            parent[a] = b;
            components--;
        }
    }

    int expected = 0;
    int flag = findField(doc, reference, "hasCycle", JsonType::BOOLEAN);
    if (!getInt(doc, reference, "componentCount", expected) || flag == -1)
    {
        return fail(error, size, "Missing traversal reference data.");
    }
    if (expected != components || doc.nodes[flag].flag != cycle)
    {
        return fail(error, size, "Traversal reference data does not match the graph.");
    }
    return true;
}

static bool readLevel(JsonDoc& doc, int act, int level, LevelData& out, char* error, int size)
{
    int root = readValue(doc, 0);
    if (root == -1) return fail(error, size, "Invalid JSON, or the file exceeds loader limits.");
    skipSpace(doc);
    if (*doc.pos != '\0') return fail(error, size, "Unexpected text after the JSON.");

    int version = 0;
    if (!getInt(doc, root, "schemaVersion", version) || version != 1) return fail(error, size, "Wrong schema version.");

    if (!getInt(doc, root, "act", out.act) || !getInt(doc, root, "level", out.level) ||
        out.act != act || out.level != level)
    {
        return fail(error, size, "File belongs to a different act or level.");
    }

    if (!getText(doc, root, "title", out.title, LevelLimits::TEXT_SIZE) ||
        !getText(doc, root, "mission", out.mission, LevelLimits::TEXT_SIZE))
    {
        return fail(error, size, "Missing title or mission.");
    }

    if (!readGraph(doc, root, out, error, size)) return false;

    int reference = findField(doc, root, "reference", JsonType::OBJECT);
    if (level == 1) return checkDegrees(doc, reference, out, error, size);
    return checkTraversal(doc, root, reference, out, error, size);
}

bool loadLevel(int act, int level, LevelData& out, char* error, int errorSize)
{
    out.vertexCount = 0;
    out.edgeCount = 0;
    out.startVertex = -1;
    snprintf(error, errorSize, "%s", "");

    if (act != 1 || (level != 1 && level != 2)) return fail(error, errorSize, "Only Act 1 levels are available.");

    char path[64];
    snprintf(path, sizeof(path), "data/levels/act%d_level%d.json", act, level);

    bool ok = false;
    char* text = FileExists(path) ? LoadFileText(path) : nullptr;

    if (text == nullptr)
    {
        fail(error, errorSize, "Level file is missing or unreadable.");
    }
    else
    {
        JsonDoc* doc = new JsonDoc;
        doc->count = 0;
        doc->pos = text;
        ok = readLevel(*doc, act, level, out, error, errorSize);
        delete doc;
        UnloadFileText(text);
    }

    if (!ok) cout << path << ": " << error << endl;
    return ok;
}