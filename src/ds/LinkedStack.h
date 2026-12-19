#ifndef RIDESIM_LINKEDSTACK_H
#define RIDESIM_LINKEDSTACK_H

#include <fstream>

struct RoadAction {
    bool closing;
    int edgeA;
    int edgeB;   // edgeB = -1 when the road is one-way
};

struct StackNode {
    RoadAction action;
    StackNode* next;
};

class LinkedStack {
public:
    LinkedStack();
    ~LinkedStack();
    LinkedStack(const LinkedStack&) = delete;            // copying would free the same nodes twice
    LinkedStack& operator=(const LinkedStack&) = delete; // copying would free the same nodes twice

    void push(RoadAction action);
    RoadAction pop();
    bool isEmpty();
    int getSize();
    void clear();
    void writeToFile(std::ofstream& file);

private:
    void writeFromBottom(StackNode* node, std::ofstream& file);
    StackNode* top;
    int size;
};

#endif //RIDESIM_LINKEDSTACK_H
