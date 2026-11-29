/* searching.h - iterative / recursive binary search + record lookup + search menu */
#ifndef SEARCHING_H
#define SEARCHING_H
#include "models.h"

typedef int (*KeyFn)(const void *elem);

int linear_search(const void *base, size_t n, size_t size, int key, KeyFn kf);
int binary_search_iter(const void *base, size_t n, size_t size, int key, KeyFn kf);
int binary_search_rec(const void *base, long lo, long hi, size_t size, int key, KeyFn kf);

int key_call(const void *e);
int key_ambulance(const void *e);
int key_hospital(const void *e);

/* all three arrays are kept sorted by ID, so binary search always works */
int find_call_index(int id);
int find_ambulance_index(int id);
int find_hospital_index(int id);

void search_menu(void);
void searching_demo(void);

#endif
