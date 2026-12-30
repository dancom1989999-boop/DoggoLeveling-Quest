# The new Shiganshina for the headset: every building twice. From close by all of it, from further away only what can be seen from there, made simpler. Corners that are the same are kept once.
#   gcc -O3 -shared -fPIC -o unseen_far.so unseen_far.c -lm;  python3 lodpack.py <townmap.pak of townmap.py> <out pak> <unseen_far.so> [<sheet picture> <picture to look at>]
import struct,zlib,ctypes,sys,numpy as np,meshoptimizer as mo,meshoptimizer._loader
b=open(sys.argv[1],'rb').read(); raw=zlib.decompress(b[4:],-15); L=ctypes.CDLL(sys.argv[3]); P_=lambda a:a.ctypes.data_as(ctypes.c_void_p)
g,nf,npc,nu=struct.unpack_from('<4i',raw); head=raw[16:16+g*8]; p=16+g*8
F=[struct.unpack_from('<4f2i',raw,p+i*24) for i in range(nf)]; p+=nf*24; PCS=[list(struct.unpack_from('<4f3i',raw,p+i*28)) for i in range(npc)]; p+=npc*28; PU=[struct.unpack_from('<i5f',raw,p+i*24) for i in range(nu)]; p+=nu*24
LEVELS=[(.05,10,.06,32),(.16,8,.20,115)]                  # how wide a dot is (m), how many dots a triangle has to cover, how far a corner may move (m), and from how far away it is good enough (m)
PC='pc' in sys.argv; sys.argv=[a for a in sys.argv if a!='pc']
if PC: LEVELS=[(.05,8,.05,70),(.10,8,.12,230)]                # a computer can do more: the full one twice as far
def seen(v,dot):
    v=np.ascontiguousarray(v,np.float32); s=np.zeros(len(v)//3,np.int32); L.seen_from(P_(v),len(v)//3,ctypes.c_float(dot),1,P_(s)); return s
def simpler(V,off,prune=1):                                       # V: x y z u v l for three corners of every triangle
    k=np.round(V[:,:5]*[2000,2000,2000,8000,8000]).astype(np.int64); _,first,inv=np.unique(k,axis=0,return_index=True,return_inverse=True); W=V[first].astype(np.float32); I=inv.reshape(-1).astype(np.uint32)
    I=I.reshape(-1,3); I=I[(I[:,0]!=I[:,1])&(I[:,1]!=I[:,2])&(I[:,0]!=I[:,2])].reshape(-1); D=np.zeros_like(I); at=np.c_[W[:,3:5]*8,W[:,5:]/255*.15].astype(np.float32)
    w_=np.ones(3,np.float32); W3=W[:,:3].copy(); z=ctypes.c_size_t; f_=ctypes.CDLL(mo._loader.lib._name).meshopt_simplifyWithAttributes; f_.argtypes=None; f_.restype=z
    n=f_(P_(D),P_(I),z(len(I)),P_(W3),z(len(W)),z(12),P_(at),z(12),P_(w_),z(3),None,z(0),ctypes.c_float(off),ctypes.c_uint(mo.SIMPLIFY_ERROR_ABSOLUTE|(mo.SIMPLIFY_PRUNE if prune else 0)),None)
    return W[D[:n]].astype(float)
def tree(V):                                              # from very far: one round crown and a stick
    from scipy.spatial import ConvexHull
    t=V.reshape(-1,3,6); m=(V[:,[0,2]].min(0)+V[:,[0,2]].max(0))/2; low=V[V[:,1]<V[:,1].min()+.3]; c=low[:,[0,2]].mean(0); r=np.hypot(t[:,:,0]-c[0],t[:,:,2]-c[1]).max(1); stick=r<.75; C=t[~stick].reshape(-1,6)
    keep=[int(C[:,1].argmax())]                            # corners as far from each other as can be
    while len(keep)<11: keep.append(int(np.min([np.linalg.norm(C[:,:3]-C[k,:3],axis=1) for k in keep],axis=0).argmax()))
    K=C[keep]; h=ConvexHull(K[:,:3]); o=[]
    for f,e in zip(h.simplices,h.equations): q=K[f]; o.append(q if np.dot(np.cross(q[1,:3]-q[0,:3],q[2,:3]-q[0,:3]),e[:3])>0 else q[[0,2,1]])
    n=np.cross(t[~stick][:,1,:3]-t[~stick][:,0,:3],t[~stick][:,2,:3]-t[~stick][:,0,:3]); w=((t[~stick][:,:,:3].mean(1)-C[:,:3].mean(0))*n).sum(1)
    if (w>0).mean()<.5: o=[q[[0,2,1]] for q in o]          # the same way round as the others
    s=t[stick]; b,p=V[:,1].min(),C[:,1].min()+1.5; u=s.reshape(-1,6)[:,3:5]; l=s.reshape(-1,6)[:,5].mean(); ur=[u.min(0),u.max(0)]; st=[]
    for k in range(3):
        a0,a1=k*2.0944,(k+1)*2.0944; P=lambda a,y,uu,vv:[c[0]+.24*np.cos(a),y,c[1]+.24*np.sin(a),ur[uu][0],ur[vv][1],l]; q=[P(a0,b,0,0),P(a1,b,1,0),P(a1,p,1,1),P(a0,p,0,1)]; st+=[[q[0],q[2],q[1]],[q[0],q[3],q[2]]]
    st=np.array(st); ns=np.cross(s[:,1,:3]-s[:,0,:3],s[:,2,:3]-s[:,0,:3]); ws=((s[:,:,:3].mean(1)-[c[0],0,c[1]])*ns*[1,0,1]).sum(1); nt=np.cross(st[:,1,:3]-st[:,0,:3],st[:,2,:3]-st[:,0,:3]); wt=((st[:,:,:3].mean(1)-[c[0],0,c[1]])*nt*[1,0,1]).sum(1)
    if (np.median(ws)>0)!=(np.median(wt)>0): st=st[:,[0,2,1]]
    return np.concatenate([np.array(o).reshape(-1,6),st.reshape(-1,6)])
forms=[]
for i,f in enumerate(F):
    vn,sn=f[4:]; q=np.frombuffer(raw,'u1',vn*11,p).astype(int); a=(q[:vn*5]|q[vn*5:vn*10]<<8).astype(np.int16).reshape(5,vn).T.astype(float); V=np.c_[a[:,:3]/f[3]+f[:3],a[:,3:]/32767,q[vn*10:]]; S=raw[p+vn*11:p+vn*11+sn*6]; p+=vn*11+sn*6
    lv=[V]                                               # from close by, from further away, from very far
    if sum(f[4] for f in F)<250000: lv+=[V]*len(LEVELS)      # the old map is light as it is
    elif vn>=360:
        for dot,least,off,_ in LEVELS:
            low=simpler(V[np.repeat(seen(V[:,:3],dot)>=least,3)],off); lv.append(low if 0<len(low)<len(lv[-1])*.8 else lv[-1])
    elif vn==270 and np.ptp(V[:,1])>8: lv+=[V,tree(V)]
    else: lv+=[V]*len(LEVELS)
    forms.append((f,V,lv,S,sn))
tail=raw[p:]
def back(ix):                                             # how far each number is behind the newest one: small numbers, that pack well
    new=np.maximum.accumulate(np.r_[-1,ix])[:-1]+1; d=(new-ix).astype(int); assert d.min()>=0; return np.r_[d&255,d>>8].astype('u1').tobytes()
def pack(f,V):                                           # corners once, and which three make a triangle. Triangles with another direction never share: every side stays flat
    t=V.reshape(-1,3,6); n=np.cross(t[:,1,:3]-t[:,0,:3],t[:,2,:3]-t[:,0,:3]); l=np.linalg.norm(n,axis=1); t=t[l>1e-7]; n=(n/np.maximum(l,1e-9)[:,None])[l>1e-7]
    k=np.c_[np.round((t[:,:,:3].reshape(-1,3)-f[:3])*f[3]),np.round(t[:,:,3:5].reshape(-1,2)*32767),np.round(t[:,:,5:].reshape(-1,1)),np.repeat(np.round(n*6),3,axis=0)].astype(np.int64)
    _,first,inv=np.unique(k,axis=0,return_index=True,return_inverse=True); o=np.argsort(np.argsort(first)); inv=o[inv.reshape(-1)]; K=k[np.sort(first)]; assert len(K)<65000 and abs(K[:,:5]).max()<=32767
    h=(K[:,:5].T.reshape(-1).astype(np.int16)).astype(int)&65535
    # every triangle turned round so that its first corner is one of its own: it says which way the side looks
    return np.r_[h&255,h>>8,K[:,5]].astype('u1').tobytes(),back(inv),len(K),len(inv)
INSIDE={75:60,48:48,120:80} if PC else {75:32,48:32,120:32}                               # rooms and what stands in them: only when you are close
NF=[]; data=[]
def form(f,V,S,sn): d,ix,vn,tn=pack(f,V); NF.append(struct.pack('<4f3i',*f[:4],vn,tn,sn)); data.append(d+ix+S); return len(NF)-1,tn//3
ids=[]; much={}
for q in PCS:
    for k in range(q[5],q[5]+q[6]): much[PU[k][0]]=max(much.get(PU[k][0],0),1 if q[3] in INSIDE else 1 if q[3]<=LEVELS[-1][3] else 2)      # its simplest one that is used
for i,(f,V,lv,S,sn) in enumerate(forms):                   # what you stand on belongs to the simplest one: that one is always there
    lv=lv[:much.get(i,0)+1]; a=[None]*len(lv)
    for k in range(len(lv)-1,-1,-1): a[k]=a[k+1] if k<len(lv)-1 and lv[k] is lv[k+1] else form(f,lv[k],S if k==len(lv)-1 else b'',sn if k==len(lv)-1 else 0)
    ids.append(a)
NP=[]; NU=[]; near=[]
for q in PCS:
    u=[PU[k] for k in range(q[5],q[5]+q[6])]; under=0; far=INSIDE.get(int(q[3]),q[3]); last=None
    most=max(len(ids[x[0]]) for x in u)-1
    for k in range(most,-1,-1):                            # the simplest first, the better ones go over it
        n=[ids[x[0]][min(k,len(ids[x[0]])-1)] for x in u]; to=far if last is None else (12 if PC else 1) if q[3] in INSIDE else LEVELS[k][3]
        if last is not None and (n==last or to>=far): continue
        NP.append((*q[:3],to,under,len(NU),len(u))); NU+=[(a[0],*x[1:]) for a,x in zip(n,u)]; near.append(sum(a[1] for a in n)); under=len(NP); last=n
o=struct.pack('<4i',g,len(NF),len(NP),len(NU))+head+b''.join(NF)+b''.join(struct.pack('<4f3i',*q) for q in NP)+b''.join(struct.pack('<i5f',*u) for u in NU)+b''.join(data)+tail
z=zlib.compressobj(9,zlib.DEFLATED,-15); z=z.compress(o)+z.flush(); open(sys.argv[2],'wb').write(struct.pack('<i',len(o))+z)
print('forms',nf,'->',len(NF),'pieces',npc,'->',len(NP),'raw',len(raw),'->',len(o),'packed',len(b),'->',len(z)+4)
print('; '.join('%d %s'%(i,'>'.join(str(a[1]) for a in x)) for i,x in enumerate(ids) if x[0][1]>600))
if len(sys.argv)>5:
    from PIL import Image
    tex=np.asarray(Image.open(sys.argv[4]).convert('RGB')).copy(); tw=tex.shape[0]; W=420; show=[4,37,39,74,75,77,36,42,13,12,5,48]; im=np.zeros((W*4,W*6,3),np.uint8)
    for j,i in enumerate(show):
        f,V,low,_,_=forms[i]; m=np.float32((V[:,:3].min(0)+V[:,:3].max(0))/2); s=W*.9/np.linalg.norm(np.ptp(V[:,:3],axis=0))
        for h,A in enumerate((V,low[2])):
            o_=np.full((W,W,3),(150,170,190),np.uint8); A=np.ascontiguousarray(A,np.float32); L.draw_it(P_(A),len(A)//3,P_(tex),tw,ctypes.c_float(.8),ctypes.c_float(.35),P_(m),ctypes.c_float(s),P_(o_),W); r,c=(j//3),(j%3)*2+h; im[r*W:(r+1)*W,c*W:(c+1)*W]=o_
    Image.fromarray(im).save(sys.argv[5])
