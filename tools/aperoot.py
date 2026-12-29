# How Unity plays a humanoid move: what of it moves the body along the ground and what stays in the pose (from the settings of each clip).
import sys; sys.path.insert(0,'/root'); from beastanim import *; from beastview import MAP,world,skin
def qy(q): r=np.array([0,q[1],0,q[3]]); return r/np.linalg.norm(r)
def yaw(q): return np.degrees(2*np.arctan2(q[1],q[3]))
C={}; [C.setdefault(c['m_Name'],c) for c in B['clips']]
def mirrored(g):
    def h(k):
        if 42<=k<63: return g(k) if (k-42) in(0,3,6,9,12,15,17,19) else -g(k)
        if 63<=k<79: return g(k+8 if k<71 else k-8)
        if 79<=k<97: return g(k+9 if k<88 else k-9)
        if 97<=k<137: return g(k+20 if k<117 else k-20)
        return -g(k) if k in(7,11,12) else g(k)
    return h
def bake(name,mi,FPS=30):
    c=C[name]; m=c['m_MuscleClip']; f=curves(c); ia=m['m_IndexArray']; e=m['m_StopTime']; n=int(round(e*FPS))+1
    baked,keep=m['m_LoopBlendOrientation'],m['m_KeepOriginalOrientation']; out=[]; D=np.zeros(3); last=None; q0=None
    for i in range(n):
        g=muscles(f(min(i/FPS,e)),ia); g=mirrored(g) if mi else g; q,p,R=solve(g); T=np.array([g(7),g(8),g(9)])*SCALE; Q=np.array([g(10),g(11),g(12),g(13)]); Q/=np.linalg.norm(Q)
        y=qy(Q); q0=y if q0 is None else q0
        turn=qc(y) if not baked and not keep else qm(q0,qc(y)) if not baked else qc(q0) if not keep else np.array([0,0,0,1.])      # what the pose is turned by
        if last is not None: D=D+rot(turn,np.array([T[0]-last[0],0,T[2]-last[2]]))
        last=T; hip=rot(turn,p-np.array([T[0],0,T[2]])); out.append((q,hip,qm(turn,R),D.copy()))
    return out,e
if __name__=='__main__':
    for name,mi in [('Idle',0),('Stand',0),('BeastWalk',0),('Injured Leg Walk',0),('Injured Leg Walk',1),('Injured Arm Walk',0),('AttackGround',0),('AttackMelee',0),('Hard Landing',0),('Pitch',0),('Fall',0),('Back Stand Up',0),('EyeHit',0),('Killed',0)]:
        o,e=bake(name,mi,10); foot=[];arm=[];body=[]
        for q,h,R,D in o:
            W=world(q,h,R); L={s['name']:skin(s,W)[:,1].min() for s in B['skins'] if s['skinned']}; foot.append(min(L['Left Leg'],L['Right Leg'])); arm.append(min(L['Left Arm'],L['Right Arm'])); body.append(L['Beast'])
        print('%-17s %d %.2fs root %6.1f %6.1f  feet %5.1f..%5.1f  hands %5.1f..%5.1f body low %5.1f'%(name,mi,e,o[-1][3][0],o[-1][3][2],min(foot),max(foot),min(arm),max(arm),min(body)))
