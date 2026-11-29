/* demo_data.c - 10 locations, 15 roads, 6 ambulances, 5 hospitals, 3 operators, 12 calls */
#include "demo_data.h"
#include "models.h"
#include "graph.h"
#include "ambulance.h"
#include "hospital.h"
#include "emergency.h"
#include "searching.h"
#include <string.h>

void load_demo_data(void) {
    system_reset();
    static const char *loc[] = {"Central Station", "Old Town", "Riverside", "Airport Road", "University Campus",
                                "Industrial Zone", "Lakeview", "Railway Junction", "Market Square", "Green Park"};
    for (int i = 0; i < 10; i++) location_add(loc[i]);
    static const int roads[][3] = {{0,1,4},{0,2,3},{0,7,6},{1,2,2},{1,8,5},{2,3,7},{2,4,4},{3,4,3},{3,6,6},
                                   {4,5,5},{5,6,4},{5,9,6},{6,9,3},{7,8,3},{8,9,7}};
    for (size_t i = 0; i < sizeof roads / sizeof roads[0]; i++) road_add(roads[i][0], roads[i][1], roads[i][2]);

    ambulance_add(101, "UK07-AMB-101", 0, AMB_AVAILABLE);
    ambulance_add(102, "UK07-AMB-102", 3, AMB_AVAILABLE);
    ambulance_add(103, "UK07-AMB-103", 5, AMB_AVAILABLE);
    ambulance_add(104, "UK07-AMB-104", 6, AMB_AVAILABLE);
    ambulance_add(105, "UK07-AMB-105", 8, AMB_UNAVAILABLE);      /* under maintenance */
    ambulance_add(106, "UK07-AMB-106", 1, AMB_AVAILABLE);

    hospital_add(1, "City General Hospital", 1, 12, 5);
    hospital_add(2, "Lakeview Medical Centre", 6, 8, 1);          /* low capacity */
    hospital_add(3, "University Hospital", 4, 20, 9);
    hospital_add(4, "Riverside Clinic", 2, 6, 2);
    hospital_add(5, "Industrial Trauma Centre", 5, 10, 4);

    static const char *opn[] = {"Anita Rawat", "Rohan Mehta", "Meera Kapoor"};
    for (int i = 0; i < 3; i++) {
        g_sys.operators[i].id = i + 1; str_copy(g_sys.operators[i].name, NAME_LEN, opn[i]); g_sys.operators[i].level = i + 1;
    }
    g_sys.operator_count = 3;

    /* type indices: 0 Cardiac, 1 Stroke, 3 Road accident, 4 Burns/Fire, 5 Breathing, 6 Fracture, 7 Pregnancy, 8 Fever, 9 Minor, 10 Illness */
    static const struct { const char *name, *phone; int type; const char *desc; int loc; } calls[] = {
        {"Ravi Sharma", "9876501001", 0, "Man collapsed, no pulse", 4},
        {"Sunita Verma", "9876501002", 6, "Wrist fracture after fall", 8},
        {"Amit Negi", "9876501003", 3, "Two vehicles collided near junction", 7},
        {"Priya Joshi", "9876501004", 0, "Elderly woman unconscious, chest pain", 6},
        {"Karan Singh", "9876501005", 9, "Cut on hand while cooking", 9},
        {"Neha Rawat", "9876501006", 7, "Labour pains every 5 minutes", 2},
        {"Mohit Bisht", "9876501007", 4, "Factory fire, workers trapped", 5},
        {"Farah Khan", "9876501008", 1, "Sudden speech loss and weakness", 3},
        {"Deepak Rana", "9876501009", 8, "Child with fever for two days", 1},
        {"Sana Malik", "9876501010", 10, "Stomach ache since morning", 8},
        {"Vikas Thapa", "9876501011", 5, "Asthma attack, difficulty breathing", 4},
        {"Rita Gurung", "9876501012", 6, "Fell from stairs, leg fracture", 0}
    };
    for (size_t i = 0; i < sizeof calls / sizeof calls[0]; i++)
        emergency_create(calls[i].name, calls[i].phone, calls[i].type, calls[i].desc, calls[i].loc, NULL);
    /* the first two calls are history: already completed earlier in the shift */
    for (int i = 0; i < 2; i++) {
        EmergencyCall *c = &g_sys.calls[i];
        c->status = CALL_COMPLETED; c->ambulance_id = 101; c->hospital_id = i == 0 ? 3 : 1; c->amb_dist = 6; c->hosp_dist = 5;
    }
    log_event("Demo data loaded");
}
