#include "Graph.h"
#include <iostream>

using namespace std;

Graph::Graph()
{
    vertexCount = 0;
    vertexCapacity = 4;
    edgeCount = 0;
    edgeCapacity = 4;

    vertices = new Vertex[vertexCapacity];
    edges = new Edge[edgeCapacity];
    adjacencyList = new LinkedList[vertexCapacity];
    adjacencyMatrix = nullptr;

    initializeAdjacencyMatrix();
}

Graph::Graph(int initVertCap, int initEdgeCap)
{
    vertexCapacity = (initVertCap <= 0) ? 4 : initVertCap;
    edgeCapacity = (initEdgeCap <= 0) ? 4 : initEdgeCap;

    vertexCount = 0;
    edgeCount = 0;

    vertices = new Vertex[vertexCapacity];
    edges = new Edge[edgeCapacity];
    adjacencyList = new LinkedList[vertexCapacity];
    adjacencyMatrix = nullptr;

    initializeAdjacencyMatrix();
}

Graph::Graph(const Graph& other)
{
    vertexCount = other.vertexCount;
    vertexCapacity = other.vertexCapacity;
    edgeCount = other.edgeCount;
    edgeCapacity = other.edgeCapacity;

    vertices = new Vertex[vertexCapacity];
    edges = new Edge[edgeCapacity];
    adjacencyList = new LinkedList[vertexCapacity];
    adjacencyMatrix = new int* [vertexCapacity];

    for (int i = 0; i < vertexCapacity; i++)
    {
        adjacencyMatrix[i] = new int[vertexCapacity];
        for (int j = 0; j < vertexCapacity; j++)
        {
            adjacencyMatrix[i][j] = other.adjacencyMatrix[i][j];
        }
    }

    for (int i = 0; i < vertexCount; i++)
    {
        vertices[i] = other.vertices[i];
        adjacencyList[i] = other.adjacencyList[i];
    }

    for (int i = 0; i < edgeCount; i++)
    {
        edges[i] = other.edges[i];
    }
}

Graph::~Graph()
{
    delete[] vertices;
    delete[] edges;
    delete[] adjacencyList;
    deleteAdjacencyMatrix();

    vertices = nullptr;
    edges = nullptr;
    adjacencyList = nullptr;
    vertexCount = 0;
    vertexCapacity = 0;
    edgeCount = 0;
    edgeCapacity = 0;
}

Graph& Graph::operator=(const Graph& other)
{
    if (this != &other)
    {
        Vertex* nextVerts = new Vertex[other.vertexCapacity];
        Edge* nextEdges = new Edge[other.edgeCapacity];
        LinkedList* nextAdj = new LinkedList[other.vertexCapacity];
        int** nextMat = new int* [other.vertexCapacity];

        for (int i = 0; i < other.vertexCapacity; i++)
        {
            nextMat[i] = new int[other.vertexCapacity];
            for (int j = 0; j < other.vertexCapacity; j++)
            {
                nextMat[i][j] = other.adjacencyMatrix[i][j];
            }
        }

        for (int i = 0; i < other.vertexCount; i++)
        {
            nextVerts[i] = other.vertices[i];
            nextAdj[i] = other.adjacencyList[i];
        }

        for (int i = 0; i < other.edgeCount; i++)
        {
            nextEdges[i] = other.edges[i];
        }

        delete[] vertices;
        delete[] edges;
        delete[] adjacencyList;
        deleteAdjacencyMatrix();

        vertices = nextVerts;
        edges = nextEdges;
        adjacencyList = nextAdj;
        adjacencyMatrix = nextMat;

        vertexCount = other.vertexCount;
        vertexCapacity = other.vertexCapacity;
        edgeCount = other.edgeCount;
        edgeCapacity = other.edgeCapacity;
    }

    return *this;
}

void Graph::deleteAdjacencyMatrix()
{
    if (adjacencyMatrix != nullptr)
    {
        for (int i = 0; i < vertexCapacity; i++)
        {
            delete[] adjacencyMatrix[i];
        }
        delete[] adjacencyMatrix;
        adjacencyMatrix = nullptr;
    }
}

void Graph::initializeAdjacencyMatrix()
{
    adjacencyMatrix = new int* [vertexCapacity];
    for (int i = 0; i < vertexCapacity; i++)
    {
        adjacencyMatrix[i] = new int[vertexCapacity];
        for (int j = 0; j < vertexCapacity; j++)
        {
            adjacencyMatrix[i][j] = 0;
        }
    }
}

bool Graph::resizeVertices(int newCap)
{
    if (newCap <= vertexCapacity)
    {
        return false;
    }

    Vertex* nextVerts = new Vertex[newCap];
    LinkedList* nextAdj = new LinkedList[newCap];

    for (int i = 0; i < vertexCount; i++)
    {
        nextVerts[i] = vertices[i];
        nextAdj[i] = adjacencyList[i];
    }

    int** nextMat = new int* [newCap];
    for (int i = 0; i < newCap; i++)
    {
        nextMat[i] = new int[newCap];
        for (int j = 0; j < newCap; j++)
        {
            nextMat[i][j] = 0;
        }
    }

    for (int i = 0; i < vertexCapacity; i++)
    {
        for (int j = 0; j < vertexCapacity; j++)
        {
            nextMat[i][j] = adjacencyMatrix[i][j];
        }
    }

    deleteAdjacencyMatrix();
    delete[] vertices;
    delete[] adjacencyList;

    vertices = nextVerts;
    adjacencyList = nextAdj;
    adjacencyMatrix = nextMat;
    vertexCapacity = newCap;

    return true;
}

bool Graph::resizeEdges(int newCap)
{
    if (newCap <= edgeCapacity)
    {
        return false;
    }

    Edge* nextEdges = new Edge[newCap];
    for (int i = 0; i < edgeCount; i++)
    {
        nextEdges[i] = edges[i];
    }

    delete[] edges;
    edges = nextEdges;
    edgeCapacity = newCap;

    return true;
}

void Graph::rebuildAdjacencyList()
{
    for (int i = 0; i < vertexCapacity; i++)
    {
        adjacencyList[i].clear();
    }

    for (int i = 0; i < edgeCount; i++)
    {
        int from = edges[i].getFrom();
        int to = edges[i].getTo();
        int fromIdx = findVertexIndexById(from);
        int toIdx = findVertexIndexById(to);

        if (fromIdx != -1 && toIdx != -1)
        {
            adjacencyList[fromIdx].add(to);
            if (!edges[i].isDirected())
            {
                adjacencyList[toIdx].add(from);
            }
        }
    }
}

void Graph::rebuildAdjacencyMatrix()
{
    for (int i = 0; i < vertexCapacity; i++)
    {
        for (int j = 0; j < vertexCapacity; j++)
        {
            adjacencyMatrix[i][j] = 0;
        }
    }

    for (int i = 0; i < edgeCount; i++)
    {
        int fromIdx = findVertexIndexById(edges[i].getFrom());
        int toIdx = findVertexIndexById(edges[i].getTo());

        if (fromIdx != -1 && toIdx != -1)
        {
            adjacencyMatrix[fromIdx][toIdx] = 1;
            if (!edges[i].isDirected())
            {
                adjacencyMatrix[toIdx][fromIdx] = 1;
            }
        }
    }
}

int Graph::findVertexIndexById(int vertexId) const
{
    for (int i = 0; i < vertexCount; i++)
    {
        if (vertices[i].getId() == vertexId)
        {
            return i;
        }
    }
    return -1;
}

int Graph::findEdgeIndexById(int edgeId) const
{
    for (int i = 0; i < edgeCount; i++)
    {
        if (edges[i].getId() == edgeId)
        {
            return i;
        }
    }
    return -1;
}

bool Graph::edgeAlreadyExists(int from, int to, bool directed) const
{
    for (int i = 0; i < edgeCount; i++)
    {
        int exFrom = edges[i].getFrom();
        int exTo = edges[i].getTo();
        bool exDir = edges[i].isDirected();

        if (!exDir || !directed)
        {
            if ((exFrom == from && exTo == to) || (exFrom == to && exTo == from))
            {
                return true;
            }
        }
        else
        {
            if (exFrom == from && exTo == to)
            {
                return true;
            }
        }
    }
    return false;
}

bool Graph::addVertex(int vertexId, const string& label, float x, float y)
{
    if (vertexId < 0 || containsVertex(vertexId))
    {
        return false;
    }

    if (vertexCount >= vertexCapacity)
    {
        if (!resizeVertices(vertexCapacity * 2))
        {
            return false;
        }
    }

    vertices[vertexCount] = Vertex(vertexId, label, x, y);
    vertexCount++;

    return true;
}

bool Graph::addEdge(int edgeId, int from, int to, int weight, int capacity, bool directed)
{
    if (edgeId < 0 || containsEdge(edgeId))
    {
        return false;
    }

    if (!containsVertex(from) || !containsVertex(to) || from == to)
    {
        return false;
    }

    if (capacity < 0 || edgeAlreadyExists(from, to, directed))
    {
        return false;
    }

    int fromIdx = findVertexIndexById(from);
    int toIdx = findVertexIndexById(to);
    if (fromIdx == -1 || toIdx == -1)
    {
        return false;
    }

    if (edgeCount >= edgeCapacity)
    {
        if (!resizeEdges(edgeCapacity * 2))
        {
            return false;
        }
    }

    edges[edgeCount] = Edge(edgeId, from, to, weight, capacity, directed);
    edgeCount++;

    adjacencyList[fromIdx].add(to);
    adjacencyMatrix[fromIdx][toIdx] = 1;

    if (!directed)
    {
        adjacencyList[toIdx].add(from);
        adjacencyMatrix[toIdx][fromIdx] = 1;
    }

    return true;
}

bool Graph::removeVertex(int vertexId)
{
    int idx = findVertexIndexById(vertexId);
    if (idx == -1)
    {
        return false;
    }

    int pos = 0;
    while (pos < edgeCount)
    {
        if (edges[pos].getFrom() == vertexId || edges[pos].getTo() == vertexId)
        {
            for (int i = pos; i < edgeCount - 1; i++)
            {
                edges[i] = edges[i + 1];
            }
            edgeCount--;
        }
        else
        {
            pos++;
        }
    }

    for (int i = idx; i < vertexCount - 1; i++)
    {
        vertices[i] = vertices[i + 1];
    }
    vertexCount--;

    rebuildAdjacencyList();
    rebuildAdjacencyMatrix();

    return true;
}

bool Graph::removeEdge(int edgeId)
{
    int idx = findEdgeIndexById(edgeId);
    if (idx == -1)
    {
        return false;
    }

    for (int i = idx; i < edgeCount - 1; i++)
    {
        edges[i] = edges[i + 1];
    }
    edgeCount--;

    rebuildAdjacencyList();
    rebuildAdjacencyMatrix();

    return true;
}

int Graph::getVertexCount() const
{
    return vertexCount;
}

int Graph::getEdgeCount() const
{
    return edgeCount;
}

bool Graph::containsVertex(int vertexId) const
{
    return findVertexIndexById(vertexId) != -1;
}

bool Graph::containsEdge(int edgeId) const
{
    return findEdgeIndexById(edgeId) != -1;
}

bool Graph::getVertex(int vertexId, Vertex& outVert) const
{
    int idx = findVertexIndexById(vertexId);
    if (idx == -1)
    {
        return false;
    }

    outVert = vertices[idx];
    return true;
}

bool Graph::getEdge(int edgeId, Edge& outEdge) const
{
    int idx = findEdgeIndexById(edgeId);
    if (idx == -1)
    {
        return false;
    }

    outEdge = edges[idx];
    return true;
}

bool Graph::getEdgeAtIndex(int idx, Edge& outEdge) const
{
    if (idx < 0 || idx >= edgeCount)
    {
        return false;
    }

    outEdge = edges[idx];
    return true;
}

int Graph::getEdgeListSize() const
{
    return edgeCount;
}

bool Graph::getNeighbour(int vertexId, int nbIdx, int& outNbId) const
{
    int idx = findVertexIndexById(vertexId);
    if (idx == -1)
    {
        return false;
    }

    return adjacencyList[idx].get(nbIdx, outNbId);
}

int Graph::getDegree(int vertexId) const
{
    int idx = findVertexIndexById(vertexId);
    if (idx == -1)
    {
        return -1;
    }

    return adjacencyList[idx].getSize();
}

int Graph::getAdjacencyListSize(int vertexId) const
{
    return getDegree(vertexId);
}

bool Graph::hasEdgeBetween(int from, int to) const
{
    int fromIdx = findVertexIndexById(from);
    if (fromIdx == -1 || !containsVertex(to))
    {
        return false;
    }

    int cnt = adjacencyList[fromIdx].getSize();
    for (int i = 0; i < cnt; i++)
    {
        int nbId = -1;
        if (adjacencyList[fromIdx].get(i, nbId) && nbId == to)
        {
            return true;
        }
    }

    return false;
}

bool Graph::isDirectedEdge(int edgeId) const
{
    int idx = findEdgeIndexById(edgeId);
    if (idx == -1)
    {
        return false;
    }

    return edges[idx].isDirected();
}

int Graph::getAdjacencyMatrixValue(int from, int to) const
{
    int fromIdx = findVertexIndexById(from);
    int toIdx = findVertexIndexById(to);

    if (fromIdx == -1 || toIdx == -1)
    {
        return -1;
    }

    return adjacencyMatrix[fromIdx][toIdx];
}

int Graph::getAdjacencyMatrixSize() const
{
    return vertexCount;
}

void Graph::printAdjacencyMatrix() const
{
    cout << endl << "Adjacency Matrix:" << endl << "    ";

    for (int i = 0; i < vertexCount; i++)
    {
        cout << vertices[i].getId();
        if (i < vertexCount - 1)
        {
            cout << " ";
        }
    }
    cout << endl;

    for (int i = 0; i < vertexCount; i++)
    {
        cout << vertices[i].getId() << " : ";
        for (int j = 0; j < vertexCount; j++)
        {
            cout << adjacencyMatrix[i][j];
            if (j < vertexCount - 1)
            {
                cout << " ";
            }
        }
        cout << endl;
    }
}

void Graph::printEdgeList() const
{
    cout << endl << "Edge List:" << endl;

    for (int i = 0; i < edgeCount; i++)
    {
        cout << "Edge " << edges[i].getId() << ": " << edges[i].getFrom();
        cout << (edges[i].isDirected() ? " -> " : " -- ");
        cout << edges[i].getTo() << endl;
    }
}

bool Graph::validateGraph(string& errMsg) const
{
    errMsg = "";

    if (vertexCount < 0 || vertexCount > vertexCapacity)
    {
        errMsg = "Invalid vertex count.";
        return false;
    }

    if (edgeCount < 0 || edgeCount > edgeCapacity)
    {
        errMsg = "Invalid edge count.";
        return false;
    }

    for (int i = 0; i < vertexCount; i++)
    {
        int id = vertices[i].getId();
        if (id < 0)
        {
            errMsg = "Invalid vertex ID.";
            return false;
        }

        for (int j = i + 1; j < vertexCount; j++)
        {
            if (id == vertices[j].getId())
            {
                errMsg = "Duplicate vertex ID.";
                return false;
            }
        }
    }

    for (int i = 0; i < edgeCount; i++)
    {
        int eId = edges[i].getId();
        int from = edges[i].getFrom();
        int to = edges[i].getTo();

        if (eId < 0)
        {
            errMsg = "Invalid edge ID.";
            return false;
        }

        for (int j = i + 1; j < edgeCount; j++)
        {
            if (eId == edges[j].getId())
            {
                errMsg = "Duplicate edge ID.";
                return false;
            }
        }

        if (!containsVertex(from) || !containsVertex(to))
        {
            errMsg = "Edge contains invalid endpoint.";
            return false;
        }

        if (from == to)
        {
            errMsg = "Self-loop detected.";
            return false;
        }

        if (edges[i].getCapacity() < 0)
        {
            errMsg = "Invalid edge capacity.";
            return false;
        }

        int fromIdx = findVertexIndexById(from);
        int toIdx = findVertexIndexById(to);

        if (adjacencyMatrix[fromIdx][toIdx] != 1)
        {
            errMsg = "Adjacency matrix is inconsistent.";
            return false;
        }

        if (!hasEdgeBetween(from, to))
        {
            errMsg = "Adjacency list is inconsistent.";
            return false;
        }

        if (!edges[i].isDirected())
        {
            if (adjacencyMatrix[toIdx][fromIdx] != 1)
            {
                errMsg = "Undirected matrix direction is missing.";
                return false;
            }

            if (!hasEdgeBetween(to, from))
            {
                errMsg = "Undirected adjacency direction is missing.";
                return false;
            }
        }
    }

    for (int i = 0; i < vertexCount; i++)
    {
        for (int j = 0; j < vertexCount; j++)
        {
            int val = adjacencyMatrix[i][j];
            if (val != 0 && val != 1)
            {
                errMsg = "Adjacency matrix contains an invalid value.";
                return false;
            }
        }
    }

    for (int i = 0; i < vertexCount; i++)
    {
        int nbCount = adjacencyList[i].getSize();
        for (int j = 0; j < nbCount; j++)
        {
            int nbId = -1;
            if (!adjacencyList[i].get(j, nbId))
            {
                errMsg = "Adjacency list retrieval failed.";
                return false;
            }

            int nbIdx = findVertexIndexById(nbId);
            if (nbIdx == -1)
            {
                errMsg = "Adjacency list contains an invalid vertex.";
                return false;
            }

            if (adjacencyMatrix[i][nbIdx] != 1)
            {
                errMsg = "Adjacency list and matrix disagree.";
                return false;
            }
        }
    }

    return true;
}

void Graph::clear()
{
    delete[] vertices;
    delete[] edges;
    delete[] adjacencyList;
    deleteAdjacencyMatrix();

    vertexCount = 0;
    edgeCount = 0;
    vertexCapacity = 4;
    edgeCapacity = 4;

    vertices = new Vertex[vertexCapacity];
    edges = new Edge[edgeCapacity];
    adjacencyList = new LinkedList[vertexCapacity];
    initializeAdjacencyMatrix();
}

int Graph::findVertexIndex(int vertexId) const
{
    return findVertexIndexById(vertexId);
}

int Graph::getVertexIdAtIndex(int idx) const
{
    if (idx < 0 || idx >= vertexCount)
    {
        return -1;
    }
    return vertices[idx].getId();
}

bool Graph::isEmpty() const
{
    return vertexCount == 0;
}