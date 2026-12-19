#include "LinkedStack.h"
#include <iostream>

LinkedStack::LinkedStack() {
    top = nullptr;
    size = 0;
}

LinkedStack::~LinkedStack() {
    clear();
}

void LinkedStack::push(RoadAction action) {
    StackNode* node = new StackNode;   // freed in pop, clear, or ~LinkedStack
    node->action = action;
    node->next = top;
    top = node;
    size++;
}

RoadAction LinkedStack::pop() {
    if (top == nullptr) {
        std::cout << "LinkedStack is empty, cannot pop" << std::endl;
        RoadAction emptyAction;
        emptyAction.closing = false;
        emptyAction.edgeA = -1;
        emptyAction.edgeB = -1;
        return emptyAction;
    }

    StackNode* oldTop = top;
    RoadAction action = oldTop->action;
    top = oldTop->next;
    delete oldTop;
    size--;
    return action;
}

bool LinkedStack::isEmpty() {
    return size == 0;
}

int LinkedStack::getSize() {
    return size;
}

void LinkedStack::clear() {
    StackNode* current = top;
    while (current != nullptr) {
        StackNode* nextNode = current->next;   // save next before deleting current
        delete current;
        current = nextNode;
    }
    top = nullptr;
    size = 0;
}

void LinkedStack::writeFromBottom(StackNode* node, std::ofstream& file) {
    if (node == nullptr) {
        return;
    }

    // go to the bottom first so actions write in the order they happened
    writeFromBottom(node->next, file);

    int closingFlag = 0;
    if (node->action.closing) {
        closingFlag = 1;
    }
    file << closingFlag << " " << node->action.edgeA << " " << node->action.edgeB << "\n";
}

void LinkedStack::writeToFile(std::ofstream& file) {
    writeFromBottom(top, file);
}
