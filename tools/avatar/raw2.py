from grab import *
import struct,re
L0={o.path_id:o for o in env.objects if o.assets_file.name=='level0'}
def walk(t,path=''):
    g=t.m_GameObject.read(); p=path+'/'+g.m_Name
    for c in g.m_Components:
        o=c.deref()
        if o.type.name=='MonoBehaviour':
            n=o.read(check_read=False).m_Script.read().m_ClassName; b=o.get_raw_data()
            if n=='TextMeshProUGUI':
                s=[x.decode() for x in re.findall(rb'[\x20-\x7e]{1,40}',b) if 1]; 
                # m_text is the first string after the header: length-prefixed
                for i in range(28,120,4):
                    l=struct.unpack_from('<i',b,i)[0]
                    if 0<l<40 and i+4+l<=len(b) and all(32<=x<127 for x in b[i+4:i+4+l]): print(p[-60:],'TEXT',b[i+4:i+4+l].decode()); break
                fs=[round(struct.unpack_from('<f',b,i)[0],2) for i in range(28,len(b)-4,4) if 5<struct.unpack_from('<f',b,i)[0]<73]; print('   sizes',fs[:8])
            if n=='GridLayoutGroup': print(p[-50:],n,[struct.unpack_from('<i',b,i)[0] if abs(struct.unpack_from('<i',b,i)[0])<9999 else round(struct.unpack_from('<f',b,i)[0],2) for i in range(len(b)-52,len(b),4)])
            if n=='Button' and d_ok(p): 
                k=b.find(b'OnPress'); st=[x.decode() for x in re.findall(rb'[A-Za-z_, .=0-9]{5,80}',b)]; print(p[-50:],'BUTTON',[x for x in st if 'OnPress' in x or 'SetActive' in x or 'UnityEngine.GameObject' in x][:8], 'state',struct.unpack_from('<i',b,len(b)-8))
            if n in('OVRRaycaster','GraphicRaycaster'): print(p,n)
    for c in t.m_Children: walk(c.read(),p)
def d_ok(p): return True
for o in L0.values():
    if o.type.name=='GameObject':
        g=o.read()
        if g.m_Name=='CustomizeCanvas': walk(g.m_Components[0].deref().read())
