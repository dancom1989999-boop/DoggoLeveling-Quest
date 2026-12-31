# The shapes of the bosses and monsters that are built from balls, cones and boxes: the Monkey King and his jungle trees, the Storm Roc,
# the Sand Wyrm, the Widow Queen, and the goblins and skeletons of the dungeon. Writes beasts.txt, the same way of writing as pets.txt.
#   python3 beasts.py <out file> <picture to look at, or -> [<hits file for the PC mod> <hits file for Quest>]
import sys, math
OUT = []
def cf(v):
    t = '%g' % v
    return (t if '.' in t or 'e' in t else t + '.0') + 'f'

def model(i, name): OUT.append(f'pet {i}|{name}|walk|0|0')
def pivot(g, x, y, z): OUT.append(f'p {g} {x:g} {y:g} {z:g}')
def part(shape, g, at, size, turn, colour): OUT.append(f'{shape} {g} ' + ' '.join('%g' % round(v, 3) for v in (*at, *size, *turn)) + ' %06X' % colour)
def ball(g, x, y, z, sx, sy, sz, c, turn=(0, 0, 0)): part('s', g, (x, y, z), (sx, sy, sz), turn, c)
def box(g, x, y, z, sx, sy, sz, c, turn=(0, 0, 0)): part('b', g, (x, y, z), (sx, sy, sz), turn, c)
def cone(g, x, y, z, sx, sy, sz, c, turn=(0, 0, 0)): part('c', g, (x, y, z), (sx, sy, sz), turn, c)
def aim(a, b):                                                # the turn that points "up" from a to b
    d = [q - p for p, q in zip(a, b)]; l = math.sqrt(sum(v * v for v in d)) or 1; d = [v / l for v in d]
    return (math.degrees(math.atan2(d[2], d[1])), 0, -math.degrees(math.asin(max(-1, min(1, d[0]))))), l
def limb(g, a, b, r, c, shape='s', fat=1.15):                 # a long round part from a to b
    t, l = aim(a, b); part(shape, g, [(p + q) / 2 for p, q in zip(a, b)], (r, l / 2 * fat, r), t, c)
def both(f):
    for s in (1, -1): f(s)

# ---- what the bosses need besides their shape: which part hangs on which, where hooks can hold on, and their weak spots ----
PIV = {}; HITS = {}; SPOTS = {}; PARENTS = {}; CUR = [None]
_model = model
def model(i, name): CUR[0] = i; PIV[i] = {}; HITS[i] = []; _model(i, name)
_pivot = pivot
def pivot(g, x, y, z): PIV[CUR[0]][g] = (x, y, z); _pivot(g, x, y, z)
def hit(g, a, b, r): HITS[CUR[0]].append((g, a, b, r))        # a round bar from a to b that hooks, spears and blades can touch
def spot(i, g, at, reach): SPOTS.setdefault(CUR[0], {})[i] = (g, at, reach)
def bone(g, a, b, r, c, shape='s', fat=1.15): limb(g, a, b, r, c, shape, fat); hit(g, a, b, r * .9)
def disc(g, at, a, b, r, thick, c): t, _ = aim(a, b); part('s', g, at, (r, thick, r), t, c)        # a ring around a limb that runs from a to b
def lerp(a, b, k): return tuple(p + (q - p) * k for p, q in zip(a, b))
def tuft(g, at, out, size, c): t, _ = aim(at, tuple(p + q for p, q in zip(at, out))); part('c', g, tuple(p + q * size for p, q in zip(at, out)), (size * .45, size, size * .45), t, c)

# ---- the Monkey King: about 2.5 high here, 7 times that in the game. He stands like a gorilla, on his knuckles ----
FUR, DARK, FACE, GOLD, RED, BELLY, IVORY, GOLD2 = 0x7A5230, 0x4E331E, 0xE0B88A, 0xFFC83D, 0xD8322F, 0xC89B6A, 0xF4EBD0, 0xD99A1E
model('monkey', 'Monkey King')
PARENTS['monkey'] = 'ulvr42315v6u7384'                                # each pair: this part, and the part it hangs on
HIP, CHEST, NECK = (0, 1.0, -.15), (0, 1.62, .16), (0, 1.9, .3)
pivot('h', *NECK); pivot('t', 0, 1.0, -.5)
bone('b', HIP, CHEST, .5, FUR); ball('b', 0, 1.62, .1, .68, .5, .5, FUR, (25, 0, 0)); ball('b', 0, 1.82, -.02, .6, .34, .42, DARK, (20, 0, 0))
ball('b', 0, 1.05, -.16, .52, .42, .42, FUR); ball('b', 0, 1.3, .22, .42, .44, .3, BELLY, (22, 0, 0))
for s in (1, -1): ball('b', s * .24, 1.62, .46, .26, .22, .16, BELLY, (25, 0, s * 8)); ball('b', s * .15, 1.32, .47, .13, .1, .08, FACE); ball('b', s * .15, 1.12, .42, .13, .1, .08, FACE)
hit('b', (0, 1.55, .12), (0, 1.7, .14), .62)
for i in range(7):                                            # the fur along his back stands up
    k = i / 6; tuft('b', lerp((0, 1.0, -.5), (0, 1.95, -.2), k), (0, .3, -1), .16 + .05 * math.sin(i), DARK)
    for s in (1, -1): tuft('b', lerp((s * .3, 1.05, -.42), (s * .42, 1.9, -.12), k), (s * .5, .2, -.8), .13, FUR if i % 2 else DARK)
box('b', 0, 1.0, -.12, .56, .1, .47, RED); box('b', 0, 1.0, .33, .16, .14, .04, GOLD); ball('b', 0, 1.0, .38, .07, .07, .04, RED)       # his sash, with a golden buckle
box('b', 0, .7, .36, .2, .3, .025, RED, (-10, 0, 0)); box('b', 0, .42, .41, .2, .02, .03, GOLD, (-10, 0, 0)); box('b', 0, .72, -.56, .22, .32, .025, RED, (12, 0, 0))
for a in range(9): ang = (a - 4) * .32; ball('b', math.sin(ang) * .5, 1.86 - abs(a - 4) * .012, .28 + math.cos(ang) * .22, .075, .075, .075, GOLD if a % 2 else RED)        # beads around his neck
ball('h', 0, 2.14, .42, .38, .36, .36, FUR); ball('h', 0, 2.05, .66, .25, .2, .17, FACE); ball('h', 0, 1.97, .76, .19, .12, .12, FACE); ball('h', 0, 2.22, .64, .28, .12, .14, FACE)
box('h', 0, 2.31, .7, .31, .04, .1, DARK, (-16, 0, 0)); box('h', 0, 1.93, .84, .12, .014, .03, 0x3A1E1E); ball('h', 0, 2.05, .84, .05, .035, .03, DARK)
for s in (1, -1):
    ball('h', s * .13, 2.21, .76, .06, .065, .04, 0xFFFFFF); ball('h', s * .13, 2.21, .795, .035, .04, .02, 0xD9A21E); ball('h', s * .13, 2.21, .812, .016, .02, .01, 0x1A1A22)
    ball('h', s * .41, 2.17, .38, .1, .15, .06, FACE); ball('h', s * .37, 2.0, .44, .15, .22, .17, DARK); cone('h', s * .07, 1.9, .85, .022, .05, .022, IVORY, (180, 0, 0))
    for k in range(3): tuft('h', (s * (.3 + .04 * k), 2.0 - .1 * k, .4), (s, -.4, .2), .12, FUR)
for k in range(5): tuft('h', (0, 2.44, .2 - k * .1), (0, 1, -.5), .14, DARK)
hit('h', (0, 2.1, .44), (0, 2.2, .46), .4)
box('h', 0, 2.5, .4, .33, .06, .33, GOLD); box('h', 0, 2.44, .4, .34, .02, .34, GOLD2)                                                   # his crown
for a in range(8): x, z = math.sin(a * .785), math.cos(a * .785); cone('h', x * .29, 2.66 + (.05 if a % 2 == 0 else 0), .4 + z * .29, .07, .13, .07, GOLD); ball('h', x * .33, 2.5, .4 + z * .33, .04, .04, .04, RED if a % 2 else 0x35C4D8)
ball('h', 0, 2.62, .4, .15, .15, .15, 0xFF4A45); cone('h', 0, 2.5, .4, .2, .07, .2, GOLD2); spot(4, 'h', (0, 2.62, .4), 2.2)                # the jewel in it
def monkey_side(s):
    up, fore, thigh, shin = ('r', 'v', '1', '3') if s > 0 else ('l', 'u', '2', '4')
    sh, el, wr = (s * .64, 1.72, .16), (s * .78, 1.1, .3), (s * .78, .26, .44)
    pivot(up, *sh); pivot(fore, *el)
    ball('b', s * .6, 1.76, .1, .3, .27, .3, DARK); ball(up, s * .68, 1.8, .14, .26, .16, .26, GOLD, (0, 0, -s * 20)); cone(up, s * .8, 1.98, .14, .07, .14, .07, GOLD2, (0, 0, -s * 30))      # a golden plate on his shoulder
    bone(up, sh, el, .22, FUR); ball(up, s * .74, 1.42, .24, .25, .3, .25, FUR); bone(fore, el, wr, .19, FUR); ball(fore, s * .79, .82, .36, .23, .3, .23, DARK)
    for k in range(4): tuft(fore, lerp(el, wr, .15 + k * .17), (s * .7, -.2, -.7), .13, FUR if k % 2 else DARK); tuft(up, lerp(sh, el, .2 + k * .2), (s * .8, 0, -.6), .12, DARK if k % 2 else FUR)
    ball(fore, s * .78, .13, .5, .21, .15, .22, DARK); hit(fore, (s * .78, .15, .48), (s * .78, .16, .52), .22)
    for k in range(4): ball(fore, s * (.66 + k * .08), .07, .68, .045, .06, .07, 0x3A2616)
    g = '5' if s > 0 else '6'; at = lerp(el, wr, .68); pivot(g, *at)                    # a part of its own, so it can break off
    disc(g, at, el, wr, .27, .09, GOLD); disc(g, at, el, wr, .285, .03, GOLD2)
    for k in range(8): ang = k * .785; ball(g, at[0] + math.sin(ang) * .265, at[1], at[2] + math.cos(ang) * .265, .035, .035, .035, RED if k % 2 else 0x35C4D8)
    spot(0 if s > 0 else 1, fore, lerp(el, wr, .68), 2.4)                  # the golden ring on his wrist
    hp, kn, an = (s * .3, .95, -.15), (s * .44, .52, .1), (s * .42, .12, -.06)
    pivot(thigh, *hp); pivot(shin, *kn)
    bone(thigh, hp, kn, .22, FUR); bone(shin, kn, an, .16, FUR); ball(shin, s * .42, .07, .08, .17, .08, .27, DARK); hit(shin, (s * .42, .08, 0), (s * .42, .08, .2), .15)
    for k in range(4): ball(shin, s * (.3 + k * .08), .05, .34, .04, .045, .06, 0x3A2616)
    g = '7' if s > 0 else '8'; at = lerp(kn, an, .7); pivot(g, *at)
    disc(g, at, kn, an, .22, .08, GOLD); disc(g, at, kn, an, .235, .028, GOLD2)
    for k in range(6): ang = k * 1.047; ball(g, at[0] + math.sin(ang) * .215, at[1], at[2] + math.cos(ang) * .215, .03, .03, .03, RED if k % 2 else 0x35C4D8)
    spot(2 if s > 0 else 3, shin, lerp(kn, an, .7), 2.2)                    # and on his ankle
both(monkey_side)
tail = [(0, 1.0, -.5), (0, .8, -.9), (0, .92, -1.3), (0, 1.3, -1.5), (0, 1.68, -1.4), (0, 1.84, -1.14)]
for a, b_ in zip(tail, tail[1:]): bone('t', a, b_, .08, FUR)
disc('t', tail[4], tail[3], tail[4], .12, .05, GOLD); ball('t', 0, 1.86, -1.08, .12, .12, .12, DARK); tuft('t', (0, 1.86, -1.02), (0, .4, 1), .14, DARK)

# ---- a giant jungle tree, 1 high here and about 38 m in the game: bananas hang under its leaves ----
BARK, BARK2, LEAF = 0x6B4A2E, 0x59391F, (0x2F7A2E, 0x3F8F3A, 0x4FA043, 0x5DB34D, 0x357A31)
model('jtree', 'jungle tree')
trunk = [(0, 0, 0), (.02, .2, .01), (-.015, .42, .025), (.01, .62, -.01), (0, .76, 0)]
for i, (a, b_) in enumerate(zip(trunk, trunk[1:])): bone('b', a, b_, .05 - i * .006, BARK if i % 2 else BARK2, 's', 1.25)
for i in range(7): disc('b', lerp((0, .08, 0), (0, .7, 0), i / 6), (0, 0, 0), (0, 1, 0), .05 - i * .003, .006, BARK2)
for a in range(7):                                            # roots like walls, as jungle giants have
    x, z = math.sin(a * .9), math.cos(a * .9)
    limb('b', (x * .03, .13, z * .03), (x * .19, 0, z * .19), .028, BARK2); limb('b', (x * .03, .07, z * .03), (x * .11, .0, z * .11), .04, BARK)
    box('b', x * .09, .06, z * .09, .012, .07, .08, BARK2, (0, math.degrees(a * .9), 0))
for a in range(8):                                            # branches, each with leaves in three layers
    ang = a * .785 + (.2 if a % 2 else 0); x, z = math.sin(ang), math.cos(ang); far = .21 if a % 2 else .3; high = .86 if a % 2 else .8
    start = (x * .02, .6 + .02 * a, z * .02); end = (x * far, high, z * far)
    limb('b', start, end, .014, BARK); hit('b', start, end, .014) if a % 2 == 0 else None
    ball('b', end[0], high + .03, end[2], .15, .055, .15, LEAF[a % 5]); ball('b', end[0] * .7, high + .07, end[2] * .7, .12, .05, .12, LEAF[(a + 2) % 5]); ball('b', end[0] * 1.2, high - .01, end[2] * 1.2, .09, .035, .09, LEAF[(a + 3) % 5])
    for k in (-1, 1): box('b', end[0] * 1.25 + z * k * .05, high - .05, end[2] * 1.25 - x * k * .05, .012, .002, .09, LEAF[(a + k) % 5], (38, math.degrees(ang) + k * 25, 0))      # leaves that hang down
    if a % 2 == 0:                                            # a bunch of bananas, and a vine
        bx, bz = x * far * .62, z * far * .62; limb('b', (bx, high - .08, bz), (bx, high - .15, bz), .004, BARK2)
        for k in range(6): q = k * 1.05; ball('b', bx + math.sin(q) * .014, high - .17 - .012 * (k % 2), bz + math.cos(q) * .014, .009, .03, .009, 0xFFD23D if k % 2 else 0xF2B92A, (math.cos(q) * 18, 0, -math.sin(q) * 18))
        limb('b', (x * far * .9, high - .03, z * far * .9), (x * far * .95, .42 + .04 * a, z * far * .95), .0035, 0x357A31)
ball('b', 0, .93, 0, .17, .07, .17, LEAF[3]); ball('b', .03, .98, -.02, .1, .045, .1, LEAF[2])
hit('b', (0, .02, 0), (0, .76, 0), .05); hit('b', (0, .88, 0), (0, .9, 0), .2)

model('banana', 'banana')                                    # 1 long
for k in range(5):
    a = (k - 2) * .38; ball('b', math.sin(a) * .42, .16 - math.cos(a) * .16 + .0, 0, .14, .1, .1, 0xFFD23D, (0, 0, -math.degrees(a)))
ball('b', .31, .06, 0, .05, .05, .05, 0x5A4420); ball('b', -.31, .07, 0, .04, .06, .04, 0x7A6A2A)

# ---- small things that fly around ----
for i, c in (('bmark', 0xFF7A2E), ('zmark', 0x6FD8FF), ('gmark', 0x7CE04A)):
    model(i, i); box('b', 0, 0, 0, 1, .012, .1, c); box('b', 0, 0, 0, .1, .012, 1, c)
    for a in range(12): box('b', math.sin(a * .5236) * .96, 0, math.cos(a * .5236) * .96, .26, .014, .05, c, (0, math.degrees(a * .5236), 0))
for i, c in (('bdust', 0xB8A985), ('bleaf', 0x4FA043), ('bspark', 0xFFE27A), ('bgoo', 0x7CE04A), ('bfluff', 0xE8EEF5)):
    model(i, i); (box if i == 'bleaf' else ball)('b', 0, 0, 0, .5, .5 if i != 'bleaf' else .08, .5, c)
model('bolt', 'lightning')                                   # 1 wide, 40 high, with forks
y = 0; x = 0
for k in range(8):
    nx = (.5, -.4, .3, -.5, .2, -.3, .4, 0)[k]; limb('b', (x, y, 0), (nx, y + 5, 0), .3, 0xCFF4FF, 'b'); limb('b', (x * .6, y, .2), (nx * .6, y + 5, .2), .13, 0xFFFFFF, 'b')
    if k % 2: limb('b', (x, y, 0), (x + (1.6 if k % 4 == 1 else -1.6), y - 3.2, .8), .1, 0xCFF4FF, 'b')
    x = nx; y += 5
model('brock', 'rock')
box('b', 0, 0, 0, .8, .8, .8, 0x9A8A6A); box('b', .1, .1, 0, .7, .7, .7, 0x86775A, (30, 40, 20)); box('b', -.1, 0, .1, .72, .72, .72, 0xAE9E7C, (-25, 15, 50))
model('feather', 'feather')                                  # 1 long, pointing forward
box('b', 0, 0, 0, .012, .012, .5, 0xE8EEF5); box('b', .07, 0, -.05, .07, .008, .38, 0x4A5F8A, (0, 0, 14)); box('b', -.07, 0, -.05, .07, .008, .38, 0x3A4A6B, (0, 0, -14))
box('b', 0, 0, .42, .03, .01, .1, 0xFFE27A)
model('bweb', 'web')
ball('b', 0, 0, 0, .5, .5, .5, 0xE8EEF5)
for a in range(6): limb('b', (0, 0, 0), (math.sin(a * 1.047) * .8, math.cos(a * 2.1) * .5, math.cos(a * 1.047) * .8), .03, 0xFFFFFF)
model('bpool', 'poison')                                     # 1 wide
ball('b', 0, 0, 0, 1, .03, 1, 0x58B83A); ball('b', .3, .02, .2, .4, .04, .4, 0x7CE04A); ball('b', -.4, .02, -.3, .3, .04, .3, 0x9AF060); ball('b', .1, .03, -.5, .2, .05, .2, 0x7CE04A)
model('bstab', 'leg spike')                                  # 1 wide, 3 high
cone('b', 0, 1.5, 0, .5, 1.5, .5, 0x2A2433); cone('b', 0, 2.4, 0, .2, .7, .2, 0xE5383B)
model('bbone', 'bone')
box('b', 0, 0, 0, .04, .04, .3, 0xEDE8DA)
for z in (.3, -.3):
    for x in (.05, -.05): ball('b', x, 0, z, .07, .06, .07, 0xF8F4E8)
for i, c in (('fillgold', 0xFFC83D), ('fillsky', 0x6FD8FF), ('fillsand', 0xE0A84A), ('fillred', 0xE5383B), ('fillgreen', 0x7CE04A)):
    model(i, i); box('b', 5, 0, 0, 5, .26, .05, c)

# ---- the Storm Roc: wings 7.6 wide here, 6.5 times that in the game. It looks along +z ----
SKY, NIGHT, PALE, BOLT, STORM = 0x4A5F8A, 0x2B3656, 0xDCE6F5, 0xFFE27A, 0x73F7FF
model('roc', 'Storm Roc')
PARENTS['roc'] = 'ulvr5r6l7t8h'; 
pivot('h', 0, .25, .8); pivot('t', 0, .05, -.95); pivot('7', 0, .05, -.95); pivot('8', 0, .86, 1.3)
ball('b', 0, 0, 0, .55, .5, 1.05, SKY); ball('b', 0, -.14, .28, .46, .38, .72, PALE); ball('b', 0, .22, -.3, .42, .32, .62, NIGHT); hit('b', (0, 0, -.5), (0, 0, .5), .5)
for r_ in range(4):                                           # the feathers on its chest lie over each other
    for k in range(-2, 3): ball('b', k * .16, -.3 - r_ * .03 + abs(k) * .05, .78 - r_ * .26, .1, .03, .14, PALE if (k + r_) % 2 else 0xB9C7E0, (-15, 0, 0))
for k in range(-3, 4): tuft('b', (k * .11, .28 - abs(k) * .03, .82), (k * .3, .5, .8), .13, PALE)                                    # a ruff around its neck
ball('b', 0, .56, -.1, .2, .2, .2, STORM); ball('b', 0, .58, -.1, .1, .27, .1, 0xFFFFFF)                                               # the storm stone on its back, held by golden claws
for a in range(4): x, z = math.sin(a * 1.571 + .785), math.cos(a * 1.571 + .785); limb('b', (x * .3, .34, -.1 + z * .3), (x * .13, .66, -.1 + z * .13), .035, 0xFFC83D, 'c', 1.0)
spot(4, 'b', (0, .56, -.1), 2.2)
bone('h', (0, .2, .78), (0, .5, 1.25), .27, SKY); ball('h', 0, .58, 1.36, .32, .29, .34, PALE); box('h', 0, .7, 1.52, .26, .03, .16, NIGHT, (-12, 0, 0))
cone('h', 0, .5, 1.78, .14, .28, .12, 0xFFB52E, (90, 0, 0)); cone('h', 0, .38, 1.96, .07, .13, .06, 0xE08A1E, (150, 0, 0)); cone('h', 0, .4, 1.68, .1, .16, .09, 0xE08A1E, (98, 0, 0))    # a hooked beak
for k in range(6): box('8', 0, .86 + k * .05, 1.3 - k * .17, .025, .2 + .02 * k, .1, BOLT if k % 2 else NIGHT, (-48 - k * 7, 0, 0))                                                       # its crest
spot(3, 'h', (0, 1.0, 1.0), 2.4)
def roc_side(s):
    inner, outer, leg = ('r', 'v', '1') if s > 0 else ('l', 'u', '2')
    sh, el, tip = (s * .45, .22, .15), (s * 1.9, .22, .1), (s * 3.8, .22, -.25)
    pivot(inner, *sh); pivot(outer, *el); pivot(leg, s * .22, -.3, -.15)
    ball('h', s * .2, .64, 1.52, .065, .065, .05, BOLT); ball('h', s * .22, .64, 1.555, .028, .035, .02, 0x1A1A22)
    bone(inner, sh, el, .09, PALE, 's', 1.05); bone(outer, el, tip, .065, PALE, 's', 1.05)
    box(inner, s * 1.15, .25, .28, .78, .05, .22, NIGHT); box(outer, s * 2.75, .25, .2, .9, .04, .18, NIGHT, (0, s * 8, 0))
    for row, (deep, col) in enumerate(((.42, SKY), (.66, 0x5B72A3), (.95, NIGHT))):                    # three rows of feathers, longer towards the back
        for k in range(7): box(inner, s * (.55 + k * .21), .21 - row * .025, .12 - deep * .5, .115, .014, deep * .5, col if (k + row) % 2 else 0x3A4A6B, (0, s * (-3 - k), 0))
        for k in range(9): box(outer, s * (2.0 + k * .2), .21 - row * .025, .08 - deep * .5 - k * .02, .11, .012, deep * (.5 + k * .03), col if (k + row) % 2 else 0x3A4A6B, (0, s * (-8 - k * 5), 0))
    for k in range(5): box(outer, s * (3.55 + k * .1), .2, -.55 - k * .1, .07, .012, .62 - k * .04, BOLT if k in (1, 3) else NIGHT, (0, s * (-42 - k * 9), 0))        # the long feathers at the tip
    for k in range(5): ball('5' if s > 0 else '6', s * (.9 + k * .16), .31, -.1, .07, .04, .12, BOLT if k % 2 == 0 else 0xFFF3B8)                                                    # a patch of bright feathers: the weak spot
    pivot('5' if s > 0 else '6', s * 1.22, .3, -.1); spot(0 if s > 0 else 1, inner, (s * 1.22, .3, -.1), 3.4)
    hit(inner, (s * .7, .2, -.25), (s * 1.8, .2, -.25), .3); hit(outer, (s * 2.1, .2, -.3), (s * 3.5, .2, -.5), .28)
    bone(leg, (s * .22, -.3, -.15), (s * .26, -.7, .05), .09, PALE); limb(leg, (s * .26, -.68, .05), (s * .26, -.86, .16), .045, 0xFFB52E)
    for k in (-1, 0, 1): cone(leg, s * .26 + k * .09, -.93, .3 + abs(k) * -.05, .035, .13, .035, 0x1E1A24, (120, k * 25, 0))
    cone(leg, s * .26, -.92, .02, .03, .1, .03, 0x1E1A24, (-130, 0, 0))
both(roc_side)
for k in range(7): box('7' if k in (2, 4) else 't', (k - 3) * .15, .05, -1.55 - (.15 if k == 3 else 0) + abs(k - 3) * .08, .095, .018, .62, (NIGHT, SKY, BOLT, PALE, BOLT, SKY, NIGHT)[k], (0, (k - 3) * 8, 0))
hit('t', (0, .05, -1.1), (0, .05, -2.0), .3); spot(2, 't', (0, .08, -1.6), 2.8)

# ---- the Sand Wyrm: each part is 1 thick here, 3.2 times that in the game. It looks along +z ----
SAND, SHELL, GLOW, STONE, SHELL2 = 0xC9A66B, 0x8A6E45, 0xFF8A2E, 0xB45CFF, 0x6B5434
def wyrm_body(i, name, band=None, tip=False):
    model(i, name)
    ball('b', 0, 0, 0, 1, 1, 1.2, SAND); ball('b', 0, -.32, 0, .92, .76, 1.1, 0xE3CFA0); hit('b', (0, 0, -.3), (0, 0, .3), 1)
    for z in (-.7, -.23, .23, .7):                            # plates over its back, each with a row of spikes
        box('b', 0, .86, z, .56, .15, .2, SHELL, (-12, 0, 0)); box('b', .62, .62, z, .2, .13, .19, SHELL2, (-12, 0, -42)); box('b', -.62, .62, z, .2, .13, .19, SHELL2, (-12, 0, 42))
        cone('b', 0, 1.14, z - .05, .11, .26, .11, SHELL2, (-25, 0, 0))
        for s in (1, -1): cone('b', s * .5, 1.0, z - .04, .07, .16, .07, SHELL2, (-20, 0, -s * 30)); cone('b', s * 1.0, .12, z, .1, .24, .1, SHELL2, (0, 0, -s * 82))
    for z in (-.5, 0, .5): box('b', 0, -.98, z, .5, .06, .16, 0xD9C290)
    if band:                                                  # a ring of glowing crystal: the weak spot
        for a in range(12):
            ang = a * .5236; box('b', math.sin(ang) * 1.04, math.cos(ang) * 1.04, 0, .3, .1, .28, band, (0, 0, -math.degrees(ang)))
            if a % 2 == 0: cone('b', math.sin(ang) * 1.24, math.cos(ang) * 1.24, 0, .12, .22, .12, 0xFFC27A, (0, 0, -math.degrees(ang)))
    if tip:
        cone('b', 0, 0, -1.6, .75, .9, .75, SHELL, (-90, 0, 0)); ball('b', 0, 0, -2.5, .55, .55, .7, STONE); cone('b', 0, 0, -3.4, .32, .55, .32, 0xD9A6FF, (-90, 0, 0))
        for a in range(5): ang = a * 1.257; cone('b', math.sin(ang) * .55, math.cos(ang) * .55, -2.3, .12, .5, .12, SHELL2, (-90 + math.cos(ang) * 30, 0, -math.sin(ang) * 30))
        hit('b', (0, 0, -1.2), (0, 0, -2.8), .5)
wyrm_body('wyrmseg', 'Sand Wyrm'); wyrm_body('wyrmarm', 'Sand Wyrm plate', GLOW); wyrm_body('wyrmtail', 'Sand Wyrm tail', None, True)
model('wyrmhead', 'Sand Wyrm head')                          # four jaws that open, around a throat full of teeth
ball('b', 0, 0, -.1, 1.1, 1.1, 1.3, SAND); ball('b', 0, 0, .6, 1.0, 1.0, .8, SHELL); ball('b', 0, 0, 1.15, .7, .7, .4, 0x3A1E1E); ball('b', 0, 0, 1.0, .45, .45, .5, 0x1E0E0E); hit('b', (0, 0, -.3), (0, 0, .6), 1.05)
for ring_, (rad, z, n, size) in enumerate(((.62, 1.3, 12, .2), (.46, 1.12, 9, .16), (.3, .95, 6, .13))):
    for a in range(n): ang = a * 2 * math.pi / n + ring_ * .3; cone('b', math.sin(ang) * rad, math.cos(ang) * rad, z, size * .35, size, size * .35, 0xF4EBD0, (90 + math.cos(ang) * -25, 0, math.sin(ang) * 25))
for z in (-.6, 0):
    box('b', 0, 1.04, z, .58, .16, .24, SHELL, (-10, 0, 0)); cone('b', 0, 1.34, z - .06, .15, .32, .15, SHELL2, (-25, 0, 0))
    for s in (1, -1): cone('b', s * 1.08, .2, z, .13, .3, .13, SHELL2, (0, 0, -s * 80)); ball('b', s * .72, .6, .55 + z * .2, .13, .13, .13, GLOW)
for g, (x, y) in zip('r1l2', ((1, 0), (0, 1), (-1, 0), (0, -1))):
    base = (x * .82, y * .82, .75); pivot(g, *base)
    limb(g, base, (x * .95, y * .95, 1.7), .3, SHELL2, 'c', 1.0); limb(g, (x * .9, y * .9, 1.5), (x * .5, y * .5, 2.7), .2, 0x4A3A24, 'c', 1.0); ball(g, x * .84, y * .84, .9, .34, .34, .34, SHELL)
    for k in range(3): cone(g, x * (.72 - k * .08), y * (.72 - k * .08), 1.4 + k * .35, .05, .16, .05, 0xF4EBD0, (0 if y else 0, 0, x * 90) if x else (90 + 90 * y, 0, 0))
    hit(g, base, (x * .7, y * .7, 2.4), .22)

# ---- the Widow Queen: a spider, 5.5 times this size in the game. She looks along +z. Each leg has a knee ----
INK, INK2, BAND, EYE, HAIR = 0x221C2B, 0x2E2638, 0xE5383B, 0xFF5A55, 0x4A4058
model('spider', 'Widow Queen')
PARENTS['spider'] = 'A1B2C3D4EuFvGfNg'
pivot('t', 0, .95, -.1); pivot('h', 0, .78, .78)
ball('b', 0, .88, .32, .5, .38, .58, INK); ball('b', 0, 1.0, .25, .4, .3, .45, INK2); ball('b', 0, .84, .8, .32, .28, .3, INK2); hit('b', (0, .88, .1), (0, .88, .6), .42)
for k in range(5): tuft('b', (0, 1.24, .55 - k * .18), (0, 1, -.3), .1, HAIR)
ball('t', 0, 1.02, -.95, .82, .72, 1.08, INK); ball('t', 0, 1.1, -.95, .72, .62, .96, INK2); hit('t', (0, 1.02, -1.4), (0, 1.02, -.5), .75)
cone('t', 0, 1.72, -.72, .22, .15, .25, BAND, (180, 0, 0)); cone('t', 0, 1.72, -1.2, .22, .15, .25, BAND); ball('t', 0, 1.7, -.96, .1, .08, .1, 0xFF7A6B); spot(4, 't', (0, 1.72, -.96), 2.4)      # the red hourglass on her back
for a in range(14):                                           # hairs, and red spots along her sides
    ang = a * .449; tuft('t', (math.sin(ang) * .62, 1.3 + math.cos(ang * 2) * .12, -.95 + math.cos(ang) * .8), (math.sin(ang), .9, math.cos(ang)), .11, HAIR)
    if a % 2: ball('t', math.sin(ang) * .8, .95, -.95 + math.cos(ang) * 1.02, .08, .08, .05, BAND, (0, math.degrees(ang), 0))
cone('t', 0, .42, -1.95, .13, .2, .13, HAIR, (200, 0, 0)); cone('t', .14, .5, -1.85, .07, .14, .07, HAIR, (200, 0, 0)); cone('t', -.14, .5, -1.85, .07, .14, .07, HAIR, (200, 0, 0))
for s in (1, -1):
    for k in range(4): ball('b', s * (.07 + .07 * (k % 2)), 1.0 - .07 * (k // 2), 1.04 - .04 * k, .045 - .008 * (k // 2), .045, .035, EYE)
    limb('h', (s * .13, .74, .98), (s * .15, .5, 1.12), .09, HAIR); limb('h', (s * .15, .52, 1.12), (s * .1, .22, 1.06), .05, 0x1A1420, 'c', 1.0); ball('h', s * .1, .2, 1.05, .03, .05, .03, 0x7CE04A)   # fangs that drip
    pg = 'r' if s > 0 else 'l'; pivot(pg, s * .25, .72, .85)
    limb(pg, (s * .25, .72, .85), (s * .42, .82, 1.2), .06, INK2); limb(pg, (s * .42, .82, 1.2), (s * .36, .45, 1.45), .045, HAIR); ball(pg, s * .36, .42, 1.46, .06, .06, .06, BAND)
LEGS = (('1', 'A', 1, .62, 1.9), ('2', 'B', -1, .62, 1.9), ('3', 'C', 1, .34, .9), ('4', 'D', -1, .34, .9), ('u', 'E', 1, .04, -.3), ('v', 'F', -1, .04, -.3), ('f', 'G', 1, -.24, -1.5), ('g', 'N', -1, -.24, -1.5))
for n_, (g, low, s, z, reach) in enumerate(LEGS):
    hip, knee, shin, foot = (s * .42, .88, z), (s * 1.5, 2.05, z + reach * .4), (s * 2.35, 1.0, z + reach * .8), (s * 2.7, 0, z + reach)
    pivot(g, *hip); pivot(low, *knee)
    bone(g, hip, knee, .11, INK); ball(g, *hip, .16, .14, .16, INK2); bone(low, knee, shin, .085, INK2); bone(low, shin, foot, .06, INK); ball(low, *knee, .16, .16, .16, HAIR); ball(low, *shin, .1, .1, .1, HAIR)
    cone(low, foot[0], .14, foot[2], .05, .16, .05, 0x1A1420, (180, 0, 0))
    for k in range(3): tuft(g, lerp(hip, knee, .3 + k * .25), (0, .8, -.6 if z > 0 else .6), .09, HAIR); tuft(low, lerp(knee, shin, .2 + k * .3), (s * .5, .8, 0), .08, HAIR)
    if n_ < 4:                                                # the legs you can cut have red bands
        for k in (.35, .5, .65): disc(g, lerp(hip, knee, k), hip, knee, .15, .05, BAND)
        spot(n_, g, lerp(hip, knee, .5), 2.6)

# ---- the dungeon: a goblin is 1.15 m, a skeleton 1.8 m ----
def goblin(i, name, skin, dark, cloth, big):
    model(i, name)
    pivot('h', 0, .72, 0); pivot('r', .2, .66, 0); pivot('l', -.2, .66, 0); pivot('1', .09, .36, 0); pivot('2', -.09, .36, 0)
    ball('b', 0, .52, 0, .2, .2, .15, cloth); ball('b', 0, .4, .02, .19, .14, .15, 0x5A4630); box('b', 0, .42, 0, .2, .025, .16, 0x2A2024)
    ball('h', 0, .88, .02, .19, .17, .17, skin); cone('h', 0, .85, .2, .04, .09, .04, dark, (80, 0, 0)); box('h', 0, .78, .17, .09, .012, .02, 0x2A2024)
    for s in (1, -1):
        g, k = ('r', '1') if s > 0 else ('l', '2')
        cone('h', s * .26, .92, 0, .05, .14, .03, skin, (0, 0, -s * 75)); ball('h', s * .08, .92, .16, .04, .045, .03, 0xFFD23D); ball('h', s * .08, .92, .185, .015, .025, .012, 0x1A1A22)
        limb(g, (s * .2, .66, 0), (s * .27, .42, .08), .055, skin); ball(g, s * .27, .38, .1, .06, .06, .06, dark)
        limb(k, (s * .09, .36, 0), (s * .1, .08, 0), .065, skin); ball(k, s * .1, .04, .05, .07, .04, .11, 0x5A4630)
    if big:                                                  # the chief: a helmet with horns, and a club
        ball('h', 0, .98, 0, .2, .12, .19, 0x7D7F86)
        for s in (1, -1): cone('h', s * .2, 1.08, 0, .04, .12, .04, 0xF4EBD0, (0, 0, -s * 35))
        limb('r', (.27, .34, .1), (.3, .95, .5), .045, 0x6B4A2E); ball('r', .31, 1.02, .55, .14, .2, .14, 0x59391F, (30, 0, 0))
        for a in range(5): cone('r', .31 + math.sin(a * 1.257) * .14, 1.02 + math.cos(a * 1.257) * .1, .55, .03, .06, .03, 0xC6CDD8, (0, 0, -math.degrees(a * 1.257)))
        ball('b', 0, .56, .04, .23, .2, .17, 0x7D7F86)
    else:
        box('r', .27, .44, .26, .012, .03, .16, 0xC6CDD8, (-10, 0, 0)); box('r', .27, .4, .11, .05, .012, .015, 0x5A4630)
goblin('goblin', 'Goblin', 0x6FB04E, 0x4E8B3A, 0x8A5A2E, False); goblin('chief', 'Goblin Chief', 0x4E8B3A, 0x2F5E26, 0xB5302E, True)
def skeleton(i, name, bone, big):
    dark = 0x2A2024
    model(i, name)
    pivot('h', 0, 1.5, 0); pivot('r', .2, 1.4, 0); pivot('l', -.2, 1.4, 0); pivot('1', .1, .85, 0); pivot('2', -.1, .85, 0)
    box('b', 0, 1.15, 0, .025, .32, .025, bone); box('b', 0, .86, 0, .14, .05, .07, bone)
    for k in range(4): box('b', 0, 1.36 - k * .09, .02, .17 - k * .012, .018, .1, bone)
    box('b', 0, 1.42, 0, .2, .025, .04, bone)
    ball('h', 0, 1.64, .02, .12, .13, .13, bone); box('h', 0, 1.53, .06, .07, .04, .06, bone)
    for s in (1, -1):
        g, k = ('r', '1') if s > 0 else ('l', '2')
        ball('h', s * .045, 1.65, .13, .03, .035, .02, dark)
        limb(g, (s * .2, 1.4, 0), (s * .26, 1.08, .04), .028, bone, 'b'); limb(g, (s * .26, 1.08, .04), (s * .27, .8, .2), .024, bone, 'b'); ball(g, s * .27, .77, .22, .04, .04, .04, bone)
        limb(k, (s * .1, .85, 0), (s * .11, .45, .03), .034, bone, 'b'); limb(k, (s * .11, .45, .03), (s * .11, .06, 0), .028, bone, 'b'); box(k, s * .11, .025, .05, .045, .025, .1, bone)
    if big:                                                  # the Bone Knight: armour, a helmet and a long sword
        box('b', 0, 1.22, .03, .2, .2, .12, 0x565B6E); box('b', 0, 1.24, .15, .08, .1, .01, 0xB5302E)
        ball('h', 0, 1.7, 0, .15, .12, .16, 0x565B6E); cone('h', 0, 1.9, -.02, .03, .12, .03, 0xB5302E); box('h', 0, 1.62, .15, .12, .012, .02, 0x565B6E)
        for s in (1, -1): ball('b', s * .23, 1.43, 0, .09, .07, .09, 0x565B6E)
        box('r', .27, 1.25, .5, .015, .05, .55, 0xC6CDD8, (-48, 0, 0)); box('r', .27, .86, .2, .09, .015, .02, 0xFFC83D, (-48, 0, 0))
skeleton('skeleton', 'Skeleton', 0xEDE8DA, False); skeleton('knight', 'Bone Knight', 0xD9D2BE, True)


# ---- more monsters of the dungeon ----
model('slime', 'Slime')                                      # 1 wide, .8 high; the Slime King is the same one, much bigger
pivot('b', 0, 0, 0)
ball('b', 0, .34, 0, .5, .36, .5, 0x3FB868); ball('b', 0, .5, 0, .4, .3, .4, 0x6FD98C); ball('b', -.14, .68, .1, .1, .06, .08, 0xD9FFE4); ball('b', 0, .03, 0, .56, .05, .56, 0x2E8A4C)
for s in (1, -1): ball('b', s * .16, .46, .4, .085, .1, .06, 0xFFFFFF); ball('b', s * .16, .46, .45, .04, .055, .03, 0x14241A)
box('b', 0, .29, .47, .14, .022, .02, 0x14241A)
for a in range(5): ball('b', math.sin(a * 1.4) * .22, .3 + .05 * (a % 3), math.cos(a * 1.4) * .2, .06, .06, .06, 0x2E8A4C)
model('mage', 'Dark Mage')
ROBE, ROBE2, MAGIC = 0x3A2458, 0x24163A, 0xB45CFF
pivot('h', 0, 1.42, 0); pivot('r', .2, 1.32, 0); pivot('l', -.2, 1.32, 0); pivot('1', .1, .5, 0); pivot('2', -.1, .5, 0)
cone('b', 0, .72, 0, .42, .72, .34, ROBE); ball('b', 0, 1.2, 0, .22, .24, .16, ROBE); box('b', 0, .85, .2, .05, .4, .02, MAGIC, (-14, 0, 0)); ball('b', 0, 1.0, .02, .24, .05, .2, 0xFFC83D)
ball('h', 0, 1.6, .02, .14, .15, .14, 0x14101E); cone('h', 0, 1.82, -.05, .2, .34, .2, ROBE2, (-14, 0, 0)); ball('h', 0, 1.62, -.03, .18, .2, .16, ROBE2)
for s in (1, -1):
    ball('h', s * .05, 1.6, .15, .026, .02, .015, 0xFF6FD0); g = 'r' if s > 0 else 'l'
    limb(g, (s * .2, 1.32, 0), (s * .33, 1.0, .16), .07, ROBE); ball(g, s * .34, .97, .19, .05, .05, .05, 0xCFC6B0)
limb('r', (.34, .35, .2), (.34, 1.75, .2), .022, 0x59391F); ball('r', .34, 1.84, .2, .08, .08, .08, MAGIC); ball('r', .34, 1.84, .2, .045, .11, .045, 0xF0D9FF)

# ---- what you can buy for the dungeon. The hand is at 0, 0, 0 and points along +z ----
STEEL, EDGE, WOOD, WRAP = 0x8A94A6, 0xE4EAF4, 0x6B4A2E, 0x3A2616
model('w_sword', 'Long sword')
box('b', 0, 0, .78, .032, .012, .58, STEEL); box('b', 0, 0, .78, .012, .016, .56, 0x5C6679); box('b', .034, 0, .78, .01, .005, .57, EDGE); box('b', -.034, 0, .78, .01, .005, .57, EDGE); cone('b', 0, 0, 1.44, .036, .1, .012, EDGE, (90, 0, 0))
box('b', 0, 0, .18, .15, .02, .024, 0xFFC83D); ball('b', .16, 0, .18, .03, .03, .03, 0xE5383B); ball('b', -.16, 0, .18, .03, .03, .03, 0xE5383B); limb('b', (0, 0, -.12), (0, 0, .17), .02, WRAP); ball('b', 0, 0, -.14, .034, .034, .034, 0xFFC83D)
model('w_hammer', 'War hammer')
limb('b', (0, 0, -.15), (0, 0, .95), .02, WOOD); limb('b', (0, 0, -.13), (0, 0, .12), .025, WRAP)
box('b', 0, 0, .95, .11, .2, .11, STEEL); box('b', 0, .21, .95, .125, .03, .125, 0x5C6679); box('b', 0, -.21, .95, .125, .03, .125, 0x5C6679); box('b', 0, 0, .95, .118, .05, .118, 0xFFC83D); cone('b', 0, 0, 1.12, .04, .08, .04, STEEL, (90, 0, 0))
model('w_bow', 'Bow')                                        # held in the left hand; the arrow flies along +z
prev = None
for k in range(-6, 7):
    y = k * .1; p = (0, y, .06 - (k / 6) ** 2 * .2 + (.05 if abs(k) == 6 else 0))
    if prev: limb('b', prev, p, .017 if abs(k) < 4 else .012, WOOD if k % 2 else 0x8A5A2E)
    prev = p
limb('b', (0, -.08, .055), (0, .08, .055), .022, WRAP); ball('b', 0, .6, -.09, .018, .018, .018, 0xFFC83D); ball('b', 0, -.6, -.09, .018, .018, .018, 0xFFC83D)
def staff(i, name, c, c2, light):
    model(i, name)
    limb('b', (0, 0, -.35), (0, 0, .72), .017, WOOD); limb('b', (0, 0, -.06), (0, 0, .08), .022, WRAP)
    for a in range(4): x, y = math.sin(a * 1.571) * .06, math.cos(a * 1.571) * .06; limb('b', (x * .2, y * .2, .68), (x, y, .78), .011, c2); limb('b', (x, y, .78), (x * .5, y * .5, .92), .009, c2, 'c', 1.0)
    ball('b', 0, 0, .81, .05, .05, .055, c); ball('b', 0, 0, .81, .024, .024, .08, light)
staff('w_fire', 'Fire staff', 0xFF6A1A, 0x5C2A1A, 0xFFE27A); staff('w_ice', 'Ice staff', 0x6FD8FF, 0x4A6E8A, 0xFFFFFF); staff('w_storm', 'Storm staff', 0xFFE27A, 0x4A4A6B, 0xFFFFFF); staff('w_heal', 'Healing staff', 0x7CE04A, 0xE4EAF4, 0xFFFFFF)
model('w_shield', 'Shield')                                  # on the left arm, its front along +z
ball('b', 0, 0, .08, .36, .42, .05, WOOD); ball('b', 0, 0, .1, .1, .1, .07, STEEL); box('b', 0, 0, .125, .025, .38, .012, STEEL); box('b', 0, 0, .125, .32, .025, .012, STEEL)
for a in range(14): ang = a * .4488; box('b', math.sin(ang) * .345, math.cos(ang) * .405, .085, .09, .022, .025, STEEL, (0, 0, -math.degrees(ang)))
model('arrow', 'arrow')
limb('b', (0, 0, -.35), (0, 0, .35), .007, 0xC9A66B, 'b'); cone('b', 0, 0, .4, .02, .05, .02, STEEL, (90, 0, 0)); box('b', 0, .02, -.3, .003, .02, .06, 0xE5383B); box('b', .02, 0, -.3, .02, .003, .06, 0xE8EEF5)
model('fireball', 'fireball')
ball('b', 0, 0, 0, .2, .2, .2, 0xFF6A1A); ball('b', 0, 0, .04, .13, .13, .13, 0xFFE27A)
for a in range(6): cone('b', math.sin(a * 1.047) * .1, math.cos(a * 1.047) * .1, -.24, .07, .2, .07, 0xFF9A2E, (-90, 0, 0))
model('iceshard', 'ice shard')
cone('b', 0, 0, .2, .07, .25, .07, 0xBFF0FF, (90, 0, 0)); cone('b', 0, 0, -.12, .07, .1, .07, 0x6FD8FF, (-90, 0, 0)); cone('b', .06, .03, .05, .03, .12, .03, 0xFFFFFF, (80, 20, 0))
model('lightball', 'light')
ball('b', 0, 0, 0, .1, .1, .1, 0xB8FF8A); ball('b', 0, 0, 0, .05, .14, .05, 0xFFFFFF)
model('healring', 'healing')                                 # 1 wide
for a in range(16): ang = a * .3927; box('b', math.sin(ang) * .97, 0, math.cos(ang) * .97, .2, .02, .03, 0x7CE04A, (0, math.degrees(ang), 0))
model('spellmark', 'spell circle')                           # 1 wide, for the mage
for a in range(12): ang = a * .5236; box('b', math.sin(ang) * .96, 0, math.cos(ang) * .96, .26, .014, .05, MAGIC, (0, math.degrees(ang), 0))
for a in range(5): ang = a * 1.257; box('b', math.sin(ang) * .3, 0, math.cos(ang) * .3, .02, .012, .55, 0x8A3FE0, (0, math.degrees(ang) + 72, 0))
model('spellblast', 'spell')                                 # 1 wide, 3 high
cone('b', 0, 1.5, 0, .8, 1.5, .8, MAGIC); cone('b', 0, 1.2, 0, .45, 1.6, .45, 0xF0D9FF)
model('lump', 'a piece of a house')                          # what the bosses tear off and throw: about 1 to each side
box('b', 0, -.2, 0, .8, .55, .6, 0xD9C9A8); box('b', 0, -.2, 0, .82, .07, .62, WOOD); box('b', -.5, -.2, 0, .06, .56, .62, WOOD); box('b', .5, -.2, 0, .06, .56, .62, WOOD); box('b', .2, -.15, .61, .15, .2, .02, 0x2A2C34)
box('b', 0, .52, .33, .92, .06, .5, 0xA8452E, (38, 0, 0)); box('b', 0, .52, -.33, .92, .06, .5, 0x8E3A26, (-38, 0, 0)); box('b', .7, -.7, .1, .3, .2, .3, 0x9A8A6A, (20, 30, 10)); box('b', -.5, -.75, -.2, .25, .2, .3, 0x86775A, (-15, 10, 30))
model('trunk', 'a tree the boss tore out')                   # about 2 long, along +z
limb('b', (0, 0, -.9), (0, 0, .6), .16, 0x6B4A2E); ball('b', 0, 0, .95, .5, .5, .45, 0x3E8A34); ball('b', .2, .2, 1.2, .35, .3, .35, 0x4FA043); ball('b', -.25, -.1, .8, .35, .35, .35, 0x357A2C)
for a in range(6): ang = a * 1.047; limb('b', (0, 0, -.85), (math.sin(ang) * .4, math.cos(ang) * .4, -1.1), .05, 0x59391F)

# ---- what flies around when a golden ring breaks ----
model('ringbit', 'a piece of a golden ring')
for k in (-1, 0, 1): box('b', k * .3, abs(k) * -.09, 0, .17, .16, .34, (0xFFC83D, 0xD99A1E, 0xFFC83D)[k + 1], (0, 0, -k * 24)); box('b', k * .3, .12 - abs(k) * .09, 0, .15, .05, .12, 0xFFE9A8, (0, 0, -k * 24))
model('gembit', 'a jewel'); box('b', 0, 0, 0, .3, .3, .3, 0xD8322F, (45, 35, 0)); box('b', .1, .1, .1, .2, .2, .2, 0xFF8A7A, (20, 60, 30))

# ---- the dungeon: treasure, traps, the shop, and what lies around in the jungle, the ice and the lava ----
def chest(i, name, wood, metal, gem):                         # .7 high, its lid turns at the back. It opens towards -z
    model(i, name); pivot('h', 0, .42, .3)
    box('b', 0, .21, 0, .5, .21, .3, wood)
    for x in (-.4, 0, .4): box('b', x, .21, 0, .05, .22, .315, metal)
    for z in (-.29, .29): box('b', 0, .03, z, .51, .03, .03, metal); box('b', 0, .4, z, .51, .03, .03, metal)
    ball('b', 0, .4, 0, .42, .06, .24, 0xFFC83D)
    for k in range(9): ball('b', math.sin(k * 2.4) * .32, .44, math.cos(k * 2.4) * .16, .05, .025, .05, 0xFFE27A if k % 2 else 0xFFC83D)
    ball('b', .15, .46, -.05, .05, .05, .05, gem); ball('b', -.2, .46, .04, .045, .045, .045, 0x35C4D8)
    for k in range(5): a = (k - 2) * .55; box('h', 0, .44 + math.cos(a) * .22, math.sin(a) * .26, .5, .035, .09, wood, (math.degrees(a), 0, 0))
    for x in (-.4, 0, .4):
        for k in range(5): a = (k - 2) * .55; box('h', x, .455 + math.cos(a) * .23, math.sin(a) * .275, .055, .03, .09, metal, (math.degrees(a), 0, 0))
    box('h', 0, .44, -.32, .08, .09, .03, 0xFFC83D); box('h', 0, .43, -.35, .018, .035, .01, 0x2A2024)
chest('chest', 'Wooden chest', 0x7A5230, 0x5C6679, 0xE5383B); chest('chest2', 'Silver chest', 0x3A4A6B, 0xC6CDD8, 0xB45CFF); chest('chest3', 'Golden chest', 0x7A1E2E, 0xFFC83D, 0xFF5AD0)
model('spikes', 'spikes')                                     # 1 to each side; the spikes move up from under the floor
pivot('h', 0, 0, 0); box('b', 0, .02, 0, 1, .025, 1, 0x3A3D48); box('b', 0, .03, 0, .92, .025, .92, 0x23252E)
for x in range(4):
    for z in range(4): ball('b', (x - 1.5) * .46, .05, (z - 1.5) * .46, .1, .02, .1, 0x0E0F14); cone('h', (x - 1.5) * .46, .5, (z - 1.5) * .46, .075, .5, .075, 0xC6CDD8); cone('h', (x - 1.5) * .46, .86, (z - 1.5) * .46, .03, .15, .03, 0xB5302E)
model('axe', 'swinging axe')                                  # hangs from 0, 0, 0 and is 10 long
box('b', 0, -4.6, 0, .05, 4.6, .05, 0x4A4E5A); ball('b', 0, 0, 0, .25, .25, .25, 0x2B3142)
for k in range(6): box('b', 0, -1 - k * 1.4, 0, .08, .06, .08, 0x7D7F86)
for s in (1, -1):
    box('b', s * .4, -9.5, 0, .36, .34, .035, 0x8A94A6); box('b', s * .78, -9.5, 0, .1, .56, .022, 0xC6CDD8); box('b', s * .7, -9.05, 0, .16, .1, .022, 0xC6CDD8, (0, 0, s * 38)); box('b', s * .7, -9.95, 0, .16, .1, .022, 0xC6CDD8, (0, 0, -s * 38)); box('b', s * .87, -9.5, 0, .02, .62, .012, 0xF4F8FF)
ball('b', 0, -9.5, 0, .16, .16, .1, 0xB5302E)
model('crack', 'cracked floor')                               # 1 to each side
for k in range(9): box('b', (k % 3 - 1) * .64, .03 + .008 * (k % 2), (k // 3 - 1) * .64, .29, .03, .29, (0x6A6250, 0x5E5848, 0x746C5A)[k % 3], (k * 7 % 5 - 2, k * 11 % 9 - 4, k * 5 % 5 - 2))
model('pit', 'hole'); ball('b', 0, .02, 0, 1, .03, 1, 0x050507); ball('b', 0, .012, 0, 1.12, .03, 1.12, 0x2A2620)
for k in range(10): a = k * .628; box('b', math.sin(a) * 1.04, .04, math.cos(a) * 1.04, .14, .05, .1, 0x4A4438, (k * 9 % 20 - 10, math.degrees(a) + 15, 0))
model('lavapool', 'lava')                                     # 1 wide
ball('b', 0, 0, 0, 1.1, .03, 1.1, 0x3A1A12); ball('b', 0, .015, 0, 1, .03, 1, 0xFF5A1A); ball('b', .2, .03, .15, .55, .03, .5, 0xFF9A2E); ball('b', -.3, .035, -.25, .3, .03, .3, 0xFFD23D)
for k in range(9): a = k * .698; ball('b', math.sin(a) * 1.05, .04, math.cos(a) * 1.05, .16, .09, .14, 0x2A1A16)
model('icepool', 'thin ice'); ball('b', 0, 0, 0, 1.1, .03, 1.1, 0xE8F6FF); ball('b', 0, .015, 0, 1, .03, 1, 0x3A8AC8); ball('b', .15, .03, .1, .5, .03, .45, 0x6FC0EE)
for k in range(7): a = k * .9; box('b', math.sin(a) * .6, .045, math.cos(a) * .6, .16, .015, .12, 0xF4FBFF, (0, math.degrees(a) * 1.7, 0))
model('stand', 'shop stand'); ball('b', 0, .06, 0, .34, .06, .34, 0x4A3A6B); limb('b', (0, .05, 0), (0, .95, 0), .13, 0x6B4A2E, 'b', 1.0); box('b', 0, .98, 0, .3, .035, .3, 0x8A5A2E); box('b', 0, 1.02, 0, .26, .012, .26, 0xB5302E)
model('potion', 'potion'); ball('b', 0, 0, 0, .06, .065, .06, 0xFF4A6A); ball('b', 0, .015, 0, .064, .02, .064, 0xFF9AB0); limb('b', (0, .05, 0), (0, .11, 0), .022, 0xDCE6F5, 's', 1.2); ball('b', 0, .13, 0, .022, .02, .022, 0x8A5A2E)
model('bomb', 'bomb'); ball('b', 0, 0, 0, .08, .08, .08, 0x1E212B); ball('b', -.03, .035, .035, .02, .02, .02, 0x8A94A6); limb('b', (0, .07, 0), (0, .1, 0), .025, 0x5C6679, 'b'); limb('b', (0, .1, 0), (.03, .16, 0), .007, 0xC9A66B); ball('b', .035, .17, 0, .018, .018, .018, 0xFF9A2E)
model('knife', 'throwing knife'); box('b', 0, 0, .08, .014, .004, .085, 0xC6CDD8); cone('b', 0, 0, .19, .015, .04, .005, 0xF4F8FF, (90, 0, 0)); box('b', 0, 0, -.045, .01, .007, .045, 0xB5302E); ball('b', 0, 0, -.095, .014, .014, .014, 0xFFC83D)
model('heartgem', 'heart')
for s in (1, -1): ball('b', s * .055, .04, 0, .075, .075, .05, 0xFF4A5A)
cone('b', 0, -.06, 0, .115, .1, .05, 0xFF4A5A, (180, 0, 0)); ball('b', -.05, .07, .04, .02, .02, .015, 0xFFD0D8)
model('power', 'strength'); cone('b', 0, .04, 0, .07, .13, .07, 0xFF8A2E); cone('b', .03, .02, .02, .04, .09, .04, 0xFFE27A); ball('b', 0, -.06, 0, .08, .05, .08, 0xFF5A1A)
model('bell', 'bell'); cone('b', 0, .02, 0, .12, .16, .12, 0xFFC83D); ball('b', 0, -.09, 0, .125, .03, .125, 0xD99A1E); ball('b', 0, -.12, 0, .03, .04, .03, 0x5A4420); ball('b', 0, .1, 0, .05, .05, .05, 0xFFE27A)
model('merchant', 'Merchant')                                 # 1.7 high, looks at -z
cone('b', 0, .7, 0, .42, .7, .36, 0x4A3A6B); ball('b', 0, 1.15, 0, .27, .27, .2, 0x5A4A80); ball('b', 0, 1.5, -.03, .15, .16, .15, 0xE0B88A); ball('b', 0, 1.56, .03, .19, .19, .18, 0x4A3A6B); cone('b', 0, 1.78, .08, .13, .18, .13, 0x4A3A6B, (22, 0, 0))
ball('b', 0, 1.36, -.12, .1, .15, .06, 0xE8E0D0); box('b', 0, .85, -.24, .3, .05, .03, 0xFFC83D, (14, 0, 0))
for s in (1, -1): ball('b', s * .055, 1.53, -.165, .022, .025, .015, 0x1A1A22); limb('b', (s * .24, 1.25, 0), (s * .3, .95, -.25), .08, 0x5A4A80); ball('b', s * .3, .93, -.29, .055, .055, .055, 0xE0B88A)
ball('b', 0, 1.0, .33, .3, .38, .24, 0x8A5A2E); box('b', 0, 1.2, .35, .18, .04, .26, 0x6B4A2E); ball('b', .22, 1.32, .33, .07, .07, .07, 0x35C4D8); limb('b', (-.2, 1.2, .35), (-.26, 1.65, .4), .025, 0xC9A66B)
model('fern', 'fern')
for a in range(9): ang = a * .698; limb('b', (0, .02, 0), (math.sin(ang) * .3, .38, math.cos(ang) * .3), .025, 0x3F8F3A, 'b'); limb('b', (math.sin(ang) * .3, .38, math.cos(ang) * .3), (math.sin(ang) * .62, .2, math.cos(ang) * .62), .04, 0x5DB34D if a % 2 else 0x357A31, 'c', 1.0)
model('crystal', 'ice crystal')
for x, z, h, t in ((0, 0, 1.1, 0), (.25, .1, .7, -18), (-.24, .06, .8, 16), (.05, -.25, .55, 5)): cone('b', x, h * .9, z, .15, h, .15, 0xBFF0FF if h > .75 else 0x6FD8FF, (t * .4, 0, t))
model('lavarock', 'lava rock'); ball('b', 0, .2, 0, .5, .32, .45, 0x2A1E1C); ball('b', .3, .15, .2, .3, .24, .28, 0x3A2A26); box('b', 0, .42, .05, .28, .03, .04, 0xFF7A1A, (0, 30, 8)); box('b', -.1, .36, -.2, .22, .03, .035, 0xFFB52E, (-14, -40, -8)); box('b', .3, .33, .2, .16, .03, .03, 0xFF7A1A, (0, 70, 0))
model('vine', 'vine')                                          # hangs from 0, 0, 0
for k in range(8): x = math.sin(k * .9) * .1; limb('b', (math.sin((k - 1) * .9) * .1, -k * .4, 0), (x, -(k + 1) * .4, 0), .025, 0x357A31); box('b', x + (.1 if k % 2 else -.1), -(k + .6) * .4, .02, .1, .01, .05, 0x5DB34D, (0, 0, 25 if k % 2 else -25))
model('icicles', 'icicles')
for k in range(7): h = (.9, .5, 1.3, .7, 1.0, .4, .8)[k]; cone('b', (k - 3) * .2, -h * .5, math.sin(k * 2) * .1, .08, h * .5, .08, 0xBFF0FF if k % 2 else 0xE8F8FF, (180, 0, 0))
model('fireblast', 'fire')                                    # 1 wide, 2.4 high
cone('b', 0, 1.2, 0, .8, 1.2, .8, 0xFF5A1A); cone('b', .2, 1.0, .1, .5, 1.1, .5, 0xFF9A2E); cone('b', -.1, .8, -.1, .35, .9, .35, 0xFFE27A)
model('burst', 'burst'); ball('b', 0, 0, 0, .5, .5, .5, 0xFF9A2E); ball('b', 0, 0, 0, .38, .56, .38, 0xFFE27A)

# ---- the dragon of room 30: 2.3 high here, 2.6 times that in the game. It looks along +z ----
DRED, DDARK, DBEL, DHORN, DWING = 0xA8262A, 0x6E1620, 0xE8B45A, 0xF0E4C4, 0xC8483A
def sub(a, b): return tuple(p - q for p, q in zip(a, b))
def unit(v): l = math.sqrt(sum(p * p for p in v)) or 1; return tuple(p / l for p in v)
def dragon(i, name, big):
    model(i, name)
    pivot('h', 0, 1.45, .55); pivot('t', 0, .95, -.75); pivot('r', .35, 1.55, .05); pivot('l', -.35, 1.55, .05); pivot('1', .32, .8, -.15); pivot('2', -.32, .8, -.15)
    ball('b', 0, 1.1, -.1, .46, .48, .8, DRED); ball('b', 0, 1.25, .35, .42, .44, .45, DRED); ball('b', 0, .95, .12, .36, .36, .66, DBEL)
    for k in range(6): box('b', 0, .72 + k * .13, .5 + math.sin(k * .55) * .22, .24 - k * .012, .045, .06, 0xC98A3A, (-30 + k * 14, 0, 0))
    for k in range(7): cone('b', 0, 1.66 - abs(k - 2) * .035, .4 - k * .19, .05, .15, .09, DHORN if k % 2 else 0xD9C08A, (-22, 0, 0))
    nk = [(0, 1.45, .55), (0, 1.75, .8), (0, 2.0, 1.0), (0, 2.12, 1.25)]
    for k, (a, b_) in enumerate(zip(nk, nk[1:])): limb('h', a, b_, .23 - k * .03, DRED); limb('h', tuple(p + q for p, q in zip(a, (0, -.1, .06))), tuple(p + q for p, q in zip(b_, (0, -.09, .06))), .15 - k * .02, DBEL)
    for k in range(5): p = lerp(nk[0], nk[2], k / 4); cone('h', 0, p[1] + .23, p[2] - .12, .035, .11, .06, DHORN, (-40, 0, 0))
    ball('h', 0, 2.16, 1.38, .2, .17, .25, DRED); box('h', 0, 2.13, 1.68, .13, .075, .2, DRED, (6, 0, 0)); box('h', 0, 2.0, 1.62, .11, .035, .2, DDARK, (16, 0, 0)); box('h', 0, 2.06, 1.62, .1, .03, .18, 0xFF7A1A, (10, 0, 0))
    for s in (1, -1):
        ball('h', s * .13, 2.24, 1.5, .045, .045, .05, 0xFFE27A); ball('h', s * .15, 2.24, 1.53, .015, .035, .03, 0x14101E); ball('h', s * .06, 2.21, 1.86, .025, .025, .025, DDARK); cone('h', s * .14, 2.4, 1.2, .045, .24, .045, DHORN, (-55, 0, -s * 14)); cone('h', s * .2, 2.2, 1.22, .035, .14, .035, DHORN, (-70, 0, -s * 50))
        for k in range(4): cone('h', s * .1, 2.05, 1.82 - k * .08, .012, .035, .012, 0xFFFFFF, (180, 0, 0))
        w = 'r' if s > 0 else 'l'; sh, el = (s * .35, 1.55, .05), (s * 1.15, 2.1, -.1); tips = [(s * 2.7, 1.9, .1), (s * 2.55, 1.45, -.6), (s * 2.05, 1.2, -1.05), (s * 1.3, 1.1, -1.15)]
        limb(w, sh, el, .085, DDARK); ball(w, *el, .1, .1, .1, DDARK); cone(w, el[0], el[1] + .12, el[2] + .05, .03, .1, .03, DHORN)
        for t in tips: limb(w, el, t, .032, DDARK)
        pts = tips + [(s * .42, 1.3, -.6)]
        for a, b_ in zip(pts, pts[1:]):                           # the skin between the fingers of its wings
            for n_ in range(6):
                k = .2 + n_ * .145; p, q = lerp(el, a, k), lerp(el, b_, k); mid = lerp(p, q, .5)
                Z = unit(sub(q, p)); O = sub(mid, el); h = sum(u * v for u, v in zip(O, Z)); X = unit(tuple(u - h * v for u, v in zip(O, Z))); Y = (Z[1] * X[2] - Z[2] * X[1], Z[2] * X[0] - Z[0] * X[2], Z[0] * X[1] - Z[1] * X[0])
                turn = (math.degrees(math.asin(max(-1, min(1, -Z[1])))), math.degrees(math.atan2(Z[0], Z[2])), math.degrees(math.atan2(X[1], Y[1])))
                box(w, *mid, math.dist(mid, el) / k * .145 * .56, .01, math.dist(p, q) * .51, DWING if n_ < 4 else 0xB03A30, turn)
        g = '1' if s > 0 else '2'
        ball(g, s * .34, .72, -.15, .2, .3, .27, DRED); limb(g, (s * .36, .55, -.05), (s * .37, .25, -.3), .11, DRED); limb(g, (s * .37, .27, -.3), (s * .38, .06, .0), .08, DDARK); ball(g, s * .38, .06, .1, .13, .07, .2, DDARK)
        for k in (-1, 0, 1): cone(g, s * .38 + k * .08, .05, .3, .025, .07, .025, DHORN, (95, 0, 0))
        limb('b', (s * .3, 1.2, .6), (s * .4, .95, .85), .06, DRED); limb('b', (s * .4, .95, .85), (s * .34, .8, 1.02), .045, DDARK); cone('b', s * .33, .76, 1.08, .02, .06, .02, DHORN, (120, 0, 0))
    tl = [(0, .95, -.75), (0, .75, -1.15), (0, .5, -1.55), (0, .32, -2.0), (0, .3, -2.45)]
    for k, (a, b_) in enumerate(zip(tl, tl[1:])): limb('t', a, b_, .26 - k * .055, DRED); cone('t', 0, (a[1] + b_[1]) / 2 + .24 - k * .04, (a[2] + b_[2]) / 2, .04, .11, .07, DHORN, (-30, 0, 0))
    cone('t', 0, .3, -2.68, .13, .22, .05, DDARK, (-90, 0, 0))
    if not big: return
    PARENTS[i] = '7t8h5r6l'
    hit('b', (0, 1.1, -.5), (0, 1.2, .35), .45); hit('h', (0, 1.6, .7), (0, 2.1, 1.2), .2); hit('h', (0, 2.12, 1.3), (0, 2.12, 1.75), .16); hit('t', (0, .8, -1.0), (0, .4, -1.9), .2)
    for s in (1, -1):
        w, g = ('r', '5') if s > 0 else ('l', '6'); hit(w, (s * .4, 1.6, .05), (s * 1.15, 2.05, -.1), .1); hit(w, (s * 1.2, 1.7, -.3), (s * 2.2, 1.7, -.4), .2); hit('1' if s > 0 else '2', (s * .34, .8, -.15), (s * .38, .1, 0), .15)
        at = (s * 1.15, 2.1, -.1); pivot(g, *at); ball(g, at[0], at[1] + .06, at[2] + .04, .16, .16, .16, 0xFFE27A); ball(g, at[0], at[1] + .06, at[2] + .04, .11, .2, .11, 0xFFFFFF); spot(0 if s > 0 else 1, w, at, 3.4)
        for k in range(4): a = k * 1.571; cone(g, at[0] + math.sin(a) * .13, at[1] + .06, at[2] + .04 + math.cos(a) * .13, .04, .1, .04, 0xFF9A2E, (math.cos(a) * 80, 0, -math.sin(a) * 80))
    pivot('7', 0, .5, -1.55); disc('7', (0, .42, -1.75), (0, .5, -1.55), (0, .32, -2.0), .24, .09, 0xFFE27A); disc('7', (0, .42, -1.75), (0, .5, -1.55), (0, .32, -2.0), .19, .15, 0xFF9A2E); spot(2, 't', (0, .42, -1.75), 3.2)
    pivot('8', 0, 1.75, .8); disc('8', (0, 1.72, .77), (0, 1.45, .55), (0, 2.0, 1.0), .29, .08, 0xFFE27A); disc('8', (0, 1.72, .77), (0, 1.45, .55), (0, 2.0, 1.0), .24, .14, 0xFF9A2E); spot(3, 'h', (0, 1.72, .77), 3.2)
    ball('b', 0, 1.6, -.15, .17, .17, .17, 0xFF4A45); ball('b', 0, 1.62, -.15, .09, .24, .09, 0xFFE27A)
    for k in range(5): a = k * 1.257; cone('b', math.sin(a) * .2, 1.6, -.15 + math.cos(a) * .2, .045, .14, .045, DHORN, (math.cos(a) * 25, 0, -math.sin(a) * 25))
    spot(4, 'b', (0, 1.62, -.15), 3)
dragon('dragon', 'Dragon', False); dragon('wyvern', 'Ember Dragon', True)

# ---- the Stone Golem: 2.6 high here, 7 times that in the game. The same joints as the Monkey King ----
ROCK, ROCK2, ROCK3, RUNE, MOSS = 0x7D7F86, 0x5E6068, 0x94969E, 0x35F2FF, 0x4F7A3A
model('golem', 'Stone Golem'); PARENTS['golem'] = 'ulvr42315v6u7384'
pivot('h', 0, 2.05, .1); pivot('t', 0, 1.0, -.4)
box('b', 0, 1.65, 0, .62, .38, .42, ROCK, (6, 0, 0)); box('b', 0, 1.2, 0, .42, .26, .34, ROCK2, (-4, 8, 0)); box('b', 0, .95, 0, .46, .16, .36, ROCK, (0, -6, 0)); hit('b', (0, 1.0, 0), (0, 1.8, 0), .45)
for k, (x, y, z, r_) in enumerate(((-.42, 1.95, .05, .2), (.4, 1.98, -.05, .22), (.1, 1.98, -.3, .2), (-.3, 1.45, .3, .16), (.34, 1.4, .3, .15), (0, 1.3, -.36, .2))): box('b', x, y, z, r_, r_ * .8, r_, (ROCK3, ROCK2, ROCK)[k % 3], (k * 17, k * 40, k * 23))
for k in range(5): ball('b', (k - 2) * .24, 2.03 - abs(k - 2) * .03, -.08, .14, .05, .16, MOSS, (0, k * 30, 0))
for x, y, l, t in ((0, 1.68, .16, 0), (-.13, 1.58, .1, 50), (.13, 1.58, .1, -50), (0, 1.45, .09, 0)): box('b', x, y, .43, .02, l, .02, RUNE, (6, 0, t))
box('h', 0, 2.25, .12, .24, .2, .22, ROCK3, (0, 5, 0)); box('h', 0, 2.42, .16, .28, .07, .24, ROCK2, (10, 0, 0)); box('h', 0, 2.12, .3, .17, .06, .08, ROCK2); hit('h', (0, 2.1, .1), (0, 2.4, .1), .26)
for s in (1, -1): box('h', s * .1, 2.29, .35, .045, .025, .02, RUNE); box('h', s * .25, 2.3, .05, .05, .12, .1, ROCK, (0, 0, s * 12))
ball('h', 0, 2.5, .08, .13, .12, .13, 0xB45CFF); cone('h', 0, 2.62, .08, .07, .12, .07, 0xF0D9FF); spot(4, 'h', (0, 2.54, .08), 2.4)
def golem_side(s):
    up, fore, thigh, shin = ('r', 'v', '1', '3') if s > 0 else ('l', 'u', '2', '4'); sh, el, wr = (s * .72, 1.78, 0), (s * .86, 1.15, .06), (s * .88, .4, .2)
    pivot(up, *sh); pivot(fore, *el)
    box('b', s * .62, 1.86, 0, .2, .2, .26, ROCK2, (0, 0, s * 15)); box(up, s * .8, 1.62, 0, .2, .22, .22, ROCK3, (8, 12 * s, s * 8)); box(up, s * .84, 1.32, .03, .15, .2, .16, ROCK, (0, -10 * s, 0)); hit(up, sh, el, .18)
    box(fore, s * .87, .95, .1, .2, .24, .2, ROCK2, (10, 8 * s, 0)); box(fore, s * .88, .6, .16, .17, .16, .17, ROCK, (6, -12 * s, 0)); box(fore, s * .88, .28, .22, .24, .2, .25, ROCK3, (0, 14 * s, 6)); hit(fore, el, wr, .19); hit(fore, (s * .88, .28, .2), (s * .88, .3, .24), .24)
    for k in range(3): box(fore, s * (.76 + k * .12), .14, .4, .05, .1, .07, ROCK2, (20, 0, 0))
    g = '5' if s > 0 else '6'; at = (s * .88, .72, .14); pivot(g, *at)
    for k in range(8): a = k * .785; box(g, at[0] + math.sin(a) * .25, at[1], at[2] + math.cos(a) * .25, .1, .07, .04, RUNE if k % 2 else 0x8AF6FF, (0, math.degrees(a), 0))
    spot(0 if s > 0 else 1, fore, at, 2.4)
    hp, kn = (s * .28, .9, 0), (s * .32, .5, .06); pivot(thigh, *hp); pivot(shin, *kn)
    box(thigh, s * .3, .7, .02, .19, .22, .2, ROCK, (0, 9 * s, 0)); box(shin, s * .32, .32, .02, .17, .2, .18, ROCK2, (0, -7 * s, 0)); box(shin, s * .33, .08, .08, .23, .08, .3, ROCK3); hit(thigh, hp, kn, .18); hit(shin, kn, (s * .33, .08, .05), .17)
    g = '7' if s > 0 else '8'; at = (s * .32, .3, .02); pivot(g, *at)
    for k in range(6): a = k * 1.047; box(g, at[0] + math.sin(a) * .23, at[1], at[2] + math.cos(a) * .23, .11, .06, .035, RUNE if k % 2 else 0x8AF6FF, (0, math.degrees(a), 0))
    spot(2 if s > 0 else 3, shin, at, 2.3)
both(golem_side)

# ---- the Ghost Samurai: 2.5 high, 6 times that in the game. Armour with a pale light in it ----
ARMOR, ARMOR2, CORD, GHOST, STEEL2 = 0x2B3142, 0x1C2130, 0xB5302E, 0x9AE8FF, 0xDCE6F5
model('samurai', 'Ghost Samurai'); PARENTS['samurai'] = 'ulvr42315v6u7384'
pivot('h', 0, 2.0, 0); pivot('t', 0, 1.1, -.2)
ball('b', 0, 1.6, 0, .36, .4, .25, GHOST); box('b', 0, 1.66, .02, .36, .3, .24, ARMOR); box('b', 0, 1.3, .01, .3, .12, .22, ARMOR2); hit('b', (0, 1.2, 0), (0, 1.8, 0), .3)
for k in range(5): box('b', 0, 1.42 + k * .11, .262, .33, .012, .01, CORD)
for s in (1, -1): box('b', s * .13, 1.66, .27, .015, .28, .01, 0xFFC83D)
box('b', 0, 1.14, .02, .33, .055, .25, CORD); ball('b', 0, 1.14, .28, .06, .06, .03, 0xFFC83D)
for a in range(8):                                            # plates of his skirt
    ang = a * .785; box('b', math.sin(ang) * .3, .95, math.cos(ang) * .24, .12, .17, .02, ARMOR if a % 2 else ARMOR2, (math.cos(ang) * -14, math.degrees(ang), math.sin(ang) * 14)); box('b', math.sin(ang) * .335, .8, math.cos(ang) * .275, .12, .015, .022, CORD, (0, math.degrees(ang), 0))
for k in range(4): cone('t', (k - 1.5) * .12, .9, -.32 - .02 * (k % 2), .07, .42, .03, 0x7FD0F0, (168, 0, (k - 1.5) * 5))       # a cloak of mist
ball('h', 0, 2.2, .02, .17, .2, .17, 0xDFF7FF); ball('h', 0, 2.31, 0, .24, .15, .24, ARMOR); box('h', 0, 2.25, .19, .2, .02, .07, 0xFFC83D, (18, 0, 0)); box('h', 0, 2.09, .16, .12, .07, .03, CORD); hit('h', (0, 2.1, 0), (0, 2.35, 0), .2)
for s in (1, -1): ball('h', s * .07, 2.2, .175, .035, .018, .02, 0x35F2FF); box('h', s * .24, 2.2, -.03, .02, .11, .15, ARMOR2, (0, 0, s * 24)); limb('h', (s * .06, 2.4, .16), (s * .22, 2.72, .18), .028, 0xFFC83D, 'c', 1.0)
ball('h', 0, 2.44, .05, .07, .07, .07, 0xFF4A6A); spot(4, 'h', (0, 2.44, .05), 2.6)
def samurai_side(s):
    up, fore, thigh, shin = ('r', 'v', '1', '3') if s > 0 else ('l', 'u', '2', '4'); sh, el, wr = (s * .42, 1.85, 0), (s * .5, 1.42, .04), (s * .52, 1.02, .22)
    pivot(up, *sh); pivot(fore, *el); limb(up, sh, el, .1, GHOST); limb(fore, el, wr, .085, GHOST); ball(fore, wr[0], wr[1] - .03, wr[2] + .03, .08, .08, .08, 0xDFF7FF); hit(up, sh, el, .12); hit(fore, el, wr, .1)
    for k in range(3): box(up, s * (.5 + k * .02), 1.82 - k * .11, 0, .13, .06, .17, ARMOR if k % 2 else ARMOR2, (0, 0, s * 12)); box(up, s * (.52 + k * .02), 1.77 - k * .11, .172, .12, .01, .01, CORD)
    g = '5' if s > 0 else '6'; at = lerp(el, wr, .55); pivot(g, *at); disc(g, at, el, wr, .14, .14, 0x35F2FF); disc(g, at, el, wr, .16, .035, 0xFFFFFF); spot(0 if s > 0 else 1, fore, at, 2.4)
    hp, kn, an = (s * .16, 1.02, 0), (s * .2, .58, .05), (s * .2, .1, 0); pivot(thigh, *hp); pivot(shin, *kn); limb(thigh, hp, kn, .13, GHOST); limb(shin, kn, an, .095, GHOST); box(thigh, s * .19, .78, .1, .11, .15, .03, ARMOR); ball(shin, s * .2, .06, .06, .1, .06, .17, ARMOR2); hit(thigh, hp, kn, .13); hit(shin, kn, an, .1)
    g = '7' if s > 0 else '8'; at = lerp(kn, an, .5); pivot(g, *at); disc(g, at, kn, an, .15, .15, 0x35F2FF); disc(g, at, kn, an, .17, .035, 0xFFFFFF); spot(2 if s > 0 else 3, shin, at, 2.3)
    if s > 0:                                                 # his long sword, in the right hand
        box(fore, wr[0], wr[1] + .02, wr[2] - .02, .025, .025, .17, CORD, (-8, 0, 0)); box(fore, wr[0], wr[1] + .05, wr[2] + .17, .075, .075, .015, 0xFFC83D, (-8, 0, 0))
        for k in range(5): box(fore, wr[0], wr[1] + .09 + k * .045 + k * k * .008, wr[2] + .35 + k * .27, .012, .045, .145, STEEL2, (-10 - k * 3, 0, 0)); box(fore, wr[0], wr[1] + .05 + k * .045 + k * k * .008, wr[2] + .35 + k * .27, .016, .012, .145, 0x35F2FF, (-10 - k * 3, 0, 0))
both(samurai_side)

# ---- the Kraken: it comes up out of the ground. 2.4 high here, 7 times that in the game ----
KSKIN, KDARK, KPALE, SUCK = 0x8A3A6B, 0x5E2550, 0xE0A0B8, 0xF4D0DC
model('kraken', 'Kraken'); PARENTS['kraken'] = 'A1B2C3D4EuFvGfNg'
ball('b', 0, 1.55, -.1, .62, .85, .6, KSKIN, (-12, 0, 0)); ball('b', 0, .75, 0, .66, .5, .62, KDARK); ball('b', 0, 2.2, -.3, .36, .45, .34, KSKIN, (-22, 0, 0)); hit('b', (0, .6, 0), (0, 2.2, -.2), .55)
for k in range(16): a = k * 2.4; ball('b', math.sin(a) * .52, 1.2 + (k % 6) * .19, -.1 + math.cos(a) * .5, .06, .09, .06, KDARK if k % 2 else 0xB05A8A)
for s in (1, -1): ball('b', s * .4, 1.15, .42, .17, .2, .1, 0xFFE27A); ball('b', s * .42, 1.15, .505, .05, .16, .03, 0x14101E); box('b', s * .4, 1.36, .44, .2, .04, .1, KDARK, (20, 0, -s * 18)); cone('b', s * .5, 2.0, -.25, .12, .4, .05, KDARK, (0, 0, -s * 60))
cone('b', 0, .72, .62, .13, .24, .11, 0xE8D9A0, (120, 0, 0)); cone('b', 0, .6, .62, .1, .18, .09, 0xB59C5A, (60, 0, 0))
ball('b', 0, 1.72, .46, .15, .15, .1, 0xFF4A6A); ball('b', 0, 1.72, .5, .08, .08, .08, 0xFFD0D8); spot(4, 'b', (0, 1.72, .48), 2.8)
ARMS_K = (('1', 'A', 40, True), ('2', 'B', -40, True), ('3', 'C', 85, True), ('4', 'D', -85, True), ('u', 'E', 125, False), ('v', 'F', -125, False), ('f', 'G', 165, False), ('g', 'N', -165, False))
for n_, (g, low, deg, cut) in enumerate(ARMS_K):
    a = math.radians(deg); x, z = math.sin(a), math.cos(a); P_ = [(x * .5, .45, z * .5), (x * 1.0, .75, z * 1.0), (x * 1.5, 1.35, z * 1.5), (x * 1.75, 2.0, z * 1.75), (x * 1.6, 2.5, z * 1.6), (x * 1.3, 2.75, z * 1.3)]
    pivot(g, *P_[0]); pivot(low, *P_[2])
    for k, (p, q) in enumerate(zip(P_, P_[1:])):
        h_ = g if k < 2 else low; bone(h_, p, q, .2 - k * .033, KSKIN if k % 2 else 0x7A3060)
        for m_ in (.3, .7): c_ = lerp(p, q, m_); r_ = .2 - k * .033; ball(h_, c_[0] + x * r_ * (-.75 if k > 1 else .5), c_[1] + (-.2 if k < 2 else 0) * r_, c_[2] + z * r_ * (-.75 if k > 1 else .5), r_ * .45, r_ * .45, r_ * .45, SUCK)
    if cut:
        for k in (.3, .55, .8): disc(g, lerp(P_[1], P_[2], k), P_[1], P_[2], .21, .05, 0xFFC83D)
        spot(n_, g, lerp(P_[1], P_[2], .55), 2.9)

model('tentacle', 'tentacle')                                  # 1 wide, about 3 high
for k in range(6): x = math.sin(k * .8) * .22; ball('b', x, .3 + k * .5, math.cos(k * .8) * .1, .42 - k * .055, .36, .42 - k * .055, KSKIN if k % 2 else 0x7A3060); ball('b', x + (.4 - k * .055), .3 + k * .5, .1, .1 - k * .01, .1, .1 - k * .01, SUCK)
model('slash', 'ghost cut')                                    # 1 wide, 2.4 high
for k in range(5): a = (k - 2) * .5; box('b', math.sin(a) * .8, 1.2 + math.cos(a) * .9, 0, .3, .1 + .05 * (2 - abs(k - 2)), .03, 0x9AE8FF if k % 2 else 0xFFFFFF, (0, 0, -math.degrees(a)))
cone('b', 0, .9, 0, .5, .9, .06, 0x35F2FF)
model('stone', 'stone pillar'); box('b', 0, .9, 0, .55, 1.0, .5, ROCK, (0, 20, 4)); box('b', .4, .6, .2, .35, .7, .35, ROCK2, (6, 50, -10)); box('b', -.4, .5, -.2, .35, .6, .35, ROCK3, (-5, 10, 12)); box('b', .05, 1.1, .5, .04, .4, .02, RUNE, (0, 20, 20))

# ---- trophies, hats ----
for i, c, c2 in (('trophy', 0xFFC83D, 0xD99A1E), ('trophyhard', 0xB45CFF, 0x6A2FA0)):
    model(i, 'trophy'); box('b', 0, .06, 0, .2, .06, .2, 0x2B2430); box('b', 0, .15, 0, .14, .04, .14, 0x4A3A2A); limb('b', (0, .18, 0), (0, .42, 0), .035, c2); ball('b', 0, .4, 0, .06, .04, .06, c); cone('b', 0, .62, 0, .2, .22, .2, c, (180, 0, 0)); ball('b', 0, .82, 0, .2, .035, .2, c2)
    for s in (1, -1):
        for k in range(5): a = k * .7 - 1.4; ball('b', s * (.17 + math.cos(a) * .11), .68 + math.sin(a) * .11, 0, .025, .045, .025, c, (0, 0, s * math.degrees(a)))
model('h_crown', 'Crown')                                     # hats sit on 0, 0, 0 = the top of the head
for a in range(10): ang = a * .628; box('b', math.sin(ang) * .115, .03, math.cos(ang) * .115, .04, .035, .01, 0xFFC83D, (0, math.degrees(ang), 0)); cone('b', math.sin(ang) * .115, .09, math.cos(ang) * .115, .022, .045, .012, 0xFFC83D, (0, math.degrees(ang), 0)); ball('b', math.sin(ang) * .125, .03, math.cos(ang) * .125, .012, .012, .012, 0xE5383B if a % 2 else 0x35C4D8)
model('h_top', 'Top hat'); ball('b', 0, 0, 0, .19, .012, .19, 0x1C1E26); box('b', 0, .1, 0, .085, .1, .085, 0x1C1E26); box('b', 0, .1, 0, .085, .1, .085, 0x1C1E26, (0, 45, 0)); box('b', 0, .03, 0, .09, .018, .09, 0xB5302E); box('b', 0, .03, 0, .09, .018, .09, 0xB5302E, (0, 45, 0))
model('h_wizard', 'Wizard hat'); ball('b', 0, 0, 0, .2, .014, .2, 0x3A2F7A); cone('b', 0, .17, -.01, .12, .19, .12, 0x4A3FA0, (-8, 0, 0)); cone('b', 0, .36, -.07, .045, .08, .045, 0x4A3FA0, (-50, 0, 0))
for k in range(6): a = k * 2.4; ball('b', math.sin(a) * (.1 - k * .012), .06 + k * .035, math.cos(a) * (.1 - k * .012), .014, .014, .014, 0xFFE27A)
model('h_viking', 'Viking helmet'); ball('b', 0, 0, 0, .125, .1, .14, 0x8A94A6); box('b', 0, .04, 0, .012, .07, .145, 0xFFC83D)
for s in (1, -1): limb('b', (s * .11, .03, 0), (s * .2, .08, 0), .035, 0xF4EBD0); limb('b', (s * .2, .07, 0), (s * .23, .22, 0), .026, 0xF4EBD0, 'c', 1.1)
model('h_horns', 'Demon horns')
for s in (1, -1): limb('b', (s * .06, -.02, .04), (s * .1, .07, .06), .025, 0x8E2430); limb('b', (s * .1, .06, .06), (s * .09, .16, .02), .018, 0xD8322F, 'c', 1.1)
model('h_halo', 'Halo')
for a in range(14): ang = a * .4488; ball('b', math.sin(ang) * .12, .13, math.cos(ang) * .12, .032, .012, .016, 0xFFF3B8, (0, math.degrees(ang), 0))
model('h_party', 'Party hat'); cone('b', 0, .1, 0, .08, .13, .08, 0x35C4D8); ball('b', 0, .24, 0, .028, .028, .028, 0xFFD23D)
for k in range(7): a = k * 2.4; ball('b', math.sin(a) * (.07 - k * .008), .0 + k * .028, math.cos(a) * (.07 - k * .008), .013, .013, .013, (0xE5383B, 0xFFD23D, 0xFF5AD0)[k % 3])
model('h_cowboy', 'Cowboy hat'); ball('b', 0, 0, 0, .21, .014, .17, 0x8A5A2E, (0, 0, 0)); ball('b', 0, .06, 0, .1, .09, .12, 0x9A6A3A); box('b', 0, .035, 0, .1, .012, .115, 0x3A2616)
for s in (1, -1): ball('b', s * .18, .025, 0, .045, .03, .15, 0x8A5A2E, (0, 0, s * 25))
model('h_banana', 'Banana crown')
for a in range(8): ang = a * .785; ball('b', math.sin(ang) * .1, .06, math.cos(ang) * .1, .025, .08, .025, 0xFFD23D, (math.cos(ang) * 22, 0, -math.sin(ang) * 22)); ball('b', math.sin(ang) * .125, .13, math.cos(ang) * .125, .01, .014, .01, 0x5A4420)
model('h_dragon', 'Dragon crest'); 
for k in range(5): cone('b', 0, .08 - abs(k - 1) * .015, .08 - k * .05, .018, .08 - k * .006, .035, 0xD8322F if k % 2 else 0xFF9A2E, (-20, 0, 0))
for s in (1, -1): cone('b', s * .09, .05, -.03, .02, .12, .02, 0xF0E4C4, (-50, 0, -s * 20))

# ---- 1.33: zombies, and things for the new games ----
def zombie(i, name):
    SK, SK2, SHIRT, PANTS = 0x7FA06A, 0x5E7D4E, 0x4A5568, 0x3B3230
    model(i, name); pivot('h', 0, 1.42, .04); pivot('r', .27, 1.34, 0); pivot('l', -.27, 1.34, 0); pivot('1', .12, .78, 0); pivot('2', -.12, .78, 0)
    box('b', 0, 1.08, .02, .22, .3, .13, SHIRT, (8, 0, 0)); box('b', .1, .86, .1, .07, .1, .03, SK2, (8, 0, 10)); box('b', -.12, 1.2, .16, .08, .04, .02, 0x8E2F3A, (8, 0, 24)); box('b', 0, .78, 0, .2, .07, .12, PANTS)
    ball('h', 0, 1.6, .08, .15, .18, .16, SK); box('h', 0, 1.47, .2, .08, .03, .04, 0x2A1A18); box('h', .03, 1.48, .235, .012, .025, .01, 0xE8E2C8); ball('h', 0, 1.72, .04, .14, .08, .14, 0x2F2A24)
    ball('h', .06, 1.62, .21, .035, .035, .03, 0xFFE45A); ball('h', -.06, 1.62, .21, .028, .028, .03, 0xFF6A4A); ball('h', .09, 1.7, .16, .05, .04, .04, 0x8E2F3A)
    for s in (1, -1):
        g, k = ('r', '1') if s > 0 else ('l', '2')
        limb(g, (s * .27, 1.34, 0), (s * .28, 1.28, .3), .06, SHIRT); limb(g, (s * .28, 1.28, .3), (s * .25, 1.32, .6), .045, SK); ball(g, s * .25, 1.33, .66, .05, .035, .07, SK2)
        limb(k, (s * .12, .78, 0), (s * .13, .42, .03), .08, PANTS); limb(k, (s * .13, .42, .03), (s * .13, .1, -.02), .055, PANTS if s > 0 else SK); box(k, s * .13, .05, .05, .065, .05, .13, 0x2A2420)
zombie('zombie', 'zombie')
model('heartstone', 'crystal of the castle'); cone('b', 0, 1.5, 0, .55, 1.1, .55, 0x35E0FF); cone('b', 0, .45, 0, .55, .5, .55, 0x1FA8D8, (180, 0, 0)); cone('b', .5, .8, .1, .22, .6, .22, 0x8FF4FF, (0, 0, -24)); cone('b', -.45, .7, -.15, .2, .5, .2, 0x8FF4FF, (0, 0, 28)); ball('b', 0, 1.1, .3, .12, .3, .1, 0xF4FBFF)
model('target', 'target')
for r, c, z in ((.62, 0xF4F6FA, 0), (.48, 0xD63C3A, .015), (.34, 0xF4F6FA, .03), (.2, 0xD63C3A, .045), (.08, 0xFFC83D, .06)): part('s', 'b', (0, 0, -z), (r, r, .03), (0, 0, 0), c)
model('pin', 'bowling pin'); ball('b', 0, .14, 0, .06, .15, .06, 0xF4F6FA); ball('b', 0, .33, 0, .036, .06, .036, 0xF4F6FA); ball('b', 0, .27, 0, .031, .05, .031, 0xF4F6FA); ball('b', 0, .265, 0, .034, .012, .034, 0xD63C3A); ball('b', 0, .29, 0, .034, .01, .034, 0xD63C3A)
model('soccer', 'football'); ball('b', 0, 0, 0, .35, .35, .35, 0xF4F6FA)
for x, y, z in ((0, 1, 0), (0, -1, 0), (.9, .44, 0), (-.9, .44, 0), (.28, .44, .85), (.28, .44, -.85), (-.72, -.44, .53), (-.72, -.44, -.53), (.72, -.44, .53), (.72, -.44, -.53), (-.28, -.44, .85), (0, .2, -.98)): ball('b', x * .3, y * .3, z * .3, .1, .1, .1, 0x20242E)
model('volley', 'volleyball'); ball('b', 0, 0, 0, .24, .24, .24, 0xFFE27A); part('s', 'b', (0, 0, 0), (.243, .05, .243), (0, 0, 0), 0x4C8DFF); part('s', 'b', (0, 0, 0), (.05, .243, .243), (0, 0, 0), 0xF4F6FA); part('s', 'b', (0, 0, 0), (.243, .243, .05), (0, 0, 0), 0x4C8DFF)
model('bowl', 'bowling ball'); ball('b', 0, 0, 0, .16, .16, .16, 0x5A2FB0); [ball('b', x, .13, z, .025, .04, .025, 0x1A1026) for x, z in ((0, .05), (.045, -.02), (-.045, -.02))]
model('propcrate', 'crate'); box('b', 0, .5, 0, .48, .48, .48, 0xA87842)
for s in (1, -1): [box('b', *p) for p in ((s * .45, .5, .49, .06, .5, .02, 0x8A5A2E), (s * .45, .5, -.49, .06, .5, .02, 0x8A5A2E), (0, .5 + s * .45, .49, .5, .06, .02, 0x8A5A2E), (0, .5 + s * .45, -.49, .5, .06, .02, 0x8A5A2E), (s * .49, .5, 0, .02, .5, .07, 0x8A5A2E))]
model('propbarrel', 'barrel'); ball('b', 0, .55, 0, .4, .68, .4, 0x8A5A2E); box('b', 0, 1.06, 0, .26, .03, .26, 0x6B4A2E); [part('s', 'b', (0, y, 0), (.42, .05, .42), (0, 0, 0), 0x3A4254) for y in (.3, .55, .8)]
model('propbush', 'bush'); ball('b', 0, .4, 0, .5, .45, .5, 0x4E8B3A); ball('b', .3, .3, .2, .35, .32, .35, 0x6FB04E); ball('b', -.3, .32, -.15, .36, .34, .36, 0x3E7A30); ball('b', -.05, .72, .1, .3, .24, .3, 0x6FB04E)
model('propstone', 'stone'); box('b', 0, .38, 0, .5, .4, .42, 0x7D7F86, (8, 20, 5)); box('b', .2, .3, .15, .4, .32, .4, 0x6A6C74, (-6, 50, -8)); box('b', -.2, .62, -.05, .3, .2, .3, 0x90929A, (10, 10, 12))
model('zonewall', 'edge of the circle'); box('b', 0, 20, 0, .5, 20, .06, 0xFF4C6A)
# ---- the Wall Ripper: 3 high here, 26 times that in the game, so it is nearly as tall as the wall of Shiganshina. The same joints as the Monkey King ----
# A hunched giant of black rock with a fire burning between its ribs, a horned skull, and claws as long as houses.
# It wears four pieces of the wall as armour: on both shoulders, on its chest (with the gate still in it) and on its back. Under each one is a wound.
ROCK, ROCK2, ROCK3, EMBER, HOT, SLAB, SLAB2, SLAB3, WOUND, CLAW, CLAW2, IRON, RAG = 0x2E313C, 0x1F2129, 0x424756, 0xFF6A1E, 0xFFD36A, 0xB9B4A6, 0x9C978A, 0x7E786B, 0xFF3B30, 0xEDE6D2, 0xC9BFA4, 0x4A4E5C, 0x8E1F24
model('ripper', 'Wall Ripper'); PARENTS['ripper'] = 'ulvr42315r6l7b8b'
pivot('h', 0, 2.42, .08); pivot('t', 0, 1.0, -.3)
# hips, a thin waist, and a chest like a barrel
ball('b', 0, 1.06, 0, .36, .2, .27, ROCK2); ball('b', 0, 1.3, .02, .25, .2, .2, ROCK); ball('b', 0, 1.84, -.02, .58, .44, .37, ROCK); ball('b', 0, 2.14, -.2, .5, .32, .32, ROCK3); ball('b', 0, 2.3, -.02, .27, .18, .24, ROCK2)
hit('b', (0, 1.02, 0), (0, 1.36, .02), .27); hit('b', (-.24, 1.84, -.02), (.24, 1.84, -.02), .4); hit('b', (-.2, 2.14, -.2), (.2, 2.14, -.2), .3); hit('b', (0, 2.2, -.02), (0, 2.36, -.02), .2)       # hips and belly, chest, hump, neck: what hooks hold on to
for s in (1, -1):
    ball('b', s * .25, 2.0, .2, .27, .2, .17, ROCK3); ball('b', s * .2, 1.14, .12, .15, .1, .12, ROCK3)                               # chest and hip bones
    for k in range(4):                                                                                                                 # ribs, and the fire shows between them
        y = 1.36 + k * .085; limb('b', (s * .03, y, .245 - k * .004), (s * (.2 + k * .035), y + .05, .2), .026, CLAW2); limb('b', (s * (.2 + k * .035), y + .05, .2), (s * (.3 + k * .04), y + .09, .06), .026, CLAW2)
    for k in range(3): box('b', s * (.18 + k * .1), 1.1 - k * .03, .22 - k * .05, .06, .15, .015, SLAB3, (-8, s * k * 25, s * 6))      # plates of stone hang from its hips
    for k in range(3): box('b', s * (.12 + k * .13), 2.14 - k * .1, .335 - k * .03, .01, .1, .01, EMBER, (0, 0, s * (30 + k * 12)))    # cracks that glow
ball('b', 0, 1.5, .13, .2, .21, .13, EMBER); ball('b', 0, 1.5, .19, .12, .15, .08, HOT); box('b', 0, 1.5, .25, .022, .2, .02, CLAW2)       # the fire, and its breastbone
box('b', 0, 1.0, .25, .1, .2, .015, RAG, (-6, 0, 0)); box('b', 0, .82, .26, .08, .05, .012, RAG, (-10, 0, 8))                           # a torn flag as a loincloth
for k in range(7):                                                                                                                     # a row of spikes down its back
    y = 2.36 - k * .2; z = -.5 + abs(k - 2) * .05; cone('b', 0, y, z - .08, .07 - k * .004, .3 - k * .025, .07 - k * .004, CLAW if k % 2 == 0 else CLAW2, (-62 - k * 5, 0, 0))
    if k < 5: [cone('b', s * .2, y - .05, z + .04, .04, .15, .04, ROCK3, (-55, 0, -s * 30)) for s in (1, -1)]
# the head: a skull with a crown of horns
ball('h', 0, 2.63, .1, .2, .2, .23, ROCK); box('h', 0, 2.69, .27, .2, .035, .07, ROCK2, (18, 0, 0)); ball('h', 0, 2.55, .27, .13, .09, .13, ROCK3); box('h', 0, 2.43, .25, .13, .04, .14, ROCK2, (16, 0, 0)); ball('h', 0, 2.5, .1, .16, .12, .16, ROCK2)
hit('h', (0, 2.5, .12), (0, 2.82, .12), .27); hit('h', (0, 2.44, .34), (0, 2.6, .44), .15); hit('h', (.2, 2.9, .06), (.5, 3.34, .16), .07); hit('h', (-.2, 2.9, .06), (-.5, 3.34, .16), .07)       # skull, jaws, both big horns
ball('h', 0, 2.5, .28, .07, .04, .07, EMBER)                                                                                             # fire in its throat
for k in range(5): cone('h', (k - 2) * .05, 2.5, .385 - abs(k - 2) * .025, .016, .045, .016, CLAW, (180, 0, 0)); cone('h', (k - 2) * .052, 2.46, .375 - abs(k - 2) * .025, .016, .04, .016, CLAW, (8, 0, 0))
for s in (1, -1):
    ball('h', s * .085, 2.635, .295, .045, .028, .03, HOT); ball('h', s * .085, 2.635, .285, .06, .04, .03, EMBER); box('h', s * .09, 2.675, .31, .07, .014, .03, ROCK2, (0, 0, -s * 16))
    limb('h', (s * .15, 2.74, .06), (s * .33, 2.9, -.02), .06, CLAW2); limb('h', (s * .33, 2.9, -.02), (s * .38, 3.12, .1), .045, CLAW, 'c', 1.2)       # the big horns, bent forward
    limb('h', (s * .07, 2.8, .0), (s * .12, 3.0, -.12), .035, CLAW, 'c', 1.2); limb('h', (s * .2, 2.56, .08), (s * .34, 2.5, .2), .03, CLAW2, 'c', 1.2)     # small horns and tusks
    for k in range(3): cone('h', s * (.06 + k * .07), 2.6 - k * .06, -.14, .04, .16, .04, ROCK3, (-75 - k * 12, 0, -s * 18))                             # a mane of stone
    box('h', s * .13, 2.57, .3, .008, .05, .008, EMBER, (0, 0, s * 20))
cone('h', 0, 2.84, .04, .04, .13, .04, CLAW2, (-12, 0, 0))
spot(4, 'h', (0, 2.66, .1), 6)
def bigger_head(k):                                               # the head is too small for such a body: make it bigger, from the neck
    first = max(i for i, l in enumerate(OUT) if l.startswith('pet ripper|'))
    for i in range(first, len(OUT)):
        w = OUT[i].split()
        if w[0] in 'sbc' and w[1] == 'h':
            v = [float(x) for x in w[2:8]]; c = (0, 2.42, .08)
            OUT[i] = ' '.join(w[:2] + ['%g' % round(c[j] + (v[j] - c[j]) * k, 3) for j in range(3)] + ['%g' % round(x * k, 3) for x in v[3:]] + w[8:])
bigger_head(1.32)
def ripper_side(s):
    up, fore, thigh, shin = ('r', 'v', '1', '3') if s > 0 else ('l', 'u', '2', '4'); sh, el, wr = (s * .78, 2.12, 0), (s * .98, 1.4, .08), (s * 1.0, .64, .3)
    pivot(up, *sh); pivot(fore, *el)
    ball(up, sh[0], sh[1], sh[2], .25, .24, .25, ROCK3); limb(up, sh, el, .17, ROCK); ball(up, s * .9, 1.72, .08, .17, .24, .19, ROCK3); hit(up, sh, el, .19); hit(up, (sh[0], sh[1] + .04, sh[2]), (sh[0] + s * .02, sh[1] + .06, sh[2]), .25)
    cone(up, s * 1.02, 1.36, -.1, .06, .2, .06, CLAW2, (-120, 0, 0))                                                                    # a spike on the elbow
    limb(fore, el, wr, .14, ROCK2); ball(fore, s * .99, 1.08, .17, .17, .26, .18, ROCK); hit(fore, el, wr, .17); hit(fore, (wr[0], wr[1] - .08, wr[2] + .04), (wr[0], .12, .5), .2)       # and the hand with its claws
    for k in range(3): disc(fore, lerp(el, wr, .5 + k * .18), el, wr, .17 - k * .012, .03, SLAB3 if k != 1 else IRON)                  # bands of stone round its arm
    for k in range(2): box(fore, s * 1.12, 1.2 - k * .2, .2 + k * .06, .008, .09, .008, EMBER, (20, 0, 0))
    ball(fore, wr[0], wr[1] - .07, wr[2] + .04, .19, .16, .2, ROCK3)
    for k in range(4):                                                                                                                 # claws as long as houses
        x = s * (.84 + k * .105); limb(fore, (x, .5, .42), (x, .3, .56), .04, CLAW2); limb(fore, (x, .3, .56), (x * .98, .0 + abs(k - 1.5) * .05, .5), .036, CLAW, 'c', 1.25)
    limb(fore, (s * .82, .56, .3), (s * .7, .36, .46), .036, CLAW, 'c', 1.2)
    ball(up, s * .9, 1.96, 0, .13, .2, .2, WOUND); ball(up, s * .92, 1.96, 0, .1, .15, .15, 0xFFB0A0)                                    # the wound under the slab
    g = '5' if s > 0 else '6'; at = (s * .96, 1.98, 0); pivot(g, *at)
    box(g, s * 1.0, 2.06, 0, .15, .27, .31, SLAB, (0, 0, s * 20)); box(g, s * 1.1, 1.74, .06, .1, .13, .22, SLAB2, (0, 14, s * 4)); box(g, s * .9, 2.3, -.2, .15, .08, .12, SLAB3, (20, 0, s * 30)); box(g, s * .86, 2.3, .16, .14, .07, .13, SLAB2, (-14, 0, s * 34))
    hit(g, (s * 1.02, 1.8, -.16), (s * 1.02, 2.28, -.16), .2); hit(g, (s * 1.02, 1.8, .16), (s * 1.02, 2.28, .16), .2)       # the slab itself: a hook holds on to it
    for k in range(3): box(g, s * 1.1, 2.36, -.22 + k * .22, .07, .06, .07, SLAB2 if k != 1 else SLAB, (0, 0, s * 20))                   # the battlements are still on it
    for k in range(3): box(g, s * (1.19 - k * .055), 1.92 + k * .15, 0, .012, .012, .3, SLAB3, (0, 0, s * 20))                                                    # the joints of the stones
    cone(g, s * 1.2, 2.5, .0, .05, .16, .05, IRON, (0, 0, -s * 24)); box(g, s * 1.2, 1.8, .3, .012, .2, .08, RAG, (0, 0, s * 4))      # a spike of iron and a flag
    spot(0 if s > 0 else 1, up, at, 9)
    hp, kn, an = (s * .32, 1.0, 0), (s * .36, .52, .06), (s * .36, .08, 0); pivot(thigh, *hp); pivot(shin, *kn)
    limb(thigh, hp, kn, .18, ROCK); ball(thigh, s * .35, .8, .08, .17, .22, .17, ROCK3); hit(thigh, hp, kn, .2)
    cone(shin, s * .36, .56, .2, .07, .14, .07, CLAW2, (60, 0, 0))                                                                      # a spike on the knee
    limb(shin, kn, an, .13, ROCK2); ball(shin, s * .36, .36, -.06, .14, .18, .14, ROCK); hit(shin, kn, an, .16); hit(shin, (s * .37, .07, -.06), (s * .37, .06, .34), .13)       # and the foot
    for k in range(2): disc(shin, (s * .36, .2 - k * .08, .02), kn, an, .15, .03, SLAB3 if k else IRON)
    ball(shin, s * .37, .07, .1, .19, .08, .26, ROCK3)
    for k in range(3): cone(shin, s * (.25 + k * .12), .05, .4, .04, .13, .04, CLAW, (100, 0, 0))                                       # toes
    box(thigh, s * .47, .78, .12, .008, .12, .008, EMBER, (0, 0, s * 10))
both(ripper_side)
for g, z in (('7', 1), ('8', -1)):                                                # chest and back
    at = (0, 1.86, z * .4); pivot(g, *at)
    ball('b', 0, 1.88, z * .33, .26, .22, .06, WOUND); ball('b', 0, 1.88, z * .35, .18, .15, .05, 0xFFB0A0)
    box(g, 0, 1.92, z * .43, .2, .3, .07, SLAB, (z * 4, 0, 0)); box(g, -.3, 1.98, z * .4, .14, .22, .06, SLAB2, (z * 4, -z * 16, 7)); box(g, .3, 1.94, z * .4, .13, .25, .06, SLAB2, (z * 4, z * 16, -9)); box(g, -.2, 1.66, z * .42, .1, .07, .05, SLAB3, (0, 0, -20)); box(g, .36, 1.66, z * .38, .07, .06, .05, SLAB3, (0, 0, 30))
    hit(g, (-.3, 1.92, z * .43), (.3, 1.92, z * .43), .26)
    for k in range(4): box(g, 0, 1.7 + k * .15, z * .503, .2, .01, .01, SLAB3)
    for k in range(3): box(g, (k - 1) * .14, 2.26, z * .44, .05, .05, .06, SLAB2 if k % 2 else SLAB)                                    # battlements
    if z > 0: box(g, 0, 1.84, .505, .1, .18, .012, ROCK2); ball(g, 0, 2.02, .505, .1, .08, .012, ROCK2); [box(g, (k - 1) * .06, 1.86, .517, .007, .18, .007, IRON) for k in range(3)]       # the gate is still in it
    else: [cone(g, (k - 1) * .3, 2.0 - abs(k - 1) * .12, -.52, .05, .2, .05, IRON, (-80, 0, 0)) for k in range(3)]
    spot(2 if z > 0 else 3, 'b', at, 10)
model('wallslab', 'a slab of the wall')                         # about 1 wide: what flies off when a slab is torn away
box('b', 0, 0, 0, .5, .12, .4, SLAB, (0, 10, 0)); box('b', .3, .02, .2, .2, .1, .18, SLAB2, (0, 35, 8)); box('b', -.32, -.02, -.22, .16, .09, .2, SLAB2, (6, -20, 0))

# ---- the Giant Lumberjack: 2.5 high here, 10 times that in the game. He lives in the giant house of the better Titan Forest ----
# Groups: the usual body, 5 and 6 = the glowing notches in his boots, x = his axe, s = his chainsaw, A B C = the cans of fuel on both hips and on his back.
SKIN, SKIN2, PLAID, PLAID2, PLAID3, JEANS, JEANS2, BOOT, BOOT2, BEARD, BEARD2, WOOL, WOOL2, STRAP, STEEL, STEEL2, HAFT, CAN, CAN2, BRASS, NOTCH, MOSS = 0xD79A72, 0xB97752, 0x9E2B25, 0x5C1816, 0xD9483A, 0x35506E, 0x263B54, 0x5A3A20, 0x3A2413, 0xA8481C, 0x7C3112, 0x3F6B3A, 0x2B4C29, 0x4A2F18, 0xB9C1CB, 0x7C8794, 0x9A6A38, 0xE0661C, 0x9C4210, 0xE3B34A, 0xFFB52E, 0x4F7A34
model('jack', 'Giant Lumberjack'); PARENTS['jack'] = 'ulvr42315364xvsuAbBbCb'
pivot('h', 0, 2.02, .06); pivot('t', 0, 1, -.2)
# hips and belly, a chest like a barrel, in a checked shirt
ball('b', 0, 1.0, 0, .34, .2, .27, JEANS); ball('b', 0, 1.26, .06, .39, .27, .35, PLAID); ball('b', 0, 1.62, 0, .49, .34, .34, PLAID); ball('b', 0, 1.84, -.06, .44, .22, .27, PLAID); ball('b', 0, 1.98, .02, .2, .14, .18, SKIN2)
hit('b', (0, 1.0, 0), (0, 1.3, .04), .33); hit('b', (-.2, 1.62, 0), (.2, 1.62, 0), .36); hit('b', (-.22, 1.84, -.06), (.22, 1.84, -.06), .24)
for k in range(5): y = 1.12 + k * .17; r = (.37, .4, .455, .485, .46)[k]; z = (.05, .06, .03, 0, -.03)[k]; ball('b', 0, y, z, r * 1.0, .022, (.335, .35, .345, .343, .31)[k], PLAID2)           # dark bands around him
for s in (1, -1):
    for x in (.12, .29): limb('b', (s * x, 1.08, .385 - x * .28), (s * x * 1.05, 1.5, .335 - x * .22), .014, PLAID3, 'b', 1); limb('b', (s * x, 1.08, -.265 + x * .2), (s * x * 1.05, 1.86, -.33 + x * .22), .014, PLAID3, 'b', 1)
    limb('b', (s * .17, 1.06, .38), (s * .22, 1.55, .345), .032, STRAP, 'b', 1); limb('b', (s * .22, 1.55, .345), (s * .24, 1.96, .06), .032, STRAP, 'b', 1); limb('b', (s * .24, 1.96, .02), (s * .12, 1.1, -.3), .032, STRAP, 'b', 1); ball('b', s * .19, 1.16, .4, .045, .045, .02, BRASS)      # leather braces
    ball('b', s * .2, 1.7, .22, .21, .15, .12, PLAID)
box('b', 0, 1.02, .02, .35, .055, .29, STRAP); box('b', 0, 1.02, .31, .08, .065, .02, BRASS); box('b', 0, 1.02, .325, .045, .035, .012, STRAP)
for k, (x, z) in enumerate(((-.3, .16), (-.35, -.02), (.33, .1))): box('b', x, .92, z, .05, .1, .06, STRAP, (0, 0, 6 if x > 0 else -6)); cone('b', x, 1.03, z, .018, .06, .018, STEEL)      # tools on his belt
# the head: a big nose, small angry eyes, and a beard as thick as a bush with twigs and moss in it
ball('h', 0, 2.2, .08, .19, .21, .2, SKIN); ball('h', 0, 2.16, .275, .05, .05, .06, SKIN2); ball('h', 0, 2.19, .25, .03, .06, .05, SKIN2); hit('h', (0, 2.1, .1), (0, 2.34, .08), .2)
for s in (1, -1):
    ball('h', s * .075, 2.245, .245, .038, .028, .025, 0xF6F1E4); ball('h', s * .073, 2.243, .264, .016, .018, .012, 0x1A1410); box('h', s * .08, 2.295, .255, .062, .02, .034, BEARD2, (12, 0, -s * 20)); ball('h', s * .19, 2.2, .06, .035, .06, .045, SKIN2)
    ball('h', s * .11, 2.165, .225, .05, .035, .035, SKIN2); limb('h', (s * .02, 2.115, .285), (s * .16, 2.07, .22), .038, BEARD); limb('h', (s * .15, 2.075, .23), (s * .23, 2.12, .16), .024, BEARD2, 'c', 1.3)       # a moustache that turns up
    for k in range(4): limb('h', (s * (.17 - k * .012), 2.2 - k * .05, .1 + k * .03), (s * (.24 - k * .03), 1.98 - k * .06, .16 + k * .03), .055, BEARD if k % 2 else BEARD2, 'c', 1.3)
box('h', 0, 2.075, .27, .06, .016, .02, 0x3A1512)
for k in range(7): a = (k - 3) * .3; limb('h', (math.sin(a) * .15, 2.06, .1 + math.cos(a) * .15), (math.sin(a) * .2, 1.72 + abs(k - 3) * .045, .17 + math.cos(a) * .16), .072, BEARD if k % 2 else BEARD2, 'c', 1.3)
ball('h', 0, 1.99, .19, .17, .13, .12, BEARD); limb('h', (.05, 1.9, .3), (.17, 1.8, .4), .011, HAFT); limb('h', (-.08, 1.86, .3), (-.2, 1.88, .39), .01, HAFT); ball('h', -.06, 1.84, .33, .04, .025, .02, MOSS); ball('h', .1, 1.95, .3, .035, .022, .02, MOSS)
ball('h', 0, 2.33, .05, .205, .15, .21, WOOL); ball('h', 0, 2.29, .055, .218, .05, .225, WOOL2); ball('h', 0, 2.5, .02, .06, .055, .06, PLAID3)                                          # a woollen cap
for k in range(8): a = k * math.pi / 4; box('h', math.sin(a) * .213, 2.29, .055 + math.cos(a) * .22, .012, .045, .01, WOOL, (0, math.degrees(a), 0))
spot(4, 'b', (0, 2.02, -.16), 4)                                                                                                        # his nape
ball('b', 0, 2.03, -.13, .1, .07, .06, SKIN); ball('b', 0, 2.03, -.17, .06, .045, .03, 0xFF6A50)
def jack_side(s):
    up, fore, thigh, shin = ('r', 'v', '1', '3') if s > 0 else ('l', 'u', '2', '4'); sh, el, wr = (s * .5, 1.82, -.02), (s * .62, 1.36, 0), (s * .64, .94, .06)
    pivot(up, *sh); pivot(fore, *el)
    ball(up, sh[0], sh[1], sh[2], .19, .18, .19, PLAID); limb(up, sh, el, .15, PLAID); hit(up, sh, el, .16)
    for k in range(3): disc(up, lerp(sh, el, .25 + k * .27), sh, el, .163 - k * .004, .02, PLAID2)
    ball(fore, *el, .125, .125, .125, PLAID); disc(fore, lerp(el, wr, .16), el, wr, .145, .05, PLAID2); disc(fore, lerp(el, wr, .16), el, wr, .15, .02, PLAID3)         # rolled up sleeves
    limb(fore, el, wr, .105, SKIN); ball(fore, s * .635, 1.17, .02, .12, .15, .12, SKIN); hit(fore, el, wr, .13)
    for k in range(3): box(fore, s * (.735 - k * .004), 1.2 - k * .06, .02, .006, .02, .05, BEARD2, (20, 0, 0))
    ball(fore, wr[0], wr[1] - .07, wr[2] + .01, .1, .1, .105, SKIN2); hit(fore, (wr[0], wr[1] - .06, wr[2]), (wr[0], wr[1] - .1, wr[2] + .02), .12)
    for k in range(4): limb(fore, (s * .64 + (k - 1.5) * .045, .84, .12), (s * .64 + (k - 1.5) * .043, .82, .02), .026, SKIN2)
    limb(fore, (s * .56, .88, .06), (s * .57, .84, .15), .028, SKIN2)
    hp, kn, an = (s * .19, .98, 0), (s * .23, .54, .03), (s * .24, .13, -.02); pivot(thigh, *hp); pivot(shin, *kn)
    limb(thigh, hp, kn, .175, JEANS); hit(thigh, hp, kn, .18); ball(thigh, s * .225, .56, .05, .13, .11, .12, JEANS2); box(thigh, s * .27, .72, .16, .06, .07, .01, PLAID2, (-6, s * 20, 8))
    limb(shin, kn, an, .13, JEANS); hit(shin, kn, an, .15); disc(shin, (s * .235, .36, .01), kn, an, .165, .05, JEANS2)
    limb(shin, (s * .235, .38, 0), (s * .24, .1, -.01), .14, BOOT); ball(shin, s * .25, .09, .12, .125, .1, .22, BOOT); box(shin, s * .25, .025, .09, .135, .028, .26, BOOT2); box(shin, s * .245, .04, -.1, .11, .04, .06, BOOT2); hit(shin, (s * .25, .08, -.06), (s * .25, .08, .26), .12)
    ball(shin, s * .25, .1, .27, .1, .07, .08, BOOT2); disc(shin, (s * .235, .37, .01), kn, an, .16, .035, BOOT2)
    for k in range(3): limb(shin, (s * .19, .2 + k * .045, .125), (s * .29, .22 + k * .045, .125), .011, BRASS, 'b', 1)
    g = '5' if s > 0 else '6'; at = (s * .24, .27, 0); pivot(g, *at)                                                                      # the notch: cut like the one in a tree before it falls
    disc(g, at, kn, an, .158, .022, NOTCH); disc(g, at, kn, an, .15, .05, 0xD26A12)
    for k in range(6): a = k * math.pi / 3; cone(g, at[0] + math.sin(a) * .165, at[1], at[2] + math.cos(a) * .165, .022, .03, .022, 0xFFE08A, (90, math.degrees(a), 0))
    spot(0 if s > 0 else 1, shin, at, 3.2)
both(jack_side)
# the axe in his right hand: two blades, a haft as long as a mast
X = (.64, .86, .07); pivot('x', *X)
limb('x', (X[0], X[1], -.42), (X[0], X[1], 1.36), .032, HAFT, 's', 1.05); limb('x', (X[0], X[1], -.45), (X[0], X[1], -.34), .045, STRAP, 's', 1); hit('x', (X[0], X[1], -.3), (X[0], X[1], 1.1), .06)
for k in range(4): disc('x', (X[0], X[1], -.2 + k * .1), (X[0], X[1], 0), (X[0], X[1], 1), .042, .02, STRAP)
box('x', X[0], X[1], 1.2, .055, .08, .13, STEEL2); ball('x', X[0], X[1], 1.38, .035, .035, .05, STEEL)
for s in (1, -1):
    box('x', X[0], X[1] + s * .15, 1.2, .038, .09, .11, STEEL2); box('x', X[0], X[1] + s * .27, 1.2, .024, .06, .2, STEEL); box('x', X[0], X[1] + s * .345, 1.2, .01, .03, .26, 0xE8EEF4)
    for t in (1, -1): box('x', X[0], X[1] + s * .22, 1.2 + t * .16, .02, .075, .06, STEEL, (t * s * 38, 0, 0)); cone('x', X[0], X[1] + s * .33, 1.2 + t * .3, .012, .06, .05, 0xE8EEF4, (t * 90, 0, 0))
    ball('x', X[0] + s * .058, X[1], 1.2, .012, .035, .035, BRASS)
hit('x', (X[0], X[1] - .3, 1.2), (X[0], X[1] + .3, 1.2), .2)
# the chainsaw in his left hand: an engine like a barrel, a bar with teeth, a fuel cap
S = (-.64, .86, .07); pivot('s', *S); x, y = S[0], S[1]
box('s', x, y - .02, .16, .115, .13, .24, CAN); box('s', x, y + .1, .1, .09, .05, .16, CAN2); box('s', x, y + .02, .16, .125, .05, .2, 0x2B2B30); limb('s', (x - .1, y + .2, .2), (x + .1, y + .2, .2), .025, 0x2B2B30); limb('s', (x - .1, y + .06, .2), (x - .1, y + .2, .2), .022, 0x2B2B30); limb('s', (x + .1, y + .06, .2), (x + .1, y + .2, .2), .022, 0x2B2B30)
limb('s', (x, y + .02, -.1), (x, y - .02, -.3), .035, 0x2B2B30); limb('s', (x, y - .02, -.3), (x, y - .14, -.14), .03, 0x2B2B30); ball('s', x + .12, y - .02, .1, .03, .07, .07, STEEL2); cone('s', x - .12, y + .02, .02, .035, .07, .035, STEEL2, (0, 0, 80)); ball('s', x, y + .15, .02, .035, .02, .035, BRASS)
box('s', x, y - .04, .92, .022, .1, .56, STEEL); ball('s', x, y - .04, 1.48, .024, .1, .1, STEEL); box('s', x, y - .04, .92, .03, .045, .5, STEEL2); hit('s', (x, y - .02, .1), (x, y - .04, 1.5), .13)
for k in range(17):
    for t in (1, -1): cone('s', x, y - .04 + t * .115, .4 + k * .068, .018, .028, .03, 0x30343C if k % 2 else 0xE8EEF4, (t * 0 + (0 if t > 0 else 180), 0, 0))
for a in range(-2, 3): cone('s', x, y - .04 + math.sin(a * .6) * .115, 1.48 + math.cos(a * .6) * .115, .018, .028, .03, 0xE8EEF4, (90 - a * 34, 0, 0))
# three cans of fuel, and the pipes that lead to the saw
def can(g, at, turn, big):
    pivot(g, *at); hit(g, (at[0], at[1] - .08, at[2]), (at[0], at[1] + .08, at[2]), .14 * big)
    box(g, *at, .13 * big, .17 * big, .075 * big, 0xC8281E, turn); box(g, at[0], at[1], at[2], .135 * big, .02, .08 * big, 0x7A1410, turn); box(g, at[0], at[1] + .185 * big, at[2], .06 * big, .025, .035, 0x7A1410, turn); ball(g, at[0] + .07 * big, at[1] + .19 * big, at[2], .03, .025, .03, BRASS)
    for t in (45, -45): box(g, at[0], at[1], at[2], .012, .15 * big, .083 * big, 0xF0C040, (turn[0], turn[1], turn[2] + t))
can('A', (-.43, .98, -.02), (0, 90, 0), .95); can('B', (.43, .98, -.02), (0, 90, 0), .95); can('C', (0, 1.52, -.42), (0, 0, 0), 1.45)
limb('b', (0, 1.76, -.4), (-.3, 1.72, -.3), .02, 0x2B2B30); limb('b', (-.3, 1.72, -.3), (-.45, 1.3, -.2), .02, 0x2B2B30)
spot(2, 'b', (-.43, .98, -.02), 3.6); spot(3, 'b', (0, 1.52, -.42), 4)
model('jlog', 'a log')                                           # lies along z, 2 long and 1 thick: the code makes it as big as it has to be
limb('b', (0, 0, -1), (0, 0, 1), .5, 0x4A3A2C, 's', 1.0); part('c', 'b', (0, 0, 0), (.5, 1, .5), (90, 0, 0), 0x4A3A2C)
for k in range(9): a = k * 2 * math.pi / 9; box('b', math.sin(a) * .47, math.cos(a) * .47, 0, .07, .05, .97, 0x3A2C20 if k % 2 else 0x5B4836, (0, 0, -math.degrees(a)))
for z in (1, -1): ball('b', 0, 0, z * .98, .46, .46, .03, 0xC89A62); ball('b', 0, 0, z * 1.0, .3, .3, .02, 0xA87A46); ball('b', 0, 0, z * 1.015, .13, .13, .015, 0xD9B27C)
model('jnotch', 'a tree he has notched')                         # a ring of light around a trunk, 1 wide: that tree is ready to fall
for k in range(14): a = k * 2 * math.pi / 14; box('b', math.sin(a) * 1.03, 0, math.cos(a) * 1.03, .2, .07, .05, 0xFFB52E if k % 2 else 0xFF6A1E, (0, math.degrees(a), 0)); cone('b', math.sin(a) * 1.12, .0, math.cos(a) * 1.12, .05, .22, .05, 0xFFE08A, (0, math.degrees(a), 0))

# ---- the Wall Ripper's own titans. They come in through the hole. 3 high here; the code makes them 14 to 22 m. Cut the glowing nape. ----
# Groups: b body, h head, l and u left arm (upper, fore), r and v right arm, 1 and 3 left leg (thigh, shin), 2 and 4 right leg.
def wallborn(name, title, wide, slabs):
    model(name, title); PARENTS[name] = 'ulvr3142'               # the fore arm hangs on the upper arm, the shin on the thigh
    pivot('h', 0, 2.34, .1)
    hit('b', (0, 1.15, 0), (0, 2.1, 0), .34 * wide); hit('h', (0, 2.42, .14), (0, 2.7, .14), .22)       # what hooks hold on to
    ball('b', 0, 1.1, 0, .3 * wide, .2, .24 * wide, ROCK2); ball('b', 0, 1.4, .04, .24 * wide, .24, .2 * wide, ROCK); ball('b', 0, 1.86, 0, .46 * wide, .38, .32 * wide, ROCK); ball('b', 0, 2.1, -.16, .4 * wide, .28, .28, ROCK3)
    ball('b', 0, 2.26, -.02, .2, .16, .2, ROCK2)
    ball('b', 0, 2.3, -.25, .15, .13, .1, EMBER); ball('b', 0, 2.3, -.3, .1, .09, .07, HOT)                              # the nape: the only place a blade goes in
    for s in (1, -1):
        ball('b', s * .2 * wide, 2.0, .2, .22 * wide, .17, .14, ROCK3)
        for k in range(3): y = 1.42 + k * .1; limb('b', (s * .03, y, .2), (s * (.2 + k * .03) * wide, y + .07, .14), .024, CLAW2)
        for k in range(2): box('b', s * (.14 + k * .14) * wide, 2.1 - k * .12, .29 - k * .03, .01, .09, .01, EMBER, (0, 0, s * (28 + k * 14)))
        cone('b', s * .16, 2.34, -.2, .035, .14, .035, ROCK3, (-50, 0, -s * 30))
    ball('b', 0, 1.56, .12, .15 * wide, .17, .1, EMBER); ball('b', 0, 1.56, .17, .09, .12, .06, HOT)
    for k in range(4): cone('b', 0, 2.04 - k * .22, -.42 + k * .05 - (.12 if wide > 1.1 else 0) * 0 , .05, .2 - k * .02, .05, CLAW if k % 2 == 0 else CLAW2, (-65 - k * 6, 0, 0))
    box('b', 0, .98, .22 * wide, .09, .17, .014, RAG, (-6, 0, 0))
    if slabs:                                                                                                          # the big ones carry a piece of the wall on their back
        box('b', 0, 1.86, -.4, .36, .34, .07, SLAB, (-6, 0, 3)); box('b', -.2, 2.24, -.41, .08, .06, .06, SLAB2); box('b', .06, 2.24, -.41, .08, .06, .06, SLAB); box('b', .28, 1.6, -.4, .1, .1, .06, SLAB3, (0, 0, 20))
        for k in range(3): box('b', 0, 1.66 + k * .16, -.474, .36, .01, .01, SLAB3, (-6, 0, 3))
    # the head: a long skull, a jaw that hangs open, two horns
    ball('h', 0, 2.56, .14, .18, .18, .22, ROCK); box('h', 0, 2.62, .31, .17, .03, .06, ROCK2, (18, 0, 0)); ball('h', 0, 2.48, .3, .12, .08, .13, ROCK3); box('h', 0, 2.34, .27, .12, .035, .14, ROCK2, (22, 0, 0))
    ball('h', 0, 2.42, .3, .07, .05, .07, EMBER)
    for k in range(5): cone('h', (k - 2) * .045, 2.435, .41 - abs(k - 2) * .02, .016, .045, .016, CLAW, (180, 0, 0)); cone('h', (k - 2) * .045, 2.37, .4 - abs(k - 2) * .025, .016, .04, .016, CLAW, (12, 0, 0))
    for s in (1, -1):
        ball('h', s * .08, 2.57, .33, .05, .032, .03, EMBER); ball('h', s * .08, 2.57, .345, .03, .02, .02, HOT)
        limb('h', (s * .13, 2.66, .08), (s * .27, 2.78, -.04), .045, CLAW2); limb('h', (s * .27, 2.78, -.04), (s * .3, 2.96, .08), .034, CLAW, 'c', 1.2)
        for k in range(2): cone('h', s * (.06 + k * .08), 2.56 - k * .06, -.08, .035, .13, .035, ROCK3, (-78 - k * 10, 0, -s * 16))
    def side(s):
        up, fore, thigh, shin = ('r', 'v', '2', '4') if s > 0 else ('l', 'u', '1', '3'); sh, el, wr = (s * .6 * wide, 2.06, 0), (s * .76 * wide, 1.42, .06), (s * .78 * wide, .78, .26)
        pivot(up, *sh); pivot(fore, *el)
        hit(up, sh, el, .16); hit(fore, el, wr, .15)
        ball(up, *sh, .2, .19, .2, ROCK3); limb(up, sh, el, .13, ROCK); ball(up, s * .7 * wide, 1.7, .05, .13, .2, .15, ROCK3); cone(up, s * .8 * wide, 1.38, -.08, .045, .16, .045, CLAW2, (-120, 0, 0))
        if slabs: box(up, s * .74 * wide, 2.1, 0, .1, .2, .22, SLAB2, (0, 0, s * 18)); box(up, s * .8 * wide, 2.32, 0, .05, .05, .2, SLAB, (0, 0, s * 18))
        limb(fore, el, wr, .11, ROCK2); ball(fore, s * .77 * wide, 1.12, .14, .13, .2, .14, ROCK); disc(fore, lerp(el, wr, .8), el, wr, .13, .028, IRON)
        box(fore, s * .87 * wide, 1.2, .16, .008, .1, .008, EMBER, (20, 0, 0)); ball(fore, wr[0], wr[1] - .06, wr[2] + .03, .15, .13, .16, ROCK3)
        for k in range(3): x = wr[0] + s * (k - 1) * .09; limb(fore, (x, .68, .36), (x, .5, .48), .034, CLAW2); limb(fore, (x, .5, .48), (x, .26, .44), .03, CLAW, 'c', 1.25)
        hp, kn, an = (s * .26 * wide, 1.02, 0), (s * .3 * wide, .54, .06), (s * .3 * wide, .08, 0); pivot(thigh, *hp); pivot(shin, *kn)
        hit(thigh, hp, kn, .18); hit(shin, kn, an, .15)
        limb(thigh, hp, kn, .15, ROCK); ball(thigh, s * .29 * wide, .82, .07, .14, .2, .14, ROCK3); box(thigh, s * .39 * wide, .8, .1, .008, .11, .008, EMBER, (0, 0, s * 10))
        cone(shin, kn[0], .57, .18, .055, .12, .055, CLAW2, (60, 0, 0)); limb(shin, kn, an, .11, ROCK2); ball(shin, kn[0], .36, -.05, .12, .16, .12, ROCK); disc(shin, (kn[0], .16, .02), kn, an, .125, .028, IRON)
        ball(shin, kn[0], .06, .09, .15, .07, .22, ROCK3)
        for k in range(3): cone(shin, kn[0] + (k - 1) * .09, .045, .33, .033, .11, .033, CLAW, (100, 0, 0))
    both(side)
wallborn('wallborn', 'Wallborn titan', 1, 0)
wallborn('wallbrute', 'Wallborn brute', 1.35, 1)

# ---- what the Wall Ripper throws and raises ----
model('ripcastle', 'a keep torn out of the ground')              # about 2 wide and 2 high: the code makes it huge
ball('b', 0, -.25, 0, .95, .5, .95, 0x4A3A2C); ball('b', .3, -.5, .2, .5, .4, .5, 0x3A2E24); ball('b', -.4, -.45, -.3, .45, .4, .5, 0x5A4634)
for k in range(7): cone('b', math.sin(k * .9) * .6, -.75 - (k % 3) * .08, math.cos(k * .9) * .6, .16, .4, .16, 0x3A2E24, (180 + (k % 3 - 1) * 14, k * 50, 0))
box('b', 0, .5, 0, .6, .5, .6, SLAB); box('b', 0, 1.1, 0, .42, .28, .42, SLAB2); box('b', 0, .3, .61, .16, .26, .012, ROCK2); ball('b', 0, .56, .61, .16, .13, .012, ROCK2)
for k in range(4): box('b', 0, .22 + k * .22, 0, .612, .012, .612, SLAB3)
for sx in (1, -1):
    for sz in (1, -1):
        box('b', sx * .62, .72, sz * .62, .17, .74, .17, SLAB2); cone('b', sx * .62, 1.72, sz * .62, .22, .32, .22, RAG); box('b', sx * .62, 1.44, sz * .62, .2, .04, .2, SLAB3)
        for k in range(3): box('b', sx * .62, .3 + k * .36, sz * .62 + sz * .172, .05, .08, .01, ROCK2)
    for k in range(4): box('b', sx * (.12 + .0) + (k - 1.5) * .28 * 0 + (k - 1.5) * .28, 1.05, sx * .6, .08, .06, .05, SLAB)
for k in range(4): box('b', (k - 1.5) * .22, 1.43, .4, .06, .06, .04, SLAB); box('b', (k - 1.5) * .22, 1.43, -.4, .06, .06, .04, SLAB); box('b', .4, 1.43, (k - 1.5) * .22, .04, .06, .06, SLAB); box('b', -.4, 1.43, (k - 1.5) * .22, .04, .06, .06, SLAB)
cone('b', 0, 1.72, 0, .34, .4, .34, RAG); box('b', 0, 2.2, 0, .012, .14, .012, IRON); box('b', .07, 2.26, 0, .07, .045, .008, 0xFFC83D)

model('flyhouse', 'a house it throws')                              # about 1 wide and 1.2 high: the code makes it as big as a house
box('b', 0, .3, 0, .5, .3, .4, 0xD9CDB4); box('b', 0, .32, .402, .09, .2, .012, 0x6B4A2E); box('b', .3, .4, .402, .09, .09, .012, 0x7FB4D9); box('b', -.3, .4, .402, .09, .09, .012, 0x7FB4D9)
for sz in (1, -1): box('b', 0, .78, sz * .22, .56, .04, .32, 0xA8452E, (sz * 48, 0, 0))
box('b', 0, .72, 0, .5, .14, .2, 0xC9BDA4); box('b', .28, 1.02, -.1, .07, .16, .07, 0x8A6A5A); box('b', 0, .6, 0, .52, .02, .42, 0x6B4A2E)
for k in range(3): box('b', (k - 1) * .3, .3, .404, .012, .3, .012, 0x6B4A2E); box('b', (k - 1) * .3, .3, -.404, .012, .3, .012, 0x6B4A2E)
for k in range(4): ball('b', math.sin(k * 1.7) * .4, -.03, math.cos(k * 1.7) * .34, .16, .08, .16, 0x5A4634)

model('earthspike', 'a spike of rock out of the ground')         # 1 high and about .5 wide: the code sizes it
cone('b', 0, .5, 0, .26, .5, .26, 0x4A4034, (0, 0, 4)); cone('b', .2, .3, .08, .16, .32, .16, 0x5A4E40, (10, 0, -22)); cone('b', -.18, .27, -.1, .15, .29, .15, 0x3A3028, (-12, 0, 24)); cone('b', .04, .22, -.2, .13, .24, .13, 0x5A4E40, (-26, 0, 0)); cone('b', -.06, .2, .2, .13, .22, .13, 0x4A4034, (24, 0, 6))
for k in range(5): ball('b', math.sin(k * 1.3) * .3, .04, math.cos(k * 1.3) * .3, .12, .07, .12, 0x3A3028)
box('b', .05, .5, .12, .012, .2, .012, EMBER, (0, 0, 8)); box('b', -.07, .42, -.1, .012, .16, .012, EMBER, (0, 0, -10)); cone('b', 0, .93, 0, .05, .08, .05, CLAW2)

# ---- the pots of the dungeon: about .8 m high. They can be smashed ----
model('pot', 'a clay pot')
ball('b', 0, .3, 0, .3, .3, .3, 0xB5653A); ball('b', 0, .1, 0, .22, .1, .22, 0x9A5230); ball('b', 0, .58, 0, .16, .08, .16, 0xB5653A); ball('b', 0, .66, 0, .2, .04, .2, 0xC9774A); ball('b', 0, .67, 0, .13, .03, .13, 0x2A1A12)
ball('b', 0, .36, 0, .305, .03, .305, 0xE8D8B0); ball('b', 0, .26, 0, .31, .02, .31, 0x6B3A22)
for k in range(6): box('b', math.sin(k * 1.047) * .29, .31, math.cos(k * 1.047) * .29, .03, .03, .012, 0xE8D8B0, (0, k * 60, 45))
model('potshard', 'a piece of a pot')
box('b', 0, 0, 0, .5, .08, .34, 0xB5653A, (0, 20, 12)); box('b', .1, .05, .05, .3, .05, .2, 0xC9774A, (0, -30, -14)); box('b', -.2, 0, -.1, .2, .06, .2, 0x9A5230, (20, 50, 0))

# ---- the face of a Super Abnormal: worn by the game's own titan. In the head's own measures (its bone is 0, 0, 0; the face looks along z) ----
# Groups: h eyes, upper teeth and hair; g the black hole of its mouth (opens downwards); f the lower teeth; N one long nail for a finger.
BLACK, HOLLOW, HAIR1, HAIR2, TOOTH, TOOTH2, GUM, PIN = 0x060507, 0x120E12, 0x0D0B0E, 0x1A161A, 0xDCD2B4, 0xB9A97F, 0x241619, 0xF6F3E6
model('madface', 'Super Abnormal')
pivot('g', 0, .175, .4); pivot('f', 0, .115, .4)
for s, big in ((1, 1.0), (-1, 1.16)):                         # one eye is bigger than the other
    ball('h', s * .122, .375, .335, .07 * big, .062 * big, .05, HOLLOW, (0, s * 10, s * -14)); ball('h', s * .122, .374, .35, .055 * big, .048 * big, .043, BLACK, (0, s * 10, s * -14))
    ball('h', s * .112, .37, .39, .0125 / big, .0125 / big, .008, PIN)
    limb('h', (s * .2, .33, .325), (s * .235, .235, .265), .014, HOLLOW)      # hollow under the cheekbone
    for k in range(3): limb('h', (s * (.07 + k * .03), .318 - k * .004, .365 - k * .012), (s * (.075 + k * .045), .262 - k * .012, .37 - k * .022), .0055, HOLLOW)      # dark tears
def grin(x): return .148 + 1.75 * x * x, .455 - 2.6 * x * x - 3 * abs(x) ** 3       # the line of the smile: up to under its ears
N = 17
for i in range(N - 1):                                        # the torn corners of its mouth
    a, b = ((i / (N - 1) * 2 - 1) * .215, ((i + 1) / (N - 1) * 2 - 1) * .215); (ya, za), (yb, zb) = grin(a), grin(b)
    limb('h', (a, ya + .026, za - .008), (b, yb + .026, zb - .008), .02, GUM); limb('h', (a, ya, za - .016), (b, yb, zb - .016), .026, BLACK)
import random as _r
_r.seed(7)
for i in range(15):                                           # too many teeth, none like the next
    x = (i - 7) * .0262; y, z = grin(x); l = .036 + .02 * _r.random() - abs(x) * .06; cone('h', x, y + .012, z + .004, .0135, l, .011, TOOTH if i % 3 else TOOTH2, (180 + _r.uniform(-7, 7), 0, _r.uniform(-9, 9) + x * 90))
ball('g', 0, .175, .405, .15, .1, .074, BLACK)
for i in range(11):
    x = (i - 5) * .0268; y, z = grin(x); l = .032 + .018 * _r.random(); cone('f', x, y - .036, z + .002, .013, l, .011, TOOTH2 if i % 3 else TOOTH, (_r.uniform(-7, 7), 0, _r.uniform(-9, 9)))
    if i < 10: x2 = x + .0268; y2, z2 = grin(x2); limb('f', (x, y - .062, z - .006), (x2, y2 - .062, z2 - .006), .017, GUM)
for s in (1, -1):                                             # long wet hair at the sides, down to its shoulders. Not at the back: there is the nape
    for i in range(17):
        k = i / 16; z = .27 - k * .36 + _r.uniform(-.01, .01); out = .235 + .1 * min(1, k * 2.4); l = (.3 + .34 * _r.random()) * (1 if i > 2 else .72); w = .02 + .012 * _r.random(); c = HAIR1 if i % 3 else HAIR2
        a, b, e = (s * (out - .05), .57 + .05 * k, z - .02), (s * (out + .012), .4, z + .015), (s * (out + .03 + .03 * _r.random()), .4 - l, z + .04 * _r.uniform(-1, 1))
        limb('h', a, b, w * 1.35, c); limb('h', b, e, w, c, 'c', 1.25)
for x, l in ((.035, .13), (-.06, .2), (-.085, .1)): limb('h', (x, .66, .3), (x * 1.1, .56, .385), .014, HAIR1); limb('h', (x * 1.1, .56, .385), (x * 1.25, .56 - l, .44), .011, HAIR1, 'c', 1.2)      # and a few in front
limb('N', (0, -.03, 0), (0, .12, .004), .034, 0x1B1618); limb('N', (0, .1, .004), (0, .42, .035), .03, 0x0E0B0D, 'c', 1.05)

open(sys.argv[1], 'w').write('# The bosses and monsters built from simple shapes, made by tools/beasts.py of the Quest version. The same way of writing as pets.txt.\n' + '\n'.join(OUT) + '\n')
print(sum(1 for l in OUT if l.startswith('pet')), 'models,', sum(1 for l in OUT if l[0] in 'sbc' and l[1] == ' '), 'parts')

# ---- the tables for the code: Quest reads beasthits.inc, the PC mod reads art/beasthits.txt ----
def local(m, g, p): q = PIV[m].get(g, (0, 0, 0)); return tuple(round(a - b, 3) for a, b in zip(p, q))
import json, os
BOXES = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'beastboxes.json')))      # found by boxes.py: they fit the body better than the hit(..) above, which they replace. Seen from the part's turning point. After a change of a shape: boxes.py fit <model>
if len(sys.argv) > 3:
    txt = ['# Made by tools/beasts.py. parent <model> <pairs: part, the part it hangs on>; hit <model> <part> <from> <to> <how thick>; spot <model> <which> <part> <where> <how far a blade reaches it>']
    inc = ['// Made by tools/beasts.py: which part hangs on which, where hooks and blades can touch, and the weak spots. In the model\'s own size, seen from the part\'s turning point.',
           'typedef struct { char g; float a[3], b[3], r; } Hit;', 'typedef struct { char g; float at[3], reach; } Weak;']
    for m in ('monkey', 'jtree', 'roc', 'wyrmseg', 'wyrmtail', 'wyrmhead', 'spider', 'wyvern', 'golem', 'samurai', 'kraken', 'ripper', 'jack', 'wallborn', 'wallbrute'):
        if m in PARENTS: txt.append(f'parent {m} {PARENTS[m]}')
        inc.append(f'static const char parents_{m}[] = "{PARENTS.get(m, "")}";')
        inc.append(f'static const Hit hits_{m}[] = {{')
        for g, a, b, r in BOXES.get(m) or [(g, local(m, g, a), local(m, g, b), r) for g, a, b, r in HITS[m]]:
            txt.append(f'hit {m} {g} ' + ' '.join('%g' % v for v in (*a, *b, round(r, 3))))
            inc.append("    { '%s', { %s }, { %s }, %s }," % (g, ', '.join(cf(v) for v in a), ', '.join(cf(v) for v in b), cf(round(r, 3))))
        inc.append("    { 0, { 0, 0, 0 }, { 0, 0, 0 }, 0 } };")
        if m in SPOTS:
            inc.append(f'static const Weak spots_{m}[5] = {{')
            for i in range(5):
                g, at, reach = SPOTS[m][i]; at = local(m, g, at)
                txt.append(f'spot {m} {i} {g} ' + ' '.join('%g' % v for v in (*at, reach)))
                inc.append("    { '%s', { %s }, %s }," % (g, ', '.join(cf(v) for v in at), cf(reach)))
            inc.append('};')
    open(sys.argv[3], 'w').write('\n'.join(txt) + '\n'); open(sys.argv[4], 'w').write('\n'.join(inc) + '\n')
    print(sum(len(v) for v in HITS.values()), 'hit shapes')
# ---- a picture to look at ----
if len(sys.argv) > 2 and sys.argv[2] != '-':
    import numpy as np
    from PIL import Image, ImageDraw
    def euler(x, y, z):
        x, y, z = (math.radians(v) for v in (x, y, z)); cx, sx, cy, sy, cz, sz = math.cos(x), math.sin(x), math.cos(y), math.sin(y), math.cos(z), math.sin(z)
        return np.array([[cy, 0, sy], [0, 1, 0], [-sy, 0, cy]]) @ np.array([[1, 0, 0], [0, cx, -sx], [0, sx, cx]]) @ np.array([[cz, -sz, 0], [sz, cz, 0], [0, 0, 1]])
    def tris(shape):
        if shape == 'b':
            c = np.array([[x, y, z] for x in (-1, 1) for y in (-1, 1) for z in (-1, 1)], float); f = [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)]
            return [c[list(q[:3])] for q in f] + [c[[q[0], q[2], q[3]]] for q in f]
        out = []; n = 10; m = 6
        def p(i, j):
            a = 2 * math.pi * j / n
            if shape == 'c': r, y = ((0, -1), (1, -1), (0, 1))[i]
            else: b = math.pi * i / m; r, y = math.sin(b), -math.cos(b)
            return np.array([r * math.cos(a), y, r * math.sin(a)])
        for i in range(2 if shape == 'c' else m):
            for j in range(n): out += [np.array([p(i, j), p(i + 1, j), p(i + 1, j + 1)]), np.array([p(i, j), p(i + 1, j + 1), p(i, j + 1)])]
        return out
    cache = {s: tris(s) for s in 'sbc'}
    mods = {}; cur = None
    for l in OUT:
        a = l.split()
        if a[0] == 'pet': cur = mods.setdefault(l[4:].split('|')[0], [])
        elif a[0] != 'p': cur.append((a[0], [float(v) for v in a[2:11]], int(a[11], 16)))
    show = ['monkey', 'jtree', 'roc', 'wyrmhead', 'wyrmarm', 'wyrmtail', 'spider', 'slime', 'mage', 'w_sword', 'w_hammer', 'w_bow']
    W = 420; im = Image.new('RGB', (W * 4, W * 3), (40, 46, 60)); d = ImageDraw.Draw(im); light = np.array([.4, .8, .45]); light /= np.linalg.norm(light)
    for n_, name in enumerate(show):
        view = euler(-18, 35, 0); all_ = []
        for shape, v, c in mods[name]:
            R = euler(*v[6:9])
            for t in cache[shape]:
                w = (R @ (t * np.array(v[3:6])).T).T + np.array(v[0:3]); w = (view @ w.T).T
                nn = np.cross(w[1] - w[0], w[2] - w[0]); l_ = np.linalg.norm(nn)
                if l_ < 1e-9: continue
                all_.append((w, abs(float(nn @ light)) / l_, c))
        pts = np.concatenate([t[0] for t in all_]); lo, hi = pts.min(0), pts.max(0); sc = (W - 30) / max(hi[0] - lo[0], hi[1] - lo[1]); ox, oy = n_ % 4 * W, n_ // 4 * W
        for w, sh, c in sorted(all_, key=lambda t: t[0][:, 2].mean()):
            k = .45 + .6 * sh; col = tuple(min(255, int(((c >> s) & 255) * k)) for s in (16, 8, 0))
            d.polygon([(ox + 15 + (q[0] - lo[0]) * sc, oy + W - 15 - (q[1] - lo[1]) * sc) for q in w], fill=col)
        d.text((ox + 8, oy + 6), name, fill=(255, 255, 255))
    im.save(sys.argv[2])
