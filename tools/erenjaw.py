# Gives the Attack Titan a lower jaw: a bone that opens his mouth when he screams, bites and breathes. Works on eren.pak after erenmoves.py and lively.py.
#   python3 erenjaw.py in.pak out.pak
import sys; sys.path.insert(0,__file__.rsplit('/',1)[0] if '/' in __file__ else '.')
import numpy as np; from erenpak import ErenPak; from apepak import qm,rot,con
HEAD=1; HINGE=np.array([.02,.72,.28]); SEAM=.592       # in the rest of his head: metres from the bone of his head
st=lambda x,a,b:(lambda t:t*t*(3-2*t))(np.clip((np.asarray(x,float)-a)/(b-a),0,1))
def weights(p):
    """How much each corner belongs to the lower jaw."""
    h=p.key[HEAD]; B=p.B[h]; v=(p.V['v']@B[:,:3].T+B[:,3])                # as the bone of his head sees it
    f=np.zeros(p.nv,bool); f[np.unique(p.T[1])]=True; q=p.rest[h]; x,y,z=v.T
    on=np.zeros(p.nv)
    for k in range(4): on+=np.where(p.V['b'][:,k]==h,p.V['w'][:,k]/255.,0)
    neck=np.zeros(p.nv)
    for k in range(4): neck+=np.where(p.V['b'][:,k]==p.rest[h][0],p.V['w'][:,k]/255.,0)
    return v,f,on+neck
def curve(keys,n,fps=30):
    t=np.arange(n)/fps; k=np.array(keys,float); i=np.clip(np.searchsorted(k[:,0],t,'right')-1,0,len(k)-2); u=st(t,k[i,0],k[i+1,0]); return k[i,1]+(k[i+1,1]-k[i,1])*u
def jaw(p):
    v,f,on=weights(p); u=p.V['uv']; x,y,z=v.T; ax_=np.abs(x)
    seam=(.40+.05*(ax_/.35)**2)*st(z,1.36,1.56)+(.52+.05*(ax_-.28)/.3)*(1-st(z,1.36,1.56))
    teeth=f&(u[:,0]>.625)&(u[:,1]<.31); tongue=f&(u[:,0]<.13)&(u[:,1]>.125)&(u[:,1]<.375)&(y<.8); inside=(ax_<.63)&(z>.75)
    # each tooth as a whole
    from scipy.sparse import coo_matrix; from scipy.sparse.csgraph import connected_components
    _,ix=np.unique(np.round(p.V['v'],4),axis=0,return_inverse=True); ix=ix.ravel(); n=ix.max()+1; F=p.T[1]; F=F[teeth[F].all(1)]; E=ix[np.concatenate([F[:,[0,1]],F[:,[1,2]]])]; _,lab=connected_components(coo_matrix((np.ones(len(E)),(E[:,0],E[:,1])),shape=(n,n)),directed=False); lab=lab[ix]
    w=st(seam-y,-.10,.20)*st(z,.30,.95)                                  # his cheeks stretch
    hard=np.where(y<seam-.004,1.,0.); w=np.where(inside&f,np.where(z>1.0,hard,w*.5+hard*.5),w)
    for l in np.unique(lab[teeth]):
        k=teeth&(lab==l); w[k]=1. if (y[k].mean()<seam[k].mean()) else 0.
    w[tongue]=.9; w*=np.clip(on,0,1); w[~f]=np.minimum(w[~f],w[~f]*st(z[~f],.6,1.2))
    # the same corner in two places moves the same way
    S=np.zeros(n); c=np.zeros(n); np.add.at(S,ix,w); np.add.at(c,ix,1); same=(S/c)[ix]; w=np.where(teeth|tongue,w,same); return w
def add(p,w,moves):
    """The new bone, and how far his mouth is open in every move (degrees, seconds)."""
    h=p.key[HEAD]; b=p.nb; p.rest=list(p.rest)+[(h,*HINGE,0.,0.,0.,1.)]; B=p.B[h].copy(); B[:,3]-=HINGE; p.B=np.concatenate([p.B,B[None]]); p.nb+=1
    for i in np.where(w>.004)[0]:
        old=p.V['w'][i].astype(float)/255; o=p.V['b'][i].copy(); s=np.argmin(old); 
        if old[s]>0: keep=1-old[s]; old[s]=0; old/=max(keep,1e-6)
        new=old*(1-w[i]); new[s]=w[i]; o[s]=b; q=np.floor(new*255+.5); q[np.argmax(q)]+=255-q.sum(); p.V['w'][i]=q; p.V['b'][i]=o
    for m,mv in enumerate(p.moves):
        n=len(mv['q']); a=curve(moves[m],n) if m in moves else np.zeros(n); q=np.zeros((n,1,4)); q[:,0,0]=np.sin(np.radians(a)/2); q[:,0,3]=np.cos(np.radians(a)/2); mv['q']=np.concatenate([mv['q'],q],1)
    return p
def breath(a,b,n,low,high): return [(a+(b-a)*i/n,high if i%2 else low) for i in range(n+1)]
MOVES={11:[(0,0),(4,0)],12:[(0,0),(1.2,2),(2.3,16),(2.6,5)]+breath(3,9,8,3,12)+[(11,0)],13:[(0,0),(.4,20),(1.4,14),(2.4,24),(3.2,12),(5,14)],18:[(0,0),(.4,18),(1.2,10)]+breath(1.6,7,10,5,17)+[(8.4,0)],
    23:[(0,0),(.3,18),(.62,4),(.78,16),(.94,4),(1.1,16),(1.24,4),(1.38,16),(1.52,4),(1.65,16),(1.78,4),(2.2,25),(2.42,6),(3,0),(3.4,0)],24:[(0,0),(.36,4),(.6,24),(1.1,26),(1.26,6),(1.7,8),(2.4,0),(2.5,0)],
    25:[(0,0),(.2,10),(.44,34),(.58,34),(.66,3),(1.4,4),(1.6,14),(2,0)],26:[(0,0),(.3,12),(.7,4),(1.1,16),(1.3,3),(2.1,0)],27:[(0,0),(.7,8),(1.4,6),(1.6,24),(1.95,20),(2.4,2),(2.9,0)],14:[(0,0),(.38,10),(.6,2),(.88,10),(1.1,3),(1.38,18),(1.8,2),(2.4,0)],15:[(0,0),(.5,4),(.74,20),(1.3,3),(1.9,0)],16:[(0,0),(.4,4),(.7,20),(1.4,18),(1.8,3),(2.3,0)],17:[(0,0),(.7,6),(.95,24),(1.15,5),(2.7,0)]}
if __name__=='__main__': p=ErenPak(sys.argv[1]); add(p,jaw(p),MOVES); print('bones',p.nb,p.write(sys.argv[2])//1024,'KB')
