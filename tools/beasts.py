# The shapes of the bosses and monsters that are built from balls, cones and boxes: the Monkey King and his jungle trees, the Storm Roc,
# the Sand Wyrm, the Widow Queen, and the goblins and skeletons of the dungeon. Writes beasts.txt, the same way of writing as pets.txt.
#   python3 beasts.py <out file> [picture to look at]
import sys, math
OUT = []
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

# ---- the Monkey King: about 2.4 high here, 6.5 times that in the game ----
FUR, DARK, FACE, GOLD, RED, BELLY = 0x7A5230, 0x4E331E, 0xE0B88A, 0xFFC83D, 0xE5383B, 0xC89B6A
model('monkey', 'Monkey King')
pivot('h', 0, 1.9, .22); pivot('t', 0, 1.0, -.42)
ball('b', 0, 1.5, .05, .64, .52, .46, FUR, (18, 0, 0)); ball('b', 0, 1.42, .3, .46, .4, .26, BELLY, (18, 0, 0))
ball('b', 0, 1.02, -.12, .5, .4, .4, FUR); ball('b', 0, 1.82, -.08, .52, .3, .36, DARK, (10, 0, 0))
box('b', 0, 1.02, -.08, .53, .09, .43, RED); box('b', .2, .82, .3, .1, .22, .02, RED, (-12, 0, 6)); box('b', 0, 1.02, .34, .12, .11, .03, GOLD)
ball('h', 0, 2.14, .3, .37, .35, .35, FUR); ball('h', 0, 2.06, .52, .24, .2, .17, FACE); ball('h', 0, 1.98, .62, .17, .1, .1, FACE)
ball('h', 0, 2.22, .5, .27, .12, .14, FACE); box('h', 0, 2.3, .56, .3, .035, .1, DARK, (-14, 0, 0))
box('h', 0, 1.95, .7, .1, .012, .02, DARK); ball('h', 0, 2.04, .7, .04, .03, .03, DARK)
box('h', 0, 2.52, .28, .3, .06, .3, GOLD)
for a in range(6): cone('h', math.sin(a * 1.047) * .27, 2.68, .28 + math.cos(a * 1.047) * .27, .07, .12, .07, GOLD)
ball('h', 0, 2.6, .28, .13, .13, .13, RED)                                           # the jewel in his crown
def monkey_side(s):
    g, k = ('r', '1') if s > 0 else ('l', '2')
    ball('h', s * .13, 2.2, .62, .055, .06, .04, 0xFFFFFF); ball('h', s * .13, 2.2, .655, .03, .035, .02, 0x1A1A22)
    ball('h', s * .4, 2.16, .26, .1, .14, .06, FACE); ball('h', s * .36, 2.02, .3, .14, .2, .16, DARK)
    ball('b', s * .58, 1.78, .02, .26, .24, .26, DARK)
    limb(g, (s * .62, 1.75, .05), (s * .82, 1.2, .3), .2, FUR); limb(g, (s * .82, 1.22, .3), (s * .78, .62, .52), .17, FUR)
    ball(g, s * .78, .5, .56, .2, .17, .2, DARK); box(g, s * .79, .78, .46, .21, .07, .21, GOLD)       # his fist and the ring on his wrist
    limb(k, (s * .3, .98, -.1), (s * .42, .55, .12), .2, FUR); limb(k, (s * .42, .57, .12), (s * .36, .16, -.02), .15, FUR)
    ball(k, s * .36, .08, .08, .16, .08, .24, DARK); box(k, s * .36, .27, -.01, .17, .06, .17, GOLD)   # and on his ankle
both(monkey_side)
pivot('r', .62, 1.75, .05); pivot('l', -.62, 1.75, .05); pivot('1', .3, .98, -.1); pivot('2', -.3, .98, -.1)
tail = [(0, 1.0, -.42), (0, .82, -.78), (0, .95, -1.12), (0, 1.3, -1.3), (0, 1.62, -1.2), (0, 1.74, -.98)]
for a, b in zip(tail, tail[1:]): limb('t', a, b, .075, FUR)
ball('t', 0, 1.74, -.94, .1, .1, .1, DARK)

# ---- a giant jungle tree, 1 high here: bananas hang under its leaves ----
model('jtree', 'jungle tree')
ball('b', 0, .42, 0, .06, .46, .06, 0x6B4A2E); cone('b', 0, .1, 0, .13, .12, .13, 0x59391F)
for a in range(5):
    x, z = math.sin(a * 1.257), math.cos(a * 1.257)
    limb('b', (x * .04, .03, z * .04), (x * .2, 0, z * .2), .03, 0x59391F); limb('b', (0, .7, 0), (x * .22, .8, z * .22), .022, 0x6B4A2E)
    ball('b', x * .25, .84, z * .25, .2, .1, .2, (0x3F8F3A, 0x4FA043, 0x357A31)[a % 3]); ball('b', x * .13, .93, z * .13, .15, .08, .15, 0x5DB34D)
    for k in range(3): ball('b', x * .2 + (k - 1) * .022 * z, .7 - .012 * abs(k - 1), z * .2 - (k - 1) * .022 * x, .014, .045, .014, 0xFFD23D, (x * 20, 0, z * 20))
    limb('b', (x * .2, .78, z * .2), (x * .2, .73, z * .2), .006, 0x59391F)
ball('b', 0, .98, 0, .17, .08, .17, 0x4FA043)
limb('b', (.05, .6, .03), (.12, .32, .08), .008, 0x3F8F3A); limb('b', (-.04, .66, -.05), (-.1, .4, -.12), .008, 0x357A31)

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
model('bolt', 'lightning')                                   # 1 wide, 40 high
y = 0; x = 0
for k in range(8):
    nx = (.5, -.4, .3, -.5, .2, -.3, .4, 0)[k]; limb('b', (x, y, 0), (nx, y + 5, 0), .28, 0xCFF4FF, 'b'); limb('b', (x * .6, y, .2), (nx * .6, y + 5, .2), .12, 0xFFFFFF, 'b'); x = nx; y += 5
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

# ---- the Storm Roc: wings 6.6 wide here, 5 times that in the game. It looks along +z ----
SKY, NIGHT, PALE, BOLT = 0x4A5F8A, 0x2E3B5C, 0xDCE6F5, 0xFFE27A
model('roc', 'Storm Roc')
pivot('h', 0, .28, .85); pivot('t', 0, .05, -.95); pivot('r', .42, .22, .1); pivot('l', -.42, .22, .1)
ball('b', 0, 0, 0, .52, .46, 1.02, SKY); ball('b', 0, -.12, .25, .44, .36, .7, PALE); ball('b', 0, .2, -.3, .4, .3, .6, NIGHT)
ball('b', 0, .52, -.1, .16, .16, .16, 0x73F7FF); cone('b', 0, .5, -.1, .26, .1, .26, NIGHT)   # the storm stone on its back
limb('h', (0, .2, .8), (0, .45, 1.2), .26, SKY); ball('h', 0, .52, 1.3, .3, .27, .32, PALE)
cone('h', 0, .46, 1.68, .13, .24, .11, 0xFFB52E, (90, 0, 0)); cone('h', 0, .38, 1.6, .09, .14, .08, 0xE08A1E, (100, 0, 0))
for k in range(4): box('h', 0, .78 + k * .04, 1.22 - k * .14, .02, .16, .1, BOLT if k % 2 else NIGHT, (-50 - k * 8, 0, 0))
def roc_side(s):
    g = 'r' if s > 0 else 'l'
    ball('h', s * .19, .58, 1.46, .06, .06, .05, BOLT); ball('h', s * .21, .58, 1.49, .025, .03, .02, 0x1A1A22)
    box(g, s * 1.15, .22, .1, .78, .06, .5, SKY); box(g, s * 2.45, .22, 0, .62, .05, .42, NIGHT, (0, s * -8, 0)); limb(g, (s * .4, .26, .5), (s * 2.9, .26, .34), .07, PALE)
    for k in range(7): box(g, s * (.6 + k * .42), .2, -.5 - (.12 if k % 2 else 0) + (.05 * k if k > 4 else 0), .2, .025, .36, (SKY, PALE)[k % 2], (0, s * (-4 - k * 3), 0))
    for k in range(4): box(g, s * (2.85 + k * .12), .2, -.1 - k * .12, .09, .02, .5 - k * .05, BOLT if k == 1 else NIGHT, (0, s * (-30 - k * 12), 0))
    limb('b', (s * .2, -.3, -.1), (s * .24, -.62, .1), .07, 0xFFB52E)
    for k in (-1, 0, 1): cone('b', s * .24 + k * .07, -.72, .2 + abs(k) * -.04, .03, .1, .03, 0x2A2433, (150, 0, k * 20))
both(roc_side)
for k in range(5): box('t', (k - 2) * .16, .05, -1.45 - (.1 if k == 2 else 0), .1, .02, .55, (NIGHT, SKY, BOLT, SKY, NIGHT)[k], (0, (k - 2) * 9, 0))

# ---- the Sand Wyrm: each part is 1 thick here, 2.3 times that in the game. It looks along +z ----
SAND, SHELL, GLOW, STONE = 0xC9A66B, 0x8A6E45, 0xFF8A2E, 0xB45CFF
def wyrm_body(i, name, band=None, tip=False):
    model(i, name)
    ball('b', 0, 0, 0, 1, 1, 1.15, SAND); ball('b', 0, -.3, 0, .9, .75, 1.05, 0xE3CFA0)
    for z in (-.55, 0, .55): box('b', 0, .82, z, .5, .16, .22, SHELL, (-12, 0, 0)); cone('b', 0, 1.08, z - .05, .12, .22, .12, 0x6B5434, (-25, 0, 0))
    for s in (1, -1): cone('b', s * .95, .1, 0, .14, .3, .14, 0x6B5434, (0, 0, -s * 80))
    if band:
        for a in range(10): box('b', math.sin(a * .628) * 1.02, math.cos(a * .628) * 1.02, 0, .34, .09, .3, band, (0, 0, -math.degrees(a * .628)))
    if tip:
        cone('b', 0, 0, -1.5, .7, .8, .7, SHELL, (-90, 0, 0)); ball('b', 0, 0, -2.3, .5, .5, .6, STONE); cone('b', 0, 0, -3.1, .3, .5, .3, 0xD9A6FF, (-90, 0, 0))
wyrm_body('wyrmseg', 'Sand Wyrm'); wyrm_body('wyrmarm', 'Sand Wyrm plate', GLOW); wyrm_body('wyrmtail', 'Sand Wyrm tail', None, True)
model('wyrmhead', 'Sand Wyrm head')
ball('b', 0, 0, 0, 1.1, 1.1, 1.3, SAND); ball('b', 0, 0, .7, .95, .95, .8, SHELL); ball('b', 0, 0, 1.25, .6, .6, .4, 0x3A1E1E)
for a in range(4):
    x, y = math.sin(a * 1.571 + .785), math.cos(a * 1.571 + .785)
    limb('b', (x * .85, y * .85, .9), (x * .55, y * .55, 2.4), .24, 0x6B5434, 'c', 1.0); ball('b', x * .8, y * .8, .95, .3, .3, .3, SHELL)
for a in range(8): cone('b', math.sin(a * .785) * .5, math.cos(a * .785) * .5, 1.5, .08, .22, .08, 0xF4EBD0, (90, 0, 0))
for s in (1, -1): ball('b', s * .7, .55, .75, .14, .14, .14, GLOW)
box('b', 0, 1.0, -.2, .55, .18, .6, SHELL, (-10, 0, 0)); cone('b', 0, 1.3, -.3, .16, .3, .16, 0x6B5434, (-25, 0, 0))

# ---- the Widow Queen: a spider, 4.5 times this size in the game. She looks along +z ----
INK, BAND, EYE = 0x221C2B, 0xE5383B, 0xFF5A55
model('spider', 'Widow Queen')
ball('b', 0, .95, -.85, .78, .68, 1.0, INK); ball('b', 0, 1.0, -.85, .7, .6, .9, 0x2E2638)
cone('b', 0, 1.6, -.7, .2, .12, .22, BAND, (180, 0, 0)); cone('b', 0, 1.6, -1.06, .2, .12, .22, BAND)              # the red hourglass on her back
ball('b', 0, .85, .3, .48, .36, .55, INK); ball('b', 0, .82, .78, .3, .26, .28, 0x2E2638)
cone('b', 0, .28, -1.75, .14, .22, .14, 0x4A4058, (200, 0, 0))
def spider_side(s):
    for k in range(4): ball('b', s * (.07 + .06 * (k % 2)), .96 - .06 * (k // 2), 1.0 - .03 * k, .04, .04, .03, EYE)
    limb('b', (s * .12, .72, .98), (s * .16, .42, 1.12), .07, 0x4A4058, 'c', 1.0)
    for k, (g, z) in enumerate(zip('1324' if s > 0 else '2413', (.6, .32, 0, -.3))):
        pass
both(spider_side)
LEGS = (('1', 1, .62, 1.5), ('2', -1, .62, 1.5), ('3', 1, .3, .7), ('4', -1, .3, .7), ('u', 1, -.02, -.2), ('v', -1, -.02, -.2), ('f', 1, -.3, -1.1), ('g', -1, -.3, -1.1))
for g, s, z, reach in LEGS:
    hip, knee, foot = (s * .4, .85, z), (s * 1.35, 1.7, z + reach * .45), (s * 2.25, 0, z + reach)
    pivot(g, *hip); limb(g, hip, knee, .1, INK); limb(g, knee, foot, .075, 0x2E2638); ball(g, *knee, .14, .14, .14, 0x4A4058); cone(g, foot[0], .12, foot[2], .06, .14, .06, 0x4A4058, (180, 0, 0))
    if g in '1234': t, _ = aim(hip, knee); part('b', g, [(p + q) / 2 for p, q in zip(hip, knee)], (.13, .16, .13), t, BAND)        # the legs you can cut have a red band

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

open(sys.argv[1], 'w').write('# The bosses and monsters built from simple shapes, made by tools/beasts.py of the Quest version. The same way of writing as pets.txt.\n' + '\n'.join(OUT) + '\n')
print(sum(1 for l in OUT if l.startswith('pet')), 'models,', sum(1 for l in OUT if l[0] in 'sbc' and l[1] == ' '), 'parts')

# ---- a picture to look at ----
if len(sys.argv) > 2:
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
    show = ['monkey', 'jtree', 'roc', 'wyrmhead', 'wyrmarm', 'wyrmtail', 'spider', 'goblin', 'chief', 'skeleton', 'knight', 'banana']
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
