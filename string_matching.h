/* string_matching.h - Naive, Rabin-Karp, Finite Automaton, KMP */
#ifndef STRING_MATCHING_H
#define STRING_MATCHING_H

#define SM_MAXPOS 64

typedef struct {
    int count;            /* number of occurrences */
    long comparisons;     /* character comparisons (or automaton steps / hash checks) */
    int spurious;         /* Rabin-Karp false hash hits */
    int pos[SM_MAXPOS];   /* first positions */
} SMResult;

/* Each returns the number of matches (>=0) or -1 on invalid input / allocation failure. */
int sm_naive(const char *text, const char *pat, SMResult *r);
int sm_rabin_karp(const char *text, const char *pat, SMResult *r);
int sm_automaton(const char *text, const char *pat, SMResult *r);
int sm_kmp(const char *text, const char *pat, SMResult *r);

int text_contains_ci(const char *text, const char *pat);   /* case-insensitive KMP test */
void string_matching_demo(void);

#endif
