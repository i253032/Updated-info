#include "MapMission.h"
#include "Graph.h"
#include "Edge.h"
#include "Vertex.h"

using namespace std;

MapMission::MapMission()
{
    graph = new Graph();
    representation = ADJ_LIST;
    selectedVertexId = -1;
    started = false;
    completed = false;
    stepNumber = 0;
    mistakes = 0;
    status = "Mission not started.";
}

MapMission::MapMission(const Graph& srcGraph)
{
    graph = new Graph(srcGraph);
    representation = ADJ_LIST;
    selectedVertexId = -1;
    started = false;
    completed = false;
    stepNumber = 0;
    mistakes = 0;
    status = "Graph loaded.";
}

MapMission::MapMission(const MapMission& other)
{
    graph = new Graph(*other.graph);
    representation = other.representation;
    selectedVertexId = other.selectedVertexId;
    started = other.started;
    completed = other.completed;
    stepNumber = other.stepNumber;
    mistakes = other.mistakes;
    status = other.status;
}

MapMission::~MapMission()
{
    delete graph;
    graph = nullptr;
}

MapMission& MapMission::operator=(const MapMission& other)
{
    if (this != &other)
    {
        if (graph == nullptr)
        {
            graph = new Graph(*other.graph);
        }
        else
        {
            *graph = *other.graph;
        }

        representation = other.representation;
        selectedVertexId = other.selectedVertexId;
        started = other.started;
        completed = other.completed;
        stepNumber = other.stepNumber;
        mistakes = other.mistakes;
        status = other.status;
    }

    return *this;
}

bool MapMission::loadGraph(const Graph& srcGraph)
{
    if (graph == nullptr)
    {
        graph = new Graph(srcGraph);
    }
    else
    {
        *graph = srcGraph;
    }

    representation = ADJ_LIST;
    selectedVertexId = -1;
    started = false;
    completed = false;
    stepNumber = 0;
    mistakes = 0;
    status = "Graph loaded.";

    return true;
}

bool MapMission::start()
{
    if (graph == nullptr)
    {
        status = "Cannot start: graph is not loaded.";
        return false;
    }

    if (graph->getVertexCount() == 0)
    {
        status = "Cannot start: graph is empty.";
        return false;
    }

    string errMsg;
    if (!validate(errMsg))
    {
        status = errMsg;
        return false;
    }

    started = true;
    completed = false;
    representation = ADJ_LIST;
    selectedVertexId = -1;
    stepNumber = 0;
    mistakes = 0;
    status = "Map the City mission started.";

    return true;
}

bool MapMission::selectVertex(int vertexId)
{
    if (!started)
    {
        status = "Start the mission first.";
        return false;
    }

    if (!graph->containsVertex(vertexId))
    {
        status = "Vertex does not exist.";
        return false;
    }

    selectedVertexId = vertexId;
    status = "Vertex selected.";
    return true;
}

bool MapMission::selectRepresentation(int value)
{
    if (!started)
    {
        status = "Start the mission first.";
        return false;
    }

    if (value != ADJ_LIST && value != ADJ_MATRIX && value != EDGE_LIST)
    {
        status = "Invalid representation.";
        return false;
    }

    representation = value;
    status = "Representation changed.";
    return true;
}

int MapMission::getRepresentation() const
{
    return representation;
}

string MapMission::getRepresentationName() const
{
    if (representation == ADJ_LIST)
    {
        return "Adjacency List";
    }
    if (representation == ADJ_MATRIX)
    {
        return "Adjacency Matrix";
    }
    if (representation == EDGE_LIST)
    {
        return "Edge List";
    }
    return "Unknown";
}

int MapMission::getSelectedVertexId() const
{
    return selectedVertexId;
}

bool MapMission::getSelectedVertex(Vertex& outVert) const
{
    if (!validSelectedVertex())
    {
        return false;
    }

    return graph->getVertex(selectedVertexId, outVert);
}

int MapMission::getSelectedDegree() const
{
    if (!validSelectedVertex())
    {
        return -1;
    }

    return graph->getDegree(selectedVertexId);
}

int MapMission::getNeighbourCount() const
{
    if (!validSelectedVertex())
    {
        return -1;
    }

    return graph->getAdjacencyListSize(selectedVertexId);
}

bool MapMission::getNeighbour(int idx, int& outNbId) const
{
    if (!validSelectedVertex())
    {
        return false;
    }

    return graph->getNeighbour(selectedVertexId, idx, outNbId);
}

bool MapMission::getMatrixValue(int from, int to, int& outVal) const
{
    if (graph == nullptr || !graph->containsVertex(from) || !graph->containsVertex(to))
    {
        return false;
    }

    outVal = graph->getAdjacencyMatrixValue(from, to);
    return true;
}

int MapMission::getEdgeCount() const
{
    if (graph == nullptr)
    {
        return 0;
    }
    return graph->getEdgeListSize();
}

bool MapMission::getEdge(int idx, Edge& outEdge) const
{
    if (graph == nullptr)
    {
        return false;
    }
    return graph->getEdgeAtIndex(idx, outEdge);
}

int MapMission::getVertexCount() const
{
    if (graph == nullptr)
    {
        return 0;
    }
    return graph->getVertexCount();
}

bool MapMission::isNeighbour(int vertexId, int nbId) const
{
    if (graph == nullptr || !graph->containsVertex(vertexId) || !graph->containsVertex(nbId))
    {
        return false;
    }

    return graph->hasEdgeBetween(vertexId, nbId);
}

bool MapMission::checkDegree(int vertexId, int expectedDeg) const
{
    if (graph == nullptr || !graph->containsVertex(vertexId) || expectedDeg < 0)
    {
        return false;
    }

    return graph->getDegree(vertexId) == expectedDeg;
}

bool MapMission::checkMatrix(int from, int to, int expectedVal) const
{
    if (graph == nullptr || !graph->containsVertex(from) || !graph->containsVertex(to))
    {
        return false;
    }

    if (expectedVal != 0 && expectedVal != 1)
    {
        return false;
    }

    return graph->getAdjacencyMatrixValue(from, to) == expectedVal;
}

bool MapMission::checkEdge(int idx, int expectedFrom, int expectedTo) const
{
    if (graph == nullptr)
    {
        return false;
    }

    Edge edge;
    if (!graph->getEdgeAtIndex(idx, edge))
    {
        return false;
    }

    if (edge.getFrom() == expectedFrom && edge.getTo() == expectedTo)
    {
        return true;
    }

    if (!edge.isDirected() && edge.getFrom() == expectedTo && edge.getTo() == expectedFrom)
    {
        return true;
    }

    return false;
}

bool MapMission::submitNeighbour(int vertexId, int nbId)
{
    if (!started)
    {
        status = "Start the mission first.";
        return false;
    }

    if (!isNeighbour(vertexId, nbId))
    {
        mistakes++;
        status = "Incorrect neighbour.";
        return false;
    }

    status = "Correct neighbour.";
    return true;
}

bool MapMission::submitDegree(int vertexId, int expectedDeg)
{
    if (!started)
    {
        status = "Start the mission first.";
        return false;
    }

    if (!checkDegree(vertexId, expectedDeg))
    {
        mistakes++;
        status = "Incorrect degree.";
        return false;
    }

    status = "Correct degree.";
    return true;
}

bool MapMission::submitMatrix(int from, int to, int expectedVal)
{
    if (!started)
    {
        status = "Start the mission first.";
        return false;
    }

    if (!checkMatrix(from, to, expectedVal))
    {
        mistakes++;
        status = "Incorrect matrix entry.";
        return false;
    }

    status = "Correct matrix entry.";
    return true;
}

bool MapMission::submitEdge(int idx, int expectedFrom, int expectedTo)
{
    if (!started)
    {
        status = "Start the mission first.";
        return false;
    }

    if (!checkEdge(idx, expectedFrom, expectedTo))
    {
        mistakes++;
        status = "Incorrect edge.";
        return false;
    }

    status = "Correct edge.";
    return true;
}

bool MapMission::validate(string& errMsg) const
{
    errMsg = "";

    if (graph == nullptr)
    {
        errMsg = "Graph is not loaded.";
        return false;
    }

    if (graph->getVertexCount() == 0)
    {
        errMsg = "Graph has no vertices.";
        return false;
    }

    if (!graph->validateGraph(errMsg))
    {
        return false;
    }

    int edgeCnt = graph->getEdgeListSize();
    for (int i = 0; i < edgeCnt; i++)
    {
        Edge edge;
        if (!graph->getEdgeAtIndex(i, edge))
        {
            errMsg = "Could not retrieve edge.";
            return false;
        }

        if (!graph->containsVertex(edge.getFrom()) || !graph->containsVertex(edge.getTo()))
        {
            errMsg = "Edge has invalid endpoint.";
            return false;
        }

        if (graph->getAdjacencyMatrixValue(edge.getFrom(), edge.getTo()) != 1)
        {
            errMsg = "Edge list and matrix disagree.";
            return false;
        }

        if (!graph->hasEdgeBetween(edge.getFrom(), edge.getTo()))
        {
            errMsg = "Edge list and adjacency list disagree.";
            return false;
        }

        if (!edge.isDirected())
        {
            if (graph->getAdjacencyMatrixValue(edge.getTo(), edge.getFrom()) != 1)
            {
                errMsg = "Undirected matrix is not symmetric.";
                return false;
            }

            if (!graph->hasEdgeBetween(edge.getTo(), edge.getFrom()))
            {
                errMsg = "Undirected adjacency is not symmetric.";
                return false;
            }
        }
    }

    return true;
}

bool MapMission::step()
{
    if (!started)
    {
        status = "Start the mission first.";
        return false;
    }

    if (completed)
    {
        status = "Mission already completed.";
        return false;
    }

    string errMsg;
    if (!validate(errMsg))
    {
        status = errMsg;
        return false;
    }

    if (stepNumber == 0)
    {
        representation = ADJ_LIST;
        stepNumber = 1;
        status = "Step 1: Adjacency List.";
        return true;
    }

    if (stepNumber == 1)
    {
        representation = ADJ_MATRIX;
        stepNumber = 2;
        status = "Step 2: Adjacency Matrix.";
        return true;
    }

    if (stepNumber == 2)
    {
        representation = EDGE_LIST;
        stepNumber = 3;
        status = "Step 3: Edge List.";
        return true;
    }

    completed = true;
    status = "Map the City mission completed.";
    return true;
}

bool MapMission::run()
{
    if (!started)
    {
        status = "Start the mission first.";
        return false;
    }

    if (completed)
    {
        status = "Mission already completed.";
        return false;
    }

    while (!completed)
    {
        if (!step())
        {
            return false;
        }
    }

    return true;
}

void MapMission::reset()
{
    representation = ADJ_LIST;
    selectedVertexId = -1;
    started = false;
    completed = false;
    stepNumber = 0;
    mistakes = 0;
    status = "Mission reset.";
}

bool MapMission::isStarted() const
{
    return started;
}

bool MapMission::isCompleted() const
{
    return completed;
}

int MapMission::getStepNumber() const
{
    return stepNumber;
}

int MapMission::getMistakes() const
{
    return mistakes;
}

int MapMission::getStars() const
{
    if (!completed)
    {
        return 0;
    }

    if (mistakes == 0)
    {
        return 3;
    }

    if (mistakes == 1)
    {
        return 2;
    }

    return 1;
}

string MapMission::getStatus() const
{
    return status;
}

const Graph& MapMission::getGraph() const
{
    return *graph;
}

bool MapMission::validSelectedVertex() const
{
    if (graph == nullptr || selectedVertexId < 0)
    {
        return false;
    }

    return graph->containsVertex(selectedVertexId);
}

bool MapMission::validGraph() const
{
    string errMsg;
    return validate(errMsg);
}