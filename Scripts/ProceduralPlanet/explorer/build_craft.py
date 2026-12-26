"""Boat, plane and hybrid ship with their cockpits (D9, D10, A9), and their propellers. Sizes in cm, X forward, pivot on the
ground (the boat: on its keel). Seats and propellers are placed as in PlanetFleet::Fit, the controls as in PlanetRider::Hold.
Run with UnrealEditor-Cmd -run=pythonscript."""
import math
import os
import sys
import unreal
# Meshes are deleted and made again: an open map would lose its boat, plane and ship, and be saved without them (2026-12-25).
_level = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
assert not any(isinstance(a, unreal.ProceduralPlanet) for a in (_level.get_all_level_actors() if _level else [])), 'run it as a commandlet, without the map'
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() else unreal.SystemLibrary.get_project_directory() + 'Scripts/ProceduralPlanet/explorer')
from craft_kit import *


def lerp(table, x):
    """Values at x from rows (x, value, value...): a smooth curve through them that never overshoots (monotone cubic)."""
    if x <= table[0][0] or x >= table[-1][0]:
        return list((table[0] if x <= table[0][0] else table[-1])[1:])
    k = next(i for i in range(len(table) - 1) if x <= table[i + 1][0])
    out = []
    for c in range(1, len(table[0])):
        slope = [(q[c] - p[c]) / (q[0] - p[0]) for p, q in zip(table, table[1:])]

        def tangent(i):
            if i == 0 or i == len(slope):
                return slope[0 if i == 0 else -1]
            u, v = slope[i - 1], slope[i]
            return 0.0 if u * v <= 0 else 2 * u * v / (u + v)
        p, q = table[k], table[k + 1]
        h = q[0] - p[0]
        t = (x - p[0]) / h
        out.append((2 * t ** 3 - 3 * t * t + 1) * p[c] + (t ** 3 - 2 * t * t + t) * h * tangent(k)
                   + (3 * t * t - 2 * t ** 3) * q[c] + (t ** 3 - t * t) * h * tangent(k + 1))
    return out


# ---------------------------------------------------------------- propellers: the axis is X
p = Builder()
p.loft(WHITE, [oval(x, 0, 0, r, r) for x, r in ((-8, 17), (0, 17), (10, 15), (20, 10.5), (28, 5), (31, 0.6))])
for s in (-1, 1):
    blade = []
    for i in range(10):
        r = 12 + 88 * i / 9
        turn = math.radians(52 - 36 * i / 9)
        chord = (15 + 7 * math.sin(math.pi * min(1, i / 6.5))) * (1.0 if i < 9 else 0.6)
        ring = []
        for x, _, h in foil(chord * 0.4, 0, 0, chord, 0.13 * 15):
            ring.append((x * math.sin(turn) + h * math.cos(turn), s * (x * math.cos(turn) - h * math.sin(turn)), s * r))
        blade.append(ring)
    p.loft(DARK, blade[:9])
    p.loft(ACCENT, blade[8:])
p.save('SM_Propeller')

p = Builder()
p.ball(METAL, (0, 0, 0), 5.0, scale=(1.8, 1, 1))
for i in range(3):
    a = 120.0 * i
    p.box(METAL, (0, -9 * math.sin(math.radians(a)), 9 * math.cos(math.radians(a))), (2.0, 9, 13), bevel=0.8, roll=a)
p.save('SM_Outboard')

p = Builder()
p.ball(METAL, (2, 0, 0), 8.0, scale=(1.6, 1, 1))
for i in range(11):
    a = 360.0 / 11 * i
    p.box(METAL, (0, -18 * math.sin(math.radians(a)), 18 * math.cos(math.radians(a))), (1.4, 8.5, 25), bevel=0.4, roll=a, yaw=0)
p.save('SM_Fan')

# ---------------------------------------------------------------- boat: 6 m open runabout
b = Builder()
# x, half beam, height of the rail, of the keel, half width of the well
LINES = [(-272, 98, 74, 10, 84), (-120, 108, 74, 2, 93), (40, 108, 78, 0, 92), (130, 96, 84, 4, 78), (215, 66, 91, 18, 40), (275, 34, 96, 40, 12), (312, 5, 100, 74, 2)]


def hull(x, well):
    beam, rail, keel, inside = lerp(LINES, x)
    chine = keel + (rail - keel) * 0.34
    side = [(beam, rail), (beam * 0.985, (rail + chine) / 2), (beam * 0.9, chine), (beam * 0.87, chine - 3), (beam * 0.45, (chine - 3 + keel) / 2 - 1), (0, keel)]
    ring = [(x, y, z) for y, z in side] + [(x, -y, z) for y, z in reversed(side[:-1])]
    floor = 50 if well else rail + 1.5
    edge = inside if well else beam * 0.9
    ring += [(x, -edge, rail + 1), (x, -edge + 3, floor), (x, 0, floor), (x, edge - 3, floor), (x, edge, rail + 1)]
    return ring


stations = [-272, -262] + [-250 + 20 * i for i in range(20)]
b.loft(WHITE, [hull(-272, False), hull(-262, False), hull(-260, True)] + [hull(x, True) for x in range(-240, 121, 20)]
       + [hull(124, True), hull(126, False)] + [hull(x, False) for x in range(134, 310, 8)] + [hull(312, False)])
both(lambda s: b.pipe(ORANGE, [(x, s * (lerp(LINES, x)[0] + 0.6), lerp(LINES, x)[1] - 4) for x in list(range(-270, 121, 30)) + list(range(130, 311, 9))], 3.0))
b.box(SEAT, (-70, 0, 51.2), (330, 150, 2), bevel=0)                     # floor mat
# Console with its wheel, dials and screen.
b.box(WHITE, (40, 0, 78), (44, 74, 72), bevel=7)
b.box(DARK, (24, 0, 114), (26, 66, 5), bevel=2, pitch=-28.0)
both(lambda s: b.tube(METAL, (21, 18 * s, 117), (19.4, 18 * s, 120), 5.2))
b.box(METAL, (27, 0, 119), (11, 18, 1), bevel=0.3, pitch=-28.0)
b.tube(METAL, (16, 0, 116), (30, 0, 108), 2.0)
b.box(DARK, (34, 34, 106), (14, 8, 8), bevel=2)                          # throttle box
helm = Builder()
helm.ring(DARK, (0, 0, 0), 16.0, 1.5)
helm.ball(METAL, (0, 0, 0), 3.4, scale=(1, 1, 0.6))
for a in (0, 120, 240):
    helm.tube(METAL, (0, 0, 0), (15 * math.cos(math.radians(a)), 15 * math.sin(math.radians(a)), 0), 0.9)
unreal.GeometryScript_MeshTransforms.transform_mesh(helm.mesh, unreal.Transform(unreal.Vector(0, 0, 0), unreal.Rotator(roll=0, pitch=60, yaw=0), unreal.Vector(1, 1, 1)))
helm.save('SM_BoatHelm')
lever = Builder()
lever.tube(DARK, (34, 34, 108), (34, 35, 125), 1.6)
lever.ball(RED, (34, 35, 127), 3.2)
lever.save('SM_Lever', pivot=(34, 34, 108))
# Windscreen: three panes in a tube frame.
b.box(GLASS, (66, 0, 133), (0.8, 78, 46), bevel=0, pitch=24.0)
both(lambda s: b.box(GLASS, (54, 46 * s, 131), (34, 0.8, 42), bevel=0, yaw=-28.0 * s))
both(lambda s: b.pipe(METAL, [(76, 40 * s, 92), (56, 39 * s, 155), (36, 52 * s, 149), (40, 54 * s, 84)], 1.5))
b.tube(METAL, (56, -39, 155), (56, 39, 155), 1.5)
# Helm seat, bench at the stern, cushions at the bow.
b.box(SEAT, (-30, 0, 81), (44, 62, 14), bevel=5)
b.box(SEAT, (-56, 0, 106), (11, 62, 44), bevel=5, pitch=10.0)
b.box(WHITE, (-32, 0, 62), (38, 52, 28), bevel=4)
b.box(WHITE, (-196, 0, 50), (56, 150, 32), bevel=4)
b.box(SEAT, (-194, 0, 70), (54, 146, 11), bevel=4)
b.box(SEAT, (-226, 0, 90), (12, 146, 36), bevel=4, pitch=10.0)
both(lambda s: b.box(SEAT, (96, 46 * s, 66), (50, 30, 10), bevel=3))
both(lambda s: b.box(WHITE, (96, 46 * s, 48), (50, 30, 28), bevel=3))
# Rails, cleats, lamps, anchor.
both(lambda s: b.pipe(METAL, [(136, 88 * s, 86), (150, 86 * s, 108), (220, 62 * s, 116), (276, 34 * s, 122), (306, 0, 124)], 1.3))
for x in (180, 246):
    both(lambda s: b.tube(METAL, (x, (lerp(LINES, x)[0] - 6) * s, 88), (x, (lerp(LINES, x)[0] - 7) * s, 112 if x < 200 else 118), 1.1))
for x in (-230, 60):
    both(lambda s: b.box(METAL, (x, 101 * s, 79), (16, 3, 3), bevel=1))
b.ball(RED, (300, -8, 103), 3.0)
b.ball(LAMP, (300, 8, 103), 3.0)
b.tube(METAL, (-252, 60, 76), (-252, 60, 176), 1.2)
b.ball(LAMP, (-252, 60, 178), 3.4)
# Outboard: bracket, cowl, leg, cavitation plate; the screw is a part of its own.
b.box(METAL, (-276, 0, 66), (12, 34, 40), bevel=3)
motor = Builder()
motor.tube(METAL, (-282, 0, 44), (-282, 0, 82), 5.0)
motor.loft(DARK, [oval(-296, 0, z, hy, 1, 2.0) and [(-296 + hx * math.cos(a), hy * math.sin(a), z) for a in [2 * math.pi * k / 32 for k in range(32)]]
              for z, hx, hy in ((78, 18, 13), (84, 24, 18), (108, 27, 20), (126, 24, 18), (134, 15, 11), (136, 3, 3))])
motor.tube(ORANGE, (-322, 0, 112), (-321.5, 0, 112), 9.0)
motor.box(DARK, (-294, 0, 44), (20, 9, 76), bevel=3)
motor.box(DARK, (-304, 0, 22), (44, 24, 2), bevel=0.6)
motor.loft(DARK, [oval(x, 0, 6, r, r) for x, r in ((-306, 4.5), (-298, 6), (-284, 5.5), (-274, 1))])
motor.box(DARK, (-290, 0, -4), (16, 2, 18), bevel=0.6)
motor.save('SM_BoatMotor', pivot=(-282, 0, 60))
b.save('SM_Boat', [((-10, 0, 40), (540, 200, 76))])

# ---------------------------------------------------------------- plane: high wing bush plane, 9.8 m span
b = Builder()
NOSE = [(96, 120, 54, 47, 4.0), (150, 121, 50, 43, 3.4), (200, 123, 42, 37, 2.8), (226, 124, 32, 29, 2.3), (236, 124, 24, 22, 2.0)]
b.loft(WHITE, [oval(x, 0, *lerp(NOSE, x)[:3], lerp(NOSE, x)[3]) for x in (96, 110, 130, 150, 170, 190, 205, 218, 226, 232, 236)])
TAIL = [(-400, 170, 7, 13, 2.0), (-260, 160, 25, 30, 2.4), (-160, 150, 42, 49, 3.0), (-94, 141, 54, 67, 4.0)]
b.loft(WHITE, [oval(x, 0, *lerp(TAIL, x)[:3], lerp(TAIL, x)[3]) for x in (-94, -110, -135, -160, -190, -225, -260, -300, -340, -375, -400)])
# The cabin: floor, sides up to the windows, posts, roof.
b.box(WHITE, (1, 0, 76), (196, 104, 5), bevel=1)
b.side(WHITE, [(-96, 75), (98, 75), (98, 146), (60, 142), (-96, 142)], 52.5, 3)
b.box(ORANGE, (1, 55.8, 128), (194, 0.8, 10), bevel=0)
# The pilot's side around the door, which opens on its front edge.
b.side(WHITE, [(-96, 75), (-22, 75), (-22, 142), (-96, 142)], -55.5, 3)
b.side(WHITE, [(54, 75), (98, 75), (98, 146), (60, 142), (54, 142)], -55.5, 3)
b.side(WHITE, [(-22, 75), (54, 75), (54, 82), (-22, 82)], -55.5, 3)
b.box(ORANGE, (-59, -55.8, 128), (74, 0.8, 10), bevel=0)
b.box(ORANGE, (76, -55.8, 128), (44, 0.8, 10), bevel=0)
door = Builder()
door.side(WHITE, [(-21, 83), (53, 83), (53, 142), (-21, 142)], -55.5, 3)
door.box(ORANGE, (16, -55.8, 128), (74, 0.8, 10), bevel=0)
door.box(METAL, (-13, -56.4, 118), (10, 1.5, 3), bevel=0.5)
door.box(GLASS, (16, -54, 174), (72, 0.8, 62), bevel=0)
door.pipe(WHITE, [(-20, -54, 142), (-20, -54, 204), (52, -54, 204), (52, -54, 142)], 1.2, sides=8)
door.save('SM_PlaneDoor', pivot=(54, -55, 130))
both(lambda s: b.tube(WHITE, (98, 52 * s, 145), (56, 52 * s, 206), 2.4))
both(lambda s: b.tube(WHITE, (-22, 54 * s, 142), (-22, 54 * s, 206), 2.2))
b.box(WHITE, (-20, 0, 207), (156, 110, 5), bevel=2)
b.box(GLASS, (77, 0, 175.5), (0.8, 102, 74), bevel=0, pitch=34.5)
b.box(GLASS, (17, 54, 174), (76, 0.8, 62), bevel=0)
both(lambda s: b.side(GLASS, [(55, 206), (96, 146), (56, 143)], 54 * s - 0.4, 0.8))
both(lambda s: b.box(GLASS, (-58, 54 * s, 174), (70, 0.8, 62), bevel=0))
# Dashboard with its dials, two yokes, pedals, four seats.
b.box(DARK, (84, 0, 136), (24, 100, 26), bevel=4)
for y in (-38, -27, -16, 6, 20, 34):
    for z in (131, 143):
        b.tube(METAL, (72.6, y, z), (71.4, y, z), 4.4)
        b.tube(DARK, (71.8, y, z), (71.0, y, z), 3.7)
for y in (-27, 27):
    b.tube(DARK, (74, y, 124), (56, y, 128), 1.6)
    both(lambda s: b.box(METAL, (86, y + 10 * s, 88), (3, 8, 12), bevel=0.8, pitch=-25.0))
    b.box(SEAT, (8, y, 95), (46, 42, 13), bevel=4)
    b.box(SEAT, (-18, y, 122), (11, 42, 52), bevel=4, pitch=10.0)
    b.box(DARK, (8, y, 83), (34, 30, 12), bevel=2)
b.box(SEAT, (-68, 0, 92), (40, 94, 14), bevel=4)
both(lambda s: b.tube(RED, (70, 4 * s, 120), (64, 4 * s, 121), 1.8))               # throttle and mixture
# Wings: the tips swept up, ailerons and flaps marked, struts.
HINGE = 0.78                                                              # flaps and ailerons: the last part of the chord
wing = lambda y, start=0.0, end=1.0: piece(92 - 0.012 * abs(y), y, 214 + 0.022 * abs(y), 152 - 0.055 * abs(y), 20 - 0.012 * abs(y), start, end)
b.loft(WHITE, [wing(-430), wing(-427)] + [wing(y, end=HINGE) for y in (-426.5, -300, -150, -58)] + [wing(-57), wing(0), wing(57)]
       + [wing(y, end=HINGE) for y in (58, 150, 300, 426.5)] + [wing(427), wing(430)])
for s, side in ((-1, 'L'), (1, 'R')):
    for name, paint_, span in (('SM_Flap', WHITE, (60, 120, 190, 254)), ('SM_Aileron', ORANGE, (257, 310, 370, 425))):
        part = Builder()
        part.loft(paint_, [wing(s * y, start=HINGE + 0.006) for y in span])
        part.save(name + side, pivot=(-26.6, 0, 214))
yoke = Builder()
yoke.box(DARK, (0, 0, 0), (3, 20, 4), bevel=1.2)
both(lambda s: yoke.box(DARK, (-1, 11 * s, 4), (3.4, 4, 13), bevel=1.4))
yoke.tube(DARK, (8, 0, -1.5), (0, 0, 0), 1.8)
yoke.save('SM_PlaneYoke')
tip = [(430, 1.0, 0), (462, 0.93, 3), (484, 0.72, 8), (496, 0.36, 14)]
both(lambda s: b.loft(ORANGE, [[(x if k == 0 else 80 - (80 - x) * k2, y, z + up) for x, y, z in foil(87, s * at, 223.5, 128, 15)] for at, k2, up in tip for k in (1,)]))
both(lambda s: b.tube(METAL, (61, 54 * s, 79), (57, 252 * s, 217), 3.6))          # one strut a side, ahead of the door
b.ball(RED, (40, -497, 238), 3.2)
b.ball(LAMP, (40, 497, 238), 3.2)
# Tail.
# Elevators turn about x = -374, the rudder about a line that leans back.
share = lambda y: (374 - 330 - 0.16 * abs(y)) / (78 - 0.16 * abs(y))
stab = lambda y, start=0.0, end=1.0: piece(-330 - 0.16 * abs(y), y, 172, 78 - 0.16 * abs(y), 8, start, end)
b.loft(WHITE, [stab(y, end=share(y)) for y in (-158, -80, 0, 80, 158)])
part = Builder()
both(lambda s: part.loft(ORANGE, [stab(s * y, start=share(y) + 0.01) for y in (9, 60, 110, 158)]))
part.tube(METAL, (-374, -9, 172), (-374, 9, 172), 1.0)
part.save('SM_Elevator', pivot=(-374, 0, 172))
lean = lambda z: -378.7 - 0.344 * (z - 236)
fin = lambda z: (-300 - 0.62 * (z - 176), 104 - 0.5 * (z - 176))
cut = lambda z: (fin(z)[0] - lean(z)) / fin(z)[1]
b.loft(WHITE, [piece(fin(z)[0], 0, z, fin(z)[1], 8, 0.0, cut(z), upright=True) for z in (174, 210, 250, 285, 298)])
part = Builder()
part.loft(ORANGE, [piece(fin(z)[0], 0, z, fin(z)[1], 8, cut(z) + 0.01, 1.0, upright=True) for z in (190, 220, 250, 285, 297)])
part.save('SM_Rudder', pivot=(-378.7, 0, 236))
b.ball(RED, (-404, 0, 296), 3.0)
# Landing gear with fat tyres, tail wheel, exhausts, air intakes, lamp, aerial, step.
both(lambda s: b.pipe(METAL, [(66, 46 * s, 78), (64, 88 * s, 50), (62, 104 * s, 34)], 4.2))
part = Builder()
part.ring(DARK, (0, 0, 0), 20.0, 13.0, roll=90.0)
part.tube(METAL, (0, -9.5, 0), (0, 9.5, 0), 11.0)
for i in range(5):
    a = 2 * math.pi * i / 5
    both(lambda s: part.tube(DARK, (7 * math.cos(a), 9.6 * s, 7 * math.sin(a)), (7 * math.cos(a), 10.1 * s, 7 * math.sin(a)), 2.0))
part.save('SM_PlaneWheel')
b.tube(METAL, (-352, 0, 58), (-350, 0, 160), 2.2)
part = Builder()
part.ring(DARK, (-372, 0, 12), 7.5, 4.5, roll=90.0)
part.pipe(METAL, [(-372, 6, 12), (-362, 6, 32), (-352, 0, 58)], 1.6)
part.pipe(METAL, [(-372, -6, 12), (-362, -6, 32), (-352, 0, 58)], 1.6)
part.save('SM_TailWheel', pivot=(-352, 0, 60))
both(lambda s: b.pipe(DARK, [(176, 26 * s, 90), (168, 28 * s, 76), (150, 28 * s, 70)], 3.6))
both(lambda s: b.box(DARK, (235.5, 13 * s, 112), (3, 13, 9), bevel=1.5))
b.box(DARK, (212, 0, 92), (20, 26, 6), bevel=2)
b.ball(LAMP, (234, 0, 104), 5.0)
b.tube(DARK, (-40, 0, 216), (-60, 0, 252), 0.6, sides=6)
both(lambda s: b.box(METAL, (20, 62 * s, 62), (18, 14, 2), bevel=0.6))
b.save('SM_Plane', [((0, 0, 125), (460, 108, 110)), ((20, 0, 216), (140, 960, 16)), ((62, 0, 35), (64, 240, 66)), ((-300, 0, 160), (180, 50, 60))])

# ---------------------------------------------------------------- hybrid: from the road to orbit
b = Builder()
# x, middle, half width, half height, roundness
FORM = [(-292, 84, 44, 22, 2.6), (-230, 80, 76, 34, 3.0), (-120, 74, 98, 42, 3.2), (0, 70, 100, 40, 3.2), (120, 66, 86, 34, 2.9), (220, 62, 58, 24, 2.5), (290, 58, 26, 12, 2.2), (312, 57, 6, 4, 2.0)]
WELL, FLOOR = 38.0, 44.0


def form(x, open_=False):
    ring = []
    z, hy, hz, square = lerp(FORM, x)
    for px, y, pz in oval(x, 0, z, hy, hz, square, 96):
        if open_ and pz > z and abs(y) < WELL + 3:
            pz = FLOOR
            y = math.copysign(min(abs(y), WELL), y)
        ring.append((px, y, pz))
    return ring


b.loft(HULL, [form(x) for x in (-292, -270, -240, -200, -160, -120, -80, -62)] + [form(x, True) for x in (-60, -40, 0, 40, 80, 104)]
       + [form(x) for x in (106, 130, 160, 190, 220, 250, 275, 292, 304, 312)])
# Cockpit: seat, armrests, dashboard, the desk of the buttons, the emitter of the hologram (PlanetCockpit). The rest moves: build_cockpit.py.
b.box(SEAT, (0, 0, 56), (48, 48, 12), bevel=5)
b.box(SEAT, (-30, 0, 88), (13, 48, 62), bevel=5, pitch=14.0)
b.box(SEAT, (-41, 0, 124), (10, 26, 16), bevel=4, pitch=14.0)
both(lambda s: b.box(DARK, (14, 30 * s, 76), (58, 11, 10), bevel=3))
b.box(DARK, (86, 0, 92), (26, 74, 22), bevel=5, pitch=-14.0)
b.box(DARK, (64, 0, 97.2), (13, 62, 4), bevel=1.2, pitch=25.0)
both(lambda s: b.box(DARK, (67, 29 * s, 90), (6, 3, 14), bevel=0.8))
b.tube(METAL, (82, 0, 101), (82, 0, 104.6), 9.0, end=7.5, sides=40)
b.ring(LAMP, (82, 0, 104.6), 6.4, 0.35)
b.box(METAL, (34, -27, 81.4), (13, 5, 1.2), bevel=0.4)      # slot of the throttle
# Canopy: glass over the well, two hoops, a dark sill.
glaze = Builder()
canopy = [(-70, 16, 30), (-52, 34, 50), (-20, 42, 60), (20, 43, 60), (60, 40, 48), (95, 33, 30), (122, 18, 12)]
arc = lambda x, hy, hz, out=0.0: [(x, (hy + out) * math.cos(math.pi * k / 24), 104 - 0.06 * x + (hz + out) * math.sin(math.pi * k / 24)) for k in range(25)]
for (x0, y0, z0), (x1, y1, z1) in zip(canopy, canopy[1:]):
    r0, r1 = arc(x0, y0, z0), arc(x1, y1, z1)
    inner0, inner1 = arc(x0, y0, z0, -0.6), arc(x1, y1, z1, -0.6)
    glaze.loft(GLASS, [r0 + inner0[::-1], r1 + inner1[::-1]])
for x, hy, hz in (canopy[1], canopy[4]):
    glaze.pipe(DARK, arc(x, hy, hz), 1.6, sides=8)
both(lambda s: glaze.pipe(DARK, [(x, hy * s, 104 - 0.06 * x) for x, hy, _ in canopy], 2.4, sides=10))
glaze.save('SM_HybridCanopy', pivot=(-68, 0, 112))
# Stub wings to the two ducted engines.
both(lambda s: b.loft(HULL, [foil(20 - 0.35 * (abs(y) - 70), s * y, 78, 170 - 0.35 * (abs(y) - 70), 17 - 0.04 * (abs(y) - 70)) for y in (70, 110, 150, 163)]))
both(lambda s: b.tube(METAL, (-30, 150 * s, 84), (-30, 172 * s, 84), 7.0))      # trunnions of the engines
both(lambda s: b.loft(ORANGE, [foil(-5, s * y, 84.8, 26, 1.2) for y in (104, 150)]))


# One engine, drawn about its trunnion: it swings from flight to hover.
part = Builder()
outer = [(40, 32), (34, 37), (6, 40), (-30, 38.5), (-60, 28)]
inner = [(-60, 26), (-30, 31), (6, 32), (34, 31)]
part.loft(HULL, [oval(x, 0, 0, r, r) for x, r in outer + inner], loop=True)
part.loft(METAL, [oval(x, 0, 0, r, r) for x, r in ((12, 7), (0, 12), (-30, 14), (-52, 9), (-70, 1.5))])
for a in (0, 90, 180, 270):
    part.box(DARK, (-34, -21 * math.sin(math.radians(a)), 21 * math.cos(math.radians(a))), (22, 1.6, 20), bevel=0.4, roll=a)
part.ring(LAMP, (-58, 0, 0), 21.0, 1.4, pitch=90.0)
part.ring(ORANGE, (26, 0, 0), 38.0, 1.2, pitch=90.0)
part.save('SM_Nacelle')
part = Builder()
part.pipe(METAL, [(0, 0, 0), (5, 0, -26), (5, 0, -42)], 3.0)
part.tube(METAL, (0, 0, -6), (14, 0, -26), 1.6)
part.tube(DARK, (5, 0, -48), (5, 0, -42), 11.0)
part.save('SM_HybridLeg')
# Main nozzle, twin fins, lights, lift jets under the belly, short legs.
b.loft(DARK, [oval(x, 0, 84, a, c, 2.6) for x, a, c in ((-284, 40, 19), (-306, 37, 17), (-306, 32, 13), (-286, 30, 11))])
b.box(LAMP, (-288, 0, 84), (2, 54, 14), bevel=0.5)
for s in (-1, 1):
    b.loft(HULL, [foil(-150 - 0.75 * h, s * (62 + 0.34 * h), 100 + h, 118 - 0.5 * h, 9, upright=True) for h in (0, 35, 70, 96)])
    b.loft(ORANGE, [foil(-222 - 0.75 * (h - 96), s * (94.6 + 0.34 * (h - 96)), 100 + h, 70 - 0.5 * (h - 96), 8.6, upright=True) for h in (96, 104, 110)])
    b.box(LAMP, (286, 17 * s, 60), (14, 14, 4), bevel=1.5, yaw=26.0 * s)
    b.ball(RED if s < 0 else LAMP, (-40, 247 * s, 78), 3.0)
    b.box(DARK, (40, 101 * s, 74), (120, 4, 8), bevel=1.5)
    for x in (-150, 130):
        b.tube(DARK, (x + 44, 34 * s, 46), (x + 44, 34 * s, 32), 15.0, end=18.0)
        b.tube(LAMP, (x + 44, 34 * s, 32.5), (x + 44, 34 * s, 31.6), 13.0)
b.save('SM_Hybrid', [((0, 0, 72), (560, 190, 70)), ((-100, 0, 78), (200, 480, 66)), ((10, 0, 130), (140, 76, 56))])
unreal.log('CRAFT done')
