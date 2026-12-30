//bitio.c
#include "bitio.h"

void bw_init(BitWriter *bw, FILE *fp)
{
    bw->fp = fp;
    bw->buffer = 0;
    bw->count = 0;
}

int bw_write_bit(BitWriter *bw, int bit)
{
    bw->buffer = (unsigned char)((bw->buffer << 1) | (bit & 1));
    bw->count++;
    if (bw->count == 8) {
        if (fputc(bw->buffer, bw->fp) == EOF)
            return -1;
        bw->buffer = 0;
        bw->count = 0;
    }
    return 0;
}

int bw_flush(BitWriter *bw)
{
    if (bw->count == 0)
        return 0;
    /* Shift the remaining bits to the top of the byte; the low bits become 0. */
    bw->buffer = (unsigned char)(bw->buffer << (8 - bw->count));
    bw->count = 0;
    return fputc(bw->buffer, bw->fp) == EOF ? -1 : 0;
}

void br_init(BitReader *br, FILE *fp)
{
    br->fp = fp;
    br->buffer = 0;
    br->remaining = 0;
}

int br_read_bit(BitReader *br)
{
    if (br->remaining == 0) {
        int c = fgetc(br->fp);
        if (c == EOF)
            return -1;
        br->buffer = (unsigned char)c;
        br->remaining = 8;
    }
    br->remaining--;
    return (br->buffer >> br->remaining) & 1;
}