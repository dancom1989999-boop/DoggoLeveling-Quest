# from blades.py: each closed piece the right way round
import numpy as np
def outward(v):                                            # each closed piece the right way round, seen from outside (the game is left-handed)
    key=lambda p:tuple(np.round(p,5)); par={}
    def f(a):
        while par[a]!=a: a=par[a]
        return a
    for t in v:
        k=[key(p) for p in t]; [par.setdefault(q,q) for q in k]; par[f(k[0])]=f(k[1]); par[f(k[1])]=f(k[2])
    g={}; [g.setdefault(f(key(t[0])),[]).append(i) for i,t in enumerate(v)]; v=v.copy()
    for ix in g.values():
        w=v[ix]; c=w.reshape(-1,3).mean(0); w=w-c
        if np.einsum('ij,ij->i',w[:,0],np.cross(w[:,1],w[:,2])).sum()<0: v[ix]=v[ix][:,[0,2,1]]
    return v
