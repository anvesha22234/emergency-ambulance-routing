/* file_manager.h - text file persistence (standard C stdio) and report generation */
#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H
#include <stdio.h>

extern char g_file_prefix[64];       /* prepended to every file name (used by tests) */
extern int g_load_bad_lines;         /* corrupted lines skipped by the last load */

#define FILE_CALLS "emergency_calls.txt"
#define FILE_AMBULANCES "ambulances.txt"
#define FILE_HOSPITALS "hospitals.txt"
#define FILE_LOCATIONS "locations.txt"
#define FILE_OPERATORS "operators.txt"
#define FILE_REPORT "reports.txt"

int fm_save_all(void);               /* 0 = OK, ERR_FILE otherwise */
int fm_load_all(void);               /* returns number of files found (0 = nothing loaded, state untouched) */
void fm_describe_format(void);
void report_write(FILE *out, int to_console);
int report_generate(void);
void ui_save(void);
void ui_load(void);

#endif
