# The village for prop hunt (1.64): 150 x 110 m, three and a half times the fort. Houses you can walk into, a barn, a tower, a hedge maze, a wood yard and a market.
# Writes village.txt into every folder you name. The same way of writing as rooms.py; "m 9 shape x y z" is a crate, barrel, bush or stone that looks just like a player who hides.
import sys, math, random
L = []; SOLID = []
def b(x, y, z, hx, hy, hz, c, solid=1, turn=(0, 0, 0)):
    L.append('b ' + ' '.join('%g' % round(v, 3) for v in (x, y, z, hx, hy, hz, *turn)) + f' {c} {solid} -')
    if solid: SOLID.append((x, y, z, hx, hy, hz, turn))
W, D = 75, 55
WOOD, DARK, STONE, PALE, LEAF, LEAF2 = '8A7450', '5F4B33', '8F9299', 'E2D2AE', '4E8B3A', '3F7430'
b(0, -.5, 0, W, .5, D, '@p_ground')
for s in (1, -1):
    b(0, 3, (D + .25) * s, W + .5, 3, .25, '@p_fence'); b((W + .25) * s, 3, 0, .25, 3, D + .5, '@p_fence')
    b(0, 12, (D + .25) * s, W + .5, 6, .25, 'none'); b((W + .25) * s, 12, 0, .25, 6, D + .5, 'none')
b(0, 18.25, 0, W + .5, .25, D + .5, 'none')
b(0, .02, 0, 62, .02, 2.2, 'C2AA7C', 0); b(0, .03, 0, 2.2, .02, 50, 'C2AA7C', 0); b(0, .04, 0, 9, .02, 9, 'A9A294', 0)                  # the roads and the square
b(72, .03, 0, 2, .02, 14, 'D63C3A', 0); b(-72, .03, 0, 2, .02, 14, '306CD6', 0)                                                    # where the two sides begin
for z0, z1 in ((-55, -34), (-30, -2.5), (2.5, 30), (34, 55)):                                                                        # the seekers wait behind this
    b(66, 2.2, (z0 + z1) / 2, .3, 2.2, (z1 - z0) / 2, STONE); b(66, 4.5, (z0 + z1) / 2, .45, .12, (z1 - z0) / 2, '6E7178', 0)

def house(x, z, w, d, h, wall, roof, front, seed):
    """w along x, d along z. front: +1 or -1, the side of the door along z. The ridge runs along x."""
    r = random.Random(seed); t = .15; f = front
    b(x, .06, z, w / 2, .06, d / 2, 'A58A62')
    b(x - w / 2, h / 2, z, t, h / 2, d / 2, wall)                                                                                    # the sides: one plain, one with a window
    wz = d * .18
    for q in (1, -1): b(x + w / 2, h / 2, z + q * (d / 4 + wz / 2), t, h / 2, d / 4 - wz / 2, wall)
    b(x + w / 2, .55, z, t, .55, wz, wall); b(x + w / 2, (h + 2.2) / 2, z, t, (h - 2.2) / 2, wz, wall)
    b(x, h / 2, z - f * d / 2, w / 2, h / 2, t, wall)                                                                               # the back
    dx = w * .12 * (1 if seed % 2 else -1); g = .95                                                                                  # the front with the door
    l0, l1, r0, r1 = x - w / 2, x + dx - g, x + dx + g, x + w / 2
    b((l0 + l1) / 2, h / 2, z + f * d / 2, (l1 - l0) / 2, h / 2, t, wall); b((r0 + r1) / 2, h / 2, z + f * d / 2, (r1 - r0) / 2, h / 2, t, wall)
    b(x + dx, (h + 2.5) / 2, z + f * d / 2, g, (h - 2.5) / 2, t, wall)
    for q in (1, -1): b(x + dx + q * (g + .08), 1.25, z + f * (d / 2 + .1), .08, 1.25, .12, DARK, 0)
    a = 34; run = d / 2 + .5; sl = run / math.cos(math.radians(a)) / 2; rise = run * math.tan(math.radians(a))
    for q in (1, -1): b(x, h + rise / 2 - .3, z + q * run / 2, w / 2 + .45, .1, sl, roof, 1, (a * q, 0, 0))
    for k in range(3):                                                                                                              # the gables, in steps under the roof
        y0 = h + k * (rise - .5) / 3; half = (d / 2) * (1 - (k + .75) / 3)
        if half > .2:
            for q in (1, -1): b(x + q * w / 2, y0 + (rise - .5) / 6, z, t, (rise - .5) / 6, half, wall)
    bx = x - w / 2 + 1.2; bz = z - f * (d / 2 - 1.5)                                                                                # inside: a bed, a table, a shelf
    b(bx, .4, bz, .75, .28, 1.15, DARK); b(bx, .72, bz, .7, .06, 1.1, ['B5434E', '3F6FA8', '6FA860'][seed % 3], 0)
    tx = x + w * .2; tz = z - f * d * .15
    b(tx, .84, tz, .85, .05, .55, WOOD); b(tx, .45, tz, .12, .36, .12, DARK)
    b(x + w * .22, 1.05, z - f * (d / 2 - .4), 1, .95, .24, '7A6242')
WALLS, ROOFS = ['E6D8BC', 'D9C3A0', 'CFC7B8', 'E0C9A8'], ['A5493C', '7D4B3A', '5C6B7C', '8E5A3C']
houses = [(-20, 17, 9, 7, 3, -1), (20, 17, 10, 7.5, 3.1, -1), (-20, -17, 10, 7.5, 3.1, 1), (20, -17, 9, 7, 3, 1), (-42, 14, 8.5, 7, 3, -1), (42, 14, 9, 7, 3, -1), (-7, 38, 9, 7.5, 3.1, -1), (14, 40, 8.5, 7, 3, -1), (-12, -40, 9.5, 7.5, 3, 1), (10, -39, 8.5, 7, 3, 1)]
for i, (x, z, w, d, h, f) in enumerate(houses): house(x, z, w, d, h, WALLS[i % 4], ROOFS[(i * 3 + 1) % 4], f, i)

# the barn: 16 x 11 m, open at both ends, with a floor for the hay and a ramp up to it
bx, bz = -47, -34
for s in (1, -1):
    b(bx, 2.4, bz + 5.5 * s, 8, 2.4, .18, '9A3F35'); b(bx, 4.9, bz + 5.52 * s, 8.1, .12, .24, 'E8E2D4', 0)
    for q in (1, -1): b(bx + 8 * s, 2.4, bz + q * 4, .18, 2.4, 1.5, '9A3F35')
    b(bx + 8 * s, 4.2, bz, .18, .6, 2.5, '9A3F35')
    b(bx, 6.5, bz + 3 * s, 8.6, .12, 3.75, '5B4236', 1, (30 * s, 0, 0))
    b(bx + 8 * s, 5.5, bz, .18, .7, 3.6, '9A3F35'); b(bx + 8 * s, 6.8, bz, .18, .6, 1.6, '9A3F35')
b(bx - 4.6, 2.7, bz, 3.2, .1, 5.3, WOOD); b(bx + 1.3, 1.3, bz + 3.7, 3.05, .1, 1.1, WOOD, 1, (0, 0, -27))
for x, y, z in ((-6.4, 3.4, -3.6), (-6.2, 3.4, 1), (-3.2, 3.4, -3.9), (3.5, .6, -4), (5.4, .6, -4.1), (4.4, 1.8, -4)): b(bx + x, y, bz + z, .85, .6, .6, 'D9B24A', 1, (0, x * 9, 0))

# the tower: two floors and a roof, with ramps along the inside
tx, tz = 48, 38
for s in (1, -1):
    for q in (1, -1): b(tx + 3.4 * s, 4.5, tz + 3.4 * q, .35, 4.5, .35, DARK)
b(tx - .78, 1.38, tz - 2.4, 2.72, .1, .95, WOOD, 1, (0, 0, 33.5)); b(tx + 2.55, 2.85, tz - .1, 1.1, .1, 3.55, WOOD); b(tx - 1, 2.85, tz + 1.15, 2.6, .1, 2.35, WOOD)                                # up to the first floor
b(tx + .78, 4.33, tz + 2.5, 2.72, .1, .9, WOOD, 1, (0, 0, -33.5)); b(tx - 2.55, 5.8, tz + .1, 1.1, .1, 3.55, WOOD); b(tx + 1, 5.8, tz - 1.15, 2.6, .1, 2.35, WOOD)                                # and to the second
for y in (3.55, 6.5):
    b(tx + 3.65, y, tz, .08, .5, 3.6, '@p_wood'); b(tx - 3.65, y, tz, .08, .5, 3.6, '@p_wood')
    b(tx, y, tz + 3.65, 3.6, .5, .08, '@p_wood'); b(tx, y, tz - 3.65, 3.6, .5, .08, '@p_wood')
b(tx, 9.2, tz, 4.2, .18, 4.2, ROOFS[2]); b(tx, 9.7, tz, 2.6, .35, 2.6, ROOFS[2], 0)

# the hedge maze
mx, mz = 44, -34
for x, z, hx, hz in ((0, 13, 13, .5), (-7.5, -13, 5.5, .5), (7.5, -13, 5.5, .5), (13, 0, .5, 13), (-13, 7.5, .5, 5.5), (-13, -7.5, .5, 5.5), (-8.5, 9, 1, 3.6), (-4, 5.5, 4.5, .5), (3.5, 9, .5, 3.6), (8.2, 8, .5, 2.2), (6, 2.5, 7, .5),
                    (-8.5, -1, .5, 4), (-4.5, -4.5, 3.6, .5), (-4.5, -8.8, .5, 4), (1.5, -2, .5, 4), (5, -6, 3.6, .5), (8.5, -8.5, .5, 2)):
    b(mx + x, 1.05, mz + z, hx, 1.05, hz, LEAF2 if (x + z) % 2 else LEAF)

# the wood yard
wx, wz = -46, 38
for i, (x, z, n) in enumerate(((-6, 4, 3), (0, 6, 3), (6, 3, 2))):
    for k in range(n): b(wx + x, .45 + k * .8, wz + z, 2.4 - .45 * k, .4, .9 - .2 * k, ['7A5B3A', '8A6A45', '6E5032'][k], 1, (0, i * 12 - 8, 0))
for x, z, t in ((-5, -5, 0), (4, -6, 90)):
    for k in range(4): b(wx + x, .12 + k * .22, wz + z, 1.9, .07, .6, 'C9A468' if k % 2 else 'B8935A', 1, (0, t + k * 2, 0))
b(wx + 10, 2.7, wz - 1, 2.6, .1, 3, '6B4F35', 1, (0, 0, 9)); [b(wx + 10 + 2.2 * p, 1.3, wz - 1 + 2.5 * q, .12, 1.3, .12, DARK) for p in (1, -1) for q in (1, -1)]

# the square: a well and four stalls. Two carts, low walls, a pond
b(0, .5, 0, 1.3, .5, 1.3, STONE); b(0, 1.02, 0, .95, .03, .95, '2F6FA8', 0)
for q in (1, -1): b(1.15 * q, 1.8, 0, .1, 1, .1, DARK)
b(0, 2.9, 0, 1.6, .12, 1.3, ROOFS[0])
for i, (x, z) in enumerate(((6.5, 6), (-6.5, 6), (6.5, -6), (-6.5, -6))):
    b(x, .5, z, 1.5, .5, .6, WOOD); b(x, 2.45, z, 1.8, .06, 1.2, ['C8453C', 'E8E2D4', '3F7FB8', 'D9B24A'][i], 1, (10, 0, 0))
    for q in (1, -1): b(x + 1.6 * q, 1.2, z, .06, 1.2, .06, DARK)
for x, z, t in ((31, 5, 25), (-31, -5, -35)):
    b(x, .85, z, 1.6, .1, .9, WOOD, 1, (0, t, 0)); b(x, 1.2, z, 1.65, .28, .95, '7A6242', 1, (0, t, 0)); b(x, .4, z, .5, .4, .98, DARK, 1, (0, t, 0))
for x, z, hx, hz in ((-31, 24, .3, 5), (31, -24, .3, 5), (-31, 40, 4, .3), (28, 46, 5, .3), (-28, -47, .3, 4.5), (27, -47, .3, 4.5), (-58, -8, .3, 6), (57, 12, .3, 4), (-56, 16, 3.5, .3)): b(x, .6, z, hx, .6, hz, STONE)
b(30, .03, 30, 4.5, .02, 3.5, '3F86B8', 0); b(30, .02, 30, 5.2, .015, 4.2, '9A8F7A', 0)
# trees
for i, (x, z) in enumerate(((-33, 6), (33, -7), (-10, 25), (9, 27), (-8, -26), (9, -27), (-30, 31), (22, 32), (-28, -28), (27, -33), (-62, -20), (-62, 24), (-60, 46), (60, 24), (61, -10), (58, 50), (-34, 49), (4, 50), (0, -50), (-24, -50), (34, -50), (-66, 4), (38, 26), (-60, -48))):
    h = 1.9 + i % 3 * .35
    b(x, h, z, .32, h, .32, '6B4A2E', 1, (0, i * 17, 0)); b(x, h * 2 + .7, z, 1.9, 1, 1.9, LEAF if i % 2 else LEAF2, 0, (0, i * 23, 0)); b(x, h * 2 + 2.1, z, 1.2, .7, 1.2, '5F9A44', 0, (0, i * 23 + 30, 0))

# ---- things that are not players. 1 crate, 2 barrel, 3 bush, 4 stone ----
from math import cos, sin, radians
def hits(x, z, r=.55, y0=.1, y1=1.2):
    for X, Y, Z, hx, hy, hz, t in SOLID:
        if Y - hy > y1 or Y + hy < y0 or abs(t[0]) + abs(t[2]) > 0 and Y - hy > y1: continue
        a = radians(t[1]); u = (x - X) * cos(a) - (z - Z) * sin(a); v = (x - X) * sin(a) + (z - Z) * cos(a)
        if abs(u) < hx + r and abs(v) < hz + r: return True
    return False
rnd = random.Random(5); at = []
def put(k, x, z, y=0):
    if y == 0 and (hits(x, z) or any(abs(x - p) + abs(z - q) < 1.4 for p, q in at)): return False
    at.append((x, z)); L.append('m 9 %d %g %g %g' % (k, round(x, 2), y, round(z, 2))); return True
for i, (x, z, w, d, h, f) in enumerate(houses):                                                                                      # one or two in and next to each house
    for k in (1, 2, 1 + i % 2):
        for _ in range(30):
            if put(k, x + rnd.uniform(-w / 2 + .8, w / 2 - .8), z + rnd.uniform(-d / 2 + .8, d / 2 - .8)): break
    for _ in range(30):
        if put(1 + i % 4, x + rnd.uniform(-w / 2 - 1.5, w / 2 + 1.5), z + rnd.choice((-1, 1)) * (d / 2 + 1)): break
for k, n, (x0, x1), (z0, z1) in ((3, 16, (-63, 63), (-52, 52)), (4, 14, (-63, 63), (-52, 52)), (1, 5, (-55, -40), (-39, -29)), (2, 4, (-55, -40), (-39, -29)), (3, 7, (32, 56), (-46, -22)), (1, 5, (-56, -34), (30, 47)), (2, 4, (-56, -34), (30, 47)), (2, 5, (-10, 10), (-10, 10)), (1, 4, (-10, 10), (-10, 10))):
    for _ in range(n):
        for _ in range(60):
            if put(k, rnd.uniform(x0, x1), rnd.uniform(z0, z1)): break
n = sum(l[0] == 'b' for l in L); cols = len({l.split()[10] for l in L if l[0] == 'b' and l.split()[10][0] not in '@n'})
if __name__ == '__main__':
    for d in sys.argv[1:]: open(d + '/village.txt', 'w').write('# the village for prop hunt. b x y z  half sizes  turn  colour, @picture or none  1 = solid  name. m 9 shape x y z = something that is not a player\n' + '\n'.join(L) + '\n')
    print('village', n, 'boxes', len(SOLID), 'solid', cols, 'colours', len(at), 'things')
