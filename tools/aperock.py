# The things the Beast Titan fights with: a boulder, what is left of it when he crushes it in his fist, single shards, and the ground he tears up. Made here, they are ours.
#   python3 aperock.py <ape.pak> <apetex.bin> <pc art>      puts them where the old rock was, with a picture of stone
import sys,struct,numpy as np
rng=np.random.RandomState(7)
def ico(n):
    t=(1+5**.5)/2; V=[(-1,t,0),(1,t,0),(-1,-t,0),(1,-t,0),(0,-1,t),(0,1,t),(0,-1,-t),(0,1,-t),(t,0,-1),(t,0,1),(-t,0,-1),(-t,0,1)]; V=[np.array(v)/np.linalg.norm(v) for v in V]
    F=[(0,11,5),(0,5,1),(0,1,7),(0,7,10),(0,10,11),(1,5,9),(5,11,4),(11,10,2),(10,7,6),(7,1,8),(3,9,4),(3,4,2),(3,2,6),(3,6,8),(3,8,9),(4,9,5),(2,4,11),(6,2,10),(8,6,7),(9,8,1)]
    for _ in range(n):
        C={};G=[]
        def mid(a,b):
            k=(min(a,b),max(a,b))
            if k not in C: v=V[a]+V[b]; V.append(v/np.linalg.norm(v)); C[k]=len(V)-1
            return C[k]
        for a,b,c in F: x,y,z=mid(a,b),mid(b,c),mid(c,a); G+=[(a,x,z),(b,y,x),(c,z,y),(x,y,z)]
        F=G
    return np.array(V),np.array(F)
W=[(rng.normal(size=3),rng.rand()*6.3) for _ in range(40)]
def noise(v,f,seed=0): return sum(np.sin(v@W[(i+seed)%40][0]*f*(1+.35*i)+W[(i+seed)%40][1])/(1+.6*i) for i in range(7))/3
def stone(n,size,flats,rough,seed,crush=.8,low=.55,high=.88):
    r=np.random.RandomState(seed); v,f=ico(n); v=v*(1+.1*noise(v,1.6,seed)[:,None])
    for _ in range(flats): d=r.normal(size=3); d/=np.linalg.norm(d); h=r.uniform(low,high); o=v@d-h; v=v-np.where(o>0,o*crush,0)[:,None]*d      # broken flat here and there
    v=v*(1+rough*noise(v,6,seed+9)+rough*.6*noise(v,13,seed+20))[:,None]; return v*np.array(size),f
def done(v,f,scale,sharp=24):
    """Corners with their own normals where the stone breaks sharply, and the picture laid on from the nearest side."""
    a,b,c=v[f[:,0]],v[f[:,1]],v[f[:,2]]; n=np.cross(b-a,c-a); area=np.linalg.norm(n,axis=1); fn=n/np.maximum(area,1e-12)[:,None]
    at=[[] for _ in v]; [at[i].append(k) for k,t in enumerate(f) for i in t]; P=[];N=[];U=[];T=[];M={}
    ax=np.abs(fn).argmax(1)
    for k,t in enumerate(f):
        q=[]
        for i in t:
            g=[j for j in at[i] if fn[j]@fn[k]>np.cos(np.radians(sharp))]; nn=(n[g]).sum(0); nn/=np.linalg.norm(nn)+1e-12; key=(i,ax[k],tuple(np.round(nn,2)))
            if key not in M: p=v[i]; u=[(p[2],p[1]),(p[0],p[2]),(p[0],p[1])][ax[k]]; M[key]=len(P); P.append(p); N.append(nn); U.append((u[0]/scale+.13*ax[k],u[1]/scale+.31*ax[k]))
            q.append(M[key])
        T.append(q)
    return np.array(P),np.array(N),np.array(U),np.array(T)
def join(L):
    P=[];F=[];o=0
    for v,f in L: P.append(v); F.append(f+o); o+=len(v)
    return np.concatenate(P),np.concatenate(F)
def turned(v,r): q=r.normal(size=(3,3)); q=np.linalg.qr(q)[0]; q=q*np.sign(np.linalg.det(q)); return v@q.T
def things():
    O=[]; v,f=stone(3,(1.72,1.5,1.62),19,.022,3,.96,.6,.92); O.append(('Boulder',*done(v,f,3.2)))
    r=np.random.RandomState(5); L=[]                                                       # crushed in his fist
    for i in range(9): v,f=stone(2,(1.25,.8,.95),11,.012,30+i,1.,.32,.8); v=turned(v,r)*r.uniform(.42,.68); d=r.normal(size=3); d/=np.linalg.norm(d); L.append((v+d*r.uniform(.45,.85)*[1,.8,1],f))
    O.append(('Crushed in his fist',*done(*join(L),2.4)))
    for i in range(4): v,f=stone(2,[(1.5,.75,1.0),(1.0,1.3,.75),(1.7,.62,.75),(1.1,.9,1.25)][i],12,.012,50+i,1.,.3,.8); O.append(('Shard %d'%(i+1),*done(v,f,2.4)))
    L=[]                                                                                    # slabs of ground, pushed up in a ring
    for i in range(11):
        a=i/11*2*np.pi+r.uniform(-.15,.15); v,f=stone(2,(1.15,1.15,1.15),9,.015,70+i,1.,.4,.85); w=r.uniform(.9,1.5); v=np.sign(v)*np.abs(v)**.75*[w,.32,r.uniform(1.1,1.8)]; t=r.uniform(.45,.95); c,s=np.cos(t),np.sin(t); v=v@np.array([[1,0,0],[0,c,-s],[0,s,c]]).T; c,s=np.cos(-a),np.sin(-a); d=r.uniform(3.0,3.7); v=v@np.array([[c,0,-s],[0,1,0],[s,0,c]]).T if 0 else np.stack([v[:,0]*np.cos(a)+v[:,2]*np.sin(a),v[:,1],-v[:,0]*np.sin(a)+v[:,2]*np.cos(a)],1); L.append((v+[np.sin(a)*d,r.uniform(.1,.35),np.cos(a)*d],f))
    for i in range(8): a=r.uniform(0,6.3); d=r.uniform(1.6,5.2); v,f=stone(0,(1,.8,.9),3,.03,90+i,1.); L.append((turned(v,r)*r.uniform(.2,.45)+[np.sin(a)*d,.15,np.cos(a)*d],f))
    O.append(('Torn up ground',*done(*join(L),2.4))); return O
def picture(n=1024):
    """Grey stone with grain, cracks and lighter broken edges. It goes on at its borders."""
    k=np.random.RandomState(11); fy=np.fft.fftfreq(n)[:,None]*n; fx=np.fft.fftfreq(n)[None]*n; R=np.hypot(fx,fy)
    def cloud(p,lo=1,hi=1e9): a=np.fft.ifft2(np.fft.fft2(k.normal(size=(n,n)))*np.where((R>=lo)&(R<hi),1/np.maximum(R,1)**p,0)).real; return (a-a.mean())/a.std()
    big,mid,fine=cloud(1.7,1,60),cloud(1.0,10),cloud(.35,90); ridge=lambda a,w:np.exp(-(a/w)**2); cr=np.maximum(ridge(cloud(1.8,2,80),.035),.7*ridge(cloud(1.7,4,120),.03)); layers=np.sin((np.arange(n)[:,None]/n*2*np.pi*9)+big*1.3)
    h=.47+.12*big+.12*mid+.1*fine+.05*layers-.42*cr; h=np.clip(h,0,1); base=np.array([118,112,104])/255; warm=np.array([142,126,104])/255; m=np.clip(.5+.35*cloud(1.8,1,30),0,1)[...,None]
    c=(base*(1-m)+warm*m)*(.22+1.45*h[...,None]); return np.clip(c*255,0,255).astype('u1')
if __name__=='__main__':
    from PIL import Image; import etcpak
    sys.path.insert(0,'/root/x/quest/tools'); pak,texf,art=sys.argv[1:4]; b=open(pak,'rb').read(); O=things()
    from apepak import Pak
    p=Pak(pak); q=p.at_verts+4+p.nv*56+40+p.nb*48
    for t in p.T: k=t.size; q+=4+(k+k%2)*2
    I=lambda q:struct.unpack_from('<i',b,q)[0]; q+=4+I(q)*16; n=I(q); q+=4
    for _ in range(n): q+=4+(I(q)+3)//4*4
    o=[b[:q]]
    def mesh(P,N,U,T): return struct.pack('<2i',len(P),T.size)+np.c_[P,N,U].astype('<f4').tobytes()+T.astype('<u2').tobytes()+(b'\0\0' if T.size%2 else b'')
    o.append(mesh(*O[0][1:])); o.append(struct.pack('<i',len(O)-1)); [o.append(mesh(*x[1:])) for x in O[1:]]; o=b''.join(o); open(pak,'wb').write(o); print([(x[0],len(x[1]),len(x[4])) for x in O],'pak',len(o)//1024)
    im=Image.fromarray(picture()); im.save('/tmp/m/stone.png'); im.save(art+'/ape_bark.jpg',quality=90)
    t=open(texf,'rb').read(); q=0; out=[]
    while q<len(t): w,h,f,l=struct.unpack_from('<4i',t,q); out.append(t[q:q+16+l]); q+=16+l
    m=im.resize((512,512),Image.LANCZOS).convert('RGBA').transpose(Image.FLIP_TOP_BOTTOM); chain=b''; a=512
    while 1:
        s=max(a,4); chain+=etcpak.compress_etc2_rgb(np.array(m.resize((s,s),Image.BOX if a>4 else Image.NEAREST)).tobytes(),s,s)
        if a==1: break
        a//=2
    out[4]=struct.pack('<4i',512,512,45,len(chain))+chain; open(texf,'wb').write(b''.join(out)); print('pictures',len(out))
