"""Build a global relief test from the existing seam-fixed globe generator.

This writes a separate OBJ; it does not change the playable level. Heights are
continuous 3-D value noise so there is no longitude seam in the geometry.
"""
from pathlib import Path

root = Path(__file__).parent
source = (root / 'planet_terrain_designer_sphere.py').read_text(encoding='utf-8')
source = source.replace('planet_terrain_designer_cap_seamfixed.obj',
                        'planet_terrain_designer_global_wide_clearing.obj')
# A 3 km globe exaggerates an 800 m mountain chain to more than a quarter of
# its radius. Keep this visual experiment within a more plausible proportion.
source = source.replace('HEIGHT_METERS = 800.0', 'HEIGHT_METERS = 240.0')
source = source.replace('clearing = smooth(.025,.10,theta)', 'clearing = smooth(.025,.35,theta)')
anchor = 'phi = (1+math.sqrt(5))/2\n'
noise = '''def lattice(ix, iy, iz, seed):
    n = (ix*73856093 ^ iy*19349663 ^ iz*83492791 ^ seed*2654435761) & 0xffffffff
    n = ((n ^ (n >> 16))*2246822519) & 0xffffffff
    n = ((n ^ (n >> 13))*3266489917) & 0xffffffff
    return ((n ^ (n >> 16)) & 0xffffffff)/4294967295.0

def noise3(x, y, z, frequency, seed):
    x, y, z = x*frequency, y*frequency, z*frequency
    ix, iy, iz = math.floor(x), math.floor(y), math.floor(z)
    tx, ty, tz = x-ix, y-iy, z-iz
    tx, ty, tz = (t*t*(3-2*t) for t in (tx, ty, tz))
    def lerp(a,b,t): return a+(b-a)*t
    a = lerp(lattice(ix,iy,iz,seed), lattice(ix+1,iy,iz,seed), tx)
    b = lerp(lattice(ix,iy+1,iz,seed), lattice(ix+1,iy+1,iz,seed), tx)
    c = lerp(lattice(ix,iy,iz+1,seed), lattice(ix+1,iy,iz+1,seed), tx)
    d = lerp(lattice(ix,iy+1,iz+1,seed), lattice(ix+1,iy+1,iz+1,seed), tx)
    return lerp(lerp(a,b,ty), lerp(c,d,ty), tz)

def global_height(x,y,z):
    # Broad continent boundaries, with smaller, spatially coherent variation.
    continent = (0.72*noise3(x,y,z,2.4,11) + 0.28*noise3(x,y,z,5.1,17))
    land = smooth(.32,.68,continent)
    hills = noise3(x,y,z,10.0,23)
    detail = noise3(x,y,z,25.0,29)
    ridges = 1.0-abs(2.0*noise3(x,y,z,7.0,31)-1.0)
    mountain = smooth(.42,.96,ridges) * smooth(.38,.72,continent)
    return -60.0*(1.0-land) + land*(12.0+55.0*hills+10.0*detail+70.0*mountain)

'''
assert anchor in source
source = source.replace(anchor, noise + anchor)
old = 'h = sample(u,v)*HEIGHT_METERS*edge_fade*clearing\n'
new = '''cap_height = sample(u,v)*HEIGHT_METERS*clearing
        # Preserve the north-pole playable region and feather it into the globe.
        h = global_height(ux,uy,z)*(1.0-edge_fade) + cap_height*edge_fade
'''
assert old in source
source = source.replace(old, new)
exec(compile(source, str(root / 'planet_terrain_designer_sphere.py'), 'exec'))
