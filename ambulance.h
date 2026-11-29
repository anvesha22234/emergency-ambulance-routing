/* ambulance.h - ambulance management */
#ifndef AMBULANCE_H
#define AMBULANCE_H
#include "models.h"

int ambulance_add(int id, const char *plate, int location, AmbStatus status);
int ambulance_set_status(int id, AmbStatus status);   /* only AVAILABLE <-> UNAVAILABLE by hand */
int ambulance_count_status(AmbStatus s);
const char *ambulance_status_name(AmbStatus s);
void print_ambulance_table(const Ambulance *list, int n);
void ui_add_ambulance(void);
void ui_view_ambulances(void);

#endif
