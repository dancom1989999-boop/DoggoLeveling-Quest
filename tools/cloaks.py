# The shapes of the cloaks: cloaks.bin. The game's cloak is cloth that moves, tied to its 171 corners. Every shape has the same corners in the same order, only somewhere else,
# so the cloth goes on moving and every design of the shop fits on every shape. What does not move (collars, shoulder plates, wings) is a second mesh.
#   python3 cloaks.py <cape.pkl: the game's cloak> <out file> [<folder with c_*.jpg> <picture to look at>]
import sys,math,struct,pickle,numpy as np
V,N,U,T=pickle.load(open(sys.argv[1],'rb')); T=np.array(T[0]).reshape(-1,3); V=np.array(V,float); U=np.array(U,float)
sm=lambda a,b,x:(lambda q:q*q*(3-2*q))(np.clip((x-a)/(b-a),0,1))
x,y,z=V.T; low=np.clip((.17-y)/.34,0,1); ang=np.arctan2(x,-(z+.03)); back=sm(.05,-.12,z)      # low: 0 at the shoulders, 1 at the lowest hem; ang: 0 behind you
def put(dx=0,dy=0,dz=0): return np.stack([x+dx,y+dy,z+dz],1)
out_=lambda k:(x*k*low,(z+.03)*k*low)
class X:                                                     # the parts that do not move
    def __init__(s): s.t=[]
    def tri(s,a,b,c): s.t.append((a,b,c))
    def quad(s,a,b,c,d): s.tri(a,b,c); s.tri(a,c,d)
    def tube(s,ring,n,m,close):                              # ring(i,j): a point; i along, j around
        for i in range(n if close else n-1):
            for j in range(m): a,b=(i+1)%n,(j+1)%m; s.quad(ring(i,j),ring(a,j),ring(a,b),ring(i,b))
    def plate(s,rows,thick):                                 # a bent plate from rows of points, with a back side
        R=np.array(rows,float); n,m=R.shape[:2]; gu=np.gradient(R,axis=0); gv=np.gradient(R,axis=1); nn=np.cross(gu,gv); nn/=np.linalg.norm(nn,axis=2,keepdims=True)+1e-9; B=R-nn*thick
        for i in range(n-1):
            for j in range(m-1): s.quad(R[i,j],R[i,j+1],R[i+1,j+1],R[i+1,j]); s.quad(B[i,j],B[i+1,j],B[i+1,j+1],B[i,j+1])
        for i in range(n-1): s.quad(R[i,0],R[i+1,0],B[i+1,0],B[i,0]); s.quad(R[i,-1],B[i,-1],B[i+1,-1],R[i+1,-1])
        for j in range(m-1): s.quad(R[0,j],B[0,j],B[0,j+1],R[0,j+1]); s.quad(R[-1,j],R[-1,j+1],B[-1,j+1],B[-1,j])
    def shard(s,p,d,l,r,flat=.35,n=5):
        p=np.array(p,float); d=np.array(d,float); d/=np.linalg.norm(d); a=np.cross(d,[0,0,1.]); a/=np.linalg.norm(a)+1e-9; b=np.cross(d,a)*flat; w=[p+d*l*.35+(a*math.cos(q*2*math.pi/n)+b*math.sin(q*2*math.pi/n))*r for q in range(n)]
        for i in range(n): j=(i+1)%n; s.tri(w[i],p+d*l,w[j]); s.tri(w[j],p,w[i])
def neck(a,r=1.,h=0.): return np.array([math.sin(a)*.135*r,.225+h+.02*math.cos(a),-math.cos(a)*.115*r-.012])      # round the neck, a = 0 behind you
def fur():
    s=X(); r_=np.random.default_rng(5); B=r_.uniform(.8,1.25,(34,8))
    def ring(i,j): a=i/34*2*math.pi; q=j/8*2*math.pi; k=.040*B[i%34,j]*(1+.25*math.cos(a)); c=neck(a,1.30,-.010); o=np.array([math.sin(a),0,-math.cos(a)]); return c+o*math.cos(q)*k+np.array([0,1,0])*math.sin(q)*k*.95
    s.tube(ring,34,8,True); return s
def collar(high,open_=.62,flare=.35):
    s=X(); A=np.linspace(-math.pi*open_,math.pi*open_,23); rows=[]
    for k in np.linspace(0,1,5): rows.append([neck(a,1.06+flare*k*k,-.005+high*k*(.72+.28*math.cos(a*1.0))+(.10*high/.2*k*k*sm(.40,.6,abs(a)/math.pi) if high>.12 else 0)) for a in A])
    s.plate(rows,.008); return s
def shoulders():
    s=X()
    for sd in(-1,1):
        for q in range(3):                                   # three steel shells, each one a little lower and further out
            c=np.array([sd*(.150+.050*q),.185-.052*q,-.035]); k=np.array([.074-.004*q,.044,.112-.010*q]); t_=sd*(.35+.28*q)
            def ring(i,j,c=c,k=k,t_=t_):
                a=(i/9-.5)*math.pi; b=j/12*2*math.pi; p=np.array([math.cos(a)*math.cos(b),math.sin(a),math.cos(a)*math.sin(b)])*k; return c+np.array([p[0]*math.cos(t_)+p[1]*math.sin(t_),-p[0]*math.sin(t_)+p[1]*math.cos(t_),p[2]])
            s.tube(ring,10,12,False)
        s.shard((sd*.17,.215,-.035),(sd*.45,1,0),.085,.022,1)
    return s
def hood():
    s=X(); rows=[]
    for u in np.linspace(0,1,8):
        L=[]
        for w in np.linspace(-1,1,13): a=w*math.pi*.60; r=1.10+.75*math.sin(u*math.pi*.9)*max(0,math.cos(a*.75)); L.append(neck(a,r,.045-.16*u*max(.15,math.cos(a*.8))+.055*math.sin(u*math.pi)))
        rows.append(L)
    s.plate(rows,.008); return s
def wings():
    s=X()
    for sd in(-1,1):
        for q in range(9):
            t=q/8; s.shard((sd*(.055+.02*t),.15-.10*t,-.165),(sd*(1.15-.55*t),1.05-1.75*t,-.42),.62-.26*t,.036,.25,5)
        for q in range(6): t=q/5; s.shard((sd*(.05+.02*t),.15-.07*t,-.178),(sd*(1.0-.4*t),1.0-1.5*t,-.5),.34-.10*t,.030,.3,5)
    return s
def spikes():
    s=X()
    for a in np.linspace(-1.9,1.9,9): c=neck(a,1.25,-.02); s.shard(c,(math.sin(a),.75,-math.cos(a)),.12-.012*abs(a),.022,1)
    return s
S=[]                                                         # id, name, coins, text, where the corners are, what does not move
def add(i,nm,c,tx,p,e=None): S.append((i,nm,c,tx,p,e))
ox,oz=out_(.10); add('long','Long cloak',800,'Down to your boots.',put(ox,-.30*low**1.15,oz-.03*low))
add('short','Short cape',400,'Ends over your belt. Light and quick.',put(0,np.where(y<.17,(.17-y)*.46,0),0))
h=sm(-.03,.13,x); add('half','Half cape',800,'Over one shoulder only, longer on the other side.',put(0,np.where(y<.17,(.17-y)*.80*h,0)-.17*low*(1-h),0))
tl=np.clip(abs(x)/.16,0,1)**1.4; add('tails','Two tails',900,'Split at the back, with two long points.',put(x*.18*low,-low**1.3*back*(.36*tl-.02),0))
ox,oz=out_(.24); add('royal','Royal robe',2500,'Long and wide, with a thick collar of fur.',put(ox,-.36*low**1.1,oz-.10*low**2),fur())
pt=.5+.5*np.cos(ang*9); add('vampire','Count',1800,'A high collar, and a hem like the wings of a bat.',put(x*.12*low,-low**1.4*(.20+.16*pt),-.02*low),collar(.20))
ox,oz=out_(.05); add('knight','Knight',2000,'Steel plates on both shoulders.',put(ox,-.12*low,oz),shoulders())
ox,oz=out_(.06); add('hood','Traveller',1200,'With a wide hood that lies on your back.',put(ox,-.20*low,oz),hood())
tn=np.sin(ang*13+.6)*.5+np.sin(ang*29)*.5; add('torn','Torn cloak',700,'It has seen a lot of titans.',put(0,-low**2*(.10+.13*tn),0))
add('wings','Wings',3000,'Two wings of feathers over a short cape.',put(0,np.where(y<.17,(.17-y)*.25,0),0),wings())
add('spikes','Warlord',1500,'Spikes all around your neck, and a long ragged hem.',put(x*.08*low,-low**1.3*(.24+.07*np.sin(ang*17)),-.02*low),spikes())
def normals(v,t,soft):
    n=np.cross(v[t[:,1]]-v[t[:,0]],v[t[:,2]]-v[t[:,0]]); o=np.zeros_like(v); key=np.round(v,4); at={}
    for i,q in enumerate(t):
        for c in q: at.setdefault(tuple(key[c]),[]).append(i)
    L=np.linalg.norm(n,axis=1)+1e-12; u=n/L[:,None]
    for i,q in enumerate(t):
        for c in q: o[c]+=sum((n[j] for j in at[tuple(key[c])] if u[j]@u[i]>soft),np.zeros(3))
    return o/(np.linalg.norm(o,axis=1,keepdims=True)+1e-12)
def solid(e):
    v=np.array([p for t in e.t for p in t],float).reshape(-1,3,3); a=np.linalg.norm(np.cross(v[:,1]-v[:,0],v[:,2]-v[:,0]),axis=1); v=v[a>1e-9]
    import blades_side; v=blades_side.outward(v); f=v.reshape(-1,3); t=np.arange(len(f)).reshape(-1,3); n=normals(f,t,.55); u=np.c_[.5+.06*np.sin(np.arctan2(f[:,0],-f[:,2])),.965+.02*np.clip((f[:,1]-.2)/.4,-1,1)]
    K={}; I=[]; O=[]
    for p,q,w in zip(f,n,u):
        k=(*np.round(p,4),*np.round(q,1))
        if k not in K: K[k]=len(O); O.append((*p,*q,*w))
        I.append(K[k])
    O=np.array(O); return O[:,:3],O[:,3:6],O[:,6:],np.array(I)
if __name__=='__main__':
    R=[]
    i16=lambda a,k:np.round(np.clip(a/k,-1,1)*32767).astype('<i2').tobytes(); i8=lambda a:np.round(a*127).astype('i1').tobytes(); u16=lambda a:np.round(np.clip(a,0,1)*65535).astype('<u2').tobytes()
    assert len({(tuple(np.round(p,5)),i) for i,p in enumerate(V)})==171; weld=np.unique(np.round(V,5),axis=0,return_inverse=True)[1].reshape(-1)
    with open(sys.argv[2],'wb') as o:
        o.write(struct.pack('<iii',len(S),len(V),T.size)+u16(U)+T.astype('<u2').tobytes())
        for i,nm,c,tx,p,e in S:
            for w in range(weld.max()+1): q=p[weld==w]; assert abs(q-q[0]).max()<1e-9      # corners that were one stay one, or the cloth would come apart
            assert len({tuple(q) for q in np.round(p/1.25*32767).astype(int).tolist()})==weld.max()+1,nm      # and no two others end up in one place: the cloth counts them
            n=normals(p,T,-1); E=solid(e) if e else (np.zeros((0,3)),np.zeros((0,3)),np.zeros((0,2)),np.zeros(0,int)); assert abs(p).max()<1.2
            o.write(i16(p,1.25)+i8(n)+struct.pack('<ii',len(E[0]),len(E[3]))+i16(E[0],1.25)+i8(E[1])+u16(E[2])+E[3].astype('<u2').tobytes()); R.append((p,n,E)); print(i,nm,c,'lowest',p[:,1].min().round(2),'extra',len(E[0]),len(E[3])//3)
    open(sys.argv[2].rsplit('.',1)[0]+'.inc','w').write('// Made by tools/cloaks.py\n'+''.join('    { "%s", "%s", %d, "%s" },\n'%s_[:4] for s_ in S))
    open(sys.argv[2].rsplit('.',1)[0]+'.txt','w').write('# The shapes of the cloaks, made by tools/cloaks.py: id|name|coins|what it is. Only add at the end.\n'+''.join('%s|%s|%d|%s\n'%s_[:4] for s_ in S))
    if len(sys.argv)>4:
        from PIL import Image,ImageDraw
        W=330; pic=['royal','thunder','shadow','abb','royal','rose','gold','forest','lava','angel','skull']; im=Image.new('RGB',(W*8,W*((len(S)+3)//4)))
        def ren(M,tex,az):
            c,s=np.cos(az),np.sin(az); Ro=np.array([[c,0,s],[0,1,0],[-s,0,c]]); a=np.ones((W,W,3))*.35; zb=np.full((W,W),1e9); H=tex.shape[0]
            for p,n,u,t in M:
                p=(p-[0,-.02,-.05])@Ro.T; n=n@Ro.T; k=W*.80
                for q in t.reshape(-1,3):
                    P=np.c_[W/2+p[q,0]*k,W/2-p[q,1]*k]; zz=p[q,2]; lo=np.maximum(np.floor(P.min(0)).astype(int),0); hi=np.minimum(np.ceil(P.max(0)).astype(int)+1,W)
                    if (hi<=lo).any(): continue
                    gy,gx=np.mgrid[lo[1]:hi[1],lo[0]:hi[0]]+.5; (ax,ay),(bx,by),(cx,cy)=P; D=(by-cy)*(ax-cx)+(cx-bx)*(ay-cy)
                    if abs(D)<1e-9: continue
                    w0=((by-cy)*(gx-cx)+(cx-bx)*(gy-cy))/D; w1=((cy-ay)*(gx-cx)+(ax-cx)*(gy-cy))/D; w2=1-w0-w1; m=(w0>=0)&(w1>=0)&(w2>=0); yy,xx=np.nonzero(m); B=np.stack([w0[m],w1[m],w2[m]],1); yy+=lo[1]; xx+=lo[0]; z_=B@zz; g=z_<zb[yy,xx]; yy,xx,B,z_=yy[g],xx[g],B[g],z_[g]; zb[yy,xx]=z_; uu=B@u[q]; nn=B@n[q]
                    a[yy,xx]=tex[np.clip(((1-uu[:,1])*H).astype(int),0,H-1),np.clip((uu[:,0]*H).astype(int),0,H-1)]*(.45+.55*np.abs(nn[:,2]*.8+nn[:,1]*.45))[:,None]
            return Image.fromarray(np.uint8(np.clip(a,0,1)*255))
        for k,(s_,r_) in enumerate(zip(S,R)):
            tex=np.asarray(Image.open(sys.argv[3]+'/c_'+pic[k]+'.jpg').convert('RGB'))/255.; M=[(r_[0],r_[1],U,T)]+([r_[2]] if len(r_[2][0]) else [])
            im.paste(ren(M,tex,0),((k%4)*2*W,k//4*W)); im.paste(ren(M,tex,2.5),((k%4)*2*W+W,k//4*W)); ImageDraw.Draw(im).text(((k%4)*2*W+6,k//4*W+5),s_[1],fill='white')
        im.save(sys.argv[4])
