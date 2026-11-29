# Smart Emergency Ambulance Routing and Hospital Allocation System

A Design and Analysis of Algorithms (DAA) project written **only in C17** (standard library only, console menu).
It simulates an emergency control centre: calls are prioritised, the nearest ambulance and the best hospital are
selected with graph algorithms, resources are updated, and the whole algorithm syllabus is demonstrated and benchmarked.

## 1. Problem statement
Emergency calls arrive continuously. Operators must decide *which call first*, *which ambulance*, *which road route* and
*which hospital* so that critical patients are served quickly while ambulances and hospital beds are used sensibly.

## 2. Objectives
Build a working dispatch system; apply the DAA techniques (sorting, graphs, greedy, DP, D&C, backtracking, branch and bound,
flow/matching, string matching, number theory) to real sub-problems; measure and analyse their complexity.

## 3. Scope
Single control centre, static road network (km), single patient per ambulance trip, text-file persistence, terminal UI.

## 4. Features (all 27 required)
Add/validate/store calls; automatic priority (Critical/High/Medium/Low); view, sort, search calls; manage ambulances and
hospitals; weighted road graph; Dijkstra routing; nearest ambulance; hospital choice by distance + priority + capacity;
dispatch (ambulance busy, bed reserved); complete/cancel (ambulance released, bed restored); active/completed lists;
overload alerts; save/load; reports; benchmarks; self tests; demo mode.

## 5. Technologies / 6. Why only C
GCC, C17, `stdio.h stdlib.h string.h math.h limits.h time.h ctype.h errno.h stdarg.h stddef.h`. No other language, GUI
or library. C forces every data structure (heap, queue, stack, adjacency matrix, Huffman tree) and every algorithm to be
written by hand, which is exactly what a DAA course assesses. `qsort`/`bsearch` are **not** used.

## 7. Build, run, test
```
make            # = gcc -std=c17 -Wall -Wextra -pedantic -O2 *.c -o emergency_system -lm
make run        # interactive menu (loads saved files, or demo data if none exist)
make test       # 99 automated checks (17 required scenarios + algorithm correctness)
make bench      # benchmark tables -> console + benchmark_report.txt
make clean
./emergency_system --demo --no-color     # options: --demo --test --bench --no-color  (NO_COLOR env var also works)
```
Direct command: `gcc -std=c17 -Wall -Wextra -pedantic -O2 *.c -o emergency_system -lm` (compiles with zero warnings).

## 8. Architecture
```
main.c            menu loop (21 options + 0)             tests.c        self tests (no main -> *.c compiles)
models.h/.c       structs, heap, queue, stack, input     demos.c        DAA demo menu, complexity table, theory
emergency.h/.c    calls, priority rule, dispatch logic   benchmark.c    clock() benchmarks -> table + file
ambulance.*  hospital.*  graph.*  (road network, Dijkstra, Bellman-Ford, Floyd-Warshall, Prim, Kruskal)
sorting.* searching.* string_matching.* greedy.* dynamic_programming.* divide_conquer.*
backtracking.* branch_bound.* flow_matching.* number_theory.*  file_manager.* (files + reports)  demo_data.*
```
Added beyond the suggested list: `divide_conquer`, `demos`, `tests`, `demo_data` (modular, still only C).
Layering: core functions (`emergency_create`, `emergency_plan`, `emergency_commit`, ...) never print or read input, so tests
call them directly; `ui_*` functions do the prompting.

## 9. Entities -> C structures
Emergency Call `EmergencyCall`; Caller `Caller`; Ambulance `Ambulance`; Hospital `Hospital`; Location `Location`; Road `Edge`
(+ `Graph` matrix); Operator `Operator`; Route `Route`; Bed capacity `Capacity {total, available}`.

## 10. Data structures
Structures, arrays (all records, sorted by ID), strings, **binary min-heap priority queue** (`PriorityQueue`), **circular queue**
(`IntQueue`, used in BFS max-flow), **stack** (`IntStack`, rebuilds routes, event log), adjacency **matrix** (`Graph`) and
adjacency list display, function pointers (`CmpFn`, `KeyFn`, celebrity `knows`), file handling, `malloc` only for merge-sort
buffers, Huffman tree, DP tables, B&B frontier, Strassen blocks, loader copy.

## 11. Dispatch workflow (implemented in `emergency.c`)
1. `emergency_create` validates input -> assigns priority -> pushes `(priority, arrival)` into the heap.
2. Menu 3 previews / menu 4 runs `emergency_dispatch_next`: peek the heap top (stale cancelled entries are discarded lazily).
3. For each **available** ambulance run Dijkstra to the scene; unreachable ones are dropped; candidates are quick-sorted by (distance, id); the first wins.
4. Dijkstra from the scene to every hospital **with free beds**; the lowest *hospital score* wins.
5. Commit: ambulance BUSY, bed -1, call DISPATCHED, route and totals shown. If no ambulance / no hospital / disconnected -> overload alert, **nothing changes**, the call keeps its queue place.
6. Menu 5 completes: ambulance AVAILABLE and moved to the hospital location, bed +1 (never above total). Cancelling a dispatched call releases both too.

### Selection rules in simple words
* **Which call first?** Lowest priority number first (1 Critical, 2 High, 3 Medium, 4 Low). Same priority: earlier arrival tick first.
* **Priority** = base priority of the emergency type, which description keywords may only *raise* (e.g. "unconscious" -> Critical, "trapped" -> High; found with KMP).
* **Which ambulance?** The available one with the shortest road distance to the scene (ties: smaller ID).
* **Which hospital?** `score = distance + crowding penalty`, penalty = occupancy% divided by 0 / 10 / 5 / 2 for Critical / High / Medium / Low. Lowest score wins. Critical patients simply go to the nearest hospital with a bed; low-priority patients are steered to emptier hospitals so scarce beds stay free for critical cases.

## 12. Algorithm -> feature mapping
| Area | Algorithm | Where it is used |
|---|---|---|
| Sort/Search | Merge sort, Quick sort | sort calls by priority/time; sort ambulance candidates by distance; Sort menu (13) |
| | Iterative / recursive binary search | every ID lookup (`find_call_index` iterative, `find_ambulance_index` recursive) |
| Graph | Dijkstra | ambulance->scene and scene->hospital routes, menu 11 |
| | Bellman-Ford | validates negative edges / cycles (demo 4, test 14), compared in benchmark |
| | Floyd-Warshall | all-pairs table (menu 10 -> 6, demo 5), TSP input |
| | Prim, Kruskal | minimum road network (menu 10 -> 4/5, demos 6/7) |
| Greedy | Activity selection / Interval partitioning | scheduling emergency tasks / crews |
| | Fractional knapsack / Huffman | limited supplies / compressing report text |
| DP | 0/1 knapsack, Matrix-chain, LCS, OBST, TSP | ambulance loading, table products, duplicate reports, keyword tree, supply round trip |
| D&C | Max subarray, fast exponentiation, celebrity, classical + Strassen matmul | surge window, modular checks, referral hub, travel-time tables |
| Backtracking | N-Queens, sum of subsets, 0/1 knapsack | unit placement, weight packing, pruned loading |
| B&B | FIFO, LIFO, least-cost | same knapsack compared by nodes generated/expanded/frontier |
| Flow/Matching | Ford-Fulkerson (DFS) + Edmonds-Karp (BFS), Kuhn matching | hospital capacity flow (25), ambulances<->calls (26), operators<->calls (27) |
| Strings | Naive, Rabin-Karp, Finite automaton, KMP | search descriptions/types/locations/keywords (menu 12), keyword priority escalation, demo 28 |
| Number theory | Chinese Remainder Theorem | merging distributed counters, verifying report IDs (demo 29) |

## 13. Input / output and files
Every prompt validates input (empty, non-numeric, out of range, duplicate, bad phone, bad location, bad capacity, negative distance, full arrays,
bad menu choice, EOF). The program never aborts on bad input. Text files, one record per line, fields separated by `|`, `#` = comment:
```
locations.txt        L|id|name          E|from|to|km
ambulances.txt       id|plate|location|status(0 avail,1 busy,2 unavailable)|current_call
hospitals.txt        id|name|location|total_beds|available_beds
operators.txt        id|name|level
emergency_calls.txt  id|caller|phone|type|description|location|priority|status|arrival|ambulance|hospital|operator|amb_km|hosp_km
reports.txt          generated summary (menu 16)          benchmark_report.txt (menu 15)
```
Safety: saves go to `<file>.tmp` and replace the old file only if the write succeeded; loads work on a copy of the state, skip and count bad
lines, drop duplicate IDs, rebuild the priority queue, and leave current data untouched if no file exists.

## 14. Demo data (menu 19, `--demo`)
10 locations, 15 roads, 6 ambulances (#105 unavailable), 5 hospitals (Lakeview has 1 free bed), 3 operators, 12 calls (2 already completed,
10 waiting: 2 critical + 1 keyword-escalated critical, high, medium and low calls).

## 15. Testing plan (`make test`, 99 checks)
| # | Scenario | Expected |
|---|---|---|
| 1 | Normal dispatch | ambulance busy, bed -1, call dispatched |
| 2 | Critical vs low | critical served first |
| 3 | Same priority | earlier arrival first |
| 4 | No ambulance (also only unavailable ones) | `NO_AMBULANCE`, call stays waiting, alert counted |
| 5 | No hospital | `NO_HOSPITAL`, ambulance not consumed |
| 6 | Capacity reaches zero | next call finds no bed |
| 7 | Completion / cancel | ambulance available at hospital, bed restored, no double completion |
| 8 | Invalid input | each bad value rejected with its error, nothing stored |
| 9 | Duplicate IDs / names / roads | `ERR_DUPLICATE` |
| 10 | Empty data | no crash, `NO_CALLS`, not-found lookups |
| 11 | One-location graph | distance 0, MST 0, dispatch works |
| 12 | Disconnected graph | `UNREACHABLE`, no route, Prim reaches 1 node |
| 13 | 1000 calls | 1001st rejected, heap order verified, binary search works |
| 14 | Invalid road distance | 0/negative rejected; Bellman-Ford detects negative cycle |
| 15 | File not found | nothing loaded, state untouched, save error reported |
| 16 | Corrupted file + round trip | valid lines kept, bad lines counted, full round trip OK |
| 17 | Search with no match | -1 / 0 matches |
| 18 | Algorithm correctness | sorts agree; Dijkstra=BF=FW; Prim=Kruskal; knapsack DP=BT=B&B; known results for matrix-chain 15125, LCS 4, OBST 2.75, TSP 80, N-Queens 92, max flow 23, CRT 23 ... |

## 16. Benchmarks (`make bench`)
Suites: sorting (merge, quick-last-pivot, quick-median-of-3), searching (linear, binary iterative/recursive), shortest paths + MST
(Dijkstra, Bellman-Ford, Floyd-Warshall, Prim, Kruskal), string matching (4 algorithms), knapsack (DP, backtracking, B&B).
Datasets: small / medium / large / adversarial (sorted input for last-pivot quick sort, all-miss searches, complete graphs, `aaaa..` text,
equal value/weight ratio knapsack). Reported: time via `clock()`, records, correctness vs a reference, quality/work, plus a memory discussion.
Example from one run: sorted 10 000 records, last-pivot quick sort ~412 ms vs merge sort ~0.6 ms and median-of-3 ~0.7 ms (the O(n^2) worst case).

## 17. Complexity analysis
| Algorithm | Best | Average | Worst | Space | Note |
|---|---|---|---|---|---|
| Merge sort | n log n | n log n | n log n | n | T(n)=2T(n/2)+Theta(n) |
| Quick sort | n log n | n log n | n^2 | log n | T(n)=T(n-1)+n worst; median-of-3 avoids sorted-input worst case |
| Binary search | 1 | log n | log n | 1 / log n | T(n)=T(n/2)+1 |
| Dijkstra (array) | V^2 | V^2 | V^2 | V | non-negative weights |
| Bellman-Ford | E | VE | VE | V | negative edges, cycle detection |
| Floyd-Warshall | V^3 | V^3 | V^3 | V^2 | all pairs |
| Prim (matrix) / Kruskal | V^2 / E log E | same | same | V / E | MST |
| Activity sel. / Huffman / fractional knapsack | n log n | n log n | n log n | n | greedy, sort dominates |
| Interval partitioning | n log n | n log n | nk | n | k = resources |
| 0/1 knapsack DP | nW | nW | nW | nW | pseudo-polynomial |
| Matrix-chain / OBST | n^3 | n^3 | n^3 | n^2 | |
| LCS | mn | mn | mn | mn | |
| TSP bitmask DP | n^2 2^n | n^2 2^n | n^2 2^n | n 2^n | NP-hard |
| Max subarray D&C | n log n | n log n | n log n | log n | T(n)=2T(n/2)+n |
| Fast exponentiation | log n | log n | log n | log n | T(n)=T(n/2)+1 |
| Celebrity | n | n | n | n | |
| Classical / Strassen matmul | n^3 / n^2.81 | | | n^2 | Strassen T(n)=7T(n/2)+Theta(n^2) |
| N-Queens, subset sum, knapsack BT/B&B | | exponential | n! / 2^n | n / 2^n | pruning helps in practice |
| Ford-Fulkerson / Edmonds-Karp | E | E f | E f / VE^2 | V^2 | f = max flow value |
| Bipartite matching (Kuhn) | V | VE | VE | V | |
| Naive / Rabin-Karp / Automaton / KMP | n / n+m / n / n+m | same | nm / nm / n / n+m | 1 / 1 / m\|S\| / m | |
| Chinese Remainder | k | k | k^2 log M | k | |

**Project operations:** emergency insertion O(log n) (heap push); priority selection O(1) peek / O(log n) pop;
ambulance selection O(A V^2 + A log A); Dijkstra route O(V^2); hospital allocation O(V^2 + H); ID search O(log n);
keyword search O(n * text length); sorting O(n log n); file save/load O(records); sorted insertion of ID arrays O(n).

**Theory.** Big O: upper bound f<=c g for n>=n0. Big Omega: lower bound. Big Theta: both (tight). Master Theorem for T(n)=aT(n/b)+f(n): compare f(n) with
n^(log_b a): f smaller -> Theta(n^(log_b a)); equal -> Theta(n^(log_b a) log n); larger (regularity) -> Theta(f(n)). Merge sort is case 2, Strassen case 1.
P: solvable in polynomial time. NP: solution verifiable in polynomial time. NP-complete: in NP and NP-hard (decision TSP, subset sum, decision knapsack).
NP-hard: at least as hard as every NP problem (optimisation TSP). The dispatch itself uses only polynomial algorithms; TSP is limited to <=12 cities.

## 18. Limitations
Static distances (no traffic), one patient per trip, no ambulance relocation planning between calls, array limits (1000 calls, 50 ambulances, 20 hospitals, 64 locations),
Dijkstra O(V^2) (fine for 64 nodes), logical arrival ticks instead of wall-clock time, no concurrency, text files not encrypted.

## 19. Future scope
Time-dependent edge weights, A* search, binary-heap Dijkstra for large maps, ambulance pre-positioning, multi-patient incidents, hospital specialities,
real GPS data import, network/multi-user operation, authentication and audit logs.

## 20. Ethical and safety considerations
This is an educational simulation, **not** for real emergency use. Real systems need medical triage standards, clinician oversight, fairness
(no area or group should systematically receive slower service), privacy protection for caller names/phones (data minimisation, access control, retention limits),
fail-safe behaviour and human override. Priority keywords are simple heuristics and can be wrong; a human dispatcher must be able to override them.

## 21. Viva questions and answers
1. **Why a heap for calls?** Insert and extract-min are O(log n); sorting after every insert would cost O(n log n). Key = (priority, arrival).
2. **Why Dijkstra and not BFS?** Roads have different positive weights; BFS only counts edges.
3. **When does Dijkstra fail?** With negative edges; use Bellman-Ford (also detects negative cycles).
4. **Why is quick sort sometimes slower than merge sort?** Bad pivots (sorted input with last-element pivot) give T(n)=T(n-1)+n = O(n^2); median-of-3 fixes it. Benchmark shows this.
5. **Why are the record arrays kept sorted by ID?** So binary search (O(log n)) is valid for all lookups; insertion is O(n) but rare.
6. **Difference between greedy and DP?** Greedy makes one locally best choice (needs the greedy-choice property); DP combines solutions of overlapping subproblems. Fractional knapsack is greedy, 0/1 knapsack needs DP.
7. **Why can fractional knapsack be greedy but 0/1 not?** Fractions let you fill capacity exactly by ratio; indivisible items can leave a gap that a different combination would use better.
8. **What does Strassen improve?** 7 recursive multiplications instead of 8: Theta(n^2.807) vs Theta(n^3).
9. **Compare naive, Rabin-Karp, automaton, KMP.** Naive O(nm) worst; Rabin-Karp expected O(n+m) with hash collisions; automaton O(n) matching but O(m|S|) preprocessing; KMP O(n+m) with O(m) memory.
10. **Backtracking vs branch and bound?** Backtracking prunes infeasible partial solutions; B&B also uses a bound on the best possible value to prune and chooses the next node by FIFO, LIFO or best-bound.
11. **What is the matching used for?** Ambulance-to-call, operator-to-call assignment: maximum bipartite matching shows how many calls can be served simultaneously; flow adds capacities (beds).
12. **Why is TSP limited to 12 cities?** O(n^2 2^n) time and O(n 2^n) memory; TSP is NP-hard.
13. **Where is CRT useful here?** Combining counters kept modulo coprime numbers and verifying IDs from residues.
14. **How is data loss avoided?** Temp file + replace on save; copy-then-commit on load; bad lines skipped and reported.
15. **What if no ambulance/hospital is free?** Overload alert, no state change, the call stays in the heap with its priority and arrival position.
16. **Why is merge sort stable and does it matter?** Equal keys keep their order, so equal-priority calls remain in arrival order even if arrival were not part of the key.
17. **Space vs time of Floyd-Warshall?** O(V^3) time, O(V^2) space; good when many source/target pairs are needed.

## 22. Possible improvements
Binary-heap Dijkstra, caching Floyd-Warshall distances, ambulance relocation, hospital specialities, ncurses-free resizable tables, CSV export, richer operator model, per-call timers, configurable penalty weights.

## 23. Self-review (done before delivery)
Compiled with `-std=c17 -Wall -Wextra -pedantic -O2` (0 warnings); also built with `-fsanitize=address,undefined` and run through the tests, all demos, several menu sessions and the benchmark with no
errors. All headers have include guards and every function has a prototype; no C++/Python/HTML/JS/GUI code anywhere. `*.c` compiles together because `tests.c` has no `main`.
Known design choices: arrays are fixed-size by design (validated, "storage full" errors); Dijkstra is O(V^2) by choice.
