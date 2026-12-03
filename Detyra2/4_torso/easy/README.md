# Task 4: Torso Decompositions (ESA SpOC 3, GECCO 2024), small graph

Author: Gresa Hasani

## Problem

Given an undirected graph with n nodes (small graph: n = 1357). A solution is a permutation π of the nodes and a
threshold t. Nodes are eliminated in the order π; when a node is eliminated, its remaining neighbours are connected
into a clique (fill-in). The nodes at positions t, ..., n-1 form the torso; its size is n − t and its width is the
maximum elimination degree inside the torso. The two objectives are a torso as large as possible (t as small as
possible) and a width as small as possible. Up to 20 vectors are allowed, and the quality of the front is measured by
the hypervolume with reference point (n, n). The score is the negative hypervolume.

## Result

| Stage | Score |
|---|---|
| Min-degree (starting point) | −1,814,518 |
| Neuroevolution + GPU | about −1,822,827 |
| LNS in Python | −1,827,576 |
| LNS in C++ | −1,828,228 |
| LNS + neural policy (CMA-ES) | −1,828,252 |
| Min-fill ordering of the torso | −1,829,348 |
| Min-conflicts with "breakout" weights | −1,829,906 |
| Parallel min-conflicts, repeated attempts | **−1,829,921** |

Threshold `t` per width (small graph):

| Width | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| t | 1356 | 1084 | 1068 | 1044 | 1012 | 972 | 924 | 868 | 776 | 678 | 574 | 466 | 352 | 236 | 118 | 0 |

**Verification.** The score was computed locally with two independent implementations (`verify.py` and
`official_like.py`; the second follows the logic of `_perm2fitness` from the official UDP, with NumPy instead of
PyTorch). Both give −1,829,921 with 16 valid vectors. Submission to the Optimise platform was not possible:
registration and login returned `[Errno 111] Connection refused` (a screenshot of the error is included). The SpOC 3
competition ended on 30 June 2024, so the score above is a local result, not an official leaderboard position.

## Method

1. **Start:** min-degree ordering, then min-fill for the torso part.
2. **LNS (ruin & recreate) in C++** with bitsets for the elimination order.
3. **Min-conflicts over the whole ordering** (`d4_minconflicts_par.cpp`): for each width w the goal is a smaller
   threshold τ = t − 1; the width excess after τ is minimized, with temporary violations and "breakout" weights that
   grow when the search gets stuck. When the cost reaches 0, τ is lowered. Every attempt has a time limit; attempts
   are repeated and 25% of them start from the solution of a neighbouring width. Every improvement is verified and
   saved immediately.
4. **Vector selection:** for each width the smallest t is kept.

What worked: LNS in C++, the min-fill ordering, min-conflicts with "breakout" weights. What worked a little: the
neural policy (7-8-1, CMA-ES) inside LNS and crossover of solutions. What did not work: neuroevolution as the only
method and GPU, evolving the ordering rule itself, recursive splitting of the graph (nested dissection).

Neuroevolution raised the score from −1,814,518 to about −1,822,827, but LNS clearly surpassed it; the contribution
of the neural policy inside LNS was about +24 points.

## Folder structure

This README is inside `easy/` (the small instance, 1357 nodes: the main result of the task). The medium instance
(1399 nodes, extra experiment) is in the separate folder `../medium/`. All commands below are run inside `easy/`.

## Files

| File | Role |
|---|---|
| `easy.gr` | Small graph (1357 nodes) |
| `small-graph.json` | Solution for submission (16 vectors) |
| `d4_minconflicts_par.cpp` | Parallel min-conflicts (final version) |
| `d4_minconflicts.cpp` | First version: min-conflicts with 2 threads |
| `d4_fast_final.cpp` | LNS (ruin & recreate) with bitsets, neural policy and solution crossover |
| `verify.py`, `official_like.py` | Independent score computation |
| `udp.py` | Official evaluation code (UDP) |
| `error_screenshot.png` | Errno 111 error on the ESA registration page |

## How to run

```bash
g++ -O3 -march=native -funroll-loops -pthread -std=c++17 d4_minconflicts_par.cpp -o mcp

# arguments: graph, input solution, output, minutes, first width, last width
STALL=100000 BR=100 SLICE=5 ./mcp easy.gr small-graph.json new.json 60 1 14

# verification (must give score -1829921 for small-graph.json)
python3 verify.py small-graph.json
```

Environment variables: `STALL` (iterations without improvement before a kick), `BR` (iterations before the weights
are increased), `SLICE` (minutes per attempt), `THREADS` (number of threads). Seeds are random, so two runs do not
necessarily give the same result; the proof of the result is `small-graph.json` itself.
