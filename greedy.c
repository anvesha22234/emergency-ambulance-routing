/* greedy.c - greedy algorithms mapped to control-centre problems */
#include "greedy.h"
#include "models.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Activity selection: sort by finish time, take every compatible task. O(n log n) */
int activity_selection(const Interval *a, int n, int selected[]) {
    int idx[64];
    if (n <= 0 || n > 64) return 0;
    for (int i = 0; i < n; i++) idx[i] = i;
    for (int i = 1; i < n; i++) {                       /* insertion sort of indices by finish */
        int k = idx[i], j = i - 1;
        while (j >= 0 && a[idx[j]].finish > a[k].finish) { idx[j + 1] = idx[j]; j--; }
        idx[j + 1] = k;
    }
    int cnt = 0, last = -1;
    for (int i = 0; i < n; i++)
        if (cnt == 0 || a[idx[i]].start >= last) { selected[cnt++] = idx[i]; last = a[idx[i]].finish; }
    return cnt;
}

/* Interval partitioning: sort by start, reuse the first resource that is free. O(n log n + nk) */
int interval_partition(const Interval *a, int n, int assign[]) {
    int idx[64], endt[64], k = 0;
    if (n <= 0 || n > 64) return 0;
    for (int i = 0; i < n; i++) idx[i] = i;
    for (int i = 1; i < n; i++) {
        int t = idx[i], j = i - 1;
        while (j >= 0 && a[idx[j]].start > a[t].start) { idx[j + 1] = idx[j]; j--; }
        idx[j + 1] = t;
    }
    for (int i = 0; i < n; i++) {
        int t = idx[i], r = -1;
        for (int j = 0; j < k; j++) if (endt[j] <= a[t].start) { r = j; break; }
        if (r < 0) r = k++;
        endt[r] = a[t].finish;
        assign[t] = r;
    }
    return k;
}

/* Fractional knapsack: best value/weight ratio first. O(n log n) */
double fractional_knapsack(const SupplyItem *it, int n, double cap, double taken[]) {
    int idx[64];
    if (n <= 0 || n > 64 || cap < 0) return 0;
    for (int i = 0; i < n; i++) { idx[i] = i; taken[i] = 0; }
    for (int i = 1; i < n; i++) {
        int t = idx[i], j = i - 1;
        while (j >= 0 && it[idx[j]].value / it[idx[j]].weight < it[t].value / it[t].weight) { idx[j + 1] = idx[j]; j--; }
        idx[j + 1] = t;
    }
    double total = 0;
    for (int i = 0; i < n && cap > 0; i++) {
        const SupplyItem *s = &it[idx[i]];
        double take = s->weight <= cap ? s->weight : cap;
        taken[idx[i]] = take / s->weight;
        total += s->value * taken[idx[i]];
        cap -= take;
    }
    return total;
}

/* ---------------- Huffman coding ---------------- */
typedef struct HNode { int sym; long freq; struct HNode *l, *r; } HNode;
static HNode *hn_new(int sym, long f, HNode *l, HNode *r) {
    HNode *n = malloc(sizeof *n);
    if (n) { n->sym = sym; n->freq = f; n->l = l; n->r = r; }
    return n;
}
static void hn_free(HNode *n) { if (n) { hn_free(n->l); hn_free(n->r); free(n); } }
static void heap_down(HNode **h, int n, int i) {
    for (;;) {
        int l = 2 * i + 1, r = l + 1, m = i;
        if (l < n && h[l]->freq < h[m]->freq) m = l;
        if (r < n && h[r]->freq < h[m]->freq) m = r;
        if (m == i) return;
        HNode *t = h[i]; h[i] = h[m]; h[m] = t; i = m;
    }
}
static int assign_codes(const HNode *n, char *buf, int depth, HuffResult *r) {
    if (!n->l && !n->r) {
        if (depth == 0) { buf[0] = '0'; depth = 1; }
        buf[depth] = '\0';
        strcpy(r->code[n->sym], buf);
        return 1;
    }
    if (depth >= HUFF_MAXCODE - 2) return 0;
    buf[depth] = '0'; if (!assign_codes(n->l, buf, depth + 1, r)) return 0;
    buf[depth] = '1'; return assign_codes(n->r, buf, depth + 1, r);
}
int huffman_roundtrip(const char *text, HuffResult *r, char *decoded, size_t cap) {
    size_t len = strlen(text);
    if (len == 0 || !r) return 0;
    memset(r, 0, sizeof *r);
    for (size_t i = 0; i < len; i++) r->freq[(unsigned char)text[i]]++;
    HNode *heap[512]; int n = 0;
    for (int c = 0; c < 256; c++) if (r->freq[c]) { heap[n] = hn_new(c, r->freq[c], NULL, NULL); if (!heap[n]) goto fail; n++; }
    r->symbols = n;
    for (int i = n - 1; i >= 0; i--) heap_down(heap, n, i);
    while (n > 1) {                                      /* merge the two rarest symbols */
        HNode *a = heap[0]; heap[0] = heap[--n]; heap_down(heap, n, 0);
        HNode *b = heap[0];
        HNode *p = hn_new(-1, a->freq + b->freq, a, b);
        if (!p) { hn_free(a); goto fail; }
        heap[0] = p; heap_down(heap, n, 0);
    }
    {
        HNode *root = heap[0];
        char buf[HUFF_MAXCODE];
        if (!assign_codes(root, buf, 0, r)) { hn_free(root); return 0; }
        r->original_bits = (long)len * 8;
        for (size_t i = 0; i < len; i++) r->compressed_bits += (long)strlen(r->code[(unsigned char)text[i]]);
        /* decode by walking the tree to prove the encoding is lossless */
        size_t o = 0; const HNode *cur = root;
        for (size_t i = 0; i < len; i++) {
            const char *cd = r->code[(unsigned char)text[i]];
            for (const char *p = cd; *p; p++) {
                if (cur->l || cur->r) cur = (*p == '0') ? cur->l : cur->r;
                if (!cur->l && !cur->r) { if (o + 1 < cap) decoded[o] = (char)cur->sym; o++; cur = root; }
            }
        }
        if (cap) decoded[o < cap ? o : cap - 1] = '\0';
        hn_free(root);
        return o == len && strncmp(decoded, text, len) == 0;
    }
fail:
    for (int i = 0; i < n; i++) hn_free(heap[i]);
    return 0;
}

/* ---------------- demos ---------------- */
static const Interval TASKS[] = {
    {"Crew briefing", 1, 4}, {"Ambulance wash", 3, 5}, {"Oxygen refill", 0, 6}, {"Radio check", 5, 7},
    {"Drug stock audit", 3, 9}, {"Driver training", 5, 9}, {"Fuel refill", 6, 10}, {"Hospital liaison", 8, 11},
    {"Report filing", 8, 12}, {"Vehicle inspection", 2, 14}, {"Shift handover", 12, 16}
};
#define NTASKS ((int)(sizeof TASKS / sizeof TASKS[0]))

void greedy_demo_activity(void) {
    print_title("DEMO: Activity selection - scheduling emergency tasks");
    int sel[64], c = activity_selection(TASKS, NTASKS, sel);
    printf(" %d tasks offered, one operator can attend at most %d non-overlapping tasks:\n", NTASKS, c);
    for (int i = 0; i < c; i++) printf("  %-20s %2d - %2d\n", TASKS[sel[i]].name, TASKS[sel[i]].start, TASKS[sel[i]].finish);
    printf(" Greedy rule: always pick the compatible task that FINISHES first.\n");
}
void greedy_demo_partition(void) {
    print_title("DEMO: Interval partitioning - scheduling ambulances / operators");
    int as[64], k = interval_partition(TASKS, NTASKS, as);
    printf(" All %d tasks can be covered with the minimum of %d crew(s)/station(s):\n", NTASKS, k);
    for (int r = 0; r < k; r++) {
        printf("  Crew %d:", r + 1);
        for (int i = 0; i < NTASKS; i++) if (as[i] == r) printf(" [%s %d-%d]", TASKS[i].name, TASKS[i].start, TASKS[i].finish);
        printf("\n");
    }
}
void greedy_demo_fractional(void) {
    print_title("DEMO: Fractional knapsack - limited medical supplies");
    SupplyItem it[] = { {"Oxygen cylinder", 10, 60}, {"Defibrillator", 8, 100}, {"Trauma kit", 5, 50},
                        {"IV fluids", 6, 30}, {"Splint set", 2, 12}, {"Blood units", 4, 80} };
    double taken[6], cap = 20, v = fractional_knapsack(it, 6, cap, taken);
    printf(" Ambulance can carry %.0f kg. Items taken by value-per-kg ratio:\n", cap);
    for (int i = 0; i < 6; i++) if (taken[i] > 0) printf("  %-16s %5.1f%% of %4.1f kg (value %.1f)\n", it[i].name, taken[i] * 100, it[i].weight, it[i].value * taken[i]);
    printf(" Total urgency value = %.1f. Fractional items model divisible supplies (fluids, oxygen).\n", v);
}
void greedy_demo_huffman(void) {
    print_title("DEMO: Huffman coding - compressing emergency report text");
    const char *text = "patient unconscious after road accident near market square, severe bleeding, ambulance requested";
    static HuffResult r;
    char dec[256];
    int ok = huffman_roundtrip(text, &r, dec, sizeof dec);
    printf(" Text (%zu chars): %s\n Distinct symbols: %d\n Codes (most frequent get the shortest codes):\n", strlen(text), text, r.symbols);
    for (int c = 0; c < 256; c++) if (r.freq[c] >= 5) printf("   '%c' (freq %d) -> %s\n", c == ' ' ? '_' : c, r.freq[c], r.code[c]);
    printf(" Original %ld bits, compressed %ld bits (%.1f%% of original). Decoded text matches: %s\n",
           r.original_bits, r.compressed_bits, r.original_bits ? 100.0 * (double)r.compressed_bits / (double)r.original_bits : 0.0, ok ? "YES" : "NO");
}
