#ifndef HUFFMAN_H
#define HUFFMAN_H

#include "node.h"

/* Result codes for compress_file / decompress_file. */
typedef enum {
    HUFF_OK = 0,
    HUFF_ERR_OPEN_INPUT,
    HUFF_ERR_OPEN_OUTPUT,
    HUFF_ERR_READ,
    HUFF_ERR_WRITE,
    HUFF_ERR_MEMORY,
    HUFF_ERR_BAD_FORMAT
} HuffResult;

/* Sizes reported after a successful run. */
typedef struct {
    unsigned long long input_bytes;
    unsigned long long output_bytes;
} HuffStats;

/* A Huffman code: bits[0..len-1], each 0 or 1. Codes can be up to 255 bits long. */
typedef struct {
    unsigned char bits[256];
    int len;
} Code;

/* Builds the Huffman tree from byte counts. Returns NULL if every count is 0
 * or memory runs out (check *out_of_memory to tell which). */
Node *build_tree(const unsigned long long freq[256], int *out_of_memory);
void  free_tree(Node *root);

/* Fills codes[] by walking the tree: left = 0, right = 1. */
void build_codes(const Node *root, Code codes[256]);

HuffResult compress_file(const char *input, const char *output, HuffStats *stats);
HuffResult decompress_file(const char *input, const char *output, HuffStats *stats);

const char *huff_error_message(HuffResult r);

#endif