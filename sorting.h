/* sorting.h - manual Merge Sort / Quick Sort (generic, function-pointer comparators) */
#ifndef SORTING_H
#define SORTING_H
#include "models.h"

typedef int (*CmpFn)(const void *, const void *);
typedef enum { PIVOT_LAST, PIVOT_MEDIAN3 } PivotRule;
typedef struct { int index; int id; int distance; } AmbCandidate;

void merge_sort(void *base, size_t n, size_t size, CmpFn cmp);
void quick_sort(void *base, size_t n, size_t size, CmpFn cmp, PivotRule rule);
void insertion_sort(void *base, size_t n, size_t size, CmpFn cmp);
int is_sorted(const void *base, size_t n, size_t size, CmpFn cmp);

int cmp_call_priority_time(const void *a, const void *b);
int cmp_call_arrival(const void *a, const void *b);
int cmp_call_id(const void *a, const void *b);
int cmp_amb_candidate(const void *a, const void *b);
int cmp_amb_id(const void *a, const void *b);
int cmp_amb_status(const void *a, const void *b);
int cmp_hosp_id(const void *a, const void *b);
int cmp_hosp_beds_desc(const void *a, const void *b);
int cmp_edge_weight(const void *a, const void *b);

void sort_menu(void);
void sorting_demo(void);

#endif
