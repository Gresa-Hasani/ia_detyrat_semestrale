import json, numpy as np
E=np.loadtxt('medium.gr',dtype=int); n=E.max()+1
G=np.zeros((n,n),bool); G[E[:,0],E[:,1]]=True; G[E[:,1],E[:,0]]=True
def fitness(x):                       # si _perm2fitness ne UDP, me numpy ne vend te torch
    perm,t=x[:-1],x[-1]; assert len(set(perm))==len(perm)==n
    T=G.copy(); mx=0
    for step,v in enumerate(perm):
        nz=np.flatnonzero(T[v]); d=len(nz)
        if step>=t and d>mx: mx=d
        if d>500: return [501,t]
        if d>1:
            T[np.ix_(nz,nz)]=True; T[nz,nz]=False
        T[v,nz]=False; T[nz,v]=False
    return [mx,t]
d=json.load(open('medium-graph.json'))[0]
pts=[fitness(x) for x in d['decisionVector']]
# hipervellimi 2D me pike referente (n,n), te dy objektivat minimizohen
hv=0; best_t=n
for w,t in sorted(pts):
    if t<best_t: hv+=(n-w)*(best_t-t); best_t=t
print(pts); print('score',-hv,'| vektore',len(pts),'|',d['problem'],d['challenge'])
