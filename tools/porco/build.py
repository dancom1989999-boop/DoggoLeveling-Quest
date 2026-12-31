# Puts the shape together: body, mask + our own mouth, hair of clean locks. Two sizes: PC and Quest.
import sys,struct,ctypes
from rig import *
import meshoptimizer as mo,meshoptimizer._loader
from scipy.sparse.csgraph import dijkstra
f_=ctypes.CDLL(mo._loader.lib._name).meshopt_simplifyWithAttributes;f_.argtypes=None;f_.restype=ctypes.c_size_t;P_=lambda a:a.ctypes.data_as(ctypes.c_void_p);z_=ctypes.c_size_t
def fewer(v,n,uv,t,want,wu=.6,wn=.12,lock=None):
    t=t[(t[:,0]!=t[:,1])&(t[:,1]!=t[:,2])&(t[:,0]!=t[:,2])]
    if len(t)<=want: return t
    I=np.array(t.reshape(-1),np.uint32,order='C');D=np.zeros_like(I);W=np.array(v,np.float32,order='C');A=np.array(np.c_[uv*wu,n*wn],np.float32,order='C');w=np.ones(5,np.float32);L=None if lock is None else P_(np.ascontiguousarray(lock.astype(np.uint8)))
    k=f_(P_(D),P_(I),z_(len(I)),P_(W),z_(len(W)),z_(12),P_(A),z_(20),P_(w),z_(5),L,z_(int(want)*3),ctypes.c_float(.5),ctypes.c_uint(mo.SIMPLIFY_ERROR_ABSOLUTE),None);return D[:k].reshape(-1,3).astype(int)
def normals(P,t):
    n=np.zeros_like(P);c=np.cross(P[t[:,1]]-P[t[:,0]],P[t[:,2]]-P[t[:,0]])
    for k in range(3):
        a=P[t[:,(k+1)%3]]-P[t[:,k]];b=P[t[:,(k+2)%3]]-P[t[:,k]];an=np.arccos(np.clip((a*b).sum(1)/np.maximum(np.linalg.norm(a,axis=1)*np.linalg.norm(b,axis=1),1e-12),-1,1));u=c/np.maximum(np.linalg.norm(c,axis=1,keepdims=True),1e-12);np.add.at(n,t[:,k],u*an[:,None])
    return n/np.maximum(np.linalg.norm(n,axis=1,keepdims=True),1e-9)
def onehot(n,b,w=1.): W=np.zeros((n,len(NAME)));W[:,B[b]]=w;return W
HEADUV=(.255,.445,.004,.118)          # a free place in the picture of the body, for the skin of the head (x0,x1,y0,y1 from the top)
def body_part(cache={}):
    if not cache:
        M,m,v,P,t,i,ish,claw,W=weights();E=edges(t);n=normals(P,t);uv=m['uv'].copy();uv%=1;uv[uv<1e-6]=1e-6
        hs=ish[i];p=P[i][hs];q=p-[0,9.2,-.1];th=np.arctan2(q[:,0],-q[:,2])/np.pi;x0,x1,y0,y1=HEADUV
        uv[hs]=np.stack([x0+(x1-x0)*(.5+.5*th),1-(y0+(y1-y0)*(np.clip((9.95-p[:,1])/1.75,0,1)))],1)
        # corners at the seam at the front do not matter: no triangle goes round there (his face is open)
        _,f,j=np.unique(np.c_[i,np.round(uv*8192).astype(int)],axis=0,return_index=True,return_inverse=True);j=j.ravel()      # the file has many corners twice
        ii=i[f];kt=j[m['t']];kt=kt[~(hs[f][kt].any(1)&inside(P[ii][kt].mean(1),False,8.66,.36))];cache.update(v=P[ii],n=n[ii],uv=uv[f],t=kt,W=W[ii],claw=claw[ii],head=hs[f],i=ii);print('corners',len(i),'->',len(f))
    return cache
def face_uv(uv): return np.stack([uv[:,0]*.8,1-(1-uv[:,1])*.8],1)
def rgba(x0,x1,y0,y1): return lambda a,b:np.stack([x0+(x1-x0)*np.asarray(a,float),1-(y0+(y1-y0)*np.asarray(b,float))],1)      # a place in the picture: a to the right, b down
TOOTH=rgba(.01,.33,.83,.99);FLESH=rgba(.36,.79,.83,.99);TONGUE=rgba(.83,.99,.02,.40);EYE=rgba(.83,.99,.44,.60);DARK=rgba(.83,.99,.64,.78)
class Mesh:
    def __init__(s): s.v=[];s.uv=[];s.t=[];s.W=[];s.n=[];s.k=0
    def add(s,v,uv,t,W,n=None,flip=False,to=None,away=False):
        v=np.asarray(v,float);t=np.asarray(t,int)
        if flip: t=t[:,::-1]
        if to is not None:                                       # it must be seen from there (or, away=True, from the other side)
            c=np.cross(v[t[:,1]]-v[t[:,0]],v[t[:,2]]-v[t[:,0]]);d=(c*(HW([to])[0]-v[t].mean(1))).sum()
            if (d<0)!=away: t=t[:,::-1]
        if n is None: _,j=np.unique(np.round(v,5),axis=0,return_inverse=True);j=j.ravel();w=np.zeros((j.max()+1,3));w[j]=v;n=normals(w,j[t])[j]
        s.v.append(v);s.uv.append(np.asarray(uv,float));s.t.append(t+s.k);s.W.append(W);s.n.append(n);s.k+=len(v)
    def out(s): return dict(v=np.concatenate(s.v),uv=np.concatenate(s.uv),t=np.concatenate(s.t),W=np.concatenate(s.W),n=np.concatenate(s.n))
def grid(nu,nv): a=np.arange(nu*nv).reshape(nu,nv);p,q,r,s=[x.ravel() for x in(a[:-1,:-1],a[1:,:-1],a[1:,1:],a[:-1,1:])];return np.concatenate([np.stack([p,q,r],1),np.stack([p,r,s],1)])
HW=lambda p:warp(np.asarray(p,float),True)
def mouth(M,big):
    """Our own mouth: gums, palate, floor, cheeks, teeth and a tongue. Measures are those of the file, then the same change as the head."""
    C=np.array([0,0,.1]);rad=lambda th:np.interp(abs(th),[0,45,75,100,140,180],[.405,.40,.365,.33,.30,.29])
    pt=lambda th,k,y:np.stack([np.sin(np.radians(th))*np.array([rad(x) for x in th])*k,np.broadcast_to(y,np.shape(th)).astype(float),C[2]+np.cos(np.radians(th))*np.array([rad(x) for x in th])*k],1)
    N=25 if big else 13;th=np.linspace(-180,180,N);R=[1,.86,.55,.0] if big else [1,.7,0]
    for up in(1,0):
        rows=[];uvs=[]
        for j,k in enumerate(R):
            y=(8.90+.075*np.sqrt(1-k*k) if up else 8.70-.10*np.sqrt(1-k*k)*(1 if j else 1))+(.035*(1 if up else -1)*(j==1 and big)*-1);rows.append(pt(th,k,y));uvs.append(FLESH((th+180)/360,np.full(N,.02+.40*(1-k) if up else .98-.40*(1-k))))
        v=np.concatenate(rows);t=grid(len(R),N);M.add(HW(v),np.concatenate(uvs),t,onehot(len(v),'Head' if up else 'Jaw'),to=(0,8.8,.15))
    # cheeks: from the upper gum to the lower one, everywhere but in front
    nv=4 if big else 3
    for sg,(a,b) in ((0,(52,308)),):
        tt=np.linspace(a,b,17 if big else 9);tw=(tt+180)%360-180;V=[];U=[];K=[]
        for j in range(nv):
            f=j/(nv-1);y=8.90+(8.70-8.90)*f;V.append(pt(tw,1-.05*np.sin(np.pi*f),y));U.append(FLESH(np.linspace(0,1,len(tt)),np.full(len(tt),.42+.16*f)));K.append(np.full(len(tt),f))
        v=np.concatenate(V);u=np.concatenate(U);k=np.concatenate(K);W=onehot(len(v),'Head')*(1-k)[:,None]+onehot(len(v),'Jaw')*k[:,None];t=grid(nv,len(tt));M.add(HW(v),u,t,W,to=(0,8.8,.1));M.add(HW(v+(v-[0,8.8,.1])*[.02,0,.02]),u,t,W,to=(0,8.8,.1),away=True)
    # teeth
    n=9 if big else 7
    for up in(1,0):
        for q in range(n):
            a=(q-(n-1)/2)*(112/n)+(0 if up else 56/n);cl=abs(abs(a)-32)<9;w=(.034 if cl else .030)*(1 if big else 1.25);h=(.135 if cl else .10)*(1 if up else .92);y0=8.905 if up else 8.695;s=-1 if up else 1
            c=pt([a],.93,y0)[0];o=np.array([np.sin(np.radians(a)),0,np.cos(np.radians(a))]);r=np.array([o[2],0,-o[0]]);prof=[(0,1),(.55,.86),(1,.0)] if big else [(0,1),(1,0)];V=[];U=[]
            for y,k in prof:
                if k==0: V.append([c+o*.012-0*r+[0,s*h,0]]);U.append(TOOTH([(q+.5)/n],[1.]));break
                V.append([c+(r*x+o*z*.8)*w*k+[0,s*h*y,0] for x,z in((1,0),(0,1),(-1,0),(0,-1),(1,0))]);U.append(TOOTH((q+np.array([.9,.5,.1,.5,.9]))/n,np.full(5,.05+.9*y)))
            L=len(V)-1;t=[]
            for j in range(L-1): t+=[[j*5+e,j*5+e+1,(j+1)*5+e+1] for e in range(4)]+[[j*5+e,(j+1)*5+e+1,(j+1)*5+e] for e in range(4)]
            t+=[[(L-1)*5+e,(L-1)*5+e+1,L*5] for e in range(4)];V=np.concatenate([np.array(x) for x in V]);M.add(HW(V),np.concatenate(U),t,onehot(len(V),'Head' if up else 'Jaw'),flip=not up)
    # tongue
    nu,nr=(8,8) if big else (5,6);V=[];U=[]
    for a in range(nu):
        f=a/(nu-1);z=-.06+.47*f;w=.17*np.sqrt(max(0,1-(max(0,f-.45)/.56)**2.2));h=.045*(1-.5*f);y=8.715+.03*np.sin(np.pi*f)-.0*f
        for e in range(nr+1): b=2*np.pi*e/nr;V.append([np.cos(b)*w,y+np.sin(b)*h*(1 if np.sin(b)<0 else 1)-(.018*np.exp(-(np.cos(b)*3)**2) if np.sin(b)>0 else 0),z]);U.append((e/nr*2 if e/nr<=.5 else 2-e/nr*2,1-f))
    V=np.array(V);U=np.array(U);M.add(HW(V),TONGUE(U[:,0],U[:,1]),grid(nu,nr+1),onehot(len(V),'Jaw'),flip=False)
    # eyes
    for s in(-1,1):
        nr=16 if big else 8;R=.062;c=np.array([s*.222,9.085,.425]);V=[c+[0,0,R]];U=[(.5,.5)];k=[.55,1.2] if big else [.95]
        for a in k:
            for e in range(nr): b=2*np.pi*e/nr;V.append(c+R*np.array([np.sin(a)*np.cos(b)*1.35,np.sin(a)*np.sin(b),np.cos(a)]));U.append((.5+.46*np.cos(b)*np.sin(a)/np.sin(k[-1]),.5-.46*np.sin(b)*np.sin(a)/np.sin(k[-1])))
        t=[[0,1+e,1+(e+1)%nr] for e in range(nr)]
        if big: t+=[[1+e,1+nr+e,1+nr+(e+1)%nr] for e in range(nr)]+[[1+e,1+nr+(e+1)%nr,1+(e+1)%nr] for e in range(nr)]
        U=np.array(U);V=np.array(V);t=np.array(t);nn=normals(V,t);M.add(HW(V),EYE(U[:,0],U[:,1]),t,onehot(len(V),'Head'),flip=(nn[0]@[0,0,1])<0)
def face_part(big,want):
    M=Mesh();m=load()['Face'];v,t,i=weld(m['v'],m['t']);c=comps(len(v),t);u,n=np.unique(c[t[:,0]],return_counts=True);o=u[np.argsort(-n)];uv=face_uv(m['uv']);P=warp(m['v'],True)
    for k,b,sh in((o[0],'Head',.70),(o[1],'Jaw',.30)):
        T=m['t'][c[t[:,0]]==k];r=fewer(P,m['n'],uv,T,want*sh,1.2,.10);use=np.unique(r);new=np.full(len(P),-1);new[use]=np.arange(len(use));M.add(P[use],uv[use],new[r],onehot(len(use),b),m['n'][use])
        y=HC[1]+(P[r].mean(1)[:,1]-HC[1])/HS;bk=r[(y<(8.93 if big else 8.84)) if b=='Head' else (y>(8.72 if big else 8.80))]      # his teeth have a back too
        use=np.unique(bk);new=np.full(len(P),-1);new[use]=np.arange(len(use));M.add(P[use]-m['n'][use]*.012,uv[use],new[bk][:,::-1],onehot(len(use),b),-m['n'][use]);print('back',len(bk))
    mouth(M,big);return M.out()
HC2=HC+(np.array([0,9.1,-.1])-HC)*HS
def hair_weights(p,root,al,beard=False):
    """The longer the hair, the more it lags behind: four bones for the mane."""
    n=len(p)
    if beard: return onehot(n,'Jaw')
    d=root-HC2;top=sst(np.array([d[1]]),.45,.8)[0];side=(1-top)*np.clip((abs(d[0])-.18)/.3,0,1);back=1-top-side;k=np.clip(al,0,1)**1.15*.92
    W=onehot(n,'Head');W[:,B['Head']]-=k;W[:,B['HairTop']]+=k*top;W[:,B['HairBack']]+=k*back;W[:,B['RHair' if d[0]>0 else 'LHair']]+=k*side;return W
def inside(q,opens=False,lo=8.575,w=.40):
    """In the hollow of his mouth: nothing but the mouth may be there."""
    def hol(q,lo,w): q=HC+(q-HC)/HS;return (q[:,1]>lo)&(q[:,1]<(9.2 if opens else 9.0))&(np.hypot(q[:,0]/w,(q[:,2]-.1)/.43)<1)&(q[:,2]>-.24)
    a=np.radians(-38);r=q-JAWP;o=JAWP+np.stack([r[:,0],r[:,1]*np.cos(a)-r[:,2]*np.sin(a),r[:,1]*np.sin(a)+r[:,2]*np.cos(a)],1);return hol(q,lo,w)|(hol(o,8.6,.36) if opens else False)
def hair_part(big):
    M=Mesh();m=load()['Hair'];P0=warp(m['v'],True);v,t,i=weld(P0,m['t']);c=comps(len(v),t);u,n=np.unique(c[t[:,0]],return_counts=True);od=u[np.argsort(-n)];rng=np.random.default_rng(5);nl=0;info=[]
    n0=normals(v,t)
    for rank,k in enumerate(od):
        T=t[c[t[:,0]]==k];use=np.unique(T);new=np.full(len(v),-1);new[use]=np.arange(len(use));T=new[T];p=v[use]
        if rank<4:                                               # the cap, the beard and two plates at the back of his neck: only fewer triangles
            beard=rank==1;x=p[:,0]
            if beard: q=HC+(p[T].mean(1)-HC)/HS;T=T[~(inside(p[T].mean(1),False,8.66,.36)|(q[:,1]>8.70)&(q[:,2]>.16))]
            if rank==0: a=np.arctan2(p[:,1]-9.3,-(p[:,2]-.1));al=1-np.clip(a/np.pi,0,1);vv=.12+.55*al
            elif beard: vv=.15+.8*np.clip((9.0-p[:,1])/.95,0,1);al=vv
            else: s_=(p[:,1]-p[:,1].min())/np.ptp(p[:,1])-.6*(p[:,2]-p[:,2].min())/np.ptp(p[:,2]);s_=(s_-s_.min())/np.ptp(s_);vv=.32+.6*(1-s_);al=1-s_
            uv=np.stack([.5+x*.62+(.07 if rank==2 else 0),1-vv],1);nn=n0[use];r=fewer(p,nn,uv,T,{0:(420,110),1:(520,170),2:(200,60),3:(200,56)}[rank][0 if big else 1],.25,.03);w=np.unique(r);q=np.full(len(p),-1);q[w]=np.arange(len(w))
            if beard: W=onehot(len(p),'Jaw')
            elif rank==0: W=onehot(len(p),'Head')
            else: W=hair_weights(p,np.array([0,9.3,-.5]),al)
            M.add(p[w],uv[w],q[r],W[w],nn[w]);continue
        E=edges(T);g=coo_matrix((np.linalg.norm(p[E[:,0]]-p[E[:,1]],axis=1),(E[:,0],E[:,1])),(len(p),)*2).tocsr();d=dijkstra(g,False,0);a=int(np.argmax(d));d=dijkstra(g,False,a);b=int(np.argmax(d));da=d;db=dijkstra(g,False,b)
        thick=lambda dd:np.linalg.norm(p[dd<.18*dd.max()]-p[dd<.18*dd.max()].mean(0),axis=1).mean();ra=np.linalg.norm(p[a]-HC2);rb=np.linalg.norm(p[b]-HC2);tip_a=(ra>rb) if abs(ra-rb)>.12 else thick(da)<thick(db);d=da if tip_a else db;s=1-d/d.max()      # s: 0 root, 1 tip
        ringpos=np.array([.03,.30,.58,.82]) if big else np.array([.04,.38,.72]);sides=5 if big else 3;cen=[];ax=[]
        for q in ringpos: w=np.exp(-.5*((s-q)/(.07 if big else .10))**2);w/=w.sum();cen.append(w@p)
        cen=np.array(cen);tip=p[a if tip_a else b];path=np.r_[cen,[tip]];V=[];U=[];al=[];col=int(rng.integers(8));fl=rng.random()<.5;prev=None
        for j,q in enumerate(ringpos):
            tg=path[j+1]-path[max(j-1,0)];tg/=np.linalg.norm(tg);w=np.exp(-.5*((s-q)/.10)**2);w/=w.sum();r=p-cen[j];r=r-np.outer(r@tg,tg);C=(r*w[:,None]).T@r;e,x=np.linalg.eigh(C);A=x[:,2];ra,rb=np.sqrt(np.maximum(e[2],1e-6)*2.1),np.sqrt(np.maximum(e[1],1e-6)*2.1)
            if prev is not None:                                   # do not wring
                A=prev-tg*(prev@tg);A/=np.linalg.norm(A)
                Bx=np.cross(tg,A);ra=np.sqrt(max(A@C@A,1e-6)*2.1);rb=np.sqrt(max(Bx@C@Bx,1e-6)*2.1)
            prev=A;Bx=np.cross(tg,A)
            if not big: ra*=1.22;rb*=1.22
            for h in range(sides+1): an=2*np.pi*h/sides;V.append(cen[j]+A*np.cos(an)*ra+Bx*np.sin(an)*rb);f=h/sides;U.append(((col+.04+.92*(1-f if fl else f))/8,1-(.03+.95*q)));al.append(q)
        for h in range(sides): V.append(tip);U.append(((col+.04+.92*(h+.5)/sides)/8,1-.985));al.append(1)
        V=np.array(V);R=sides+1;L=len(ringpos);T=[]
        for j in range(L-1):
            for h in range(sides): a_,b_,c_,d_=j*R+h,j*R+h+1,(j+1)*R+h+1,(j+1)*R+h;T+=[[a_,b_,c_],[a_,c_,d_]]
        for h in range(sides): T.append([(L-1)*R+h,(L-1)*R+h+1,L*R+h])
        T=np.array(T);_,jj=np.unique(np.round(V,5),axis=0,return_inverse=True);jj=jj.ravel();wv=np.zeros((jj.max()+1,3));wv[jj]=V;nn=normals(wv,jj[T])[jj]
        out=((V-cen[np.minimum(np.arange(len(V))//R,L-1)])*nn).sum(1).sum()
        if out<0: T=T[:,::-1];nn=-nn
        nn=nn*.75+.25*(V-HC2)/np.linalg.norm(V-HC2,axis=1,keepdims=True);nn/=np.linalg.norm(nn,axis=1,keepdims=True)      # light falls on the mane as a whole
        T=T[~inside(V[T].mean(1),True)]
        if not len(T): continue
        M.add(V,np.array(U),T,hair_weights(V,cen[0],np.array(al)*np.clip(d.max()/.9,.35,1)),nn);nl+=1
    return M.out()
def tangents(v,n,u,t):
    k=len(v);tan=np.zeros((k,3));bit=np.zeros((k,3));e1=v[t[:,1]]-v[t[:,0]];e2=v[t[:,2]]-v[t[:,0]];d1=u[t[:,1]]-u[t[:,0]];d2=u[t[:,2]]-u[t[:,0]];r=d1[:,0]*d2[:,1]-d2[:,0]*d1[:,1];r=np.where(abs(r)<1e-12,0,1/np.where(abs(r)<1e-12,1,r))[:,None]
    a=(e1*d2[:,1:2]-e2*d1[:,1:2])*r;b=(e2*d1[:,0:1]-e1*d2[:,0:1])*r
    for j in range(3): np.add.at(tan,t[:,j],a);np.add.at(bit,t[:,j],b)
    tan-=n*(n*tan).sum(1,keepdims=True);l=np.linalg.norm(tan,axis=1,keepdims=True);tan=np.where(l>1e-9,tan/np.maximum(l,1e-9),[1,0,0]);return np.c_[tan,np.where((np.cross(n,tan)*bit).sum(1)<0,-1.,1.)]
VT=np.dtype([('v','<3f4'),('n','<3f4'),('uv','<2f4'),('t','<4f4'),('b','u1',4),('w','u1',4)])
def throat(big):
    """The skin of the file is open under his chin: a neck of our own closes it from inside."""
    n=14 if big else 9;R=[(7.65,-.15,.26,.22),(8.12,-.13,.33,.30),(8.40,-.07,.33,.27),(8.64,.03,.33,.31)];V=[];U=[]
    if not big: R=R[1:]
    for j,(y,c,rx,rz) in enumerate(R):
        for e in range(n+1): a=2*np.pi*e/n;V.append((np.sin(a)*rx,y,c-np.cos(a)*rz));U.append((.09+.10*abs(2*e/n-1),1-(.17+.10*j/len(R))))
    V=np.array(V);h=sst(neckline(V),.35,1.15);k=sst(V[:,1],8.0,8.5);W=onehot(len(V),'Chest')*(1-k)[:,None]+onehot(len(V),'Neck')*(k*(1-h))[:,None]+onehot(len(V),'Head')*(k*h)[:,None];j=chin(V)[:,None];W=W*(1-j)+onehot(len(V),'Jaw')*j
    M=Mesh();M.add(V,U,grid(len(R),n+1),W);t=M.t[0];c=np.cross(V[t[:,1]]-V[t[:,0]],V[t[:,2]]-V[t[:,0]])
    if (c*(V[t].mean(1)-[0,8.3,-.05])*[1,0,1]).sum()<0: M=Mesh();M.add(V,U,grid(len(R),n+1),W,flip=True)
    return M.out()
def whole(big):
    b=body_part();want=15000 if big else 5080;
    r=fewer(b['v'],b['n'],b['uv'],b['t'],want,.5 if big else .35,.10);use=np.unique(r);new=np.full(len(b['v']),-1);new[use]=np.arange(len(use))
    th=throat(big);parts=[dict(v=b['v'][use],n=b['n'][use],uv=b['uv'][use],t=new[r],W=b['W'][use]),face_part(big,4000 if big else 1600),hair_part(big)]
    k=len(use);p=parts[0];p['t']=np.concatenate([p['t'],th['t']+k])
    for x in('v','n','uv','W'): p[x]=np.concatenate([p[x],th[x]])
    o=0;V=[];T=[]
    for p in parts:
        x=np.zeros(len(p['v']),VT);x['v']=p['v'];x['n']=p['n'];x['uv']=p['uv'];x['t']=tangents(p['v'],p['n'],p['uv'],p['t']);x['b'],x['w']=top4(p['W']);V.append(x);T.append(p['t']+o);o+=len(x)
    V=np.concatenate(V);print('PC' if big else 'Quest','corners',len(V),'triangles',[len(t) for t in T],sum(len(t) for t in T));return V,T
if __name__=='__main__':
    import pickle;S={k:whole(k=='pc') for k in('pc','q')};pickle.dump(S,open('shape.pkl','wb'))
