#include "Sort.h"

void mergeSortByKey(int* items, int* temp, int left, int right, double* keys) {
    if (items == nullptr || temp == nullptr || keys == nullptr || left >= right) {
        return;
    }

    int middle = (left + right) / 2;
    mergeSortByKey(items, temp, left, middle, keys);
    mergeSortByKey(items, temp, middle + 1, right, keys);

    int leftIndex = left;
    int rightIndex = middle + 1;
    int outIndex = left;

    while (leftIndex <= middle && rightIndex <= right) {
        // <= takes from the left half first on ties so the sort stays stable
        if (keys[items[leftIndex]] <= keys[items[rightIndex]]) {
            temp[outIndex] = items[leftIndex];
            leftIndex++;
        } else {
            temp[outIndex] = items[rightIndex];
            rightIndex++;
        }
        outIndex++;
    }

    while (leftIndex <= middle) {
        temp[outIndex] = items[leftIndex];
        leftIndex++;
        outIndex++;
    }

    while (rightIndex <= right) {
        temp[outIndex] = items[rightIndex];
        rightIndex++;
        outIndex++;
    }

    for (int i = left; i <= right; i++) {
        items[i] = temp[i];
    }
}
