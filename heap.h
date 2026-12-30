#ifndef HEAP_H
#define HEAP_H

#include "node.h"

/* At most 256 leaves are ever in the heap at once. */
#define MAX_HEAP 256

/* A min-heap of Node pointers, ordered by frequency (smallest on top).
 * Stored as an array: children of i are 2i+1 and 2i+2, parent is (i-1)/2. */
typedef struct {
    Node *data[MAX_HEAP];
    int size;
} MinHeap;

void  heap_init(MinHeap *h);
int   heap_insert(MinHeap *h, Node *node);   /* returns -1 if the heap is full */
Node *heap_extract_min(MinHeap *h);          /* returns NULL if the heap is empty */

#endif