# The thunder spears: the spear that flies (tspear), the frame under the handle that carries it (track) and the cord. Writes all three to the end of beasts.txt; then run assets.py.
#   python3 thunder.py <art folder>
# After the picture of the maker of the mod: a long smooth tube, a pointed nose with a dark groove behind it, two clamp rings with a mount under the front one, and a tail that gets wider.
# One dark grey: BODY for all of it, the others are only a little lighter or darker, so that you see its shape.
import sys,math
BODY,RING,DARK,GROOVE,CORD=0x3C3F43,0x45484D,0x33363A,0x1E2023,0x2B2D31
O=[]
def part(s,at,size,turn,c): O.append('%s b '%s+' '.join('%g'%round(v,4) for v in (*at,*size,*turn))+' %06X'%c)
def tube(z0,z1,r,c,x=0,y=0): part('y',(x,y,(z0+z1)/2),(r,(z1-z0)/2,r),(90,0,0),c)
def cone(z0,z1,r,c,back=False): part('c',(0,0,(z0+z1)/2),(r,(z1-z0)/2,r),(-90 if back else 90,0,0),c)
def box(at,size,c,turn=(0,0,0)): part('b',at,size,turn,c)
FRONT,BACK=.375,.03                                      # where its two clamps are
O.append('pet tspear|thunder spear|walk|0|0')            # its middle is at 0, its point along +z, 1.3 long
tube(-.58,.533,.038,BODY)
tube(.533,.552,.032,GROOVE)                              # the groove, and the nose behind it: a round shoulder, then the point
tube(.552,.560,.039,BODY); cone(.560,.65,.039,BODY)
for z,w in ((FRONT,.036),(BACK,.034)):
    tube(z-w,z+w,.0425,RING); tube(z-w-.004,z-w,.040,GROOVE); tube(z+w,z+w+.004,.040,GROOVE)
box((0,-.047,FRONT),(.020,.012,.034),RING); box((0,-.064,FRONT-.006),(.013,.010,.024),DARK)       # the mount under the front one
box((0,-.044,BACK),(.018,.006,.030),RING)
for z in (-.014,.014): part('y',(0,-.050,BACK+z),(.0045,.003,.0045),(0,0,0),DARK)                 # two bolts
for i in range(8): tube(-.61+.004*i,-.606+.004*i,.0475-.0011*i,BODY)                              # the tail gets wider
tube(-.632,-.606,.0475,BODY); tube(-.642,-.632,.044,BODY); tube(-.648,-.642,.037,DARK)
O.append('pet track|spear frame|walk|0|0')               # the middle of the grip is at 0 and points along +z; the spear lies at y -0.135, its middle right below
box((0,-.060,-.012),(.011,.034,.030),DARK)               # from the grip down
box((0,-.0885,(FRONT+BACK)/2-.02),(.012,.005,(FRONT-BACK)/2+.075),DARK)
for z in (FRONT,BACK): box((0,-.0925,z),(.014,.007,.024),RING)
part('y',(0,-.105,-.19),(.024,.018,.024),(0,0,90),DARK); part('y',(0,-.105,-.19),(.012,.021,.012),(0,0,90),RING)   # the drum with the cord
box((0,-.090,-.12),(.008,.005,.07),DARK)
O.append('pet tcord|cord|walk|0|0')                       # 1 long, from 0 along +z
part('b',(0,0,.5),(.0035,.0035,.5),(0,0,0),CORD)
f=sys.argv[1]+'/beasts.txt'; keep=[]; skip=False
for l in open(f).read().split('\n'):
    if l.startswith('pet '): skip=l.split('|')[0] in('pet tspear','pet track','pet tcord')
    if not skip and l: keep.append(l)
open(f,'w').write('\n'.join(keep+O)+'\n')
