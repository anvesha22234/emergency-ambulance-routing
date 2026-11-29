/* string_matching.c - four classic string matching algorithms */
#include "string_matching.h"
#include "models.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void record(SMResult *r, int p) {
    if (r->count < SM_MAXPOS) r->pos[r->count] = p;
    r->count++;
}
static int check_args(const char *t, const char *p, SMResult *r) {
    if (!t || !p || !r || p[0] == '\0') return 0;
    memset(r, 0, sizeof *r);
    return 1;
}

/* Naive: O((n-m+1)m) worst case, O(n) typical */
int sm_naive(const char *text, const char *pat, SMResult *r) {
    if (!check_args(text, pat, r)) return -1;
    size_t n = strlen(text), m = strlen(pat);
    for (size_t i = 0; i + m <= n; i++) {
        size_t j = 0;
        while (j < m) { r->comparisons++; if (text[i + j] != pat[j]) break; j++; }
        if (j == m) record(r, (int)i);
    }
    return r->count;
}

/* Rabin-Karp: rolling hash, expected O(n+m), worst O(nm) */
int sm_rabin_karp(const char *text, const char *pat, SMResult *r) {
    if (!check_args(text, pat, r)) return -1;
    const unsigned long long d = 256, q = 1000003ULL;
    size_t n = strlen(text), m = strlen(pat);
    if (m > n) return 0;
    unsigned long long h = 1, hp = 0, ht = 0;
    for (size_t i = 0; i + 1 < m; i++) h = (h * d) % q;
    for (size_t i = 0; i < m; i++) {
        hp = (d * hp + (unsigned char)pat[i]) % q;
        ht = (d * ht + (unsigned char)text[i]) % q;
    }
    for (size_t s = 0; s + m <= n; s++) {
        r->comparisons++;                              /* one hash comparison */
        if (hp == ht) {
            size_t j = 0;
            while (j < m && text[s + j] == pat[j]) { j++; r->comparisons++; }
            if (j == m) record(r, (int)s); else r->spurious++;
        }
        if (s + m < n)
            ht = (d * (ht + q - ((unsigned char)text[s] * h) % q) + (unsigned char)text[s + m]) % q;
    }
    return r->count;
}

/* Finite automaton: preprocessing O(m*|Sigma|), matching O(n) */
int sm_automaton(const char *text, const char *pat, SMResult *r) {
    if (!check_args(text, pat, r)) return -1;
    size_t n = strlen(text), m = strlen(pat);
    int *delta = calloc((m + 1) * 256, sizeof(int));
    if (!delta) return -1;
    delta[(unsigned char)pat[0]] = 1;
    size_t x = 0;
    for (size_t j = 1; j <= m; j++) {
        for (int c = 0; c < 256; c++) delta[j * 256 + (size_t)c] = delta[x * 256 + (size_t)c];
        if (j < m) {
            delta[j * 256 + (unsigned char)pat[j]] = (int)j + 1;
            x = (size_t)delta[x * 256 + (unsigned char)pat[j]];
        }
    }
    size_t state = 0;
    for (size_t i = 0; i < n; i++) {
        state = (size_t)delta[state * 256 + (unsigned char)text[i]];
        r->comparisons++;                              /* one table lookup per text char */
        if (state == m) record(r, (int)(i + 1 - m));
    }
    free(delta);
    return r->count;
}

/* KMP: prefix function O(m) + matching O(n) */
int sm_kmp(const char *text, const char *pat, SMResult *r) {
    if (!check_args(text, pat, r)) return -1;
    size_t n = strlen(text), m = strlen(pat);
    int *pi = malloc(m * sizeof(int));
    if (!pi) return -1;
    pi[0] = 0;
    size_t k = 0;
    for (size_t i = 1; i < m; i++) {
        while (k > 0 && pat[k] != pat[i]) { r->comparisons++; k = (size_t)pi[k - 1]; }
        r->comparisons++;
        if (pat[k] == pat[i]) k++;
        pi[i] = (int)k;
    }
    k = 0;
    for (size_t i = 0; i < n; i++) {
        while (k > 0 && pat[k] != text[i]) { r->comparisons++; k = (size_t)pi[k - 1]; }
        r->comparisons++;
        if (pat[k] == text[i]) k++;
        if (k == m) { record(r, (int)(i + 1 - m)); k = (size_t)pi[k - 1]; }
    }
    free(pi);
    return r->count;
}

int text_contains_ci(const char *text, const char *pat) {
    char t[512], p[128];
    to_lower_copy(t, sizeof t, text);
    to_lower_copy(p, sizeof p, pat);
    SMResult r;
    return sm_kmp(t, p, &r) > 0;
}

void string_matching_demo(void) {
    print_title("DEMO: String matching (Naive / Rabin-Karp / Automaton / KMP)");
    const char *text = "patient unconscious near market, severe bleeding from leg, bleeding controlled by bystander";
    const char *pat = "bleeding";
    printf(" Text   : %s\n Pattern: %s\n\n", text, pat);
    printf(" %-18s %8s %14s %10s\n", "Algorithm", "Matches", "Comparisons", "Spurious");
    print_rule(56);
    SMResult r;
    sm_naive(text, pat, &r);       printf(" %-18s %8d %14ld %10s\n", "Naive", r.count, r.comparisons, "-");
    sm_rabin_karp(text, pat, &r);  printf(" %-18s %8d %14ld %10d\n", "Rabin-Karp", r.count, r.comparisons, r.spurious);
    sm_automaton(text, pat, &r);   printf(" %-18s %8d %14ld %10s\n", "Finite automaton", r.count, r.comparisons, "-");
    sm_kmp(text, pat, &r);         printf(" %-18s %8d %14ld %10s\n", "KMP", r.count, r.comparisons, "-");
    printf(" First positions (KMP):");
    for (int i = 0; i < r.count && i < SM_MAXPOS; i++) printf(" %d", r.pos[i]);
    printf("\n Project use: searching emergency descriptions / types / locations / medical keywords\n"
           " (menu 12) and automatic priority escalation by keywords such as 'unconscious'.\n");
}
