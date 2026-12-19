#include "KDTree.h"
#include "Sort.h"

const double START_BEST_DIST_SQ = 1e30;

KDTree::KDTree() {
    root = nullptr;
    size = 0;
    lastCheckedCount = 0;
}

KDTree::~KDTree() {
    freeNode(root);
}

void KDTree::build(Vector2* positions, int pointCount) {
    if (root != nullptr) {
        freeNode(root);
        root = nullptr;
        size = 0;
    }

    if (positions == nullptr || pointCount < 1) {
        return;
    }

    int* order = new int[pointCount];      // freed at the end of build
    int* temp = new int[pointCount];       // freed at the end of build
    double* xs = new double[pointCount];   // freed at the end of build
    double* ys = new double[pointCount];   // freed at the end of build

    for (int i = 0; i < pointCount; i++) {
        order[i] = i;
        xs[i] = (double) positions[i].x;
        ys[i] = (double) positions[i].y;
    }

    root = buildNode(positions, order, temp, xs, ys, 0, pointCount - 1, 0);
    size = pointCount;

    delete[] ys;
    delete[] xs;
    delete[] temp;
    delete[] order;
}

KDNode* KDTree::buildNode(Vector2* positions, int* order, int* temp, double* xs, double* ys, int left, int right, int depth) {
    if (left > right) {
        return nullptr;
    }

    if (depth % 2 == 0) {
        mergeSortByKey(order, temp, left, right, xs);
    } else {
        mergeSortByKey(order, temp, left, right, ys);
    }

    int middle = (left + right) / 2;
    int pointIndex = order[middle];

    KDNode* node = new KDNode;   // freed in freeNode (called by build or ~KDTree)
    node->pointIndex = pointIndex;
    node->x = positions[pointIndex].x;
    node->y = positions[pointIndex].y;
    node->left = buildNode(positions, order, temp, xs, ys, left, middle - 1, depth + 1);
    node->right = buildNode(positions, order, temp, xs, ys, middle + 1, right, depth + 1);
    return node;
}

int KDTree::findNearest(Vector2 point) {
    lastCheckedCount = 0;
    if (root == nullptr) {
        return -1;
    }

    int bestIndex = -1;
    double bestDistSq = START_BEST_DIST_SQ;
    searchNode(root, point, 0, bestIndex, bestDistSq);
    return bestIndex;
}

void KDTree::searchNode(KDNode* node, Vector2 point, int depth, int& bestIndex, double& bestDistSq) {
    if (node == nullptr) {
        return;
    }

    lastCheckedCount++;

    double dx = node->x - point.x;
    double dy = node->y - point.y;
    double distSq = dx * dx + dy * dy;
    if (distSq < bestDistSq) {
        bestDistSq = distSq;
        bestIndex = node->pointIndex;
    }

    double diff = 0.0;
    if (depth % 2 == 0) {
        diff = point.x - node->x;
    } else {
        diff = point.y - node->y;
    }

    KDNode* nearSide = nullptr;
    KDNode* farSide = nullptr;
    if (diff < 0.0) {
        nearSide = node->left;
        farSide = node->right;
    } else {
        nearSide = node->right;
        farSide = node->left;
    }

    searchNode(nearSide, point, depth + 1, bestIndex, bestDistSq);

    // if even the splitting line is farther than our best point, nothing across it can be closer
    if (diff * diff < bestDistSq) {
        searchNode(farSide, point, depth + 1, bestIndex, bestDistSq);
    }
}

void KDTree::freeNode(KDNode* node) {
    if (node == nullptr) {
        return;
    }

    freeNode(node->left);
    freeNode(node->right);
    delete node;
}

int KDTree::getLastCheckedCount() {
    return lastCheckedCount;
}

int KDTree::getSize() {
    return size;
}
