from grab import *
import struct,re
L0=[o for o in env.objects if o.assets_file.name=='level0']; by={o.path_id:o for o in L0}; sa={o.path_id:o for o in env.objects if o.assets_file.name=='sharedassets0.assets'}
def name(f,p,af):
    try:
        if f==0: o=(by if af=='level0' else sa).get(p)
        else:
            ex=(by if af=='level0' else sa)[next(iter(by if af=='level0' else sa))].assets_file.externals[f-1].name if 1 else ''; o=sa.get(p) if 'sharedassets0' in ex else None
            if o is None: return ex+':'+str(p)
        d=o.read(check_read=False); g=getattr(d,'m_GameObject',None); return o.type.name+':'+(d.m_Name if getattr(d,'m_Name','') else g.read().m_Name if g else '?')
    except Exception as e: return 'ERR%s'%e
def words(o,af):
    b=o.get_raw_data(); i=0; out=[]
    # scan at 4 byte steps for file id 0..6 and a valid path id
    i=28
    while i+12<=len(b):
        f,p=struct.unpack_from('<iq',b,i)
        if 0<=f<8 and 0<p<100000:
            n=name(f,p,af)
            if not n.startswith('ERR') and ':' in n: out.append((i,n)); i+=12; continue
        i+=4
    return out,b
w,b=words(by[12103],'level0'); print(len(b)); [print(x) for x in w]
w,b=words(sa[4466],'sharedassets0.assets'); [print(x) for x in w[-60:]]
