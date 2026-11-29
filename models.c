/* models.c - global state, heap/queue/stack, input helpers and UI helpers */
#include "models.h"
#include "graph.h"
#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

SystemState g_sys;
int g_use_color = 1;
int g_eof = 0;

const char *clr(const char *code) { return g_use_color ? code : ""; }

/* ---- Priority queue: binary min-heap, key = (priority, arrival) ---- */
static int pq_less(const PQItem *a, const PQItem *b) {
    if (a->priority != b->priority) return a->priority < b->priority;
    return a->arrival < b->arrival;   /* same priority: earlier arrival first */
}
void pq_init(PriorityQueue *q) { q->size = 0; }
int pq_push(PriorityQueue *q, PQItem it) {
    if (q->size >= MAX_CALLS) return ERR_FULL;
    int i = q->size++;
    q->items[i] = it;
    while (i > 0) {
        int p = (i - 1) / 2;
        if (!pq_less(&q->items[i], &q->items[p])) break;
        PQItem t = q->items[i]; q->items[i] = q->items[p]; q->items[p] = t;
        i = p;
    }
    return ERR_OK;
}
int pq_peek(const PriorityQueue *q, PQItem *out) {
    if (q->size == 0) return ERR_NOT_FOUND;
    *out = q->items[0];
    return ERR_OK;
}
int pq_pop(PriorityQueue *q, PQItem *out) {
    if (q->size == 0) return ERR_NOT_FOUND;
    *out = q->items[0];
    q->items[0] = q->items[--q->size];
    int i = 0;
    for (;;) {
        int l = 2 * i + 1, r = l + 1, m = i;
        if (l < q->size && pq_less(&q->items[l], &q->items[m])) m = l;
        if (r < q->size && pq_less(&q->items[r], &q->items[m])) m = r;
        if (m == i) break;
        PQItem t = q->items[i]; q->items[i] = q->items[m]; q->items[m] = t;
        i = m;
    }
    return ERR_OK;
}

/* ---- Circular queue ---- */
void queue_init(IntQueue *q) { q->head = q->tail = q->count = 0; }
int queue_push(IntQueue *q, int v) {
    if (q->count >= QUEUE_CAP) return ERR_FULL;
    q->data[q->tail] = v; q->tail = (q->tail + 1) % QUEUE_CAP; q->count++;
    return ERR_OK;
}
int queue_pop(IntQueue *q, int *v) {
    if (q->count == 0) return ERR_NOT_FOUND;
    *v = q->data[q->head]; q->head = (q->head + 1) % QUEUE_CAP; q->count--;
    return ERR_OK;
}
int queue_empty(const IntQueue *q) { return q->count == 0; }

/* ---- Stack ---- */
void stack_init(IntStack *s) { s->top = 0; }
int stack_push(IntStack *s, int v) {
    if (s->top >= STACK_CAP) return ERR_FULL;
    s->data[s->top++] = v;
    return ERR_OK;
}
int stack_pop(IntStack *s, int *v) {
    if (s->top == 0) return ERR_NOT_FOUND;
    *v = s->data[--s->top];
    return ERR_OK;
}
int stack_empty(const IntStack *s) { return s->top == 0; }

/* ---- String / input helpers ---- */
void str_copy(char *dst, size_t n, const char *src) {
    if (n == 0) return;
    size_t l = strlen(src);
    if (l >= n) l = n - 1;
    memcpy(dst, src, l);
    dst[l] = '\0';
}
void to_lower_copy(char *dst, size_t n, const char *src) {
    size_t i = 0;
    for (; src[i] && i + 1 < n; i++) dst[i] = (char)tolower((unsigned char)src[i]);
    dst[i] = '\0';
}
static void trim_inplace(char *s) {
    size_t len = strlen(s), a = 0;
    while (len > 0 && isspace((unsigned char)s[len - 1])) s[--len] = '\0';
    while (s[a] && isspace((unsigned char)s[a])) a++;
    if (a > 0) memmove(s, s + a, strlen(s + a) + 1);
}
/* Reads one line safely. Returns 0 on EOF. '|' is replaced (file separator). */
int read_line(const char *prompt, char *buf, size_t size) {
    if (prompt) { printf("%s", prompt); fflush(stdout); }
    if (!fgets(buf, (int)size, stdin)) { g_eof = 1; buf[0] = '\0'; return 0; }
    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') buf[len - 1] = '\0';
    else { int ch; while ((ch = getchar()) != '\n' && ch != EOF) { } }
    for (char *p = buf; *p; p++) if (*p == '|' || iscntrl((unsigned char)*p)) *p = ' ';
    trim_inplace(buf);
    return 1;
}
/* Reads an integer in [lo,hi]; keeps asking until valid. Returns 0 on EOF. */
int read_int(const char *prompt, long lo, long hi, int *out) {
    char buf[64];
    for (;;) {
        if (!read_line(prompt, buf, sizeof buf)) return 0;
        if (buf[0] == '\0') { printf(" ! Input cannot be empty.\n"); continue; }
        char *end; errno = 0;
        long v = strtol(buf, &end, 10);
        if (*end != '\0' || errno == ERANGE) { printf(" ! '%s' is not a valid whole number.\n", buf); continue; }
        if (v < lo || v > hi) { printf(" ! Value must be between %ld and %ld.\n", lo, hi); continue; }
        *out = (int)v;
        return 1;
    }
}
int valid_name(const char *s) {
    if (!s) return 0;
    int alnum = 0;
    for (; *s; s++) {
        unsigned char c = (unsigned char)*s;
        if (iscntrl(c) || c == '|') return 0;
        if (isalnum(c)) alnum = 1;
    }
    return alnum;
}
int valid_phone(const char *s) {
    if (!s) return 0;
    size_t i = 0, digits = 0;
    if (s[0] == '+') i = 1;
    for (; s[i]; i++) {
        if (!isdigit((unsigned char)s[i])) return 0;
        digits++;
    }
    return digits >= 7 && digits <= 15;
}
void print_rule(int width) {
    for (int i = 0; i < width; i++) putchar('-');
    putchar('\n');
}
void print_title(const char *title) {
    const int w = 72;
    printf("\n%s+", clr(CL_CYAN));
    for (int i = 0; i < w - 2; i++) putchar('=');
    printf("+\n| %s%-*.*s%s%s |\n+", clr(CL_BOLD), w - 4, w - 4, title, clr(CL_RESET), clr(CL_CYAN));
    for (int i = 0; i < w - 2; i++) putchar('=');
    printf("+%s\n", clr(CL_RESET));
}
const char *err_text(int code) {
    switch (code) {
    case ERR_OK: return "OK";
    case ERR_INVALID_INPUT: return "Invalid input value";
    case ERR_DUPLICATE: return "Duplicate ID or name";
    case ERR_FULL: return "Storage is full";
    case ERR_NOT_FOUND: return "Record not found";
    case ERR_INVALID_LOCATION: return "Invalid location";
    case ERR_INVALID_PHONE: return "Invalid phone number (7-15 digits, optional leading +)";
    case ERR_EMPTY_NAME: return "Name is empty or contains illegal characters";
    case ERR_INVALID_CAPACITY: return "Invalid hospital capacity";
    case ERR_INVALID_DISTANCE: return "Invalid road distance (must be 1..100000)";
    case ERR_INVALID_PRIORITY: return "Invalid priority (must be 1..4)";
    case ERR_STATE: return "Operation not allowed in the current state";
    case ERR_FILE: return "File operation failed";
    default: return "Unknown error";
    }
}
void system_reset(void) {
    memset(&g_sys, 0, sizeof g_sys);
    graph_init(&g_sys.graph, 0);
    pq_init(&g_sys.waiting);
    g_sys.next_call_id = 1001;
    g_sys.next_arrival = 1;
}
void log_event(const char *fmt, ...) {
    char buf[LOG_LEN];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    if (g_sys.log_count == LOG_SIZE) {
        memmove(g_sys.log[0], g_sys.log[1], (size_t)(LOG_SIZE - 1) * LOG_LEN);
        g_sys.log_count--;
    }
    str_copy(g_sys.log[g_sys.log_count++], LOG_LEN, buf);
}
