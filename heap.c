#include "heap.h"

/* Returns 1 if a should come before b: smaller frequency first,
 * and on a tie, smaller order. The tie-break makes the tree identical
 * every time it's built from the same counts, which the decoder relies on. */
static int less_than(const Node *a, const Node *b)
{
    if (a->freq != b->freq)
        return a->freq < b->freq;
    return a->order < b->order;
}

static void swap(Node **a, Node **b)
{
    Node *tmp = *a;
    *a = *b;
    *b = tmp;
}

void heap_init(MinHeap *h)
{
    h->size = 0;
}

int heap_insert(MinHeap *h, Node *node)
{
    if (h->size >= MAX_HEAP)
        return -1;

    /* Add at the end, then sift up while smaller than the parent. */
    int i = h->size++;
    h->data[i] = node;
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (!less_than(h->data[i], h->data[parent]))
            break;
        swap(&h->data[i], &h->data[parent]);
        i = parent;
    }
    return 0;
}

Node *heap_extract_min(MinHeap *h)
{
    if (h->size == 0)
        return 0;

    Node *min = h->data[0];

    /* Move the last item to the top, then sift down. */
    h->data[0] = h->data[--h->size];
    int i = 0;
    for (;;) {
        int left = 2 * i + 1;
        int right = 2 * i + 2;
        int smallest = i;

        if (left < h->size && less_than(h->data[left], h->data[smallest]))
            smallest = left;
        if (right < h->size && less_than(h->data[right], h->data[smallest]))
            smallest = right;
        if (smallest == i)
            break;

        swap(&h->data[i], &h->data[smallest]);
        i = smallest;
    }
    return min;
}
    