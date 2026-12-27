# The capture the flag arena: two forts, a bridge in the middle, cover, and a line that shows whose half it is. Writes flags.txt.
import sys
L=[]
def b(x,y,z,hx,hy,hz,c,solid=1,turn=(0,0,0),name='-'): L.append('b '+' '.join('%g'%round(v,3) for v in(x,y,z,hx,hy,hz,*turn))+f' {c} {solid} {name}')
RED,BLUE='D63C3A','306CD6'
def both(x,y,z,hx,hy,hz,c,solid=1,turn=(0,0,0)):              # the same for both teams, turned half around
    b(x,y,z,hx,hy,hz,c.replace('TEAM',RED).replace('DARK','8E2422'),solid,turn)
    b(-x,y,-z,hx,hy,hz,c.replace('TEAM',BLUE).replace('DARK','1D4488'),solid,(turn[0],turn[1]+180,turn[2]))
b(0,-.5,0,38,.5,24,'@p_ground')
for s in(1,-1):                                               # the fence, and walls you can't see above it
    b(0,3,24.25*s,38.5,3,.25,'@p_fence'); b(38.25*s,3,0,.25,3,24.5,'@p_fence'); b(0,10,24.25*s,38.5,4,.25,'none'); b(38.25*s,10,0,.25,4,24.5,'none')
b(0,14.25,0,38.5,.25,24.5,'none')
b(0,.02,0,.12,.02,24,'F2F4F8',0)                              # the middle line
for z in(-20,-10,10,20): b(0,.03,z,.45,.02,.45,'F2F4F8',0,(0,45,0))
# ---- a fort ----
both(31,.5,0,4.6,.5,5.6,'C9B48C')                             # its floor, one metre up
both(31,1.01,0,4.5,.02,5.5,'E2D2AE',0)
both(24.9,.44,0,1.75,.1,2.2,'B59C70',1,(0,0,-16.2))           # ramps: front, left and right
both(31,.44,7.3,1.6,.1,1.95,'B59C70',1,(16.2,0,0)); both(31,.44,-7.3,1.6,.1,1.95,'B59C70',1,(-16.2,0,0))
both(31,1.05,0,1.5,.06,1.5,'TEAM',0); both(31,1.1,0,1.05,.06,1.05,'F2F4F8',0); both(31,1.16,0,.4,.1,.4,'DARK',0)
both(26.65,1.65,3.9,.2,.65,1.6,'@p_wood'); both(26.65,1.65,-3.9,.2,.65,1.6,'@p_wood')      # low walls to hide behind
both(26.65,2.33,3.9,.26,.06,1.66,'TEAM',0); both(26.65,2.33,-3.9,.26,.06,1.66,'TEAM',0)
both(35.45,2.4,0,.2,1.4,5.5,'@p_wood'); both(35.4,3.86,0,.28,.08,5.6,'TEAM',0)
for x,z in((26.7,5.7),(26.7,-5.7),(35.4,5.7),(35.4,-5.7)):    # towers on the corners
    both(x,2.3,z,.42,2.3,.42,'8A7450'); both(x,4.75,z,.62,.18,.62,'DARK',0); both(x,5.3,z,.05,.45,.05,'E8EAF0',0); both(x-.33,5.5,z,.3,.2,.02,'TEAM',0)
# ---- cover on the way ----
both(19.5,1.2,10,.2,1.2,3.2,'@p_wood'); both(19.5,2.46,10,.26,.06,3.26,'TEAM',0)
both(19.5,1.2,-10,.2,1.2,3.2,'@p_wood'); both(19.5,2.46,-10,.26,.06,3.26,'TEAM',0)
both(15.5,.75,3.2,.75,.75,.75,'@p_wood',1,(0,18,0)); both(15.7,.6,-4,.6,.6,.6,'@p_wood',1,(0,-12,0)); both(17,.45,-3.1,.45,.45,.45,'@p_wood',1,(0,30,0))
both(12,1,18.5,2.6,1,.2,'@p_wood'); both(25,1,17.5,.2,1,2.4,'@p_wood'); both(25,1,-17.5,.2,1,2.4,'@p_wood')
both(10.5,.8,-14.5,.8,.8,.8,'@p_wood',1,(0,25,0)); both(10.4,2.05,-14.4,.45,.45,.45,'@p_wood',1,(0,-10,0)); both(32,.7,15.5,.7,.7,.7,'@p_wood',1,(0,12,0)); both(32,.7,-15.5,.7,.7,.7,'@p_wood',1,(0,-20,0))
for x,z,r in((8,9.5,1.1),(13.5,-8.5,.9),(22.5,21,1.2),(6.5,-20.5,1.3)):            # rocks
    both(x,.55,z,r,.6,r*.8,'7C828E',1,(6,33,4)); both(x+.3,1,z-.2,r*.6,.5,r*.55,'949AA6',1,(-8,70,10)); both(x-.5,.4,z+.5,r*.5,.45,r*.5,'68707C',1,(10,12,-9))
# ---- the bridge over the middle, 2.4 m up, with a way through under it ----
b(0,2.3,0,3,.12,3.2,'B59C70'); b(0,2.43,0,2.95,.02,3.15,'E2D2AE',0)
for s in(1,-1):
    b(6.52*s,1.16,0,3.78,.12,1.7,'B59C70',1,(0,0,-18.1*s))   # long ramps on both sides
    for z in(-3.1,3.1): b(2.7*s,1.1,z,.3,1.1,.3,'8A7450'); 
    b(0,2.95,3.15*s,3,.5,.08,'@p_wood')
    b(1.9*s,.9,13.5,.2,.9,1.9,'@p_wood',1,(0,24*s,0)); b(1.9*s,.9,-13.5,.2,.9,1.9,'@p_wood',1,(0,-24*s,0))
open(sys.argv[1],'w').write('# the capture the flag arena. b x y z  half sizes  turn  colour, @picture or none  1 = solid  name\n'+'\n'.join(L)+'\n'); print(len(L),'pieces')
# ---- a scoreboard over both long fences: the same lights as in the gym ----
import os
G=os.path.join(os.path.dirname(os.path.abspath(sys.argv[1])),'gym.txt'); more=[]
for s,t in((1,0),(-1,180)):
    more.append(f'b 0 9.5 {24.12*s:g} 5.2 2.1 0.08 0 {t} 0 141824 0 -'); more.append(f'b 0 11.7 {24.1*s:g} 5.35 0.1 0.12 0 {t} 0 C9B48C 0 -'); more.append(f'b 0 7.3 {24.1*s:g} 5.35 0.1 0.12 0 {t} 0 C9B48C 0 -')
    for x in(-4.6,4.6): more.append(f'b {x*s:g} 6.6 {24.12*s:g} 0.14 0.7 0.1 0 {t} 0 8A7450 0 -')
    for l in open(G):
        a=l.split()
        if len(a)>12 and a[0]=='b' and len(a[12])==2 and a[12][0] in '0123' and a[12][1] in 'abcdefg':
            a[1]='%g'%(float(a[1])*s); a[3]='%g'%((float(a[3])+3.2)*s); a[8]=str(t); more.append(' '.join(a))
open(sys.argv[1],'a').write('\n'.join(more)+'\n'); print(len(more),'pieces for the scoreboards')
