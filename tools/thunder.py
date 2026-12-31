# The thunder spears: the spear that flies (tspear) and the frame under the handle that carries it (track). Writes both to the end of beasts.txt; then run assets.py.
#   python3 thunder.py <art folder>
import sys,math
STEEL,BRIGHT,DARK,BLACK,BRASS,RED,LEATHER=0x8E97A3,0xDCE2EA,0x4A515C,0x23272E,0xB98A3C,0x8E2A24,0x4B3222
O=[]
def part(s,at,size,turn,c): O.append('%s b '%s+' '.join('%g'%round(v,4) for v in (*at,*size,*turn))+' %06X'%c)
def tube(z0,z1,r,c,x=0,y=0): part('y',(x,y,(z0+z1)/2),(r,(z1-z0)/2,r),(90,0,0),c)
def cone(z0,z1,r,c,back=False): part('c',(0,0,(z0+z1)/2),(r,(z1-z0)/2,r),(-90 if back else 90,0,0),c)
def box(at,size,c,turn=(0,0,0)): part('b',at,size,turn,c)
O.append('pet tspear|thunder spear|walk|0|0')            # its middle is at 0, its point along +z, 1.3 long
tube(-.58,.12,.030,STEEL); tube(-.44,-.40,.034,DARK); tube(-.12,-.08,.034,DARK)
tube(.10,.15,.042,BRASS); tube(.15,.36,.046,DARK); tube(.19,.21,.048,RED); tube(.30,.32,.048,RED); tube(.36,.385,.050,BRASS)
cone(.385,.70,.046,BRIGHT); tube(-.64,-.56,.038,BLACK); cone(-.70,-.62,.034,DARK,True)
for a in range(4):
    x,y=math.sin(a*math.pi/2+.785),math.cos(a*math.pi/2+.785)
    box((x*.05,y*.05,-.55),(.0035,.030,.055),DARK,(0,0,-math.degrees(a*math.pi/2+.785)))
part('s',(0,0,-.70),(.012,.012,.012),(0,0,0),BRASS)
O.append('pet track|spear frame|walk|0|0')               # the hand is at 0 and points along +z; the spear lies at y -0.135
box((0,-.048,.02),(.014,.034,.045),DARK); box((0,-.084,.12),(.017,.007,.30),STEEL); box((0,-.092,.12),(.008,.005,.29),BLACK)
for z in (-.08,.16,.38):
    tube(z-.016,z+.016,.043,DARK,0,-.135) ; box((0,-.100,z),(.010,.012,.014),BRASS)
part('y',(0,-.105,-.19),(.030,.026,.030),(0,0,90),BLACK); part('y',(0,-.105,-.19),(.020,.031,.020),(0,0,90),BRASS)   # the drum with the cord
box((0,-.062,-.12),(.022,.006,.05),LEATHER)
O.append('pet tcord|cord|walk|0|0')                       # 1 long, from 0 along +z
part('b',(0,0,.5),(.0035,.0035,.5),(0,0,0),0x2B2F36)
f=sys.argv[1]+'/beasts.txt'; keep=[]; skip=False
for l in open(f).read().split('\n'):
    if l.startswith('pet '): skip=l.split('|')[0] in('pet tspear','pet track','pet tcord')
    if not skip and l: keep.append(l)
open(f,'w').write('\n'.join(keep+O)+'\n')
