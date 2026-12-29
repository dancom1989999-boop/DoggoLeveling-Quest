# All pictures for the two maps, made from nothing: colour, normal, roughness and height. Every one repeats without a seam.
import numpy as np,cv2,sys,os
from scipy.spatial import cKDTree
N=2048; OUT=sys.argv[1] if len(sys.argv)>1 else 'textures'; ONLY=sys.argv[2:]
Y,X=np.mgrid[0:N,0:N].astype(np.float32)/N
def noise(f,seed,o=5,rough=.5,ax=1,ay=1):
    """soft noise that repeats; f = how many bumps over the picture"""
    r=np.random.default_rng(seed); out=np.zeros((N,N),np.float32); a=1; t=0
    for i in range(o):
        w,h=max(2,int(f*ax*2**i)),max(2,int(f*ay*2**i))
        if w>N//2 or h>N//2: break
        g=r.random((h,w)).astype(np.float32); p=3; g=np.pad(g,p,mode='wrap'); s=(N//1)
        G=cv2.warpAffine(g,np.float32([[w/N,0,p-.5+.5*w/N],[0,h/N,p-.5+.5*h/N]]),(N,N),flags=cv2.INTER_CUBIC|cv2.WARP_INVERSE_MAP); out+=G*a; t+=a; a*=rough
    return np.clip((out/t-.5)*1.9+.5,0,1)
sm=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
def blur(a,s): return cv2.GaussianBlur(np.pad(a,((64,64),(64,64))+((0,0),)*(a.ndim-2),mode='wrap'),(0,0),s)[64:-64,64:-64]
def cells(n,seed,jit=.9,ax=1.):
    """stones: distance to the edge, own number, distance to the middle"""
    r=np.random.default_rng(seed); ny=n; nx=int(round(n*ax)); gx,gy=np.meshgrid(np.arange(nx),np.arange(ny)); P=np.stack([(gx+.5*(gy%2)+.5+(r.random(gx.shape)-.5)*jit)/nx%1,(gy+.5+(r.random(gx.shape)-.5)*jit)/ny],-1).reshape(-1,2); k=len(P); S=np.array([1/ax*0+1,1.]); 
    Q=np.concatenate([P+[a,b] for a in(-1,0,1) for b in(-1,0,1)]); W=np.array([1.,1.]); wx=noise(6,seed+1,4)-.5; wy=noise(6,seed+2,4)-.5; q=np.stack([X+wx*.25/n,Y+wy*.25/n],-1).reshape(-1,2); d,i=cKDTree(Q*[ax,1]).query(q*[ax,1],2,workers=2); a=Q[i[:,0]]*[ax,1]; b=Q[i[:,1]]*[ax,1]; e=np.einsum('ij,ij->i',(a+b)/2-q*[ax,1],(b-a)/np.maximum(np.linalg.norm(b-a,axis=1,keepdims=True),1e-9))
    return (e*n).reshape(N,N).astype(np.float32),(i[:,0]%k).reshape(N,N),(d[:,0]*n).reshape(N,N).astype(np.float32),k
def rows(ny,nx,seed,mortar,vary=.0,shift=.5):
    """courses of blocks with different lengths; edge distance in parts of a course height"""
    r=np.random.default_rng(seed); e=np.zeros((N,N),np.float32); idn=np.zeros((N,N),np.int32); hs=np.cumsum(np.r_[0,1+vary*(r.random(ny)-.5)]); hs/=hs[-1]; k=0; wob=(noise(24,seed+5,3)-.5)*.10/ny; yy=(Y+wob)%1; xx=(X+(noise(24,seed+6,3)-.5)*.10/ny)%1; row=np.clip(np.searchsorted(hs,yy.ravel(),side='right')-1,0,ny-1).reshape(N,N)
    for j in range(ny):
        m=row==j; w=np.cumsum(np.r_[0,1+vary*1.4*(r.random(nx)-.5)]); w/=w[-1]; o=(shift*(j%2)+r.random()*.3)/nx; x=(xx[m]+o)%1; i=np.clip(np.searchsorted(w,x,side='right')-1,0,nx-1); ex=np.minimum(x-w[i],w[i+1]-x)*ny; ey=np.minimum(yy[m]-hs[j],hs[j+1]-yy[m])*ny; e[m]=np.minimum(ex,ey); idn[m]=k+i; k+=nx
    return e,idn,k
def pick(idn,k,seed,lo=0,hi=1): return (np.random.default_rng(seed).random(k)*(hi-lo)+lo).astype(np.float32)[idn]
def ramp(t,cols):
    c=np.array([x[1] for x in cols],np.float32); p=[x[0] for x in cols]; return np.stack([np.interp(t,p,c[:,i]) for i in range(3)],-1).astype(np.float32)
lay=lambda c,a,k:c*(1-a[...,None])+np.array(k,np.float32)*a[...,None]
def save(n,c,h,r,metres,depth,q=90):
    """h in 0..1, depth in metres"""
    s=N/metres*depth; gx=(np.roll(h,-1,1)-np.roll(h,1,1))*.5*s; gy=(np.roll(h,-1,0)-np.roll(h,1,0))*.5*s; n3=np.stack([-gx,gy,np.ones_like(h)],-1); n3/=np.linalg.norm(n3,axis=2,keepdims=True)
    cav=np.clip((h-blur(h,N/90))*3,-.35,.3)[...,None]; c=np.clip(c*(1+cav*.8),0,1)
    w=lambda f,a,z=q:cv2.imwrite('%s/%s_%s.jpg'%(OUT,n,f),a,[cv2.IMWRITE_JPEG_QUALITY,z]); w('color',(c[...,::-1]*255).astype(np.uint8)); w('normal',((n3[...,::-1]*.5+.5)*255).astype(np.uint8),88); w('rough',(np.clip(r,0,1)*255).astype(np.uint8),82); w('height',cv2.resize((np.clip(h,0,1)*255).astype(np.uint8),(1024,1024),interpolation=cv2.INTER_AREA),85); print(n,flush=True)
def stone(tone,e,idn,k,seed,mort,edge,f=30):
    v=pick(idn,k,seed); v2=pick(idn,k,seed+1); g=noise(f,seed+2,6,.6); pit=sm(.62,.75,noise(f*3,seed+3,4,.6)); m=sm(mort,mort+edge,e); h=m*(.62+.24*v+.14*(g-.5)*2)-pit*.10*m; c=ramp(np.clip(v2*.75+g*.35-.05,0,1),tone); return h,c,m,g,pit,v
def wall_stone():
    e,i,k=rows(8,4,3,.03,.25); h,c,m,g,pit,v=stone([(0,(.52,.495,.44)),(.5,(.61,.58,.51)),(1,(.70,.665,.59))],e,i,k,10,.012,.05); st=noise(7,20,5,.55,1.6,.22); c*=(1-.13*sm(.5,.85,st))[...,None]; c=lay(c,sm(.6,.8,noise(5,22,5))*.16,(.46,.47,.38)); c=lay(c,(1-m)*.5,(.38,.36,.31)); cr=sm(.03,.0,np.abs(noise(9,25,5,.55)-.5))*sm(.55,.7,noise(4,26,3)); save('wall_stone',lay(c,cr*.6,(.25,.23,.2)),h-cr*.2,.82+.12*g,16,.35)
def rubble():
    e,i,d,k=cells(7,31,.8,1.2); h,c,m,g,pit,v=stone([(0,(.36,.33,.28)),(.35,(.47,.43,.36)),(.7,(.55,.52,.46)),(1,(.62,.55,.43))],e,i,k,32,.03,.12); h=h*(.75+.25*sm(0,.5,e)); c=lay(c,(1-m)*.85,(.52,.48,.40)); c=lay(c,sm(.6,.78,noise(6,36,5))*.35,(.27,.31,.17)); save('rubble',c,h,.85+.1*g,4,.10)
def plaster(worn=0):
    a=noise(9,41,7,.62); b=noise(3,42,4); f=noise(70,43,4,.6); fall=sm(.80,.85,noise(5,44,6,.6))*worn; br_e,i,k=rows(20,8,45,.03,.1); br=sm(.03,.12,br_e); cr=sm(.022,.0,np.abs(noise(6,46,5,.6)-.5))*sm(.5,.65,noise(5,47,3)); base=np.ones((N,N,3),np.float32)*np.array([.86,.82,.73],np.float32)*(.86+.16*a+.10*(b-.5))[...,None]; base=lay(base,sm(.55,.9,noise(8,48,5,.55,1.8,.2))*.28,(.52,.46,.36)); brick=ramp(pick(i,k,49),[(0,(.42,.24,.17)),(1,(.60,.36,.25))])*(.6+.4*br)[...,None]; c=base*(1-fall[...,None])+brick*fall[...,None]; c=lay(c,cr*.55*(1-fall),(.42,.37,.3)); save('plaster_worn' if worn else 'plaster',c,.6+.10*(a-.5)+.06*(f-.5)-cr*.12-fall*(.30-.15*br),.88+.08*f,6,.10)
def timber():
    g=noise(26,51,6,.62,.05,1.); l=noise(4,52,4,.5,.3,1); cr=sm(.06,.0,np.abs(noise(9,53,4,.5,.06,1)-.5))*sm(.45,.6,noise(5,54,3,.5,.4,2)); c=ramp(np.clip(g*.8+l*.3,0,1),[(0,(.12,.075,.045)),(.5,(.23,.145,.085)),(1,(.35,.235,.145))]); c=lay(c,sm(.6,.8,noise(9,55,4))*.25,(.33,.30,.26)); save('timber',lay(c,cr*.8,(.05,.03,.02)),.5+.35*(g-.5)-cr*.35,.72+.2*g,3,.05)
def planks():
    j=(Y*8).astype(int); fy=Y*8-j; r=np.random.default_rng(61); o=(r.random(8)).astype(np.float32); x=(X+o[j])%1; k=(x*2).astype(int); idn=j*2+k; ex=np.minimum(x*2-k,1-(x*2-k))*4; ey=np.minimum(fy,1-fy); m=sm(.02,.07,np.minimum(ey,ex*1.0)); g=noise(30,62,6,.62,.06,1); v=pick(idn,16,63); kn=np.zeros((N,N),np.float32)
    for q in range(22):
        a,b=r.random(2); dx=np.abs((X-a+.5)%1-.5)*3; dy=np.abs((Y-b+.5)%1-.5)*7; kn=np.maximum(kn,np.exp(-(dx**2+dy**2)*900))
    nail=np.zeros((N,N),np.float32); nail[(np.abs(ex-.12)<.022)&((np.abs(fy-.25)<.05)|(np.abs(fy-.75)<.05))]=1; c=ramp(np.clip(g*.65+v*.45,0,1),[(0,(.20,.135,.085)),(.5,(.36,.255,.165)),(1,(.52,.40,.28))]); c=lay(c,kn*.8,(.12,.07,.04)); c=lay(c,(1-m)*.9,(.05,.035,.025)); c=lay(c,nail*.8,(.12,.11,.10)); save('planks',c,m*(.55+.25*v+.25*(g-.5)),.75+.18*g,4,.06)
def tiles(name,tone,seed,moss):
    ny,nx=16,12; h=np.zeros((N,N),np.float32); idn=np.zeros((N,N),np.int32); r=np.random.default_rng(seed)
    for lay_ in(1,0):                              # every row lies over the one below it
        j=np.floor(Y*ny).astype(int)+lay_; t=Y*ny-np.floor(Y*ny)+(0 if lay_==0 else 1); jj=(j-0)%ny if lay_ else j%ny; x=X*nx+.5*(jj%2); i=np.floor(x).astype(int)%nx; fx=x-np.floor(x)-.5
    # y goes down in the picture: the foot of a tile is at the lower end of its row
    j=np.floor(Y*ny).astype(int); t=Y*ny-j; x=X*nx+.5*(j%2); i=np.floor(x).astype(int)%nx; fx=np.abs(x-np.floor(x)-.5)*2; foot=.80+.20*np.sqrt(np.clip(1-fx**2.4,0,1)); up=t>foot; j2=np.where(up,(j+1)%ny,j); x2=X*nx+.5*(j2%2); i2=np.floor(x2).astype(int)%nx; f2=np.abs(x2-np.floor(x2)-.5)*2; idn=j2*nx+i2; tt=np.where(up,t-1,t); v=pick(idn,ny*nx,seed); v2=pick(idn,ny*nx,seed+1); g=noise(40,seed+2,5,.6)
    H=.18+.62*np.clip((tt+.25)/1.25,0,1)+.10*v-.10*f2**6+.05*(g-.5); edge=np.where(up,0,sm(.0,.05,foot-t)); H=np.where(up,H*.9,H*(.75+.25*edge)); gap=sm(.93,1.,f2); H-=gap*.18; c=ramp(np.clip(v2*.85+(g-.5)*.4+.05,0,1),tone); c=lay(c,sm(.55,.8,noise(5,seed+4,5))*.35,(.23,.17,.14)); c=lay(c,sm(.62-moss,.85-moss,noise(9,seed+5,6,.6))*.5,(.27,.29,.14)); c*=(1-.55*sm(-.0,.22,1-np.where(up,0,1)*1.0-(-tt)*0)*up*(1-sm(0,.30,t-foot+.0)))[...,None]; c=lay(c,gap*.6,(.08,.05,.04)); save(name,c,H,.78+.16*g,4,.12)
def roof(): tiles('roof_tiles',[(0,(.33,.165,.11)),(.4,(.49,.255,.16)),(.75,(.59,.335,.215)),(1,(.68,.45,.31))],71,.02)
def slate(): tiles('roof_slate',[(0,(.16,.18,.21)),(.5,(.25,.28,.32)),(1,(.37,.39,.42))],81,.0)
def cobble():
    e,i,d,k=cells(15,91,.7,1.15); h,c,m,g,pit,v=stone([(0,(.33,.31,.28)),(.5,(.46,.43,.38)),(1,(.58,.54,.47))],e,i,k,92,.03,.20,40); dome=np.clip(1-(d/.75)**2,0,1); h=m*(.35+.42*dome+.16*v+.08*(g-.5)); dirt=noise(7,96,5); c=lay(c,(1-m)*.9,(.25,.21,.16)); c=lay(c,sm(.55,.8,dirt)*.4,(.42,.35,.25)); c=lay(c,(1-m)*sm(.55,.7,noise(5,98,4))*.8,(.21,.26,.10)); save('cobble',c,h,.72+.2*g-.12*dome,5,.09)
def dirt():
    a=noise(5,101,8,.62); b=noise(60,102,4,.6); e,i,d,k=cells(34,103,1.); v=pick(i,k,104); peb=(v>.72)*sm(.12,.3,e); c=ramp(np.clip(a*.9+b*.2-.05,0,1),[(0,(.25,.18,.115)),(.5,(.39,.295,.195)),(1,(.52,.415,.29))]); c=lay(c,peb*.7,(.50,.47,.41)); save('dirt',c,.35+.35*a+.12*b+.22*peb,.9+.08*b,6,.12)
def grass():
    r=np.random.default_rng(111); a=noise(6,112,6); g=np.zeros((N,N),np.float32); T=np.zeros((N,N),np.float32); img=np.zeros((N*1,N*1),np.uint8)
    for lay_ in range(5):
        im=np.zeros((N,N),np.uint8); q=r.random((26000,4))
        for x,y,an,l in q:
            p=(int(x*N),int(y*N)); an=an*6.283; L=10+l*22; z=(int(p[0]+np.cos(an)*L),int(p[1]+np.sin(an)*L)); col=int(110+145*((x*977+y*313)%1)); 
            for ox in(0,N,-N) if (z[0]<0 or z[0]>=N) else (0,):
                for oy in(0,N,-N) if (z[1]<0 or z[1]>=N) else (0,): cv2.line(im,(p[0]+ox,p[1]+oy),(z[0]+ox,z[1]+oy),col,1+(l>.6),cv2.LINE_AA)
        f=im.astype(np.float32)/255; on=f>.1; T=np.where(on,f,T*.8); g=np.where(on,(lay_+1)/5*(.6+.4*f),g)
    c=ramp(np.clip(T*.75+a*.3,0,1),[(0,(.09,.115,.035)),(.45,(.20,.255,.085)),(.8,(.33,.385,.14)),(1,(.46,.47,.21))]); c=lay(c,sm(.6,.8,noise(4,115,5))*.3,(.42,.38,.20)); save('grass',c,g,.9+.08*a,5,.10)
def brick():
    e,i,k=rows(16,5,121,.03,.08); h,c,m,g,pit,v=stone([(0,(.33,.17,.12)),(.5,(.50,.28,.19)),(1,(.63,.40,.28))],e,i,k,122,.05,.09,50); c=lay(c,(1-m)*.95,(.56,.52,.45)); c=lay(c,sm(.6,.85,noise(4,125,5))*.45,(.16,.13,.11)); save('brick',c,h,.85+.1*g,2.4,.03)
def facets(n,seed,ax=1.,warp=.0,wf=6):
    """broken rock: flat pieces that lie at different angles, without a seam"""
    r=np.random.default_rng(seed); ny=max(2,int(n*ax)); g=np.stack(np.meshgrid(np.arange(n),np.arange(ny),indexing='ij'),-1).reshape(-1,2); q=(g+r.uniform(.05,.95,g.shape))/[n,ny]; k=len(q); sl=r.normal(size=(k,2)); hh=r.random(k); al=np.concatenate([q+[a,b] for a in(-1,0,1) for b in(-1,0,1)]); w=lambda s:(noise(wf,s,5,.55)-.5)*warp; P=np.stack([X+w(seed+1),Y+w(seed+2)],-1); d,ix=cKDTree(al*[n,ny]).query((P*[n,ny]).reshape(-1,2),k=2,workers=1); m=ix[:,0]%k; dv=(P.reshape(-1,2)-al[ix[:,0]])*[n,ny]
    return (hh[m]*.55+(dv*sl[m]).sum(1)*.42).reshape(N,N).astype(np.float32),(d[:,1]-d[:,0]).reshape(N,N).astype(np.float32)
def rock():
    a=noise(3,131,9,.58); f1,e1=facets(5,161,1.5,.10,5); f2,e2=facets(15,163,1.7,.035,9); f3,e3=facets(46,165,1.4,.012,20); g=noise(60,135,5,.65); st=noise(2,136,7,.55,.4,7); cr=sm(.07,0,e1)*sm(.45,.65,noise(5,137,5)); n01=lambda t:(t-t.min())/(t.max()-t.min())
    h=n01(.30*a+.46*f1+.20*f2+.07*f3+.16*st+.05*g-.10*cr); t=np.clip(.35*h+.25*a+.18*n01(f2)+.12*n01(f3)+.18*g-.05,0,1); c=ramp(t,[(0,(.11,.115,.13)),(.35,(.215,.22,.24)),(.6,(.32,.325,.34)),(1,(.50,.50,.49))]); c=lay(c,sm(.55,.8,noise(4,138,6))*.35,(.33,.29,.24)); c=c*(1-.55*cr-.18*sm(.10,0,e2))[...,None]; c=lay(c,sm(.7,.9,noise(26,139,4))*.25,(.55,.56,.57)); save('rock',c.astype(np.float32),h,np.clip(.62+.3*g,0,1),14,1.5)
def crystal():
    st=noise(20,141,6,.6,1.,.05); fr=sm(.035,0,np.abs(noise(4,142,5,.55)-.5)); fr2=sm(.02,0,np.abs(noise(9,143,5,.55,1,.5)-.5)); cl=noise(3,144,6); c=ramp(np.clip(cl*.8+st*.25,0,1),[(0,(.42,.56,.70)),(.5,(.66,.78,.88)),(1,(.90,.95,.98))]); c=lay(c,np.clip(fr*.10+.35*sm(.55,.8,cl),0,1),(.93,.97,1.)); save('crystal',c,.5+.22*(st-.5)+.10*(cl-.5)-.02*fr,np.clip(.08+.30*cl+.06*fr,0,1),4,.05)
def iron():
    a=noise(12,151,7,.62); b=noise(80,152,3); ru=sm(.52,.72,noise(6,153,6,.6)); c=np.ones((N,N,3),np.float32)*np.array([.17,.17,.18],np.float32)*(.75+.5*a)[...,None]; c=lay(c,ru*.7,(.33,.18,.10)); save('iron',c,.5+.3*(a-.5)+.1*(b-.5)+ru*.08,.45+.4*ru+.1*b,2,.01)
def leaves():
    r=np.random.default_rng(161); S=1024; im=np.zeros((S,S,4),np.float32); hh=np.zeros((S,S),np.float32)
    def leaf(x,y,an,l,tone,z):
        t=np.linspace(0,1,14); w=.36*np.sin(np.pi*t**.8)*(1-t*.25)*l; p=np.stack([t*l,w],1); q=np.stack([t[::-1]*l,-w[::-1]],1); P=np.r_[p,q]@np.array([[np.cos(an),np.sin(an)],[-np.sin(an),np.cos(an)]])+[x,y]; m=np.zeros((S,S),np.uint8); cv2.fillPoly(m,[np.round(P*16).astype(np.int32)],255,cv2.LINE_AA,4); m=m.astype(np.float32)/255; c=np.array(tone)*(.8+.4*r.random()); v=np.zeros((S,S),np.uint8); cv2.line(v,(int(x),int(y)),(int(x+np.cos(an)*l*.95),int(y+np.sin(an)*l*.95)),255,2,cv2.LINE_AA); c2=c*(1+.5*(v/255.)[...,None]); im[...,:3]=im[...,:3]*(1-m[...,None])+c2*m[...,None]; im[...,3]=np.maximum(im[...,3],m)
    im[...,:3]=(.13,.17,.06); im[...,3]=0
    for b in range(9):
        an=-np.pi/2+(b-4)*.33+r.normal()*.08; L=S*(.40+.10*r.random()); x0,y0=S/2,S*.97; ex,ey=x0+np.cos(an)*L*1.0,y0+np.sin(an)*L*1.7; m=np.zeros((S,S),np.uint8); cv2.line(m,(int(x0),int(y0)),(int(ex),int(ey)),255,6,cv2.LINE_AA); m=m/255.; im[...,:3]=im[...,:3]*(1-m[...,None])+np.array((.24,.18,.11))*m[...,None]; im[...,3]=np.maximum(im[...,3],m)
        for q in range(17):
            f=(q+2)/19; leaf(x0+(ex-x0)*f+r.normal()*8,y0+(ey-y0)*f+r.normal()*8,an+(1 if q%2 else -1)*(.55+.4*r.random()),58+45*r.random(),[(.20,.28,.08),(.27,.36,.11),(.34,.42,.14),(.24,.33,.09)][r.integers(4)],q)
    cv2.imwrite(OUT+'/leaves_color.png',(np.clip(im[...,[2,1,0,3]],0,1)*255).astype(np.uint8)); print('leaves')
J=dict(plaster_worn=lambda:plaster(1),wall_stone=wall_stone,rubble=rubble,plaster=plaster,timber=timber,planks=planks,roof=roof,slate=slate,cobble=cobble,dirt=dirt,grass=grass,brick=brick,rock=rock,crystal=crystal,iron=iron,leaves=leaves)
for k,f in J.items():
    if not ONLY or k in ONLY: f()
