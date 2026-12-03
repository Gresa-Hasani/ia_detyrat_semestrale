// randomized min-fill treewidth heuristic with noisy tie-breaking
#include <bits/stdc++.h>
using namespace std;
#ifndef W
#define W 22
#endif
typedef uint64_t u64;
struct B{u64 a[W];};
int n; vector<B> A0;
int main(int argc,char**argv){
  ifstream g(argv[1]); int a,b; vector<pair<int,int>>E; while(g>>a>>b){E.push_back({a,b});n=max(n,max(a,b)+1);}
  A0.assign(n,B()); for(auto&x:A0)memset(x.a,0,sizeof x.a);
  for(auto&e:E)if(e.first!=e.second){A0[e.first].a[e.second>>6]|=1ULL<<(e.second&63);A0[e.second].a[e.first>>6]|=1ULL<<(e.first&63);}
  double secs=atof(argv[2]); int seed=atoi(argv[3]); int slack=atoi(argv[4]);
  mt19937 rng(seed); int best=1e9; auto t0=chrono::steady_clock::now();
  while(chrono::duration<double>(chrono::steady_clock::now()-t0).count()<secs){
    vector<B> A=A0; vector<char> alive(n,1); vector<int> ord; int width=0;
    for(int step=0;step<n;step++){
      vector<int> cand; long bestk=1e18; vector<long> key(n,-1);
      for(int v=0;v<n;v++){ if(!alive[v])continue; int d=0; long f=0;
        for(int k=0;k<W;k++)d+=__builtin_popcountll(A[v].a[k]);
        for(int k=0;k<W;k++)for(u64 x=A[v].a[k];x;x&=x-1){int u=k*64+__builtin_ctzll(x);
          for(int j=0;j<W;j++)f+=__builtin_popcountll(A[v].a[j]&~A[u].a[j]);}
        f=(f-(long)d*1)/2 ; // approx missing pairs (each missing pair counted twice, minus self)
        key[v]=f*1000+d; bestk=min(bestk,key[v]); }
      long lim=bestk+ (slack? (long)(rng()%(slack+1))*1000 : 0);
      for(int v=0;v<n;v++)if(alive[v]&&key[v]<=lim)cand.push_back(v);
      int v=cand[rng()%cand.size()];
      int d=0; B nb=A[v]; for(int k=0;k<W;k++)d+=__builtin_popcountll(nb.a[k]);
      width=max(width,d); if(width>=best)break;
      for(int k=0;k<W;k++)for(u64 x=nb.a[k];x;x&=x-1){int u=k*64+__builtin_ctzll(x);
        for(int j=0;j<W;j++)A[u].a[j]|=nb.a[j]; A[u].a[u>>6]&=~(1ULL<<(u&63)); A[u].a[v>>6]&=~(1ULL<<(v&63));}
      alive[v]=0; ord.push_back(v);
    }
    if((int)ord.size()==n&&width<best){best=width; printf("width %d\n",best);fflush(stdout);
      ofstream f(string("ord_")+argv[3]+".txt"); for(int v:ord)f<<v<<" "; }
  }
}
