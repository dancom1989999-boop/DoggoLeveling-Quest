# The capes of the shop and the reward capes. The game's cape has one big panel on the back, and everything else (hood, shoulders, sides, lining) lies in a small corner of its picture.
# So: an emblem on the back, sharp, with a border; and plain cloth on the rest, shaded by where it is on the body.
#   python3 capes.py <cape.pkl: corners, normals, places in the picture, triangles of the game's cape> <folder with tm.png and scout.png> <out>
import sys,math,pickle,numpy as np
from PIL import Image,ImageDraw,ImageFilter
from scipy.ndimage import gaussian_filter,distance_transform_edt,label
SH,REW,OUT=sys.argv[1:4]; M=1024; v,n,uv,t=pickle.load(open(SH,'rb')); T=t[0].reshape(-1,3)
par=list(range(len(v)))
def f(i):
    while par[i]!=i: i=par[i]
    return i
for a in T: par[f(a[0])]=f(a[1]); par[f(a[1])]=f(a[2])
back=np.array([uv[[j for j in range(len(v)) if f(j)==f(i)],1].min()<.5 for i in range(len(v))])
pos=np.zeros((M,M,3)); got=np.zeros((M,M),bool); panel=np.zeros((M,M),bool)
for a in T:
    q=np.c_[uv[a][:,0]*M,(1-uv[a][:,1])*M]; lo=np.maximum(np.floor(q.min(0)).astype(int)-1,0); hi=np.minimum(np.ceil(q.max(0)).astype(int)+2,M); gy,gx=np.mgrid[lo[1]:hi[1],lo[0]:hi[0]]; gx=gx+.5;gy=gy+.5; (ax,ay),(bx,by),(cx,cy)=q; D=(by-cy)*(ax-cx)+(cx-bx)*(ay-cy)
    if abs(D)<1e-9: continue
    w0=((by-cy)*(gx-cx)+(cx-bx)*(gy-cy))/D; w1=((cy-ay)*(gx-cx)+(ax-cx)*(gy-cy))/D; w2=1-w0-w1; m=(w0>-.01)&(w1>-.01)&(w2>-.01); yy,xx=np.nonzero(m); yy+=lo[1]; xx+=lo[0]; pos[yy,xx]=np.stack([w0[m],w1[m],w2[m]],1)@v[a]; got[yy,xx]=True
    if back[a[0]]: panel[yy,xx]=True
k=distance_transform_edt(~got,return_distances=False,return_indices=True); pos=pos[k[0],k[1]]; near=panel[k[0],k[1]]; inn=distance_transform_edt(panel); low=np.clip((v[:,1].max()-pos[...,1])/np.ptp(v[:,1]),0,1)      # 0 at the hood, 1 at the hem
# the real hem: the free edges at the bottom of the cloth. Every spot knows how far it is from it
E_={}
for a in T:
    if back[a[0]]: continue
    for i,j in((a[0],a[1]),(a[1],a[2]),(a[2],a[0])): key=tuple(sorted((tuple(np.round(v[i],3)),tuple(np.round(v[j],3))))); E_[key]=E_.get(key,0)+1
H_=[(np.array(a),np.array(b)) for (a,b),q in E_.items() if q==1 and a[1]<0 and b[1]<0]
hemd=np.full((M,M),9.)
for a,b in H_: d=b-a; w=np.clip(((pos-a)@d)/(d@d),0,1); hemd=np.minimum(hemd,np.linalg.norm(pos-a-w[...,None]*d,axis=2))
hemd[near]=9; print(len(H_),'edges of the hem'); size=np.ptp(v[:,1])
Y,X=np.mgrid[0:M,0:M]; soft=None; rng=np.random.default_rng(4)
def rgb(h): return np.array([int(h[i:i+2],16)/255 for i in(0,2,4)])
def sm(a,b,x): x=np.clip((x-a)/(b-a),0,1); return x*x*(3-2*x)
weave=gaussian_filter(rng.random((M,M)),(3,.6))+gaussian_filter(rng.random((M,M)),(.6,3)); weave=(weave-weave.mean())/weave.std()
def cloth(top,bot,trim=None,wide=11):
    ang=np.arctan2(pos[...,0],-(pos[...,2]+.03)); c=rgb(top)+(rgb(bot)-rgb(top))*sm(.15,1.,low)[...,None]; fold=1+.05*np.cos(ang*15); c=c*fold[...,None]*(1+.018*weave*near)[...,None]
    if trim: u=hemd/size; k=wide/17.; e=(1-sm(.040*k,.048*k,u)); e2=sm(.062*k,.066*k,u)*(1-sm(.074*k,.078*k,u)); c=c*(1-np.maximum(e,e2*.8)[...,None])+rgb(trim)*np.maximum(e,e2*.8)[...,None]
    return np.clip(c,0,1)
Q=3                                                      # emblems are drawn three times as big
class Ink:
    def __init__(s): s.im=Image.new('L',(M*Q,M*Q)); s.d=ImageDraw.Draw(s.im)
    def poly(s,p,c=255): s.d.polygon([(x*Q,y*Q) for x,y in p],fill=c); return s
    def disk(s,x,y,r,c=255): s.d.ellipse([(x-r)*Q,(y-r)*Q,(x+r)*Q,(y+r)*Q],fill=c); return s
    def ring(s,x,y,r,w,a0=0,a1=360,c=255): s.d.arc([(x-r)*Q,(y-r)*Q,(x+r)*Q,(y+r)*Q],a0,a1,fill=c,width=int(w*Q)); return s
    def line(s,p,w,c=255): s.d.line([(x*Q,y*Q) for x,y in p],fill=c,width=int(w*Q),joint='curve'); [s.disk(x,y,w/2,c) for x,y in(p[0],p[-1])]; return s
    def a(s): return np.asarray(s.im.resize((M,M),Image.LANCZOS)).astype(float)/255*near
def lay(c,a,col): col=rgb(col) if isinstance(col,str) else col; return c*(1-a[...,None])+col*a[...,None]
def ramp(h0,h1,y0,y1): return rgb(h0)+(rgb(h1)-rgb(h0))*sm(y0,y1,Y)[...,None]
def halo(c,a,col,s=14,k=.55): return np.clip(c+rgb(col)*(gaussian_filter(a,s)*k*near)[...,None],0,1)
CX,CY=511,520; C={}; soft=near*sm(4,70,inn); ang=np.arctan2(pos[...,0],-(pos[...,2]+.03)); pol=lambda r,a,x=CX,y=CY:(x+math.cos(a)*r,y+math.sin(a)*r)
def bez(p,n=24): # smooth closed line through points
    p=np.array(p,float); o=[]; m=len(p)
    for i in range(m):
        a,b,c,d=p[i-1],p[i],p[(i+1)%m],p[(i+2)%m]
        for s in np.arange(n)/n: o.append(tuple(.5*((2*b)+(c-a)*s+(2*a-5*b+4*c-d)*s*s+(3*b-a-3*c+d)*s**3)))
    return o
flame=lambda k,dx=0,dy=0:bez([(CX+dx+x*k,CY+150+dy+y*k) for x,y in((0,0),(-105,-35),(-140,-130),(-95,-215),(-88,-290),(-40,-240),(-25,-330),(10,-400),(38,-290),(80,-235),(92,-290),(135,-170),(120,-60))])
c=cloth('1C0706','5E1206','FF8A1C'); a=Ink().poly(flame(1.)).a(); b=Ink().poly(flame(.66,4,-12)).a(); d=Ink().poly(flame(.34,6,-22)).a(); c=halo(c,a,'FF4A00'); C['fire']=lay(lay(lay(c,a,ramp('FF9A1E','D92400',250,690)),b,ramp('FFD23C','FF7A00',360,680)),d,'FFF3B8')
i_=Ink()
for q in range(6):
    A=q*math.pi/3-math.pi/2; i_.line([pol(0,A),pol(205,A)],15)
    for r,l in((80,46),(130,62),(176,34)): [i_.line([pol(r,A),(pol(r,A)[0]+math.cos(A+s*.95)*l,pol(r,A)[1]+math.sin(A+s*.95)*l)],11) for s in(-1,1)]
a=i_.disk(CX,CY,24).a(); c=cloth('DDF3FF','3C86C4','F4FCFF'); C['ice']=lay(halo(c,a,'9BDcff'.upper(),16,.35),a,'FFFFFF'); C['ice']=np.clip(C['ice'],0,1)
c=cloth('0C0826','2B1260','B98CFF'); g=np.zeros((M,M)); r=np.random.default_rng(9)
xx,yy=(X-CX)/235.,(Y-CY)/150.; rr=np.hypot(xx,yy); th=np.arctan2(yy,xx); arm=(.5+.5*np.cos(2*th-6.2*np.log(rr+.12)))**2.2*np.exp(-rr*1.9)*soft; core=np.exp(-(rr*3.1)**2)*near; c=np.clip(c+rgb('C45CFF')*arm[...,None]*1.5+rgb('5AA0FF')*(arm*rr*1.6)[...,None]+rgb('FFF0D8')*core[...,None],0,1)
s_=Ink(); 
for _ in range(110): x,y=r.uniform(70,950),r.uniform(260,810); s_.disk(x,y,r.choice([1.6,2.2,3.2],p=[.6,.3,.1]))
for _ in range(9): x,y=r.uniform(190,830),r.uniform(330,760); L=r.uniform(9,17); s_.poly([(x-L,y),(x,y-2.6),(x+L,y),(x,y+2.6)]).poly([(x,y-L),(x+2.6,y),(x,y+L),(x-2.6,y)])
C['galaxy']=lay(c,s_.a()*soft,'FFFFFF')
crown=[(CX-190,CY+95),(CX-215,CY-95),(CX-105,CY-5),(CX,CY-165),(CX+105,CY-5),(CX+215,CY-95),(CX+190,CY+95)]; i_=Ink().poly(crown).poly([(CX-190,CY+112),(CX+190,CY+112),(CX+184,CY+152),(CX-184,CY+152)]); [i_.disk(x,y,q) for x,y,q in((CX-215,CY-105,20),(CX,CY-178,24),(CX+215,CY-105,20))]; c=cloth('F1ECE0','4B1179','F5C542',14); w=sm(.27,.285,low+.012*np.cos(ang*22)); top=cloth('F4F0E6','F1ECE0'); p_=cloth('5A1A8E','43106E','F5C542',14); c=top*(1-w)[...,None]+p_*w[...,None]; c=lay(c,i_.a(),ramp('FFE48A','D79A1E',380,690)); C['royal']=lay(c,Ink().disk(CX,CY+45,20).disk(CX-100,CY+55,14).disk(CX+100,CY+55,14).a(),'C81E3C')
i_=Ink(); [i_.poly([pol(118,q*math.pi/8-.11),pol(215 if q%2 else 175,q*math.pi/8),pol(118,q*math.pi/8+.11)]) for q in range(16)]; i_.disk(CX,CY,104); a=i_.a(); c=cloth('8E5E0C','D9A02A','FFF2C0',13); C['gold']=lay(lay(halo(c,a,'FFDC78',18,.4),a,ramp('FFF6CC','F2BE3C',330,740)),Ink().ring(CX,CY,86,7).a(),'A06A0C')
c=cloth('150C0B','2E1613','FF6A10'); P_=r.random((46,2))*[900,640]+[60,230]; dd=np.sort(np.stack([np.hypot(X-x+9*np.sin(Y/31.+i),Y-y+9*np.cos(X/27.+i)) for i,(x,y) in enumerate(P_)]),0); e=1-sm(3,9,dd[1]-dd[0]); heat=soft*sm(300,760,Y); c=lay(c,soft*e*(.25+.75*heat),ramp('B02800','FFC23A',320,800)); C['lava']=halo(c,soft*e*heat,'FF4A00',10,.75)
bolt=[(CX+62,CY-215),(CX-128,CY+38),(CX-14,CY+38),(CX-66,CY+222),(CX+132,CY-52),(CX+16,CY-52)]; a=Ink().poly(bolt).a(); c=cloth('0E1236','2A3A92','FFE94A'); C['thunder']=lay(halo(c,a,'8FA8FF',26,.8),a,ramp('FFFBD0','FFD21E',330,750))
c=cloth('053050','0B5E92')
for q,(col,y0) in enumerate((('0B78AE',.42),('1597CC',.55),('38BFE2',.68),('86E4F2',.82))):
    yy=y0+.022*np.sin(ang*13+q*1.7)+.009*np.sin(ang*31+q); c=lay(c,sm(-.002,.002,low-yy),col); c=lay(c,sm(-.002,.002,low-yy)*(1-sm(.012,.016,low-yy)),'F4FFFF')
C['ocean']=c
c=cloth('2A1250','2A1250'); g=rgb('2A1250')+(rgb('B4306E')-rgb('2A1250'))*sm(.15,.48,low)[...,None]+(rgb('FF9A48')-rgb('B4306E'))*sm(.45,.95,low)[...,None]; c=np.clip(g*(1+.05*np.cos(ang*15))[...,None],0,1); a=Ink().disk(CX,CY+10,165).a()*(1-sm(.55,.62,.5+.5*np.sin((Y-CY)/8.2))*sm(CY-10,CY+20,Y)); C['sunset']=lay(halo(c,a,'FFB060',26,.5),a,ramp('FFF6C8','FFB03C',390,700))
i_=Ink(); j_=Ink()
def bloom(x,y,r_,w): 
    for q in range(5): A=q*2*math.pi/5-math.pi/2+w; i_.poly(bez([(x+math.cos(A+s*z)*r_*k,y+math.sin(A+s*z)*r_*k) for s,z,k in((0,0,.12),(-1,.42,.62),(-1,.24,1.),(0,0,.88),(1,.24,1.),(1,.42,.62))],8))
    j_.disk(x,y,r_*.17); [j_.line([(x,y),(x+math.cos(q*.628+w)*r_*.42,y+math.sin(q*.628+w)*r_*.42)],r_*.03) for q in range(10)]
bloom(CX,CY-20,170,0); [bloom(x,y,q,w) for x,y,q,w in((CX-235,CY+120,72,.4),(CX+235,CY+110,78,.9),(CX-150,CY+205,44,.2),(CX+140,CY+212,50,1.2),(CX-190,CY-150,48,.7),(CX+185,CY-160,42,.1))]; c=cloth('E98FAE','F9D3E0','FFFFFF'); C['blossom']=lay(lay(c,i_.a(),'FFF4F8'),j_.a(),'D8386E')
c=cloth('0B3B22','1C8048','E0B83E'); sc=np.zeros((M,M)); ed=np.zeros((M,M))
for row in range(20,-1,-1):
    y0=230+row*36
    for col in range(26): x0=col*42+(row%2)*21-20; q=np.hypot((X-x0)/23.,(Y-y0)/34.); m=(q<1)&(Y>y0-4); sh=.35+.65*np.clip((Y-y0)/34.,0,1); 
    # one row at a time, the lower ones first
    xq=(X+20-(row%2)*21)%42; xq=np.minimum(xq,42-xq); q=np.hypot(xq/23.,(Y-y0)/36.); m=(q<1)&(Y>y0-6); sc[m]=(.45+.55*np.clip((Y[m]-y0)/36.,0,1)); ed[m]=sm(.80,.94,q[m])
w=soft; c=c*(1-w[...,None])+w[...,None]*(rgb('0F5A33')+(rgb('58D07E')-rgb('0F5A33'))*(sc*.8*sm(200,900,Y+80))[...,None]); c=lay(c,w*ed*.7,'062615'); eye=Ink().poly([(CX+math.cos(q)*150,CY+math.sin(q)*(78 if abs(math.cos(q))<.99 else 0)*(1-.35*abs(math.cos(q)))) for q in np.arange(60)*math.pi/30]); a=eye.a(); C['dragon']=lay(lay(lay(c,Ink().poly([(CX+math.cos(q)*172,CY+math.sin(q)*96*(1-.35*abs(math.cos(q)))) for q in np.arange(60)*math.pi/30]).a(),'052013'),a,ramp('FFE24A','F08A10',470,600)),Ink().poly([(CX,CY-74),(CX+20,CY),(CX,CY+74),(CX-20,CY)]).a(),'0A0A06')
i_=Ink().disk(CX-6,CY,170).disk(CX+62,CY-26,150,0); a=i_.a(); c=cloth('0A0710','1C1030','8A4FE0'); c=halo(c,a,'8A3FFF',30,.8); C['shadow']=lay(c,a,ramp('E6CCFF','8A3FE0',360,720))
th=np.arctan2(Y-CY,X-CX); rr=np.hypot(X-CX,Y-CY); sw=.5+.5*np.sin(6*th+rr/24.); disk_=Ink().disk(CX,CY,185).a(); c=cloth('FF5C86','FFD3DE','FFFFFF'); c=lay(c,disk_,'FFFFFF'); c=lay(c,disk_*sm(.45,.55,sw),'FF2E62'); C['candy']=lay(c,Ink().ring(CX,CY,190,12).a(),'FFFFFF')
c=cloth('4E9BE6','D6ECFF','FFFFFF')
for q,col in enumerate(('FF3B3B','FF9A2A','FFE23A','42D05A','3A8CFF','8A4AE8')): c=lay(c,Ink().ring(CX,CY+120,290-q*32,33,180,360).a(),col)
cl=Ink(); [cl.disk(CX+s*x,CY+120+y,q) for s in(-1,1) for x,y,q in((210,0,52),(265,8,42),(158,10,40),(220,-30,42))]; C['rainbow']=lay(c,cl.a(),'FFFFFF')
# ---- twelve more (1.79) ----
def mirror(p): return [(2*CX-x,y) for x,y in p]
def el(x,y,a,b,t=0,n=40): return [(x+math.cos(q)*a*math.cos(t)-math.sin(q)*b*math.sin(t),y+math.cos(q)*a*math.sin(t)+math.sin(q)*b*math.cos(t)) for q in np.arange(n)*2*math.pi/n]
# paw
i_=Ink().poly(bez([(CX,CY-10),(CX+75,CY+40),(CX+122,CY+120),(CX+70,CY+165),(CX,CY+145),(CX-70,CY+165),(CX-122,CY+120),(CX-75,CY+40)]))
for x,y,t in((-150,-10,-.45),(-58,-105,-.15),(58,-105,.15),(150,-10,.45)): i_.poly(el(CX+x,CY+y,44,64,t))
c=cloth('6B4226','C98A4B','FFF1D6'); C['paw']=lay(c,i_.a(),ramp('FFF8EA','F3D9AE',380,690))
# toxic: slime runs down from the shoulders, and a bubbling drop
c=cloth('14210A','28420F','9CFF3A'); run=.30+.10*np.sin(ang*7)+.07*np.sin(ang*17+1)+.03*np.sin(ang*31); m=1-sm(-.004,.004,low-run); c=lay(c,m,'8CF02A'); c=lay(c,m*sm(-.03,-.012,low-run),'5DBA14')
a=Ink().poly(bez([(CX,CY-170),(CX+62,CY-40),(CX+118,CY+55),(CX+80,CY+150),(CX,CY+182),(CX-80,CY+150),(CX-118,CY+55),(CX-62,CY-40)])).a(); c=lay(halo(c,a,'7CFF20',24,.7),a,ramp('C8FF6A','5BC814',350,720)); C['toxic']=lay(lay(c,Ink().disk(CX-42,CY+20,24).disk(CX+44,CY+20,24).poly([(CX-14,CY+72),(CX,CY+48),(CX+14,CY+72)]).a(),'14300A'),Ink().poly([(CX-52,CY+96),(CX+52,CY+96),(CX+42,CY+124),(CX-42,CY+124)]).a()*(1-.0),'14300A')
# crystal
c=cloth('2B1144','8E4FC0','F4D4FF')
for x,h,w,t,h0,h1 in((-135,250,54,-.42,'E9B8FF','8A3FD0'),(135,250,54,.42,'D9A0FF','7A34C4'),(-70,330,60,-.18,'F6DCFF','A458E6'),(72,320,60,.2,'EFC8FF','9448DA'),(0,400,72,0,'FFF2FF','B868F4')):
    bx,by=CX+x*.45,CY+175; q=lambda u,v,t=t,bx=bx,by=by:(bx+u*math.cos(t)-v*math.sin(-t)*-1*-1 if False else bx+u*math.cos(t)+v*math.sin(t),by+u*math.sin(t)-v*math.cos(t))
    a=Ink().poly([q(-w*.5,0),q(-w,h*.72),q(0,h),q(w,h*.72),q(w*.5,0)]).a(); c=lay(halo(c,a,'D080FF',16,.25),a,ramp(h0,h1,330,720)); c=lay(c,Ink().poly([q(0,0),q(0,h),q(w,h*.72),q(w*.5,0)]).a()*.35,'5A1E9A'); c=lay(c,Ink().line([q(-w,h*.72),q(0,h*.62),q(w,h*.72)],4).line([q(0,0),q(0,h*.62)],4).a()*.8,'FFFFFF')
C['crystal']=c
# rose
c=cloth('2A060C','8C1226','E8C46A'); a=Ink().line([(CX,CY+30),(CX-10,CY+130),(CX+6,CY+215)],13).poly(bez([(CX-6,CY+140),(CX-70,CY+90),(CX-130,CY+105),(CX-85,CY+150)])).poly(bez([(CX,CY+175),(CX+60,CY+115),(CX+128,CY+125),(CX+80,CY+178)])).a(); c=lay(c,a,'3FA052')
for r_,k,col in((150,7,'A8122E'),(122,6,'D01F42'),(92,5,'E83A5C'),(62,5,'C4183A'),(34,3,'F2607C')):
    i_=Ink(); [i_.poly(el(CX+math.cos(q*2*math.pi/k+r_)*r_*.5,CY-55+math.sin(q*2*math.pi/k+r_)*r_*.46,r_*.62,r_*.52,q*2*math.pi/k+r_)) for q in range(k)]; a=i_.a(); c=lay(c,gaussian_filter(a,6)*near*.35,'4A0612'); c=lay(c,a,col)
C['rose']=c
# angel wings
c=cloth('DCE8F6','F9FBFF','F0CF72'); i_=Ink(); j_=Ink()
for s in(-1,1):
    for q in range(9):
        t=-1.12+q*.23; L=250-q*17; x0=CX+s*(26+q*2); y0=CY-60+q*15; e=(x0+s*math.cos(t)*L,y0+math.sin(t)*L+q*6); m_=((x0+e[0])/2,(y0+e[1])/2); an=math.atan2(e[1]-y0,e[0]-x0); i_.poly(el(m_[0],m_[1],L*.53,21,an)); j_.line([(x0,y0),e],3)
a=i_.a(); c=halo(c,a,'9CC4FF',12,-.35); c=lay(c,a,ramp('F7DE94','DDA63A',300,720)); C['angel']=lay(c,j_.a()*.8,'FFF6DC')
# skull
c=cloth('121214','2C2C33','D8D8E0'); a=Ink().poly(bez([(CX,CY-175),(CX+120,CY-130),(CX+152,CY-20),(CX+112,CY+62),(CX+70,CY+84),(CX-70,CY+84),(CX-112,CY+62),(CX-152,CY-20),(CX-120,CY-130)])).poly([(CX-68,CY+70),(CX+68,CY+70),(CX+58,CY+158),(CX-58,CY+158)]).a(); c=lay(c,a,ramp('FFFFFF','B9BAC6',350,700))
C['skull']=lay(c,Ink().poly(el(CX-62,CY-12,42,36,.25)).poly(el(CX+62,CY-12,42,36,-.25)).poly([(CX,CY+22),(CX+20,CY+60),(CX-20,CY+60)]).line([(CX-34,CY+108),(CX-34,CY+158)],7).line([(CX,CY+106),(CX,CY+158)],7).line([(CX+34,CY+108),(CX+34,CY+158)],7).a(),'16161A')
# spider web
c=cloth('0E0E16','26262F','B8C0D8'); i_=Ink(); [i_.line([pol(8,q*math.pi/6),pol(520,q*math.pi/6)],4) for q in range(12)]
for r_ in(55,110,170,235,305,380): [i_.line([(pol(r_,q*math.pi/6)[0]*(1-t)**2+pol(r_*.86,(q+.5)*math.pi/6)[0]*2*t*(1-t)+pol(r_,(q+1)*math.pi/6)[0]*t*t,pol(r_,q*math.pi/6)[1]*(1-t)**2+pol(r_*.86,(q+.5)*math.pi/6)[1]*2*t*(1-t)+pol(r_,(q+1)*math.pi/6)[1]*t*t) for t in np.arange(9)/8],4) for q in range(12)]
c=lay(c,i_.a()*soft*.85,'D8E0F2'); i_=Ink().poly(el(CX,CY+28,36,48)).disk(CX,CY-32,25)
for s in(-1,1): [i_.line([(CX+s*18,CY-20+k*10),(CX+s*(70+k*6),CY-78+k*36),(CX+s*(98+k*3),CY-40+k*52)],8) for k in range(4)]
c=lay(c,i_.a(),'C8102E'); C['web']=lay(c,Ink().poly([(CX-14,CY+8),(CX+14,CY+8),(CX,CY+28),(CX+14,CY+50),(CX-14,CY+50),(CX,CY+28)]).a(),'14060A')
# forest: fir trees all the way round
c=cloth('9CC6B4','E4F0D8')
for q,(col,y0,k,h) in enumerate((('6FA48E',.50,17,.13),('3F7A62',.62,13,.17),('1E5040',.76,10,.21),('0C2E24',.95,8,.24))):
    ph=((ang/(2*math.pi)+.5)*k+q*.37)%1; tri=np.abs(ph-.5)*2; saw=(low*9+q)%1*.16; c=lay(c,sm(-.004,.004,low-(y0-h*(1-tri)*1.0-saw*(1-tri)*.35)),col)
C['forest']=c; a=Ink().disk(CX,CY-120,62).a(); C['forest']=lay(halo(np.where((a>.5)[...,None],c,c),a,'FFFFFF',20,.3),a*(low<.45),'FFFBE6')
# racing: checks along the hem, two stripes down the back
c=cloth('C4101E','E8202E'); m=(np.floor(low*16)+np.floor((ang/(2*math.pi)+.5)*30))%2; c=lay(c,sm(.795,.80,low),'F6F6F6'); c=lay(c,sm(.795,.80,low)*m,'101014'); C['racing']=lay(c,Ink().poly([(CX-46,200),(CX-14,200),(CX-14,900),(CX-46,900)]).poly([(CX+14,200),(CX+46,200),(CX+46,900),(CX+14,900)]).a()*(1-sm(.78,.79,low))*(1-Ink().disk(CX,CY,122).a()),'FFFFFF')
d_=Ink().disk(CX,CY,122).a(); C['racing']=lay(C['racing'],d_,'FFFFFF'); C['racing']=lay(C['racing'],Ink().poly([(CX+22,CY-84),(CX+22,CY+84),(CX-14,CY+84),(CX-14,CY-34),(CX-46,CY-18),(CX-46,CY-52),(CX-6,CY-84)]).a(),'101014')
# hearts
def heart(x,y,k): return [(x+k*16*math.sin(q)**3,y-k*(13*math.cos(q)-5*math.cos(2*q)-2*math.cos(3*q)-math.cos(4*q))) for q in np.arange(60)*math.pi/30]
c=cloth('7A1238','F06A96','FFE3EC'); i_=Ink(); [i_.poly(heart(CX+x,CY+y,k)) for x,y,k in((-235,120,3.1),(238,110,3.3),(-190,-130,2.2),(188,-138,2.1),(-120,205,2.),(130,205,2.2))]; c=lay(c,i_.a()*.85,'FFC2D6'); a=Ink().poly(heart(CX,CY,10.5)).a(); c=lay(halo(c,a,'FF6FA0',20,.4),a,ramp('FF5C86','D8143E',350,700)); C['heart']=lay(c,Ink().poly(el(CX-82,CY-68,34,20,-.7)).a()*.75,'FFFFFF')
# camouflage
def blot(s,seed): g=gaussian_filter(np.random.default_rng(seed).random((90,90,90)),s,mode='wrap'); g=(g-g.mean())/g.std(); u=((pos-v.min(0))/np.ptp(v,0).max()*88).clip(0,88); from scipy.ndimage import map_coordinates; return map_coordinates(g,[u[...,0],u[...,1],u[...,2]],order=1)
c=cloth('6E7A48','6E7A48'); c=lay(c,sm(.30,.36,blot(3.4,3)),'3F4F2A'); c=lay(c,sm(.75,.81,blot(3.2,5)),'8E7B4E'); C['camo']=lay(c,sm(1.0,1.06,blot(2.8,8)),'20281A')
# night over the mountains
c=cloth('050A24','24407A'); r=np.random.default_rng(21); s_=Ink()
for _ in range(130): x,y=r.uniform(60,960),r.uniform(240,640); s_.disk(x,y,r.choice([1.6,2.3,3.3],p=[.6,.3,.1]))
c=lay(c,s_.a()*soft,'FFFFFF'); a=Ink().disk(CX+95,CY-85,58).a(); c=lay(halo(c,a,'BFD4FF',30,.6),a,'F4F6FF')
for q,(col,y0,k,h) in enumerate((('3E5C96',.66,7,.20),('20376A',.80,9,.17),('0B1734',.95,11,.13))):
    ph=((ang/(2*math.pi)+.5)*k+q*.31+.5*(k%2==0))%1; tri=1-np.abs(ph-.5)*2; top=y0-h*tri-.02*np.sin(ang*23+q); c=lay(c,sm(-.004,.004,low-top),col); 
    if q==0: c=lay(c,sm(-.004,.004,low-top)*(1-sm(.045,.05,low-top+.012*np.sin(ang*61)))*sm(.45,.55,tri),'F2F6FF')
C['night']=c
# ---- the reward capes ----
im=Image.open(REW+'/tm.png').convert('RGB').crop((470,262,1970,1212)); W_=860; im=im.resize((W_,int(W_*950/1500)),Image.LANCZOS); a=np.zeros((M,M,3)); y0=CY-im.height//2-8; x0=CX-W_//2-4; a[y0:y0+im.height,x0:x0+W_]=np.asarray(im)/255.
c=cloth('0B0A0A','141111','D9A83A'); C['tm']=np.where(soft[...,None]>.01,np.clip(c*(1-np.clip(a.max(2)*3,0,1))[...,None]+np.clip(a*1.35,0,1),0,1),c)
im=np.asarray(Image.open(REW+'/scout.png').convert('RGB')).astype(int); m=(im[...,0]<140)&(im[...,1]>150)&(im[...,2]<150); L_,k_=label(m); z=np.bincount(L_.ravel()); m=np.isin(L_,[i for i in range(1,k_+1) if z[i]>60]); yy,xx=np.nonzero(m); m=m[yy.min():yy.max()+1,xx.min():xx.max()+1]; W_=740; h=int(W_*m.shape[0]/m.shape[1]); m=np.asarray(Image.fromarray(np.uint8(m*255)).resize((W_*2,h*2),Image.BICUBIC).filter(ImageFilter.GaussianBlur(5)).point(lambda q:max(0,min(255,(q-128)*5+128))).resize((W_,h),Image.LANCZOS))/255.; a=np.zeros((M,M)); a[CY-h//2:CY-h//2+h,CX-W_//2:CX-W_//2+W_]=m
c=cloth('FFFFFF','E9EEE9','00E02A'); C['scout']=lay(c,a*near,'00F028')
# ABB: gold letters and a blue rose
im=Image.open(REW+'/abb.png').convert('RGB'); q=np.asarray(im).max(2)>40; yy,xx=np.nonzero(q); im=im.crop((xx.min()-6,yy.min()-6,xx.max()+7,yy.max()+7)); W_=800; h=int(W_*im.height/im.width); im=im.resize((W_,h),Image.LANCZOS); a=np.zeros((M,M,3)); y0=CY-h//2; x0=CX-W_//2; a[y0:y0+h,x0:x0+W_]=np.asarray(im)/255.
c=cloth('08080C','0C1130','D9A83A'); w=np.clip((a.max(2)-.04)*7,0,1)*soft**.5; C['abb']=c*(1-w[...,None])+np.clip(a*1.15,0,1)*w[...,None]
for k_,a in C.items(): Image.fromarray(np.uint8(np.clip(a,0,1)*255)).save(f'{OUT}/c_{k_}.jpg',quality=86,optimize=True)
print({k_:round(float(a[panel].mean()),2) for k_,a in C.items()})
