#include <stdio.h>
#include "freq.h"

int count_frequencies(const char *filename, unsigned long long freq[256])
{
    for (int i = 0; i < 256; i++)
        freq[i] = 0;

    FILE *fp = fopen(filename, "rb");
    if (!fp)
        return -1;

    int c;
    while ((c = fgetc(fp)) != EOF)
        freq[c]++;

    int failed = ferror(fp);
    fclose(fp);
    return failed ? -1 : 0;
}

void print_frequencies(const unsigned long long freq[256])
{
    for (int t = 0; t < 256; t++) {
        if (freq[t] == 0)
            continue;
        if (t >= 32 && t <= 126)
            printf("'%c' (%d): %llu\n", t, t, freq[t]);
        else
            printf("byte %d: %llu\n", t, freq[t]);
    }
}