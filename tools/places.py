# The places of 1.33: the graveyard of the zombies, the castle, the sports hall, the parkour and the lobby. Writes them into the folder you name.
# The same way of writing as rooms.py. "r n": what follows is only in version n (zombies: while door n is shut; hall: 1 football, 2 volleyball, 3 bowling).
# "m kind number x y z": a place that the game needs to know, such as a checkpoint or a target.
import sys, math
L = []
def b(x, y, z, hx, hy, hz, c, solid=1, turn=(0, 0, 0)): L.append('b ' + ' '.join('%g' % round(v, 3) for v in (x, y, z, hx, hy, hz, *turn)) + f' {c} {solid} -')
def o(x, z, r): L.append(f'o {x:g} {z:g} {r:g}')
def m(kind, i, x, y, z): L.append(f'm {kind} {i} {x:g} {y:g} {z:g}')
def room(n): L.append(f'r {n}')
def save(name, about):
    open(sys.argv[1] + '/' + name, 'w').write('# ' + about + '. b x y z  half sizes  turn  colour, @picture or none  1 = solid  name\n' + '\n'.join(L) + '\n'); print(name, sum(l[0] == 'b' for l in L), 'pieces', len({l.split()[10] for l in L if l[0] == 'b'}), 'colours'); L.clear()
def shell(hx, hz, tall, floor, wall, high):                   # a floor, walls that you see up to "high", and nothing that you see above them
    b(0, -.5, 0, hx, .5, hz, floor)
    for s in (1, -1):
        b(0, high / 2, s * (hz + .25), hx + .5, high / 2, .25, wall); b(s * (hx + .25), high / 2, 0, .25, high / 2, hz + .5, wall)
        if high < tall: b(0, (high + tall) / 2, s * (hz + .25), hx + .5, (tall - high) / 2, .25, 'none'); b(s * (hx + .25), (high + tall) / 2, 0, .25, (tall - high) / 2, hz + .5, 'none')
    b(0, tall + .25, 0, hx + .5, .25, hz + .5, 'none')
STONE, STONE2, DARK, WOOD, WOOD2, GOLD, MOSS = '6A6C74', '55575F', '2A2D36', '6B4A2E', '8A5A2E', 'FFC83D', '3E5B34'
RED, BLUE, WHITE = 'D63C3A', '306CD6', 'F4F6FA'

# ---- the graveyard: three parts with walls between them ----
room(0)
shell(24, 24, 11, '3A4A33', STONE2, 4)
for s in (1, -1):
    for k in range(-5, 6): b(k * 4.4, 4.25, s * 24.1, .5, .3, .35, STONE, 0); b(s * 24.1, 4.25, k * 4.4, .35, .3, .5, STONE, 0)
# the wall from left to right with two doors, and the one from there to the back with one
for x0, x1 in ((-24, -13.6), (-10.4, 10.4), (13.6, 24)): b((x0 + x1) / 2, 2, -6, (x1 - x0) / 2, 2, .4, STONE); b((x0 + x1) / 2, 4.1, -6, (x1 - x0) / 2, .12, .55, STONE2, 0)
for z0, z1 in ((-5.6, 6.4), (9.6, 24)): b(0, 2, (z0 + z1) / 2, .4, 2, (z1 - z0) / 2, STONE); b(0, 4.1, (z0 + z1) / 2, .55, .12, (z1 - z0) / 2, STONE2, 0)
for x in (-12, 12): b(x, 3.6, -6, 1.6, .4, .4, STONE2)
b(0, 3.6, 8, .4, .4, 1.6, STONE2)
for x, z in ((-22, -13), (22, -13), (-22, 6), (22, 6)):       # where they come in: open graves
    s = 1 if x > 0 else -1
    b(x, .03, z, 1.5, .03, 1.1, '1C1A18', 0); b(x + s * 1.1, .55, z, .12, .55, .7, STONE, 0); b(x + s * 1.1, 1.15, z, .12, .18, .45, STONE, 0)
for x, z in ((-12, 22), (12, 22)): b(x, .03, z, 1.1, .03, 1.5, '1C1A18', 0); b(x, .55, z + 1.1, .7, .55, .12, STONE, 0); b(x, 1.15, z + 1.1, .45, .18, .12, STONE, 0)
import random; R = random.Random(5)
for x, z in ((-17, -17), (-13, -21), (17, -17), (13, -21), (-18, 17), (-6, 18), (-8, 2), (18, 17), (6, 18), (8, 2), (-19, 0), (19, 0)):
    t = R.uniform(-14, 14); b(x, .45, z, .4, .45, .1, STONE, 0, (R.uniform(-8, 4), t, R.uniform(-6, 6))); b(x, .02, z - .9, .45, .05, .8, '4B3B2A', 0, (0, t, 0)); b(x, .55, z - .12, .22, .04, .02, STONE2, 0, (0, t, 0))
def tree(x, z, h):
    b(x, h / 2, z, .28, h / 2, .28, '3B2F26', 1, (0, 20, 0)); o(x, z, .7)
    for k in range(6): a = k * 1.05; b(x + math.sin(a) * .9, h * (.55 + .08 * k), z + math.cos(a) * .9, .09, .09, .9, '3B2F26', 0, (-28, math.degrees(a), 0))
tree(-8, -14, 6); tree(8, -14, 6.5); tree(-15, 12, 7); tree(15, 12, 7)
def lamp(x, z): b(x, 1.4, z, .07, 1.4, .07, DARK, 0); b(x, 2.95, z, .2, .22, .2, 'FFE08A', 0); b(x, 3.22, z, .28, .05, .28, DARK, 0)
for x, z in ((-3.5, -8), (3.5, -8), (-14.6, -4.4), (14.6, -4.4), (-1.6, 10.6), (1.6, 5.4)): lamp(x, z)
b(0, .5, -23, 4, .5, .8, WOOD, 1); b(0, 1.04, -23, 4.1, .05, .9, WOOD2, 0)                                        # the bench you start at
b(-19, 1.5, 21, 2.4, 1.5, 2, STONE2, 1); b(-19, 3.3, 21, 2.8, .3, 2.4, DARK, 0); b(-19, 1, 18.95, .7, 1, .06, '1C1A18', 0); o(-19, 21, 3)      # two crypts
b(19, 1.5, 21, 2.4, 1.5, 2, STONE2, 1); b(19, 3.3, 21, 2.8, .3, 2.4, DARK, 0); b(19, 1, 18.95, .7, 1, .06, '1C1A18', 0); o(19, 21, 3)
for i, (x, z, hx, hz) in enumerate(((-12, -6, 1.6, .12), (12, -6, 1.6, .12), (0, 8, .12, 1.6))):       # the doors, while they are shut
    room(i + 1); b(x, 1.6, z, hx, 1.6, hz, WOOD)
    for k in (-1, 0, 1): b(x + k * hx * .62 * (hx > 1), 1.6, z + k * hz * .62 * (hz > 1), .12 if hx > 1 else .17, 1.6, .17 if hx > 1 else .12, WOOD2, 0)
    for y in (.7, 2.5): b(x, y, z, hx if hx > 1 else .18, .08, hz if hz > 1 else .18, DARK, 0)
    b(x, 1.6, z, .3, .3, .3, GOLD, 0, (0, 0, 45) if hx > 1 else (45, 0, 0))
save('zombies.txt', 'the graveyard')

# ---- the castle: a yard with a crystal to protect ----
shell(24, 24, 11, '7C8A5A', '8E8778', 5)
b(0, .06, -2, 3.2, .06, 21, 'B3A583', 0); b(0, .05, 4, 21, .05, 2.2, 'B3A583', 0)
for s in (1, -1):
    for k in range(-7, 8): b(k * 3.2, 5.35, s * 24.1, .8, .4, .4, 'A39C8C', 0); b(s * 24.1, 5.35, k * 3.2, .4, .4, .8, 'A39C8C', 0)
for x in (-22.6, 22.6):
    for z in (-22.6, 22.6): b(x, 3.6, z, 1.6, 3.6, 1.6, 'A39C8C', 1); b(x, 7.5, z, 1.9, .35, 1.9, '8E8778', 0); b(x, 8.6, z, .08, .9, .08, WOOD, 0); b(x + .55, 9.1, z, .5, .32, .03, RED if x > 0 else BLUE, 0)
for x, z in ((-12, 23.95), (0, 23.95), (12, 23.95)): b(x, 1.7, z, 1.6, 1.7, .1, DARK, 0); b(x, 3.55, z, 1.9, .2, .2, WOOD, 0)
for x in (-23.95, 23.95): b(x, 1.7, 6, .1, 1.7, 1.6, DARK, 0); b(x, 3.55, 6, .2, .2, 1.9, WOOD, 0)
b(0, .15, -11, 2.4, .15, 2.4, 'A39C8C', 1); b(0, .4, -11, 1.5, .12, 1.5, WHITE, 1); b(0, .56, -11, 1.1, .05, 1.1, GOLD, 0); m(0, 0, 0, 0, -11)
b(0, 2.6, -23.4, 5.5, 2.6, .6, 'A39C8C', 1); b(0, 1.5, -22.75, 1.3, 1.5, .08, WOOD, 0)
for x in (-4, 4): b(x, 3.2, -22.7, .5, 1.3, .04, RED, 0); b(x, 3.2, -22.66, .2, .5, .03, GOLD, 0)
for x, z in ((-7, 1), (7, 1), (-14, -7), (14, -7), (-13, 13), (13, 13)): b(x, .9, z, .8, .9, .8, 'A39C8C', 1); b(x, 1.95, z, .95, .15, .95, '8E8778', 0); b(x, 2.4, z, .28, .35, .28, 'FF9A2E', 0); o(x, z, 1.15)
for x, z in ((-18, -14), (18, -14), (-19, 1), (19, 1)): b(x, .5, z, .5, .5, .5, WOOD2, 1, (0, 15, 0)); b(x + 1.1, .4, z + .3, .4, .4, .4, WOOD, 1, (0, 40, 0)); o(x + .5, z, 1.2)
save('castle.txt', 'the castle')

# ---- the sports hall: 32 x 21 to each side ----
room(0)
b(0, -.5, 0, 32, .5, 21, '3F8F4E'); 
for s in (1, -1): b(0, 1.2, s * 21.25, 32.5, 1.2, .25, 'C9CFDA'); b(0, 7.2, s * 21.25, 32.5, 4.8, .25, '46536B'); b(s * 32.25, 1.2, 0, .25, 1.2, 21.5, 'C9CFDA'); b(s * 32.25, 7.2, 0, .25, 4.8, 21.5, '46536B'); b(0, 2.45, s * 20.95, 32, .08, .06, GOLD, 0)
b(0, 12.25, 0, 32.5, .25, 21.5, '2A3142')
for x in range(-24, 25, 12): b(x, 11.7, 0, .25, .25, 21, '56657E', 0); [b(x, 11.4, z, .9, .06, .4, 'FFF6D8', 0) for z in (-12, 0, 12)]
for s in (1, -1):
    for k in range(3): b(0, .3 + k * .45, s * (19.4 + k * .55), 18, .3 + k * .45 if k == 0 else .22, .3, ('8B93A3', '9AA3B4', 'AAB3C4')[k], 1)
room(1)                                                       # football
for s in (1, -1):
    b(s * 24.9, .02, 0, .06, .02, 13, WHITE, 0); b(0, .02, s * 13, 25, .02, .06, WHITE, 0); b(s * 21, .02, 0, .06, .02, 6, WHITE, 0); b(s * 23, .02, 6, 2, .02, .06, WHITE, 0); b(s * 23, .02, -6, 2, .02, .06, WHITE, 0)
    for z in (-3.6, 3.6): b(s * 25, 1.25, z, .09, 1.25, .09, WHITE, 1)
    b(s * 25, 2.5, 0, .09, .09, 3.7, WHITE, 1); b(s * 26.9, 1.25, 0, .06, 1.25, 3.7, 'DDE3EE', 1); b(s * 26, 2.5, 0, 1, .04, 3.7, 'DDE3EE', 1)
    for z in (-3.7, 3.7): b(s * 26, 1.25, z, 1, 1.25, .05, 'DDE3EE', 1)
    b(s * 28.5, 1, 9, .1, 1, 9.5, RED if s > 0 else BLUE, 1); b(s * 28.5, 1, -9, .1, 1, 9.5, RED if s > 0 else BLUE, 1)
b(0, .02, 0, .06, .02, 13, WHITE, 0)
for k in range(20): a = k * math.pi / 10; b(math.sin(a) * 4, .02, math.cos(a) * 4, .65, .02, .05, WHITE, 0, (0, math.degrees(a), 0))
room(2)                                                       # volleyball
b(0, .01, 0, 9.6, .01, 5.2, 'E2A55A', 0)
for s in (1, -1): b(s * 9, .045, 0, .05, .02, 4.5, WHITE, 0); b(0, .045, s * 4.5, 9, .02, .05, WHITE, 0); b(s * 3, .045, 0, .04, .02, 4.5, WHITE, 0); b(0, 1.25, s * 5, .08, 1.25, .08, 'C6CDD8', 1)
b(0, 1.72, 0, .03, .46, 5, 'E8EAF0', 1); b(0, 2.2, 0, .05, .05, 5, WHITE, 0); b(0, 1.24, 0, .04, .03, 5, WHITE, 0)
for k in range(-9, 10): b(0, 1.72, k * .5, .035, .46, .015, '9AA3B4', 0)
room(3)                                                       # bowling: one long lane along x
b(0, .01, 0, 12, .01, .75, 'D9A25F', 0)
for k in range(-2, 3): b(0, .042, k * .26, 12, .003, .01, 'B98243', 0)
for s in (1, -1): b(0, .02, s * 1, 12, .021, .22, '3A4254', 0); b(0, .2, s * 1.4, 12, .2, .14, 'D9A25F', 1)
b(-12.1, .03, 0, .06, .025, .8, RED, 0); b(13.6, 1.2, 0, .3, 1.2, 3, '2A3142', 1); b(13.2, 2.1, 0, .12, .5, 3, RED, 0); b(13.05, 2.1, 0, .02, .3, 2.6, GOLD, 0)
for k in range(5): b(-9.5 + k * .28, .05, 0 if k == 2 else (k - 2) * .12, .05, .004, .02, RED, 0)
b(-14.5, .45, 2.3, .9, .45, .35, '46536B', 1)
save('hall.txt', 'the sports hall')

# ---- the parkour: three ways over a sea of slime ----
shell(44, 26, 14, '4E2C7A', '2C3450', 9)
for s in (1, -1): b(0, 9.1, s * 26, 44, .15, .3, '56D6FF', 0); b(s * 44, 9.1, 0, .3, .15, 26, '56D6FF', 0)
for k in range(26): b(R.uniform(-42, 42), .03, R.uniform(-24, 24), R.uniform(.6, 2.2), .03, R.uniform(.6, 2.2), '6B3FA0', 0, (0, R.uniform(0, 90), 0))
def way(n, z, colour, dark, steps):                           # steps: how far to the next one, sideways, up, its half length and width, 1 = checkpoint
    x, y = -40, 1.2
    b(x, y / 2, z, 2.6, y / 2, 3, dark); b(x, y + .03, z, 2.4, .03, 2.8, colour, 0); m(n, 0, x, y, z); i = 1; edge = x + 2.6
    for gap, side, up, hx, hz, cp in steps:
        y += up; x = edge + gap + hx; edge = x + hx
        b(x, y - .2, z + side, hx, .2, hz, colour if not cp else 'F4F6FA'); b(x, (y - .4) / 2, z + side, min(hx, .22), (y - .4) / 2, min(hz, .22), dark, 1)
        if cp: b(x, y + .02, z + side, hx * .8, .02, hz * .8, GOLD, 0); m(n, i, x, y, z + side); i += 1
    print('way', n, 'ends at', round(edge, 1), 'height', round(y, 1), i - 1, 'checkpoints')
P = 1
way(1, 16, '7CE38B', '3E8F4E', [(1, 0, 0, 1.6, 1.3, 0), (1.1, 1, .2, 1.5, 1.2, 0), (1.2, -1, .2, 1.5, 1.2, 0), (1.2, 0, .3, 1.5, 1.4, P), (1.2, 1.6, .3, 1.4, 1.1, 0), (1.3, 0, .3, 1.4, 1.1, 0), (1.3, -1.6, 0, 1.4, 1.1, 0), (1.3, 0, .3, 1.7, 1.4, P),
    (.8, 0, 0, 3.6, .45, 0), (1, 0, .3, 1.4, 1.1, 0), (1.4, 1.2, .3, 1.3, 1, 0), (1.4, 0, 0, 1.6, 1.4, P), (1.4, -1.2, .3, 1.2, 1, 0), (1.4, .4, .3, 1.2, 1, 0), (1.5, 0, 0, 1.2, 1, 0), (1.4, 0, .3, 2.4, 2, P)])
way(2, 0, '6BC5FF', '2F6C9A', [(1.5, 0, .3, 1, .9, 0), (1.6, 1.4, .3, .9, .8, 0), (1.7, -.4, .3, .9, .8, 0), (1.6, -1.6, 0, .9, .8, 0), (1.6, 0, .3, 1.4, 1.2, P), (.7, 0, 0, 4, .22, 0), (1.6, 0, .3, .8, .7, 0), (1.8, 1.8, .3, .8, .7, 0), (1.8, 0, .3, 1.3, 1.1, P),
    (1.8, -1.6, .35, .7, .7, 0), (1.8, 0, .35, .7, .7, 0), (1.8, 1.6, 0, .7, .7, 0), (1.7, 0, -.4, 1.3, 1.1, P), (.7, .8, 0, 3, .16, 0), (.9, -.8, 0, 3, .16, 0), (1.8, 0, .4, .8, .7, 0), (1.9, 1, .35, .8, .7, 0), (1.8, 0, .3, 2.2, 1.8, P)])
way(3, -16, 'FF7A6B', '9A3A34', [(2, 0, .35, .6, .6, 0), (2.1, 1.6, .35, .55, .55, 0), (2.1, -.6, .35, .55, .55, 0), (2.2, -2, 0, .55, .55, 0), (2.1, 0, .4, 1.1, 1, P), (.8, 0, 0, 4.4, .12, 0), (2.1, .8, .4, .5, .5, 0), (2.2, -1, .4, .5, .5, 0), (2.2, 1, .4, .5, .5, 0), (2.1, 0, .3, 1.1, 1, P),
    (2.4, 0, -.6, .55, .55, 0), (2.4, 2, 0, .5, .5, 0), (2.3, 0, .4, .5, .5, 0), (2.3, -2, .4, .5, .5, 0), (2.2, 0, .3, 1, 1, P), (.8, 1, 0, 2.6, .1, 0), (1, -1, .3, 2.6, .1, 0), (2.4, 0, .35, .5, .5, 0), (2.3, 0, .3, 2, 1.8, P)])
save('parkour.txt', 'the parkour')

# ---- the lobby: a place to meet, with a shooting range and your trophies ----
shell(28, 22, 9, '8A6A48', 'B9A88C', 9)
b(0, 9.2, 0, 28, .1, 22, '4A3A2C', 0)
for x in range(-24, 25, 8): b(x, 8.8, 0, .22, .3, 22, WOOD, 0); [b(x, 8.3, z, .5, .1, .5, 'FFE9B0', 0) for z in (-14, -4, 6)]
for s in (1, -1): b(0, .3, s * 21.9, 28, .3, .06, WOOD, 0); b(s * 27.9, .3, 0, .06, .3, 22, WOOD, 0)
b(0, .04, -10, 9, .04, 6, '8E2F3A', 0); b(0, .07, -10, 8.4, .07, 5.4, 'B5434E', 0)
def sofa(x, z, t, c): a = math.radians(t); b(x, .35, z, 1.6, .3, .6, c, 1, (0, t, 0)); b(x - math.sin(a) * .55, .85, z - math.cos(a) * .55, 1.6, .5, .16, c, 1, (0, t, 0))
sofa(0, -14.4, 0, '3E5B8A'); sofa(0, -5.6, 180, '3E5B8A'); sofa(-7, -10, 90, '4E8B6A'); sofa(7, -10, 270, '4E8B6A')
b(0, .38, -10, 1.6, .05, 1, WOOD2, 1); b(0, .18, -10, .2, .18, .5, WOOD, 0)
b(20, 1.8, -8, 5, .02, 6, WOOD2, 0) if 0 else None
for i in range(10): z = -17 + i * 2.6; b(-26.6, .55, z, .7, .55, .7, WHITE, 1); b(-26.6, 1.13, z, .78, .04, .78, GOLD, 0); m(1, i, -26.6, 1.17, z)
b(-27.7, 3.6, -5.3, .05, .5, 12.6, '3A4254', 0); m(2, 0, -27.3, 3.6, -5.3)
b(3, .55, 5, 14.5, .55, .35, WOOD, 1); b(3, 1.13, 5, 14.7, .05, .5, WOOD2, 0)      # the counter of the range
for k in range(5): b(-10.5 + k * 6.75, 2.6, 5, .06, 2.6, .5, '56657E', 0)
b(3, .02, 13.4, 14.5, .02, 8.2, '4F5B46', 0); b(3, 4, 21.7, 14.5, 4, .1, '2A3142', 0)
for s in (1, -1): b(3 + s * 14.6, 2, 13.4, .1, 2, 8.4, '3A4254', 1)
for i, (x, y, z) in enumerate(((-9, 1.6, 11), (-3, 2.2, 13), (3, 1.5, 10.5), (9, 2.4, 13.5), (15, 1.6, 11.5), (-6, 3.4, 18), (0, 2.8, 19.5), (6, 3.6, 18.5), (12, 3, 19.5), (3, 4.8, 20.5))):
    b(x, y / 2, z + .1, .05, y / 2, .05, '9AA3B4', 0); m(0, i, x, y, z)
m(2, 1, 3, 6.6, 20.8)
for x, z in ((24, -18), (-20, -19), (24, 2)): b(x, .4, z, .5, .4, .5, 'B5603A', 1); b(x, 1.3, z, .5, .7, .5, '4E8B3A', 0, (0, 30, 0)); b(x, 2.1, z, .35, .5, .35, '6FB04E', 0, (0, 60, 0))
b(18, 2.6, -21.7, 6, 1.6, .06, '2A3142', 0); b(18, 2.6, -21.62, 5.8, 1.4, .04, '6BC5FF', 0); b(15, 1.9, -21.56, 1.6, .7, .03, '4E8B3A', 0); b(20.5, 1.8, -21.55, 2.6, .6, .03, '6FB04E', 0); b(21, 3.4, -21.55, .4, .4, .03, GOLD, 0)      # a picture on the wall
for q in [(0, 1.9, -21.5, 2.5, 1.9, 0.6), (-23, 0.45, 14, 1.1, 0.45, 0.66), (-23, 0.45, 17.5, 1.1, 0.45, 0.66), (-18, 0.45, 16, 1.1, 0.45, 0.66), (-13.6, 0.55, -20.8, 1, 0.55, 0.5), (14.1, 0.55, -20.8, 1, 0.55, 0.5)]: b(*q, 'none')      # the fire place, tables and barrels of the good look
save('lobby.txt', 'the lobby')
