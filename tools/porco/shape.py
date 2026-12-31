# The shape: our changes to the CC BY mesh (longer thighs, big clawed hands, bigger head), our joints, our weights.
from src import *
from scipy.sparse import coo_matrix
sst=lambda x,a,b:(lambda k:k*k*(3-2*k))(np.clip((x-a)/(b-a),0,1))
HS=1.1; HC=np.array([0,8.45,-.05]); KNEE0,KNEE1=3.9,3.1; HAND=1.32
_ky=np.array([0,.9,KNEE0,5.75,20]); _kv=np.array([0,.9,KNEE1,5.75,20])
from scipy.interpolate import PchipInterpolator
_f=PchipInterpolator([-1,0,.5,.9,2.4,3.9,4.9,5.6,5.8,6,20],[-1,0,.5,.9,2.02,3.1,4.45,5.5,5.8,6,20])
WR=np.array([4.02,7.84,.09])
def warp(p,head=False):
    """What we do to every point of him (rest pose, his right side is +x)."""
    p=p.copy()
    if head: return HC+(p-HC)*HS
    leg=(np.abs(p[:,0])<1.6)&(p[:,1]<5.9); p[leg,1]=_f(p[leg,1])
    s=np.sign(p[:,0]); a=np.abs(p[:,0]); k=sst(a,3.55,4.35)*(a>3)                     # hands
    c=np.stack([s*WR[0],np.full(len(p),WR[1]),np.full(len(p),WR[2])],1); r=p-c; g=1+(HAND-1)*k; add=np.maximum(a-WR[0],0)
    q=c+r*np.stack([np.where(a>WR[0],1+(HAND-1)*sst(a,3.9,4.5),1),g,g],1); arm=a>3; p[arm]=q[arm]
    f=1+.10*np.exp(-((np.abs(p[:,0])-2.85)/.45)**2)                                  # forearms a little heavier
    p[arm,1:]=WR[1:]+(p[arm,1:]-WR[1:])*f[arm,None]
    n=sst(p[:,1],8.25,8.75)*(np.abs(p[:,0])<.95); p=p*(1-n[:,None])+(HC+(p-HC)*HS)*n[:,None]      # neck follows the bigger head
    return p
wp=lambda *x,**k:warp(np.array([x],float),**k)[0]
def nails(uv,t):
    """The claws have their own little islands in the picture."""
    u=uv[:,0]%1;y=1-uv[:,1]%1; f=(u>.745)&(u<.84)&(y<.042); g=(u>.695)&(u<.815)&(y>.54)&(y<.59); return f,g
def body():
    M=load();m=M['Body'];v,t,i=weld(m['v'],m['t']);c=comps(len(v),t);head_id=c[i[np.argmax(m['v'][:,1])]];ish=c==head_id
    P=warp(v);P[ish]=warp(v[ish],True)
    # claws: longer, thicker, hooked
    uv=m['uv'];nf,ng=nails(uv,m['t']);cu=comps(len(v),t)
    tri_n=(nf|ng)[m['t']].all(1); T=t[tri_n]; cc=comps(len(v),T); D=np.zeros_like(P);claw=np.zeros(len(v)); other=np.zeros(len(v),bool);other[np.unique(t[~tri_n])]=True;info=[]
    for a in np.unique(cc[T[:,0]]):
        w=np.unique(T[cc[T[:,0]]==a])
        if len(w)<8: continue
        hand=P[w,0].__abs__().mean()>3; seam=w[other[w]]; b=P[seam].mean(0); out=np.array([np.sign(b[0]),0,0]) if hand else np.array([0,0,1.]); tip=w[np.argmax(np.linalg.norm(P[w]-b,axis=1))]; ax=P[tip]-b;L=np.linalg.norm(ax);ax/=L;d=(P[w]-b)@ax/L;x=np.clip(d,0,1);r=P[w]-b-np.outer((P[w]-b)@ax,ax); s0=1-np.array([other[k] for k in w])
        k=max(.4,(.40 if b[1]>7.6 else .44)/L-1) if hand else .8; down=np.array([0,-1.,0]); D[w]=(np.outer(x*L*k*sst(x,0,.25),ax)+r*(.55*np.sin(np.pi*np.clip(x,0,1))**.6)[:,None]+np.outer((x**2)*L*(.75 if hand else .25),down))*s0[:,None]; claw[w]=1; info.append((hand,b,P[tip]+D[tip]))
    P=P+D
    lo=P[:,1].min();return M,m,v,P,t,i,ish,claw,info,lo
if __name__=='__main__':
    M,m,v,P,t,i,ish,claw,info,lo=body();print(len(info),lo)
    for x in info: print(x[0],x[1].round(2),x[2].round(2))
    from rast import *
    n=np.zeros_like(P);c=np.cross(P[t[:,1]]-P[t[:,0]],P[t[:,2]]-P[t[:,0]]);[np.add.at(n,t[:,k],c) for k in range(3)];n/=np.linalg.norm(n,axis=1,keepdims=True)
    tex=[np.array(Image.open('/root/jaw/porco_2.png').convert('RGB').resize((2048,2048)))];z=np.zeros(len(t),int);S=700;A=(P[i],n[i],m['t'],z,S,S);K=dict(uv=m['uv'],tex=tex,ss=1)
    sheet([[render(*A,0,3,(0,5,0),10.5,**K),render(*A,90,3,(0,5,0),10.5,**K),render(*A,0,70,(-4.8,8,.1),2.4,**K)],[render(*A,40,10,(-4.8,8,.1),2.4,**K),render(*A,40,15,(-.7,.4,.5),2,**K),render(*A,180,5,(0,8.8,0),3,**K)]],'shape.png')
