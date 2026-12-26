"""Meshes of the fleet (D10): bicycle, motorbike, town car, helicopter and submarine with a simple interior, their wheels and
propellers. Sizes in cm, X forward, pivot on the ground between the axles (the submarine: in its middle). The places of the seats,
wheels and propellers are those of Source/UnrealMCPTest/PlanetFleet.cpp. Run with UnrealEditor-Cmd -run=pythonscript."""
import math
import os
import sys
import unreal
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() else unreal.SystemLibrary.get_project_directory() + 'Scripts/ProceduralPlanet/explorer')
from craft_kit import *

# ---------------------------------------------------------------- wheels: the axle is Y
w = Builder()
w.ring(DARK, (0, 0, 0), 32.0, 2.0, roll=90.0)
w.ring(METAL, (0, 0, 0), 29.5, 1.0, roll=90.0)
w.tube(METAL, (0, -5, 0), (0, 5, 0), 2.4)
for i in range(16):
    a = math.pi * 2 * i / 16
    w.tube(METAL, (2 * math.cos(a), 3 if i % 2 else -3, 2 * math.sin(a)), (29.5 * math.cos(a), 0, 29.5 * math.sin(a)), 0.25, sides=6)
w.save('SM_WheelBicycle')

w = Builder()
w.ring(DARK, (0, 0, 0), 26.5, 6.5, roll=90.0)
w.ring(METAL, (0, 0, 0), 20.5, 2.2, roll=90.0)
w.tube(METAL, (0, -9, 0), (0, 9, 0), 5.0)
w.tube(METAL, (0, 8, 0), (0, 8.8, 0), 14.0)
for i in range(6):
    a = math.pi * 2 * i / 6
    w.tube(ACCENT, (4 * math.cos(a), 0, 4 * math.sin(a)), (20.5 * math.cos(a), 0, 20.5 * math.sin(a)), 1.8, sides=10)
w.save('SM_WheelMotorbike')

w = Builder()
w.ring(DARK, (0, -4, 0), 24.0, 8.0, roll=90.0)
w.ring(DARK, (0, 4, 0), 24.0, 8.0, roll=90.0)
w.tube(DARK, (0, -9, 0), (0, 9, 0), 22.0)
both(lambda s: w.tube(METAL, (0, 8 * s, 0), (0, 9.8 * s, 0), 18.5))
both(lambda s: w.tube(DARK, (0, 9 * s, 0), (0, 11 * s, 0), 4.5))
for i in range(5):
    a = math.pi * 2 * i / 5
    both(lambda s: w.tube(DARK, (11 * math.cos(a), 9.6 * s, 11 * math.sin(a)), (11 * math.cos(a), 10.2 * s, 11 * math.sin(a)), 3.4))
w.save('SM_WheelCar')

# ---------------------------------------------------------------- propellers: the axis is the one given in PlanetFleet
r = Builder()
r.tube(METAL, (0, 0, -14), (0, 0, 8), 9.0)
for i in range(4):
    r.box(DARK, (235 * math.cos(math.pi / 2 * i), 235 * math.sin(math.pi / 2 * i), 0), (470, 24, 2.4), bevel=0.6, yaw=90.0 * i, roll=5.0)
r.save('SM_RotorMain')

r = Builder()
r.ball(METAL, (0, 0, 0), 7.0)
for i in range(4):
    a = 90.0 * i
    r.box(DARK, (34 * math.cos(math.radians(a)), 0, 34 * math.sin(math.radians(a))), (60, 2.0, 11), bevel=0.5, pitch=a)
r.save('SM_RotorTail')

r = Builder()
r.ball(METAL, (0, 0, 0), 9.0)
for i in range(5):
    a = 72.0 * i
    r.box(ACCENT, (0, -30 * math.sin(math.radians(a)), 30 * math.cos(math.radians(a))), (3.0, 20, 52), bevel=0.8, roll=a)
r.save('SM_Screw')

# ---------------------------------------------------------------- cranks and pedals: turn with the road, the rider's feet on them
w = Builder()
w.tube(METAL, (0, 5, 0), (0, 5.8, 0), 9.5, sides=32)
w.tube(METAL, (0, 8, 0), (10, 8, -14), 1.0)
w.tube(METAL, (0, -8, 0), (-10, -8, 14), 1.0)
w.box(DARK, (10, 14, -14), (9, 10, 2.2), bevel=0.6)
w.box(DARK, (-10, -14, 14), (9, 10, 2.2), bevel=0.6)
w.save('SM_Crank')

# ---------------------------------------------------------------- bicycle
b = Builder()
rear, front, pedal, saddle, top, low = (-52, 34), (54, 34), (-6, 30), (-24, 88), (37, 90), (40, 76)
P = lambda p, y=0.0: (p[0], y, p[1])
b.tube(BODY, P(pedal), P(saddle), 1.8)
b.tube(BODY, P((-21, 80)), P(top), 1.8)
b.tube(BODY, P(pedal), P(low), 2.1)
b.tube(BODY, P((41, 73)), P((35, 95)), 2.2)
both(lambda s: b.tube(BODY, P(pedal, 3 * s), P(rear, 6 * s), 1.1))
both(lambda s: b.tube(BODY, P((-20, 78), 2 * s), P(rear, 6 * s), 1.0))
b.tube(METAL, P(saddle), P((-26, 94)), 1.3)
b.box(SEAT, (-30, 0, 96), (16, 17, 5), bevel=1.4)
b.box(SEAT, (-16, 0, 96), (18, 7, 4), bevel=1.2)
b.tube(METAL, P(pedal, -8), P(pedal, 8), 2.2)
b.tube(DARK, (-6, 5.4, 39), (-52, 5.4, 37), 0.5, sides=6)
b.tube(DARK, (-6, 5.4, 21), (-52, 5.4, 31), 0.5, sides=6)
b.ball(RED, (-26, 0, 84), 2.2)
b.save('SM_Bicycle', [((0, 0, 72), (120, 22, 70))])

# Fork and handlebar, about the head tube; the stand.
b = Builder()
both(lambda s: b.tube(METAL, P((41, 73), 4 * s), P(front, 6 * s), 1.3))
b.tube(METAL, P((41, 73), -5), P((41, 73), 5), 1.8)
b.tube(METAL, P((35.5, 93)), P((32, 106)), 1.4)
b.tube(METAL, (32, -22, 106), (32, 22, 106), 1.3)
both(lambda s: b.tube(METAL, (32, 22 * s, 106), (20, 31 * s, 108), 1.3))
both(lambda s: b.tube(DARK, (25, 27 * s, 107.2), (14, 34 * s, 109), 1.9))
both(lambda s: b.tube(METAL, (27, 26 * s, 105), (19, 33 * s, 104), 0.5, sides=6))     # brake levers
b.tube(METAL, (36, 0, 94), (45, 0, 89), 0.7, sides=6)
b.ball(LAMP, (46, 0, 88), 3.2)
b.save('SM_BikeFork', pivot=(38, 0, 84))
b = Builder()
b.tube(METAL, (-14, -6, 28), (-18, -24, 4), 0.9)
b.tube(DARK, (-18, -24, 4), (-21, -25, 3.4), 1.2)
b.save('SM_BikeStand', pivot=(-14, -6, 28))

# ---------------------------------------------------------------- motorbike
b = Builder()
b.tube(DARK, (-70, 0, 60), (-30, 0, 74), 3.0)
b.tube(DARK, (-20, 0, 30), (40, 0, 88), 3.4)
b.box(METAL, (2, 0, 42), (42, 30, 32), bevel=4)
both(lambda s: b.tube(METAL, (4, 12 * s, 48), (16, 20 * s, 66), 8.5))
for k in range(5):
    both(lambda s: b.tube(DARK, (4 + 2.4 * k, (12 + 1.6 * k) * s, 48 + 3.6 * k), (4.8 + 2.4 * k, (12.5 + 1.6 * k) * s, 49.2 + 3.6 * k), 10.0))
b.ball(BODY, (16, 0, 86), 20.0, scale=(1.5, 0.82, 0.78))
b.box(SEAT, (-26, 0, 82), (46, 25, 9), bevel=3.5)
b.box(SEAT, (-58, 0, 88), (30, 20, 8), bevel=3, pitch=-8.0)
b.box(BODY, (-72, 0, 84), (34, 15, 9), bevel=3, pitch=-14.0)
b.box(RED, (-89, 0, 88), (3, 12, 4), bevel=0.8)
b.tube(DARK, (50, 0, 78), (44, 0, 94), 3.4)                  # head tube
fork = Builder()
both(lambda s: fork.tube(METAL, (74, 10 * s, 33), (61, 9.5 * s, 64.5), 3.4))
both(lambda s: fork.tube(METAL, (61, 9.5 * s, 64.5), (46, 9 * s, 101), 2.4))
fork.box(METAL, (50, 0, 92), (10, 24, 4), bevel=1)
fork.box(METAL, (55, 0, 79), (9, 24, 4), bevel=1)
fork.tube(METAL, (44, -18, 102), (44, 18, 102), 1.5)
both(lambda s: fork.tube(METAL, (44, 18 * s, 102), (34, 34 * s, 104), 1.5))
both(lambda s: fork.tube(DARK, (37, 30 * s, 103.4), (29, 42 * s, 105), 2.2))
both(lambda s: fork.tube(METAL, (40, 29 * s, 101), (32, 41 * s, 101.5), 0.6, sides=6))
both(lambda s: fork.tube(METAL, (42, 24 * s, 103), (46, 32 * s, 118), 0.5, sides=6))
both(lambda s: fork.box(DARK, (46, 33 * s, 120), (2.5, 11, 7), bevel=0.8))
fork.box(DARK, (52, 0, 106), (4, 18, 10), bevel=1, pitch=-30.0)
fork.tube(DARK, (52, 0, 92), (62, 0, 90), 3.0)
fork.ball(DARK, (62, 0, 90), 11.0)
fork.ball(LAMP, (65, 0, 90), 9.5)
fork.box(BODY, (74, 0, 68), (46, 13, 2.5), bevel=1, pitch=-6.0)
fork.save('SM_MotoFork', pivot=(49, 0, 92))
both(lambda s: b.tube(METAL, (-72, 10 * s, 33), (-18, 11 * s, 38), 2.4))
both(lambda s: b.tube(DARK, (-62, 12 * s, 42), (-50, 12 * s, 76), 2.0))
b.tube(METAL, (12, 16, 30), (-30, 18, 27), 3.2)
b.tube(METAL, (-30, 18, 27), (-84, 19, 40), 4.6)
both(lambda s: b.tube(DARK, (-14, 14 * s, 28), (-14, 27 * s, 28), 1.6))
b.save('SM_Motorbike', [((-4, 0, 72), (170, 34, 70))])
b = Builder()
b.tube(METAL, (-16, -16, 30), (-20, -34, 5.4), 1.4)
b.box(DARK, (-21, -35, 5.0), (8, 6, 1.6), bevel=0.4)
b.save('SM_MotoStand', pivot=(-16, -16, 30))

# ---------------------------------------------------------------- town car
b = Builder()


def arch(x, r=39.0, n=9):
    return [(x + r * math.cos(math.pi * k / (n - 1)), 30 + r * math.sin(math.pi * k / (n - 1))) for k in range(n)]


lower = [(-196, 34), (-196, 80), (-188, 92), (196 - 130, 92), (150, 84), (190, 72), (196, 34)] + arch(128) + arch(-128)
b.side(BODY, lower, 75, 6)
# The driver's side in three pieces around the door.
b.side(BODY, [(-196, 34), (-196, 80), (-188, 92), (-35, 92), (-35, 34)] + arch(-128), -81, 6)
b.side(BODY, [(53, 34), (53, 92), (66, 92), (150, 84), (190, 72), (196, 34)] + arch(128), -81, 6)
b.side(BODY, [(-35, 34), (-35, 40), (53, 40), (53, 34)], -81, 6)
door = Builder()
door.side(BODY, [(-34, 41), (-34, 92), (52, 92), (52, 41)], -81, 5)
door.box(DARK, (9, -74.5, 68), (80, 2.5, 44), bevel=1)
door.box(DARK, (6, -71.5, 72), (40, 6, 5), bevel=1.5)
door.box(METAL, (-24, -82, 84), (13, 2, 3), bevel=0.7)
door.box(GLASS, (1, -69, 119), (68, 0.8, 54), bevel=0, roll=14.5)
door.save('SM_CarDoor', pivot=(52, -77, 60))
b.box(DARK, (0, 0, 27), (380, 130, 6))
b.box(BODY, (126, 0, 84), (128, 150, 4), pitch=-6.0)          # bonnet
b.box(BODY, (193, 0, 52), (8, 152, 40), bevel=3)              # nose
b.box(DARK, (197, 0, 46), (3, 90, 16))
b.box(BODY, (-194, 0, 62), (8, 152, 58), bevel=3)             # tail
b.box(BODY, (-166, 0, 92), (56, 150, 4))
both(lambda s: b.box(LAMP, (197, 58 * s, 60), (4, 28, 11), bevel=1.2))
both(lambda s: b.box(RED, (-198, 60 * s, 78), (3, 26, 10), bevel=1.0))
b.box(BODY, (-40, 0, 146), (150, 124, 4), bevel=1.6)          # roof
both(lambda s: b.tube(BODY, (72, 72 * s, 92), (34, 61 * s, 146), 3.0))
both(lambda s: b.tube(BODY, (-36, 76 * s, 92), (-36, 62 * s, 146), 3.0))
both(lambda s: b.tube(BODY, (-148, 72 * s, 92), (-114, 61 * s, 146), 3.4))
b.box(GLASS, (53, 0, 119), (66, 132, 0.8), bevel=0, pitch=-55.0)
b.box(GLASS, (-131, 0, 119), (63, 132, 0.8), bevel=0, pitch=58.0)
b.box(GLASS, (-38, 69, 119), (150, 0.8, 54), bevel=0, roll=-14.5)
b.box(GLASS, (-75, -69, 119), (74, 0.8, 54), bevel=0, roll=14.5)
both(lambda s: b.box(BODY, (66, 88 * s, 98), (9, 17, 11), bevel=3))
# Inside: dashboard, wheel, seats, floor.
b.box(DARK, (62, 0, 84), (30, 146, 20), bevel=5)
b.box(METAL, (47, -36, 92), (2, 34, 9), bevel=0.6, pitch=-20.0)
b.box(METAL, (46.5, 4, 84), (2, 26, 12), bevel=0.6)
b.tube(DARK, (37, -36, 84.6), (54, -36, 78), 2.4)
both(lambda s: seat(b, -22, 36 * s, 42))
b.box(SEAT, (-98, 0, 48), (50, 126, 14), bevel=4)
b.box(SEAT, (-128, 0, 76), (13, 126, 58), bevel=4, pitch=14.0)
b.box(DARK, (4, 0, 42), (70, 12, 16), bevel=3)
b.tube(METAL, (20, 0, 50), (16, 0, 62), 1.2)
helm = Builder()
helm.ring(DARK, (0, 0, 0), 17.0, 1.6)
helm.ball(DARK, (0, 0, -1), 5.0, scale=(1, 1, 0.5))
for a in (0, 180, 270):
    helm.box(DARK, (8.5 * math.sin(math.radians(a)) * -1, 8.5 * math.cos(math.radians(a)), -0.5), (3.4, 15, 1.4), bevel=0.5, yaw=-a)
tilt = unreal.Transform(unreal.Vector(0, 0, 0), unreal.Rotator(roll=0, pitch=65, yaw=0), unreal.Vector(1, 1, 1))
unreal.GeometryScript_MeshTransforms.transform_mesh(helm.mesh, tilt)
helm.save('SM_CarHelm')
b.save('SM_TownCar', [((0, 0, 66), (390, 152, 52)), ((-40, 0, 120), (190, 130, 54))])

# ---------------------------------------------------------------- helicopter
b = Builder()
b.ball(GLASS, (78, 0, 132), 100.0, scale=(1.12, 0.86, 0.88))
b.box(BODY, (20, 0, 62), (230, 112, 14), bevel=5)             # floor
b.ball(BODY, (-62, 0, 140), 82.0, scale=(1.05, 0.92, 0.98))   # engine housing
b.tube(BODY, (-110, 0, 165), (-560, 0, 205), 34.0, end=11.0)
b.box(BODY, (-572, 0, 232), (44, 5, 112), bevel=1.6, pitch=-18.0)
b.box(ACCENT, (-505, 0, 200), (36, 130, 4), bevel=1.4)
b.tube(METAL, (0, 0, 190), (0, 0, 288), 6.5)
b.box(BODY, (-25, 0, 212), (110, 46, 36), bevel=10)
b.tube(METAL, (-560, 0, 218), (-560, 22, 218), 4.0)
both(lambda s: b.tube(METAL, (-100, 92 * s, 5), (130, 92 * s, 5), 4.0))
both(lambda s: b.tube(METAL, (130, 92 * s, 5), (158, 92 * s, 18), 4.0))
for x in (-62, 84):
    both(lambda s: b.tube(METAL, (x, 92 * s, 6), (x, 46 * s, 60), 3.0))
b.box(ACCENT, (20, 0, 72), (232, 4, 5))
both(lambda s: seat(b, 70, 38 * s, 88, 44.0))
b.box(DARK, (140, 0, 92), (26, 60, 46), bevel=6, pitch=-12.0)
b.box(METAL, (127, 0, 104), (2, 46, 18), bevel=0.6, pitch=-12.0)
both(lambda s: b.tube(DARK, (102, 38 * s, 64), (102, 38 * s, 71), 4.0))
both(lambda s: b.box(METAL, (150, (38 * s) + 10, 74), (4, 9, 12), bevel=1))
b.ball(LAMP, (138, 0, 58), 8.0)
part = Builder()
part.tube(DARK, (0, 0, 0), (-3, 0, 30), 1.5)
part.box(DARK, (-3.6, 0, 35), (4.2, 3.6, 12), bevel=1.4, pitch=6.0)
part.ball(RED, (-4.2, 0, 41), 1.3)
part.save('SM_Stick')
part = Builder()
part.tube(METAL, (52, -64, 84), (76, -64, 92), 1.5)
part.tube(DARK, (74, -64, 91.3), (90, -64, 96.6), 2.2)
part.save('SM_Collective', pivot=(52, -64, 84))
b.save('SM_Helicopter', [((0, 0, 138), (330, 160, 150)), ((-360, 0, 190), (400, 40, 50))])

# ---------------------------------------------------------------- submarine
b = Builder()
b.ball(GLASS, (110, 0, 0), 100.0)
b.tube(ACCENT, (40, 0, 0), (-170, 0, 0), 104.0, sides=40)
b.ball(ACCENT, (-170, 0, 0), 104.0, scale=(1.05, 1, 1))
b.ring(METAL, (44, 0, 0), 103.0, 7.0, pitch=90.0)
b.tube(ACCENT, (-40, 0, 92), (-40, 0, 140), 40.0, sides=32)   # hatch
b.ring(METAL, (-40, 0, 140), 38.0, 4.0)
b.box(DARK, (-80, 0, 104), (200, 60, 5), bevel=1.5)
both(lambda s: b.tube(DARK, (70, 118 * s, -70), (-220, 118 * s, -70), 24.0))
both(lambda s: b.ball(DARK, (70, 118 * s, -70), 24.0))
both(lambda s: b.tube(METAL, (-30, 96 * s, -40), (-30, 112 * s, -62), 5.0))
part = Builder()
both(lambda s: part.box(ACCENT, (-238, 82 * s, 0), (50, 66, 5), bevel=1.6))
part.tube(METAL, (-222, -100, 0), (-222, 100, 0), 2.4)
part.save('SM_SubPlanes', pivot=(-222, 0, 0))
part = Builder()
both(lambda s: part.box(ACCENT, (-238, 0, 82 * s), (50, 5, 66), bevel=1.6))
part.tube(METAL, (-222, 0, -100), (-222, 0, 100), 2.4)
part.save('SM_SubRudder', pivot=(-222, 0, 0))
part = Builder()
part.tube(ACCENT, (-40, 0, 141), (-40, 0, 145), 36.0, sides=32)
part.ring(METAL, (-40, 0, 148), 11.0, 1.4)
part.box(METAL, (-78, 0, 142), (8, 20, 3), bevel=0.8)
part.save('SM_SubHatch', pivot=(-80, 0, 142))
b.ring(METAL, (-292, 0, 0), 66.0, 4.5, pitch=90.0)
both(lambda s: b.tube(METAL, (-240, 60 * s, 0), (-292, 66 * s, 0), 3.0))
b.tube(METAL, (-272, 0, 0), (-292, 0, 0), 7.0)
both(lambda s: b.ball(LAMP, (80, 92 * s, 62), 11.0))
both(lambda s: b.ball(DARK, (74, 92 * s, 62), 12.5))
# Inside the sphere: floor, seat, console.
b.box(DARK, (108, 0, -74), (110, 110, 5), bevel=1.5)
b.box(DARK, (95, 0, -62), (30, 34, 22), bevel=3)
seat(b, 105, 0, -42, 44.0)
b.box(DARK, (164, 0, -46), (20, 74, 34), bevel=5, pitch=-20.0)
b.box(METAL, (153, 0, -34), (2, 56, 14), bevel=0.6, pitch=-20.0)
both(lambda s: b.tube(DARK, (128, 30 * s, -72), (128, 30 * s, -58), 4.0))
b.save('SM_Submarine', [((0, 0, 0), (410, 190, 190))])
unreal.log('FLEET done')
