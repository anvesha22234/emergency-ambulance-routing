/* hospital.h - hospital management and hospital selection rule */
#ifndef HOSPITAL_H
#define HOSPITAL_H
#include "models.h"

int hospital_add(int id, const char *name, int location, int total_beds, int available_beds);
int hospital_set_capacity(int id, int total_beds, int available_beds);
int hospital_score(const Hospital *h, int distance, Priority p);   /* lower is better */
int hospital_total_available(void);
void print_hospital_table(const Hospital *list, int n);
void ui_add_hospital(void);
void ui_view_hospitals(void);

#endif
