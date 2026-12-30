#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "huffman.h"
#include "heap.h"
#include "freq.h"
#include "bitio.h"

/*
 * Compressed file format
 * ----------------------
 *   4 bytes   magic "HUF1"
 *   8 bytes   original file size (little-endian)
 *   -- the rest is present only if the original size is > 0 --
 *   2 bytes   n = number of distinct byte values (1-256, little-endian)
 *   n * 9     for each: 1 byte value + 8-byte count (little-endian)
 *   ...       Huffman-coded bits, padded with 0s to a whole byte
 *
 * The decoder rebuilds the exact same tree from the stored counts.
 */

static const char MAGIC[4] = { 'H', 'U', 'F', '1' };

/* ---------- small helpers for fixed-size numbers ---------- */

static int write_u64(FILE *fp, unsigned long long v)
{
    for (int i = 0; i < 8; i++)
        if (fputc((int)((v >> (8 * i)) & 0xFF), fp) == EOF)
            return -1;
    return 0;
}

static int read_u64(FILE *fp, unsigned long long *v)
{
    *v = 0;
    for (int i = 0; i < 8; i++) {
        int c = fgetc(fp);
        if (c == EOF)
            return -1;
        *v |= (unsigned long long)c << (8 * i);
    }
    return 0;
}

static int write_u16(FILE *fp, unsigned int v)
{
    if (fputc((int)(v & 0xFF), fp) == EOF || fputc((int)((v >> 8) & 0xFF), fp) == EOF)
        return -1;
    return 0;
}

static int read_u16(FILE *fp, unsigned int *v)
{
    int lo = fgetc(fp);
    int hi = fgetc(fp);
    if (lo == EOF || hi == EOF)
        return -1;
    *v = (unsigned int)lo | ((unsigned int)hi << 8);
    return 0;
}

static long long file_size(FILE *fp)
{
    if (fseek(fp, 0, SEEK_END) != 0)
        return -1;
    long long size = ftell(fp);
    rewind(fp);
    return size;
}

/* ---------- tree ---------- */

static Node *new_node(unsigned char byte, unsigned long long freq, int order,
                      Node *left, Node *right)
{
    Node *n = malloc(sizeof *n);
    if (!n)
        return NULL;
    n->byte = byte;
    n->freq = freq;
    n->order = order;
    n->left = left;
    n->right = right;
    return n;
}

void free_tree(Node *root)
{
    if (!root)
        return;
    free_tree(root->left);
    free_tree(root->right);
    free(root);
}

static void free_heap_nodes(MinHeap *h)
{
    Node *n;
    while ((n = heap_extract_min(h)) != NULL)
        free_tree(n);
}

Node *build_tree(const unsigned long long freq[256], int *out_of_memory)
{
    MinHeap heap;
    heap_init(&heap);
    *out_of_memory = 0;

    /* One leaf per byte value that appears. Leaves use the byte as their order. */
    for (int b = 0; b < 256; b++) {
        if (freq[b] == 0)
            continue;
        Node *leaf = new_node((unsigned char)b, freq[b], b, NULL, NULL);
        if (!leaf) {
            free_heap_nodes(&heap);
            *out_of_memory = 1;
            return NULL;
        }
        heap_insert(&heap, leaf);
    }

    if (heap.size == 0)
        return NULL;

    /* Repeatedly merge the two smallest nodes until one is left.
     * Internal nodes get orders 256, 257, ... in the order they're created. */
    int next_order = 256;
    while (heap.size > 1) {
        Node *a = heap_extract_min(&heap);
        Node *b = heap_extract_min(&heap);
        Node *parent = new_node(0, a->freq + b->freq, next_order++, a, b);
        if (!parent) {
            free_tree(a);
            free_tree(b);
            free_heap_nodes(&heap);
            *out_of_memory = 1;
            return NULL;
        }
        heap_insert(&heap, parent);
    }
    return heap_extract_min(&heap);
}

/* ---------- codes ---------- */

static void build_codes_rec(const Node *n, unsigned char path[256], int depth, Code codes[256])
{
    if (!n->left && !n->right) {
        codes[n->byte].len = depth;
        memcpy(codes[n->byte].bits, path, (size_t)depth);
        return;
    }
    path[depth] = 0;
    build_codes_rec(n->left, path, depth + 1, codes);
    path[depth] = 1;
    build_codes_rec(n->right, path, depth + 1, codes);
}

void build_codes(const Node *root, Code codes[256])
{
    for (int i = 0; i < 256; i++)
        codes[i].len = 0;
    if (!root)
        return;
    /* If there's only one distinct byte, the root is a leaf and its code is empty:
     * the decoder just repeats that byte, so no bits are needed. */
    unsigned char path[256];
    build_codes_rec(root, path, 0, codes);
}

/* ---------- compression ---------- */

HuffResult compress_file(const char *input, const char *output, HuffStats *stats)
{
    unsigned long long freq[256];
    if (count_frequencies(input, freq) != 0)
        return HUFF_ERR_OPEN_INPUT;

    unsigned long long total = 0;
    unsigned int distinct = 0;
    for (int b = 0; b < 256; b++) {
        total += freq[b];
        if (freq[b] > 0)
            distinct++;
    }

    FILE *in = fopen(input, "rb");
    if (!in)
        return HUFF_ERR_OPEN_INPUT;
    FILE *out = fopen(output, "wb");
    if (!out) {
        fclose(in);
        return HUFF_ERR_OPEN_OUTPUT;
    }

    HuffResult result = HUFF_OK;
    Node *root = NULL;

    /* Header */
    if (fwrite(MAGIC, 1, 4, out) != 4 || write_u64(out, total) != 0) {
        result = HUFF_ERR_WRITE;
        goto done;
    }

    if (total > 0) {
        if (write_u16(out, distinct) != 0) {
            result = HUFF_ERR_WRITE;
            goto done;
        }
        for (int b = 0; b < 256; b++) {
            if (freq[b] == 0)
                continue;
            if (fputc(b, out) == EOF || write_u64(out, freq[b]) != 0) {
                result = HUFF_ERR_WRITE;
                goto done;
            }
        }

        int oom;
        root = build_tree(freq, &oom);
        if (!root) {
            result = HUFF_ERR_MEMORY;
            goto done;
        }

        static Code codes[256];   /* static: about 65 KB, too big to put on the stack comfortably */
        build_codes(root, codes);

        /* Encode every byte of the input using its code. */
        BitWriter bw;
        bw_init(&bw, out);
        int c;
        while ((c = fgetc(in)) != EOF) {
            const Code *code = &codes[c];
            for (int i = 0; i < code->len; i++) {
                if (bw_write_bit(&bw, code->bits[i]) != 0) {
                    result = HUFF_ERR_WRITE;
                    goto done;
                }
            }
        }
        if (ferror(in)) {
            result = HUFF_ERR_READ;
            goto done;
        }
        if (bw_flush(&bw) != 0) {
            result = HUFF_ERR_WRITE;
            goto done;
        }
    }

done:
    free_tree(root);
    fclose(in);
    if (fclose(out) != 0 && result == HUFF_OK)
        result = HUFF_ERR_WRITE;

    if (result == HUFF_OK && stats) {
        stats->input_bytes = total;
        FILE *check = fopen(output, "rb");
        long long size = check ? file_size(check) : -1;
        if (check)
            fclose(check);
        stats->output_bytes = size < 0 ? 0 : (unsigned long long)size;
    }
    if (result != HUFF_OK)
        remove(output);   /* don't leave a half-written file behind */
    return result;
}

/* ---------- decompression ---------- */

HuffResult decompress_file(const char *input, const char *output, HuffStats *stats)
{
    FILE *in = fopen(input, "rb");
    if (!in)
        return HUFF_ERR_OPEN_INPUT;

    long long in_size = file_size(in);

    /* Read and check the header before creating the output file. */
    char magic[4];
    unsigned long long total;
    if (fread(magic, 1, 4, in) != 4 || memcmp(magic, MAGIC, 4) != 0 ||
        read_u64(in, &total) != 0) {
        fclose(in);
        return HUFF_ERR_BAD_FORMAT;
    }

    unsigned long long freq[256] = { 0 };
    unsigned long long sum = 0;
    if (total > 0) {
        unsigned int distinct;
        if (read_u16(in, &distinct) != 0 || distinct < 1 || distinct > 256) {
            fclose(in);
            return HUFF_ERR_BAD_FORMAT;
        }
        for (unsigned int i = 0; i < distinct; i++) {
            int b = fgetc(in);
            unsigned long long f;
            if (b == EOF || read_u64(in, &f) != 0 || f == 0 || freq[b] != 0) {
                fclose(in);
                return HUFF_ERR_BAD_FORMAT;
            }
            freq[b] = f;
            sum += f;
        }
        if (sum != total) {
            fclose(in);
            return HUFF_ERR_BAD_FORMAT;
        }
    }

    FILE *out = fopen(output, "wb");
    if (!out) {
        fclose(in);
        return HUFF_ERR_OPEN_OUTPUT;
    }

    HuffResult result = HUFF_OK;
    Node *root = NULL;

    if (total > 0) {
        int oom;
        root = build_tree(freq, &oom);
        if (!root) {
            result = HUFF_ERR_MEMORY;
            goto done;
        }

        if (!root->left && !root->right) {
            /* Only one distinct byte: write it 'total' times. */
            for (unsigned long long i = 0; i < total; i++) {
                if (fputc(root->byte, out) == EOF) {
                    result = HUFF_ERR_WRITE;
                    goto done;
                }
            }
        } else {
            /* Walk the tree bit by bit: 0 = left, 1 = right. Output a byte at each leaf. */
            BitReader br;
            br_init(&br, in);
            unsigned long long written = 0;
            const Node *n = root;
            while (written < total) {
                int bit = br_read_bit(&br);
                if (bit < 0) {
                    result = HUFF_ERR_BAD_FORMAT;   /* file ended too early */
                    goto done;
                }
                n = bit ? n->right : n->left;
                if (!n->left && !n->right) {
                    if (fputc(n->byte, out) == EOF) {
                        result = HUFF_ERR_WRITE;
                        goto done;
                    }
                    written++;
                    n = root;
                }
            }
        }
    }

done:
    free_tree(root);
    fclose(in);
    if (fclose(out) != 0 && result == HUFF_OK)
        result = HUFF_ERR_WRITE;

    if (result == HUFF_OK && stats) {
        stats->input_bytes = in_size < 0 ? 0 : (unsigned long long)in_size;
        stats->output_bytes = total;
    }
    if (result != HUFF_OK)
        remove(output);
    return result;
}

const char *huff_error_message(HuffResult r)
{
    switch (r) {
    case HUFF_OK:              return "success";
    case HUFF_ERR_OPEN_INPUT:  return "can't open input file";
    case HUFF_ERR_OPEN_OUTPUT: return "can't create output file";
    case HUFF_ERR_READ:        return "error reading input file";
    case HUFF_ERR_WRITE:       return "error writing output file";
    case HUFF_ERR_MEMORY:      return "out of memory";
    case HUFF_ERR_BAD_FORMAT:  return "input is not a valid .huf file (or it is damaged)";
    }
    return "unknown error";
}