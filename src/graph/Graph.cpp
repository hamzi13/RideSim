#include "Graph.h"

Graph::Graph(int nodeCount) {
    if (nodeCount < 0) {
        nodeCount = 0;
    }
    this->nodeCount = nodeCount;
    heads = new AdjNode*[this->nodeCount];   // freed in ~Graph
    for (int i = 0; i < this->nodeCount; i++) {
        heads[i] = nullptr;
    }
}

Graph::~Graph() {
    for (int i = 0; i < nodeCount; i++) {
        AdjNode* current = heads[i];
        while (current != nullptr) {
            AdjNode* nextNode = current->next;   // save next before deleting current
            delete current;
            current = nextNode;
        }
    }
    delete[] heads;
}

void Graph::addEdge(int from, int edgeIndex) {
    if (from < 0 || from >= nodeCount) {
        return;
    }

    // put at front of list: O(1), no need to walk to the end
    AdjNode* node = new AdjNode;   // freed in ~Graph
    node->edgeIndex = edgeIndex;
    node->next = heads[from];
    heads[from] = node;
}

AdjNode* Graph::getAdjList(int node) {
    if (node < 0 || node >= nodeCount) {
        return nullptr;
    }
    return heads[node];
}

int Graph::getNodeCount() {
    return nodeCount;
}

void buildGraph(Graph& graph, Edge* edges, int edgeCount) {
    // only from -> to so one-way streets stay one-way
    for (int i = 0; i < edgeCount; i++) {
        graph.addEdge(edges[i].from, i);
    }
}
