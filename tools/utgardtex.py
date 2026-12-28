# The pictures of the better Utgard map, all made with maths: 16 building materials, the moor, and our own stone and wood painted for the shapes of the game's castle.
#   python3 utgardtex.py <out folder> atlas|ground|<one of PARTS>|all  [the castle's shapes.pkl]     writes big .png files; utgardpack.py makes the real ones
# The shapes (corners, normals, picture places) are only read to know where a dot of the picture is in the world; no picture of the game is used.
import numpy as np, sys, os, math, cv2, pickle, struct, subprocess
HERE=os.path.dirname(os.path.abspath(__file__)); OUT=sys.argv[1]; WHAT=sys.argv[2:3] or ['all']; SHAPES=sys.argv[3] if len(sys.argv)>3 else ''
SIZE={'tower1':4096,'tower2':4096,'ruinsbottom':4096,'ruinstop':4096,'barn':4096,'bridge':2048,'stairs':2048,'staircase':4096}
PARTS={'tower1':['Tower1'],'tower2':['Tower2','Tower2_Floors'],'ruinsbottom':['CastleRuinsBottom'],'ruinstop':['CastleRuinsTop'],'barn':['Barn'],'bridge':['Bridge'],'stairs':['Stairs'],'staircase':['Staricase']}
BLOCK,FLAGS,PLANK,BEAM,SLAB,ROOF=range(6)
AXIS={'Tower1':(37.55,176.1),'Tower2':(37.85,213.35)}
LAMPS=[(38.4,30.7,169.0),(42.3,50.0,180.5),(42.8,12.6,169.4)]; GLOW=(2.3,1.35,.68)

def patches(name,m):                                            # pieces of surface that look the same way: one pattern runs over each
    v=m['v'][m['t']].astype(float); n=np.cross(v[:,1]-v[:,0],v[:,2]-v[:,0]); a=np.linalg.norm(n,axis=1)/2; n/=np.maximum(2*a,1e-9)[:,None]
    key={}; ids=np.zeros(v.shape[:2],int)
    for i,t in enumerate(np.round(v/.004).astype(int)):
        for k in range(3): ids[i,k]=key.setdefault(tuple(t[k]),len(key))
    E={}
    for i in range(len(v)):
        for k in range(3): p,q=ids[i,k],ids[i,(k+1)%3]; E.setdefault((min(p,q),max(p,q)),[]).append((i,k))
    nb=[[] for _ in v]
    for l in E.values():
        for i,_ in l:
            for j,_ in l:
                if i!=j: nb[i].append(j)
    cyl=np.zeros(len(v),int); ax=AXIS.get(name)
    if ax:
        c=v.mean(1); r=np.column_stack([c[:,0]-ax[0],c[:,2]-ax[1]]); R=np.linalg.norm(r,axis=1); rad=(r[:,0]*n[:,0]+r[:,1]*n[:,2])/np.maximum(R,1e-6); cyl=np.where((abs(rad)>.86)&(abs(n[:,1])<.5),np.where(rad>0,1,-1),0)
    pid=-np.ones(len(v),int); k=0
    for s in np.argsort(-a):
        if pid[s]>=0 or a[s]<1e-7: continue
        pid[s]=k; st=[s]
        while st:
            i=st.pop()
            for j in nb[i]:
                if pid[j]<0 and cyl[j]==cyl[s] and (cyl[s] or n[j]@n[s]>.94): pid[j]=k; st.append(j)
        k+=1
    pid[pid<0]=k                                                # slivers without a size
    if ax:                                                      # all of a tower's outside is one piece, and all of its inside
        for w in(1,-1):
            q=np.where(cyl==w)[0]
            if len(q): pid[q]=k+2+w
    return v,n,a,ids,E,cyl,pid

def prepare(name,m,first,base):
    v,n,a,ids,E,cyl,pid=patches(name,m); T=len(v); sn=m['n'][m['t']]; uv=m['uv'][m['t']]
    pos={i:p for i,p in zip(ids.ravel(),v.reshape(-1,3))}; mat=np.zeros(T,int); Tt=np.zeros((T,3)); Bt=np.zeros((T,3)); R=np.zeros(T); around=np.zeros(T,int); ax=AXIS.get(name,(0,0))
    wood=name=='Barn'
    for p in np.unique(pid):
        q=np.where(pid==p)[0]; area=a[q].sum()
        if area<1e-6: Tt[q]=[1,0,0]; Bt[q]=[0,1,0]; continue
        g=(n[q]*a[q,None]).sum(0); g/=np.linalg.norm(g)+1e-9; pts=v[q].reshape(-1,3)
        e=np.concatenate([v[q][:,(k+1)%3]-v[q][:,k] for k in range(3)]); l=np.linalg.norm(e,axis=1); e=e[l>1e-6]; l=l[l>1e-6]
        flat=e-np.outer(e@g,g); 
        if abs(g[1])<.55:                                       # a wall: along is level, up is up
            t=np.cross([0,1,0],g); t/=np.linalg.norm(t); b=np.cross(g,t); b=b if b[1]>0 else -b
        else:                                                   # a floor or ceiling: along its longest straight edge
            t=ruling(p,q,g,pos,E,pid); b=np.cross(g,t)
            if name in('Staricase','Tower2_Floors') and area>12: t=np.array([.82,0,.57]); t-=g*(t@g); t/=np.linalg.norm(t); b=np.cross(g,t)
        su,sv=np.ptp(pts@t),np.ptp(pts@b)
        if wood:
            t=ruling(p,q,g,pos,E,pid); b=np.cross(g,t); w,l1=np.ptp(pts@b),np.ptp(pts@t)
            if w>l1: t,b,w,l1=b,-t,l1,w
            mat[q]=BEAM if w<1.7 and l1>1.6*w or w<.7 else ROOF if g[1]>.5 else PLANK
        elif abs(g[1])<.55: mat[q]=SLAB if min(su,sv)<.34 and max(su,sv)<4 else BLOCK
        elif g[1]>0: mat[q]=SLAB if area<4.5 or min(su,sv)<.9 else FLAGS
        elif name in('Staricase','Tower2_Floors') and area>8: mat[q]=PLANK
        else: mat[q]=SLAB if area<4.5 or min(su,sv)<.9 else FLAGS
        if name=='Tower2_Floors' and g[1]>0 and area>8: mat[q]=PLANK
        if cyl[q[0]] and area>1e-6:
            c=v[q].mean(1); rr=np.average(np.hypot(c[:,0]-ax[0],c[:,2]-ax[1]),weights=a[q]); R[q]=rr; around[q]=max(6,round(2*math.pi*rr/1.22)); mat[q]=BLOCK
        Tt[q]=t; Bt[q]=b
        if cyl[q[0]]:
            for i in q: c=v[i].mean(0); t=np.array([-(c[2]-ax[1]),0,c[0]-ax[0]]); t/=np.linalg.norm(t); Tt[i]=t; Bt[i]=[0,1,0]
    per={p:[] for p in np.unique(pid)}
    cen=v.mean(1)
    for (p,q),l in E.items():                                   # the edges of every piece and what they are for it
        P,Q=pos[p],pos[q]
        l=[(i,k) for i,k in l if a[i]>1e-7]
        for i,k in l:
            o=[j for j,_ in l if j!=i]
            if any(pid[j]==pid[i] for j in o): continue
            mid=(P+Q)/2; d=(Q-P); L=np.linalg.norm(d)
            if L<1e-4: continue
            d/=L; into=cen[i]-mid; into-=d*(into@d); into/=np.linalg.norm(into)+1e-9; kind=0
            if o:
                j=o[0]; c=n[i]@n[j]
                if c>.9: continue
                kind=1 if (cen[j]-cen[i])@n[i]<0 else 2
            else:                                               # nothing joined on here: is there really an end?
                z=mid-into*.03; w=np.where((abs((v[:,0]-z)*n).sum(1)<.03)&(n@n[i]>.9))[0]
                if any(inside(v[x],n[x],z) for x in w): continue
                kind=1
            stone=mat[i]==BLOCK; vert=abs(d[1])>.93
            if kind==1 and stone and abs(n[i][1])<.55:
                if vert: kind|=4
                elif into[1]>.35 and mid[1]>.9 and (not o or n[o[0]][1]<-.25) and not (name=='CastleRuinsBottom' and mid[1]<9.0 and L>3): kind|=8
                elif into[1]<-.55 and abs(d[1])<.5: kind|=16
            per[pid[i]].append((P,Q,kind))
    edges=[]; tris=[]
    for i in range(T):
        lo,hi=v[i].min(0)-1.0,v[i].max(0)+1.0; f=first+len(edges)
        for P,Q,k in per[pid[i]]:
            a0,b0=np.minimum(P,Q),np.maximum(P,Q); up=np.array([0,6.5 if k&16 else 0,0])
            if (a0<=hi+up).all() and (b0>=lo).all(): edges.append(struct.pack('<6fi',*P,*Q,k))
        tris.append(struct.pack('<9f9f6f5i3f3f4f',*v[i].ravel(),*sn[i].ravel(),*uv[i].ravel(),mat[i],around[i],f,first+len(edges)-f,base+pid[i],*Tt[i],*Bt[i],R[i],ax[0],ax[1],a[i]))
    print(name,T,'triangles',len(per),'pieces',len(edges),'edge uses',np.bincount(mat,minlength=6).tolist()); return tris,edges,base+pid.max()+1
def ruling(p,q,g,pos,E,pid):                                    # the direction most of the outline of a piece runs in (or square to it)
    e=np.cross(g,[0,0,1] if abs(g[2])<.9 else [1,0,0]); e/=np.linalg.norm(e); f=np.cross(g,e); h=np.zeros(90)
    for (a,b),l in E.items():
        n=sum(pid[i]==p for i,_ in l)
        if n!=1: continue
        d=pos[b]-pos[a]; L=np.hypot(d@e,d@f)
        if L>.05: k=math.degrees(math.atan2(d@f,d@e)); h[int(round(k))%90]+=L*L
    h=h+np.roll(h,1)+np.roll(h,-1); k=math.radians(int(h.argmax())); return e*math.cos(k)+f*math.sin(k)
def inside(v,n,p):
    s=[np.cross(v[(k+1)%3]-v[k],p-v[k])@n for k in range(3)]; return min(s)>-1e-4 or max(s)<1e-4

def pad(im,mask):                                               # the colour of the nearest painted dot, so that smaller copies get no seams
    d,lab=cv2.distanceTransformWithLabels((mask==0).astype(np.uint8),cv2.DIST_L2,5,labelType=cv2.DIST_LABEL_PIXEL); ys,xs=np.where(mask>0); far=np.zeros(lab.max()+1,np.int64); far[lab[ys,xs]]=ys*mask.shape[1]+xs
    o=im.reshape(-1,3)[far[lab]].reshape(im.shape); w=np.clip((d-24)/40,0,1)[...,None]; w=np.where(mask[...,None]>0,0,w); mean=im[mask>0].mean(0); return (o*(1-w)+mean*w).astype(np.uint8)
def bake(part):
    M=pickle.load(open(SHAPES,'rb')); N=SIZE[part]; tris,edges,base=[],[],0
    for name in PARTS[part]: t,e,base=prepare(name,M[name],len(edges),base); tris+=t; edges+=e
    W=np.concatenate([m['v'][m['t']].reshape(-1,9) for m in M.values()]).astype('<f4'); A=UVA=0
    for name in PARTS[part]:
        m=M[name]; v=m['v'][m['t']]; u=m['uv'][m['t']]; A+=np.linalg.norm(np.cross(v[:,1]-v[:,0],v[:,2]-v[:,0]),axis=1).sum(); e,f=u[:,1]-u[:,0],u[:,2]-u[:,0]; UVA+=abs(e[:,0]*f[:,1]-e[:,1]*f[:,0]).sum()
    exe=OUT+'/utgardbake'
    if not os.path.exists(exe) or os.path.getmtime(exe)<os.path.getmtime(HERE+'/utgardbake.c'): subprocess.run(['gcc','-O3','-march=native','-ffast-math','-fopenmp','-w',HERE+'/utgardbake.c','-o',exe,'-lm'],check=True)
    f=f'{OUT}/{part}.in'; L=int(os.environ.get('LIGHT','1024')); rays=int(os.environ.get('RAYS','48'))
    open(f,'wb').write(struct.pack('<3ifi',N,L,rays,math.sqrt(A/UVA)/N,len(LAMPS))+np.float32(LAMPS).tobytes()+np.float32([GLOW]*len(LAMPS)).tobytes()+struct.pack('<i',len(tris))+b''.join(tris)+struct.pack('<i',len(edges))+b''.join(edges)+struct.pack('<i',len(W))+W.tobytes())
    subprocess.run([exe,f,f'{OUT}/{part}.raw'],check=True); a=np.fromfile(f'{OUT}/{part}.raw',np.uint8).reshape(N,N,4); os.remove(f); os.remove(f'{OUT}/{part}.raw')
    im=pad(a[...,:3],a[...,3]); cv2.imwrite(f'{OUT}/{part}.png',im[...,::-1]); print(part,'mean of the painted dots',a[a[...,3]>0][:,:3].mean(0).round(1),'covered',(a[...,3]>0).mean().round(2))

if __name__=='__main__':
    os.makedirs(OUT,exist_ok=True); w=WHAT[0]
    if w in('atlas','ground','door','all'): exec(open(HERE+'/utgardmats.py').read())
    for p in PARTS:
        if w in(p,'all','castle'): bake(p)
