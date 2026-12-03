# Assignment 2 — Informed Search, SAT, CSP and Metaheuristics

Artificial Intelligence 2026 ([assignment text](https://github.com/adrianymeri/Artificial-Intelligence-2026/blob/main/Detyra2.md)).

| # | Problem | Technique | Status |
|---|---|---|---|
| 1 | Blocked N-Queens | A* search | Implemented |
| 2 | Guest seating | SAT | Implemented |
| 3 | Killer Sudoku | Constraint Programming (CSP) | Implemented |
| 4 | Torso Decompositions | Metaheuristics (LNS, min-conflicts) | Implemented |

## Structure

```
Assignment2/
├── 1_blocked_queens/d1_blocked_queens.py
├── 2_sat/d2_sat.py
├── 3_killer_sudoku/d3_killer_sudoku.py
└── 4_torso/
    ├── README.md  (overview of Task 4)
    ├── easy/      (small graph, main result, has its own README)
    ├── medium/    (medium graph)
    └── hard/      (large graph)
```

## Requirements

- Python 3. Tasks 1 and 3 use only the standard library.
- Task 2 needs PySAT: `pip install python-sat`
- Task 4 needs a C++17 compiler (g++) with pthread, and NumPy for the verification scripts: `pip install numpy`

Run the commands below from the `Assignment2` folder.

## 1. Blocked N-Queens (A*)

Place N queens so that no two attack each other and none is on a blocked square.

```bash
python 1_blocked_queens/d1_blocked_queens.py                 # random benchmark
python 1_blocked_queens/d1_blocked_queens.py instance.lp     # num(i). block(i,j).
```

State: partial assignment row → column; each move places one queen (cost 1).
The next row is the one with the fewest free columns (MRV).
Ties in f are broken in favour of the deeper node.

| Heuristic | Value | Admissible |
|---|---|---|
| remaining | N − k | yes |
| forward | ∞ if a row has no free column, else N − k | yes |
| matching | ∞ if free rows cannot be matched to distinct free columns, else N − k | yes |
| constrained | N − k + Σ 1/options | no |
| density | N − k + Σ (1 − options/N) | no |

Expanded nodes on random instances (20% blocked, seed 1):

| N | remaining | forward | matching | constrained | density |
|---|---|---|---|---|---|
| 8 | 9 | 8 | 8 | 57 | 19 |
| 12 | 62 | 47 | 31 | 217 | 48 |
| 16 | 130 | 100 | 70 | 9,367 | 221 |
| 20 | 37 | 32 | 23 | 137,400 | 1,382 |

Proposed admissible heuristic: **matching**. It expanded the fewest nodes, or tied, on these instances, although it
was not always the fastest.

## 2. Guest Seating (SAT)

Seat 100 guests at 10 tables of 10. Variable x(g,t) is true when guest g sits at table t.

| Constraint | Meaning |
|---|---|
| C1 | every guest sits at exactly one table |
| C2 | every table has exactly 10 guests |
| C3 | every table has 4–6 males (equivalent to \|M − F\| ≤ 3) |
| C4 | forbidden pairs: ¬x(a,t) ∨ ¬x(b,t) |
| C5 | required pairs: x(a,t) ↔ x(b,t) |

The formula is F = C1 ∧ C2 ∧ C3 ∧ C4 ∧ C5. Cardinality constraints are encoded with sequential counters, guest M1 is
fixed to table 1 (symmetry breaking), and the CNF is solved with Glucose 4.

```bash
python 2_sat/d2_sat.py
```

The guest lists are generated example data. The example instance has 24,380 variables and 49,201 clauses.

## 3. Killer Sudoku (CSP)

- **Variables:** 81 cells with domain 1–9.
- **Constraints:** all-different on rows, columns, boxes and cages; each cage sums to its target.
- **Propagation:** naked singles, hidden singles, cage combinations and sum bounds.
- **Search:** backtracking with MRV and a degree tie-break.

```bash
python 3_killer_sudoku/d3_killer_sudoku.py                # generated demo puzzle
python 3_killer_sudoku/d3_killer_sudoku.py puzzle.json    # custom puzzle
```

Input format: `[[sum, [[row, col], ...]], ...]` with rows and columns from 0. The cages must cover all 81 cells.
The demo puzzle is solved in 31 search nodes.

## 4. Torso Decompositions (Metaheuristics)

ESA SpOC 3 (GECCO 2024). A solution is a node permutation and a threshold t. Nodes are eliminated in order, with
fill-in between the remaining neighbours. The nodes from position t onward form the torso. Two objectives: a larger
torso (smaller t) and a smaller width. Up to 20 vectors are allowed; the score is the negative hypervolume with
reference point (n, n).

- **Methods:** LNS (ruin & recreate) in C++ with bitsets, and min-conflicts over the whole ordering with "breakout"
  weights, run in parallel with repeated time-sliced attempts. Every improvement is verified before it is saved.
- **Small graph (`easy/`, n = 1357):** score **-1,829,921** with 16 vectors (widths 0-15).
- **Medium graph (`medium/`, n = 1399):** score **-1,729,295** with 20 vectors. The graph has 507 pairs of true twins;
  moving twins together lowered the full-graph width from 259 to 221.
- **Large graph (`hard/`, n = 2426):** score **-5,231,851** with 20 vectors, from about 17 minutes of LNS.

```bash
cd 4_torso/easy
g++ -O3 -march=native -funroll-loops -pthread -std=c++17 d4_minconflicts_par.cpp -o mcp
STALL=100000 BR=100 SLICE=5 ./mcp easy.gr small-graph.json new.json 60 1 14   # minutes, first and last width
python3 verify.py small-graph.json                                             # expected score: -1829921
```

The small-graph score was computed locally with two independent implementations (`verify.py` and `official_like.py`,
which follows the official UDP logic); the medium and large scores with the `official_like` script of their folder.
The solutions were not submitted to the ESA platform: registration returned `[Errno 111] Connection refused`, and the
SpOC 3 competition ended in 2024. The scores are therefore local results, not leaderboard positions.
See `4_torso/README.md` for an overview and `4_torso/easy/README.md` for the full description of the small instance.