/* greedy.h - Activity selection, interval partitioning, fractional knapsack, Huffman coding */
#ifndef GREEDY_H
#define GREEDY_H

#include <stddef.h>
#define HUFF_MAXCODE 64

typedef struct { char name[32]; int start; int finish; } Interval;
typedef struct { char name[32]; double weight; double value; } SupplyItem;
typedef struct {
    char code[256][HUFF_MAXCODE];
    int freq[256];
    int symbols;
    long original_bits, compressed_bits;
} HuffResult;

int activity_selection(const Interval *a, int n, int selected[]);   /* returns count; indices into a */
int interval_partition(const Interval *a, int n, int assign[]);     /* returns resources used */
double fractional_knapsack(const SupplyItem *it, int n, double cap, double taken[]);
int huffman_roundtrip(const char *text, HuffResult *r, char *decoded, size_t cap);  /* 1 = lossless */

void greedy_demo_activity(void);
void greedy_demo_partition(void);
void greedy_demo_fractional(void);
void greedy_demo_huffman(void);

#endif
