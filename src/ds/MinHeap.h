#ifndef RIDESIM_MINHEAP_H
#define RIDESIM_MINHEAP_H

struct HeapItem {
    int id;
    double priority;
};

const int START_HEAP_CAPACITY = 16;

class MinHeap {
public:
    MinHeap();
    ~MinHeap();
    MinHeap(const MinHeap&) = delete;            // copying would free the same array twice
    MinHeap& operator=(const MinHeap&) = delete; // copying would free the same array twice

    void push(int id, double priority);
    HeapItem pop();
    void clear();
    bool isEmpty();
    int getSize();

private:
    HeapItem* items;
    int size;
    int capacity;

    void grow();
    void siftUp(int index);
    void siftDown(int index);
};

#endif //RIDESIM_MINHEAP_H
