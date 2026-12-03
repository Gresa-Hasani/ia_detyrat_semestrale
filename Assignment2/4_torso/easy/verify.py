import json, sys
E=[tuple(map(int,l.split())) for l in open('easy.gr') if l.strip()]
n=max(map(max,E))+1
A=[0]*n
for u,v in E:
    if u!=v: A[u]|=1<<v; A[v]|=1<<u
def degs(p):  # elimination degree of every node, with fill-in
    B=A[:]; alive=(1<<n)-1; out=[]
    for v in p:
        alive&=~(1<<v); nb=B[v]&alive; out.append(bin(nb).count('1'))
        x=nb
        while x:
            b=x&-x; u=b.bit_length()-1; B[u]|=nb&~b; x^=b
    return out
d=json.load(open(sys.argv[1]))[0]
pts=[]
for x in d['decisionVector']:
    p,t=x[:-1],x[-1]
    assert sorted(p)==list(range(n))
    pts.append((max(degs(p)[t:]),t))
hv=0; prev=n
for w,t in sorted(pts):  # widths in ascending order
    if t<prev: hv+=(prev-t)*(n-w); prev=t
print('n',n,'skaje',len(E),'vektore',len(pts))
print('(w,t):',sorted(pts))
print('score:',-hv)
