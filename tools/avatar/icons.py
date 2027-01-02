# A small picture of everything in the customize menu.
from v0 import *
from PIL import Image
import numpy as np
WH=pickle.load(open('/root/av/hairs.pkl','rb')); EX=pickle.load(open('/root/av/extras.pkl','rb')); BO=pickle.load(open('/root/av/bodies.pkl','rb')); SH=pickle.load(open('/root/av/shell.pkl','rb'))
import os; os.makedirs('ico',exist_ok=True); GAME=[None,'ErenHair','LeviHair','LongHair']; EY=['Round','Sharp','Sleepy','Cat','Bright','Star','Smile','Hollow','Fierce','Heart','Spiral','Teary','Small','Rings','Cross','Tired']; MK=['Scar','Scratches','Freckles','Shifter marks','War paint','Plasters','Stubble','Battle worn','Blush','Whiskers','Cracks','Eye black','Skull','Star mark','Mole','Goatee']
def one(name,f,eye,at,ortho):
    sc,c=scene(); sc.render.film_transparent=True; sc.render.image_settings.color_mode='RGBA'; sc.cycles.samples=20; f(sc); shot(sc,c,eye,at,204,204,'/root/av/ico/%s.png'%name,ortho=ortho)
head=lambda sc,e=1,yaw=.45:put(sc,D['AnimeHead'],[material('h',H%e if isinstance(e,int) else '/root/av/eyes/%s.png'%e,rough=1)],(0,0,0),yaw)
def hair(sc,m,yaw=.45): put(sc,m,[material('r',None,(.34,.22,.13),rough=.5)],(0,0,0),yaw)
def decal(sc,n):
    m=material('d','/root/av/eyes/m_%s.png'%n,rough=1); nt=m.node_tree; b=nt.nodes['Principled BSDF']; t=[x for x in nt.nodes if x.type=='TEX_IMAGE'][0]; nt.links.new(t.outputs[1],b.inputs['Alpha']); put(sc,SH,[m],(0,0,0),.45)
i=0
for g in GAME+list(WH):
    def f(sc): head(sc); (hair(sc,D[g] if g in D else WH[g],.75) if g else 0)
    def f(sc,g=g): put(sc,D['AnimeHead'],[material('h',H%1,rough=1)],(0,0,0),.6); (hair(sc,D[g] if g in D else WH[g],.6) if g else 0)
    lo=g in('Long straight','Braids','Twin tails','Low tail'); one('h%d'%i,f,(0,-5,.05-(.05 if lo else -.01)),(0,0,.05-(.05 if lo else -.01)),.50 if lo else .46 if g in('Afro','Mohawk','Topknot') else .40); i+=1
mats=dict(EyePatch=[(.04,)*3],Goggles=[(.8,)*3,(0,)*3,(.2,.1,0),(.25,)*3],TitanEyes=[(.31,.13,.09)])
for i,g in enumerate([None,'EyePatch','Goggles','TitanEyes']+list(EX)):
    def f(sc):
        head(sc); 
        if g in mats: put(sc,D[g],[material('p',None,c) for c in mats[g]],(0,0,0),.45)
        elif g: put(sc,EX[g],[material('b','/root/av/tex/extra_%s.png'%g.replace(' ','_').lower(),rough=.7)],(0,0,0),.45)
    hi=.09 if g in('Halo','Horns','Dog ears','Cat ears','Crown','Beanie','Straw hat') else .13 if g in('Bunny ears','Antlers','Top hat') else .04; one('a%d'%i,f,(0,-5,hi),(0,0,hi),{.04:.34,.09:.44,.13:.54}[hi])
for i,g in enumerate([None]+MK): one('m%d'%i,lambda sc:(head(sc),decal(sc,g) if g else 0),(0,-5,.01),(0,0,.01),.25)
for i,g in enumerate([None]+list(BO)):
    def f(sc):
        head(sc)
        if g: put(sc,BO[g],[material('b','/root/av/tex/body_%s.png'%g.replace(' ','_').lower(),rough=.85)],(0,0,0),.3,scale=1.25,off=(0,-.53,-.1))
        else: torso(sc,(0,0,0),.3)
    one('b%d'%i,f,(0,-5,-.24),(0,0,-.24),.60)
for i in range(20):
    a=Image.open(H%i if i<4 else 'eyes/%s.png'%EY[i-4]).convert('RGB').crop((215,255,915,955)).resize((204,204),Image.LANCZOS).convert('RGBA'); a.save('ico/e%d.png'%i)
sheet=Image.new('RGBA',(2048,2048)); k=0; where={}; cell=lambda k:(round(k%10*204.8),round(k//10*204.8))
for c,n in(('h',20),('e',20),('a',25),('m',17),('b',15)):
    where[c]=k
    for i in range(n): sheet.paste(Image.open('ico/%s%d.png'%(c,i)).convert('RGBA'),cell(k)); k+=1
d=Image.new('RGBA',(204,204)); import PIL.ImageDraw as ID; ID.Draw(d).ellipse((22,22,182,182),fill=(255,)*4); sheet.paste(d,cell(k)); where['dot']=k; print(where,k); sheet.save('tex/avatar_icons.png')
