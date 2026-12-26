#include <stdio.h>

int main(int argc, char * argv[])
{
    if(argc!=2)
    {
    printf("Error command line argument expects 2 input only");
    return 1;
    }
    FILE * fp;
    fp=fopen(argv[1],"rb");
    if(!fp)
    {
        printf("Error can't open file");
        return 1;
    }
    unsigned long freq[256]={0};
    int c;
    while((c=fgetc(fp))!=EOF)
    {
        freq[c]++;
    }
    fclose(fp);
    int t=0;
    while(t<256)
    {
        if(freq[t]!=0)
        {
            if (t >= 32 && t <= 126)
                printf("'%c' (%d): %lu\n", t, t, freq[t]);
            else
                printf("byte %d: %lu\n", t, freq[t]);
        }
        t++;
    }
    return 0;
}