#ifndef NODE_H
#define NODE_H

/* A node in the Huffman tree.
 * Leaves hold a byte value; internal nodes have two children. */
typedef struct Node {
    unsigned char byte;          /* only meaningful for leaves */
    unsigned long long freq;     /* count for a leaf, sum of children otherwise */
    int order;                   /* tie-breaker so the tree is always built the same way */
    struct Node *left;
    struct Node *right;
} Node;

#endif