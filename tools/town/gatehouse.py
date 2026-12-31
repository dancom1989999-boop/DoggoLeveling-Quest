# The two river tunnels stood out of the inner wall of Shiganshina like loose pipes: each gets a stone house around it, up to the wall.  python3 gatehouse.py <townwall.pak> <out> [out 2]
import sys,zlib,struct,numpy as np
A=lambda *p:np.array(p,float)
def quad(o,P,n):
    P=[A(*p) for p in P]; g=np.cross(P[1]-P[0],P[2]-P[0])
    if g@A(*n)<0: P.reverse()
    o+=[P[0],P[1],P[2],P[0],P[2],P[3]]
IN=[(-9.45,0),(-9.45,18.6),(-7.85,22.2),(-5.65,24.3),(-2.7,25.7),(2.7,25.7),(5.65,24.3),(7.85,22.2),(9.45,18.6),(9.45,0)]      # the opening of a tunnel, seen from its middle
def house(o,cx,z0,z1,w=15.6,h=31.5,lip=1.1):
    F=lambda x,y,z:(cx+x,y,z)
    out=[]                                                      # where the rectangle around it is, for each corner of the opening
    for x,y in IN: k=min(w/max(abs(x),1e-6),(h-9)/max(y-9,1e-6)) if y>9 else w/abs(x); out.append((max(-w,min(w,x*k)),y if y<=18.6 else min(h,9+(y-9)*k)))
    out[1]=(-w,18.6); out[-2]=(w,18.6); out[4]=(-2.7,h); out[5]=(2.7,h); out[3]=(-10.,h); out[6]=(10.,h); out[2]=(-w,h); out[7]=(w,h)
    for i in range(len(IN)-1): quad(o,[F(*IN[i],z0),F(*IN[i+1],z0),F(*out[i+1],z0),F(*out[i],z0)],(0,0,-1))
    for i in range(len(IN)-1): a,b=IN[i],IN[i+1]; n=A(-(a[0]+b[0])/2,14-(a[1]+b[1])/2 if 0<i<8 else 0,0); quad(o,[F(*a,z0),F(*b,z0),F(*b,z0+2.2),F(*a,z0+2.2)],n)
    for s in(-1,1): quad(o,[F(s*w,0,z0),F(s*w,0,z1),F(s*w,h,z1),F(s*w,h,z0)],(s,0,0))
    # a ledge around its top, and battlements
    W=w+lip; Z=z0-lip; H=h+2.2
    quad(o,[F(-W,h,Z),F(W,h,Z),F(W,H,Z),F(-W,H,Z)],(0,0,-1)); quad(o,[F(-W,H,Z),F(W,H,Z),F(W,H,z1),F(-W,H,z1)],(0,1,0)); quad(o,[F(-W,h,Z),F(W,h,Z),F(W,h,z0),F(-W,h,z0)],(0,-1,0))
    for s in(-1,1): quad(o,[F(s*W,h,Z),F(s*W,h,z1),F(s*W,H,z1),F(s*W,H,Z)],(s,0,0)); quad(o,[F(s*w,h,z0),F(s*W,h,z0),F(s*W,h,z1),F(s*w,h,z1)],(0,-1,0))
    B=[]
    for x in np.linspace(-W+1.6,W-1.6,6): B.append((x,Z+1.1,1.6,1.1))
    for s in(-1,1): B+=[(s*(W-1.1),z,1.1,1.6) for z in np.arange(Z+7,z1-14,5.6)]
    for x,z,a,b in B:
        y0,y1=H,H+2.4; q=[(x-a,z-b),(x+a,z-b),(x+a,z+b),(x-a,z+b)]; quad(o,[F(p[0],y1,p[1]) for p in q],(0,1,0))
        for i in range(4): p,r=q[i],q[(i+1)%4]; quad(o,[F(p[0],y0,p[1]),F(r[0],y0,r[1]),F(r[0],y1,r[1]),F(p[0],y1,p[1])],((p[0]+r[0])/2-x,0,(p[1]+r[1])/2-z))
HOUSES=[(-305.25,290.6,330.),(-269.25,328.6,364.)]
# what is solid of it, for the code of both versions: middle, half size
def solids(cx,z0,z1,w=15.6,h=31.5,lip=1.1):
    zm,zh=(z0+z1)/2,(z1-z0)/2; return [((cx+s*(w+12.05)/2,h/2,zm),((w-12.05)/2,h/2,zh)) for s in(-1,1)]+[((cx,h+1.1-1.6,zm-lip/2),(w+lip,2.7,zh+lip/2))]+[((cx+s*13.3,26.,zm),(2.3,5.5,zh)) for s in(-1,1)]
if __name__=='__main__':
    b=open(sys.argv[1],'rb').read(); n=struct.unpack_from('<i',b)[0]; r=zlib.decompressobj(-15).decompress(b[4:])[:n]; o=[]
    for h in HOUSES: house(o,*h)
    v=np.array(o).reshape(-1,3,3); L=list(v); o=[]
    while L:                                                     # small enough for the light on its corners
        t=L.pop(); e=[np.linalg.norm(t[(i+1)%3]-t[i]) for i in range(3)]; i=int(np.argmax(np.round(e,2)))
        if e[i]<=20: o.append(t); continue
        a,c,d=t[i],t[(i+1)%3],t[(i+2)%3]; m=(a+c)/2; L+=[np.array([a,m,d]),np.array([m,c,d])]
    r+=np.round(np.concatenate(o)*64).astype('<i2').tobytes(); c=zlib.compressobj(9,zlib.DEFLATED,-15); k=struct.pack('<i',len(r))+c.compress(r)+c.flush(); k+=b'\0'*(-len(k)%4)
    for f in sys.argv[2:]: open(f,'wb').write(k)
    print(len(o),'new triangles',len(k)); [print('            { %.2ff, %.2ff, %.2ff, %.2ff, %.2ff, %.2ff },'%(*a,*h)) for q in HOUSES for a,h in solids(*q)]
