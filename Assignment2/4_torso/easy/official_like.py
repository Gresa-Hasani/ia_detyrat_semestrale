import json, sys, numpy as np
E=np.loadtxt('easy.gr',dtype=int); n=E.max()+1
G=np.zeros((n,n),bool); G[E[:,0],E[:,1]]=True; G[E[:,1],E[:,0]]=True
def fitness(x):  # mirrors _perm2fitness from the official UDP, using NumPy instead of PyTorch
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
d=json.load(open(sys.argv[1] if len(sys.argv)>1 else 'small-graph.json'))[0]
pts=[fitness(x) for x in d['decisionVector']]
# 2D hypervolume with reference point (n, n); both objectives are minimised
hv=0; best_t=n
for w,t in sorted(pts):
    if t<best_t: hv+=(n-w)*(best_t-t); best_t=t
print(pts); print('score',-hv,'| vektore',len(pts),'|',d['problem'],d['challenge'])
