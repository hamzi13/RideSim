#include "ArrayStack.h"
#include <iostream>

ArrayStack::ArrayStack() {
    size = 0;
    capacity = START_STACK_CAPACITY;
    items = new int[capacity];   // freed in grow or ~ArrayStack
}

ArrayStack::~ArrayStack() {
    delete[] items;
}

void ArrayStack::push(int value) {
    if (size == capacity) {
        grow();
    }

    items[size] = value;
    size++;
}

int ArrayStack::pop() {
    if (size == 0) {
        std::cout << "ArrayStack is empty, cannot pop" << std::endl;
        return -1;
    }

    size--;
    return items[size];
}

bool ArrayStack::isEmpty() {
    return size == 0;
}

int ArrayStack::getSize() {
    return size;
}

void ArrayStack::grow() {
    int newCapacity = capacity * 2;
    int* newItems = new int[newCapacity];   // freed in next grow or ~ArrayStack
    for (int i = 0; i < size; i++) {
        newItems[i] = items[i];
    }
    delete[] items;
    items = newItems;
    capacity = newCapacity;
}
