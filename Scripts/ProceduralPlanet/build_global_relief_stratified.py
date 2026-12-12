"""Build a global relief test from the existing seam-fixed globe generator.

This writes a separate OBJ; it does not change the playable level. Heights are
continuous 3-D value noise so there is no longitude seam in the geometry.
"""
from pathlib import Path

root = Path(__file__).parent
source = (root / 'planet_terrain_designer_sphere.py').read_text(encoding='utf-8')
source = source.replace('planet_terrain_designer_cap_seamfixed.obj',
                        'planet_terrain_designer_global_stratified.obj')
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
    # Warp the domain in 3-D: coastlines do not share a longitude seam.
    wx = x + .13*(2*noise3(x,y,z,3.8,43)-1)
    wy = y + .13*(2*noise3(x,y,z,3.8,47)-1)
    wz = z + .13*(2*noise3(x,y,z,3.8,53)-1)
    continent = (.64*noise3(wx,wy,wz,2.4,11)
                 + .25*noise3(wx,wy,wz,5.1,17)
                 + .11*noise3(wx,wy,wz,13.0,19))
    land = smooth(.37,.60,continent)
    hills = noise3(wx,wy,wz,12.0,23)
    detail = noise3(wx,wy,wz,35.0,29)
    # Concentrate ridged mountains into irregular regional belts, then add
    # smaller ridges so the large silhouette is not a row of smooth domes.
    belt = smooth(.50,.68,noise3(wx,wy,wz,3.5,31))
    ridge = (1-abs(2*noise3(wx,wy,wz,11.0,37)-1))**3
    ridge_detail = (1-abs(2*noise3(wx,wy,wz,28.0,41)-1))**3
    mountain = belt * (.8*ridge + .2*ridge_detail)
    return -60.0*(1.0-land) + land*(8.0+38.0*hills+8.0*detail+150.0*mountain)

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
