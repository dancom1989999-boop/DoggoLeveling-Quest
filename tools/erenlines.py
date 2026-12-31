# The Attack Titan when he goes berserk: his own skin with glowing lines in it, like cracks with fire behind them. They run in branches over his chest, shoulders, arms, back and
# neck, less over his thighs, and leave the rest of him as it is.
#   python3 erenlines.py <the PC version's eren.pak> <pc art> [erentex.bin]
import sys,struct,numpy as np; sys.path.insert(0,__file__.rsplit('/',1)[0] if '/' in __file__ else '.')
from erenpak import ErenPak; from PIL import Image; from numba import njit; from scipy.ndimage import gaussian_filter as G,distance_transform_edt; from scipy.spatial import cKDTree
SRC,ART=sys.argv[1:3]; S=2048; p=ErenPak(SRC)
@njit(cache=False)
def raster(uv,T,S):
    f=np.full((S,S),-1,np.int32); w=np.zeros((S,S,3),np.float32)
    for t in range(len(T)):
        a,b,c=uv[T[t,0]],uv[T[t,1]],uv[T[t,2]]; d=(b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])
        if abs(d)<1e-9: continue
        for y in range(max(0,int(min(a[1],b[1],c[1]))),min(S,int(max(a[1],b[1],c[1]))+2)):
            for x in range(max(0,int(min(a[0],b[0],c[0]))),min(S,int(max(a[0],b[0],c[0]))+2)):
                u=((b[0]-x)*(c[1]-y)-(b[1]-y)*(c[0]-x))/d; v=((c[0]-x)*(a[1]-y)-(c[1]-y)*(a[0]-x))/d; q=1-u-v
                if u>=-.002 and v>=-.002 and q>=-.002: f[y,x]=t; w[y,x,0]=u; w[y,x,1]=v; w[y,x,2]=q
    return f,w
r=np.random.RandomState(11); B4=np.tile(np.eye(4),(p.nb,1,1)); B4[:,:3]=p.B; home=lambda k:np.linalg.inv(B4[p.key[k]])[:3,3]; HD,CH,NK,LA,RA,LF,RF,LH,RH,LU,RU,LL,RL=[home(k) for k in(1,14,15,2,3,4,5,6,7,8,9,10,11)]
v=p.V['v'].astype(float); lo,hi=v.min(0),v.max(0)
def field(n,seed): 
    """soft noise in the room: the same on both sides of every seam of the picture"""
    q=np.random.RandomState(seed); K=q.normal(size=(24,3))*n; F=q.uniform(0,6.28,24); return lambda P:np.sin(P@K.T+F).sum(1)/np.sqrt(12)
wx,wy,wz=field(.9,1),field(.9,2),field(.9,3); hx,hy,hz=field(2.6,4),field(2.6,5),field(2.6,6); area=field(.34,7); spread=field(.8,8)
def cells(P,step,seed):
    q=np.random.RandomState(seed); n=int(np.prod((hi-lo+2)/step)); C=q.uniform(lo-1,hi+1,(n,3)); near=cKDTree(v).query(C)[0]<step*1.2; C=C[near]; d,i=cKDTree(C).query(P,k=3); a=C[i[:,0]]; b=C[i[:,1]]; m=np.linalg.norm(a-b,axis=1)
    return (d[:,1]**2-d[:,0]**2)/(2*m+1e-9)                                # metres to the border between two cells
def lines(part):
    uv=p.V['uv'].astype(float).copy(); uv[:,0]=(uv[:,0]%1.0001)*S; uv[:,1]=(1-uv[:,1]%1.0001)*S; T=p.T[part]; f,w=raster(uv,T,S); on=f>=0; P=(v[T[f[on]]]*w[on][...,None]).sum(1); Q=P+.34*np.stack([wx(P),wy(P),wz(P)],1)+.10*np.stack([hx(P),hy(P),hz(P)],1)
    big=cells(Q,2.1,3); small=cells(Q+.05*np.stack([hz(P),hx(P),hy(P)],1),1.15,5)
    seg=lambda A,B:(lambda t:np.linalg.norm(P-A-t[:,None]*(B-A),axis=1))(np.clip((P-A)@(B-A)/((B-A)@(B-A)),0,1)); g=lambda d,a:np.exp(-(d/a)**2)
    if part==0:
        much=np.maximum.reduce([1.0*g(np.linalg.norm((P-(CH+[0,.6,0]))*[.8,1,1],axis=1),5.0),.95*g(np.linalg.norm(P-LA,axis=1),3.4),.95*g(np.linalg.norm(P-RA,axis=1),3.4),1.0*g(seg(LA,LF),2.6),1.0*g(seg(RA,RF),2.6),1.05*g(seg(LF,LH),2.6),1.05*g(seg(RF,RH),2.6),.95*g(np.linalg.norm(P-NK,axis=1),2.6),.66*g(seg(LU,LL),3.0),.66*g(seg(RU,RL),3.0),.5*g(seg(LL,LL-[0,4,0]),2.2),.5*g(seg(RL,RL-[0,4,0]),2.2)])
        much=much+.24*area(P)-.04; hands=np.minimum(np.linalg.norm(P-LH,axis=1),np.linalg.norm(P-RH,axis=1)); much-=.6*(hands<.9)
    else:
        q=P-HD; much=.55+.25*area(P)-.7*((q[:,1]>1.62)|(np.abs(q[:,0])<.34)&(q[:,1]>.8))-.9*(np.abs(q[:,0])<.75)*(q[:,1]<.86)*(q[:,2]*np.sign((v[p.T[1]].mean((0,1))-HD)[2])>.55)      # his mouth, his nose and his forehead stay as they are
    k=np.clip((much-.34)/.30,0,1); wide=(.050+.030*np.clip(spread(P),-1,1))*(.35+.65*k); a=np.clip(1.25-np.abs(big)/wide,0,1); b=np.clip(1.15-np.abs(small)/(wide*.52),0,1)*np.clip((much-.52)/.25,0,1)
    core=np.maximum(a*np.minimum(1,k*1.7),b*.85); halo=np.exp(-np.abs(big)/.17)*k; C=np.zeros((S,S)); H=np.zeros((S,S)); C[on]=core; H[on]=halo; ix=distance_transform_edt(~on,return_distances=False,return_indices=True); return C[ix[0],ix[1]],H[ix[0],ix[1]]
out={}
for part,n in((0,'body'),(1,'face')):
    a=np.asarray(Image.open(ART+'/eren_%s.jpg'%n).convert('RGB').resize((S,S),Image.LANCZOS),float)/255; C,H=lines(part); C=G(C,.8); y,x=np.mgrid[:S,:S]/S; keep=np.ones((S,S))
    if part: keep[:,int(S*.80):]=0; keep[int(S*.60):,:int(S*.19)]=0; keep[int(S*.68):,int(S*.62):]=0; keep=G(keep,4); C*=keep; H*=keep
    hot=np.clip(C*1.15,0,1); ramp=np.stack([np.interp(hot,[0,.2,.5,.8,1],[0,.62,1,1,1]),np.interp(hot,[0,.2,.5,.8,1],[0,.07,.33,.66,.92]),np.interp(hot,[0,.2,.5,.8,1],[0,.01,.03,.16,.55])],-1)
    skin=a*(1-.55*np.clip(H*1.1-.15,0,1)[...,None]*[.55,1,1.05]); b=skin*(1-np.clip(hot*1.6,0,1))[...,None]+ramp; soft=H[...,None]*[.34,.075,.012]*.75; glow=np.clip(ramp+soft,0,1); b=np.clip(b+soft*.6,0,1)
    if part: eye=(x>.815)&(y<.37); glow[eye]=np.clip(a[eye]*[.75,1.0,.8]-.12,0,1)*.9                # and his eyes shine
    out[n+'_fire']=b; out[n+'_glow']=glow; print(n,'lines on %.0f%% of it, warm %.0f%%'%(100*(C>.3).mean(),100*(H>.3).mean()))
ims={k:Image.fromarray((v*255).round().astype('u1')) for k,v in out.items()}
for k,m in ims.items(): (m if 'fire' in k else m.resize((1024,1024),Image.LANCZOS)).save(ART+'/eren_%s.jpg'%k,quality=89)
if len(sys.argv)>3:
    import etcpak; F=sys.argv[3]; b=open(F,'rb').read(); q=0; P=[]
    while q<len(b): n=struct.unpack_from('<4i',b,q)[3]; P.append(b[q:q+16+n]); q+=16+n
    for at,k,most in((5,'body_fire',1024),(6,'face_fire',1024),(7,'body_glow',512),(8,'face_glow',512)):
        w0,h0,fm,_=struct.unpack_from('<4i',P[at],0); assert fm==45; m=ims[k].resize((w0,h0),Image.LANCZOS).convert('RGBA').transpose(Image.FLIP_TOP_BOTTOM); chain=b''; a,c=w0,h0
        while 1:
            g=m.resize((max(a,4),max(c,4)),Image.BOX if max(a,c)>4 else Image.NEAREST); chain+=etcpak.compress_etc2_rgb(np.array(g).tobytes(),*g.size)
            if a==1 and c==1: break
            a=max(1,a//2); c=max(1,c//2)
        print(k,w0,h0,len(P[at])-16,len(chain)); P[at]=struct.pack('<4i',w0,h0,45,len(chain))+chain
    open(F,'wb').write(b''.join(P)); print(F,len(P),'pictures')
