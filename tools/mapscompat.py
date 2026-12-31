# Everything that the published Doggo Maps calls in DoggoLeveling must still be there, letter for letter.   mapscompat.py DoggoLeveling.dll DoggoMaps.dll
import sys,dnfile
from dnfile.enums import MetadataTables as T
main,maps=[dnfile.dnPE(a) for a in sys.argv[1:3]]
def raw(b): return bytes(b.value) if hasattr(b,'value') else bytes(b)
def names(pe,sig):                                            # a signature with the numbers of its types put into names
    o=[];i=0;s=sig
    def num():
        nonlocal i
        b=s[i]
        if b<128: i+=1;return b
        if b<192: r=(b&63)<<8|s[i+1];i+=2;return r
        r=(b&31)<<24|s[i+1]<<16|s[i+2]<<8|s[i+3];i+=4;return r
    while i<len(s):
        b=s[i]
        if b in(0x11,0x12) and i>0:
            i+=1;c=num();t=(pe.net.mdtables.TypeDef,pe.net.mdtables.TypeRef,pe.net.mdtables.TypeSpec)[c&3];r=t.rows[(c>>2)-1];o.append('%s.%s'%(getattr(r,'TypeNamespace',''),getattr(r,'TypeName','spec')))
        else: o.append(b);i+=1
    return tuple(o)
here={}
def full(pe,t,nest): 
    n=str(t.TypeName); return n if id(t) not in nest else full(pe,nest[id(t)],nest)+'/'+n
nest={id(r.NestedClass.row):r.EnclosingClass.row for r in main.net.mdtables.NestedClass.rows}
for t in main.net.mdtables.TypeDef.rows:
    d=here.setdefault(full(main,t,nest),{})
    for m in t.MethodList or []: d.setdefault(str(m.row.Name),set()).add(names(main,raw(m.row.Signature)))
    for m in t.FieldList or []: d.setdefault(str(m.row.Name),set()).add(names(main,raw(m.row.Signature)))
def rname(r): return (rname(r.ResolutionScope.row)+'/' if r.ResolutionScope.table.number==1 else '')+str(r.TypeName)
def ours(r): 
    while r.ResolutionScope.table.number==1: r=r.ResolutionScope.row
    return r.ResolutionScope.table.number==35 and str(r.ResolutionScope.row.Name)=='DoggoLeveling'
n=bad=0
for r in maps.net.mdtables.TypeRef.rows:
    if ours(r): n+=1; (rname(r) in here) or print('MISSING type',rname(r)) or globals().update(bad=bad+1)
for m in maps.net.mdtables.MemberRef.rows:
    c=m.Class
    if c.table.number!=1 or not ours(c.row): continue
    n+=1; k=here.get(rname(c.row),{}).get(str(m.Name))
    if k is None or names(maps,raw(m.Signature)) not in k: bad+=1; print('MISSING',rname(c.row)+'.'+str(m.Name),names(maps,raw(m.Signature)),k)
print(n,'things looked at,',bad,'missing'); sys.exit(bad>0)
