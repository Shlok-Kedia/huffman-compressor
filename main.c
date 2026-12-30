#include <stdio.h>
#include <string.h>

#include "freq.h"
#include "huffman.h"

static void print_usage(const char *prog)
{
    fprintf(stderr,
            "Usage:\n"
            "  %s -c <input> <output>   compress a file\n"
            "  %s -d <input> <output>   decompress a file\n"
            "  %s -f <input>            show byte frequencies\n",
            prog, prog, prog);
}

int main(int argc, char *argv[])
{
    if (argc == 3 && strcmp(argv[1], "-f") == 0) {
        unsigned long long freq[256];
        if (count_frequencies(argv[2], freq) != 0) {
            fprintf(stderr, "Error: can't open file '%s'\n", argv[2]);
            return 1;
        }
        print_frequencies(freq);
        return 0;
    }

    if (argc != 4 || (strcmp(argv[1], "-c") != 0 && strcmp(argv[1], "-d") != 0)) {
        print_usage(argv[0]);
        return 1;
    }

    const char *input = argv[2];
    const char *output = argv[3];
    if (strcmp(input, output) == 0) {
        fprintf(stderr, "Error: input and output must be different files\n");
        return 1;
    }

    HuffStats stats;
    int compressing = strcmp(argv[1], "-c") == 0;
    HuffResult r = compressing ? compress_file(input, output, &stats)
                               : decompress_file(input, output, &stats);

    if (r != HUFF_OK) {
        fprintf(stderr, "Error: %s\n", huff_error_message(r));
        return 1;
    }

    if (compressing) {
        printf("Compressed %llu bytes -> %llu bytes", stats.input_bytes, stats.output_bytes);
        if (stats.input_bytes > 0)
            printf(" (%.1f%% of original)",
                   100.0 * (double)stats.output_bytes / (double)stats.input_bytes);
        printf("\n");
    } else {
        printf("Decompressed %llu bytes -> %llu bytes\n", stats.input_bytes, stats.output_bytes);
    }
    return 0;
}