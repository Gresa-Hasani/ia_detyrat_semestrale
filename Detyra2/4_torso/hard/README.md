# Task 4, hard (large) instance (SpOC 3 Torso Decompositions, n = 2426)

**Result: score -5,231,851** with 20 vectors (`hard-graph.json`), computed locally with `official_like_hard.py`. It comes from about 17 minutes of `d4_fast_final.cpp` (LNS) on 2 threads, started from min-degree. The solution was not submitted to ESA. The other two solvers have not been run on this instance. They compile with `-DW=38` (bitsets of 38 words, up to 2432 nodes).

## What the graph looks like (checked)
- 2426 nodes, 253,895 edges; degrees from 2 to 538.
- 1709 classes of true twins, including three large cliques of twins (62, 102 and 375 nodes).
- Degeneracy 499, which is a lower bound for the treewidth and very close to the cap of 500 used by the evaluation
  (a width above 500 is recorded as 501). A point with t = 0 may be possible only at width 499 or 500, or not at all.

## Files
| File | Role |
|---|---|
| `d4_treewidth_minfill.cpp` | Randomized min-fill with noisy tie-breaking: `./tw hard.gr <seconds> <seed> <slack>` writes `ord_<seed>.txt` |
| `d4_fast_final.cpp` | LNS (ruin & recreate), twin-aware |
| `d4_minconflicts_par_hard.cpp` | Min-conflicts over the whole ordering, twin-aware moves |
| `official_like_hard.py` | Local score computation: `python3 official_like_hard.py hard.gr hard-graph.json` |

## Commands (the LNS command was run; the min-conflicts command was not)
```bash
g++ -O3 -march=native -pthread -std=c++17 -DW=38 d4_fast_final.cpp -o lns
FRESH=1 LO=150 HI=499 BIG=1 SLICE=20 ./lns hard.gr hard-graph.json hard-graph 30 8   # starts from min-degree
python3 official_like_hard.py hard.gr hard-graph.json

g++ -O3 -march=native -funroll-loops -pthread -std=c++17 -DW=38 d4_minconflicts_par_hard.cpp -o mcm
WLIST="499,498" SLICE=9 ./mcm hard.gr hard-graph.json out.json 30 0 0
```
The width range (`LO`, `HI`, `WLIST`) is a guess based on the degeneracy and has to be adjusted once the first run shows the
front. The solvers need many cores and time on a graph of this size.