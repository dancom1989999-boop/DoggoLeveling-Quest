# One house = one call with its own dice: no two in the town are the same
from kit import *
MATS=['glass_dark','plaster','plaster_worn','in_plaster','in_planks','in_timber','in_cloth','in_brick','timber','rubble','brick','roof_tiles','roof_slate','planks','glass','glass_lit','iron','wall_stone','cloth','crystal']
SIZE=dict(glass_dark=2,plaster=6,plaster_worn=6,in_plaster=6,in_planks=4,in_timber=3,in_cloth=2,in_brick=2.4,timber=3,rubble=4,brick=2.4,roof_tiles=4,roof_slate=4,planks=4,glass=2,glass_lit=2,iron=2,wall_stone=7,cloth=2,crystal=4)
PLASTER=[(1,.97,.90),(.98,.93,.80),(.95,.86,.70),(.93,.90,.84),(.90,.80,.66),(1,.95,.86),(.88,.86,.82),(.96,.88,.76),(.86,.78,.70)]
WOOD=[(1,1,1),(.8,.78,.75),(1.,.86,.7),(.62,.58,.55),(.9,.8,.72)]
SHUT=[(.33,.42,.36),(.45,.27,.20),(.30,.36,.45),(.55,.45,.30),(.42,.40,.36),(.36,.25,.18),(.50,.52,.44)]
Z=V(0,0,1); FL=.30
def mulc(a,k): return tuple(min(1,x*k) for x in a)
def inner_edge(p,i):
    """edges of a roof piece that run up the slope inside the roof are never seen; the ones at the end have the barge boards"""
    d=p[(i+1)%len(p)]-p[i]; return abs(d[2])>.25*np.linalg.norm(d) and len(p)==4 and np.linalg.norm(d)>3 or p[i][2]>max(q[2] for q in p)-.4 and p[(i+1)%len(p)][2]>max(q[2] for q in p)-.4 and max(q[2] for q in p)-min(q[2] for q in p)>1.5
class House:
    def __init__(h,seed,W,D,eave,front=0,open_=(1,1,1,1),kind='house',grand=0.,enter=True):
        h.enter=enter
        r=h.r=np.random.default_rng(seed); b=h.b=Build(MATS,SIZE); h.W,h.D=W,D
        # sides: 0 = -y, 1 = +x, 2 = +y, 3 = -x; open_ says where there is air to look into
        nf=max(2,int(round(eave/4.55))); g=4.5+r.random()*.5; up=(eave*(1+(r.random()-.5)*.14)-g)/(nf-1) if nf>1 else 0; h.eave=g+up*(nf-1); h.off=(r.random()*9,r.random()*9)
        style=r.choice(['fach','fach','fach','plaster','stone','brick','mixed'],p=[.24,.2,.16,.14,.12,.05,.09]); PL='plaster_worn' if r.random()<.22 else 'plaster'; h.PL=PL; ground=r.choice(['rubble','plaster','brick','timber'],p=[.48,.32,.10,.10]); 
        if style=='stone': ground='rubble'
        pl=PLASTER[r.integers(len(PLASTER))]; pl=mulc(pl,.88+.16*r.random()); wd=mulc(WOOD[r.integers(len(WOOD))],.85+.3*r.random()); wall=dict(fach='plaster',plaster='plaster',stone='rubble',brick='brick',mixed='plaster')[style]; tw=pl if wall=='plaster' else mulc((1,.97,.92),.85+.2*r.random()); h.pl,h.wd=pl,wd; h.inner=mulc((1,.95,.86),.72+.25*r.random()); h.shut=SHUT[r.integers(len(SHUT))]; h.has_shut=r.random()<.72; h.pattern=r.integers(5); h.style=style; h.gr=ground; h.box_flowers=r.random()<.35
        jet=r.choice([0,.22,.38,.5],p=[.3,.25,.3,.15]) if style in('fach','mixed') else 0; jx=0 if r.random()<.6 else jet*.5
        x,y=W/2,D/2; z=0.; b.box((0,0,-.9),W+.35,D+.35,.9+FL,'rubble',(.82,.80,.76),skip='bt',off=h.off)                # the foot
        for a,c,e,f in((-x-.175,-y-.175,x+.175,-y),(-x-.175,y,x+.175,y+.175),(-x-.175,-y,-x,y),(x,-y,x+.175,y)): b.face([V(a,c,FL),V(e,c,FL),V(e,f,FL),V(a,f,FL)],'rubble',(.82,.80,.76))
        h.off=h.off; h.stair=0 if front==2 else 2; h.fl=[]; h.part=.06*D*(1 if h.stair==2 else -1)
        lv=[]; h.front=front
        for i in range(nf):
            hh=g if i==0 else up; mat=ground if i==0 else wall; mt=(tw if mat==wall else pl if mat=='plaster' else (.95,.92,.86)); 
            if mat=='timber': mat='planks'; mt=wd
            if i: y+=jet*(1 if i<3 else .4)*(open_[0] or open_[2]) ; x+=jx*(1 if i<3 else 0)
            fr=style in('fach','mixed') and (i>0 or ground=='plaster' and r.random()<.5) and not(style=='mixed' and i<nf-1)
            q=[V(-x,-y,z),V(x,-y,z),V(x,y,z),V(-x,y,z)]
            for s_ in range(4):
                p0,p1=q[s_],q[(s_+1)%4]; h.holes=[]
                h.side(p0,p1,z,hh,i,nf,s_,open_[s_],fr,s_==front,mat); h.panel(p0,p1,hh,mat,mt,i)
            if i and jet: b.face(np.array(q)[::-1],'planks',mulc(wd,.6)); h.joists(x,y,z,jet,open_)
            h.inside(x,y,z,hh,i,nf); lv.append((x,y,z,hh)); z+=hh
        h.inside(x,y,z,9,nf,nf); h.x,h.y,h.z=x,y,z; h.kind=kind; h.roof(style,front,open_)
    def panel(h,p0,p1,hh,mat,mt,i):
        """a wall with its real openings, outside and inside"""
        b=h.b; d=p1-p0; L=math.sqrt(d@d); u=d/L; n=V(u[1],-u[0],0); T=.28; H=sorted(h.holes); it=h.inner; dk=mulc(mt,.80) if i==0 else mt; lo=FL if i==0 else 0.
        def piece(a,c,e,f):
            if c-a<.01 or f-e<.01: return
            q=lambda x,y,o=0.: p0+u*x+Z*y+n*o; b.face([q(a,e),q(c,e),q(c,f),q(a,f)],h.PL if mat=='plaster' else mat,[dk if e<1 else mt]*2+[mt]*2,off=h.off)
            A,C=max(a,T),min(c,L-T); F=min(f,hh-.12)
            if C-A>.01 and F-e>.01: b.face([q(C,max(e,lo),-T),q(A,max(e,lo),-T),q(A,F,-T),q(C,F,-T)],'in_plaster',it,off=h.off)
        if not h.enter: b.face([p0,p1,p1+Z*hh,p0+Z*hh],h.PL if mat=='plaster' else mat,[dk,dk,mt,mt],off=h.off); return
        x=0.
        for a,c,e,f in H:
            piece(x,a,0,hh); piece(a,c,0,e); piece(a,c,f,hh); x=c; q=lambda X,Y,o=0.: p0+u*X+Z*Y+n*o; j=mulc(it,.9)
            b.face([q(a,e),q(a,f),q(a,f,-T),q(a,e,-T)],'in_plaster',j); b.face([q(c,f),q(c,e),q(c,e,-T),q(c,f,-T)],'in_plaster',j); b.face([q(a,f),q(c,f),q(c,f,-T),q(a,f,-T)],'in_plaster',j); b.face([q(c,e),q(a,e),q(a,e,-T),q(c,e,-T)],'in_planks' if e>.5 else 'wall_stone',h.wd if e>.5 else (1,.96,.9))
        piece(x,L,0,hh)
    def inside(h,x,y,z,hh,i,nf):
        """floor, beams of the ceiling below, stairs and the wall between two rooms"""
        if not h.enter: return
        b,r=h.b,h.r; X,Y=x-.28,y-.28; zf=z+(FL if i==0 else 0); s=1 if h.stair==2 else -1; ft=mulc((1,.95,.88),.7+.35*r.random()); R=lambda a,c,e,f,zz,m,t,up=1:b.face([V(a,e,zz),V(c,e,zz),V(c,f,zz),V(a,f,zz)][::up],m,t,V(1,0,0))
        run0,run1=-X+.9,-X+.9+min(5.0,2*X-2.2); y0,y1=sorted((s*(Y-1.15),s*Y))
        if i==0:
            fm='in_planks' if r.random()<.6 else 'wall_stone'; q=h.cellar
            if q: [R(*k_,zf,'in_planks',ft) for k_ in((-X,X,-Y,q[2]),(-X,X,q[3],Y),(-X,q[0],q[2],q[3]),(q[1],X,q[2],q[3]))]
            else: R(-X,X,-Y,Y,zf,fm,ft)
        else:
            a0,a1=run0+.35,run1; e0,e1=(-Y,y0) if s>0 else (y1,Y)
            for zz,up,t in((zf,1,ft),(zf-.22,-1,mulc(ft,.75))): R(-X,X,e0,e1,zz,'in_planks',t,up); R(-X,a0,y0,y1,zz,'in_planks',t,up); R(a1,X,y0,y1,zz,'in_planks',t,up)
            yi=y0 if s>0 else y1
            for p,q in((V(a0,yi,0),V(a1,yi,0)),(V(a0,y0,0),V(a0,y1,0))): b.face([p+Z*(zf-.22),q+Z*(zf-.22),q+Z*zf,p+Z*zf],'in_planks',ft); b.face([q+Z*(zf-.22),p+Z*(zf-.22),p+Z*zf,q+Z*zf],'in_planks',ft)
            for k in range(5): a=-X+.6+(2*X-1.2)*k/4; b.bar(V(a,e0,zf-.33),V(a,e1,zf-.33),V(1,0,0),Z,.22,.24,'in_timber',h.wd,skip='e2')
            b.bar(V(a0,yi,zf+.95),V(a1,yi,zf+.95),V(0,1,0),Z,.10,.10,'in_timber',h.wd); [b.bar(V(a,yi,zf),V(a,yi,zf+.95),V(1,0,0),V(0,1,0),.09,.09,'in_timber',h.wd,skip='e') for a in np.linspace(a0+.05,a1-.05,5)]
        h.fl.append((X,Y,zf))
        if i<nf:
            zt=z+hh; n=15; dz=(zt-zf)/n; dx=(run1-run0)/(n-1)
            for k in range(n-1): a=run0+dx*k; c=a+dx+.05; zz=zf+dz*(k+1); w0,w1=y0+.06,y1; b.face([V(a,w0,zz),V(c,w0,zz),V(c,w1,zz),V(a,w1,zz)],'in_planks',ft,V(0,1,0)); b.face([V(a,w1,zz-dz),V(a,w0,zz-dz),V(a,w0,zz),V(a,w1,zz)],'in_planks',mulc(ft,.8))
            yy=y0+.06 if s>0 else y1-.06; up=V(-(zt-zf),0,run1-run0)/math.hypot(zt-zf,run1-run0); b.bar(V(run0-.05,yy,zf+.05),V(run1,yy,zt-.12),V(0,1,0),up,.08,.34,'in_timber',h.wd); b.bar(V(run0,yy,zf+1.),V(run1,yy,zt+.9),V(0,1,0),up,.08,.08,'in_timber',h.wd)
            if Y>4.5:                                     # two rooms with an open doorway
                yp=h.part-s*.4; T=.09; dx0,dx1=X-2.3,X-1.1; top=zt-.22
                for a,c,e,f in((-X,dx0,zf,top),(dx1,X,zf,top),(dx0,dx1,zf+2.35,top)): b.face([V(a,yp-T,e),V(c,yp-T,e),V(c,yp-T,f),V(a,yp-T,f)],'in_plaster',h.inner); b.face([V(c,yp+T,e),V(a,yp+T,e),V(a,yp+T,f),V(c,yp+T,f)],'in_plaster',h.inner)
                for a in(dx0,dx1): b.bar(V(a,yp,zf),V(a,yp,zf+2.35),V(1,0,0),V(0,1,0),.12,.26,'in_timber',h.wd,skip='e')
                b.bar(V(dx0-.1,yp,zf+2.41),V(dx1+.1,yp,zf+2.41),V(0,1,0),Z,.26,.14,'in_timber',h.wd)
    def joists(h,x,y,z,jet,open_):
        n=max(4,int(2*x/1.1)) if h.enter else 5; 
        for s in(-1,1):
            if not open_[0 if s<0 else 2]: continue
            for i in range(n): a=-x+.25+(2*x-.5)*i/(n-1); h.b.bar((a,s*(y-jet-.15),z-.14),(a,s*(y+.10),z-.14),V(1,0,0),Z,.20,.24,'timber',mulc(h.wd,.8),skip='2' if h.enter else '2e')
    def side(h,p0,p1,z,hh,i,nf,s_,air,fr,front,mat):
        b,r=h.b,h.r; d=p1-p0; L=math.sqrt(d@d); u=d/L; n=V(u[1],-u[0],0); wd=h.wd; P=lambda a,c,o=0.: p0+u*a+Z*c+n*o
        if not air:                                     # nobody sees this side: only the frame at the corners
            if fr: [b.bar(P(a,0,.02),P(a,hh,.02),u,n,.3,.10,'timber',wd,skip='e0') for a in(.15,L-.15)]
            return
        bays=max(2,int(round(L/2.35))); bw=L/bays; t=.24; w,ht=min(1.25,bw*.55),1.75 if hh>4 else 1.5; sill=1.25 if i else 1.45
        free=list(range(bays)); door=-1
        if i==0 and front:
            if s_==1 and h.stair==2 or s_==3 and h.stair==0: free=free[:max(1,int(bays*.45))]
            elif s_==3 or s_==1: free=free[bays-max(1,int(bays*.45)):]
            door=int(r.choice(free)); wide=i==0 and front and r.random()<.16
        if fr:
            T=lambda A,B,ww=t:b.bar(A,B,(np.cross(n,(B-A)/np.linalg.norm(B-A))),n,ww,.13 if front and h.enter else .09,'timber',mulc(wd,.85+.3*r.random()),skip='0e' if front and h.enter else '0e13',off=(r.random()*5,r.random()*5))
            T(P(0,.13,.035),P(L,.13,.035),.3); T(P(0,hh-.13,.035),P(L,hh-.13,.035),.26)
            rail=z>0 or door<0
            for k in range(bays+1): a=min(max(k*bw,.14),L-.14); T(P(a,.2,.03),P(a,hh-.2,.03),.28 if k in(0,bays) else t)
        for k in range(bays):
            c=(k+.5)*bw; a0,a1=k*bw+.12,(k+1)*bw-.12
            if k==door:
                h.door(P(c,0),u,n,min(bw-.3,2.4 if wide else 1.5),FL+2.75,wide,c); 
                if fr: T(P(a0,3.2,.03),P(a1,3.2,.03),.2)
                continue
            win=r.random()<(.86 if i else .62)
            if win: h.window(P(c,sill),u,n,w,ht,i); h.holes.append((c-w/2,c+w/2,sill,sill+ht))
            if fr:
                if win: T(P(a0,sill-.12,.03),P(a1,sill-.12,.03),.17); T(P(a0,sill+ht+.12,.03),P(a1,sill+ht+.12,.03),.17)
                else: T(P(a0,hh*.5,.03),P(a1,hh*.5,.03),.18)
                lo,hi=.26,(sill-.2 if win else hh*.5-.1); q=(h.pattern+k*(h.pattern==3)+(k in(0,bays-1))*2)%5
                if q==0: T(P(a0,lo,.02),P(a1,hi,.02),.15); T(P(a0,hi,.02),P(a1,lo,.02),.15)
                elif q==1: T(P(c,lo,.02),P(c,hi,.02),.15)
                elif q==2: T(P(a0,lo,.02),P(c,hi,.02),.15); T(P(a1,lo,.02),P(c,hi,.02),.15)
                elif q==3: T(P(a0,hi,.02),P(c,lo,.02),.15); T(P(c,lo,.02),P(a1,hi,.02),.15)
                if not win:
                    if k==0 : T(P(a1,hh*.5+.1,.02),P(a0,hh-.26,.02),.16)
                    elif k==bays-1: T(P(a0,hh*.5+.1,.02),P(a1,hh-.26,.02),.16)
                    elif q%2: T(P(c,hh*.5,.02),P(c,hh-.26,.02),.15)
        if not fr and i==0 and mat in('plaster','brick') and r.random()<.6:                       # corner stones
            for a in(.0,L):
                for k in range(int(hh/.55)): l=.75 if k%2 else .45; sgn=1 if a==0 else -1; b.bar(P(a-sgn*.04,k*.55+.27,.02),P(a+sgn*l,k*.55+.27,.02),Z,n,.50,.10,'rubble',skip='0',tint=mulc((1.,.97,.9),.8+.3*r.random()),off=(r.random()*4,r.random()*4))
        if not fr and i and r.random()<.5: b.bar(P(-.05,.05,.05),P(L+.05,.05,.05),Z,n,.28,.16,'wall_stone',(1,.98,.92))
    def window(h,p,u,n,w,ht,i):
        b,r=h.b,h.r; wd=mulc(h.wd,1.15); lit=r.random()<getattr(h,'litp',.06); q=[p-u*w/2+n*.035,p+u*w/2+n*.035,p+u*w/2+Z*ht+n*.035,p-u*w/2+Z*ht+n*.035]; b.face(q,'glass_lit' if lit else 'glass' if h.enter else 'glass_dark',uv=[[0,0],[1,0],[1,1],[0,1]])
        F=lambda a,c,ww,d,sk='e':b.bar(a,c,(np.cross(n,(c-a)/np.linalg.norm(c-a))),n,ww,d if h.enter else d*.5,'timber',wd,skip=sk if h.enter else 'e013')
        for s in(-1,1): F(p+u*s*w/2+n*.06,p+u*s*w/2+Z*ht+n*.06,.13,.16)
        F(p-u*w/2+Z*ht+n*.07,p+u*w/2+Z*ht+n*.07,.15,.18); b.bar(p-u*(w/2+.14)+n*.10,p+u*(w/2+.14)+n*.10,n,Z,.30,.11,'timber' if i else 'wall_stone',wd if i else (1,.97,.9),skip='' if h.enter else 'e3')
        F(p+n*.05,p+Z*ht+n*.05,.07,.07,'e13'); F(p-u*w/2+Z*ht*.62+n*.05,p+u*w/2+Z*ht*.62+n*.05,.06,.07,'e13')
        if h.has_shut and r.random()<.9:
            sw=w*.5
            for s in(-1,1):
                if r.random()<.05: continue
                a=r.random()*.35 if r.random()<.75 else .9; dirn=u*s*math.cos(a)+n*math.sin(a); e=p+u*s*(w/2+.05)+n*.07; c=e+dirn*sw; o=np.cross(dirn,Z)*.05*s; t=mulc(h.shut,1.35*(.85+.3*r.random())); A=[e+Z*.03,c+Z*.03,c+Z*(ht-.03),e+Z*(ht-.03)]; A=A if s>0 else A[::-1]; b.face(A,'planks',t,Z); b.face([x-o for x in A[::-1]],'planks',t,Z); 
                for zz in((.25,.75) if h.enter else (.5,)): b.bar(e+Z*ht*zz-o*1.4,c+Z*ht*zz-o*1.4,Z,-o/np.linalg.norm(o),.12,.05,'timber',t,skip='e013')
        if h.box_flowers and i and r.random()<.7: 
            b.bar(p-u*w*.45+n*.24-Z*.08,p+u*w*.45+n*.24-Z*.08,n,Z,.24,.24,'planks',mulc(h.wd,.9)); h.flowers.append((p+n*.24+Z*.10,u,w*.45)) if hasattr(h,'flowers') else None
    flowers=[]; cellar=None; enter=True
    def door(h,p,u,n,w,ht,wide,cc):
        b,r=h.b,h.r; t=mulc(h.shut,1.2) if r.random()<.6 else h.wd; arch=r.random()<.45 and not getattr(h,'flat',0); ht=ht-.35 if arch else ht; ar=6; k=[math.pi*i/ar for i in range(ar+1)]; h.holes.append((cc-w/2,cc+w/2,FL,ht)); f=V(0,0,FL)
        if arch:
            b.face([p+u*math.cos(a)*w/2+Z*(ht+math.sin(a)*w*.28)+n*.03 for a in k],'planks',t,Z)
            for i in range(ar): a,c=k[i],k[i+1]; q=lambda a,g:p+u*math.cos(a)*(w/2+g)+Z*(ht+math.sin(a)*(w*.28+g)); A=[q(a,0),q(a,.34),q(c,.34),q(c,0)]; b.hexa([x-n*.02 for x in A][::-1],[x+n*.14 for x in A][::-1],'wall_stone',mulc((1,.96,.88),.85+.25*r.random()),off=(i*.37,0))
            for s in(-1,1): b.bar(p+u*s*(w/2+.17)-Z*.1,p+u*s*(w/2+.17)+Z*ht,u,n,.34,.28,'wall_stone',(1,.96,.88))
        else:
            for s in(-1,1): b.bar(p+u*s*(w/2+.1)+n*.06-Z*.1,p+u*s*(w/2+.1)+n*.06+Z*ht,u,n,.22,.24,'timber',h.wd)
            b.bar(p-u*(w/2+.22)+n*.08+Z*(ht+.1),p+u*(w/2+.22)+n*.08+Z*(ht+.1),Z,n,.24,.28,'timber',h.wd)
        # the door stands open, into the house
        if not h.enter:
            b.face([p-u*w/2+f+n*.04,p+u*w/2+f+n*.04,p+u*w/2+Z*ht+n*.04,p-u*w/2+Z*ht+n*.04],'planks',t,Z); [b.bar(p-u*w*.45+n*.06+Z*zz,p+u*w*.25+n*.06+Z*zz,Z,n,.09,.04,'iron',skip='e013') for zz in(.75,ht-.6)]; b.bar(p+u*w*.36+n*.05+Z*1.4,p+u*w*.36+n*.12+Z*1.4,u,Z,.06,.14,'iron')
        hs=-1 if cc<2.2 else 1 if r.random()<.5 else -1; lw=w/2 if wide else w
        for s in(() if not h.enter else (-1,1) if wide else (hs,)):
            a=math.radians(r.uniform(78,112)); e=p+u*s*(w/2-.03)-n*.27+f+Z*.02; dr=-u*s*math.cos(a)-n*math.sin(a); o=np.cross(dr,Z)*.05; H_=ht-FL-.04; c=e+dr*(lw-.05); A=[e-o,c-o,c+o,e+o]; A=A if np.cross(A[1]-A[0],A[2]-A[1])[2]>0 else A[::-1]; b.hexa(A,[x+Z*H_ for x in A],'planks',t,Z)
            for zz in(.35,H_*.72): b.bar(e+dr*.05+Z*zz,c-dr*.25+Z*zz,Z,o/.05,.09,.13,'iron',skip='e')
            b.bar(c-dr*.12-o*2.6+Z*1.1,c-dr*.12+o*2.6+Z*1.1,dr,Z,.05,.05,'iron')
        for i in range(0 if getattr(h,'flat',0) else 2): b.bar(p-u*(w/2+.45-.12*i)+n*(.50-.22*i)+Z*(.03+.14*i),p+u*(w/2+.45-.12*i)+n*(.50-.22*i)+Z*(.03+.14*i),n,Z,.95-.40*i,.24,'wall_stone',(.92,.9,.84))
        if r.random()<.30 and not getattr(h,'flat',0):                                # a little roof over the door
            zt=ht+.55; A=[p-u*(w/2+.6)+Z*(zt+.55),p-u*(w/2+.6)+n*1.25+Z*zt,p+u*(w/2+.6)+n*1.25+Z*zt,p+u*(w/2+.6)+Z*(zt+.55)]; b.face(A,h.rm if hasattr(h,'rm') else 'roof_tiles',(1,1,1),u); b.face([x-Z*.14 for x in A[::-1]],'planks',h.wd); b.bar(A[1]-Z*.07,A[2]-Z*.07,n,Z,.08,.16,'timber',h.wd)
            for s in(-1,1): b.bar(p+u*s*(w/2+.4)+Z*(zt-1),p+u*s*(w/2+.4)+n*1.05+Z*(zt-.02),u,Z,.12,.14,'timber',h.wd)
        if not getattr(h,'flat',0) and (wide or r.random()<.10): h.sign(p+u*(w/2+.8)+Z*(ht+.7),n,u)
    def sign(h,p,n,u):
        b,r=h.b,h.r; b.bar(p,p+n*1.5,u,Z,.06,.06,'iron'); b.bar(p-Z*.6,p+n*.7,u,Z,.05,.05,'iron'); t=mulc(SHUT[r.integers(len(SHUT))],1.4); c=p+n*.95-Z*.62; k=6 if r.random()<.5 else 4
        R=[c+n*math.cos(a)*.48+Z*math.sin(a)*.48 for a in [math.pi*2*(i+.5)/k for i in range(k)]]; b.face([x+u*.04 for x in R],'planks',t); b.face([x-u*.04 for x in R[::-1]],'planks',t); [b.bar(p+n*q,p+n*q-Z*.3,u,n,.03,.03,'iron') for q in(.7,1.2)]
    def slab(h,pts,mat,tint,u,th=.22):
        """a piece of roof with a thickness; pts from the eave along, counter-clockwise from above"""
        b=h.b; p=[np.asarray(x,float) for x in pts]; b.face(p,mat,tint,u,h.off); b.face([x-Z*th for x in p[::-1]],'in_planks',mulc(h.wd,.7))
        for i in range(len(p)):
            j=(i+1)%len(p); d_=p[j]-p[i]
            if inner_edge(p,i): continue
            b.face([p[i]-Z*th,p[j]-Z*th,p[j],p[i]],'timber',mulc(h.wd,.9))
    def roof(h,style,front,open_):
        b,r=h.b,h.r; x,y,z=h.x,h.y,h.z; slate=r.random()<.10; h.rm=rm='roof_slate' if slate else 'roof_tiles'; k=.80+.34*r.random(); warm=r.random(); rt=(k,k*(.90+.10*warm),k*(.82+.18*warm)); pitch=math.radians(r.uniform(45,58)); hr=x*math.tan(pitch); hr=min(hr,8.5); ov=.55+.35*r.random(); oy=.45+.45*r.random(); kind=r.choice(['gable','half','hip','bell','cross'],p=[.44,.26,.08,.14,.08]); h.rk=kind; 
        if h.kind=='gable': kind='gable'
        sl=hr/x; ex=x+ov; ez=z-ov*sl; Y=y+oy; sag=.05+.16*r.random(); h.hr=hr; top=z+hr; U=V(0,1,0); seg=4 if h.enter else 2; ys=[-Y+2*Y*i/seg for i in range(seg+1)]; dz=lambda q:-sag*(1-(q/Y)**2); hc=hr*(.30+.2*r.random()) if kind=='half' else hr if kind=='hip' else 0; hy=hc*.62 if kind=='half' else x*.95 if kind=='hip' else 0
        kick=.9 if kind=='bell' else 0                    # a softer slope at the foot
        for s in(-1,1):
            def pt(q,f): xx=ex*(1-f); return V(s*xx,q,(ez+(top-ez)*f)+dz(q)+(kick*(1-f)**5*.6 if kick else 0))
            fs=[0,.22,1] if kick else [0,1]
            cut=1-(hc/(top-ez)) if hc else 1
            for a,c in zip(ys[:-1],ys[1:]):
                for f0,f1 in zip(fs[:-1],fs[1:]):
                    p=[pt(a,f0),pt(c,f0),pt(c,f1),pt(a,f1)]
                    if hc:                                # the end leans back
                        lim=lambda q,f:(np.sign(q)*(Y-hy*max(0,(f-cut)/(1-cut)))) if abs(abs(q)-Y)<1e-6 else q
                        if f1==1 and abs(a)==Y: p=[pt(a,f0),pt(c,f0),pt(c,1),pt(lim(a,1),1),pt(a,cut)]
                        elif f1==1 and abs(c)==Y: p=[pt(a,f0),pt(c,f0),pt(c,cut),pt(lim(c,1),1),pt(a,1)]
                    if s<0: p=p[::-1]
                    h.slab(p,rm,rt,U)
        ry=Y-hy
        if hc:
            for s in(-1,1): e=s*Y; f=cut; zz=ez+(top-ez)*f; w=ex*(1-f); p=[V(-w,e,zz),V(w,e,zz),V(0,s*ry,top+dz(ry))]; p=p if s<0 else p[::-1]; h.slab(p,rm,rt,V(1,0,0)); b.bar(V(-w,e-s*.02,zz-.15),V(w,e-s*.02,zz-.15),U,Z,.12,.26,'timber',h.wd)
            for s in(-1,1):
                for t in(-1,1): f=cut; a=V(t*ex*(1-f),s*Y,ez+(top-ez)*f+.05); c=V(0,s*ry,top+dz(ry)+.05); d=(c-a)/np.linalg.norm(c-a); si=np.cross(d,Z); si/=np.linalg.norm(si); b.bar(a,c,si,np.cross(si,d),.32,.14,rm,mulc(rt,.85),skip='')
        n=max(3,int(2*ry/1.3)) if h.enter else 2                            # ridge tiles
        for i in range(n): a=-ry+2*ry*i/n; c=-ry+2*ry*(i+1)/n; b.bar(V(0,a,top+dz(a)+.05),V(0,c+.06,top+dz(c)+.09),V(1,0,0),Z,.42,.16,rm,mulc(rt,.8+.2*r.random()),skip='0' if h.enter else '0e',off=(r.random()*4,0))
        # the gables
        for s in(-1,1):
            if kind=='hip': continue
            zc=z+hr-hc if hc else top; w1=x*(1-(zc-z)/hr); p=[V(-x,s*y,z),V(x,s*y,z)]+([V(w1,s*y,zc-.05),V(-w1,s*y,zc-.05)] if hc else [V(0,s*y,top-.05)]); p=p if s<0 else p[::-1]; gw=style=='mixed' or r.random()<.22; gm='planks' if gw else ('plaster' if style!='stone' else 'rubble'); b.face(p,h.PL if gm=='plaster' else gm,mulc(h.wd,1.1) if gw else h.pl if gm=='plaster' else (.95,.92,.86),Z if gw else None,h.off); b.face([a_-V(0,s*.2,0) for a_ in p[::-1]],'in_planks',h.wd,Z) if h.enter else None
            air=open_[0 if s<0 else 2]; nn=V(0,s,0); uu=V(-s,0,0) if s>0 else V(1,0,0)
            for t in(-1,1):                               # barge boards
                f=1-(hc/(top-ez) if hc else 0); b.bar(V(t*ex,s*(Y+.04),ez-.10),V(t*ex*(1-f),s*(Y+.04),ez+(top-ez)*f-.10),V(-t*sl,0,1)/math.hypot(1,sl)*1.,nn,.34,.09,'timber',mulc(h.wd,1.1))
            if not air: continue
            T=lambda a,c,ww=.22:b.bar(a+nn*.03,c+nn*.03,np.cross(nn,(c-a)/np.linalg.norm(c-a)),nn,ww,.12 if h.enter else .09,'timber',mulc(h.wd,.85+.3*r.random()),skip='0e' if h.enter else '0e13')
            if not gw and style in('fach','mixed','plaster') and (style!='plaster' or r.random()<.5):
                T(V(-x,s*y,z+.12),V(x,s*y,z+.12),.3); zz=hr*.46; ww=x*(1-zz/hr); T(V(-ww,s*y,z+zz),V(ww,s*y,z+zz))
                for a in np.linspace(-x*.62,x*.62,4 if x>5 else 3): T(V(a,s*y,z+.2),V(a*.99,s*y,z+min(zz,hr*(1-abs(a)/x)-.15)),.18)
                if zc-z-zz>1.2: T(V(0,s*y,z+zz),V(0,s*y,zc-.3),.2); T(V(-ww*.8,s*y,z+zz),V(-.1,s*y,z+zz+(zc-z-zz)*.55),.16); T(V(ww*.8,s*y,z+zz),V(.1,s*y,z+zz+(zc-z-zz)*.55),.16)
            if hr>3.6: 
                c=r.choice([1,2]) if x>4 and hr>5 else 1; [h.window(V(a,s*y,z+.75),uu,nn,.95,1.35,1) for a in ([0] if c==1 else [-1.35,1.35])]
            if r.random()<.10 and zc-z>4: b.bar(V(0,s*(y-.2),zc-.7),V(0,s*(y+1.7),zc-.55),V(1,0,0),Z,.24,.28,'timber',h.wd); b.bar(V(0,s*(y+1.5),zc-.7),V(0,s*(y+1.5),zc-3),V(1,0,0),nn,.05,.05,'cloth',(.6,.5,.35))
        # dormers
        for s in(-1,1):
            nd=r.choice([0,1,2,3],p=[.34,.32,.26,.08]) if y>4 and kind!='bell' or y>7 else r.integers(0,2); nd=min(nd,int(2*ry/3.4)); sh=r.random()<.4
            for i in range(nd): h.dormer(s,(-ry+2*ry*(i+.5)/nd)*.86+(r.random()-.5)*.5,z,x,sl,sh,rt,rm)
        for i in range(r.choice([1,2,3],p=[.55,.35,.10])): h.chimney((r.random()*2-1)*x*.42,(r.random()*2-1)*ry*.8,z,hr,x)
    def dormer(h,s,yy,z,x,sl,shed,rt,rm):
        b,r=h.b,h.r; w=.80+.2*r.random(); zb=z+.9; ht=1.65; xf=(x-(zb-z)/sl)+.05; X=lambda zz:max(.0,x-(zz-z)/sl); N=V(s,0,0); f=lambda xx,a,zz:V(s*xx,yy+a*w,zz); sg=lambda p:p if s>0 else p[::-1]; pl=mulc(h.pl,.95)
        rise=.55 if shed else w*1.05; zt=zb+ht; b.face(sg([f(xf,-1,zb-.4),f(xf,1,zb-.4),f(xf,1,zt),f(xf,-1,zt)]),'plaster',pl)
        for a in(-1,1): q=[f(xf,a,zb-.4),f(xf,a,zt),f(X(zt),a,zt),f(X(zb-.4),a,zb-.4)]; b.face(q if (a*s)>0 else q[::-1],'planks',h.wd)
        h.window(V(s*(xf+.0),yy,zb),V(0,1 if s>0 else -1,0),N,w*1.35,1.3,1); o=.32
        if shed:
            z2=zt+(xf-0)*.0+1.0; xb=X(z2); A=[f(xf+.5,-1.28,zt-.05),f(xf+.5,1.28,zt-.05),f(xb,1.28,z2),f(xb,-1.28,z2)]; h.slab(sg(A),rm,rt,V(0,1,0),.14)
            for a in(-1,1): q=[f(xf,a,zt-.05),f(X(z2),a,z2-.1),f(X(zt),a,zt-.05)]; b.face(q,'planks',h.wd); b.face(q[::-1],'planks',h.wd)
        else:
            zr=zt+rise; b.face(sg([f(xf,-1,zt),f(xf,1,zt),f(xf,0,zr)]),'plaster',pl)
            for a in(-1,1): e=1.3; ze=zt-(e-1)*rise; A=[f(xf+.4,a*e,ze),f(xf+.4,0,zr+.06),f(X(zr)-.1,0,zr+.06),f(X(ze)-.1,a*e,ze)]; A=A if a*s<0 else A[::-1]; h.slab(A[::-1],rm,rt,N,.12)
            b.bar(f(xf+.42,0,zr+.10),f(X(zr),0,zr+.10),V(0,1,0),Z,.26,.12,rm,mulc(rt,.8))
    def chimney(h,cx,cy,z,hr,x):
        b,r=h.b,h.r; w,d=.85+.45*r.random(),.85+.9*r.random(); zb=z+hr*(1-abs(cx)/x)-1.2; zt=z+hr+.7+1.3*r.random(); m='brick' if r.random()<.7 else 'rubble'; t=mulc((1,.95,.9),.75+.35*r.random()); b.box((cx,cy,zb),w,d,zt-zb,m,t,skip='bt',off=(r.random()*3,0)); b.box((cx,cy,zt),w+.22,d+.22,.18,m,mulc(t,.8),skip=''); b.box((cx,cy,zt+.18),w+.05,d+.05,.16,'rubble',(.6,.58,.55)); n=1+int(d>1.2)
        for i in range(n): c=V(cx,cy+(i-(n-1)/2)*.62,zt+.34); R=[[c+V(math.cos(a)*q,math.sin(a)*q,zz) for a in np.arange(6)*math.pi/3] for q,zz in((.20,0),(.16,.5),(.2,.55))]; b.tube(R,'brick',(1.,.82,.7),'t')
def glass(n):
    m=bpy.data.materials.new(n); m.use_nodes=True; P=m.node_tree.nodes['Principled BSDF']; P.inputs['Base Color'].default_value=(.035,.045,.055,1) if n!='glass_lit' else (.9,.55,.2,1); P.inputs['Roughness'].default_value=.10; cutout(m,.32 if n=='glass' else .8) if n!='glass_dark' else None; P.inputs['Specular IOR Level'].default_value=.7
    if n=='glass_lit': P.inputs['Emission Color'].default_value=(1,.62,.26,1); P.inputs['Emission Strength'].default_value=1.2
    m.surface_render_method='BLENDED' if n=='glass' else 'DITHERED'; return m
def cloth(n):
    m=bpy.data.materials.new(n); m.use_nodes=True; t=m.node_tree; P=t.nodes['Principled BSDF']; a=t.nodes.new('ShaderNodeVertexColor'); a.layer_name='Tint'; t.links.new(a.outputs[0],P.inputs['Base Color']); P.inputs['Roughness'].default_value=.92; return m
SPECIAL.update(glass_dark=glass,glass=glass,glass_lit=glass,cloth=cloth,plaster=lambda n:pbr(n,n,vary=.10),roof_tiles=lambda n:pbr(n,n,vary=.18,strength=1.2),rubble=lambda n:pbr(n,n,vary=.10),wall_stone=lambda n:pbr(n,n,vary=.20))

# ---- furniture: a few sets for every size of room, shared by many houses ----
class Room(Build):
    def __init__(q,seed): super().__init__(MATS,SIZE); q.r=np.random.default_rng(seed); q.w=mulc(WOOD[q.r.integers(5)],1.1)
    def b(q,x,y,z,sx,sy,sz,m='in_planks',t=None,a=0.,skip='b',tp=1.): q.box((x,y,z),sx,sy,sz,m,t or mulc(q.w,.85+.3*q.r.random()),a,skip,tp,(q.r.random()*3,q.r.random()*3))
    def table(q,x,y,L=1.9,W=.95,a=0.):
        c,s=math.cos(a),math.sin(a); q.b(x,y,.74,L,W,.07,a=a,skip=''); [q.b(x+i*(L/2-.14)*c-j*(W/2-.12)*s,y+i*(L/2-.14)*s+j*(W/2-.12)*c,0,.09,.09,.74,'in_timber',a=a,skip='bt') for i in(-1,1) for j in(-1,1)]
        for i in(-1,1):
            for k in range(1 if L<1.6 else 2): o=(k-.5)*.8 if L>=1.6 else 0; X,Y=x+o*c-i*(W/2+.28)*s,y+o*s+i*(W/2+.28)*c; q.chair(X,Y,a+(math.pi if i>0 else 0)+(q.r.random()-.5)*.4)
        for k in range(3): q.pot(x+(q.r.random()-.5)*L*.7*c,y+(q.r.random()-.5)*W*.5,.81,.07+.05*q.r.random())
        q.b(x,y,.81,.06,.06,.16,'in_cloth',(.93,.88,.72))
    def chair(q,x,y,a):
        c,s=math.cos(a),math.sin(a); q.b(x,y,.42,.42,.42,.05,a=a,skip=''); [q.b(x+i*.17*c-j*.17*s,y+i*.17*s+j*.17*c,0,.05,.05,.42,'in_timber',a=a,skip='bt') for i in(-1,1) for j in(-1,1)]; q.b(x+.19*s,y-.19*c,.47,.42,.04,.5,a=a)
    def pot(q,x,y,z,r_=.1): t=[(.62,.40,.28),(.75,.72,.65),(.35,.42,.45)][q.r.integers(3)]; q.tube([[V(x+math.cos(a)*r_*k,y+math.sin(a)*r_*k,z+h_*r_*2) for a in np.arange(7)*2*math.pi/7] for h_,k in((0,.6),(.4,1),(.8,.8),(1,.9))],'in_cloth',t)
    def barrel(q,x,y,z=0,r_=.36): q.tube([[V(x+math.cos(a)*r_*k,y+math.sin(a)*r_*k,z+h_*r_*2.6) for a in np.arange(10)*2*math.pi/10] for h_,k in((0,.82),(.3,1),(.7,1),(1,.82))],'in_planks',q.w,'t'); [q.tube([[V(x+math.cos(a)*r_*1.02,y+math.sin(a)*r_*1.02,z+h_*r_*2.6) for a in np.arange(10)*2*math.pi/10] for h_ in(g,g+.06)],'iron') for g in(.27,.67)]
    def shelf(q,x,y,a,w=1.5,h_=2.1):
        c,s=math.cos(a),math.sin(a); f=lambda u,v:(x+u*c-v*s,y+u*s+v*c)
        for i in(-1,1): q.b(*f(i*w/2,0),0,.05,.36,h_,a=a)
        for k in range(5):
            z=.12+k*(h_-.2)/4; q.b(*f(0,0),z,w,.34,.04,a=a,skip='')
            if k<4: [(q.pot(*f(-w/2+.2+j*.3,0),z+.04,.07+.06*q.r.random()) if q.r.random()<.5 else q.b(*f(-w/2+.2+j*.3,0),z+.04,.10+.1*q.r.random(),.2,.16+.12*q.r.random(),'in_cloth',mulc(SHUT[q.r.integers(7)],1.2),a)) for j in range(int((w-.2)/.3)) if q.r.random()<.75]
        q.b(*f(0,-.17),0,w,.03,h_,a=a)
    def bed(q,x,y,a,w=1.1):
        c,s=math.cos(a),math.sin(a); f=lambda u,v:(x+u*c-v*s,y+u*s+v*c); q.b(*f(0,0),.12,w,2.0,.26,a=a,skip=''); q.b(*f(0,.98),0,w+.1,.08,1.05,a=a); q.b(*f(0,-.98),0,w+.1,.08,.62,a=a); q.b(*f(0,0),.38,w-.06,1.88,.18,'in_cloth',(.86,.82,.74),a,tp=.95); q.b(*f(0,-.3),.50,w+.02,1.25,.13,'in_cloth',mulc(SHUT[q.r.integers(7)],1.25),a,tp=.94); q.b(*f(0,.68),.55,w*.7,.42,.14,'in_cloth',(.93,.90,.84),a,tp=.8)
    def chest(q,x,y,a): q.b(x,y,0,1.1,.55,.5,a=a); q.b(x,y,.5,1.14,.6,.14,a=a,tp=.86); c,s=math.cos(a),math.sin(a); [q.b(x+i*.35*c,y+i*.35*s,0,.06,.62,.655,'iron',(1,1,1),a,tp=.93) for i in(-1,1)]
    def wardrobe(q,x,y,a): c,s=math.cos(a),math.sin(a); q.b(x,y,0,1.35,.6,2.1,a=a); q.b(x,y,2.1,1.5,.72,.12,'in_timber',a=a,skip=''); [q.b(x+i*.33*c-.31*s,y+i*.33*s+.31*c,.12,.6,.04,1.85,'in_timber',mulc(q.w,1.2),a) for i in(-1,1)]
    def hearth(q,x,y,a):
        c,s=math.cos(a),math.sin(a); f=lambda u,v:(x+u*c-v*s,y+u*s+v*c); [q.b(*f(i*.72,0),0,.36,.8,1.25,'in_brick',(.9,.86,.8),a) for i in(-1,1)]; q.b(*f(0,0),1.25,1.9,.95,.2,'in_timber',a=a,skip=''); q.b(*f(0,-.1),1.45,1.5,.65,2.3,'in_plaster',(.86,.8,.7),a,tp=.55); q.b(*f(0,-.3),0,1.1,.1,1.25,'in_brick',(.3,.27,.25),a); q.b(*f(0,.0),0,1.1,.8,.06,'rubble',(.5,.48,.46),a); [q.b(*f((k-1)*.14,.02),.08+.05*(k%2),.62,.10,.10,'in_timber',(.55,.5,.45),a+(k-1)*.35) for k in range(3)]; q.b(*f(0,0),.14,.30,.20,.10,'glass_lit',(1,1,1),a,tp=.4)
    def rug(q,x,y,w,d,t): q.b(x,y,.012,w,d,.012,'in_cloth',t); q.b(x,y,.024,w*.82,d*.8,.008,'in_cloth',mulc(t,1.5))
    def crate(q,x,y,z,s_,a): q.b(x,y,z,s_,s_,s_*.9,a=a); [q.b(x,y,z+k,s_*1.04,s_*1.04,.08,'in_timber',a=a,skip='') for k in(0.,s_*.84)]
    def sack(q,x,y,z=0,k=1.): q.tube([[V(x+math.cos(a)*k*rr*(1+.12*math.sin(a*3+x)),y+math.sin(a)*k*rr,z+hh*k) for a in np.arange(9)*2*math.pi/9] for hh,rr in((0,.26),(.12,.33),(.42,.30),(.62,.13),(.72,.17))],'in_cloth',mulc((.62,.53,.38),.8+.4*q.r.random()),'t')
def furniture(X,Y,part,s,kind,seed):
    """X, Y: half the room; s: +1 when the stairs are at the +y wall"""
    q=Room(seed); r=q.r; f=-s*Y; two=Y>4.5; yp=part-s*.4 if two else s*(Y-1.3); mid=(f+yp)/2; e=lambda k:X-k; P=math.pi
    if kind=='down':
        q.hearth(-e(.55),mid,-P/2); q.table(-e(2.9),mid,2.0 if abs(yp-f)>4 else 1.4,.95,P/2 if abs(yp-f)>4.5 else 0.); q.barrel(e(.5),f+s*.6); q.barrel(e(.55),f+s*1.35,0,.30)
        if two: q.b(-1.0,yp-s*.42,0,2.2,.55,.92); q.b(-1.0,yp-s*.42,.92,2.3,.65,.06,'in_timber',skip=''); [q.pot(-1.0+k*.45,yp-s*.42,.98,.10+.05*r.random()) for k in(-2,-1,1,2)]; [q.sack(-e(.5),yp+s*(.6+.7*k)) for k in range(2)]; [q.crate(-e(1.5),yp+s*.6,k*.63,.7-.12*k,.2*k) for k in range(2)]; q.shelf(0.4,yp+s*.30,0 if s>0 else P,1.7)
        if r.random()<.6: q.rug(-e(2.9),mid,2.6,1.9,mulc(SHUT[r.integers(7)],.9))
    elif kind=='up':
        q.bed(-e(1.25),f+s*.75,P/2); q.chest(-e(3.4),f+s*.45,0 if s>0 else P); q.wardrobe(e(.45),mid+s*.2,P/2); q.table(1.0,f+s*.75,1.1,.7); q.rug(-.2,mid,2.4,1.5,mulc(SHUT[r.integers(7)],.9))
        if two: q.bed(-e(1.2),yp+s*.85,P/2,.95); q.shelf(-.6,yp+s*.32,0 if s>0 else P,1.3); q.chest(1.2,yp+s*.45,0)
    else:
        for k in range(5): q.crate((r.random()*2-1)*X*.42,f+s*(1+r.random()*(2*Y-4)),0,.5+.45*r.random(),r.random()*3)
        for k in range(4): q.sack((r.random()*2-1)*X*.45,f+s*(1+r.random()*(2*Y-4)),0,.8+.4*r.random())
        q.barrel(-X*.4,f+s*1.2); q.chest(X*.3,f+s*1.4,.3)
    return q

def lit(tex,k):
    """indoors: the same picture with a little lamp light of its own, so rooms are never black"""
    def f(n):
        m=pbr(n,tex) if tex else cloth(n); t=m.node_tree; P=t.nodes['Principled BSDF']; src=P.inputs['Base Color'].links[0].from_socket; x=t.nodes.new('ShaderNodeMix'); x.data_type='RGBA'; x.blend_type='MULTIPLY'; x.inputs[0].default_value=1; x.inputs[7].default_value=(1,.78,.52,1); t.links.new(src,x.inputs[6]); t.links.new(x.outputs[2],P.inputs['Emission Color']); P.inputs['Emission Strength'].default_value=k; return m
    return f
SPECIAL.update(in_plaster=lit('plaster',.10),in_planks=lit('planks',.14),in_timber=lit('timber',.14),in_cloth=lit(None,.12),in_brick=lit('brick',.12),plaster_worn=lambda n:pbr(n,n,vary=.10))
