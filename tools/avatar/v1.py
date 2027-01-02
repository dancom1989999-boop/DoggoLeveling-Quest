from v0 import *
import sys
W=pickle.load(open('/root/av/hairs.pkl','rb')); names=[x for x in sys.argv[1:] if x!='T'] or list(W); names=[n for n in W if n.split()[0] in [x.split()[0] for x in names]]
sc,c=scene(); k=len(names); cols=min(2,k); rw=(k+cols-1)//cols
for i,n in enumerate(names):
    x=(i%cols)*1.14+.08; z=-(i//cols)*.62
    for j,(yaw,dx) in enumerate(((0.35,0),(1.57,.38),(2.7,.76))):
        l=(x+dx,0,z); put(sc,D['AnimeHead'],[material('h',H%1,rough=1)],l,yaw); (torso(sc,l,yaw) if (i//cols)==rw-1 or 'T' in sys.argv else 0); put(sc,W[n],[material('r',None,[(.2,.1,0),(.62,.5,.28),(.12,.12,.13),(.45,.18,.08)][i%4],rough=.5)],l,yaw)
w=cols*1.14; shot(sc,c,(w/2-.19,-10,-.31*(rw-1)+.03+.0),(w/2-.19,0,-.31*(rw-1)+.03+.0),1700,int(1700*rw*.62/w),'/tmp/ui/hairs.png',ortho=w)
