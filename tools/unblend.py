# From Blender back to the game: where every thing of a saved map stands now.   python3 unblend.py <map.blend> <camp.pkl> <out.pkl>; then BLENDWHOLE=out.pkl python3 camp.py ...
import bpy, pickle, sys, math
bpy.ops.wm.open_mainfile(filepath=sys.argv[1]); D=pickle.load(open(sys.argv[2],'rb')); names={m[0] for m in D['M']}; out=[]; new=[]
for o in bpy.context.scene.objects:
    if o.type!='MESH' or o.name in('meadow','ways','mountains') or o.data.name.split('.')[0] in('meadow','ways','mountains') or o.hide_get() or o.hide_viewport: continue
    n=o.data.name.split('.')[0]; p,q,s=o.matrix_world.decompose()
    if n not in names: new.append((o.name,tuple(round(v,2) for v in p))); continue
    if max(abs(v-1) for v in s)>.02: print('! ',o.name,'has another size: the game keeps the old one')
    e=q.to_euler('XYZ'); 
    if max(abs(e.x),abs(e.y))>.02: print('! ',o.name,'leans: the game keeps it straight')
    out.append((n,p.x,p.z,p.y,-math.degrees(e.z)%360))
old=sorted((D['M'][i][0],round(x,1),round(z,1),round(w%360)%360) for i,x,y,z,w in D['places']); now=sorted((n,round(x,1),round(z,1),round(w)%360) for n,x,y,z,w in out)
a,b=set(old),set(now); print(len(old),'things before,',len(now),'now'); print('gone or moved from:',sorted(a-b)); print('new or moved to:',sorted(b-a)); print('models of your own that are not in the game yet:',new); pickle.dump(out,open(sys.argv[3],'wb'))
