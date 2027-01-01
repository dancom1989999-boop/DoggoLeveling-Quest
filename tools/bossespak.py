# Puts the data of the seven bosses that come with a flare into one file: doggobosses.pak, which lies beside libdoggoleveling.so on the headset. src/bosspak.inc reads it.
# Their code stays in the mod; only their shapes, pictures and voices are here. Run it BEFORE the build, every time one of these files or src/sounds.pak has changed:
#   python3 quest/tools/bossespak.py quest/src quest/out/doggobosses.pak <version>
# It also writes two files beside the sources:
#   src/sounds_core.pak     sounds.pak without the voices of the seven: this is what the mod itself carries (sfx.c)
#   bosses/bosssounds.pak   those voices, in the same form: it goes into doggobosses.pak
# src/sounds.pak itself stays whole, so the tools that add sounds to it work as before.
import struct,sys,os
src,out,ver=sys.argv[1:4]
FILES=['ape.pak','apetex.bin','eren.pak','erentex.bin','erencrystal.pak','porco.pak','falco.pak','jawtex.bin','bert.pak','colotex.bin','rod.pak','rodtex.bin','ymir.pak','ymirtex.bin','founder.pak','foundertex.bin']
# every sound that only ape.c, eren.c, jaw.c, colossal.c, rod.c, ymir.c and founder.c play. A sound that anything else plays too must not be here.
SOUNDS='''beastintro beastyell beasthurt beastworry beastkill1 beastkill2 beastkill3 beastkill4 erenroar erenbreak erenhurt1 erenhurt2 erenhurt3 erenkill1 erenkill2
coloroar colohurt1 colohurt2 colohurt3 colokill1 colokill2 cologrowl1 cologrowl2 colostep1 colostep2 coloslam1 coloslam2 coloswing porroar porhurt1 porhurt2 porhurt3 porkill porgrowl1 porgrowl2
falroar falhurt1 falhurt2 falhurt3 falkill falcall1 falcall2 rodrroar rodrhurt1 rodrhurt2 rodrkill1 rodrgrowl1 rodrdrag rodrburst ymirglow ymirhurt1 ymirhurt2 ymirkill1 ymirscream ymirsigh1 ymirsigh2 ymirspike
founroar founhurt1 founhurt2 founkill founcreak1 founcreak2 founstab founspike founrain founstep'''.split()
b=open(src+'/sounds.pak','rb').read(); n=struct.unpack_from('<i',b)[0]; p=4; core=[]; boss=[]
for i in range(n):
    l=struct.unpack_from('<i',b,p+12)[0]; name=b[p:p+12].split(b'\0')[0].decode(); (boss if name in SOUNDS else core).append(b[p:p+16+l]); p+=16+l
assert p==len(b) and len(boss)==len(SOUNDS),'sounds.pak: %d of %d boss sounds found'%(len(boss),len(SOUNDS))
def write(path,data):                                         # not touched when it is the same: the build copies by date
    if not os.path.exists(path) or open(path,'rb').read()!=data: open(path,'wb').write(data)
write(src+'/sounds_core.pak',struct.pack('<i',len(core))+b''.join(core))
bd=os.path.join(os.path.dirname(os.path.abspath(src)),'bosses'); os.makedirs(bd,exist_ok=True); write(bd+'/bosssounds.pak',struct.pack('<i',len(boss))+b''.join(boss))
names=[(f,src+'/'+f) for f in FILES]+[('bosssounds.pak',bd+'/bosssounds.pak')]; at=64+32*len(names); head=b'';body=b''
for n,path in names:
    d=open(path,'rb').read(); pad=-(at+len(body))%16; body+=b'\0'*pad; head+=struct.pack('<24s2i',n.encode(),at+len(body),len(d)); body+=d
all_=at+len(body); os.makedirs(os.path.dirname(os.path.abspath(out)),exist_ok=True); whole=struct.pack('<4si16s2i32x',b'DGBP',1,ver.encode(),len(names),all_)+head+body
# A new file beside it, then put in its place, and nothing at all when it is the same: a game (or a player of the rig) that has the old one open keeps reading the old one.
# Written over where it lay, the players of the rig that were in a fight just then died (SIGSEGV in the middle of a test).
if not os.path.exists(out) or open(out,'rb').read()!=whole: open(out+'.new','wb').write(whole); os.replace(out+'.new',out)
print(out,ver,len(names),'files',round(all_/1e6,1),'MB;','sounds: %d stay in the mod (%.1f MB), %d go with the bosses (%.1f MB)'%(len(core),sum(map(len,core))/1e6,len(boss),sum(map(len,boss))/1e6))
