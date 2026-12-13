#ifndef STACK_H
#define STACK_H

#include <stdbool.h>
#include "gba.h"      // for u16

#define STACK_MAX 20

typedef struct {
    u16 data[STACK_MAX];
    int top;
} Stack;

void init(Stack *s);
bool isEmpty(Stack *s);
bool isFull(Stack *s);
bool push(Stack *s, u16 value);
bool pop(Stack *s, u16 *out);

#endif