// Min-conflicts local search for ESA SpOC 3 Torso Decompositions.
// For each width w it tries to lower the threshold t: the target is tau = t-1, and the search minimises
// the total width excess (deg - w) over positions >= tau, using "breakout" weights on violating nodes.
// Usage: ./mcp graph.gr solution.json out.json minutes w_first w_last
#include <bits/stdc++.h>
using namespace std;
#define W 22
typedef uint64_t u64;
struct Bits { u64 a[W]; };
int n; vector<Bits> A0; vector<vector<int>> adj;
struct St { vector<Bits> A; };
// Eliminates v: connects its remaining neighbours into a clique (fill-in) and returns its degree.
static inline int elim(vector<Bits>& A, int v, int* later) {
    Bits nb = A[v]; int idx[W], m = 0, d = 0;
    for (int k = 0; k < W; k++) if (nb.a[k]) { idx[m++] = k; for (u64 x = nb.a[k]; x; x &= x - 1) later[d++] = k * 64 + __builtin_ctzll(x); }
    for (int j = 0; j < d; j++) { int u = later[j]; Bits& r = A[u]; for (int i = 0; i < m; i++) r.a[idx[i]] |= nb.a[idx[i]];
        r.a[u >> 6] &= ~(1ULL << (u & 63)); r.a[v >> 6] &= ~(1ULL << (v & 63)); }
    return d;
}
int BR = 300, PERIOD = 30; long STALL = 60000;
static void run(const char* gfile, const vector<int>& start, int t0, int w, double secs, int seed, vector<int>& bestp, int& bestt) {
    mt19937 rng(seed); auto rnd = [&](int m) { return (int)(rng() % m); };
    auto now = [] { return chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count(); };
    const int STEP = 200;
    vector<int> p = start, q, pos(n), deg(n), deg2(n), later(n);
    vector<float> wt(n, 1);
    vector<vector<Bits>> ck(n / STEP + 1), ck2(n / STEP + 1);
    vector<Bits> cur;
    bestp = start; bestt = t0;
    int tau = t0 - 1;
    // Evaluates an ordering from position 'from' using cached prefix states; stops early once the cost exceeds 'limit'.
    auto eval = [&](const vector<int>& o, int from, double limit, vector<int>& dg, double pre) -> double {
        int c = from / STEP;
        cur = c ? ck[c] : A0;
        double cost = pre;
        for (int i = c * STEP; i < n; i++) {
            if (i % STEP == 0 && i / STEP > c) ck2[i / STEP] = cur;
            int v = o[i], d = elim(cur, v, later.data());
            dg[i] = d;
            if (i >= tau && d > w) { cost += wt[v] * (d - w); if (cost > limit) return cost; }
            if (d > 480) return 1e18;
        }
        return cost;
    };
    auto prefixcost = [&](int upto) { double c = 0; for (int i = tau; i < upto; i++) if (deg[i] > w) c += wt[p[i]] * (deg[i] - w); return c; };
    auto full = [&]() { double c = eval(p, 0, 1e18, deg, 0); for (int k = 1; k <= (n - 1) / STEP; k++) ck[k].swap(ck2[k]); return c; };
    double C = full(), end = now() + secs; long it = 0, since = 0, found = 0; double minC = C;
    vector<int> bad;
    long lastimp = 0, lastkick = 0;
    while (tau >= 0) {
        if (C == 0) {
            if (tau <= bestt) { if (tau < bestt) lastimp = it; bestp = p; bestt = tau; }
            found++; tau--; if (tau < 0) break;
            fill(wt.begin(), wt.end(), 1); C = full(); minC = C; since = 0; continue;
        }
        if ((++it & 63) == 0 && now() > end) break;
        // Stagnation: perturb the best solution by pulling a nearby group of nodes into the prefix.
        if (it - max(lastimp, lastkick) > STALL) {
            lastkick = it;
            p = bestp;
            for (int k = 0; k < n; k++) pos[p[k]] = k;
            int K2 = 5 + rnd(rnd(2) ? 20 : 80), seedv = p[bestt + rnd(n - bestt)];
            vector<int> ball{seedv}; vector<char> seen(n, 0); seen[seedv] = 1;
            for (size_t h = 0; h < ball.size() && (int)ball.size() < 4 * K2; h++) for (int u : adj[ball[h]]) if (!seen[u]) { seen[u] = 1; ball.push_back(u); }
            vector<char> mv(n, 0); int moved = 0;
            for (int u : ball) if (pos[u] >= bestt && moved < K2) { mv[u] = 1; moved++; }
            vector<int> np2;
            for (int k = 0; k < bestt; k++) np2.push_back(p[k]);
            for (int k = bestt; k < n; k++) if (mv[p[k]]) np2.push_back(p[k]);
            for (int k = bestt; k < n; k++) if (!mv[p[k]]) np2.push_back(p[k]);
            p = np2;
            if (rnd(2)) {
                int back = rnd(K2);
                for (int j = 0; j < back && bestt > 2; j++) { int a = rnd(bestt); int x = p[a]; p.erase(p.begin() + a); p.push_back(x); }
            }
            tau = min(n - 1, bestt + moved / 2);
            fill(wt.begin(), wt.end(), 1); C = full(); minC = C; since = 0; continue;
        }
        bad.clear(); for (int i = tau; i < n; i++) if (deg[i] > w) bad.push_back(i);
        // Invalid state (a degree above 480 made the cost infinite): restart from the best known ordering.
        if (bad.empty()) {
            p = bestp; tau = bestt - 1; if (tau < 0) break;
            fill(wt.begin(), wt.end(), 1); C = full(); minC = C; since = 0; lastkick = it; continue;
        }
        int i = bad[rnd(bad.size())], v = p[i], from, to, r = rnd(100);
        auto near = [&](int x) { int y = x; for (int h = 1 + rnd(3); h; h--) if (!adj[y].empty()) y = adj[y][rnd(adj[y].size())]; return y; };
        for (int k = 0; k < n; k++) pos[p[k]] = k;
        if (r < 30) { from = i; to = rnd(max(1, tau)); }
        else if (r < 55) { int u = near(v); from = pos[u]; if (from <= i) { from = i; to = max(0, i - 1 - rnd(60)); } else to = rnd(2) ? i : rnd(max(1, tau)); }
        else if (r < 70) { from = i; to = min(n - 1, i + 1 + rnd(80)); }
        else if (r < 85) { int u = near(v); from = pos[u]; to = rnd(2) ? min(n - 1, i + rnd(10)) : max(0, i - rnd(30)); }
        else { from = rnd(max(1, tau + 1)); to = tau + rnd(n - tau); }
        if (it % PERIOD == 0 && tau > 2) {
            int u = near(near(v)), a = pos[u];
            if (a >= tau - 1 || rnd(3) == 0) a = rnd(tau - 1);
            rotate(p.begin() + a, p.begin() + a + 1, p.begin() + tau);
            C = full(); continue;
        }
        if (from == to) continue;
        q = p; int x = q[from]; q.erase(q.begin() + from); q.insert(q.begin() + to, x);
        int lo = min(from, to), hi = max(from, to), c = lo / STEP;
        double limit = C + (rnd(200) == 0 ? 3 : 0);
        // Only the segment [lo, hi] changes: after position hi the same set of nodes is eliminated, so the graph is identical.
        double C2 = C;
        for (int j = max(lo, tau); j <= hi; j++) if (deg[j] > w) C2 -= wt[p[j]] * (deg[j] - w);
        cur = c ? ck[c] : A0;
        bool ok = true;
        for (int j = c * STEP; j <= hi && ok; j++) {
            if (j % STEP == 0 && j / STEP > c) ck2[j / STEP] = cur;
            int u = q[j], d = elim(cur, u, later.data());
            if (j < lo) continue;
            deg2[j] = d;
            if (j >= tau && d > w) C2 += wt[u] * (d - w);
            if (C2 > limit || d > 480) ok = false;
        }
        if (ok && C2 <= limit) {
            p.swap(q); C = C2;
            for (int j = lo; j <= hi; j++) deg[j] = deg2[j];
            for (int k = c + 1; k * STEP <= hi; k++) ck[k].swap(ck2[k]);
        }
        if (C < minC - 1e-9) { minC = C; since = 0; }
        // Breakout: stuck in a local minimum, so increase the weights of violating nodes.
        else if (++since > BR) {
            for (int k = tau; k < n; k++) if (deg[k] > w) { wt[p[k]] += 1; C += deg[k] - w; }
            since = 0; minC = C;
        }
    }
    printf("w=%d: t %d -> %d (%ld iteracione)\n", w, t0, bestt, it); fflush(stdout);
}
int main(int argc, char** argv) {
    ifstream g(argv[1]); int a, b; vector<pair<int, int>> E; while (g >> a >> b) { E.push_back({a, b}); n = max(n, max(a, b) + 1); }
    A0.assign(n, Bits()); for (auto& x : A0) memset(x.a, 0, sizeof x.a); adj.assign(n, {});
    for (auto& e : E) if (e.first != e.second) { int u = e.first, v = e.second; if (!(A0[u].a[v >> 6] >> (v & 63) & 1)) { adj[u].push_back(v); adj[v].push_back(u); }
        A0[u].a[v >> 6] |= 1ULL << (v & 63); A0[v].a[u >> 6] |= 1ULL << (u & 63); }
    ifstream jf(argv[2]); stringstream ss; ss << jf.rdbuf(); string js = ss.str(); size_t p = js.find('[', js.find("decisionVector")) + 1;
    vector<vector<int>> P; vector<int> T, Wd;
    while ((p = js.find_first_of("[]", p)) != string::npos && js[p] == '[') {
        size_t q = js.find(']', p); string s = js.substr(p + 1, q - p - 1); for (char& c : s) if (c == ',') c = ' '; stringstream bs(s); vector<int> x; int v; while (bs >> v) x.push_back(v); p = q + 1;
        int t = x.back(); x.pop_back(); vector<Bits> C = A0; vector<int> later(n); int wd = 0; for (int i = 0; i < n; i++) { int d = elim(C, x[i], later.data()); if (i >= t) wd = max(wd, d); }
        P.push_back(x); T.push_back(t); Wd.push_back(wd);
    }
    if (getenv("PERIOD")) PERIOD = atoi(getenv("PERIOD"));
    if (getenv("STALL")) STALL = atol(getenv("STALL"));
    if (getenv("BR")) BR = atoi(getenv("BR"));
    double mins = atof(argv[4]); int w1 = atoi(argv[5]), w2 = atoi(argv[6]);
    double slice = getenv("SLICE") ? atof(getenv("SLICE")) : 5;
    int nth = getenv("THREADS") ? atoi(getenv("THREADS")) : max(1u, thread::hardware_concurrency());
    // Smallest threshold t such that ordering o has width <= w on positions >= t.
    auto thr = [&](const vector<int>& o, int w) { vector<Bits> C = A0; vector<int> later(n); int t = 0;
        for (int i = 0; i < n; i++) if (elim(C, o[i], later.data()) > w) t = i + 1; return t; };
    map<int, pair<vector<int>, int>> best;
    for (int w = max(0, w1 - 1); w <= w2 + 1; w++)
        for (auto& o : P) { int t = thr(o, w); if (!best.count(w) || t < best[w].second) best[w] = {o, t}; }
    map<int, int> first; for (auto& kv : best) first[kv.first] = kv.second.second;
    auto save = [&]() {
        string tmp = string(argv[3]) + ".tmp";
        { ofstream f(tmp); f << "[{\"decisionVector\": ["; bool fst = true;
          for (auto& kv : best) { f << (fst ? "[" : ", ["); fst = false; for (int u : kv.second.first) f << u << ", "; f << kv.second.second << "]"; }
          f << "]}]"; }
        rename(tmp.c_str(), argv[3]);
    };
    save();
    auto now = [] { return chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count(); };
    double end = now() + mins * 60; atomic<int> nx{0}; mutex mu; int total = 0;
    auto work = [&](int id) {
        mt19937 rng(random_device{}() + id);
        while (now() < end - 1) {
            int w = w1 + nx++ % (w2 - w1 + 1);
            vector<int> start; int t0;
            { lock_guard<mutex> l(mu);
              int off = (int)(rng() % 4) == 0 ? (rng() % 2 ? 1 : -1) : 0;
              int s = best.count(w + off) ? w + off : w;
              start = best[s].first; t0 = s == w ? best[w].second : -1; }
            if (t0 < 0) t0 = thr(start, w);
            if (t0 <= 0) continue;
            vector<int> bp; int bt;
            run(argv[1], start, t0, w, min(slice * 60, end - now()), (int)(rng() % 1000000), bp, bt);
            // Re-verify independently before accepting an improvement.
            lock_guard<mutex> l(mu);
            int real = thr(bp, w);
            if (real < best[w].second) {
                total += best[w].second - real;
                printf("*** PERMIRESIM w=%d: t %d -> %d (gjithsej +%d)\n", w, best[w].second, real, total); fflush(stdout);
                best[w] = {bp, real}; save();
            }
        }
    };
    printf("%d threads, gjeresite %d..%d, %.0f minuta\n", nth, w1, w2, mins); fflush(stdout);
    vector<thread> th; for (int i = 0; i < nth; i++) th.emplace_back(work, i); for (auto& t : th) t.join();
    printf("Fund. Fitimi sipas t: +%d\n", total);
}
