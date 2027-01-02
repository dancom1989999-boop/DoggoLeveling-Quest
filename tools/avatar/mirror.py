# The frame around the mirror of the customize menu, and its feet where no wall is behind it. The glass is 1 x 1, its middle is 0, it looks to +z.
from wearable import *
from PIL import Image
X,Y,Z=np.eye(3); wood=(.30,.19,.12); lite=(.44,.29,.18); br=(.78,.62,.32); dk=(.20,.13,.09)
def bar(w,a,b,prof,c):      # a moulding from a to b: prof = (away from the glass, height) pairs; its ends are cut at 45 degrees
    a,b=np.array(a,float),np.array(b,float); d=nrm(b-a); out=np.array([-d[1],d[0],0]); G=[]
    for o,h in prof: G.append([a+out*o-d*o+Z*h,b+out*o+d*o+Z*h])
    G=np.array(G); k=len(prof); V=G.reshape(-1,3); w.add(V,[[2*i,2*i+2,2*i+3,2*i+1] for i in range(k-1)],c,0,False)
def frame():
    w=W(); h=.5; C=[(-h,-h),(-h,h),(h,h),(h,-h)]; P=[(*c,0) for c in C]
    for i in range(4):
        a,b=P[i],P[(i+1)%4]
        bar(w,a,b,[(0,-.030),(0,-.018),(.006,-.013),(.011,-.018)],br); bar(w,a,b,[(.011,-.018),(.020,-.013),(.038,-.013),(.046,-.020)],lite); bar(w,a,b,[(.046,-.020),(.050,-.024),(.060,-.024),(.066,-.034),(.066,-.070),(-.01,-.070)],wood)
    for x,y in C: s=np.array([np.sign(x),np.sign(y),0]); w.ball(np.array([x,y,-.014])+s*.030,.011,br,(1,1,.55),12,6)
    w.add([(-h,-h,-.022),(h,-h,-.022),(h,h,-.022),(-h,h,-.022)],[[0,1,2,3]],(.35,.40,.44),0,False)
    w.add([(-.56,-.56,-.069),(.56,-.56,-.069),(.56,.56,-.069),(-.56,.56,-.069)],[[3,2,1,0]],dk,0,False)      # its back
    return w
def feet(H=.853):      # from under the frame to the ground
    w=W(); b=-.5-.066
    for s in(-1,1):
        x=s*.44; w.box([x,(b+.25-H)/2,-.095],X,Y,Z,.022,(b+.25+H)/2,.030,wood); w.box([x,-H+.030,-.070],X,Z,Y,.030,.215,.030,dk) ; w.box([x,-H+.0,-.070],X,Z,Y,.036,.235,.028,wood)
        for e in(-1,1): w.ball([x,-H+.040,-.070+e*.205],.020,br,(1,1,1),10,6)
        w.ball([x,b+.262,-.080],.020,br,(1,.8,1),10,6)
    w.box([0,-H+.13,-.088],X,Y,Z,.42,.020,.018,lite); return w
if __name__=='__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True); w=frame(); w2=feet(); k=w.k; both={}
    # one picture for both: built as one, then parted by height and depth
    W3=W(); n0=0
    for q in(w,w2):
        keys=list(q.cols); base=W3.k
        for v in q.v: W3.v.append(v)
        for f,m,s in zip(q.f,q.m,q.sm): W3.f.append([i+base for i in f]); W3.m.append(W3.mat(*keys[m])); W3.sm.append(s)
        W3.k+=q.k
        if q is w: n0=len(w.f)
    r=build(W3,'mirror',1024); T=r['tris'][0]; c=r['v'][T].mean(1); foot=(r['v'][T][:,:,2].max(1)<-.045)&(np.abs(c[:,0])<.49)&(c[:,1]<-.3)|(c[:,1]<-.57)
    im=np.array(Image.open('/root/av/tex/mirror.png').convert('RGB')).astype(float)/255; S=len(im)      # the glass is painted: dull, with a shine across it
    gl=(np.abs(r['v'][T][:,:,2]+.022)<1e-4).all(1); I=np.unique(T[gl]); uv=r['uv'][I]; A=np.linalg.lstsq(np.c_[uv,np.ones(len(uv))],r['v'][I][:,:2],rcond=None)[0]; yy,xx=np.mgrid[0:S,0:S]; q=np.stack([(xx+.5)/S,1-(yy+.5)/S,np.ones((S,S))],-1)@A; e=4/S*(np.ptp(r['v'][I][:,0])/max(np.ptp(uv[:,0]),1e-6)); ins=(np.abs(q)<.5+e).all(-1); t=(q[...,0]*.8+q[...,1]+.9)
    g=sum(k*np.exp(-((t-m)/s_)**2) for m,s_,k in((.52,.06,.20),(.72,.025,.12),(1.22,.10,.12),(1.44,.02,.07))); rim=np.clip((.5-np.abs(q).max(-1))/.05,0,1); b=(.30+.14*(q[...,1]+.5)+g)*(.55+.45*rim**.7); im=np.where(ins[...,None],np.stack([b*.84,b*.94,b],-1),im); Image.fromarray((np.clip(im,0,1)*255).astype('u1')).save('/root/av/tex/mirror.png')
    def part(t):
        u,inv=np.unique(t,return_inverse=True); return dict(v=r['v'][u],n=r['n'][u],uv=r['uv'][u],tris=[inv.reshape(-1,3)])
    both={'frame':part(T[~foot]),'feet':part(T[foot])}; print({k:(len(v['v']),len(v['tris'][0]),v['v'].min(0).round(2),v['v'].max(0).round(2)) for k,v in both.items()}); pickle.dump(both,open('/root/av/mirror.pkl','wb'))
    from v0 import *
    sc,c=scene(); sc.cycles.samples=32; m=material('b','/root/av/tex/mirror.png',rough=.6)
    for i,y in enumerate((0,.5)):
        put(sc,both['frame'],[m],(i*1.5,0,0),y)
        if 1: put(sc,both['feet'],[m],(i*1.5,0,0),y)
    shot(sc,c,(.75,-10,-.15),(.75,0,-.15),1100,600,'/tmp/ui/mir.png',ortho=2.9)
