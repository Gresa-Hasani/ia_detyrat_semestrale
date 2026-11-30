import itertools, json, random, sys
CELLS = [(r, c) for r in range(9) for c in range(9)]
UNITS = ([[(r, c) for c in range(9)] for r in range(9)] + [[(r, c) for r in range(9)] for c in range(9)]
         + [[(r + i, c + j) for i in range(3) for j in range(3)] for r in (0, 3, 6) for c in (0, 3, 6)])

def solve(cages):
    assert sorted(tuple(c) for _, cs in cages for c in cs) == CELLS, "cages must cover all 81 cells"
    cages = [(s, [tuple(c) for c in cs]) for s, cs in cages]
    groups = UNITS + [cs for _, cs in cages]
    peers = {x: set().union(*(set(g) for g in groups if x in g)) - {x} for x in CELLS}
    combos = [[set(k) for k in itertools.combinations(range(1, 10), len(cs)) if sum(k) == s] for s, cs in cages]
    stats = {"nodes": 0}

    def propagate(D):
        changed = True
        while changed:
            changed = False
            def restrict(x, vals):
                nonlocal changed
                new = D[x] & vals
                if new != D[x]: D[x] = new; changed = True
                return bool(new)
            for x in CELLS:
                if len(D[x]) == 1:
                    for p in peers[x]:
                        if not restrict(p, D[p] - D[x]): return False
            for u in UNITS:
                for v in range(1, 10):
                    pos = [x for x in u if v in D[x]]
                    if not pos: return False
                    if len(pos) == 1: restrict(pos[0], {v})
            for (s, cs), cb in zip(cages, combos):
                union = set().union(*(D[x] for x in cs))
                ok = [k for k in cb if k <= union and all(D[x] & k for x in cs)]
                if not ok: return False
                allowed = set().union(*ok)
                for x in cs:
                    if not restrict(x, allowed): return False
                for x in cs:
                    rest = [D[y] for y in cs if y != x]
                    lo, hi = sum(map(min, rest)), sum(map(max, rest))
                    if not restrict(x, {v for v in D[x] if s - hi <= v <= s - lo}): return False
        return True

    def search(D):
        stats["nodes"] += 1
        if not propagate(D): return None
        free = [x for x in CELLS if len(D[x]) > 1]
        if not free: return D
        x = min(free, key=lambda y: (len(D[y]), -len(peers[y])))
        for v in sorted(D[x]):
            res = search({**D, x: {v}})
            if res: return res
        return None

    res = search({x: set(range(1, 10)) for x in CELLS})
    grid = res and [[min(res[r, c]) for c in range(9)] for r in range(9)]
    return grid, stats

def demo_puzzle(seed=3):
    rnd = random.Random(seed)
    sol = [[(3 * (r % 3) + r // 3 + c) % 9 + 1 for c in range(9)] for r in range(9)]
    left, cages = set(CELLS), []
    while left:
        cage = [min(left)]; left.remove(cage[0])
        for _ in range(rnd.randint(1, 3)):
            nb = sorted({(r + a, c + b) for r, c in cage for a, b in ((0, 1), (1, 0), (0, -1), (-1, 0))} & left)
            nb = [(r, c) for r, c in nb if sol[r][c] not in {sol[i][j] for i, j in cage}]
            if not nb: break
            y = rnd.choice(nb); cage.append(y); left.remove(y)
        cages.append((sum(sol[r][c] for r, c in cage), cage))
    return cages

if __name__ == "__main__":
    cages = json.load(open(sys.argv[1])) if len(sys.argv) > 1 else demo_puzzle()
    g, st = solve(cages)
    if not g: sys.exit("no solution")
    for u in UNITS: assert len({g[r][c] for r, c in u}) == 9
    for s, cs in cages: assert sum(g[r][c] for r, c in cs) == s and len({g[r][c] for r, c in cs}) == len(cs)
    print(*g, sep="\n"); print(st)
