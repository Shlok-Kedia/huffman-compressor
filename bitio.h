#ifndef BITIO_H
#define BITIO_H

#include <stdio.h>

/* Writes individual bits to a file, packing 8 per byte (most significant bit first). */
typedef struct {
    FILE *fp;
    unsigned char buffer;
    int count;          /* bits currently in buffer (0-7) */
} BitWriter;

void bw_init(BitWriter *bw, FILE *fp);
int  bw_write_bit(BitWriter *bw, int bit);   /* returns -1 on write error */
int  bw_flush(BitWriter *bw);                /* pads the last byte with 0s */

/* Reads individual bits from a file, in the same order BitWriter wrote them. */
typedef struct {
    FILE *fp;
    unsigned char buffer;
    int remaining;      /* unread bits left in buffer */
} BitReader;

void br_init(BitReader *br, FILE *fp);
int  br_read_bit(BitReader *br);             /* returns 0 or 1, or -1 at end of file */

#endif