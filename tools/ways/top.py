# the floors over what stands there, seen from above
import sys; from nav import *; from bake import get; import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt; from matplotlib.collections import PolyCollection
C=['#7fc97f','#fdc086','#a6cee3']
def draw(a,n,lim,title,game=None):
    V,T,A=solids(n); sol,d,_=truth(n,V,T,A); x0,x1,z0,z1=BOX[n.split('_')[0]]; a.set_facecolor('white')
    if game: v,t=polys(game); k=(np.abs(v[t][:,:,0]).max(1)<2000); a.add_collection(PolyCollection(v[t[k]][:,:,[0,2]],facecolor='#c9b3dd',lw=0))
    else:
        v,S,K=get(n)
        for k in range(3): a.add_collection(PolyCollection([v[s][:,[0,2]] for s,q in zip(S,K) if q==k],facecolor=C[k],edgecolor=C[k],lw=.3))
    im=np.zeros(sol.shape+(4,),np.float32); im[...,3]=sol; im[...,:3]=.15; a.imshow(im,origin='lower',extent=(x0,x1,z0,z1),zorder=3,interpolation='nearest'); a.set_xlim(*lim[:2]);a.set_ylim(*lim[2:]); a.set_aspect('equal'); a.set_title(title,fontsize=13)
if __name__=='__main__': f,a=plt.subplots(figsize=(13,15)); draw(a,sys.argv[1],[float(x) for x in sys.argv[2:6]],sys.argv[1]); plt.tight_layout(); plt.savefig('/tmp/nav_top.png',dpi=70)
