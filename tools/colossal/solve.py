# Our way to pose him: hips, back and look as turns, hands and feet by where they go (IK). All bones lie along the world's axes in the T-pose.
import numpy as np
from rig import J,PAR,NAME,B,FG,sst
# how a hand lies in the A-pose: fingers along F0, palm looks along N0, fingers close about X0 (side 0 left, 1 right)
def _h(S):
    f=J[B[S+'Middle1']]-J[B[S+'Hand']];f/=np.linalg.norm(f);a=J[B[S+'Index1']]-J[B[S+'Pinky1']];a-=f*a.dot(f);a/=np.linalg.norm(a);n=np.cross(f,a)*(-1 if S=='L' else 1);return f,n,np.cross(f,n)
HR=[_h('L'),_h('R')]
unit=lambda v:np.asarray(v,float)/max(1e-9,np.linalg.norm(v))
def qm(a,b):
    x,y,z,w=np.moveaxis(np.asarray(a,float),-1,0);X,Y,Z,W=np.moveaxis(np.asarray(b,float),-1,0);return np.stack([w*X+x*W+y*Z-z*Y,w*Y-x*Z+y*W+z*X,w*Z+x*Y-y*X+z*W,w*W-x*X-y*Y-z*Z],-1)
def rot(q,v): q=np.asarray(q,float);u=q[...,:3];t=2*np.cross(u,v);return v+q[...,3:]*t+np.cross(u,t)
con=lambda q:np.asarray(q)*[-1,-1,-1,1]
def ax(v,a): v=unit(v);return np.array([*(v*np.sin(a/2)),np.cos(a/2)])
def eul(p,y,r): p,y,r=np.radians([p,y,r]);return qm(ax([0,1,0],y),qm(ax([1,0,0],p),ax([0,0,1],r)))
def m2q(M):
    from scipy.spatial.transform import Rotation as R;return R.from_matrix(M).as_quat()
def frame(d,n): d=unit(d);n=np.asarray(n,float);n=unit(n-d*n.dot(d));return np.stack([d,n,np.cross(d,n)],1)
def fro(a,b): a,b=unit(a),unit(b);c=np.cross(a,b);return ax(c,np.arctan2(np.linalg.norm(c),a.dot(b))) if np.linalg.norm(c)>1e-7 else np.array([0,0,0,1.])
def slerp(a,b,k):
    d=a.dot(b);b=b if d>=0 else -b;d=min(1,abs(d));t=np.arccos(d)
    return unit(a+(b-a)*k) if t<1e-4 else (np.sin((1-k)*t)*a+np.sin(k*t)*b)/np.sin(t)
def part(q,k): return slerp(np.array([0,0,0,1.]),q,k)
LAST={}
soft=lambda a,m=95:m*np.tanh(a/m)
def follow(k,a):
    """Turns past half a round go on, they do not jump to the other side."""
    if k in LAST: a+=360*round((LAST[k]-a)/360)
    LAST[k]=a;return a
def twist(q,d):
    """How far q turns about d (degrees)."""
    q=q*(1 if q[3]>=0 else -1);return (np.degrees(2*np.arctan2(q[:3].dot(d),q[3]))+180)%360-180
LEN=lambda a,b:np.linalg.norm(J[B[a]]-J[B[b]])
N=len(NAME)
def solve(c):
    """c: hip, turn, back, look; for each side (0 left, 1 right): hand, elbow, F, N, grip, wrist, curl, ball, foot, flat, knee; jaw."""
    G=np.zeros((N,4));G[:,3]=1;P=np.zeros((N,3));done=set()
    def put(b,q): i=B[b];G[i]=q;p=PAR[i];P[i]=c['hip'] if p<0 else P[p]+rot(G[p],J[i]-J[p])
    put('Hips',eul(*c['turn']));q=G[0]
    for b,k in(('Spine',.30),('Spine1',.35),('Chest',.35)): q=qm(q,eul(*(np.asarray(c['back'],float)*k)));put(b,q)
    H=eul(*c['look']);put('Neck',slerp(q,H,.5));put('Head',H);put('Jaw',qm(H,ax([1,0,0],np.radians(c['jaw']))))
    ch=G[B['Chest']]
    for s,S in((0,'L'),(1,'R')):
        sg=1 if s else -1;X=np.array([sg,0,0.])
        g=reach(c['hand'][s],sg);sh=P[B['Chest']]+rot(ch,J[B[S+'Arm']]-J[B['Chest']])
        f=fro(rot(ch,X),g-sh);an=2*np.degrees(np.arccos(np.clip(f[3],-1,1)));cl=qm(ax(f[:3],np.radians(34*(1-np.exp(-an*.42/34)))),ch) if an>.5 else ch;put(S+'Clav',cl)
        put(S+'Arm',cl);A=P[B[S+'Arm']].copy();l1,l2=LEN(S+'Arm',S+'Fore'),LEN(S+'Fore',S+'Hand')
        def two(A,goal,pole,l1,l2,most,w=.92):
            v=goal-A;far=np.linalg.norm(v);e=v/max(far,1e-9);top=(l1+l2)*most
            if far>top*w: far=top-(top-top*w)*np.exp(-(far-top*w)/(top*(1-w)))
            far=max(far,abs(l1-l2)+2.2);x=(far*far+l1*l1-l2*l2)/(2*far);y=np.sqrt(max(1e-6,l1*l1-x*x));n=np.asarray(pole,float);n=unit(n-e*n.dot(e));return A+e*x+n*y,A+e*far
        mid,end=two(A,g,c['elbow'][s],l1,l2,.99);u1,u2=unit(mid-A),unit(end-mid)
        r1,r2=unit(J[B[S+'Fore']]-J[B[S+'Arm']]),unit(J[B[S+'Hand']]-J[B[S+'Fore']]);bd=u2-u1*u2.dot(u1);qa=m2q(frame(u1,bd)@frame(r1,[0,0,1]).T);qf=m2q(frame(u2,-(u1-u2*u1.dot(u2)))@frame(r2,[0,0,1]).T);put(S+'Arm',qa);put(S+'Fore',qf)
        f0,n0,x0=HR[s];free=qm(qf,ax(x0,np.radians(c['wrist'][s])))
        hq=m2q(frame(c['F'][s],c['N'][s])@frame(f0,n0).T);h=slerp(free,hq,c['grip'][s]);put(S+'Hand',h)
        rf=qm(cl,fro(r1,unit([sg*.55,-.35,.75])));sw=qm(fro(rot(rf,r1),u1),rf);put(S+'ArmTwist',qm(ax(u1,np.radians(-.7*soft(follow(S+'a',twist(qm(qa,con(sw)),u1))))),qa))
        rel=qm(con(qf),h);put(S+'ForeTwist',qm(qf,ax(r2,np.radians(.72*soft(follow(S+'f',twist(rel,r2)),150)))))
        cu=np.radians(c['curl'][s])
        for i,k in enumerate(FG):
            if k=='Thumb': tx=ax(unit(x0+f0*.9*sg*(-1)*0+n0*0),cu*.30);q0=qm(h,tx);put(S+'Thumb1',q0);put(S+'Thumb2',qm(q0,ax(x0,cu*.55)))
            else: sp=ax(n0,np.radians((2.5-i)*c['open'][s]*sg*3));q0=qm(h,qm(sp,ax(x0,cu*.8)));put(S+k+'1',q0);put(S+k+'2',qm(q0,ax(x0,cu*1.05)))
        # the leg
        put(S+'UpLeg',G[0]);A=P[B[S+'UpLeg']].copy();fq=eul(*c['foot'][s]);ankle=np.asarray(c['ball'][s],float)-rot(fq,J[B[S+'Toe']]-J[B[S+'Foot']]);l1,l2=LEN(S+'UpLeg',S+'Leg'),LEN(S+'Leg',S+'Foot')
        mid,end=two(A,ankle,c['knee'][s],l1,l2,.997,.985);u1,u2=unit(mid-A),unit(end-mid);r1,r2=unit(J[B[S+'Leg']]-J[B[S+'UpLeg']]),unit(J[B[S+'Foot']]-J[B[S+'Leg']]);qa=m2q(frame(u1,u2-u1*u2.dot(u1))@frame(r1,[0,0,-1]).T);qf=m2q(frame(u2,-(u1-u2*u1.dot(u2)))@frame(r2,[0,0,-1]).T)
        put(S+'UpLeg',qa);put(S+'Leg',qf);put(S+'Foot',fq);rf=qm(G[0],fro(r1,unit([sg*.25,-.45,.85])));sw=qm(fro(rot(rf,r1),u1),rf);put(S+'LegTwist',qm(ax(u1,np.radians(-.7*soft(follow(S+'l',twist(qm(qa,con(sw)),u1))))),qa))
        p,y,r=c['foot'][s];put(S+'Toe',eul(p*(1-c['flat'][s]),y,r*(1-c['flat'][s])))
        c.setdefault('miss',{})[S]=(np.linalg.norm(P[B[S+'Hand']]-g),np.linalg.norm(end-ankle))
    return G,P
def reach(g,sg):
    """The moves were written for shorter arms: a hand in the air goes further from his shoulder, one that works on the ground or before his chest stays where it is."""
    from rig import LONG
    g=np.array(g,float);o=np.array([sg*8.,49.,0.]);k=(LONG-1)*sst(g[1],5,20);d=(g-o)*k
    d[0]*=.35 if g[0]*sg>8 else 0
    if g[1]>44: d*=.6
    return g+d
def local(G):
    q=G.copy()
    for i in range(1,N): q[i]=qm(con(G[PAR[i]]),G[i])
    return q
def fk(q,hip):
    G=np.zeros((N,4));P=np.zeros((N,3))
    for i in range(N):
        p=PAR[i]
        if p<0: G[i]=q[i];P[i]=hip
        else: G[i]=qm(G[p],q[i]);P[i]=P[p]+rot(G[p],J[i]-J[p])
    return G,P
def mats(G): return np.stack([rot(G,e) for e in np.eye(3)],-1)
def skin(V,G,P):
    M=mats(G);w=V['w']/255.;b=V['b'];v=V['v'].astype(float);o=np.zeros_like(v);n=np.zeros_like(v)
    for k in range(4): i=b[:,k];o+=w[:,k:k+1]*(np.einsum('nij,nj->ni',M[i],v-J[i])+P[i]);n+=w[:,k:k+1]*np.einsum('nij,nj->ni',M[i],V['n'].astype(float))
    return o,n/np.maximum(np.linalg.norm(n,axis=1,keepdims=True),1e-9)
