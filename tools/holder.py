# The metal of the thunder spears, three shapes in one look:
#   holder.bin  an add-on that wraps the game's blade box (ODM-Box) and carries three thunder spears on the outer side of it. This is the RIGHT one (outside = +x);
#               the mods mirror it for the left. In the frame of the game's holder object (LeftODM / RightODM / Offline_ODM-Box-*), in metres, Unity's axes:
#               x right, y along the box to the BACK and down (the blades are pulled out towards -y), z up from the box (the gas cylinder is at +z).
#   clamp.bin   what is bolted to the handle: two cheek plates on the foot of it, under the block the blade comes out of (the skins stay free), and an arm down to a swivel.
#               In the frame of the handle: x right, y up, z where the blade would point; 0 is the lowest point of the handle + 2.6 cm (Shift in Spears.cs).
#   cradle.bin  what hangs in that swivel and grips the spear: in the frame of the loaded spear (its middle, z to the tip, y up). It turns with the spear.
# python3 holder.py <folder> [holder.blend]
import bpy, bmesh, math, struct, sys, os
import numpy as np
from mathutils import Vector

STEEL, PLATE, BRASS, LEATHER = 0, 1, 2, 3
COLOURS = [0x33363A, 0x4A4E54, 0xB08A4A, 0x6B4A2B]
NAMES = ['dark steel', 'steel plate', 'brass', 'leather']
RACKED = 0.8                          # a spear in the holder is shown at 80 %: 1.04 m long, 6.8 cm thick (flying: 1.30 m, 8.5 cm)
BODY = 0.038 * RACKED                 # its tube
PITCH = 0.073
OUT, MID = 0.139, -0.014              # how far outside the spears' middles are, and the height of the middle one
ZA = -0.174                           # the rack is drawn lying under a plate (x across, z down) and then turned to the side: see side()
Y0 = 0.03                             # where the spear model's own middle sits along the box: its tip is at y = -0.49, its end at +0.494
ROW = [(-PITCH, Y0, ZA), (0.0, Y0, ZA), (PITCH, Y0, ZA)]
SLOTS = [(OUT, Y0, MID + x) for x, _, _ in ROW]                 # slot 0 is the lowest: it goes last
UNDER, TILT = 0.135, math.radians(40)                           # the middle of the loaded spear under the handle's 0, and how much the blade looks up from the hand: the spear looks where the hand does
PIVOT = (0.0625, 0.03)                                          # the swivel, as the spear sees it (y, z)
REEL = (0.079, -0.30)                                           # the reel of the cord, the same
TRAY_W, TRAY_TOP, TRAY_BOT = 0.112, -0.122, -0.134
STATIONS = (-0.33, 0.30)

pieces = []      # (bmesh, colour)
def done(bm, colour):
    bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=1e-6)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    pieces.append((bm, colour))
def box(c, h, colour, bevel=0.003):
    bm = bmesh.new()
    v = [bm.verts.new((c[0] + sx * h[0], c[1] + sy * h[1], c[2] + sz * h[2])) for sx in (-1, 1) for sy in (-1, 1) for sz in (-1, 1)]
    for f in ((0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)): bm.faces.new([v[i] for i in f])
    if bevel > 0: bmesh.ops.bevel(bm, geom=bm.edges[:], offset=min(bevel, min(h) * 0.6), segments=1, affect='EDGES', profile=0.5)
    done(bm, colour)
def prism(profile, y0, y1, colour):                       # a flat outline in (x, z), pushed along y
    bm = bmesh.new()
    a = [bm.verts.new((x, y0, z)) for x, z in profile]; b = [bm.verts.new((x, y1, z)) for x, z in profile]; n = len(profile)
    bm.faces.new(a); bm.faces.new(b[::-1])
    for i in range(n): bm.faces.new((a[i], a[(i + 1) % n], b[(i + 1) % n], b[i]))
    done(bm, colour)
def band(line, t, y0, y1, colour):                        # a strap: a line in (x, z) with a thickness, pushed along y
    pts = [Vector(p) for p in line]; out = []; inn = []
    for i, p in enumerate(pts):
        d = (pts[min(i + 1, len(pts) - 1)] - pts[max(i - 1, 0)]).normalized(); nrm = Vector((-d.y, d.x))
        out.append(p + nrm * t / 2); inn.append(p - nrm * t / 2)
    prism([tuple(p) for p in out] + [tuple(p) for p in inn[::-1]], y0, y1, colour)
def tube(c, axis, r0, r1, length, n, colour, closed=True):     # a bolt head (r0 = 0) or a cup (r0 > 0: open ring)
    bm = bmesh.new(); ax = Vector(axis).normalized(); u = ax.orthogonal().normalized(); w = ax.cross(u); c = Vector(c)
    ring = lambda r, k: [bm.verts.new(c + ax * k + (u * math.cos(2 * math.pi * i / n) + w * math.sin(2 * math.pi * i / n)) * r) for i in range(n)]
    o0, o1 = ring(r1, 0), ring(r1, length)
    for i in range(n): bm.faces.new((o0[i], o0[(i + 1) % n], o1[(i + 1) % n], o1[i]))
    if r0 <= 0: bm.faces.new(o1); bm.faces.new(o0[::-1])
    else:
        i0, i1 = ring(r0, 0), ring(r0, length)
        for i in range(n):
            bm.faces.new((i0[i], i1[i], i1[(i + 1) % n], i0[(i + 1) % n])); bm.faces.new((o1[i], o1[(i + 1) % n], i1[(i + 1) % n], i1[i])); bm.faces.new((o0[i], i0[i], i0[(i + 1) % n], o0[(i + 1) % n]))
    done(bm, colour)
def arc(cx, cz, r, a0, a1, n): return [(cx + r * math.cos(math.radians(a0 + (a1 - a0) * i / n)), cz + r * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]

def side(first):                                          # the pieces from number `first` on: from under the plate to the outer side of the box
    for bm, _ in pieces[first:]:
        for v in bm.verts: v.co = Vector((-v.co.z + ZA + OUT, v.co.y, v.co.x + MID))
def plate(outline, x0, x1, colour, bevel=0.0015):         # a flat outline in (z, y), pushed along x
    bm = bmesh.new()
    a = [bm.verts.new((x0, y, z)) for z, y in outline]; b = [bm.verts.new((x1, y, z)) for z, y in outline]; n = len(outline)
    fa = bm.faces.new(a); fb = bm.faces.new(b[::-1])
    for i in range(n): bm.faces.new((a[i], a[(i + 1) % n], b[(i + 1) % n], b[i]))
    if bevel > 0: bmesh.ops.bevel(bm, geom=list(set(list(fa.edges) + list(fb.edges))), offset=bevel, segments=1, affect='EDGES', profile=0.5)
    done(bm, colour)
def shell(r0, r1, a0, a1, n, z, half, colour):            # a piece of a ring around the spear: angles in degrees, 90 = on top
    pts = arc(0, 0, r1, a0, a1, n) + arc(0, 0, r0, a1, a0, n)
    bm = bmesh.new(); a = [bm.verts.new((x, y, z - half)) for x, y in pts]; b = [bm.verts.new((x, y, z + half)) for x, y in pts]; m = len(pts)
    for i in range(n):
        q = (i, i + 1, m - 2 - i, m - 1 - i); bm.faces.new([a[k] for k in q]); bm.faces.new([b[k] for k in q[::-1]])
    for i in range(m): bm.faces.new((a[i], a[(i + 1) % m], b[(i + 1) % m], b[i]))
    done(bm, colour)

def build_holder():
    del pieces[:]
    # the plate the spears lie on, with a bumper at the mouth and a butt plate with three cups behind the spears' ends
    box((0, 0.0, (TRAY_TOP + TRAY_BOT) / 2), (TRAY_W, 0.5, (TRAY_TOP - TRAY_BOT) / 2), PLATE)
    box((0, -0.503, -0.133), (TRAY_W + 0.003, 0.011, 0.016), STEEL, 0.004)
    box((0, 0.503, -0.1745), (TRAY_W, 0.006, 0.0445), STEEL, 0.004)
    for x, y, z in ROW: tube((x, 0.497, z), (0, -1, 0), BODY + 0.0025, BODY + 0.0075, 0.03, 10, PLATE)
    for y in STATIONS:
        # the saddle: a bar on the plate with three round seats
        prof = [(-TRAY_W, TRAY_BOT), (-TRAY_W, ZA)]
        for x, _, z in ROW: prof += arc(x, z, BODY + 0.002, 180, 0, 8)
        prof += [(TRAY_W, ZA), (TRAY_W, TRAY_BOT)]
        prism(prof, y - 0.017, y + 0.017, STEEL)
        # the strap that closes it over the spears, with a buckle at each end
        R = BODY + 0.006
        line = [(-TRAY_W - 0.004, -0.142)] + [(-PITCH - R, ZA + 0.012)] + arc(-PITCH, ZA, R, 180, 270, 5) + arc(PITCH, ZA, R, 270, 360, 5) + [(PITCH + R, ZA + 0.012), (TRAY_W + 0.004, -0.142)]
        band(line, 0.004, y - 0.011, y + 0.011, LEATHER)
        for s in (-1, 1): box((s * (TRAY_W + 0.005), y, -0.146), (0.005, 0.015, 0.011), BRASS, 0.002)
    for x in (-PITCH / 2, PITCH / 2): box((x, -0.015, TRAY_BOT - 0.005), (0.004, 0.298, 0.005), STEEL, 0.0015)      # a rail between the seats
    side(0)
    for y in STATIONS:
        # a clamp band around the magazine of the blades: up both sides, closed under it, bolted
        for s in (-1, 1):
            box((s * 0.0825, y, -0.019), (0.004, 0.017, 0.115), STEEL, 0.0025)
            box((s * 0.0835, y, 0.094), (0.0065, 0.021, 0.008), PLATE, 0.0025)          # the hook over the magazine's top edge
        box((0, y, -0.1295), (0.0865, 0.017, 0.0045), STEEL, 0.0025)
        for z in (0.055, -0.085): tube((-0.0865, y, z), (-1, 0, 0), 0, 0.0075, 0.005, 6, BRASS)
        for x in (-0.05, 0.05): tube((x, y, -0.134), (0, 0, -1), 0, 0.0075, 0.005, 6, BRASS)
        box((0.0885, y, -0.118), (0.006, 0.017, 0.014), STEEL, 0.0025); box((0.0885, y, 0.090), (0.006, 0.017, 0.012), STEEL, 0.0025)      # the feet the plate is bolted to

def swivel_on_handle():                                   # (z, y) of the swivel in the frame of the handle
    y, z = PIVOT; c, s = math.cos(TILT), math.sin(TILT)
    return y * s + z * c, y * c - z * s - UNDER
def build_clamp():
    del pieces[:]
    pz, py = swivel_on_handle(); X0, X1 = 0.0175, 0.0225
    r = 0.021
    round_ = [(pz + r * math.cos(math.radians(a)), py + r * math.sin(math.radians(a))) for a in range(0, -181, -30)]
    # only on the foot of the handle, under its block: the game's skins and colours are on the grip, the block and the guard, and those stay free
    cheek = [(0.079, 0.012), (0.083, 0.018), (0.108, 0.018), (0.114, 0.011), (0.112, -0.030)] + round_ + [(0.072, -0.030)]
    for s in (-1, 1):
        a, b = sorted((s * X0, s * X1)); plate(cheek, a, b, STEEL)
        for z, y in ((0.088, 0.008), (0.104, 0.008), (0.088, -0.020), (0.104, -0.020)): tube((s * X1, y, z), (s, 0, 0), 0, 0.0040, 0.003, 6, BRASS)
        a, b = sorted((s * X1, s * (X1 + 0.003))); plate([(0.086, -0.030), (0.102, -0.030), (pz + .007, py + .019), (pz - .007, py + .019)], a, b, PLATE, 0.001)       # a rib down the arm
        tube((s * X1, py, pz), (s, 0, 0), 0, 0.0165, 0.004, 14, PLATE); tube((s * (X1 + 0.004), py, pz), (s, 0, 0), 0, 0.009, 0.005, 6, BRASS)            # the pin of the swivel
    plate([(0.075, -0.029), (0.1105, -0.029), (0.096, -0.066), (0.085, py + 0.0195), (0.060, py + 0.0195), (0.066, -0.066)], -X0, X0, STEEL, 0)         # the web between the plates, right under the foot
def build_cradle():
    del pieces[:]
    py, pz = PIVOT; ry, rz = REEL
    box((0, 0.0475, 0.045), (0.013, 0.004, 0.385), STEEL, 0.0015)           # the rail along the back of the spear
    plate([(-0.045, 0.050), (0.105, 0.050), (pz + 0.016, py - 0.002), (pz - 0.016, py - 0.002)], -0.0145, 0.0145, STEEL, 0.0015)           # the foot of the swivel
    tube((-0.0168, py, pz), (1, 0, 0), 0, 0.0155, 0.0336, 14, PLATE)
    for z, r, half in ((0.03, 0.0432, 0.017), (0.375, 0.0432, 0.017), (-0.24, 0.0387, 0.012)):       # jaws around the spear's own collars, and one behind
        shell(r, r + 0.0055, -14, 194, 14, z, half, STEEL)
        for s in (-1, 1):
            a = math.radians(-14); c = ((r + 0.003) * math.cos(a) * s, (r + 0.003) * math.sin(a) - 0.002)
            tube((c[0], c[1], z - half - 0.003), (0, 0, 1), 0, 0.0052, 2 * half + 0.006, 8, BRASS)     # the rollers that let it go
        box((0, r + 0.0075, z), (0.017, 0.004, half * 0.8), PLATE, 0.0015)
        for s in (-1, 1): tube((s * 0.011, r + 0.0115, z), (0, 1, 0), 0, 0.0035, 0.0025, 6, BRASS)
    # the reel of the cord, between two cheeks on the end of the rail
    for s in (-1, 1):
        a, b = sorted((s * 0.0185, s * 0.0225)); plate([(rz - 0.03, 0.044), (rz + 0.03, 0.044), (rz + 0.012, ry + 0.010), (rz - 0.012, ry + 0.010)], a, b, STEEL, 0.001)
        tube((s * 0.0225, ry, rz), (s, 0, 0), 0, 0.0065, 0.004, 6, BRASS)
        a = s * 0.0135; tube((a, ry, rz), (s, 0, 0), 0, 0.0265, 0.0035, 16, PLATE)
        tube((s * 0.0135, 0.0475, rz), (s, 0, 0), 0, 0.006, 0.006, 6, STEEL)
    tube((-0.0135, ry, rz), (1, 0, 0), 0, 0.019, 0.027, 14, LEATHER)          # the cord on it
    box((0, 0.066, rz + 0.034), (0.009, 0.014, 0.004), STEEL, 0.0015)       # where it comes out

def mesh_data(angle=38.0):
    """Triangles with a normal for every corner: smooth where the faces meet at less than `angle`. Gives v, n, colour index, triangles (Unity: clockwise)."""
    V = []; N = []; C = []; T = []; seen = {}
    cosa = math.cos(math.radians(angle))
    for bm, colour in pieces:
        bm2 = bm.copy(); bmesh.ops.triangulate(bm2, faces=bm2.faces[:]); bm2.normal_update()
        for f in bm2.faces:
            if f.calc_area() < 1e-10: continue
            idx = []
            for l in f.loops:
                n = Vector((0, 0, 0))
                for g in l.vert.link_faces:
                    if g.normal.dot(f.normal) >= cosa: n += g.normal * g.calc_area()
                n.normalize()
                key = (round(l.vert.co.x, 5), round(l.vert.co.y, 5), round(l.vert.co.z, 5), round(n.x, 2), round(n.y, 2), round(n.z, 2), colour)
                if key not in seen: seen[key] = len(V); V.append(tuple(l.vert.co)); N.append(tuple(n)); C.append(colour)
                idx.append(seen[key])
            T.append((idx[0], idx[2], idx[1]))            # built with faces counter-clockwise in a right-handed space; the same numbers are Unity's left-handed ones, so the order turns
        bm2.free()
    return np.array(V), np.array(N), np.array(C), np.array(T)

def write_bin(path):
    V, N, C, T = mesh_data()
    assert len(V) < 65536 and np.abs(V).max() < 1.0
    with open(path, 'wb') as f:
        f.write(struct.pack('<4sf', b'DGH1', RACKED))
        for s in SLOTS: f.write(struct.pack('<3f', *s))
        f.write(struct.pack('<3I', len(COLOURS), len(V), len(T) * 3))
        for c in COLOURS: f.write(struct.pack('<I', c))
        f.write(np.round(V * 32767).astype('<i2').tobytes()); f.write(np.round(N * 127).astype('i1').tobytes()); f.write(C.astype('u1').tobytes()); f.write(T.astype('<u2').tobytes())
    return len(V), len(T)

def blender_mesh(name='Thunder spear holder', conv=None):
    """The holder as one Blender mesh with a material for each colour. conv: a 3x3 matrix from the holder's Unity axes to the mesh's (None: x is mirrored, so it looks right by itself)."""
    V, N, C, T = mesh_data()
    M = np.diag([-1.0, 1, 1]) if conv is None else np.asarray(conv)
    me = bpy.data.meshes.new(name); me.from_pydata((V @ M.T).tolist(), [], [tuple(int(i) for i in (t if np.linalg.det(M) < 0 else t[::-1])) for t in T])      # a mirror turns the order for us
    lin = lambda x: x ** 2.2
    for i, c in enumerate(COLOURS):
        m = bpy.data.materials.get('Holder ' + NAMES[i])
        if m is None:
            m = bpy.data.materials.new('Holder ' + NAMES[i]); m.use_nodes = True; col = tuple(lin((c >> s & 255) / 255) for s in (16, 8, 0)) + (1,)
            b = m.node_tree.nodes['Principled BSDF']; b.inputs['Base Color'].default_value = col; b.inputs['Roughness'].default_value = .75 if i == LEATHER else .4; b.inputs['Metallic'].default_value = 0 if i == LEATHER else .6; m.diffuse_color = col
        me.materials.append(m)
    me.polygons.foreach_set('material_index', [int(C[t[0]]) for t in T]); me.polygons.foreach_set('use_smooth', [True] * len(T))
    try: me.normals_split_custom_set_from_vertices((N @ M.T).tolist())
    except Exception as e: print('no custom normals', e)
    me.update(); return me

BUILDS = [('holder', build_holder), ('clamp', build_clamp), ('cradle', build_cradle)]
def shape(name, conv=None):
    dict(BUILDS)[name](); return blender_mesh({'holder': 'Thunder spear holder', 'clamp': 'Handle clamp', 'cradle': 'Spear cradle'}[name], conv)
if __name__ == '__main__':
    out = sys.argv[1] if len(sys.argv) > 1 else '/tmp/ts'
    for name, make in BUILDS:
        make(); vn, tn = write_bin(out + '/' + name + '.bin'); V = mesh_data()[0]
        print('%s: %d corners, %d triangles, box' % (name, vn, tn), V.min(0).round(3), V.max(0).round(3))
    if len(sys.argv) > 2:
        bpy.ops.wm.read_factory_settings(use_empty=True); sc = bpy.context.scene
        for i, (name, _) in enumerate(BUILDS):
            o = bpy.data.objects.new({'holder': 'Thunder spear holder (right)', 'clamp': 'Handle clamp', 'cradle': 'Spear cradle'}[name], shape(name)); o.location = (0.6 * i, 0, 0); sc.collection.objects.link(o)
        t = bpy.data.texts.new('READ ME'); t.write('The metal of the thunder spears of DoggoLeveling, built by holder.py (the numbers are there). Each is drawn in its own axes.\n')
        bpy.ops.wm.save_as_mainfile(filepath=sys.argv[2], compress=True); print('saved', sys.argv[2])
