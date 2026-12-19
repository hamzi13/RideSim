#include "Graph.h"
#include <cmath>

const double REVERSE_LENGTH_TOLERANCE = 1.0;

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
    AdjNode* node = new AdjNode;   // freed in removeEdge or ~Graph
    node->edgeIndex = edgeIndex;
    node->next = heads[from];
    heads[from] = node;
}

bool Graph::removeEdge(int from, int edgeIndex) {
    if (from < 0 || from >= nodeCount) {
        return false;
    }

    AdjNode* previous = nullptr;
    AdjNode* current = heads[from];
    while (current != nullptr) {
        if (current->edgeIndex == edgeIndex) {
            if (previous == nullptr) {
                heads[from] = current->next;
            } else {
                previous->next = current->next;
            }
            delete current;
            return true;
        }
        previous = current;
        current = current->next;
    }

    return false;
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

int* findReverseEdges(Graph& graph, Edge* edges, int edgeCount) {
    if (edgeCount < 1) {
        return nullptr;
    }

    int* result = new int[edgeCount];   // freed by whoever calls findReverseEdges

    // two-way roads are two edges; the length + class check stops a different road between the same two nodes from matching
    for (int i = 0; i < edgeCount; i++) {
        result[i] = -1;

        AdjNode* current = graph.getAdjList(edges[i].to);
        while (current != nullptr) {
            int candidate = current->edgeIndex;
            if (candidate != i &&
                edges[candidate].to == edges[i].from &&
                edges[candidate].roadClass == edges[i].roadClass &&
                std::fabs(edges[candidate].length - edges[i].length) < REVERSE_LENGTH_TOLERANCE) {
                result[i] = candidate;
                break;
            }
            current = current->next;
        }
    }

    return result;
}
