# The hips of the bosses: no bulges and steps there, a soft bend, and no ridge where the Beast Titan's legs join
import pickle,numpy as np,cv2,os,shutil,scipy.sparse as sp
from scipy.spatial import cKDTree
B='/tmp/bb/'
if not os.path.exists(B+'done0.pkl'): shutil.copy(B+'done.pkl',B+'done0.pkl'); shutil.copytree(B+'out',B+'out0')
P0,Q0=pickle.load(open(B+'round.pkl','rb')); P,Q=pickle.load(open(B+'done0.pkl','rb'))
sm=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
def edges(q): t=q['tri']; return np.r_[t[:,[0,1]],t[:,[1,2]],t[:,[2,0]]]
def border(q):
    e=np.sort(edges(q),1); u,c=np.unique(e,axis=0,return_counts=True); return np.unique(u[c==1]),u[c==1]
def lap(q):
    e=edges(q); n=len(q['v']); A=sp.coo_matrix((np.ones(len(e)*2),(np.r_[e[:,0],e[:,1]],np.r_[e[:,1],e[:,0]])),(n,n)).tocsr(); A.data[:]=1; return sp.diags(1/np.maximum(np.asarray(A.sum(1)).ravel(),1))@A
def bone(p,k):
    i=[j for j,x in enumerate(p['names']) if x.split(':')[-1]==k][0]; return np.linalg.inv(p['bind'][i])[:3,3]
R={}
for n in('Body','Body:Mesh','WarhammerTitan','Beast'):
    p,q=P[n],Q[n]; v=q['v']; 
    try: a,b=bone(p,'LeftUpLeg'),bone(p,'RightUpLeg')
    except Exception as e:
        w=q['w']; ix=[[j for j,x in enumerate(p['names']) if x.split(':')[-1]==k][0] for k in('LeftUpLeg','RightUpLeg')]; h=[j for j,x in enumerate(p['names']) if x.split(':')[-1]=='Hips'][0]; a,b=[(v*(w[:,i]*w[:,h])[:,None]).sum(0)/(w[:,i]*w[:,h]).sum() for i in ix]; print('  from the weights')
    c=(a+b)/2; d=np.linalg.norm(a-b); x=(a-b)/d; al=np.ptp(v,0); up=int(np.argmax(al)) if n!='Beast' else None
    r=1-sm(1.0,1.75,np.linalg.norm(v-c,axis=1)/d); print(n,'hips',a.round(3),b.round(3),'d %.3f'%d,'size',al.round(2),'points',int((r>0).sum()))
    if n=='Beast': q['r']=r; continue          # below
    A=lap(q); bd,_=border(q); lock=np.ones(len(v)); lock[bd]=0
    v0=Q0[n]['v']; assert len(v0)==len(v); o=v.copy(); v=v+(v0-v)*(r*.85)[:,None]; k=(r*lock)[:,None]
    for i in range(14): v=v+.55*k*(A@v-v); v=v-.50*k*(A@v-v)
    for i in range(5): v=v+.5*k*k*(A@v-v)
    print('   moved up to %.3f'%np.linalg.norm(v-o,axis=1).max()); w=q['w']
    for i in range(10): w=w+.5*(r*lock)[:,None]*(A@w-w)
    q['v']=v; q['w']=w/w.sum(1,keepdims=True); q['r']=r; R[n]=r
# his legs are solids of their own that can come off. Rounding them left a groove all around the thigh: there both get the game's own surface back, which fits, and the hidden cap its own points
import bpy
from mathutils.bvhtree import BVHTree
from mathutils import Vector
for n in('Left Leg','Right Leg','Beast'):
    q=Q[n]; p=P[n]; v=q['v']; v0=Q0[n]['v']; y=v0[:,1]; f=(1-sm(.75,1.7,np.abs(y-7.4)))*(np.abs(v0[:,0])<4)
    if n=='Beast': f=np.maximum(f,(1-sm(11.6,13.4,y))*(np.abs(v0[:,0])<4.2))
    pv=np.asarray(p['v'],float); tr=np.concatenate([np.asarray(t).reshape(-1,3) for t in p['tris']]); T=BVHTree.FromPolygons(pv.tolist(),tr.tolist()); i=np.where(f>0)[0]; to=np.array([list(T.find_nearest(Vector(v0[k]))[0]) for k in i]); v[i]=v[i]+(to-v[i])*f[i][:,None]
    if n=='Beast':                                    # loose edges around his hips stood off the body: they go under the fur next to them
        bd,_=border(q); bd=bd[(y[bd]>9)&(y[bd]<13)&(np.abs(v0[bd,0])<4.2)]; g=np.zeros(len(v)); g[bd]=1; A=lap(q); t=q['tri']; fn=np.cross(v[t[:,1]]-v[t[:,0]],v[t[:,2]]-v[t[:,0]]); vn=np.zeros_like(v); [np.add.at(vn,t[:,j],fn) for j in range(3)]; vn/=np.maximum(np.linalg.norm(vn,axis=1,keepdims=True),1e-12)
        for _ in range(5): g=np.maximum(g,.75*(A@g))
        v=v-vn*(.05*g)[:,None]; print('edges',len(bd))
    t=q['tri']; c=v[t].mean(1); nn=np.cross(v[t[:,1]]-v[t[:,0]],v[t[:,2]]-v[t[:,0]]); nn/=np.maximum(np.linalg.norm(nn,axis=1,keepdims=True),1e-12); cap=(np.abs(nn[:,1])>.75)&(c[:,1]>6.95)&(c[:,1]<7.85)&(np.abs(c[:,0])<4)&(np.abs(c[:,0])>.2)
    both=np.intersect1d(np.unique(t[cap]),np.unique(t[~cap])); m=np.arange(len(v)); m[both]=len(v)+np.arange(len(both)); t=t.copy(); t[cap]=m[t[cap]]; q['tri']=t
    q['r']=np.maximum(q.get('r',np.zeros(len(v))),f*.7)
    for k in('w','shape','r','d','dn','ao'):
        if q.get(k) is not None: q[k]=np.concatenate([q[k],q[k][both]])
    q['v']=np.concatenate([v,v[both]]); print(n,'joint, points',len(i),'cap faces',int(cap.sum()),'split',len(both))
# the pictures: less relief there
done={}
for n,q in Q.items():
    if 'r' not in q: continue
    for k,m in enumerate(P[n]['mats']):
        f=B+'out0/%s_n.png'%m
        if not os.path.exists(f): continue
        if m not in done: im=cv2.imread(f); done[m]=[im,np.zeros(im.shape[:2],np.float32)]
        M=done[m][1]; h,w=M.shape; s=q['m']==k; u=q['uv'][s]; rr=q['r'][q['tri'][s]].mean(1); on=rr>.01; px=np.round(np.stack([(u[on][...,0]%1.00001)*w,(1-u[on][...,1]%1.00001)*h],-1)).astype(np.int32)
        for t,x in zip(px,rr[on]): cv2.fillConvexPoly(M,t,float(x))
for m,(im,M) in done.items():
    M=cv2.GaussianBlur(cv2.dilate(M,np.ones((7,7))),(0,0),im.shape[0]/170); g=im.astype(np.float32)/127.5-1; k=1-.6*M*(0.6 if m.startswith('Skin') else 1); g[...,1]*=k; g[...,2]*=k; g/=np.linalg.norm(g,axis=2,keepdims=True); out=np.clip((g+1)*127.5,0,255).astype(np.uint8); cv2.imwrite(B+'out/%s_n.png'%m,out); q_=90; cv2.imwrite(B+'out/%s_n.jpg'%m,out,[cv2.IMWRITE_JPEG_QUALITY,88]); print(m,'relief softened on %.1f%%'%(M>.2).mean().__mul__(100))
pickle.dump((P,Q),open(B+'done.pkl','wb'))
