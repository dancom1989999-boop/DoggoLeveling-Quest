import sys; sys.path.insert(0,'/root/tt'); from view import *
D=pickle.load(open('/root/av/av.pkl','rb'))
H='/root/av/AnimeHead_Diffuse %d.png'
def put(sc,m,mats,loc,yaw=0,sm=True,scale=1.,off=(0,0,0)):
    t=np.concatenate(m['tris']); mi=np.concatenate([np.full(len(x),i) for i,x in enumerate(m['tris'])]); v=m['v']*scale+np.array(off); return add(sc,v,t,m['uv'][t],mi,mats,loc,yaw,m['n'])
def torso(sc,loc,yaw,a=(.03,.04,.07),b=(.37,.15,.04)): put(sc,D['Torso'],[material('m',None,a,rough=.9),material('j',None,b,rough=.9)],loc,yaw,scale=1.25,off=(0,-.53,-.1))
if __name__=='__main__':
    sc,c=scene(); hc=(.2,.1,0)
    for i,h in enumerate([None,'ErenHair','LeviHair','LongHair']):
        for r,(yaw,z) in enumerate(((0.35,0),(2.6,-.62))):
            l=(i*.5,0,z); put(sc,D['AnimeHead'],[material('h',H%i,rough=1)],l,yaw)
            if h: put(sc,D[h],[material('r',None,hc,rough=.5)],l,yaw)
            if i: torso(sc,l,yaw)
            if i==1: put(sc,D['EyePatch'],[material('p',None,(.04,)*3)],l,yaw)
            if i==2: put(sc,D['Goggles'],[material('a',None,(.8,)*3),material('g',None,(0,)*3),material('b',None,hc),material('d',None,(.25,)*3)],l,yaw)
    shot(sc,c,(.75,-10,-.4),(.75,0,-.4),1500,1000,'/tmp/ui/av0.png',ortho=2.1)
