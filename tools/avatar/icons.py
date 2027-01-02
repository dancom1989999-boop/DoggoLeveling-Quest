# A small picture of everything in the customize menu.
from v0 import *
from PIL import Image
import numpy as np
WH=pickle.load(open('/root/av/hairs.pkl','rb')); EX=pickle.load(open('/root/av/extras.pkl','rb')); BO=pickle.load(open('/root/av/bodies.pkl','rb')); SH=pickle.load(open('/root/av/shell.pkl','rb'))
import os; os.makedirs('ico',exist_ok=True); GAME=[None,'ErenHair','LeviHair','LongHair']; EY=['Round','Sharp','Sleepy','Cat','Bright','Star','Smile','Hollow']; MK=['Scar','Scratches','Freckles','Shifter marks','War paint','Plasters','Stubble','Battle worn']
def one(name,f,eye,at,ortho):
    sc,c=scene(); sc.render.film_transparent=True; sc.render.image_settings.color_mode='RGBA'; sc.cycles.samples=20; f(sc); shot(sc,c,eye,at,128,128,'/root/av/ico/%s.png'%name,ortho=ortho)
head=lambda sc,e=1,yaw=.45:put(sc,D['AnimeHead'],[material('h',H%e if isinstance(e,int) else '/root/av/eyes/%s.png'%e,rough=1)],(0,0,0),yaw)
def hair(sc,m,yaw=.45): put(sc,m,[material('r',None,(.34,.22,.13),rough=.5)],(0,0,0),yaw)
def decal(sc,n):
    m=material('d','/root/av/eyes/m_%s.png'%n,rough=1); nt=m.node_tree; b=nt.nodes['Principled BSDF']; t=[x for x in nt.nodes if x.type=='TEX_IMAGE'][0]; nt.links.new(t.outputs[1],b.inputs['Alpha']); put(sc,SH,[m],(0,0,0),.45)
i=0
for g in GAME+list(WH):
    def f(sc): head(sc); (hair(sc,D[g] if g in D else WH[g],.75) if g else 0)
    def f(sc,g=g): put(sc,D['AnimeHead'],[material('h',H%1,rough=1)],(0,0,0),.6); (hair(sc,D[g] if g in D else WH[g],.6) if g else 0)
    lo=g in('Long straight','Braids'); one('h%d'%i,f,(0,-5,.05-(.05 if lo else -.01)),(0,0,.05-(.05 if lo else -.01)),.50 if lo else .40); i+=1
mats=dict(EyePatch=[(.04,)*3],Goggles=[(.8,)*3,(0,)*3,(.2,.1,0),(.25,)*3],TitanEyes=[(.31,.13,.09)])
for i,g in enumerate([None,'EyePatch','Goggles','TitanEyes']+list(EX)):
    def f(sc):
        head(sc); 
        if g in mats: put(sc,D[g],[material('p',None,c) for c in mats[g]],(0,0,0),.45)
        elif g: put(sc,EX[g],[material('b','/root/av/tex/extra_%s.png'%g.replace(' ','_').lower(),rough=.7)],(0,0,0),.45)
    hi=g in('Halo','Horns','Dog ears'); one('a%d'%i,f,(0,-5,.09 if hi else .04),(0,0,.09 if hi else .04),.44 if hi else .34)
for i,g in enumerate([None]+MK): one('m%d'%i,lambda sc:(head(sc),decal(sc,g) if g else 0),(0,-5,.01),(0,0,.01),.25)
for i,g in enumerate([None]+list(BO)):
    def f(sc):
        head(sc)
        if g: put(sc,BO[g],[material('b','/root/av/tex/body_%s.png'%g.replace(' ','_').lower(),rough=.85)],(0,0,0),.3,scale=1.25,off=(0,-.53,-.1))
        else: torso(sc,(0,0,0),.3)
    one('b%d'%i,f,(0,-5,-.24),(0,0,-.24),.60)
for i in range(12):
    a=Image.open(H%i if i<4 else 'eyes/%s.png'%EY[i-4]).convert('RGB').crop((215,255,915,955)).resize((128,128),Image.LANCZOS).convert('RGBA'); a.save('ico/e%d.png'%i)
sheet=Image.new('RGBA',(1024,1024)); k=0; where={}
for c,n in(('h',12),('e',12),('a',12),('m',9),('b',8)):
    where[c]=k
    for i in range(n): sheet.paste(Image.open('ico/%s%d.png'%(c,i)).convert('RGBA'),((k%8)*128,(k//8)*128)); k+=1
d=Image.new('RGBA',(128,128)); import PIL.ImageDraw as ID; ID.Draw(d).ellipse((14,14,114,114),fill=(255,)*4); sheet.paste(d,((k%8)*128,(k//8)*128)); where['dot']=k; print(where,k); sheet.save('tex/avatar_icons.png')
