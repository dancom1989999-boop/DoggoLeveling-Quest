# Reads cloaks.bin and paints a design again for a shape, exactly like Cloaks.Fit on PC and cloak_fit on Quest.
import os,struct,numpy as np,numba as nb
H=os.path.dirname(os.path.abspath(__file__))+'/../art/'
_=np.load(H+'cape_shape.npz'); OWNV,OWNU,T=_['P'].astype(float),_['U'].astype(float),_['I'].astype(int)
def normals(v,t):
    w=np.unique(np.round(v,4),axis=0,return_inverse=True)[1].reshape(-1); n=np.cross(v[t[:,1]]-v[t[:,0]],v[t[:,2]]-v[t[:,0]]); o=np.zeros((w.max()+1,3))
    for k in range(3): np.add.at(o,w[t[:,k]],n)
    o=o[w]; return o/(np.linalg.norm(o,axis=1,keepdims=True)+1e-12)
def read(path):
    b=open(path,'rb').read(); many,vn,tn=struct.unpack_from('<iii',b); p=12; g=lambda n,t:np.frombuffer(b,t,n,p)
    uv=g(vn*2,'<u2').reshape(-1,2)/65535; p+=vn*4; tri=g(tn,'<u2').reshape(-1,3).astype(int); p+=tn*2; S=[]
    for _ in range(many):
        v=g(vn*3,'<i2').reshape(-1,3)*(1.25/32767); p+=vn*6; n=g(vn*3,'i1').reshape(-1,3)/127; p+=vn*3; en,et=struct.unpack_from('<ii',b,p); p+=8; m=[(v,n,uv,tri)]
        ev=g(en*3,'<i2').reshape(-1,3)*(1.25/32767); p+=en*6; e_=g(en*3,'i1').reshape(-1,3)/127; p+=en*3; eu=g(en*2,'<u2').reshape(-1,2)/65535; p+=en*4; t=g(et,'<u2').reshape(-1,3).astype(int); p+=et*2
        if en: m.append((ev,e_,eu,t))
        S.append(m)
    bn,bt=struct.unpack_from('<ii',b,p); p+=8; new=bn>100      # the new end: places in the picture instead of numbers of corners
    if new: bk=g(bn*2,'<u2').reshape(-1,2)/65535.; p+=bn*4
    else: bk=g(bn,'<u2').astype(int); p+=bn*2
    if True: btri=g(bt,'<u2').reshape(-1,3).astype(int); p+=bt*2; fl=[]
    for _ in range(many): fl.append(g(bn*2,'<f4').reshape(-1,2).astype(float)); p+=bn*8
    assert p==len(b); return uv,tri,S,bk,btri,fl
UV,TRI,SH,BK,BT,FLAT=read(os.environ.get('CLOAKS',H+'cloaks.bin')); IDS=[l.split('|')[0] for l in open(H+'cloaks.txt') if l[0]!='#' and '|' in l]
def parts(s): return [(OWNV,normals(OWNV,T),OWNU,T)] if s=='own' else SH[IDS.index(s)]
@nb.njit(cache=True)
def _fit(px,o,uv,flat,bt):                                   # px: from the top down here; the game counts from the bottom, so y is turned
    h,w=px.shape[:2]
    for t in range(len(bt)):
        a,b,c=bt[t]; ax,ay=uv[a,0]*w,uv[a,1]*h; bx,by=uv[b,0]*w,uv[b,1]*h; cx,cy=uv[c,0]*w,uv[c,1]*h; d=(by-cy)*(ax-cx)+(cx-bx)*(ay-cy)
        if abs(d)<1e-6: continue
        for y in range(max(0,int(min(ay,by,cy))-2),min(h-1,int(max(ay,by,cy))+2)+1):
            for x in range(max(0,int(min(ax,bx,cx))-2),min(w-1,int(max(ax,bx,cx))+2)+1):
                X=x+.5; Y=y+.5; wa=((by-cy)*(X-cx)+(cx-bx)*(Y-cy))/d; wb=((cy-ay)*(X-cx)+(ax-cx)*(Y-cy))/d; wc=1-wa-wb
                if wa<-.02 or wb<-.02 or wc<-.02: continue
                fx=flat[a,0]*wa+flat[b,0]*wb+flat[c,0]*wc; fy=flat[a,1]*wa+flat[b,1]*wb+flat[c,1]*wc; r=np.sqrt(fx*fx/.36**2+fy*fy/.265**2)
                if r>=2: continue
                s=min(1.,max(0.,r-1)); k=1-s*s*(3-2*s); u=X/w; v=Y/h; u+=(min(.99,max(.01,.499+fx))-u)*k; v+=(min(.77,max(.02,.492+fy))-v)*k
                sx=min(w-1.001,max(0.,u*w-.5)); sy=min(h-1.001,max(0.,v*h-.5)); ix=int(sx); iy=int(sy); gx=sx-ix; gy=sy-iy
                for q in range(3): o[h-1-y,x,q]=(px[h-1-iy,ix,q]*(1-gx)+px[h-1-iy,ix+1,q]*gx)*(1-gy)+(px[h-2-iy,ix,q]*(1-gx)+px[h-2-iy,ix+1,q]*gx)*gy
@nb.njit(cache=True)
def _fit2(px,o,uv,flat,bt):                                  # the new one: every corner of a small triangle knows from where it takes its colour
    h,w=px.shape[:2]
    for t in range(len(bt)):
        a,b,c=bt[t]; ax,ay=uv[a,0]*w,uv[a,1]*h; bx,by=uv[b,0]*w,uv[b,1]*h; cx,cy=uv[c,0]*w,uv[c,1]*h; d=(by-cy)*(ax-cx)+(cx-bx)*(ay-cy)
        if abs(d)<1e-6: continue
        for y in range(max(0,int(min(ay,by,cy))-2),min(h-1,int(max(ay,by,cy))+2)+1):
            for x in range(max(0,int(min(ax,bx,cx))-2),min(w-1,int(max(ax,bx,cx))+2)+1):
                X=x+.5; Y=y+.5; wa=((by-cy)*(X-cx)+(cx-bx)*(Y-cy))/d; wb=((cy-ay)*(X-cx)+(ax-cx)*(Y-cy))/d; wc=1-wa-wb
                if wa<-.02 or wb<-.02 or wc<-.02: continue
                u=flat[a,0]*wa+flat[b,0]*wb+flat[c,0]*wc; v=flat[a,1]*wa+flat[b,1]*wb+flat[c,1]*wc
                sx=min(w-1.001,max(0.,u*w-.5)); sy=min(h-1.001,max(0.,v*h-.5)); ix=int(sx); iy=int(sy); gx=sx-ix; gy=sy-iy
                for q in range(3): o[h-1-y,x,q]=(px[h-1-iy,ix,q]*(1-gx)+px[h-1-iy,ix+1,q]*gx)*(1-gy)+(px[h-2-iy,ix,q]*(1-gx)+px[h-2-iy,ix+1,q]*gx)*gy
def fit(px,s):
    o=px.copy(); f=FLAT[IDS.index(s)]
    if BK.ndim==2: _fit2(px,o,BK,f,BT)
    else: _fit(px,o,UV[BK],f,BT)
    return o
if __name__=='__main__': print(np.abs(UV-OWNU).max(),(TRI==T).all())
