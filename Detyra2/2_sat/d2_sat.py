import random
from pysat.card import CardEnc, EncType
from pysat.formula import CNF, IDPool
from pysat.solvers import Solver
N, T, S = 100, 10, 10

def encode(male, apart, together):
    pool, cnf = IDPool(), CNF()
    x = lambda g, t: pool.id(("x", g, t))
    for g in range(N):
        for t in range(T): x(g, t)
    def card(fn, lits, k):
        cnf.extend(fn(lits=lits, bound=k, vpool=pool, encoding=EncType.seqcounter).clauses)
    for g in range(N):                                  
        row = [x(g, t) for t in range(T)]
        cnf.append(row); card(CardEnc.atmost, row, 1)
    for t in range(T):
        col = [x(g, t) for g in range(N)]
        card(CardEnc.equals, col, S)                    
        m = [x(g, t) for g in range(N) if male[g]]       
        card(CardEnc.atleast, m, 4); card(CardEnc.atmost, m, 6)
        for a, b in apart: cnf.append([-x(a, t), -x(b, t)])              
        for a, b in together:                                             
            cnf.append([-x(a, t), x(b, t)]); cnf.append([x(a, t), -x(b, t)])
    cnf.append([x(0, 0)])                                
    return cnf, x

def solve(male, apart, together):
    cnf, x = encode(male, apart, together)
    with Solver(name="g4", bootstrap_with=cnf) as s:
        if not s.solve(): return None, cnf
        model = set(s.get_model())
    return [next(t for t in range(T) if x(g, t) in model) for g in range(N)], cnf

if __name__ == "__main__":
    rnd = random.Random(7)
    male = [g % 2 == 0 for g in range(N)]
    together = [(1, 2), (3, 4), (4, 5), (10, 20)]
    apart = [p for p in (tuple(rnd.sample(range(N), 2)) for _ in range(150))
             if not ({*p} <= {1, 2} or {*p} <= {3, 4, 5} or {*p} <= {10, 20})]
    seat, cnf = solve(male, apart, together)
    print("variabla:", cnf.nv, "klauzola:", len(cnf.clauses))
    if seat is None: print("UNSAT")
    else:
        assert all(seat[a] != seat[b] for a, b in apart)
        assert all(seat[a] == seat[b] for a, b in together)
        for t in range(T):
            gs = [g for g in range(N) if seat[g] == t]
            m = sum(male[g] for g in gs)
            assert len(gs) == S and abs(m - (S - m)) <= 3
            print(f"T{t+1} (M={m}):", [f"M{g+1}" for g in gs])
