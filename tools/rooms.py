# The arenas that came with 1.27: the colosseum, the paintball fort and the rooms of the dungeon. Writes colosseum.txt, fort.txt and dungeon.txt
# into the folder you name. The same way of writing as gym.txt; dungeon.txt also has "r n" (what follows is only in room n, 0 = in all)
# and "o x z r" (something round that monsters walk around).
import sys, math
L = []
def b(x, y, z, hx, hy, hz, c, solid=1, turn=(0, 0, 0), name='-'): L.append('b ' + ' '.join('%g' % round(v, 3) for v in (x, y, z, hx, hy, hz, *turn)) + f' {c} {solid} {name}')
def save(name, about):
    open(sys.argv[1] + '/' + name, 'w').write('# ' + about + '. b x y z  half sizes  turn  colour, @picture or none  1 = solid  name\n' + '\n'.join(L) + '\n'); print(name, sum(l[0] == 'b' for l in L), 'pieces'); L.clear()
RED, BLUE = 'D63C3A', '306CD6'

# ---- the colosseum: sand, a ring of pillars, and a hill in the middle. 30 x 30 m to each side, 16 high ----
b(0, -.5, 0, 30, .5, 30, 'E2C58F')
for a in range(20):                                           # the wall around it, and the seats behind
    t = a * 18; x, z = math.sin(math.radians(t)) * 29.2, math.cos(math.radians(t)) * 29.2
    b(x, 2.5, z, 4.8, 2.5, .6, 'C9B48C', 1, (0, t, 0)); b(x * 1.04, 5.4, z * 1.04, 5, .4, 1.2, 'B59C70', 0, (0, t, 0)); b(x * 1.09, 6.6, z * 1.09, 5.2, .4, 1.2, 'A88E62', 0, (0, t, 0))
    if a % 5 == 0: b(x * .985, 6.2, z * .985, .12, 1.2, .9, RED if x > -1 else BLUE, 0, (0, t, 0))
for s in (1, -1):
    b(0, 10.5, 30.25 * s, 30.5, 5.5, .25, 'none'); b(30.25 * s, 10.5, 0, .25, 5.5, 30.5, 'none')
    b(24 * s, .03, 0, 2.2, .02, 5, RED if s > 0 else BLUE, 0)                        # where each team starts
b(0, 16.25, 0, 30.5, .25, 30.5, 'none')
for a in range(8):
    t = a * 45 + 22.5; x, z = math.sin(math.radians(t)) * 17, math.cos(math.radians(t)) * 17
    b(x, 3.5, z, .8, 3.5, .8, 'D8C8A0', 1, (0, t, 0)); b(x, 7.2, z, 1.1, .25, 1.1, 'B59C70', 1, (0, t, 0)); b(x, .2, z, 1.1, .2, 1.1, 'B59C70', 1, (0, t, 0))
b(0, .5, 0, 4.4, .5, 4.4, 'C9B48C', 1, (0, 0, 0), 'hill'); b(0, .5, 0, 4.4, .5, 4.4, 'C9B48C', 1, (0, 45, 0)); b(0, 1.02, 0, 3.6, .03, 3.6, 'FFC83D', 0, (0, 45, 0)); b(0, 1.03, 0, 2.4, .03, 2.4, 'F2F4F8', 0)
for a in range(4):
    t = a * 90; x, z = math.sin(math.radians(t)) * 6.2, math.cos(math.radians(t)) * 6.2
    b(x, .43, z, 1.6, .1, 2.1, 'B59C70', 1, (-16 if a == 0 else 16 if a == 2 else 0, 0, 16 if a == 1 else -16 if a == 3 else 0))
for x, z, r in ((10, 9, 1), (-10, -9, 1), (9, -11, 1.2), (-9, 11, 1.2), (22, 14, .9), (-22, -14, .9), (21, -15, 1), (-21, 15, 1)):                    # broken stones to hide behind
    b(x, r * .7, z, r, r * .7, r * .8, '9A8F7A', 1, (0, x * 7, 0)); b(x + .5, r * 1.5, z - .2, r * .6, r * .4, r * .55, 'AFA48E', 1, (8, x * 11, 6))
save('colosseum.txt', 'the colosseum, for king of the hill and blade fights')

# ---- the paintball fort: a tower in the middle, two yards with walls and windows, trenches. The same size as the first paintball map ----
def both(x, y, z, hx, hy, hz, c, solid=1, turn=(0, 0, 0)):
    b(x, y, z, hx, hy, hz, c.replace('TEAM', RED), solid, turn); b(-x, y, -z, hx, hy, hz, c.replace('TEAM', BLUE), solid, (turn[0], turn[1] + 180, turn[2]))
b(0, -.5, 0, 40, .5, 26, '@p_ground')
for s in (1, -1): b(0, 4, 26.25 * s, 40.5, 4, .25, '@p_fence'); b(40.25 * s, 4, 0, .25, 4, 26.5, '@p_fence'); b(0, 11, 26.25 * s, 40.5, 3, .25, 'none'); b(40.25 * s, 11, 0, .25, 3, 26.5, 'none')
b(0, 14.25, 0, 40.5, .25, 26.5, 'none')
b(0, 2.6, 0, 3.4, .15, 3.4, 'B59C70'); b(0, 2.76, 0, 3.3, .02, 3.3, 'E2D2AE', 0)                      # the tower: a floor on four legs, low walls on top
for x in (-3, 3):
    for z in (-3, 3): b(x, 1.3, z, .4, 1.3, .4, '8A7450')
for s in (1, -1):
    b(0, 3.3, 3.3 * s, 3.4, .55, .12, '@p_wood'); b(3.3 * s, 3.3, 1.9, .12, .55, 1.5, '@p_wood'); b(3.3 * s, 3.3, -1.9, .12, .55, 1.5, '@p_wood')
    b(7.3 * s, 1.3, 0, 4.2, .12, 1.3, 'B59C70', 1, (0, 0, -18.5 * s))                                    # ramps up to it
    b(0, .8, 9 * s, 2.4, .8, .3, '8A7450'); b(0, .8, 16 * s, .3, .8, 2.4, '8A7450')
both(27, 1.6, 9.5, .25, 1.6, 4.5, 'C9B48C'); both(27, 1.6, -9.5, .25, 1.6, 4.5, 'C9B48C'); both(27, 2.85, 0, .25, .35, 5, 'C9B48C')             # the yard wall with a gate
both(27, 3.26, 0, .32, .06, 14.2, 'TEAM', 0)
for z in (-18, 18): both(23, 1.1, z, 3, 1.1, .25, '@p_wood'); both(23, 2.26, z, 3.06, .06, .3, 'TEAM', 0)
both(32, 1.5, 12, 2.6, .12, 2.6, 'B59C70'); both(32, .75, 12, .3, .75, .3, '8A7450'); both(35.2, .72, 12, .9, .1, 2.2, 'B59C70', 1, (0, 0, 40)); both(32, 2.1, 9.5, 2.6, .5, .12, '@p_wood')    # a stand to shoot from
both(32, 1.5, -12, 2.6, .12, 2.6, 'B59C70'); both(32, .75, -12, .3, .75, .3, '8A7450'); both(35.2, .72, -12, .9, .1, 2.2, 'B59C70', 1, (0, 0, 40)); both(32, 2.1, -9.5, 2.6, .5, .12, '@p_wood')
for x, z, t in ((18, 5, 20), (18, -6, -15), (12.5, 14, 0), (12.5, -15, 90), (20, 21, 45), (8, 21.5, 0), (15, -22, 10)):
    both(x, .75, z, .75, .75, .75, '@p_crate', 1, (0, t, 0))
both(13.2, 1.95, 14.2, .45, .45, .45, '@p_crate', 1, (0, 30, 0)); both(18.3, 1.95, 5.2, .45, .45, .45, '@p_crate', 1, (0, -20, 0))
for z in (-11, 0, 11): both(9.5, .55, z, .25, .55, 2.6, '7C828E')                                       # low stone walls: trenches
both(36.5, .03, 0, 1.6, .02, 11, 'TEAM', 0)
save('fort.txt', 'the paintball fort')

# ---- the dungeon: one hall, 24 x 24 m to each side and 11 high, and what stands in it in each of the six rooms ----
def o(x, z, r): L.append(f'o {x:g} {z:g} {r:g}')
def room(n): L.append(f'r {n}')
STONE, DARK, FLOOR, TILE = '5A5E6A', '3A3D48', '4A4E5A', '565B68'
room(0)
b(0, -.5, 0, 24, .5, 24, FLOOR); b(0, 11.25, 0, 24.5, .25, 24.5, '2A2C34')
for s in (1, -1): b(0, 5.5, 24.25 * s, 24.5, 5.5, .25, DARK); b(24.25 * s, 5.5, 0, .25, 5.5, 24.5, DARK)
for i in range(-3, 4): b(i * 6.5, .01, 0, .06, .01, 24, TILE, 0); b(0, .01, i * 6.5, 24, .01, .06, TILE, 0)
for x in (-12, 0, 12): b(x, 2.2, 23.95, 1.9, 2.2, .1, '14151A', 0); b(x, 4.6, 23.9, 2.3, .25, .16, STONE, 0); b(x - 2.1, 2.2, 23.9, .22, 2.2, .16, STONE, 0); b(x + 2.1, 2.2, 23.9, .22, 2.2, .16, STONE, 0)      # the gates monsters come from
for s in (1, -1): b(23.95 * s, 2.2, 6, .1, 2.2, 1.9, '14151A', 0); b(23.9 * s, 4.6, 6, .16, .25, 2.3, STONE, 0)
b(0, 2.4, -23.95, 1.7, 2.4, .1, '6B4A2E', 0); b(0, .1, -19, 2.5, .1, 2.5, '3FB868', 0)                # the door you came through, and where you start
for x in (-18, -6, 6, 18):                                    # torches
    for s in (1, -1): b(x, 3.4, 23.85 * s, .1, .35, .1, '6B4A2E', 0); b(x, 3.9, 23.8 * s, .16, .18, .16, 'FF9A2E', 0); b(23.85 * s, 3.4, x, .1, .35, .1, '6B4A2E', 0); b(23.8 * s, 3.9, x, .16, .18, .16, 'FF9A2E', 0)
room(1)                                                       # the guard hall: pillars and a carpet
b(0, .04, 0, 2.2, .04, 22, '8E2422', 0); b(0, .07, 0, 1.8, .07, 22, 'B5302E', 0)       # each layer well above the one below, or they flicker
for x in (-10, 10):
    for z in (-11, 0, 11): b(x, 5.5, z, 1, 5.5, 1, STONE); b(x, .4, z, 1.35, .4, 1.35, '6E7280'); b(x, 10.6, z, 1.35, .4, 1.35, '6E7280', 0); o(x, z, 1.9)
room(2)                                                       # the crypt: stone coffins and two low walls
for x in (-12, -4, 4, 12):
    for z in (-6, 8): b(x, .55, z, .9, .55, 1.9, '6E7280'); b(x, 1.16, z, 1, .08, 2, '8A8E9A', 0); b(x, 1.26, z, .12, .03, .9, 'C6CDD8', 0); b(x, 1.26, z + .35, .45, .03, .12, 'C6CDD8', 0); o(x, z - .9, 1.3); o(x, z + .9, 1.3)
for x in (-17, 17): b(x, .9, -14, 3, .9, .35, STONE); o(x - 2, -14, 1.2); o(x, -14, 1.2); o(x + 2, -14, 1.2)
room(3)                                                       # the throne room of the Goblin Chief
b(0, .25, 19, 5, .25, 3.5, '6E7280'); b(0, .52, 19, 4.6, .03, 3.1, '8E2422', 0); b(0, 1.6, 21.5, 1.3, 1.1, .5, 'B59C70'); b(0, 3.3, 21.9, 1.3, 1.7, .2, 'B59C70'); b(0, 5.2, 21.9, .5, .5, .22, 'FFC83D', 0); o(0, 21.5, 2)
b(0, .04, 2, 2.2, .04, 15, '8E2422', 0)
for x in (-15, 15):
    for z in (-12, 12): b(x, .6, z, .7, .6, .7, '3A3D48'); b(x, 1.3, z, .9, .12, .9, '6E7280'); b(x, 1.6, z, .5, .2, .5, 'FF9A2E', 0); b(x, 1.95, z, .25, .2, .25, 'FFD23D', 0); o(x, z, 1.5)
for x in (-8, 8): b(x, 4.5, 23.8, 1.2, 2.5, .06, 'B5302E', 0); b(x, 4.5, 23.75, .5, .5, .06, 'FFC83D', 0)
room(4)                                                       # the armoury: stacks of crates and racks
for x, z, t in ((-14, -4, 10), (-15.3, -2.3, -20), (14, 6, 30), (15.4, 4.2, 5), (-6, 13, 45), (7, -9, -30), (0, 4, 15)):
    b(x, .8, z, .8, .8, .8, '@p_crate', 1, (0, t, 0)); o(x, z, 1.4)
for x, z in ((-14.6, -3.2), (14.7, 5.1), (0, 4)): b(x, 2.1, z, .5, .5, .5, '@p_crate', 1, (0, 33, 0))
for s in (1, -1):
    b(21.5 * s, 1.4, -8, .3, 1.4, 4, '6B4A2E'); b(21.1 * s, 2.2, -8, .06, .05, 3.6, 'C6CDD8', 0); b(21.1 * s, 1.4, -8, .06, .05, 3.6, 'C6CDD8', 0)
    for k in range(-3, 4): b(21 * s, 1.8, -8 + k, .03, .8, .05, '8A94A6', 0, (0, 0, 8 * s))
room(5)                                                       # the bone pit: broken walls in a ring, and heaps of bones
for a in range(8):
    if a % 2 == 0: continue
    t = a * 45; x, z = math.sin(math.radians(t)) * 11, math.cos(math.radians(t)) * 11
    b(x, 1, z, 3.4, 1, .45, STONE, 1, (0, t, 0)); b(x + .4, 2.3, z, 1.6, .35, .45, '6E7280', 1, (0, t, 0))
    for k in (-1, 0, 1): o(x + math.cos(math.radians(t)) * k * 2.2, z - math.sin(math.radians(t)) * k * 2.2, 1.2)
for x, z in ((0, 0), (-16, 15), (17, -13), (15, 16), (-17, -15)):
    b(x, .25, z, 1.3, .25, 1.3, 'D9D2BE', 0, (0, 30, 0)); b(x + .3, .5, z - .2, .8, .2, .8, 'EDE8DA', 0, (0, 60, 0))
    for k in range(5): b(x + math.sin(k * 1.3) * 1.2, .08, z + math.cos(k * 1.3) * 1.2, .5, .05, .06, 'F8F4E8', 0, (0, k * 50, 0))
b(0, .04, 0, 7, .04, 7, '3A3D48', 0, (0, 45, 0))
room(6)                                                       # the hall of the Bone Knight: four great pillars and banners
for x in (-13, 13):
    for z in (-10, 12): b(x, 5.5, z, 1.5, 5.5, 1.5, '6E7280'); b(x, .5, z, 2, .5, 2, STONE); b(x, 6, z - 1.56 if z < 0 else z + 1.56, .9, 2.2, .04, '306CD6', 0); o(x, z, 2.7)
b(0, .03, 0, 9, .03, 9, '2A2C34', 0); b(0, .06, 0, 8.4, .06, 8.4, FLOOR, 0); b(0, .09, 0, 5, .09, .3, 'C6CDD8', 0); b(0, .09, 0, .3, .09, 5, 'C6CDD8', 0)
for x in (-18, 18): b(x, 4.5, 23.8, 1.2, 2.5, .06, '306CD6', 0)
save('dungeon.txt', 'the dungeon')
