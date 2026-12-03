// Task 4 (SpOC 3 Torso Decompositions): LNS (ruin & recreate) in C++ with bitsets and a degree-ordered peeling.
// Build: g++ -O3 -march=native -pthread -std=c++17 d4_fast_final.cpp -o lns
// Run:   ./lns easy.gr small-graph.json small-graph <minutes> [threads]
// Idea: for a fixed width w, keep a prefix S of eliminated nodes; destroy a few nodes of S,
// repair by peeling nodes of degree <= w, and add nodes to the prefix only if peeling gets stuck.
// A smaller prefix (smaller t) at the same width w improves the hypervolume.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <mutex>
#include <random>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
using namespace std;
#ifndef W
#define W 22
#endif
typedef uint64_t u64;
struct Bits {
    u64 a[W];
    void clr() { memset(a, 0, sizeof a); }
    void set(int i) { a[i >> 6] |= 1ULL << (i & 63); }
    void rst(int i) { a[i >> 6] &= ~(1ULL << (i & 63)); }
    bool get(int i) const { return a[i >> 6] >> (i & 63) & 1; }
};
#define FOR_BITS(v, B) for (int _w = 0; _w < W; _w++) for (u64 _x = (B).a[_w]; _x; _x &= _x - 1) \
    for (int v = _w * 64 + __builtin_ctzll(_x), _o = 1; _o; _o = 0)

int n;
struct Graph { vector<Bits> A; vector<int> deg; };

static inline int eliminate(Graph& g, int v) {
    Bits nb = g.A[v];
    int d = g.deg[v], idx[W], m = 0;
    for (int k = 0; k < W; k++) if (nb.a[k]) idx[m++] = k;
    FOR_BITS(u, nb) {
        int add = 0;
        Bits& r = g.A[u];
        for (int i = 0; i < m; i++) { int k = idx[i]; add += __builtin_popcountll(nb.a[k] & ~r.a[k]); r.a[k] |= nb.a[k]; }
        r.rst(u); r.rst(v);
        g.deg[u] += add - 2;
    }
    g.deg[v] = -1;
    return d;
}

int WF = 1, WD = 0;
thread_local int RULE = 0;
const int NB = 1024;
bool getenv_rot = false, BIG = false; double ANN = 0;
vector<int> TAB;
static inline int fillkey(const Graph& g, int x) {
    const Bits& nx = g.A[x]; int f = 0, idx[W], m = 0;
    if (g.deg[x] <= 1) f = -1;
    if (f == 0) for (int k = 0; k < W; k++) if (nx.a[k]) idx[m++] = k;
    if (f == 0) FOR_BITS(u, nx) { const Bits& r = g.A[u]; for (int i = 0; i < m; i++) { int k = idx[i]; f += __builtin_popcountll(nx.a[k] & ~r.a[k]); } }
    f = f < 0 ? 0 : (f - g.deg[x]) / 2;
    int d = g.deg[x];
    if (RULE == 1) return min(NB - 1, 5 * f + min(4, d / 4));
    if (RULE == 2) return min(NB - 1, 5 * f + 4 - min(4, d / 4));
    if (RULE == 3) return min(NB - 1, 4 * f + d);
    if (RULE == 4) return max(0, min(NB - 1, 4 * f - d + 32));
    if (!TAB.empty() && (RULE == 5 || !getenv_rot)) return TAB[min(31, d) * 200 + min(199, f)];
    return min(NB - 1, WF * f + WD * g.deg[x]);
}
static bool peel(Graph& g, int w, int left, vector<int>& order, vector<int>& out, vector<Bits>& bucket, vector<int>& where) {
    int cnt[NB] = {0}; u64 ne[NB / 64] = {0};
    if ((int)bucket.size() != NB) bucket.assign(NB, Bits());
    auto put = [&](int v, int key) { if (!cnt[key]) { bucket[key].clr(); ne[key >> 6] |= 1ULL << (key & 63); } bucket[key].set(v); cnt[key]++; where[v] = key; };
    auto del = [&](int v) { int key = where[v]; bucket[key].rst(v); if (!--cnt[key]) ne[key >> 6] &= ~(1ULL << (key & 63)); where[v] = -1; };
    Bits alive; alive.clr();
    for (int v = 0; v < n; v++) {
        where[v] = -1;
        if (g.deg[v] >= 0) { alive.set(v); if (g.deg[v] <= w) put(v, fillkey(g, v)); }
    }
    while (left) {
        int key = -1;
        for (int k = 0; k < NB / 64; k++) if (ne[k]) { key = k * 64 + __builtin_ctzll(ne[k]); break; }
        if (key < 0) return false;
        int v = -1;
        for (int k = 0; k < W; k++) if (bucket[key].a[k]) { v = k * 64 + __builtin_ctzll(bucket[key].a[k]); break; }
        del(v);
        Bits nb = g.A[v];
        bool simp = RULE == 0 && TAB.empty() && key == 0;
        if (simp) { out.push_back(g.deg[v]); FOR_BITS(u, nb) { g.A[u].rst(v); g.deg[u]--; } g.deg[v] = -1; }
        else out.push_back(eliminate(g, v));
        order.push_back(v);
        alive.rst(v);
        left--;
        Bits dirty = nb;
        if (!simp) {
            Bits once, twice; once.clr(); twice.clr();
            FOR_BITS(u, nb) { const Bits& r = g.A[u]; for (int k = 0; k < W; k++) { twice.a[k] |= once.a[k] & r.a[k]; once.a[k] |= r.a[k]; } }
            for (int k = 0; k < W; k++) dirty.a[k] |= twice.a[k] & alive.a[k];
        }
        FOR_BITS(u, dirty) {
            if (g.deg[u] <= w) {
                int nk = fillkey(g, u);
                if (where[u] != nk) { if (where[u] >= 0) del(u); put(u, nk); }
            } else if (where[u] >= 0) del(u);
        }
    }
    return true;
}

const int K = 501;
mutex mtx;
int T[K];
vector<int> P[K];

vector<pair<vector<int>, int>> ALT[501];

static void record(const vector<int>& perm, const vector<int>& out) {
    lock_guard<mutex> lk(mtx);
    for (int x : out) if (x > 500) return;
    int m = 0;
    for (int t = n - 1; t >= 0; t--) {
        m = max(m, out[t]);
        if (m >= K) break;
        for (int w = m; w < K; w++) {
            if (t < T[w]) { T[w] = t; P[w] = perm; }
            else if (T[w] < t) break;
        }
    }
}

static double select20(vector<int>& chosen) {
    vector<int> ws;
    for (int w = 0; w < K; w++) if (T[w] < n && (w == 0 || T[w] < T[w - 1])) ws.push_back(w);
    int m = ws.size(), L = min(20, m);
    vector<vector<double>> dp(L, vector<double>(m, -1));
    vector<vector<int>> back(L, vector<int>(m, -1));
    double best = 0; int bl = 0, bi = 0;
    for (int l = 0; l < L; l++)
        for (int i = 0; i < m; i++) {
            double X = n - T[ws[i]], Y = n - ws[i];
            if (l == 0) dp[l][i] = X * Y;
            else for (int j = 0; j < i; j++) {
                if (dp[l - 1][j] < 0) continue;
                double v = dp[l - 1][j] + (X - (n - T[ws[j]])) * Y;
                if (v > dp[l][i]) { dp[l][i] = v; back[l][i] = j; }
            }
            if (dp[l][i] > best) { best = dp[l][i]; bl = l; bi = i; }
        }
    chosen.clear();
    for (int l = bl, i = bi; i >= 0; i = back[l][i], l--) { chosen.push_back(ws[i]); if (l == 0) break; }
    return best;
}

vector<pair<int, int>> E;
vector<vector<int>> CLS;   // true-twin classes (original ids)
vector<vector<int>> ADJ;
atomic<long long> builds{0}, accepts{0};

static double now() { return chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count(); }

const int NF = 7, NH = 8, NP = NF * NH + NH + NH + 1;
vector<float> NW;
static float policy(const float* x) {
    const float* p = NW.data();
    float h[NH], y = 0;
    for (int j = 0; j < NH; j++) {
        float a = p[NF * NH + j];
        for (int i = 0; i < NF; i++) a += p[j * NF + i] * x[i];
        h[j] = a / (1 + (a < 0 ? -a : a));
    }
    for (int j = 0; j < NH; j++) y += p[NF * NH + NH + j] * h[j];
    return y;
}

static int lns(int w, const vector<int>& start, int t0, double seconds, mt19937_64& rng) {
    vector<int> lab(n), orig = start;
    for (int i = 0; i < n; i++) lab[orig[i]] = i;
    Graph G0; G0.A.assign(n, Bits()); G0.deg.assign(n, 0);
    for (auto& b : G0.A) b.clr();
    vector<vector<int>> adj(n);
    for (auto& e : E) {
        int a = lab[e.first], b = lab[e.second];
        if (a != b && !G0.A[a].get(b)) { G0.A[a].set(b); G0.A[b].set(a); G0.deg[a]++; G0.deg[b]++; adj[a].push_back(b); adj[b].push_back(a); }
    }
    vector<vector<int>> mate(n);
    for (auto& c : CLS) if (c.size() > 1) for (int x : c) for (int y : c) if (x != y) mate[lab[x]].push_back(lab[y]);
    Graph gp, g;
    vector<int> S, cand, order, out, preout, where(n), core, perm(n), full;
    vector<Bits> bucket;
    vector<char> mark(n, 0), dflag(n, 0);
    vector<float> freq(n, 0.f);
    auto rnd = [&](int m) { return (int)(rng() % m); };
    vector<char> st(n); vector<int> stk;
    auto build = [&]() {
        fill(st.begin(), st.end(), 0);
        for (int v : cand) st[v] = 1;
        gp.A.resize(n); gp.deg.resize(n);
        for (int u = 0; u < n; u++) if (!st[u]) { gp.A[u].clr(); for (int x : adj[u]) if (st[x] != 1 && st[x] != 2) gp.A[u].set(x); }
        for (int s0 : cand) {
            if (st[s0] != 1) continue;
            Bits N; N.clr(); st[s0] = 2; stk.assign(1, s0);
            while (!stk.empty()) {
                int v = stk.back(); stk.pop_back();
                for (int x : adj[v]) {
                    if (st[x] == 1) { st[x] = 2; stk.push_back(x); }
                    else if (st[x] == 0) N.set(x);
                }
            }
            FOR_BITS(u, N) for (int k = 0; k < W; k++) gp.A[u].a[k] |= N.a[k];
        }
        for (int u = 0; u < n; u++) {
            if (st[u]) { gp.deg[u] = -1; continue; }
            gp.A[u].rst(u); int c = 0; for (int k = 0; k < W; k++) c += __builtin_popcountll(gp.A[u].a[k]); gp.deg[u] = c;
        }
    };
    auto repair = [&](size_t limit) -> bool {
        build();
        while (cand.size() <= limit) {
            g = gp; order.clear(); out.clear(); builds++;
            if (peel(g, w, n - (int)cand.size(), order, out, bucket, where)) return true;
            core.clear();
            for (int v = 0; v < n; v++) if (g.deg[v] >= 0) core.push_back(v);
            int pick = core[rnd(core.size())], r = rnd(100);
            if (!NW.empty() && r >= 5) {
                int c[12]; float mg = 1, mp = 1, mo = 1, best = -1e30f;
                for (int i = 0; i < 12; i++) {
                    c[i] = core[rnd(core.size())];
                    mg = max(mg, (float)g.deg[c[i]]); mp = max(mp, (float)gp.deg[c[i]]); mo = max(mo, (float)adj[c[i]].size());
                }
                for (int i = 0; i < 12; i++) {
                    int u = c[i];
                    float x[NF] = {g.deg[u] / mg, gp.deg[u] / mp, adj[u].size() / mo,
                                   (gp.deg[u] - g.deg[u]) / (float)(gp.deg[u] + 1), (float)dflag[u], freq[u],
                                   (float)(rng() & 1023) / 1023.f};
                    float y = policy(x);
                    if (y > best) { best = y; pick = u; }
                }
            } else if (r < 80)
                for (int i = 0; i < 7; i++) {
                    int u = core[rnd(core.size())];
                    if (r < 40 ? g.deg[u] > g.deg[pick] : g.deg[u] < g.deg[pick]) pick = u;
                }
            cand.push_back(pick);
            eliminate(gp, pick);
            if (!getenv("NOTWIN")) for (int m : mate[pick]) if (gp.deg[m] >= 0) { cand.push_back(m); eliminate(gp, m); }
        }
        return false;
    };
    auto publish = [&]() {
        full.clear();
        Graph h = G0; preout.clear();
        for (int v : cand) preout.push_back(eliminate(h, v));
        for (int v : cand) full.push_back(orig[v]);
        for (int v : order) full.push_back(orig[v]);
        vector<int> o = preout; o.insert(o.end(), out.begin(), out.end());
        record(full, o);
    };
    for (int i = 0; i < t0; i++) cand.push_back(i);
    if (!repair(n)) return n;
    S = cand; publish();
    vector<int> best; long last_best = 0;
    for (int v : S) freq[v] = 1;
    double end = now() + seconds;
    for (long it = 0;; it++) {
        if ((it & 15) == 0 && now() > end) break;
        if (S.empty()) break;
        if (best.empty() || S.size() <= best.size()) best = S;
        else if (it - last_best > 3000) { S = best; last_best = it; }
        if (S.size() <= best.size()) last_best = it;
        int k = rnd(100) < 80 ? 1 + rnd(8) : 9 + rnd(22);
        if (BIG && rnd(100) < 4) k = 30 + rnd(120);
        vector<int> drop;
        if (rnd(2)) {
            for (int v : S) mark[v] = 1;
            int s = S[rnd(S.size())];
            drop.push_back(s); mark[s] = 2;
            for (size_t h = 0; h < drop.size() && (int)drop.size() < k; h++) {
                int v = drop[h]; int deg = adj[v].size(); if (!deg) continue;
                int off = rnd(deg);
                for (int i = 0; i < deg && (int)drop.size() < k; i++) {
                    int u = adj[v][(i + off) % deg];
                    if (mark[u] == 1) { mark[u] = 2; drop.push_back(u); }
                    else for (int x : adj[u]) if (mark[x] == 1 && (int)drop.size() < k) { mark[x] = 2; drop.push_back(x); }
                }
            }
        } else {
            for (int i = 0; i < k; i++) { int v = S[rnd(S.size())]; mark[v] = 2; drop.push_back(v); }
        }
        if (!getenv("NOTWIN")) for (size_t h = 0; h < drop.size(); h++) for (int u : mate[drop[h]]) if (mark[u] == 1) { mark[u] = 2; drop.push_back(u); }
        cand.clear();
        for (int v : S) if (mark[v] != 2) cand.push_back(v);
        for (int v : S) mark[v] = 0;
        for (int v : drop) mark[v] = 0;
        for (int v : drop) dflag[v] = 1;
        bool ok = repair(S.size() + (ANN > 0 && (rng() % 100000) < ANN * 100000 ? 1 : 0));
        for (int v : drop) dflag[v] = 0;
        if (ok) {
            bool better = cand.size() < S.size();
            S = cand; accepts++;
            if (better || rnd(20) == 0) publish();
            if (!NW.empty() && (accepts & 7) == 0) {
                for (int v = 0; v < n; v++) freq[v] *= 0.95f;
                for (int v : S) freq[v] += 0.05f;
            }
        }
    }
    if (!best.empty() && best.size() < S.size()) S = best;
    cand = S;
    if (repair(S.size())) publish();
    return S.size();
}

int main(int argc, char** argv) {
    if (argc < 5) { puts("usage: fast graph.gr solution.json problem-name minutes [threads]"); return 1; }
    ifstream gf(argv[1]); int a, b;
    while (gf >> a >> b) { E.push_back({a, b}); n = max(n, max(a, b) + 1); }
    if (n == 0 || n > W * 64) { printf("recompile with -DW=%d\n", (n + 63) / 64); return 1; }
    for (int w = 0; w < K; w++) T[w] = n;
    bool fresh = getenv("FRESH") != nullptr;
    if (getenv("WF")) WF = atoi(getenv("WF"));
    if (getenv("WD")) WD = atoi(getenv("WD"));
    if (getenv("TAB")) { ifstream kf(getenv("TAB")); int x; while (kf >> x) TAB.push_back(max(0, min(NB - 1, x)));
        if (TAB.size() != 32 * 200) { puts("bad table size"); return 1; } }
    getenv_rot = getenv("ROT") != nullptr; BIG = getenv("BIG") != nullptr;
    if (getenv("ANN")) ANN = atof(getenv("ANN"));
    if (getenv("NN")) {
        ifstream wf(getenv("NN")); float x; while (wf >> x) NW.push_back(x);
        if ((int)NW.size() != NP) { printf("weights: %d, expected %d\n", (int)NW.size(), NP); return 1; }
    }
    Graph G0; G0.A.assign(n, Bits()); G0.deg.assign(n, 0);
    for (auto& x : G0.A) x.clr();
    for (auto& e : E) if (e.first != e.second && !G0.A[e.first].get(e.second)) {
        G0.A[e.first].set(e.second); G0.A[e.second].set(e.first); G0.deg[e.first]++; G0.deg[e.second]++; }
    { vector<int> idx(n); for (int i = 0; i < n; i++) idx[i] = i;
      vector<Bits> Cn = G0.A; for (int i = 0; i < n; i++) Cn[i].set(i);
      sort(idx.begin(), idx.end(), [&](int x, int y) { return memcmp(Cn[x].a, Cn[y].a, sizeof(u64) * W) < 0; });
      for (int i = 0; i < n;) { int j = i; vector<int> c; while (j < n && !memcmp(Cn[idx[j]].a, Cn[idx[i]].a, sizeof(u64) * W)) c.push_back(idx[j++]); CLS.push_back(c); i = j; } }
    if (getenv("EVAL")) {
        Graph g = G0; vector<int> o, out, where(n); vector<Bits> bucket;
        peel(g, 500, n, o, out, bucket, where); record(o, out);
        double sum = 0; int ws[4] = {10, 12, 14, 16}, seed = atoi(getenv("EVAL"));
        for (int i = 0; i < 4; i++) {
            mt19937_64 rng(seed * 100 + i);
            vector<int> st = P[ws[i]]; int tv = T[ws[i]];
            if (st.empty()) { st = o; tv = n - ws[i] - 1; }
            sum += lns(ws[i], st, tv, atof(argv[4]), rng);
        }
        printf("%.2f\n", sum / 4); return 0;
    }
    auto load_json = [&](const char* file) {
    ifstream jf(file); stringstream ss; ss << jf.rdbuf(); string js = ss.str();
    size_t p = js.find("decisionVector");
    if (p == string::npos) return;
    p = js.find('[', p) + 1;
    while ((p = js.find_first_of("[]", p)) != string::npos && js[p] == '[') {
        size_t q = js.find(']', p);
        string body = js.substr(p + 1, q - p - 1);
        for (char& c : body) if (c == ',') c = ' ';
        stringstream bs(body); vector<int> x; int v; while (bs >> v) x.push_back(v);
        if ((int)x.size() == n + 1) {
            x.pop_back();
            Graph g = G0; vector<int> o; for (int u : x) o.push_back(eliminate(g, u));
            record(x, o);
            int tx = atoi(body.c_str() + body.find_last_of(' ') + 1), wx = 0;
            for (int i = tx; i < n; i++) wx = max(wx, o[i]);
            if (wx < K && (int)ALT[wx].size() < 8) ALT[wx].push_back({x, tx});
        }
        p = q + 1;
    }
    };
    if (fresh) {
        Graph g = G0; vector<int> o, out, where(n); vector<Bits> bucket;
        peel(g, 500, n, o, out, bucket, where); record(o, out);
        int top = 0; for (int x : out) top = max(top, x);
        for (int w = 1; w < top; w++) { P[w] = o; T[w] = n - w - 1; }
    } else {
        load_json(argv[2]);
        for (int i = 6; i < argc; i++) load_json(argv[i]);
    }
    vector<int> ch;
    printf("start HV=%.0f\n", select20(ch)); fflush(stdout);
    double total = atof(argv[4]) * 60, t0 = now(), end = t0 + total;
    int nt = argc > 5 ? atoi(argv[5]) : (int)thread::hardware_concurrency();
    atomic<int> next{0};
    double slice = getenv("SLICE") ? atof(getenv("SLICE")) : 20.0;
    auto work = [&](int id) {
        mt19937_64 rng(random_device{}() + id);
        while (now() < end - 1) {
            int w, v, tv; vector<int> start;
            {
                lock_guard<mutex> lk(mtx);
                vector<int> c; select20(c); sort(c.begin(), c.end());
                vector<int> ws; for (int x : c) if (T[x] > 0) ws.push_back(x);
                if (fresh) { ws.clear(); for (int x = 19; x >= 1; x--) ws.push_back(x); }
                if (getenv("LO")) { ws.clear(); for (int x = atoi(getenv("HI")); x >= atoi(getenv("LO")); x--) ws.push_back(x); }
                w = ws[next++ % ws.size()];
                const int off[6] = {-2, -1, 0, 0, 1, 2};
                v = w + off[rng() % 6];
                if (v < 0 || v >= K || P[v].empty() || T[v] == 0 || T[v] >= n) v = w;
                if (getenv("HS") && rng() % 2) { int h = atoi(getenv("HS")); if (h > w && !P[h].empty() && T[h] > 0 && T[h] < n) v = h; }
                start = P[v]; tv = T[v];
                if (!ALT[w].empty() && rng() % 100 < 50) {
                    auto& B = ALT[w][rng() % ALT[w].size()];
                    vector<char> inB(n, 0), take(n, 0);
                    for (int i = 0; i < B.second; i++) inB[B.first[i]] = 1;
                    int keep = rng() % 80;
                    vector<int> child;
                    for (int i = 0; i < tv; i++) { int u = start[i]; if (inB[u] || (int)(rng() % 100) < keep) { child.push_back(u); take[u] = 1; } }
                    int tc = child.size();
                    for (int u : start) if (!take[u]) child.push_back(u);
                    if (tc > 0 && tc < n) { start = child; tv = tc; }
                }
                if (rng() % 100 < 30 && tv < n) shuffle(start.begin() + tv, start.end(), rng);
            }
            if (getenv_rot) RULE = rng() % (TAB.empty() ? 5 : 6);
            lns(w, start, tv, min(slice, end - now()), rng);
        }
    };
    auto save = [&]() {
        lock_guard<mutex> lk(mtx);
        vector<int> c; double hv = select20(c);
        string tmp = string(argv[2]) + ".tmp";
        ofstream f(tmp);
        f << "[{\"decisionVector\": [";
        for (size_t i = 0; i < c.size(); i++) {
            f << (i ? ", [" : "[");
            for (int u : P[c[i]]) f << u << ", ";
            f << T[c[i]] << "]";
        }
        f << "], \"problem\": \"" << argv[3] << "\", \"challenge\": \"spoc-3-torso-decompositions\"}]";
        f.close();
        rename(tmp.c_str(), argv[2]);
        return hv;
    };
    vector<thread> th;
    for (int i = 0; i < nt; i++) th.emplace_back(work, i);
    double last = t0;
    while (now() < end) {
        this_thread::sleep_for(chrono::milliseconds(500));
        if (now() - last > 60) {
            last = now(); double hv = save();
            printf("t=%.0fs HV=%.0f rebuilds/s=%.0f accepts=%lld (saved)\n", last - t0, hv, builds / (last - t0), (long long)accepts);
            fflush(stdout);
        }
    }
    for (auto& t : th) t.join();
    printf("done: HV=%.0f rebuilds=%lld, saved %s\n", save(), (long long)builds, argv[2]);
}