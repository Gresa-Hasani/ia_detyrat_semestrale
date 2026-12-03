import heapq, itertools, math, random, re, sys, time
INF = math.inf

def options(n, blocked, q):
    cols = set(q.values())
    d1 = {r - c for r, c in q.items()}; d2 = {r + c for r, c in q.items()}
    return {r: [c for c in range(n) if (r, c) not in blocked and c not in cols
                and r - c not in d1 and r + c not in d2]
            for r in range(n) if r not in q}

def matching(opt):
    owner = {}
    def aug(r, seen):
        for c in opt[r]:
            if c not in seen:
                seen.add(c)
                if c not in owner or aug(owner[c], seen):
                    owner[c] = r
                    return True
        return False
    return sum(aug(r, set()) for r in opt)

dead = lambda opt: any(not v for v in opt.values())
def h_remaining(n, opt): return len(opt)
def h_forward(n, opt):   return INF if dead(opt) else len(opt)
def h_matching(n, opt):  return INF if dead(opt) or matching(opt) < len(opt) else len(opt)
def h_constrained(n, opt):   
    return INF if dead(opt) else len(opt) + sum(1 / len(v) for v in opt.values())
def h_density(n, opt):       
    return INF if dead(opt) else len(opt) + sum(1 - len(v) / n for v in opt.values())

HEURISTICS = dict(remaining=h_remaining, forward=h_forward, matching=h_matching,
                  constrained=h_constrained, density=h_density)

def astar(n, blocked, h, limit=500_000):
    tie = itertools.count()
    heap = [(h(n, options(n, blocked, {})), 0, next(tie), {})]
    expanded = 0
    while heap and expanded < limit:
        _, neg_g, _, q = heapq.heappop(heap)
        if len(q) == n:
            return q, expanded
        expanded += 1
        opt = options(n, blocked, q)
        r = min(opt, key=lambda i: len(opt[i]))      
        for c in opt[r]:
            child = {**q, r: c}
            hv = h(n, options(n, blocked, child))
            if hv < INF:                              
                heapq.heappush(heap, (len(child) + hv, -len(child), next(tie), child))
    return None, expanded

def parse(path):
    s = open(path).read()
    n = max(map(int, re.findall(r"num\((\d+)\)", s)))
    return n, {(int(i) - 1, int(j) - 1) for i, j in re.findall(r"block\((\d+),\s*(\d+)\)", s)}

def valid(n, blocked, q):
    p = list(q.items())
    return len(p) == n and not set(p) & blocked and all(
        c != d and abs(r - s) != abs(c - d) for (r, c), (s, d) in itertools.combinations(p, 2))

if __name__ == "__main__":
    if len(sys.argv) > 1:
        cases = [parse(sys.argv[1])]
    else:
        rnd = random.Random(1)
        cases = [(n, {(i, j) for i in range(n) for j in range(n) if rnd.random() < .2}) for n in (8, 12, 16, 20)]
    for n, b in cases:
        print(f"N={n}, bllokuar={len(b)}")
        for name, h in HEURISTICS.items():
            t = time.time(); q, e = astar(n, b, h)
            if q: assert valid(n, b, q)
            print(f"  {name:12s} zgjeruar={e:7d} koha={time.time()-t:.3f}s zgjidhje={'po' if q else 'jo'}")
        if len(sys.argv) > 1 and q:
            print(" ".join(f"queen({r+1},{c+1})." for r, c in sorted(q.items())))
