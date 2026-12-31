# Crystal Caverns: the new look of the two halls, and Deep Caverns, the same map with many more caves around it.
#   python3 caves.py <cave.pkl: the game's own shapes> <folder of Columns1.npy, Columns2.npy> <work folder>     writes <work folder>/caves.pkl, then cavepack.py makes the file of it
# All rock is one number for each place: how far it is to the next wall (below zero: air). From that come the shapes, what you stand on, the light and what is seen from where.
# x and z lie flat, y goes up, metres, as in the game. A side is seen from where cross(b-a, c-a) points to.
import numpy as np,math,pickle,sys,os,time
from numba import njit,prange
from skimage.measure import marching_cubes
from scipy.interpolate import CubicSpline
from scipy.spatial import cKDTree
GAME,COLS,OUT=sys.argv[1:4]; T0=time.time(); log=lambda *a: print('%5.0fs'%(time.time()-T0),*a,flush=True); V=lambda *a:np.array(a,float)
STEP=3.2; LO=V(-588,-9,-351); HI=V(588,243,897)            # the game takes you back to the start outside of x -600..600, y -2..398, z -360..940: all caves are well inside
N=np.round((HI-LO)/STEP).astype(int)+1
# ---- noise ----
@njit
def h3(x,y,z,s):
    n=(x*374761393+y*668265263+z*1274126177+s*974634777)&0xffffffff; n=((n^(n>>13))*1103515245)&0xffffffff; n=((n^(n>>16))*668265263)&0xffffffff; return ((n^(n>>15))&0xffffff)/16777215.
@njit(parallel=True)
def noise(P,size,seed,rounds=1):
    o=np.zeros(len(P))
    for i in prange(len(P)):
        a=1.; w=0.; f=1/size; v=0.
        for r in range(rounds):
            x,y,z=P[i,0]*f,P[i,1]*f,P[i,2]*f; X,Y,Z=int(math.floor(x)),int(math.floor(y)),int(math.floor(z)); x-=X; y-=Y; z-=Z; x=x*x*(3-2*x); y=y*y*(3-2*y); z=z*z*(3-2*z); q=0.
            for a0 in range(2):
                for b0 in range(2):
                    for c0 in range(2): q+=(x if a0 else 1-x)*(y if b0 else 1-y)*(z if c0 else 1-z)*h3(X+a0,Y+b0,Z+c0,seed+r)
            v+=q*a; w+=a; a*=.5; f*=2.03
        o[i]=v/w*2-1
    return o
sm=lambda a,b,x: (lambda t: t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
# ---- the two halls of the game ----
I=pickle.load(open(GAME,'rb')); W=[o for o in I[0] if o['path']=='/Environment/Walls'][0]; _,WV,WT=I[1][W['mesh']]; WT=[np.asarray(t).reshape(-1,3) for t in WT]; MID=((-1.,-27.),(0.,596.))
def radii():
    q=WV[WT[30]]; out=[]
    for cx,cz in MID:
        R=np.full((180,29),np.nan)
        a,b,c=[q[:,i]-V(cx,0,cz) for i in range(3)]; e1,e2=b-a,c-a
        for i in range(180):
            w=i*math.pi/90; d=V(math.cos(w),0,math.sin(w)); h=np.cross(d,e2); de=(e1*h).sum(1); de=np.where(abs(de)<1e-9,1e-9,de)
            for j in range(29):
                s=V(0,.5+j*4,0)-a; u=(s*h).sum(1)/de; k=np.cross(s,e1); v=(k@d)/de; t=(e2*k).sum(1)/de; g=t[(u>=-1e-6)&(v>=-1e-6)&(u+v<=1+1e-6)&(t>150)]
                if len(g) and g.min()<285: R[i,j]=g.min()
        for j in range(29): ok=np.where(~np.isnan(R[:,j]))[0]; R[:,j]=np.interp(np.arange(180),np.r_[ok-180,ok,ok+180],np.tile(R[ok,j],3)); 
        med=np.median(np.stack([np.roll(R,k,0) for k in range(-9,10)]),0); out.append(np.where(R>med+6,med,R))
    return out
RAD=radii(); log('halls',[(r[:,0].mean().round(1),r[:,8].mean().round(1),r[:,28].mean().round(1)) for r in RAD])
def inside(P):                                            # how deep inside the game's halls: above zero = inside
    o=np.full(len(P),-1e9)
    for (cx,cz),R in zip(MID,RAD):
        x,z=P[:,0]-cx,P[:,2]-cz; r=np.hypot(x,z); a=np.degrees(np.arctan2(z,x))/2%180; h=np.clip((P[:,1]-.5)/4,0,28); i=np.floor(a).astype(int)%180; f=a-np.floor(a); j=np.minimum(h.astype(int),27); g=h-j; w=(R[i,j]*(1-g)+R[i,j+1]*g)*(1-f)+(R[(i+1)%180,j]*(1-g)+R[(i+1)%180,j+1]*g)*f
        o=np.maximum(o,np.minimum(np.minimum(w-r,113.2-P[:,1]),P[:,1]+.5))
    return o
# ---- the new caves ----
# halls: name, middle, floor, how wide in x and z, how high, the colour of its crystals
HALLS=[('Amethyst Hall',425,-30,.1,72,62,78,'violet'),('Lake Hall',428,585,3.,80,66,70,'ice'),('Emerald Hall',-432,40,.1,70,78,74,'green'),('Ember Hall',-428,640,.1,76,64,82,'amber'),('Crown Hall',0,279,150.,105,62,72,'mixed')]
SHAFT=(430.,285.,34.,3.,226.)
# tunnels: name, how wide, places x y z of the floor on its way, how much higher than wide, does it have a floor
TUN=[('A east',12.,[(222,.1,-52),(262,.1,-50),(310,.1,-42),(372,.1,-34)],1,1),
('A north east',12.,[(182,.1,126),(222,.1,158),(262,.1,190),(322,1.5,236),(406,3,272)],1,1),
('Amethyst to the shaft',11.5,[(430,.1,16),(468,1,92),(402,4,172),(424,3,262)],1,1),
('Shaft to the lake',11.5,[(438,3,308),(392,5,384),(462,4,455),(432,3,540)],1,1),
('B east',12.,[(222,.1,598),(262,.1,601),(306,1.4,606),(372,3,590)],1,1),
('B south east',12.,[(168,.1,428),(206,.1,392),(256,.1,358),(332,2,328),(406,3,298)],1,1),
('A west',12.,[(-224,.1,-18),(-264,.1,-10),(-312,.1,4),(-382,.1,32)],1,1),
('A north west',12.,[(-184,.1,126),(-224,.1,156),(-272,.1,182),(-362,1.5,206),(-458,.1,216)],1,1),
('B west',12.,[(-222,.1,606),(-262,.1,614),(-306,.1,626),(-374,.1,640)],1,1),
('B south west',12.,[(-168,.1,428),(-206,.1,394),(-262,.1,370),(-342,1.5,346),(-408,.1,332)],1,1),
('South way',11.5,[(425,.1,-72),(404,3,-178),(304,6,-264),(176,8,-314),(84,24,-329),(0,38,-333),(-84,24,-329),(-176,8,-314),(-302,6,-262),(-404,3,-150),(-430,.1,-16)],1,1),
('South east door',11.5,[(178,8,-316),(152,3,-282),(128,.1,-244),(112,.1,-212)],1,1),('South west door',11.5,[(-178,8,-316),(-152,3,-282),(-128,.1,-244),(-112,.1,-212)],1,1),
('The Rift',13.,[(-430,.1,96),(-474,.1,212),(-402,.1,330),(-458,.1,452),(-430,.1,590)],2.5,1),
('Chimney A',10.5,[(-48,106,158),(-44,128,192),(-36,152,238)],1,0),('Chimney B',10.5,[(48,106,398),(44,128,366),(36,152,322)],1,0),
('Crown to the shaft',11.5,[(84,150,279),(196,157,246),(312,150,300),(404,142,287)],1,1),
('Crown to the Rift',11.5,[(-84,150,279),(-206,143,312),(-322,100,336),(-402,52,330)],1,1),
('High way',11.,[(430,202,262),(414,188,158),(446,132,70),(428,58,-8)],1,0),
('Middle way',11.5,[(432,92,304),(474,82,412),(438,48,540)],1,1)]
# rock that is left standing in the air: bridges (two ends, half as wide, half as thick), pillars (x, z, floor, top, how thick) and the ledges of the shaft (height, which way, how far round)
BRIDGES=[((-500,30,215),(-420,27,240),4.5,2.4),((-440,34,300),(-370,31,340),4.5,2.4),((-490,24,430),(-410,27,470),4.5,2.4),((-435,52,390),(-425,50,420),5,2.6),((360,34,-45),(492,38,-18),5,2.6),((350,30,560),(505,33,612),5,2.6),((-500,31,60),(-365,28,22),5,2.6),((-500,38,622),(-356,36,660),5,2.6),((392,48,270),(468,52,300),4.5,2.4),((400,98,310),(462,95,262),4.5,2.4),((398,146,284),(466,150,288),4.5,2.4),((404,186,262),(456,184,310),4.5,2.4),((-92,176,262),(92,180,296),5,2.6)]
PILLARS=[(398,-8,0,80,5.),(452,-58,0,80,6.),(470,2,0,80,4.),(-458,10,0,76,5.5),(-405,78,0,76,5.),(-395,612,0,84,5.),(-462,664,0,84,6.),(-420,672,0,84,4.),(380,604,0,72,5.),(476,560,0,72,5.5),(-52,262,148,226,5.),(50,300,148,226,6.),(0,302,148,226,4.)]
LEDGES=[(24+i*21.5,.9+i*2.05,1.0) for i in range(9)]
PONDS=[(436,575,34,26,1.9),(430,285,20,20,1.9)]          # x, z, how wide, height of the water
def ways():
    o=[]
    for nm,r,pts,tall,fl in TUN:
        p=np.array(pts,float); s=np.r_[0,np.cumsum(np.linalg.norm(np.diff(p,axis=0),axis=1))]; c=CubicSpline(s,p); t=np.linspace(0,s[-1],int(s[-1]/2)+2); q=c(t); q[:,1]=np.interp(t,s,p[:,1]) if len(p)<4 else np.clip(q[:,1],p[:,1].min(),p[:,1].max()); o.append(q)
    return o
WAYS=ways(); log('ways',int(sum(np.linalg.norm(np.diff(w,axis=0),axis=1).sum() for w in WAYS)),'m')
def smin(a,b,k): h=np.clip(.5+.5*(b-a)/k,0,1); return b*(1-h)+a*h-k*h*(1-h)
def field(P):
    """how far to the next wall, below zero in the air; and the floor below"""
    o=np.full(len(P),40.); ins=inside(P); calm=1-sm(-30,-6,ins)       # near the old halls everything is calm, so the floors fit
    n1=noise(P,26.,11,2)*calm; n2=noise(P,9.,21,2); rough=n1*5.+n2*1.7*(.35+.65*calm)
    fl_=noise(P*V(1,0,1),30.,31,2)*calm
    for nm,cx,cz,f,rx,rz,h,_ in HALLS:
        k=(abs(P[:,0]-cx)<rx+30)&(abs(P[:,2]-cz)<rz+30)&(P[:,1]>f-12)&(P[:,1]<f+h+25)
        if not k.any(): continue
        p=P[k]; q=np.hypot((p[:,0]-cx)/rx,(p[:,2]-cz)/rz); v=np.maximum(p[:,1]-f,0)/h; g=((q**3.2+v**2.4)**(1/2.8)-1)*min(rx,h)*.82+rough[k]*1.15
        fh=f+np.maximum(0,fl_[k])*2.6*(1-sm(.75,.95,q))
        for px,pz,w,d,_ in PONDS:
            if abs(px-cx)<60 and abs(pz-cz)<60: e=np.hypot((p[:,0]-px)/w,(p[:,2]-pz)/d)+n2[k]*.12; fh=np.where(e<1.25,f-2.3*(1-sm(.55,1.15,e)),fh)
        o[k]=np.minimum(o[k],np.maximum(g,fh-p[:,1]))
    x,z,R,f,top=SHAFT; k=(abs(P[:,0]-x)<R+22)&(abs(P[:,2]-z)<R+22); p=P[k]; d=np.hypot(p[:,0]-x,p[:,2]-z); e=d/20+n2[k]*.1; fh=f-2.3*(1-sm(.55,1.15,e)); wob=n1[k]*4; o[k]=np.minimum(o[k],np.maximum(np.maximum(d-R+rough[k]*.9+3*sm(top-26,top+4,p[:,1])*8,p[:,1]-top+rough[k]),fh-p[:,1]))
    for (nm,r,_,tall,fl),q in zip(TUN,WAYS):
        lo,hi=q.min(0)-r-16,q.max(0)+r*(1+1.6*(tall>1)*2)+16; k=np.where(((P>lo)&(P<hi)).all(1))[0]
        if not len(k): continue
        up=5.5 if fl else 0.; c=q+V(0,up*(1 if tall==1 else 1),0); s=V(1,1/tall,1)
        d,j=cKDTree(c*V(1,1,1) if tall==1 else c[:,[0,2]]).query(P[k] if tall==1 else P[k][:,[0,2]],workers=-1)
        if tall>1: dy=np.maximum(P[k][:,1]-c[j,1],0)/tall; d=np.hypot(d,dy)*1.; 
        g=d-r-1.2+rough[k]*(.62 if tall==1 else .95)
        if fl: g=np.maximum(g,q[j,1]+np.maximum(0,fl_[k])*(1.2 if tall==1 else 2.)-P[k][:,1])
        o[k]=np.minimum(smin(o[k],g,3.),np.minimum(o[k],g)) if not fl else np.minimum(o[k],g)
    solid=np.full(len(P),40.)
    for a,b,w,t in BRIDGES:
        a,b=V(*a),V(*b); m=(a+b)/2; e=b-a; k=np.where(np.linalg.norm(P-m,axis=1)<np.linalg.norm(e)/2+25)[0]; p=P[k]; u=np.clip(((p-a)@e)/(e@e),0,1); c=a+u[:,None]*e; c[:,1]+=4*u*(1-u)*3; d=p-c; big=1+1.1*(2*abs(u-.5))**3; g=(np.sqrt((np.hypot(d[:,0],d[:,2])/(w*big))**2+(d[:,1]/(t*big))**2)-1)*t*big+n2[k]*.7; solid[k]=np.minimum(solid[k],g)
    for x,z,a,b,r in PILLARS:
        k=np.where((abs(P[:,0]-x)<30)&(abs(P[:,2]-z)<30)&(P[:,1]>a-9)&(P[:,1]<b+9))[0]; p=P[k]; h=(p[:,1]-a)/(b-a); w=r*(1+1.5*(2*abs(h-.5))**4); solid[k]=np.minimum(solid[k],np.hypot(p[:,0]-x,p[:,2]-z)-w+n2[k]*1.5)
    x,z,R=SHAFT[:3]; k=np.where((abs(P[:,0]-x)<60)&(abs(P[:,2]-z)<60))[0]; p=P[k]; rr=np.hypot(p[:,0]-x,p[:,2]-z); w=np.arctan2(p[:,2]-z,p[:,0]-x)
    for h,a,half in LEDGES: da=abs((w-a+math.pi)%(2*math.pi)-math.pi); g=np.maximum(np.maximum(R-13.5-rr,abs(p[:,1]-h)-2.3),(da-half)*rr); solid[k]=np.minimum(solid[k],g+n2[k]*.8)
    return np.maximum(o,-solid)
class Tri:                                                # shapes are collected here: corners, numbers, colours and where the picture lies
    def __init__(s): s.v=[];s.t=[];s.c=[];s.uv=[];s.n=0
    def add(s,v,t,c,uv): s.v.append(np.asarray(v,float)); s.t.append(np.asarray(t,int)+s.n); s.c.append(np.asarray(c,float)); s.uv.append(np.asarray(uv,float)); s.n+=len(v)
    def all(s): return np.concatenate(s.v),np.concatenate(s.t),np.concatenate(s.c),np.concatenate(s.uv)
def trisel(v,t): u,i=np.unique(t.ravel(),return_inverse=True); return v[u],i.reshape(-1,3),u
def clip(v,t,f,keep=0.):                                  # what lies where f<keep goes; sides that are cut get new corners
    d=f-keep; inn=d>=0; n=inn[t].sum(1); T=[t[n==3]]; nv=[v]; at=len(v)
    for k,q in((1,t[n==1]),(2,t[n==2])):
        if not len(q): continue
        i=np.argmax(inn[q]==(k==1),1); q=np.stack([q[np.arange(len(q)),(i+j)%3] for j in range(3)],1); a,b,c=q.T
        x=v[a]+(v[b]-v[a])*(d[a]/(d[a]-d[b]))[:,None]; y=v[a]+(v[c]-v[a])*(d[a]/(d[a]-d[c]))[:,None]; m=len(q); X=at+np.arange(m); Y=X+m; at+=2*m; nv+=[x,y]
        T+= [np.stack([a,X,Y],1)] if k==1 else [np.stack([X,b,c],1),np.stack([X,c,Y],1)]
    v=np.concatenate(nv); t=np.concatenate(T); w,i=np.unique(np.round(v*200).astype(np.int64),axis=0,return_inverse=True); t=i.reshape(-1)[t]; t=t[(t[:,0]!=t[:,1])&(t[:,1]!=t[:,2])&(t[:,0]!=t[:,2])]; return trisel(w/200.,t)[:2]
def normals(v,t): n=np.cross(v[t[:,1]]-v[t[:,0]],v[t[:,2]]-v[t[:,0]]); o=np.zeros_like(v); [np.add.at(o,t[:,i],n) for i in range(3)]; return o/np.maximum(np.linalg.norm(o,axis=1),1e-9)[:,None],n
if __name__=='__main__':
    G=np.empty(N,np.float32)
    ys=LO[1]+np.arange(N[1])*STEP; zs=LO[2]+np.arange(N[2])*STEP
    for i in range(0,N[0],8):
        xs=LO[0]+np.arange(i,min(i+8,N[0]))*STEP; P=np.stack(np.meshgrid(xs,ys,zs,indexing='ij'),-1).reshape(-1,3); near=np.zeros(len(P),bool); G[i:i+8]=field(P).reshape(len(xs),N[1],N[2])
    G[[0,-1]]=np.maximum(G[[0,-1]],1); G[:,[0,-1]]=np.maximum(G[:,[0,-1]],1); G[:,:,[0,-1]]=np.maximum(G[:,:,[0,-1]],1); log('field',(G<0).sum()*27,'m3 of air')
    np.save(OUT+'/G.npy',G)
