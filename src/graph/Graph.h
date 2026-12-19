#ifndef RIDESIM_GRAPH_H
#define RIDESIM_GRAPH_H

#include "../MapTypes.h"

struct AdjNode {
    int edgeIndex;
    AdjNode* next;
};

class Graph {
public:
    Graph(int nodeCount);
    ~Graph();
    Graph(const Graph&) = delete;            // copying would free the same nodes twice
    Graph& operator=(const Graph&) = delete; // copying would free the same nodes twice

    void addEdge(int from, int edgeIndex);
    bool removeEdge(int from, int edgeIndex);
    AdjNode* getAdjList(int node);
    int getNodeCount();

private:
    AdjNode** heads;
    int nodeCount;
};

void buildGraph(Graph& graph, Edge* edges, int edgeCount);
int* findReverseEdges(Graph& graph, Edge* edges, int edgeCount);

#endif //RIDESIM_GRAPH_H
