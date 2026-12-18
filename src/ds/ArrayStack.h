#ifndef RIDESIM_ARRAYSTACK_H
#define RIDESIM_ARRAYSTACK_H

const int START_STACK_CAPACITY = 16;

class ArrayStack {
public:
    ArrayStack();
    ~ArrayStack();
    ArrayStack(const ArrayStack&) = delete;            // copying would free the same array twice
    ArrayStack& operator=(const ArrayStack&) = delete; // copying would free the same array twice

    void push(int value);
    int pop();
    bool isEmpty();
    int getSize();

private:
    int* items;
    int size;
    int capacity;

    void grow();
};

#endif //RIDESIM_ARRAYSTACK_H
