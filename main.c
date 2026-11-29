/* main.c - console menu of the Smart Emergency Ambulance Routing and Hospital Allocation System */
#include "models.h"
#include "emergency.h"
#include "ambulance.h"
#include "hospital.h"
#include "graph.h"
#include "searching.h"
#include "sorting.h"
#include "demos.h"
#include "benchmark.h"
#include "file_manager.h"
#include "demo_data.h"
#include "tests.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void print_menu(void) {
    int waiting = emergency_count_status(CALL_WAITING);
    int free_amb = ambulance_count_status(AMB_AVAILABLE);
    int free_beds = hospital_total_available();
    const char *status = (waiting > free_amb || free_beds == 0) ? "OVERLOAD / BUSY" : "READY";
    const char *status_color = (waiting > free_amb || free_beds == 0) ? CL_RED : CL_GREEN;

    printf("\n%s+==============================================================================+\n", clr(CL_CYAN));
    printf("|%s%s                 SMART EMERGENCY MANAGEMENT SYSTEM                       %s%s|\n",
           clr(CL_BOLD), clr(CL_CYAN), clr(CL_RESET), clr(CL_CYAN));
    printf("|                 Ambulance Routing & Hospital Allocation                     |\n");
    printf("+==============================================================================+%s\n", clr(CL_RESET));

    printf("%s+-------------------------- LIVE SYSTEM STATUS -------------------------------+%s\n", clr(CL_BLUE), clr(CL_RESET));
    printf("  Waiting Emergencies : %s%-3d%s     Available Ambulances : %s%d / %d%s\n",
           clr(CL_YELLOW), waiting, clr(CL_RESET), clr(CL_GREEN), free_amb, g_sys.ambulance_count, clr(CL_RESET));
    printf("  Available Beds      : %s%-3d%s     System Status        : %s%s%s\n",
           clr(CL_GREEN), free_beds, clr(CL_RESET), clr(status_color), status, clr(CL_RESET));
    print_overload_status();

    printf("%s+-------------------------------------+--------------------------------------+%s\n", clr(CL_CYAN), clr(CL_RESET));
    printf("| %sEMERGENCY MANAGEMENT%s                | %sRESOURCES & HOSPITALS%s                |\n",
           clr(CL_BOLD), clr(CL_RESET), clr(CL_BOLD), clr(CL_RESET));
    printf("+-------------------------------------+--------------------------------------+\n");
    printf("| [1]  Add Emergency Call             | [6]  Add Ambulance                   |\n");
    printf("| [2]  View Emergency Calls           | [7]  View Ambulances                 |\n");
    printf("| [3]  Process Next Emergency         | [8]  Add Hospital                    |\n");
    printf("| [4]  Dispatch Ambulance             | [9]  View Hospitals                  |\n");
    printf("| [5]  Complete Emergency             |                                      |\n");
    printf("+-------------------------------------+--------------------------------------+\n");
    printf("| %sROUTING & RECORDS%s                   | %sDAA & PERFORMANCE%s                  |\n",
           clr(CL_BOLD), clr(CL_RESET), clr(CL_BOLD), clr(CL_RESET));
    printf("+-------------------------------------+--------------------------------------+\n");
    printf("| [10] Display Location Graph         | [14] Algorithm Demonstrations        |\n");
    printf("| [11] Find Shortest Route            | [15] Benchmark Tests                 |\n");
    printf("| [12] Search Records                 | [20] Run Self Tests                  |\n");
    printf("| [13] Sort Records                   | [21] Toggle Colours                  |\n");
    printf("+-------------------------------------+--------------------------------------+\n");
    printf("| %sDATA & REPORTS%s                                                              |\n", clr(CL_BOLD), clr(CL_RESET));
    printf("+------------------------------------------------------------------------------+\n");
    printf("| [16] Generate Reports   [17] Save Data   [18] Load Data   [19] Reset Demo   |\n");
    printf("+------------------------------------------------------------------------------+\n");
    printf("|                              %s[0] EXIT SYSTEM%s                                 |\n", clr(CL_RED), clr(CL_RESET));
    printf("+==============================================================================+\n");
}


int main(int argc, char **argv) {
    int test = 0, demo = 0, bench = 0;
    if (getenv("NO_COLOR")) g_use_color = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--no-color")) g_use_color = 0;
        else if (!strcmp(argv[i], "--test")) test = 1;
        else if (!strcmp(argv[i], "--demo")) demo = 1;
        else if (!strcmp(argv[i], "--bench")) bench = 1;
        else { printf("Usage: %s [--demo] [--test] [--bench] [--no-color]\n", argv[0]); return 1; }
    }
    system_reset();
    if (test) return run_all_tests() == 0 ? 0 : 1;
    if (bench) return benchmark_run_all() == 0 ? 0 : 1;
    if (demo) { load_demo_data(); printf(" Demo data loaded.\n"); }
    else {
        int n = fm_load_all();
        if (n == 0) { printf(" No saved data found - loading built-in demo data.\n"); load_demo_data(); }
        else printf(" Loaded saved data from %d file(s).%s\n", n, g_load_bad_lines ? " (some bad lines were skipped)" : "");
    }
    while (!g_eof) {
        print_menu();
        int c;
        if (!read_int("Enter choice (0-21): ", 0, 21, &c)) break;
        switch (c) {
        case 1: ui_add_emergency(); break;
        case 2: ui_view_calls(); break;
        case 3: ui_process_next(); break;
        case 4: ui_dispatch(); break;
        case 5: ui_complete_menu(); break;
        case 6: ui_add_ambulance(); break;
        case 7: ui_view_ambulances(); break;
        case 8: ui_add_hospital(); break;
        case 9: ui_view_hospitals(); break;
        case 10: graph_display(); graph_menu(); break;
        case 11: ui_find_route(); break;
        case 12: search_menu(); break;
        case 13: sort_menu(); break;
        case 14: demos_menu(); break;
        case 15: benchmark_run_all(); break;
        case 16: report_generate(); break;
        case 17: ui_save(); break;
        case 18: ui_load(); break;
        case 19: {
            char ans[8];
            if (!read_line(" Replace ALL current data with demo data? (y/n): ", ans, sizeof ans)) break;
            if (ans[0] == 'y' || ans[0] == 'Y') { load_demo_data(); printf(" Demo data loaded.\n"); }
            else printf(" Cancelled.\n");
            break;
        }
        case 20: run_all_tests(); break;
        case 21: g_use_color = !g_use_color; printf(" Colours %s.\n", g_use_color ? "ON" : "OFF"); break;
        default: break;
        }
        if (c == 0) {
            char ans[8];
            if (!read_line(" Save data before exit? (y/n): ", ans, sizeof ans) || ans[0] == 'y' || ans[0] == 'Y') {
                if (fm_save_all() == ERR_OK) printf(" Data saved.\n"); else printf(" ! Save failed.\n");
            }
            printf(" Goodbye.\n");
            break;
        }
    }
    return 0;
}
