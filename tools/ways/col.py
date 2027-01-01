import struct,numpy as np,glob,sys
def load(f):
    b=open(f,'rb').read(); i=0; out=[]
    def s():
        nonlocal i
        n=0;k=0
        while True:
            c=b[i]; i+=1; n|=(c&127)<<k; k+=7
            if c<128: break
        r=b[i:i+n].decode(); i+=n; return r
    while True:
        p=s()
        if p=='END' and i>=len(b)-1: return out
        tag=s(); layer,rb,kind,nv,nt=struct.unpack_from('<i?iii',b,i); i+=17
        V=np.frombuffer(b,np.float32,nv*3,i).reshape(-1,3).astype(float); i+=nv*12; T=np.frombuffer(b,np.int32,nt,i).reshape(-1,3); i+=nt*4
        out.append(dict(path=p,tag=tag,layer=layer,rb=rb,kind=kind,V=V,T=T))
def name(n): return '/root/nav/col/%s.bin'%n
def capsule(V,n=12):
    a,b,r=V[0],V[1],V[2][0]; d=b-a; l=np.linalg.norm(d); ax=d/l if l>1e-6 else np.array([0,1.,0]); u=np.cross(ax,[1,0,0] if abs(ax[0])<.9 else [0,1,0]); u/=np.linalg.norm(u); w=np.cross(ax,u); R=[]
    for c,sg in ((a,-1),(b,1)):
        for t in ((-90,-60,-30,0) if sg<0 else (0,30,60,90)):
            t=np.radians(t)
            for k in range(n): p=2*np.pi*k/n; R.append(c+r*(np.cos(t)*(np.cos(p)*u+np.sin(p)*w)+np.sin(t)*ax))
    T=[]
    for q in range(7):
        for k in range(n): A=q*n+k;B=q*n+(k+1)%n; T+=[[A,B,A+n],[B,B+n,A+n]]
    return np.array(R),np.array(T)
def tris(o):
    if o['kind'] in(0,1): return o['V'],o['T']
    if o['kind']==2: return capsule(o['V'])
    return np.zeros((0,3)),np.zeros((0,3),int)
if __name__=='__main__':
    import collections
    for n in sys.argv[1:]:
        L=load(name(n)); C=collections.Counter(); H={}
        for o in L:
            V,T=tris(o); k='/'.join(x.rstrip('0123456789 ()') for x in o['path'].split('/')[-2:]),o['layer'],o['tag'],o['rb'],o['kind']; C[k]+=1
            if len(V): h=H.setdefault(k,[V.min(0),V.max(0)]); h[0]=np.minimum(h[0],V.min(0)); h[1]=np.maximum(h[1],V.max(0))
        print('==',n,len(L)); 
        for k,v in C.most_common(70): print(v,k,[x.round(1).tolist() for x in H.get(k,[])])
