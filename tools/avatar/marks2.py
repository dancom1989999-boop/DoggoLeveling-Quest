# Eight more things on the face.
from marks import *
N={}
m=Mark()
for s_ in(-1,1):
    m.layer(lambda d:d.ellipse([q(s_*.052-.020,-.002)[0]*K,q(0,-.004)[1]*K,q(s_*.052+.020,0)[0]*K,q(0,-.030)[1]*K],fill=255),(226,96,92),150,.0048)
    for i in(-1,0,1): m.line([(s_*.052+i*.0085+.0024,-.0105),(s_*.052+i*.0085-.0024,-.0235)],[.0012,.0020,.0010],(206,70,72),170)
N['Blush']=m
m=Mark(); bk=(26,22,22)
for s_ in(-1,1):
    for y0,y1 in((-.014,-.004),(-.024,-.024),(-.034,-.046)): m.line([(s_*.030,y0),(s_*.056,(y0+y1)/2+.0015),(s_*.088,y1)],[.0030,.0026,.0006],bk,240)
m.area([(-.0085,-.0105),(0,-.0085),(.0085,-.0105),(.0045,-.0185),(0,-.0215),(-.0045,-.0185)],bk,245); N['Whiskers']=m
m=Mark(); g=np.random.default_rng(8)
def crack(x,y,a,l,w,d=0):
    P=[(x,y)]; 
    for i in range(5): a+=g.uniform(-.55,.55); x+=math.cos(a)*l/5; y+=math.sin(a)*l/5; P.append((x,y)); 
    for i in range(len(P)-1): u=i/(len(P)-1); m.line([P[i],P[i+1]],[w*(1-u*.8)*1.9,w*(1-(u+.2)*.8)*1.9],(232,214,190),120); m.line([P[i],P[i+1]],[w*(1-u*.8),w*(1-(u+.2)*.8)],(54,34,32),245)
    if d<2:
        for i in(1,3): crack(*P[i],a+g.choice([-1,1])*g.uniform(.6,1.2),l*.55,w*.6,d+1)
for a,l in((-.4,.060),(-1.35,.062),(-2.2,.045),(.35,.035)): crack(.040,.088,a,l,.0030)
crack(-.088,-.020,.35,.045,.0026); N['Cracks']=m
m=Mark()
for s_ in(-1,1): m.area([(s_*.024,-.008),(s_*.046,-.012),(s_*.070,-.006),(s_*.069,-.0165),(s_*.046,-.0235),(s_*.025,-.0175)],(18,18,20),244,.0005,60)
N['Eye black']=m
m=Mark(); wh=(232,228,216); dk=(22,18,20)
m.area([(0,.118),(.050,.108),(.082,.070),(.086,.020),(.076,-.028),(.048,-.070),(.020,-.098),(-.020,-.098),(-.048,-.070),(-.076,-.028),(-.086,.020),(-.082,.070),(-.050,.108)],wh,236,.0016)
for s_ in(-1,1): m.area([(s_*.016,.030),(s_*.040,.052),(s_*.070,.042),(s_*.078,.012),(s_*.058,-.010),(s_*.030,-.006),(s_*.015,.010)],dk,240,.0016); m.area([(s_*.0015,-.008),(s_*.0085,-.024),(s_*.0040,-.029),(s_*.0015,-.022)],dk,245,.0004); m.line([(s_*.030,-.058),(s_*.046,-.046),(s_*.058,-.030)],[.0030,.0024,.0005],dk,235)
m.line([(-.032,-.056),(0,-.050),(.032,-.056)],[.0016,.0022,.0016],dk,240)
for i in range(-4,5): x=i*.0072; m.line([(x,-.0385+abs(i)*.0004),(x*1.02,-.066+abs(i)*.0016)],[.0006,.0018,.0006],dk,235)
A_=np.array(m.im); yy,xx=np.mgrid[0:S,0:S]; X_=X0+(X1-X0)*xx/S; Y_=Y1-(Y1-Y0)*yy/S
for s_ in(-1,1): e_=((X_-s_*.046)/.0335)**2+((Y_-.0195)/.0215)**2; A_[...,3]=(A_[...,3]*np.clip((e_-.85)/.3,0,1)).astype('u1')
m.im=Image.fromarray(A_,'RGBA'); N['Skull']=m
m=Mark(); 
def sta(c,r,rot,f,a=255): m.area([(c[0]+math.cos(rot+i*math.pi/5)*r*(1 if i%2==0 else .46),c[1]+math.sin(rot+i*math.pi/5)*r*(1 if i%2==0 else .46)) for i in range(10)],f,a,.0002,0,False)
sta((.054,-.016),.0185,1.72,(28,40,86)); sta((.054,-.016),.0145,1.72,(236,196,72)); N['Star mark']=m
m=Mark(); m.dots([(.026,-.050,.0030,255)],(54,32,28),250,.0002); m.dots([(.0252,-.0490,.0009,200)],(120,84,70),160); N['Mole']=m
m=Mark(); 
def go(x,y): return (abs(x)<.019-.10*max(0,-.078-y) and -.100<y<-.0605) or (abs(x)<.0042 and -.0610<=y<-.0555)
def inb2(x,y): return go(x,y) or (.0030<abs(x)<.027 and -.0425-.10*abs(x)<y<-.0325-.16*abs(x))
S2=np.zeros((256,256),'u1')
for i in range(256):
    for j in range(256): S2[i,j]=255 if inb2(X0+(X1-X0)*(j+.5)/256,Y1-(Y1-Y0)*(i+.5)/256) else 0
im_=Image.fromarray(S2).resize((S,S),Image.BICUBIC); m.layer(lambda d:d.bitmap((0,0),im_,fill=255),(58,40,34),200,.0016); H2=[]
while len(H2)<2200:
    x,y=rg.uniform(-.035,.035),rg.uniform(-.105,-.03)
    if inb2(x+rg.normal(0,.0012),y+rg.normal(0,.0012)): H2.append((x,y))
m.layer(lambda d:[stroke(d,[q(x,y),q(x+x*.06+rg.normal(0,.0006),y-rg.uniform(.003,.006))],[.0011*R,.0003*R],255) for x,y in H2],(38,26,22),235); N['Goatee']=m
for n,x in N.items(): x.save(n)
o=Image.new('RGB',(1600,800),SKIN)
for i,n in enumerate(N): a=Image.open('eyes/m_%s.png'%n).resize((400,400)); o.paste(a,((i%4)*400,(i//4)*400),a)
o.save('/tmp/ui/marks2.png')
