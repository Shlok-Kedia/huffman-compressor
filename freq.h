#ifndef FREQ_H
#define FREQ_H

/* Counts how many times each byte value (0-255) appears in a file.
 * freq must have 256 entries; they are reset to 0 first.
 * Returns 0 on success, -1 if the file can't be opened or read. */
int count_frequencies(const char *filename, unsigned long long freq[256]);

/* Prints every byte value whose count is non-zero. */
void print_frequencies(const unsigned long long freq[256]);

#endif