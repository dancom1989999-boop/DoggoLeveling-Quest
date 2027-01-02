# New eyes, drawn the way the game draws its own: black lids, grey iris (the slider gives the colour through the glow picture), the brow and the mouth stay where they were.
import numpy as np,math
from PIL import Image,ImageDraw,ImageFilter
K=3; S=1024*K; SKIN=(218,186,152)
def sp(P,n=24):
    P=[np.array(p,float) for p in P]; P=[2*P[0]-P[1]]+P+[2*P[-1]-P[-2]]; o=[]
    for i in range(1,len(P)-2):
        for k in range(n): t=k/n; a,b,c,d=P[i-1:i+3]; o.append(.5*(2*b+(c-a)*t+(2*a-5*b+4*c-d)*t*t+(3*b-a-3*c+d)*t**3))
    return np.array(o+[P[-2]])
def poly(d,P,c): d.polygon([(x*K,y*K) for x,y in P],fill=c)
def stroke(d,P,w,c=(0,0,0)):
    """A brush line: w = thickness along the way."""
    Q=sp(P) if len(P)>2 else np.linspace(P[0],P[1],30); T=np.gradient(Q,axis=0); T/=np.maximum(np.linalg.norm(T,axis=1,keepdims=True),1e-9); N=np.c_[-T[:,1],T[:,0]]; W=np.interp(np.linspace(0,1,len(Q)),np.linspace(0,1,len(w)),w)[:,None]/2; poly(d,np.r_[Q+N*W,(Q-N*W)[::-1]],c)
def brow(d,P,w):
    Q=sp(P); T=np.gradient(Q,axis=0); T/=np.linalg.norm(T,axis=1,keepdims=True); N=np.c_[-T[:,1],T[:,0]]; W=np.interp(np.linspace(0,1,len(Q)),np.linspace(0,1,len(w)),w)[:,None]/2; A,B=Q-N*W,Q+N*W; poly(d,np.r_[A,B[::-1]],(61,20,2))
    for i in range(3,len(Q)-3,3): a=B[i]; b=A[min(len(Q)-1,i+5)]; m=.15+.5*((i*7)%5)/5; stroke(d,[a+(b-a)*.05,a+(b-a)*(.45+m)],[2.5,1],(33,10,2))
    stroke(d,A,[7,8,5]); stroke(d,B,[7,8,5]); stroke(d,[A[0],B[0]],[7,7])
def iris(im,c,r,kind='round',pup=.34,ry=None,hi=True,base=(84,160),line=None,pf=None):
    """Grey iris with a lit lower half; returns the picture of what glows."""
    ry=ry or r; d=ImageDraw.Draw(im); g=Image.new('RGB',im.size); e=ImageDraw.Draw(g); el=lambda D,x,y,a,b,f: D.ellipse([(x-a)*K,(y-b)*K,(x+a)*K,(y+b)*K],fill=f); x,y=c; lw=line or r*.07
    for D in(d,e): el(D,x,y,r,ry,(0,0,0)); el(D,x,y,r-lw,ry-lw,(base[0],)*3)
    for D in(d,e):
        D.pieslice([(x-r*.84)*K,(y-ry*.80)*K,(x+r*.84)*K,(y+ry*.86)*K],18,162,fill=(base[1],)*3); el(D,x,y-ry*.12,r*.72,ry*.62,(base[0],)*3)
        if kind=='fibre':
            for i in range(44): a=2*math.pi*i/44+.05*math.sin(i*9); q=.46+.08*((i*5)%3); stroke(D,[(x+math.cos(a)*r*q,y+math.sin(a)*ry*q),(x+math.cos(a)*r*.84,y+math.sin(a)*ry*.84)],[2,5,1],(200 if i%2 else 130,)*3)
        if kind=='ring':
            for q,f in((.78,210),(.64,70),(.52,225),(.40,70)): el(D,x,y,r*q,ry*q,(f,)*3)
        D.chord([(x-r+lw)*K,(y-ry+lw)*K,(x+r-lw)*K,(y+ry-lw)*K],205,335,fill=(44,)*3)
        if pf: pf(D,x,y,r,ry)
        elif pup: el(D,x,y,r*pup,ry*pup,(0,0,0))
        if hi: el(D,x+r*.34,y-ry*.42,r*.24,ry*.24,(222,)*3); el(D,x-r*.42,y-ry*.22,r*.10,ry*.13,(190,)*3)
    return g
def star(D,x,y,r,ry,n=5,q=.56,f=(0,0,0),inn=.45,rot=-90): poly(D,[(x+math.cos(math.radians(rot+i*180/n))*r*q*(1 if i%2==0 else inn),y+math.sin(math.radians(rot+i*180/n))*ry*q*(1 if i%2==0 else inn)) for i in range(2*n)],f)
def slit(D,x,y,r,ry): poly(D,[(x+math.sin(t)*r*.15*(1-abs(math.cos(t))**3*.6),y-math.cos(t)*ry*.74) for t in np.linspace(0,2*math.pi,60)],(0,0,0))
def face(name,top,bot,ir,br=None,bw=(74,52,40,10),crease=None,lid=(10,30,34,26,8),low=(0,7,10,16,8),white=(255,255,255),shade=(188,188,188),shut=False,extra=None,lash=()):
    base=Image.open('/root/av/AnimeHead_Diffuse 1.png').convert('RGB').resize((S,S),Image.LANCZOS); d=ImageDraw.Draw(base); m=(0,232*K,S,S); d.rectangle(m,fill=SKIN); glow=Image.new('RGB',(S,S))
    if br is None: br=[(244,372),(400,300),(600,262),(826,274)]
    brow(d,br,bw)
    if crease: stroke(d,crease,[2,11,10,7,1])
    if not shut:
        A,B=sp(top),sp(bot); P=np.r_[A,B[::-1]]; w=Image.new('L',(S,S)); poly(ImageDraw.Draw(w),P,255); e=Image.new('RGB',(S,S),white); g=Image.new('RGB',(S,S))
        ed=ImageDraw.Draw(e); poly(ed,np.r_[A+[0,-30],(A+[0,40])[::-1]],shade)
        if ir: g=iris(e,**ir)
        # the shadow of the lid lies on the iris too
        sh=Image.new('L',(S,S)); poly(ImageDraw.Draw(sh),np.r_[A+[0,-30],(A+[0,30])[::-1]],90); e=Image.composite(Image.eval(e,lambda v:int(v*.75)),e,sh); base.paste(e,(0,0),w); glow.paste(g,(0,0),w); d=ImageDraw.Draw(base); stroke(d,bot,low); stroke(d,top,lid)
    else: stroke(d,top,lid)
    for a,b,c,w in lash: stroke(d,[a,b,c],[w,w*.6,1])
    if extra: extra(d)
    base.resize((1024,1024),Image.LANCZOS).save('eyes/%s.png'%name); glow.resize((1024,1024),Image.LANCZOS).save('eyes/%s_g.png'%name)
T1=[(318,640),(372,540),(470,474),(600,452),(730,476),(852,545)]; B1=[(318,640),(360,742),(450,828),(580,862),(720,820),(812,706),(852,545)]; CR=[(356,532),(430,452),(520,420),(610,410),(700,418)]
face('Round',T1,B1,dict(c=(590,650),r=168,ry=184,pup=.36,line=14),br=[(262,330),(410,270),(600,246),(800,282)],bw=(50,48,40,14),crease=[(372,452),(470,392),(590,372),(700,384),(790,420)],lid=(16,40,46,40,12),low=(0,0,6,12,10,6),lash=[((826,520),(872,500),(900,470),14),((800,495),(838,470),(858,438),12)])
face('Sharp',[(312,706),(420,628),(560,566),(700,520),(872,478)],[(312,706),(440,742),(590,744),(742,690),(872,478)],dict(c=(600,628),r=104,pup=.34,kind='fibre'),br=[(236,470),(380,408),(600,318),(850,246)],bw=(70,58,42,8),crease=[(420,566),(540,508),(660,468),(780,440)],lid=(8,26,36,34,10),low=(0,0,8,16,16))
def bags(d): stroke(d,[(392,842),(500,886),(620,890),(740,846)],[1,8,8,1],(176,140,112)); stroke(d,[(430,884),(520,918),(620,920),(700,892)],[1,6,6,1],(190,154,124))
face('Sleepy',[(318,646),(450,598),(600,590),(740,604),(856,640)],[(318,646),(372,738),(480,806),(600,820),(730,780),(820,706),(856,640)],dict(c=(590,658),r=128,pup=.36,kind='fibre'),br=[(262,346),(420,306),(600,300),(812,352)],bw=(56,46,34,8),crease=[(350,560),(470,514),(600,504),(740,522),(840,566)],lid=(14,34,38,34,12),low=(0,6,10,12,8),extra=bags)
face('Cat',[(300,702),(392,588),(520,508),(660,492),(790,516),(884,452)],[(300,702),(420,790),(560,822),(700,780),(800,670),(884,452)],dict(c=(592,646),r=160,ry=168,base=(120,205),pf=slit,line=12),br=[(250,408),(400,322),(600,272),(842,232)],bw=(52,48,36,8),crease=[(396,500),(500,436),(620,414),(740,424)],lid=(10,36,42,38,8),low=(0,8,12,18,10),lash=[((306,700),(280,720),(262,752),14)])
face('Bright',T1,B1,dict(c=(590,644),r=150,kind='fibre',pup=.20,base=(178,246),line=14),br=[(238,360),(400,290),(600,256),(832,262)],bw=(66,52,40,10),crease=CR,lid=(12,32,36,30,10),low=(0,0,6,12,12,8))
face('Star',T1,B1,dict(c=(590,650),r=166,ry=180,line=14,base=(96,176),pf=lambda D,x,y,r,ry:(star(D,x,y+6,r,ry,f=(0,0,0)),star(D,x,y+6,r,ry,q=.34,f=(250,)*3))),br=[(262,326),(410,266),(600,244),(800,284)],bw=(48,46,38,12),crease=[(372,452),(470,392),(590,372),(700,384),(790,420)],lid=(16,40,46,40,12),low=(0,0,6,12,10,6),lash=[((826,520),(872,500),(900,470),14),((800,495),(838,470),(858,438),12)])
face('Smile',[(318,742),(400,636),(500,572),(600,556),(704,578),(800,646),(868,742)],None,None,shut=True,br=[(262,360),(410,276),(600,244),(806,300)],bw=(50,48,38,12),crease=None,lid=(8,30,36,36,30,8),lash=[((842,700),(888,694),(922,668),16),((812,660),(858,642),(888,610),14)])
def hol(d): stroke(d,[(360,880),(470,930),(600,944),(740,912)],[1,9,9,1],(150,112,92))
face('Hollow',[(312,664),(420,566),(560,516),(700,520),(864,590)],[(312,664),(390,760),(500,824),(620,830),(760,766),(864,590)],dict(c=(600,664),r=58,pup=0,hi=False,base=(190,235),line=5),br=[(244,430),(400,352),(600,300),(832,286)],bw=(66,54,40,8),crease=[(392,520),(500,458),(620,438),(740,452)],lid=(10,42,54,46,12),low=(0,16,22,24,12),white=(236,236,238),shade=(120,120,126),extra=hol)
o=Image.new('RGB',(1600,800))
for i,n in enumerate(('Round','Sharp','Sleepy','Cat','Bright','Star','Smile','Hollow')): o.paste(Image.open('eyes/%s.png'%n).resize((400,400)),((i%4)*400,(i//4)*400))
o.save('/tmp/ui/eyes.png')
