# Looks at the finished deep.pak as the game does: no holes, everything joined, no tunnel through another, every station free.   python3 deeptest.py <cave.pkl> <folder of Columns> <work folder> <work folder of caves.py> <deep.pak>
import os,sys,ast; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
PAK=sys.argv[5]; BASE=sys.argv[4]; sys.argv=sys.argv[:4]
import caves; from caves import *
import struct,zlib
from scipy import ndimage as nd
src=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'cavetest.py')).read()
exec(compile(ast.Module([n for n in ast.parse(src).body if isinstance(n,ast.FunctionDef)],[]),'cavetest.py','exec'))
d=open(PAK,'rb').read(); r=zlib.decompress(d[4:],-15); H='<4s7i4f4i4f4i'; h=struct.unpack_from(H,r); n=h[1]; at=struct.calcsize(H); P=[struct.unpack_from('<4B5f2i',r,at+32*i) for i in range(n)]; at+=32*n; FILL=np.frombuffer(r,'<f4',h[4]*4,at).reshape(-1,4); at+=h[4]*16+h[5]*28+h[7]*28+n*24+h[2]*h[3]*4+h[12]*h[13]*h[14]*2+(h[20]*h[21]*h[22]+7)//8; T=[];K=[]
for w,m,hard,ax,x,y,z,fine,size,vn,tn in P:
    a=np.frombuffer(r,np.uint8,vn*6,at).astype(int).reshape(2,3,vn); v=np.cumsum((a[0]|a[1]<<8).astype(np.uint16).astype(np.int16),1).astype(np.int16).T/fine+V(x,y,z); k=at+vn*(10 if ax else 13); b=np.frombuffer(r,np.uint8,tn*6,k).astype(int).reshape(2,-1); b=b[0]|b[1]<<8; new=np.cumsum(b==0)-(b==0); ids=new-b; assert ids.min()>=0 and ids.max()<vn; at=k+tn*6
    if hard and m!=2: T.append(v[ids.reshape(-1,3)]); K+=[m]*tn
assert at==len(r); T=np.concatenate(T); K=np.array(K); far_=np.full((2,3,3),1e6); far_[1]+=1; T=np.concatenate([T,far_]); log('hard sides',len(T)-2)
C=8.; O=V(-640,-500,-384); D=np.array([160,98,170])
def index(T): st=np.zeros(D.prod()+1,np.int64); fill(T,C,O,D,st,st,False); st=np.cumsum(st); ids=np.zeros(st[-1],np.int64); q=st.copy(); fill(T,C,O,D,q,ids,True); return st,ids
st,ids=index(T); CAST=lambda P,R,most=1400.: cast(P,R,T,C,O,D,st,ids,most)
rg=np.random.default_rng(1); F=np.load(OUT+'/FREE.npy'); LO2=LO-V(0,(F.shape[1]-N[1])*STEP,0); ii=np.argwhere(F<-2.); p=LO2+ii[rg.choice(len(ii),450000)]*STEP+rg.uniform(-.8,.8,(450000,3)); k=inside(p); k[p[:,1]<-3]=-99
p=p[((p[:,1]>.6)|(k<-1.5))&((k>9)|(k<-1.5))&~((abs(p[:,0])<50)&(p[:,2]>190)&(p[:,2]<370)&(p[:,1]<60)&(p[:,1]>-8))&~((p[:,2]>835)&(p[:,1]>-8))&~((abs(p[:,0])<48)&(p[:,2]<-255)&(k>-40)&(p[:,1]<30)&(p[:,1]>-8))]
w=rg.normal(size=p.shape); w/=np.linalg.norm(w,axis=1)[:,None]; far,side=CAST(p,w); deep=p[:,1]<-3; bad=side==0; log('lines',len(p),'(below the old caves',deep.sum(),') that end nowhere:',bad.sum(),', below:',(bad&deep).sum())
hall_=inside(p)>0
for a,b in zip(p[bad&~hall_],w[bad&~hall_]):               # a slit between two pieces, a hole, or did it only begin in the wall? the same line again, a little beside
    q=a+rg.normal(size=(400,3))*.03; f_,s_=CAST(q,np.tile(b,(400,1))); log('   line from',a.round(1),': of 400 lines 3 cm beside it',int((s_==0).sum()),'escape')
log('   of them in the two halls of the game',(bad&hall_).sum(),', in the old caves round them',(bad&~hall_&~deep).sum())
for a,b in list(zip(p[bad&~hall_],w[bad&~hall_]))[:8]: print('   from',a.round(1),'to',b.round(2))
W=pickle.load(open(OUT+'/ways.pkl','rb')); CP=pickle.load(open(OUT+'/caves.pkl','rb')); WAY=W['way']
lab,_=nd.label(F<-3.); cell=lambda q: tuple(((np.asarray(q)-LO2)/STEP).round().astype(int)); main=lab[cell((0,60,0))]; sm=np.bincount(lab.ravel()); print('   air for somebody who needs 9 m: %d m3, of it joined %.2f%%'%(sm[1:].sum()*STEP**3,100*sm[main]/sm[1:].sum()))
worst=99; least=99; steepest=0
for t in WAY:
    q=t['p']
    if not t['fl']: continue
    f,_=CAST(q+V(0,4,0),np.tile(V(0,-1,0),(len(q),1))); u,_=CAST(q+V(0,4,0),np.tile(V(0,1,0),(len(q),1))); least=min(least,(f+u)[3:-3].min())
log('least height in the middle of any way %.1f m'%least)
bad=[]                                                     # two ways that are not joined, and how much rock is between them
trees=[cKDTree(t['p']) for t in WAY]
for i in range(len(WAY)):
    for j in range(i):
        d_,k=trees[j].query(WAY[i]['p']); m=np.ones(len(d_),bool)
        for a in WAY[i]['ends']:
            if min(np.linalg.norm(a-b) for b in WAY[j]['p'])<WAY[j]['r']+12: m&=np.linalg.norm(WAY[i]['p']-a,axis=1)>70
        for a in WAY[j]['ends']:
            if min(np.linalg.norm(a-b) for b in WAY[i]['p'])<WAY[i]['r']+12: m&=np.linalg.norm(WAY[i]['p']-a,axis=1)>70
        if m.any():
            g=d_[m]-WAY[i]['r']-WAY[j]['r']; e=int(np.argmin(g)); 
            if g[e]<6: a=WAY[i]['p'][m][e]; b=WAY[j]['p'][k[m][e]]; s=a+(b-a)*np.linspace(0,1,40)[:,None]; rock=nd.map_coordinates(F,((s-LO2)/STEP).T,order=1).max(); bad.append((round(float(g[e]),1),WAY[i]['kind'],WAY[j]['kind'],a.round().tolist(),'open' if rock<0 else 'rock'))
log('ways that come near each other away from where they meet:',len(bad),'of them open',sum(b[4]=='open' for b in bad)); [print('   ',b) for b in bad[:8]]
ok=0; NR=T[:-2][K!=5]; NR=np.concatenate([NR,far_]); s2,i2=index(NR); CR=lambda P,R,m=200.: cast(P,R,NR,C,O,D,s2,i2,m)
for i,(x,y,z,a) in enumerate(FILL):
    l=V(math.sin(math.radians(a)),0,math.cos(math.radians(a))); s=V(l[2],0,-l[0]); c=V(x,y,z)+l*1.3; dn=V(0,-1,0); up=V(0,1,0); q=np.array([c+s*u+l*v+V(0,1.2,0) for u in(-3.,0,3.) for v in(-2.2,0,2.2)]); f,_=CR(q,np.tile(dn,(9,1))); g,_=CR(q,np.tile(up,(9,1))); fr,_=CAST(c+l*3.2+V(0,2.2,0)+np.zeros((1,3)),l[None]); own,_=CAST((c+l*1.+V(0,1.,0))[None],dn[None]); head,_=CAST((c+l*1.+V(0,.6,0))[None],up[None]); back,_=CR((c+V(0,2,0))[None],-l[None])
    good=f.max()<4.2 and f.min()>1.08 and g.min()>2.6 and fr[0]>9 and abs(own[0]-.9)<.25 and head[0]>2.3; ok+=good
    if not good: print('    station',i,'at',V(x,y,z).round(),'rock under it %.1f..%.1f over it %.1f free in front %.1f stands %.2f head %.1f'%(f.min()-1.2,f.max()-1.2,g.min(),fr[0],own[0],head[0]))
log('stations that stand on rock with head room and a free way in:',ok,'of',len(FILL))
hs=[np.linalg.norm(FILL[:,:3]-V(h_[1],h_[3],h_[2]),axis=1).min()<max(h_[4],h_[5])*1.25 for h_ in W['halls']]; A=np.concatenate([t['p'] for t in WAY]+WAYS); dd=cKDTree(FILL[:,:3]).query(A)[0]; log('new halls with a station',sum(hs),'of',len(hs),'| from a place on any way to the next station as the crow flies: middle %.0f m, most %.0f m'%(np.median(dd),dd.max()))
