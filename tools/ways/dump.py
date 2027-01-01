import sys,os,time; sys.path.insert(0,'/root/rig'); import room; from room import *
MODS='/root/nav/mods'
os.makedirs(MODS,exist_ok=True)
os.environ['RIGMODS']=MODS
class NP(PC):
    def __init__(s,name):
        home='/tmp/rig_home_nav_%s'%name; os.system('rm -rf "%s"'%home); Peer.__init__(s,name,['mono','--debug','Peer.exe',home],'/root/nav/pc/run'); s.mods=[MODS+'/DoggoLeveling.dll',MODS+'/DoggoMaps.dll']; s.home=home
J={'forest_game':('Multi_TitanForest',None),'forest_big':('Multi_TitanForest',('Forest.Set','b1')),'shig_game':('Multi_Shiganshina',None),'shig_new':('Multi_Shiganshina',('TownMap.Set','b1')),'shig_old':('Multi_Shiganshina',('TownMap.SetOld','b1')),
 'utg_game':('Multi_UtgardKeep',None),'utg_keep':('Multi_UtgardKeep',('Utgard.Choose','i1')),'utg_grey':('Multi_UtgardKeep',('Utgard.Choose','i2')),'camp_game':('Multi_Training',None),'camp_whole':('Multi_Training',('Camp.Choose','i2')),'camp_small':('Multi_Training',('Camp.Choose','i1')),'cave_game':('Multi_CrystalCaves',None)}
for n in sys.argv[1:] or J:
    m,c=J[n]; r=Room(map=m,real=True); p=r.join(NP('nav')); r.run(2)
    if c: print(n,p.do(*c))
    r.dt=1/20.
    r.run(40 if c else 3)
    if n=='utg_grey' or n=='utg_keep': print(p.get('Utgard.all'),p.get('Utgard.standing'))
    k=0
    spots=[(0,0)] if n!='forest_big' else [(x,z) for x in range(-900,901,300) for z in range(-900,901,300)]
    for x,z in spots:
        if n=='forest_big': r.move(p,x,30,z); r.run(6)
        print(n,x,z,p.ask('solids /root/nav/col/%s%s.bin'%(n,'_%d'%k if k else ''))); k+=1
    print(p.bad()[:3]); r.close()
