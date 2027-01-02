# What can be painted on the face: seen from the front, in metres on the head of the game (x+ = his left).
from eyes import *
import numpy as np
rg=np.random.default_rng(3); X0,X1,Y0,Y1=-.125,.125,-.120,.130; R=S/(X1-X0)/K
def q(x,y): return ((x-X0)*R,(Y1-y)*R)
class Mark:
    def __init__(s): s.im=Image.new('RGBA',(S,S),(0,0,0,0))
    def layer(s,f,c,a=255,blur=0,rough=0):
        m=Image.new('L',(S,S)); f(ImageDraw.Draw(m)); 
        if blur: m=m.filter(ImageFilter.GaussianBlur(blur*R*K))
        m=np.asarray(m,np.float32)*a/255
        if rough: n=np.asarray(Image.fromarray((rg.random((rough,rough))*255).astype('u1')).resize((S,S),Image.BICUBIC),np.float32)/255; n2=np.asarray(Image.fromarray((rg.random((rough*4,rough*4))*255).astype('u1')).resize((S,S),Image.BICUBIC),np.float32)/255; m=m*np.clip((.65*n+.35*n2-.24)*6,0,1)
        d=np.asarray(s.im,np.float32).copy(); A=m[...,None]/255; B=d[...,3:]/255; O=A+B*(1-A); d[...,:3]=np.where(O>0,(np.array(c,np.float32)*A+d[...,:3]*B*(1-A))/np.maximum(O,1e-5),np.array(c,np.float32)); d[...,3:]=O*255; s.im=Image.fromarray(np.clip(d,0,255).astype('u1'),'RGBA')
    def line(s,P,w,c,a=255,blur=0,rough=0): s.layer(lambda d:stroke(d,[q(*p) for p in P],[x*R for x in w],255),c,a,blur,rough)
    def area(s,P,c,a=255,blur=0,rough=0,smooth=True): s.layer(lambda d:poly(d,sp([q(*p) for p in P+P[:1]]) if smooth else [q(*p) for p in P],255),c,a,blur,rough)
    def dots(s,L,c,a=255,blur=0): s.layer(lambda d:[d.ellipse([(q(x,y)[0]-r*R)*K,(q(x,y)[1]-r*R)*K,(q(x,y)[0]+r*R)*K,(q(x,y)[1]+r*R)*K],fill=int(v)) for x,y,r,v in L],c,a,blur)
    def save(s,n):
        im=s.im.resize((1024,1024),Image.LANCZOS); im.save('eyes/m_%s.png'%n); return im
def scar(m,P,w=.0042):
    m.line(P,[0,w*2.0,w*2.4,w*1.8,0],(196,128,104),150,.0010); m.line(P,[0,w*.9,w*1.1,w*.8,0],(150,74,62),235); m.line([(x+.0008,y+.0006) for x,y in P],[0,w*.3,w*.4,w*.3,0],(236,190,166),220)
def skin_scratch(m,P,w): m.line(P,[0,w*1.9,w*1.9,0],(206,120,98),130,.0008); m.line(P,[0,w,w,0],(146,44,40),235)
M={}
m=Mark(); scar(m,[(.036,.098),(.044,.066),(.050,.040)]); scar(m,[(.053,.006),(.058,-.020),(.068,-.050)]); 
for t in(.3,.62): pass
M['Scar']=m
m=Mark()
for i in range(3): skin_scratch(m,[(-.030-.006*i,.000-.012*i),(-.052-.005*i,-.010-.011*i),(-.078-.003*i,-.013-.012*i)],.0024)
skin_scratch(m,[(.020,.083),(.034,.080),(.046,.074)],.0020); skin_scratch(m,[(.030,-.066),(.038,-.058),(.043,-.046)],.0018); M['Scratches']=m
m=Mark(); L=[]
for i in range(46):
    sd=-1 if i%2 else 1; x=sd*abs(rg.normal(.038,.017)); y=rg.normal(-.012-abs(x)*.03,.0085); L.append((x,y,rg.uniform(.0009,.0019),rg.uniform(120,230)))
for i in range(9): L.append((rg.normal(0,.008),rg.normal(-.004,.006),rg.uniform(.0008,.0014),170))
m.dots(L,(158,98,62),210,.00035); M['Freckles']=m
m=Mark()
for s_ in(-1,1):
    for P,w in(([(.022,.000),(.030,-.012),(.044,-.018),(.062,-.015),(.084,-.004)],.0040),([(.034,-.019),(.040,-.030),(.044,-.046)],.0030),([(.052,-.020),(.060,-.034),(.064,-.052)],.0030),([(.070,-.015),(.079,-.028),(.082,-.042)],.0026)):
        P=[(s_*x,y) for x,y in P]; m.line(P,[0,w*2.1,w*2.4,w*1.9,0],(190,92,76),120,.0010); m.line(P,[0,w,w*1.15,w*.9,0],(122,40,38),240)
M['Shifter marks']=m
m=Mark(); red=(150,34,30)
for s_ in(-1,1):
    for i in range(2): P=[(s_*.026,-.016-.0125*i),(s_*.052,-.014-.0135*i),(s_*.086,-.004-.016*i)]; m.line(P,[.0068,.0082,.0066],red,238,.0002,70)
m.area([(-.006,.112),(.006,.112),(.005,.060),(0,.046),(-.005,.060)],red,238,.0002,70,False); m.line([(0,-.064),(0,-.078),(0,-.092)],[.007,.0074,.005],red,238,.0002,70); M['War paint']=m
m=Mark()
def plaster(c,a,l,w):
    t=np.array([math.cos(a),math.sin(a)]); n=np.array([-t[1],t[0]]); f=lambda u,v:tuple(np.array(c)+t*u*l+n*v*w); ang=np.linspace(0,2*math.pi,48); P=[f(np.sign(math.cos(x))*abs(math.cos(x))**.35,np.sign(math.sin(x))*abs(math.sin(x))**.6) for x in ang[:-1]]
    m.area([(x+.0006,y-.0012) for x,y in P],(120,84,64),110,.0010); m.area(P,(232,202,164),255); m.area([f(u,v) for u,v in((-.38,-.98),(.38,-.98),(.38,.98),(-.38,.98))],(248,230,202),255,0,0,False)
    m.dots([(*f(u*.68+du,v),.0006,200) for u in(-1,1) for du in(-.12,0,.12) for v in(-.5,0,.5)],(176,142,108),220)
plaster((0,-.004),0,.021,.0062); plaster((.062,-.026),.5,.017,.0058); skin_scratch(m,[(-.040,-.024),(-.054,-.030),(-.064,-.028)],.0018); M['Plasters']=m
m=Mark(); L=[]; 
def beard(x,y): a=abs(x); jaw=-.062+.030*min(1,(a/.075)**2); low=y<jaw+.020*(a<.03) ; must=a<.030 and -.046<y<-.032; side=a>.055 and y<-.030+(a-.055)*.55; return low or must or side
def inb(x,y): return beard(x,y) and not(abs(x)<.026 and -.058<y<-.046)
shade=np.zeros((256,256),'u1')
for i in range(256):
    for j in range(256): x=X0+(X1-X0)*(j+.5)/256; y=Y1-(Y1-Y0)*(i+.5)/256; shade[i,j]=255 if inb(x,y) else 0
sh_=Image.fromarray(shade).resize((S,S),Image.BICUBIC)
m.layer(lambda d:d.bitmap((0,0),sh_,fill=255),(84,62,54),74,.0036)
H_=[]
while len(H_)<2600:
    x,y=rg.uniform(-.1,.1),rg.uniform(-.115,-.0)
    if inb(x+rg.normal(0,.002),y+rg.normal(0,.002)): H_.append((x,y))
m.layer(lambda d:[stroke(d,[q(x,y),q(x+x*.03+rg.normal(0,.0004),y-rg.uniform(.0014,.0026))],[.00075*R,.0003*R],255) for x,y in H_],(44,30,26),205); M['Stubble']=m
m=Mark(); 
for P in([(.03,.100),(.070,.092),(.082,.060),(.060,.066),(.040,.078)],[(-.090,.020),(-.066,-.004),(-.060,-.040),(-.082,-.050),(-.098,-.010)],[(.018,-.070),(.046,-.056),(.040,-.088),(.014,-.094)]): m.area(P,(92,68,50),150,.0060,26)
bl=(112,16,18)
for P,w in(([(-.052,.112),(-.050,.086),(-.056,.066),(-.060,.050)],.0045),([(-.046,.112),(-.040,.094),(-.041,.082)],.0036),([(-.066,.006),(-.069,-.018),(-.066,-.044)],.0040)): m.line(P,[w*1.3,w,w*.8,w*1.3],bl,235)
m.dots([(-.060,.049,.0030,255),(-.041,.081,.0024,255),(-.066,-.045,.0028,255)]+[(rg.normal(.03,.025),rg.normal(-.01,.03),rg.uniform(.0006,.0022),235) for _ in range(16)],bl,235); skin_scratch(m,[(-.058,.114),(-.046,.110),(-.032,.112)],.0030); M['Battle worn']=m
for n,x in M.items(): x.save(n)
o=Image.new('RGB',(1600,800),SKIN)
for i,n in enumerate(M): a=Image.open('eyes/m_%s.png'%n).resize((400,400)); o.paste(a,((i%4)*400,(i//4)*400),a)
o.save('/tmp/ui/marks.png')
