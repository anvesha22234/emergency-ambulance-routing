/* emergency.h - emergency calls, priority rules and the dispatch process */
#ifndef EMERGENCY_H
#define EMERGENCY_H
#include "models.h"

typedef enum {
    DISPATCH_OK = 0, DISPATCH_NO_CALLS, DISPATCH_NO_AMBULANCE, DISPATCH_NO_HOSPITAL, DISPATCH_UNREACHABLE
} DispatchCode;

typedef struct {
    int call_idx, amb_idx, hosp_idx;
    int amb_dist, hosp_dist, hosp_score, candidates;
    Route to_scene, to_hospital;
} DispatchPlan;

int emergency_type_count(void);
const char *emergency_type_name(int idx);
Priority emergency_assign_priority(int type_idx, const char *description);
int emergency_create(const char *name, const char *phone, int type_idx, const char *desc, int location, int *out_id);
int emergency_peek_next(void);                         /* index of highest-priority waiting call or -1 */
int emergency_plan(int call_idx, DispatchPlan *plan);  /* NO side effects; returns DispatchCode */
int emergency_commit(const DispatchPlan *plan);        /* applies the plan */
int emergency_dispatch_next(DispatchPlan *plan);       /* peek + plan + commit; returns DispatchCode */
int emergency_complete(int call_id);
int emergency_cancel(int call_id);
int emergency_count_status(CallStatus s);

const char *priority_name(Priority p);
const char *call_status_name(CallStatus s);
const char *dispatch_code_text(int code);

void print_call_table_header(void);
void print_call_row(const EmergencyCall *c);
void print_call_table(const EmergencyCall *list, int n);
void print_call_detail(const EmergencyCall *c);
void print_overload_status(void);

void ui_add_emergency(void);
void ui_view_calls(void);
void ui_process_next(void);
void ui_dispatch(void);
void ui_complete_menu(void);

#endif
