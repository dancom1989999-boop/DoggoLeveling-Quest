from v0 import *
B_=pickle.load(open('/root/av/extras.pkl','rb')); WH=pickle.load(open('/root/av/hairs.pkl','rb')); sc,c=scene(); hs=['Side part','Spiky','Curls','Ponytail','Long straight','Swept back','Braids','Bun']; ey=['Round','Sharp','Sleepy','Cat','Bright','Star','Smile','Hollow']; mk=['Freckles','Scar','Battle worn','','Scratches','Shifter marks','Plasters','Stubble']
shell=pickle.load(open('/root/av/shell.pkl','rb')) if __import__('os').path.exists('/root/av/shell.pkl') else None
def decal(name):
    m=material('d','/root/av/eyes/m_%s.png'%name,rough=1); nt=m.node_tree; b=nt.nodes['Principled BSDF']; t=[n for n in nt.nodes if n.type=='TEX_IMAGE'][0]; nt.links.new(t.outputs[1],b.inputs['Alpha']); return m
for i,n in enumerate(B_):
    x=(i%4)*.74; z=-(i//4)*.46
    for j,(yaw,dx) in enumerate(((.38,0),(2.5,.35))):
        l=(x+dx,0,z); put(sc,D['AnimeHead'],[material('h','/root/av/eyes/%s.png'%ey[i],rough=1)],l,yaw); put(sc,WH[hs[i]],[material('r',None,[(.2,.1,0),(.62,.5,.28),(.12,.12,.13),(.45,.18,.08)][(i*3)%4],rough=.5)],l,yaw); put(sc,B_[n],[material('b','/root/av/tex/extra_%s.png'%n.replace(' ','_').lower(),rough=.7)],l,yaw)
        if shell and mk[i]: put(sc,shell,[decal(mk[i])],l,yaw)
shot(sc,c,(1.29,-10,-.19),(1.29,0,-.19),1900,620,'/tmp/ui/extras.png',ortho=2.95)
