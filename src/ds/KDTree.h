#ifndef RIDESIM_KDTREE_H
#define RIDESIM_KDTREE_H

#include "raylib.h"

struct KDNode {
    int pointIndex;
    float x;
    float y;
    KDNode* left;
    KDNode* right;
};

class KDTree {
public:
    KDTree();
    ~KDTree();
    KDTree(const KDTree&) = delete;            // copying would free the same nodes twice
    KDTree& operator=(const KDTree&) = delete; // copying would free the same nodes twice

    void build(Vector2* positions, int pointCount);
    int findNearest(Vector2 point);
    int getLastCheckedCount();
    int getSize();

private:
    KDNode* root;
    int size;
    int lastCheckedCount;

    KDNode* buildNode(Vector2* positions, int* order, int* temp, double* xs, double* ys, int left, int right, int depth);
    void searchNode(KDNode* node, Vector2 point, int depth, int& bestIndex, double& bestDistSq);
    void freeNode(KDNode* node);
};

#endif //RIDESIM_KDTREE_H
