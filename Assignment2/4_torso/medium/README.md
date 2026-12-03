# Task 4, medium instance (SpOC 3 Torso Decompositions, n = 1399)

Result: score **-1,729,295** with 20 vectors, computed locally (`official_like_medium.py` follows the official UDP
logic). The solution was not submitted to ESA: the platform registration returned `[Errno 111] Connection refused`
and the competition ended in 2024. Compare with the public leaderboard only as an indication.

## Structure of the instance
- 1399 nodes, 13,799 edges, connected.
- 507 pairs of true twins (1024 nodes) and 375 single nodes; 5 of the pairs are in classes of 4.
- The full graph has width 221 with t = 0 in the best solution (the first min-fill solution had 278).

## Front (width, t)
Widths 8 to 221 with t from 1354 down to 0. The full-graph point (221, 0) carries most of the hypervolume.

## Files
| File | Role |
|---|---|
| `medium.gr` | Graph |
| `medium-graph.json` | Solution (20 vectors) |
| `d4_treewidth_minfill.cpp` | Randomized min-fill with noisy tie-breaking (first full-graph point, width 259) |
| `d4_fast_final.cpp` | LNS (ruin & recreate); drops and adds twins together; main source of the middle of the front |
| `d4_minconflicts_par_medium.cpp` | Min-conflicts over the whole ordering with twin-aware moves; lowered the full width 259 to 221 |
| `official_like_medium.py` | Score computation |

## What worked
1. LNS from the small-graph solver, with larger ruin steps and mixed ordering rules: about +65,000.
2. Twin-aware min-conflicts (`FORCE0=1`): width of the whole graph 259 to 221, about +29,000. One long attempt
   (about 9 minutes) per width worked better than many short ones.
3. Width 220 was not reached in five attempts (9 and 19 minutes).

## Run
```bash
g++ -O3 -march=native -funroll-loops -pthread -std=c++17 d4_minconflicts_par_medium.cpp -o mcm
FORCE0=1 WLIST="220" STALL=400000 BR=100 SLICE=9 THREADS=2 ./mcm medium.gr medium-graph.json out.json 9.2 0 0
g++ -O3 -march=native -pthread -std=c++17 d4_fast_final.cpp -o lns
ROT=1 BIG=1 ANN=0.02 SLICE=60 ./lns medium.gr work.json medium-graph 9 2
python3 official_like_medium.py   # reads medium-graph.json
```
