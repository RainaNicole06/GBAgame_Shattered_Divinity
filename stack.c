#include "stack.h"

void init(Stack *s) {
    s->top = 0;
}

bool isEmpty(Stack *s) {
    return s->top == 0;
}

bool isFull(Stack *s) {
    return s->top == STACK_MAX;
}

bool push(Stack *s, u16 value) {
    if (isFull(s)) return false;
    s->data[s->top++] = value;
    return true;
}

bool pop(Stack *s, u16 *out) {
    if (isEmpty(s)) return false;
    *out = s->data[--s->top];
    return true;
}