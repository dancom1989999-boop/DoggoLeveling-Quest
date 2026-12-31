# Looks at capes on the cloak: python3 view.py <out.png> <size> <views, e.g. back,q,front> <shape ids or own> <folder[:folder..]> <design ids or all>
import sys,os,struct,numpy as np,numba as nb
from PIL import Image,ImageDraw
H=os.path.dirname(os.path.abspath(__file__))+'/'
import cloaks_fit as F
@nb.njit(cache=True)
def raster(P,Z,W3,uv,tri,S,zb,out_uv,out_n,N):
    for t in range(len(tri)):
        a,b,c=tri[t]; ax,ay=P[a]; bx,by=P[b]; cx,cy=P[c]; D=(by-cy)*(ax-cx)+(cx-bx)*(ay-cy)
        if abs(D)<1e-9: continue
        x0=max(0,int(min(ax,bx,cx))); x1=min(S-1,int(max(ax,bx,cx))+1); y0=max(0,int(min(ay,by,cy))); y1=min(S-1,int(max(ay,by,cy))+1)
        for y in range(y0,y1+1):
            for x in range(x0,x1+1):
                X=x+.5; Y=y+.5; w0=((by-cy)*(X-cx)+(cx-bx)*(Y-cy))/D; w1=((cy-ay)*(X-cx)+(ax-cx)*(Y-cy))/D; w2=1-w0-w1
                if w0<0 or w1<0 or w2<0: continue
                z=w0*Z[a]+w1*Z[b]+w2*Z[c]
                if z<zb[y,x]:
                    zb[y,x]=z
                    for k in range(2): out_uv[y,x,k]=w0*uv[a,k]+w1*uv[b,k]+w2*uv[c,k]
                    for k in range(3): out_n[y,x,k]=w0*N[a,k]+w1*N[b,k]+w2*N[c,k]
VIEW=dict(back=(0,.10),q=(.62,.12),qq=(-.62,.12),front=(3.14159,.05),side=(1.4,.08),top=(.25,.85))
def mips(tex):
    L=[tex.astype(np.float32)]
    while L[-1].shape[0]>8: a=L[-1]; L.append((a[0::2,0::2]+a[1::2,0::2]+a[0::2,1::2]+a[1::2,1::2])/4)
    return L
def sample(L,u,v,lod):
    o=0
    lod=np.clip(lod,0,len(L)-1.001); l0=lod.astype(int); f=(lod-l0)[:,None]
    r=np.zeros((len(u),3),np.float32)
    for k in range(len(L)):
        for add,w in((0,1-f),(1,f)):
            m=(l0+add==k)
            if not m.any(): continue
            T=L[k]; h=T.shape[0]; x=np.clip(u[m]*h-.5,0,h-1.001); y=np.clip((1-v[m])*h-.5,0,h-1.001); ix=x.astype(int); iy=y.astype(int); fx=(x-ix)[:,None]; fy=(y-iy)[:,None]
            r[m]+=w[m]*((T[iy,ix]*(1-fx)+T[iy,ix+1]*fx)*(1-fy)+(T[iy+1,ix]*(1-fx)+T[iy+1,ix+1]*fx)*fy)
    return r
def render(parts,tex,view,S,zoom=.95,bg=(.60,.66,.72),mid=None,glow=0.,SS=3):
    """parts: list of V,N,U,T. tex: HxHx3 0..1"""
    az,el=VIEW[view]; c,s=np.cos(az),np.sin(az); R=np.array([[c,0,s],[0,1,0],[-s,0,c]]); c,s=np.cos(el),np.sin(el); R=np.array([[1,0,0],[0,c,s],[0,-s,c]])@R      # the cape's back looks to -z: camera there
    allv=np.concatenate([p[0] for p in parts]); m=(allv.max(0)+allv.min(0))/2 if mid is None else np.array(mid); Q=S*SS; k=Q*zoom/max(np.ptp(allv,0).max(),1e-6)
    zb=np.full((Q,Q),1e9); ou=np.zeros((Q,Q,2)); on=np.zeros((Q,Q,3))
    for V,N,U,T in parts:
        p=(V-m)@R.T; n=N@R.T; P=np.c_[Q/2+p[:,0]*k,Q/2-p[:,1]*k]; raster(P,p[:,2].copy(),0.,U.astype(float),T.astype(np.int64),Q,zb,ou,on,n)
    hit=zb<1e8; dx=np.zeros((Q,Q)); 
    gx=np.gradient(ou,axis=1); gy=np.gradient(ou,axis=0); H_=tex.shape[0]
    a=np.hypot(gx[...,0],gx[...,1])*H_; b=np.hypot(gy[...,0],gy[...,1])*H_; lod=np.log2(np.maximum(np.minimum(a,b)*SS*1.0,1e-6)); import scipy.ndimage as nd; lod=nd.minimum_filter(np.where(hit,np.clip(lod,0,8),9),5)      # like aniso filtering, a little
    out=np.ones((Q,Q,3),np.float32)*np.array(bg,np.float32); u=ou[hit]; col=sample(mips(tex),u[:,0],u[:,1],lod[hit]); n=on[hit]; n/=np.linalg.norm(n,axis=1,keepdims=True)+1e-9
    n=np.where(n[:,2:3]>0,-n,n); L=np.array([-.35,.65,-.68]); L/=np.linalg.norm(L); d=np.clip(n@L,0,1); amb=.52+.12*n[:,1]
    out[hit]=np.clip(col*(amb+.62*d)[:,None]+col*glow*.7*.6,0,1)
    out=out.reshape(S,SS,S,SS,3).mean((1,3)); return Image.fromarray(np.uint8(out*255+.5))
def load(f): return np.asarray(Image.open(f).convert('RGB')).astype(np.float32)/255
if __name__=='__main__':
    out,S,views,shapes,folders,ids=sys.argv[1:7]; S=int(S); views=views.split(','); shapes=shapes.split(','); folders=folders.split(':')
    if shapes==['all']: shapes=F.IDS
    W=[l.split('|') for l in open(H+'../art/wear.txt') if l.startswith('cape|')]; G={w[1]:float(w[5]) for w in W}; ids=[w[1] for w in W] if ids=='all' else ids.split(',')
    cells=[]
    for i in ids:
        for fo in folders:
            t=load(f'{fo}/c_{i}.jpg' if os.path.exists(f'{fo}/c_{i}.jpg') else f'{fo}/c_{i}.png')
            for s in shapes:
                x=t if s=='own' else F.fit(t,s)
                for v in views: im=render(F.parts(s),x,v,S,glow=G[i]); ImageDraw.Draw(im).text((4,2),f'{i} {"" if s=="own" else s}',fill='black'); cells.append(im)
    per=len(folders)*len(shapes)*len(views); cols=per if per>4 else per*max(1,int(sys.argv[7]) if len(sys.argv)>7 else 8//per)
    o=Image.new('RGB',(S*cols,S*((len(cells)+cols-1)//cols)))
    for k,c in enumerate(cells): o.paste(c,(k%cols*S,k//cols*S))
    o.save(out)
