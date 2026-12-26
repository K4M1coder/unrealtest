"""Create an isolated spherical relief prototype from a Terrain Designer heightmap.

The 5 km square is projected around the north pole using an azimuthal
equidistant mapping. Fade its boundary to sea level to avoid a join in the
closed mesh; reserve a small flat clearing at the player start. This is a
prototype only: it does not change the level or collision setup.
"""
import math
from array import array
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2] / 'Intermediate'
HEIGHT = ROOT / 'NewTerrainDesignerGraphAsset_Height.r16'
OUT = ROOT / 'planet_terrain_designer_cap_seamfixed.obj'
SIZE = 2017
RADIUS_METERS = 3000.0
MAP_WIDTH_METERS = 5000.0
HEIGHT_METERS = 800.0
SUBDIVISIONS = 7

data = array('H')
with HEIGHT.open('rb') as f:
    data.fromfile(f, SIZE * SIZE)
if len(data) != SIZE * SIZE:
    raise ValueError('Unexpected heightmap dimensions')

def smooth(a, b, x):
    t = max(0.0, min(1.0, (x-a)/(b-a)))
    return t*t*(3-2*t)

def sample(u, v):
    px = max(0.0, min(SIZE-1.0, u*(SIZE-1)))
    py = max(0.0, min(SIZE-1.0, v*(SIZE-1)))
    ix, iy = int(px), int(py)
    jx, jy = min(ix+1, SIZE-1), min(iy+1, SIZE-1)
    fx, fy = px-ix, py-iy
    top = data[iy*SIZE+ix]*(1-fx) + data[iy*SIZE+jx]*fx
    bottom = data[jy*SIZE+ix]*(1-fx) + data[jy*SIZE+jx]*fx
    return (top*(1-fy)+bottom*fy)/65535.0

phi = (1+math.sqrt(5))/2
vertices = [(-1,phi,0),(1,phi,0),(-1,-phi,0),(1,-phi,0),
            (0,-1,phi),(0,1,phi),(0,-1,-phi),(0,1,-phi),
            (phi,0,-1),(phi,0,1),(-phi,0,-1),(-phi,0,1)]
faces = [(0,11,5),(0,5,1),(0,1,7),(0,7,10),(0,10,11),
         (1,5,9),(5,11,4),(11,10,2),(10,7,6),(7,1,8),
         (3,9,4),(3,4,2),(3,2,6),(3,6,8),(3,8,9),
         (4,9,5),(2,4,11),(6,2,10),(8,6,7),(9,8,1)]
def unit(v):
    k = math.sqrt(sum(x*x for x in v))
    return tuple(x/k for x in v)
vertices = [unit(v) for v in vertices]
for _ in range(SUBDIVISIONS):
    cache = {}
    def midpoint(a, b):
        key = (min(a,b), max(a,b))
        if key not in cache:
            cache[key] = len(vertices)
            vertices.append(unit(tuple((x+y)*.5 for x,y in zip(vertices[a],vertices[b]))))
        return cache[key]
    new_faces = []
    for a,b,c in faces:
        ab,bc,ca = midpoint(a,b),midpoint(b,c),midpoint(c,a)
        new_faces.extend(((a,ab,ca),(b,bc,ab),(c,ca,bc),(ab,bc,ca)))
    faces = new_faces

with OUT.open('w', encoding='ascii', newline='\n') as f:
    f.write('# Closed relief globe, Terrain Designer azimuthal cap\n')
    for x,y,z in vertices:
        # UE OBJ importer reflects Y. The mapping is expressed in UE axes.
        ux,uy = x,-y
        theta = math.acos(max(-1.0, min(1.0, z)))
        s = math.sin(theta)
        factor = theta/s if abs(s)>1e-8 else (1.0 if z>0 else 1e9)
        east,north = ux*factor,uy*factor
        u = .5 + east*RADIUS_METERS/MAP_WIDTH_METERS
        v = .5 + north*RADIUS_METERS/MAP_WIDTH_METERS
        boundary = max(abs(u-.5),abs(v-.5))*2
        edge_fade = (1-smooth(.70,1.0,boundary)) if z>0 else 0.0
        clearing = smooth(.025,.10,theta)
        h = sample(u,v)*HEIGHT_METERS*edge_fade*clearing
        local_radius = 50.0 + h/60.0  # Actor scale 6000: 60 m per local unit.
        f.write(f'v {local_radius*x:.7f} {local_radius*y:.7f} {local_radius*z:.7f}\n')
    uv = [(math.atan2(y,x)/(2*math.pi)+.5,
           math.acos(max(-1.0,min(1.0,z)))/math.pi) for x,y,z in vertices]
    # Split texture coordinates at the longitude seam. Geometry stays shared,
    # but a face crossing 0/1 must interpolate over the short wrapped interval.
    shifted = {}
    for a,b,c in faces:
        face = (a,b,c)
        if max(uv[i][0] for i in face)-min(uv[i][0] for i in face) > .5:
            for i in face:
                if uv[i][0] < .5 and i not in shifted:
                    shifted[i] = len(uv)
                    uv.append((uv[i][0]+1.0,uv[i][1]))
    pole_uv = {}
    for face_number, face in enumerate(faces):
        crosses = max(uv[i][0] for i in face)-min(uv[i][0] for i in face) > .5
        values = [uv[shifted[i] if crosses and uv[i][0] < .5 else i][0] for i in face]
        for k, i in enumerate(face):
            if abs(vertices[i][2]) > 1.0-1e-10:
                # Longitude is undefined at a pole; choose the mean of this
                # face's neighbouring longitudes to avoid a texture wedge.
                neighbours = [values[j] for j in range(3) if j != k]
                pole_uv[(face_number,i)] = len(uv)
                uv.append((sum(neighbours)/2, uv[i][1]))
    for u,v in uv:
        f.write(f'vt {u:.7f} {v:.7f}\n')
    f.write('s 1\n')
    for face_number, (a,b,c) in enumerate(faces):
        face = (a,b,c)
        crosses = max(uv[i][0] for i in face)-min(uv[i][0] for i in face) > .5
        uv_indices = [pole_uv.get((face_number,i), shifted[i] if crosses and uv[i][0] < .5 else i) for i in face]
        f.write('f '+' '.join(f'{i+1}/{j+1}' for i,j in zip(face,uv_indices))+'\n')
print(f'{OUT}: {len(vertices)} vertices, {len(faces)} triangles')
