/* models.h - core entities (structures), constants, error codes and the
 * small manual data structures (priority queue, queue, stack) + UI helpers. */
#ifndef MODELS_H
#define MODELS_H

#include <stddef.h>

#define MAX_LOCATIONS 64
#define MAX_CALLS 1000
#define MAX_AMBULANCES 50
#define MAX_HOSPITALS 20
#define MAX_OPERATORS 10
#define NAME_LEN 40
#define PHONE_LEN 16
#define DESC_LEN 100
#define INF_DIST 1000000000
#define LOG_SIZE 30
#define LOG_LEN 100
#define QUEUE_CAP 1024
#define STACK_CAP 1024

/* ANSI colour codes (only printed when g_use_color is non-zero) */
#define CL_RESET "\033[0m"
#define CL_BOLD "\033[1m"
#define CL_RED "\033[31m"
#define CL_GREEN "\033[32m"
#define CL_YELLOW "\033[33m"
#define CL_BLUE "\033[34m"
#define CL_CYAN "\033[36m"

/* Error / result codes shared by every module */
enum {
    ERR_OK = 0,
    ERR_INVALID_INPUT = -1,
    ERR_DUPLICATE = -2,
    ERR_FULL = -3,
    ERR_NOT_FOUND = -4,
    ERR_INVALID_LOCATION = -5,
    ERR_INVALID_PHONE = -6,
    ERR_EMPTY_NAME = -7,
    ERR_INVALID_CAPACITY = -8,
    ERR_INVALID_DISTANCE = -9,
    ERR_INVALID_PRIORITY = -10,
    ERR_STATE = -11,
    ERR_FILE = -12
};

typedef enum { PRI_CRITICAL = 1, PRI_HIGH = 2, PRI_MEDIUM = 3, PRI_LOW = 4 } Priority;
typedef enum { CALL_WAITING = 0, CALL_DISPATCHED = 1, CALL_COMPLETED = 2, CALL_CANCELLED = 3 } CallStatus;
typedef enum { AMB_AVAILABLE = 0, AMB_BUSY = 1, AMB_UNAVAILABLE = 2 } AmbStatus;

/* ---------- Entities ---------- */
typedef struct { int id; char name[NAME_LEN]; } Location;                 /* 5. Location */
typedef struct { int u, v, w; } Edge;                                      /* 6. Road / graph edge */
typedef struct { char name[NAME_LEN]; char phone[PHONE_LEN]; } Caller;    /* 2. Caller */
typedef struct { int id; char name[NAME_LEN]; int level; } Operator;       /* 7. Dispatcher */
typedef struct { int total; int available; } Capacity;                     /* 9. Bed capacity */
typedef struct {                                                           /* 3. Ambulance */
    int id; char plate[NAME_LEN]; int location; AmbStatus status; int current_call;
} Ambulance;
typedef struct {                                                           /* 4. Hospital */
    int id; char name[NAME_LEN]; int location; Capacity beds;
} Hospital;
typedef struct { int nodes[MAX_LOCATIONS]; int count; int distance; } Route; /* 8. Route */
typedef struct {                                                           /* 1. Emergency call */
    int id; Caller caller; char type[NAME_LEN]; char description[DESC_LEN];
    int location; Priority priority; CallStatus status; long arrival;
    int ambulance_id; int hospital_id; int operator_id; int amb_dist; int hosp_dist;
} EmergencyCall;

/* Weighted undirected graph stored as an adjacency matrix (INF_DIST = no road) */
typedef struct { int n; int w[MAX_LOCATIONS][MAX_LOCATIONS]; } Graph;

/* ---------- Manual data structures ---------- */
typedef struct { int id; int priority; long arrival; } PQItem;
typedef struct { PQItem items[MAX_CALLS + 1]; int size; } PriorityQueue; /* binary min-heap in an array */
typedef struct { int data[QUEUE_CAP]; int head, tail, count; } IntQueue;   /* circular FIFO queue */
typedef struct { int data[STACK_CAP]; int top; } IntStack;                 /* LIFO stack */

typedef struct {
    Location locations[MAX_LOCATIONS]; int location_count;
    Graph graph;
    Ambulance ambulances[MAX_AMBULANCES]; int ambulance_count;
    Hospital hospitals[MAX_HOSPITALS]; int hospital_count;
    Operator operators[MAX_OPERATORS]; int operator_count;
    EmergencyCall calls[MAX_CALLS]; int call_count;
    PriorityQueue waiting;
    long next_arrival; int next_call_id; int overload_alerts;
    char log[LOG_SIZE][LOG_LEN]; int log_count;
} SystemState;

extern SystemState g_sys;
extern int g_use_color;
extern int g_eof;

/* priority queue (heap) */
void pq_init(PriorityQueue *q);
int pq_push(PriorityQueue *q, PQItem it);
int pq_pop(PriorityQueue *q, PQItem *out);
int pq_peek(const PriorityQueue *q, PQItem *out);
/* queue & stack */
void queue_init(IntQueue *q);
int queue_push(IntQueue *q, int v);
int queue_pop(IntQueue *q, int *v);
int queue_empty(const IntQueue *q);
void stack_init(IntStack *s);
int stack_push(IntStack *s, int v);
int stack_pop(IntStack *s, int *v);
int stack_empty(const IntStack *s);

/* utilities */
const char *clr(const char *code);
void str_copy(char *dst, size_t n, const char *src);
int read_line(const char *prompt, char *buf, size_t size);
int read_int(const char *prompt, long lo, long hi, int *out);
int valid_name(const char *s);
int valid_phone(const char *s);
void to_lower_copy(char *dst, size_t n, const char *src);
void print_title(const char *title);
void print_rule(int width);
const char *err_text(int code);
void system_reset(void);
void log_event(const char *fmt, ...);

#endif
