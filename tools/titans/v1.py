import sys; sys.path.insert(0,'/root/tt'); from view import *
q=pickle.load(open(sys.argv[1] if len(sys.argv)>1 else '/root/tt/done.pkl','rb')); sc,c=scene(); tri=q['tri']; mi=q['m']; O='/root/tt/out/'
M=lambda f,h,b='body':[material('h',O+'titan_hair.png',h,O+'titan_hair_n.png',.55),material('s',O+'titan_%s.png'%b,(1,)*3,O+'titan_%s_n.png'%b,.62),material('f',O+'titan_face%d.png'%f,(1,)*3,O+'titan_face%d_n.png'%f,.55)]
K=[(0,0,0),(90,0,50),(0,100,100),(50,50,0)]; cols=[(.36,.25,.14),(.5,.4,.2),(.1,.09,.08),(.7,.55,.3)]
def nn(v):
    t=tri; n=np.cross(v[t[:,1]]-v[t[:,0]],v[t[:,2]]-v[t[:,0]]); o=np.zeros_like(v); [np.add.at(o,t[:,i],n) for i in range(3)]; return o/np.maximum(np.linalg.norm(o,axis=1,keepdims=True),1e-12)
for i,k in enumerate(K):
    v=q['v']+q['sh']['Body']*k[0]/100+q['sh']['Hair']*k[1]/100+q['sh']['Head']*k[2]/100; N=nn(v)
    for y,z in((0,0),(math.pi,-8.4)): add(sc,v,tri,q['uv'],mi,M(i+1,cols[i],'fat' if k[0]>=40 else 'body'),(i*7.4,0,z),y,N)
shot(sc,c,(7.4,-60,-.4+4.2),(7.4,0,-.4+4.2),1500,760,'/tmp/ui/t0.png',ortho=23)
shot(sc,c,(.6,-3.2,7),(0,0,6.75),750,650,'/tmp/ui/t1.png'); shot(sc,c,(14.8+.3,-3.2,7.2),(14.8,0,6.9),750,650,'/tmp/ui/t2.png'); shot(sc,c,(3.0,-8,5.4),(0,0,4.2),750,800,'/tmp/ui/t3.png'); shot(sc,c,(7.4+2.2,-8,5.4),(7.4,0,4.5),750,800,'/tmp/ui/t5.png'); shot(sc,c,(7.4-2.2,-8,5.4-8.4),(7.4,0,4.5-8.4),750,800,'/tmp/ui/t6.png'); shot(sc,c,(1.5,-4.5,1.2),(0,0,1.0),750,800,'/tmp/ui/t4.png')
from PIL import Image
o=Image.new('RGB',(1500,3010)); [o.paste(Image.open('/tmp/ui/t%d.png'%i).convert('RGB'),p) for i,p in enumerate(((0,0),(0,760),(750,760),(0,1410),(750,1410),(0,2210),(750,2210)))]; o.save('/tmp/ui/all.png')
