#include "MinHeap.h"
#include <iostream>

MinHeap::MinHeap() {
    size = 0;
    capacity = START_HEAP_CAPACITY;
    items = new HeapItem[capacity];   // freed in grow or ~MinHeap
}

MinHeap::~MinHeap() {
    delete[] items;
}

void MinHeap::push(int id, double priority) {
    if (size == capacity) {
        grow();
    }

    items[size].id = id;
    items[size].priority = priority;
    size++;
    siftUp(size - 1);
}

HeapItem MinHeap::pop() {
    if (size == 0) {
        std::cout << "MinHeap is empty, cannot pop" << std::endl;
        HeapItem emptyItem;
        emptyItem.id = -1;
        emptyItem.priority = 0.0;
        return emptyItem;
    }

    HeapItem top = items[0];
    items[0] = items[size - 1];
    size--;
    siftDown(0);
    return top;
}

void MinHeap::clear() {
    // keep the array so a new route reuses it
    size = 0;
}

bool MinHeap::isEmpty() {
    return size == 0;
}

int MinHeap::getSize() {
    return size;
}

void MinHeap::grow() {
    int newCapacity = capacity * 2;
    HeapItem* newItems = new HeapItem[newCapacity];   // freed in next grow or ~MinHeap
    for (int i = 0; i < size; i++) {
        newItems[i] = items[i];
    }
    delete[] items;
    items = newItems;
    capacity = newCapacity;
}

void MinHeap::siftUp(int index) {
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (items[index].priority < items[parent].priority) {
            HeapItem temp = items[index];
            items[index] = items[parent];
            items[parent] = temp;
            index = parent;
        } else {
            break;
        }
    }
}

void MinHeap::siftDown(int index) {
    while (true) {
        int leftChild = 2 * index + 1;
        int rightChild = 2 * index + 2;
        int smallest = index;

        if (leftChild < size && items[leftChild].priority < items[smallest].priority) {
            smallest = leftChild;
        }
        if (rightChild < size && items[rightChild].priority < items[smallest].priority) {
            smallest = rightChild;
        }

        if (smallest == index) {
            break;
        }

        HeapItem temp = items[index];
        items[index] = items[smallest];
        items[smallest] = temp;
        index = smallest;
    }
}
