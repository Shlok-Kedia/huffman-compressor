#include <stdio.h>
//#include "heap.h"

// Note: Remove this typedef if it is already defined inside heap.h
#ifndef MAX_HEAP
#define MAX_HEAP 100
#endif

typedef struct
{
    int data[MAX_HEAP];
    int size;
} MinHeap;

void heap_init(MinHeap *h)
{
    h->size = 0;
}

void heap_insert(MinHeap *h, int value)
{
    if (h->size >= MAX_HEAP)
    {
        printf("Heap is full!\n");
        return;
    }

    int index = h->size;
    h->data[index] = value;
    h->size++;

    // Sift up
    while (index != 0)
    {
        int parent = (index - 1) / 2;
        if (h->data[index] < h->data[parent])
        {
            int temp = h->data[index];
            h->data[index] = h->data[parent];
            h->data[parent] = temp;
            index = parent;
        }
        else
        {
            break;
        }
    }
}

int heap_extract_min(MinHeap *h)
{
    if (h->size <= 0)
    {
        printf("Heap is empty!\n");
        return -1; // Error value
    }

    int min_val = h->data[0];
    h->size--;
    h->data[0] = h->data[h->size];

    // Sift down
    int index = 0;
    while (1)
    {
        int left = 2 * index + 1;
        int right = 2 * index + 2;
        int smallest = index;

        if (left < h->size && h->data[left] < h->data[smallest])
            smallest = left;
        if (right < h->size && h->data[right] < h->data[smallest])
            smallest = right;

        if (smallest != index)
        {
            int temp = h->data[index];
            h->data[index] = h->data[smallest];
            h->data[smallest] = temp;
            index = smallest;
        }
        else
        {
            break;
        }
    }

    return min_val;
}

void heap_print(const MinHeap *h)
{
    for (int i = 0; i < h->size; i++)
    {
        printf("%d ", h->data[i]);
    }
    printf("\n");
}

int main(void)
{
    MinHeap h;
    heap_init(&h);

    int initial[] = {5, 3, 8, 1, 9, 2};
    for (int i = 0; i < 6; i++)
    {
        heap_insert(&h, initial[i]);
    }

    heap_insert(&h, 0);
    int min_val = heap_extract_min(&h);
    printf("Extracted min: %d\n", min_val);
    printf("Heap elements: ");
    heap_print(&h);

    return 0;
}