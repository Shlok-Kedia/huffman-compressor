#include <stdio.h>
// Counts byte frequencies in a file.
// Returns 0 on success, -1 if the file can't be opened.
int count_frequencies(const char *filename, unsigned long freq[256]);

// Prints the non-zero counts.
void print_frequencies(const unsigned long freq[256]);
int main(int argc, char * argv[])
{
    if(argc!=2)
    {
    printf("Error command line argument expects 2 input only");
    return 1;
    }
    unsigned long freq[256]={0};
    count_frequencies(argv[1],freq);
    print_frequencies(freq);
}
int count_frequencies(const char *filename, unsigned long freq[256])
{
    int c;
    FILE * fp=fopen(filename,"rb");
    if(!fp)
    {
        printf("Error can't open file");
        return 1;
    }
    while((c=fgetc(fp))!=EOF)
    {
        freq[c]++;
    }
    fclose(fp);
    
    return 0;
}

void print_frequencies(const unsigned long freq[256])
{
    for(int t=0;t<256;t++)
    {
        if(freq[t]!=0)
        {
            if (t >= 32 && t <= 126)
                printf("'%c' (%d): %lu\n", t, t, freq[t]);
            else
                printf("byte %d: %lu\n", t, freq[t]);
        }
    }
}