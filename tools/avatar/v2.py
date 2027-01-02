from v0 import *
B_=pickle.load(open('/root/av/bodies.pkl','rb')); WH=pickle.load(open('/root/av/hairs.pkl','rb')); sc,c=scene(); nm=list(B_); hs=list(WH)
for i,n in enumerate(nm):
    x=(i%4)*.56; z=-(i//4)*1.72
    for j,yaw in enumerate((.35,2.7)):
        l=(x,0,z-.86*j); put(sc,D['AnimeHead'],[material('h','/root/av/eyes/%s.png'%['Round','Sharp','Sleepy','Cat','Bright','Star','Smile'][i],rough=1)],l,yaw); put(sc,WH[hs[i%8]],[material('r',None,[(.2,.1,0),(.62,.5,.28),(.12,.12,.13),(.45,.18,.08)][i%4],rough=.5)],l,yaw); put(sc,B_[n],[material('b','/root/av/tex/body_%s.png'%n.replace(' ','_').lower(),rough=.85)],l,yaw,scale=1.25,off=(0,-.53,-.1))
shot(sc,c,(.84,-10,-1.50),(.84,0,-1.50),1500,2300,'/tmp/ui/bodies.png',ortho=3.5)
