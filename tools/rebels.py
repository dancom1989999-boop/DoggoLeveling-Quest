# Captain Rusk, her six kinds of soldiers and their weapons. Writes rebels.txt, the same way of writing as pets.txt:
#   python3 rebels.py <art folder>/rebels.txt
# 1 = a metre. They look to +z, their feet are at 0 and their right side is +x. A soldier is about 1.75 m and at most 700 triangles in the normal graphics.
# Groups: b hips, chest and coat; h head; u f right upper arm and forearm with the hand; v g the same on the left; 1 3 right thigh and shin with the boot; 2 4 the left ones.
# e = what is in the right hand (short sword, her sabre), K = what is in her left hand (her pistol): they hang on the forearm and turn at the hand, their blade or barrel goes to +z.
# p = where a part turns. The forearm hangs on the upper arm and the shin on the thigh.
import sys
L=[]
def pet(i,name,*piv): L.append(f'pet {i}|{name}|walk|0|0'); L.extend('p %s %g %g %g'%p for p in piv)
def p(s,g,x,y,z,sx,sy,sz,c,rx=0,ry=0,rz=0): L.append(f"{s} {g} {x:g} {y:g} {z:g} {sx:g} {sy:g} {sz:g} {rx:g} {ry:g} {rz:g} {c}")
MIR={'u':'v','f':'g','1':'2','3':'4'}
def two(s,g,x,y,z,sx,sy,sz,c,rx=0,ry=0,rz=0):               # on both sides
    p(s,g,x,y,z,sx,sy,sz,c,rx,ry,rz); p(s,MIR.get(g,g),-x,y,z,sx,sy,sz,c,rx,-ry,-rz)
def joints(w=1.,h=1.): return [(g,round(x*w*s,3),round(y*h,3),z) for a,b,x,y,z in(('u','v',.215,1.42,0),('f','g',.24,1.14,0),('1','2',.1,.9,0),('3','4',.105,.49,0)) for g,s in((a,1),(b,-1))]+[('h',0,round(1.5*h,3),0)]
def held(g,x,y,z,what):                                         # a weapon with its grip here
    for q in what: p(q[0],g,round(q[1]+x,4),round(q[2]+y,4),round(q[3]+z,4),*q[4:])
BOOT,BELT,STEEL='3B2E26','4A3626','B9C0CA'
B=lambda *v:('b',)+v
SWORD=[B(0,0,0,.016,.018,.06,BELT),B(0,0,.07,.075,.014,.014,'6E6A62'),B(0,0,.3,.008,.03,.22,STEEL),B(0,0,.545,.007,.021,.03,STEEL,45),B(0,0,-.07,.02,.024,.018,'6E6A62')]
SABRE=[B(0,0,0,.018,.02,.075,'35302E'),B(0,0,.085,.05,.045,.012,'E8B53A'),B(0,-.055,.01,.012,.008,.08,'E8B53A'),B(0,.004,.3,.009,.03,.21,'D5DBE3',-2),B(0,.03,.68,.008,.028,.19,'D5DBE3',-7),B(0,.066,.92,.007,.02,.07,'D5DBE3',-14),B(0,0,-.085,.024,.026,.018,'E8B53A')]
# a heavy pistol with a drum, wood and brass: hers, and what your flare gun turns into. The mouth of the barrel is at 0 .055 .34
PISTOL=[B(0,-.03,-.005,.017,.06,.026,'6B4226',14),B(0,.045,.03,.021,.034,.085,'4A4E57'),B(0,.055,.21,.014,.016,.12,'5E646F'),B(0,.055,.325,.019,.021,.015,'E8B53A'),('c',0,.04,.06,.036,.05,.036,'E8B53A',90),B(0,.083,-.045,.007,.018,.01,'35302E',-25),B(0,.08,.3,.005,.01,.007,'35302E'),B(0,-.012,.055,.005,.005,.032,'35302E'),B(0,.004,.088,.005,.018,.005,'35302E')]
# shirt, vest, trousers, skin, hair, scarf. Plain work clothes in brown and grey, each with something of their own
KINDS=[('8C7B62','5E5140','4C4A46','D9A57E','4A2F1E','7A5B3A'),('77756F','54534F','5A4A38','8A5A3C','1F1A18','94897A'),('A08C6C','6B4F36','55565A','EBC3A0','B07A3E','6E6E6A'),
       ('6A5B49','7B7770','423E3A','C58B62','2A2320','A58A5C'),('8F8D88','5C4632','5F5648','F0CDB0','8C3F22','55504A'),('705F4C','8A7C66','4E5054','6E4530','3A3532','83796A')]
for k,(shirt,vest,leg,skin,hair,scarf) in enumerate(KINDS):
    pet('sold%d'%k,'Soldier',*joints(),('e',.24,.89,.01)); held('e',.24,.89,.01,SWORD)
    # hips, chest, a vest that is laced at the front, belt with a pouch, padded shoulders
    p('b','b',0,.95,0,.155,.09,.1,leg); p('b','b',0,1.15,0,.165,.14,.105,shirt); p('b','b',0,1.35,-.005,.19,.11,.115,shirt)
    p('b','b',0,1.24,.012,.172,.19,.112,vest); p('b','b',0,1.25,.127,.012,.16,.004,shirt); p('b','b',0,1.03,0,.17,.026,.12,BELT); p('b','b',.02,1.03,.122,.03,.03,.006,STEEL)
    p('b','b',-.13,.98,.1,.045,.05,.03,BELT); two('b','b',.185,1.44,0,.06,.03,.085,vest,0,0,-14); p('b','b',0,1.485,0,.055,.04,.055,skin)
    # head: round, a nose, two eyes, hair
    p('s','h',0,1.625,.005,.092,.118,.105,skin); p('b','h',0,1.61,.112,.013,.022,.014,skin); two('b','h',.036,1.64,.101,.014,.01,.008,'221C1A'); two('b','h',.036,1.663,.1,.02,.005,.008,hair)
    if k==0: p('s','h',0,1.665,-.022,.098,.092,.1,hair); p('b','h',0,1.5,.005,.09,.035,.09,scarf)                                              # short hair and a scarf
    elif k==1: p('b','h',0,1.725,-.01,.092,.035,.1,scarf); p('b','h',0,1.7,.1,.075,.008,.04,scarf); p('b','h',0,1.62,-.085,.08,.09,.02,hair)      # a flat cap
    elif k==2: p('s','h',0,1.675,-.02,.1,.09,.105,hair); p('b','h',0,1.57,-.13,.03,.11,.025,hair,-8); p('b','h',0,1.48,-.135,.02,.02,.02,scarf)   # a ponytail
    elif k==3: p('b','h',0,1.688,0,.098,.02,.11,scarf); p('s','h',0,1.68,-.015,.093,.08,.098,hair); p('b','h',0,1.535,.075,.055,.035,.03,hair)     # a headband and a beard
    elif k==4: p('s','h',0,1.665,-.025,.108,.1,.105,hair); two('b','h',.092,1.575,-.03,.02,.085,.04,hair); p('b','b',0,1.47,.07,.075,.025,.05,scarf)  # red hair to the chin
    else: p('c','h',0,1.74,-.01,.104,.075,.112,vest); p('b','h',0,1.68,0,.104,.022,.112,BELT)                                                     # a leather cap
    if k in(1,4): p('b','b',0,1.2,-.15,.12,.14,.045,BELT); p('b','b',0,1.36,-.15,.125,.035,.05,scarf)                                             # a small pack
    if k in(0,3): p('b','b',0,1.24,.0,.028,.27,.122,BELT,0,0,40)                                                                                 # a strap across the chest
    if k==5: two('b','b',.09,.86,.0,.075,.09,.115,vest)                                                                                            # a short apron
    # arms with rolled up sleeves, hands
    two('b','u',.235,1.29,0,.05,.145,.055,shirt); two('b','u',.24,1.165,0,.056,.028,.061,vest if k%2 else shirt)
    two('b','f',.24,1.03,0,.037,.11,.04,skin); two('b','f',.24,.965,0,.043,.03,.046,BELT); two('b','f',.24,.89,.01,.035,.05,.045,skin)
    # legs and boots
    two('b','1',.1,.71,0,.072,.2,.082,leg); two('b','3',.105,.36,0,.056,.14,.062,leg); two('b','3',.105,.2,0,.062,.13,.07,BOOT); two('b','3',.105,.04,.04,.062,.04,.125,BOOT)
# ---- Captain Rusk: broad, a long rust-red coat with three big buckles, a shaved head with one grey braid ----
CO,CD,CL,SK,GR,DK,BR='A34A28','7F361D','C2693E','C98F6B','A9A9A6','35302E','E8B53A'
pet('rusk','Captain Rusk',*joints(1.32,1.09),('5',0,1.4,.215),('6',0,1.22,.23),('7',0,1.04,.215),('e',.317,.975,.01),('K',-.317,.975,.01)); held('e',.317,.975,.01,SABRE); held('K',-.317,.975,.01,PISTOL)
p('b','b',0,1.03,0,.225,.11,.15,CD); p('b','b',0,1.25,.01,.235,.16,.165,CO); p('b','b',0,1.47,0,.265,.12,.155,CO); p('s','b',0,1.42,.05,.23,.16,.14,CO); p('b','b',0,1.075,0,.235,.034,.175,DK)
p('b','b',0,1.22,.17,.04,.26,.014,CD); two('b','b',.27,1.565,0,.095,.034,.12,CL,0,0,-12); two('b','b',.31,1.55,0,.075,.018,.1,DK,0,0,-16)
two('b','b',.1,1.62,.05,.075,.075,.03,CL,-12,24); p('b','b',0,1.64,-.075,.125,.085,.03,CL,10); p('b','b',0,1.6,0,.07,.05,.07,SK)
# the coat hangs down in four pieces, open at the front, with a lighter edge
for s in(1,-1): p('b','b',s*.125,.76,.1,.095,.25,.022,CO,-6,s*10,s*4); p('b','b',s*.225,.76,-.01,.022,.25,.125,CD,0,0,s*7); p('b','b',s*.125,.74,-.135,.12,.27,.022,CO,7,0,s*3); p('b','b',s*.13,.505,.125,.1,.014,.026,CL,-6,s*10,s*4); p('b','b',s*.13,.47,-.17,.125,.014,.026,CL,7,0,s*3)
# head: shaved, thick brows, a scar, a big jaw, the braid from the back of her head over her shoulder
p('s','h',0,1.79,0,.112,.14,.125,SK); p('b','h',0,1.7,.045,.08,.045,.07,SK); p('s','h',0,1.775,.13,.022,.03,.026,SK); two('b','h',.043,1.805,.117,.016,.011,.01,'221C1A'); two('b','h',.045,1.832,.12,.028,.009,.012,GR,0,0,10)
p('b','h',0,1.715,.118,.034,.007,.006,'7A4636'); p('b','h',.062,1.76,.1,.004,.035,.012,'E3B79A',0,20,18); two('s','h',.113,1.775,0,.018,.034,.024,SK); two('s','h',.118,1.735,0,.012,.012,.012,BR); p('s','h',0,1.865,-.07,.06,.05,.055,GR)
for i,(x,y,z) in enumerate(((.0,1.83,-.125),(.03,1.76,-.15),(.07,1.69,-.15),(.12,1.63,-.12),(.155,1.57,-.05),(.165,1.5,.03),(.165,1.42,.09))): p('s','h',x,y,z,.05-.003*i,.052,.05-.003*i,GR if i%2 else 'C4C4C0')
p('b','h',.165,1.365,.1,.02,.024,.02,BR)
two('b','u',.31,1.41,0,.075,.165,.08,CO); two('b','f',.317,1.17,0,.062,.1,.068,CO); two('b','f',.317,1.075,0,.076,.034,.082,CL); two('s','f',.317,.975,.01,.05,.062,.058,DK)
two('b','1',.132,.77,0,.088,.22,.1,DK); two('b','3',.139,.4,0,.074,.15,.082,DK); two('b','3',.139,.24,0,.082,.16,.09,'4A2E20'); two('b','3',.139,.045,.05,.082,.045,.155,'4A2E20'); two('b','3',.139,.39,.0,.09,.022,.098,CL)
for g,y,z in(('5',1.4,.215),('6',1.22,.23),('7',1.04,.215)): p('b',g,0,y,z,.085,.06,.014,BR); p('b',g,0,y,z+.012,.05,.032,.008,DK); p('b',g,0,y,z+.02,.012,.05,.008,'FFE08A')
# ---- the pistol on its own, and what flies around ----
pet('rk_pistol','Pistol'); held('b',0,0,0,PISTOL)
pet('rk_bullet','bullet'); p('b','b',0,0,0,.022,.022,.16,'FFD56A'); p('b','b',0,0,-.32,.01,.01,.2,'FF9A3D')
pet('rk_flash','flash'); p('c','b',0,0,.12,.07,.16,.07,'FFE08A',90); p('b','b',0,0,.04,.13,.012,.03,'FFD56A'); p('b','b',0,0,.04,.012,.13,.03,'FFD56A')
pet('rk_aim','red line'); p('b','b',0,0,.5,.5,.5,.5,'FF3B30')           # 1 thick, from 0 to 1 along z: scaled to .012 .012 the distance
pet('rk_lane','the way of her lunge'); p('b','b',0,.02,.5,.5,.015,.5,'C43A22'); [p('b','b',0,.036,.12+.19*i,.32,.004,.035,'FFB07A') for i in range(5)]     # 1 wide and 1 long
open(sys.argv[1],'w').write("# Captain Rusk, her soldiers and their weapons, made by tools/rebels.py of the Quest version. The same way of writing as pets.txt.\n"+'\n'.join(L)+'\n')
n={}
for l in L:
    if l[:4]=='pet ': cur=l[4:].split('|')[0]; n[cur]=0
    elif l[0]!='p': n[cur]+={'b':12,'c':24,'s':64}[l[0]]
print({k:v for k,v in n.items()})
