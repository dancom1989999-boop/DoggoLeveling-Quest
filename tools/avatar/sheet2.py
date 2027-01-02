# look at the new ones: python3 sheet2.py hair|extra|body out.png names...
from v0 import *
import sys
kind,out=sys.argv[1:3]; only=sys.argv[3:]; WH=pickle.load(open({'hair':'hairs.pkl','extra':'extras.pkl','body':'bodies.pkl'}[kind],'rb')); L=only or list(WH)[-8:]
sc,c=scene(); sc.cycles.samples=24; n=len(L)
for i,g in enumerate(L):
    for r,(yaw,z) in enumerate(((.5,0),(2.6 if kind!='extra' else 1.5,-.62))):
        l=(i*.48,0,z); put(sc,D['AnimeHead'],[material('h',H%1,rough=1)],l,yaw)
        if kind!='body': torso(sc,l,yaw)
        if kind=='hair': put(sc,WH[g],[material('r',None,(.34,.20,.11),rough=.5)],l,yaw)
        elif kind=='extra': put(sc,D['LeviHair'],[material('r',None,(.10,.07,.05),rough=.5)],l,yaw); put(sc,WH[g],[material('b','/root/av/tex/extra_%s.png'%g.replace(' ','_').lower(),rough=.7)],l,yaw)
        else: put(sc,WH[g],[material('b','/root/av/tex/body_%s.png'%g.replace(' ','_').lower(),rough=.85)],l,yaw,scale=1.25,off=(0,-.53,-.1))
shot(sc,c,((n-1)*.24,-10,-.33),((n-1)*.24,0,-.33),max(700,n*200),800,out,ortho=max(1.5,n*.49) if n*200>800 else 1.45)
