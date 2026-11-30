# Assignment 2 — Informed Search, SAT, CSP and Metaheuristics

Artificial Intelligence 2026
([assignment text](https://github.com/adrianymeri/Artificial-Intelligence-2026/blob/main/Detyra2.md)).

| # | Problem | Technique | Status |
|---|---|---|---|
| 1 | Blocked N-Queens | A* search | Implemented |
| 2 | Guest seating | SAT | Implemented |
| 3 | Killer Sudoku | Constraint Programming (CSP) | Implemented |
| 4 | Torso Decompositions | Metaheuristics | In progress |

## Structure

```
Detyra2/
├── 1_blocked_queens/d1_blocked_queens.py
├── 2_sat/d2_sat.py
└── 3_killer_sudoku/d3_killer_sudoku.py
```

## Requirements

Python 3. Tasks 1 and 3 use only the standard library. Task 2 needs PySAT:

```bash
pip install python-sat
```

Run the commands below from the `Detyra2` folder.

## 1. Blocked N-Queens (A*)

Place N queens so that no two attack each other and none is on a blocked square.

```bash
python 1_blocked_queens/d1_blocked_queens.py                 # random benchmark
python 1_blocked_queens/d1_blocked_queens.py instance.lp     # num(i). block(i,j).
```

* State: partial assignment `row -> column`; each move places one queen (cost 1).
* The next row is the one with the fewest free columns (MRV).
* Ties in `f` are broken in favour of the deeper node.

| Heuristic | Value | Admissible |
|---|---|---|
| `remaining` | N − k | yes |
| `forward` | ∞ if a row has no free column, else N − k | yes |
| `matching` | ∞ if free rows cannot be matched to distinct free columns, else N − k | yes |
| `constrained` | N − k + Σ 1/options | no |
| `density` | N − k + Σ (1 − options/N) | no |

Expanded nodes on random instances (20% blocked, seed 1):

| N | remaining | forward | matching | constrained | density |
|---|---|---|---|---|---|
| 8 | 9 | 8 | 8 | 57 | 19 |
| 12 | 62 | 47 | 31 | 217 | 48 |
| 16 | 130 | 100 | 70 | 9,367 | 221 |
| 20 | 37 | 32 | 23 | 137,400 | 1,382 |

**Proposed admissible heuristic:** `matching`. It expanded the fewest nodes, or
tied, on these instances, although it was not always the fastest.

## 2. Guest Seating (SAT)

Seat 100 guests at 10 tables of 10. Variable `x(g,t)` is true when guest `g`
sits at table `t`.

| Constraint | Meaning |
|---|---|
| C1 | every guest sits at exactly one table |
| C2 | every table has exactly 10 guests |
| C3 | every table has 4–6 males (equivalent to \|M − F\| ≤ 3) |
| C4 | forbidden pairs: `¬x(a,t) ∨ ¬x(b,t)` |
| C5 | required pairs: `x(a,t) ↔ x(b,t)` |

The formula is `F = C1 ∧ C2 ∧ C3 ∧ C4 ∧ C5`. Cardinality constraints are encoded
with sequential counters, guest M1 is fixed to table 1 (symmetry breaking), and
the CNF is solved with Glucose 4.

```bash
python 2_sat/d2_sat.py
```

The guest lists are generated example data. The example instance has 24,380
variables and 49,201 clauses.

## 3. Killer Sudoku (CSP)

* Variables: 81 cells with domain 1–9.
* Constraints: all-different on rows, columns, boxes and cages; each cage sums
  to its target.
* Propagation: naked singles, hidden singles, cage combinations and sum bounds.
* Search: backtracking with MRV and a degree tie-break.

```bash
python 3_killer_sudoku/d3_killer_sudoku.py                # generated demo puzzle
python 3_killer_sudoku/d3_killer_sudoku.py puzzle.json    # custom puzzle
```

Input format: `[[sum, [[row, col], ...]], ...]` with rows and columns from 0.
The cages must cover all 81 cells. The demo puzzle is solved in 31 search nodes.

## 4. Torso Decompositions

In progress.
