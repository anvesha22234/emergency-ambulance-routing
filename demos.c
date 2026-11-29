/* demos.c - "Run DAA Algorithm Demonstrations": every algorithm has a project-related demo */
#include "demos.h"
#include "models.h"
#include "sorting.h"
#include "searching.h"
#include "graph.h"
#include "greedy.h"
#include "dynamic_programming.h"
#include "divide_conquer.h"
#include "backtracking.h"
#include "branch_bound.h"
#include "flow_matching.h"
#include "string_matching.h"
#include "number_theory.h"
#include <stdio.h>

void print_complexity_table(void) {
    print_title("COMPLEXITY TABLE (best / average / worst / space)");
    printf(" %-26s %-11s %-11s %-11s %-9s %s\n", "Algorithm", "Best", "Average", "Worst", "Space", "Project usage");
    print_rule(112);
    static const char *rows[][6] = {
        {"Merge sort", "n log n", "n log n", "n log n", "n", "sort calls (stable)"},
        {"Quick sort (median-of-3)", "n log n", "n log n", "n^2", "log n", "sort ambulances by distance"},
        {"Binary search", "1", "log n", "log n", "1 / log n", "ID lookup (iterative+recursive)"},
        {"Dijkstra (array, V^2)", "V^2", "V^2", "V^2", "V", "ambulance & hospital routes"},
        {"Bellman-Ford", "E", "VE", "VE", "V", "negative-edge validation"},
        {"Floyd-Warshall", "V^3", "V^3", "V^3", "V^2", "all-pairs table, TSP input"},
        {"Prim (matrix)", "V^2", "V^2", "V^2", "V", "minimum road network"},
        {"Kruskal", "E log E", "E log E", "E log E", "E", "minimum road network"},
        {"Activity selection", "n log n", "n log n", "n log n", "n", "task scheduling"},
        {"Interval partitioning", "n log n", "n log n", "n k", "n", "operator/ambulance shifts"},
        {"Fractional knapsack", "n log n", "n log n", "n log n", "n", "limited supplies"},
        {"Huffman coding", "n log n", "n log n", "n log n", "n", "report compression"},
        {"0/1 knapsack (DP)", "nW", "nW", "nW", "nW", "ambulance loading"},
        {"Matrix-chain", "n^3", "n^3", "n^3", "n^2", "table product order"},
        {"LCS", "mn", "mn", "mn", "mn", "duplicate report check"},
        {"Optimal BST", "n^3", "n^3", "n^3", "n^2", "keyword tree"},
        {"TSP (bitmask DP)", "n^2 2^n", "n^2 2^n", "n^2 2^n", "n 2^n", "supply round trip"},
        {"Max subarray (D&C)", "n log n", "n log n", "n log n", "log n", "peak surge window"},
        {"Fast exponentiation", "log n", "log n", "log n", "log n", "modular checks"},
        {"Celebrity (D&C)", "n", "n", "n", "n", "referral hub"},
        {"Strassen", "n^2.81", "n^2.81", "n^2.81", "n^2", "table multiplication"},
        {"N-Queens", "n!-ish", "exp.", "n!", "n", "unit placement"},
        {"Sum of subsets", "-", "2^n", "2^n", "n", "weight packing"},
        {"Knapsack backtracking", "-", "2^n", "2^n", "n", "pruned search"},
        {"Branch & bound (3 kinds)", "-", "<= 2^n", "2^n", "2^n", "FIFO/LIFO/LC comparison"},
        {"Ford-Fulkerson (DFS)", "E", "E f", "E f", "V^2", "hospital capacity flow"},
        {"Bipartite matching", "V", "VE", "VE", "V", "ambulance/operator matching"},
        {"Naive string match", "n", "n", "nm", "1", "keyword search"},
        {"Rabin-Karp", "n+m", "n+m", "nm", "1", "keyword search"},
        {"Finite automaton", "n", "n", "n (+m|S|)", "m|S|", "keyword search"},
        {"KMP", "n+m", "n+m", "n+m", "m", "priority keyword scan"},
        {"Chinese Remainder", "k", "k", "k^2 log M", "k", "counter merge / ID check"},
    };
    for (size_t i = 0; i < sizeof rows / sizeof rows[0]; i++)
        printf(" %-26s %-11s %-11s %-11s %-9s %s\n", rows[i][0], rows[i][1], rows[i][2], rows[i][3], rows[i][4], rows[i][5]);
    printf("\n Project operations: emergency insertion O(log n) (heap push); priority selection O(log n) pop / O(1) peek;\n"
           " ambulance selection O(A*V^2 + A log A); Dijkstra route O(V^2); hospital allocation O(V^2 + H);\n"
           " ID search O(log n); keyword search O(n*len); sorting O(n log n); file save/load O(records).\n");
}
void print_theory_notes(void) {
    print_title("THEORY NOTES");
    printf(" Big O  : upper bound   f(n) <= c*g(n) for n >= n0.     Big Omega: lower bound f(n) >= c*g(n).\n"
           " Big Theta: tight bound (both O and Omega).\n\n"
           " Recurrences:  Merge sort T(n)=2T(n/2)+Theta(n) -> Theta(n log n)   (Master case 2)\n"
           "               Binary search T(n)=T(n/2)+Theta(1) -> Theta(log n)\n"
           "               Quick sort avg T(n)=2T(n/2)+Theta(n) -> n log n; worst T(n)=T(n-1)+Theta(n) -> n^2\n"
           "               Strassen T(n)=7T(n/2)+Theta(n^2) -> Theta(n^log2(7)) = n^2.807 (Master case 1)\n"
           " Master Theorem: T(n)=aT(n/b)+f(n). Compare f(n) with n^(log_b a): smaller -> Theta(n^log_b a);\n"
           "               equal -> Theta(n^log_b a log n); larger (+regularity) -> Theta(f(n)).\n"
           " P  : decision problems solvable in polynomial time.   NP: solutions verifiable in polynomial time.\n"
           " NP-complete: in NP and every NP problem reduces to it (e.g. decision TSP, subset sum, 0/1 knapsack).\n"
           " NP-hard: at least as hard as NP-complete, need not be in NP (e.g. optimisation TSP).\n"
           " Hence the TSP demo is exponential (bitmask DP, n <= 12) while Dijkstra (polynomial) runs every dispatch.\n");
}

static void run(int c) {
    switch (c) {
    case 1: sorting_demo(); break;
    case 2: searching_demo(); break;
    case 3: dijkstra_demo(); break;
    case 4: bellman_ford_demo(); break;
    case 5: floyd_warshall_demo(); break;
    case 6: prim_demo(); break;
    case 7: kruskal_demo(); break;
    case 8: greedy_demo_activity(); break;
    case 9: greedy_demo_partition(); break;
    case 10: greedy_demo_fractional(); break;
    case 11: greedy_demo_huffman(); break;
    case 12: dp_demo_knapsack(); break;
    case 13: dp_demo_matrix_chain(); break;
    case 14: dp_demo_lcs(); break;
    case 15: dp_demo_obst(); break;
    case 16: dp_demo_tsp(); break;
    case 17: dc_demo_max_subarray(); break;
    case 18: dc_demo_power(); break;
    case 19: dc_demo_celebrity(); break;
    case 20: dc_demo_matrix(); break;
    case 21: bt_demo_nqueens(); break;
    case 22: bt_demo_subsets(); break;
    case 23: bt_demo_knapsack(); break;
    case 24: bb_demo(); break;
    case 25: flow_demo_hospitals(); break;
    case 26: match_demo_ambulances(); break;
    case 27: match_demo_operators(); break;
    case 28: string_matching_demo(); break;
    case 29: crt_demo(); break;
    case 30: print_complexity_table(); break;
    case 31: print_theory_notes(); break;
    default: break;
    }
}
void demos_menu(void) {
    for (;;) {
        print_title("DAA ALGORITHM DEMONSTRATIONS");
        printf(" A. Sorting/Searching  1 Merge+Quick sort   2 Binary search (iter+rec)\n"
               " B. Graph              3 Dijkstra  4 Bellman-Ford  5 Floyd-Warshall  6 Prim  7 Kruskal\n"
               " C. Greedy             8 Activity selection  9 Interval partitioning  10 Fractional knapsack  11 Huffman\n"
               " D. Dynamic prog.      12 0/1 knapsack  13 Matrix-chain  14 LCS  15 Optimal BST  16 TSP\n"
               " E. Divide & conquer   17 Max subarray  18 Fast exponentiation  19 Celebrity  20 Classical vs Strassen\n"
               " F. Backtracking       21 N-Queens  22 Sum of subsets  23 0/1 knapsack\n"
               " G. Branch & bound     24 FIFO vs LIFO vs Least-cost\n"
               " H. Flow & matching    25 Ford-Fulkerson (hospitals)  26 Match ambulances  27 Match operators\n"
               " I. String matching    28 Naive / Rabin-Karp / Automaton / KMP\n"
               " J. Number theory      29 Chinese Remainder Theorem\n"
               " K. Theory             30 Complexity table  31 Big-O, recurrences, Master theorem, P/NP\n"
               " 32. Run ALL demonstrations      0. Back\n");
        int c;
        if (!read_int("Choice: ", 0, 32, &c) || c == 0) return;
        if (c == 32) { for (int i = 1; i <= 31; i++) run(i); }
        else run(c);
    }
}
