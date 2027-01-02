# what the headset gets: the lighter shapes out of its avatar.pak
from v0 import *
import struct,sys
b=open('/root/x/quest/src/avatar.pak','rb').read(); nh,nx,nb,ne,es=struct.unpack('<5i',b[4:24]); o=24; M=[]
for i in range(nh+nx+nb+1):
    n,m=struct.unpack('<2i',b[o:o+8]); o+=8; r=np.frombuffer(b,dtype=[('v','<f4',3),('n','i1',4),('uv','<f4',2)],count=n,offset=o); o+=n*24; f=np.frombuffer(b,'<u2',m,o); o+=(m+m%2)*2; M.append(dict(v=r['v'].astype(float),n=r['n'][:,:3]/127.,uv=r['uv'].astype(float),tris=[f.reshape(-1,3).astype(int)]))
sc,c=scene(); sc.cycles.samples=20; X=list(pickle.load(open('extras.pkl','rb'))); BO=list(pickle.load(open('bodies.pkl','rb')))
L=[('h',i) for i in range(8,16)]+[('x',i) for i in(8,9,10,12,16,17,18,20)]+[('b',i) for i in range(7,14)]
for q,(k,i) in enumerate(L):
    l=((q%8)*.48,0,-(q//8)*.62); put(sc,D['AnimeHead'],[material('h',H%1,rough=1)],l,.5)
    if k=='h': put(sc,M[i],[material('r',None,(.34,.20,.11),rough=.5)],l,.5)
    elif k=='x': put(sc,M[nh+i],[material('b','/root/av/tex/extra_%s.png'%X[i].replace(' ','_').lower(),rough=.7)],l,.5)
    else: put(sc,M[nh+nx+i],[material('b','/root/av/tex/body_%s.png'%BO[i].replace(' ','_').lower(),rough=.85)],l,.5,scale=1.25,off=(0,-.53,-.1))
shot(sc,c,(1.68,-10,-.72),(1.68,0,-.72),1500,800,'/tmp/ui/q.png',ortho=4)
