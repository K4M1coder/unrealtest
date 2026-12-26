"""Build the planet terrain, ocean, river and mark materials."""
from pathlib import Path
import os
import re
import runpy
import unreal

# Execute a fresh terrain graph each time, including on repeated runs in an editor.
graph = runpy.run_path(str(Path(__file__).with_name('build_terrain.py')))
terrain = graph['terrain']
MEL, FOLDER = graph['MEL'], graph['FOLDER']
new_material, node, custom = graph['new_material'], graph['node'], graph['custom']
planet_space, to_world_normal = graph['planet_space'], graph['to_world_normal']

# ---------------------------------------------------------------- ocean
# Where the waves are read (same table as PlanetWaves::Bent): four straight plane waves would draw a lattice
# seen from a plane (T170), slow undulations bend their fronts.
BEND = '''float3 Q = P + 1200.0 * float3(sin(dot(P, float3(0.000231, 0.000147, -0.000309))),
                              sin(dot(P, float3(-0.000283, 0.000197, 0.000119))),
                              sin(dot(P, float3(0.000101, -0.000337, 0.000173))));
'''

# Rings spreading from whatever crosses the surface (PlanetRipples.h): world space slope of the water, and foam.
RING_COUNT = 12
RINGS = r'''
float3 tilt = 0;
Foam = 0;
float away = length(World - Eye);
if (away > 9000.0) return 0;
float4 rings[@COUNT@] = { @LIST@ };
for (int i = 0; i < @COUNT@; ++i)
{
    if (rings[i].w <= 0.0) continue;
    float strength = floor(rings[i].w / 10.0);
    float age = rings[i].w - strength * 10.0;
    strength *= 0.5;   // cm
    float3 from = World - rings[i].xyz;
    from -= Up * dot(from, Up);
    float d = length(from);
    // A packet of wavelets runs outwards, widens and flattens.
    float front = 25.0 + 115.0 * age;
    float width = 22.0 + 26.0 * age;
    float x = (d - front) / width;
    if (abs(x) > 3.0) continue;
    float wave = 26.0 + 10.0 * age;
    float k = 6.2831853 / wave;
    float amp = strength * exp(-x * x) * exp(-0.75 * age) * saturate((5.0 - age) * 2.0) * saturate(d / 20.0);
    tilt += from / max(d, 1.0) * (amp * k * cos((d - front) * k));
    // The bigger the splash, the whiter its first second.
    Foam += saturate(strength * 0.16 - 0.25) * exp(-x * x * 2.0) * saturate(1.0 - age * 0.9);
}
Foam = saturate(Foam);
return tilt * saturate(1.0 - away / 9000.0);
'''.replace('@COUNT@', str(RING_COUNT)).replace('@LIST@', ', '.join('Ring%d' % i for i in range(RING_COUNT)))

# The line a hull leaves behind it (FPlanetWake in PlanetRipples.h): newest point first; W is the power and the age, negative where the
# line is broken. The foam of the propeller tears as it ages; two waves open from the bow, crested while they are steep.
WAKE_COUNT = 40
WAKE = r'''
Wake = 0;
if (WakeBound.w <= 0.0) return 0;
float3 middle = World - WakeBound.xyz;
if (dot(middle, middle) > WakeBound.w * WakeBound.w) return 0;
float4 track[@COUNT@] = { @LIST@ };
float beam = WakeHull.x, hull = 2.0 * WakeHull.y, opening = WakeHull.z, life = WakeHull.w;
float best = 1.0e9, gone = 0, age = 0, power = 0, behind = 0;
float3 aside = 0, back = 0;
for (int i = 0; i < @COUNT@ - 1; ++i)
{
    if (track[i].w == 0.0 || track[i + 1].w == 0.0) break;
    float3 leg = track[i + 1].xyz - track[i].xyz;
    float size = length(leg);
    if (track[i].w > 0.0 && size > 1.0)
    {
        float3 from = World - track[i].xyz;
        // The waves leave the bow, ahead of the stern where the line begins.
        float share = clamp(dot(from, leg) / (size * size), i == 0 ? -hull / size : 0.0, 1.0);
        float3 off = from - leg * share;
        off -= Up * dot(off, Up);
        float d = length(off);
        if (d < best)
        {
            float2 a = float2(track[i].w, abs(track[i + 1].w));
            float2 p = floor(a / 100.0);
            float s = saturate(share);
            best = d;
            age = lerp(a.x - p.x * 100.0, a.y - p.y * 100.0, s);
            power = lerp(p.x, p.y, s) * 0.01;
            behind = gone + share * size;
            aside = off / max(d, 1.0);
            back = leg / size;
        }
    }
    gone += size;
}
if (best > 1.0e8) return 0;
float end = saturate((life - age) * 0.3);
// Turbulence frays every edge, more and more.
float fray = sin(dot(P, float3(0.021, 0.013, -0.017))) + sin(dot(P, float3(-0.034, 0.041, 0.023)) + 1.7) + 0.7 * sin(dot(P, float3(0.071, -0.058, 0.083)) + 4.1);
// The churned track: white behind the stern, then two seams with the calmer water of the propeller between them.
float wide = beam + 1.6 * sqrt(max(behind, 0.0));
float u = best / wide + fray * 0.07 * saturate(0.3 + age * 0.4);
float fresh = exp(-age * 0.33);
float track_foam = (1.0 - smoothstep(0.6, 1.25, u)) * smoothstep(-60.0, 40.0, behind)
                 * lerp(0.72 + 0.28 * smoothstep(0.35, 0.85, u), 1.0, exp(-age * 1.2)) * (0.42 + 0.42 * fresh);
// The two waves.
float along = max(behind + hull, 0.0);
float width = 16.0 + 0.9 * sqrt(along);
float x = (best - beam * 0.7 - along * opening) / width + fray * 0.25;
float bell = exp(-x * x);
float high = power * 15.0 * saturate(along / 120.0) / (1.0 + along / 3500.0) * end;
float k = 6.2831853 / (90.0 + 60.0 * power);
float crest = (best * 0.8 + behind * 0.6) * k;
float3 tilt = aside * (high * bell * (-2.0 * x / width * (0.7 + 0.3 * cos(crest)) - 0.3 * 0.8 * k * sin(crest)))
            - back * (high * bell * 0.3 * 0.6 * k * sin(crest));
float breaking = 0.75 * bell * bell * saturate(1.15 * power - along / 2600.0) * saturate(0.75 + 0.3 * fray);
Wake = saturate(max(track_foam * (0.35 + 0.65 * power), breaking) * end);
return tilt * saturate(1.0 - length(World - Eye) / 30000.0);
'''.replace('@COUNT@', str(WAKE_COUNT)).replace('@LIST@', ', '.join('Wake%d' % i for i in range(WAKE_COUNT)))


def rings(material, world, eye, up, planet):
    """The rings and the wake on one water material: their slope in the space of the mesh, and the nodes whose Foam and Wake outputs to read."""
    mpc = unreal.load_asset(FOLDER + '/MPC_PlanetWind')
    vectors = list(mpc.get_editor_property('vector_parameters'))
    known = [str(p.get_editor_property('parameter_name')) for p in vectors]
    names = ['Ring%d' % i for i in range(RING_COUNT)]
    track = ['WakeBound', 'WakeHull'] + ['Wake%d' % i for i in range(WAKE_COUNT)]
    for name in names + track:
        if name not in known:
            p = unreal.CollectionVectorParameter()
            p.set_editor_property('parameter_name', name)
            p.set_editor_property('default_value', unreal.LinearColor(0, 0, 0, 0))
            vectors.append(p)
    if len(vectors) > len(known):
        mpc.set_editor_property('vector_parameters', vectors)
        assert unreal.EditorAssetLibrary.save_loaded_asset(mpc, False), 'collection not saved'
    shader = custom(material, RINGS, ['World', 'Eye', 'Up'] + names, [('Foam', unreal.CustomMaterialOutputType.CMOT_FLOAT1)], -1000, 1400)
    for pin, source in (('World', world), ('Eye', eye), ('Up', up)):
        assert MEL.connect_material_expressions(source, '', shader, pin), pin
    for i, name in enumerate(names):
        ring = node(material, unreal.MaterialExpressionCollectionParameter, -1250, 1400 + 60 * i, collection=mpc, parameter_name=name)
        assert MEL.connect_material_expressions(ring, '', shader, name), name
    wake = custom(material, WAKE, ['World', 'Eye', 'Up', 'P'] + track, [('Wake', unreal.CustomMaterialOutputType.CMOT_FLOAT1)], -1000, 3000)
    for pin, source in (('World', world), ('Eye', eye), ('Up', up), ('P', planet)):
        assert MEL.connect_material_expressions(source, '', wake, pin), pin
    for i, name in enumerate(track):
        point = node(material, unreal.MaterialExpressionCollectionParameter, -1250, 3000 + 60 * i, collection=mpc, parameter_name=name)
        assert MEL.connect_material_expressions(point, '', wake, name), name
    both = node(material, unreal.MaterialExpressionAdd, -880, 1400)
    assert MEL.connect_material_expressions(shader, '', both, 'A') and MEL.connect_material_expressions(wake, '', both, 'B')
    local = node(material, unreal.MaterialExpressionTransform, -800, 1400,
                 transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD,
                 transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
    assert MEL.connect_material_expressions(both, '', local, '')
    return local, shader, wake


OCEAN = r'''
float3 up = normalize(P);
float t = Time;
float3 slope = 0;
// Wind ripples: seven octaves of gradient noise. They have no period, so nothing lines up from a plane (T170)
// and they need no fading with distance, which left a smooth sea (T174): an octave fades only when its cells
// become a few pixels wide, and the slopes it takes away widen the reflection instead.
struct FWaterNoise
{
    uint3 Hash(uint3 v)   // pcg3d: exact at large coordinates, unlike frac(sin())
    {
        v = v * 1664525u + 1013904223u;
        v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
        v ^= v >> 16u;
        v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
        return v;
    }
    // Gradient of 3D Perlin noise; its tangential standard deviation is 0.705.
    float3 Slope(float3 q)
    {
        int3 c = int3(floor(q));
        float3 f = frac(q);
        float3 u = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
        float3 du = 30.0 * f * f * (f * (f - 2.0) + 1.0);
        float3 sum = 0;
        for (int k = 0; k < 8; ++k)
        {
            int3 o = int3(k & 1, (k >> 1) & 1, (k >> 2) & 1);
            float3 g = float3(Hash(asuint(c + o))) / 2147483647.5 - 1.0;
            float v = dot(g, f - float3(o));
            float3 w = lerp(1.0 - u, u, float3(o));
            float3 dw = du * (float3(o) * 2.0 - 1.0);
            sum += g * (w.x * w.y * w.z) + v * dw * w.yzx * w.zxy;
        }
        return sum;
    }
};
FWaterNoise Ripple;
#if PIXELSHADER
#define KEPT(along, len) saturate((0.35 - fwidth(along) / (len)) * 5.0)
// The width of the pixel on the water: between its two axes, the long one counted at four times the short at most.
float wideA = length(ddx(P)), wideB = length(ddy(P));
float footprint = max(sqrt(wideA * wideB), max(wideA, wideB) / 4.0);
#else
#define KEPT(along, len) 1.0
float footprint = 0.0;
#endif
// The four swell waves below are periodic: they also fade once so many of their periods are in view that the
// lattice they draw shows from a plane (T170). The noise ripples need no such thing.
#define SEEN(len) saturate((16.0 - dist / (len)) / 12.0)
float lost = 0;   // variance of the slopes no longer drawn
@BEND@float dist = length(Camera);
float breeze = (1.0 + 0.35 * sin(t * 0.061) + 0.15 * sin(t * 0.17)) * (0.5 + 0.5 * SeaState);
// Rivers and lakes (tinted water) are more sheltered than the sea.
float sheltered = lerp(1.0, 0.75, saturate(Turbid * 6.0));
const float3x3 Turn = float3x3(0.00, 0.80, 0.60, -0.80, 0.36, -0.48, -0.60, -0.48, 0.64);
float3x3 R = Turn;
for (int i = 0; i < 7; ++i)
{
    float cell = 800.0 * pow(0.5, i);
    float speed = sqrt(980.0 * 2.0 * cell / 6.28318);   // deep water dispersion, a wave about two cells long
    float3 way = normalize(float3(sin(i * 2.4), cos(i * 1.7), sin(i * 3.1 + 1.0)));
    float keep = saturate((cell / max(footprint, 0.001) - 1.5) / 3.0);
    float rms = @RMS@ * breeze * sheltered;
    if (keep > 0.0)
        slope += mul(Ripple.Slope(mul(R, P - way * speed * t) / cell), R) * (rms / 0.705 * keep);
    lost += rms * rms * (1.0 - keep * keep);
    R = mul(Turn, R);
}
slope -= up * dot(slope, up);
NormalOut = normalize(up - slope);

// The geometric swell (same table as PlanetWaves.cpp) tilts the normal too.
float3 swellDirs[4] = { float3(0.82,0.33,0.47), float3(-0.41,0.79,0.45), float3(0.21,-0.55,0.81), float3(-0.76,-0.28,-0.59) };
float lengths[4] = { 5200.0, 3100.0, 1900.0, 1100.0 };
float amps[4] = { 38.0, 22.0, 12.0, 7.0 };
// How open the sea is here (vertex alpha, PlanetShape::Exposure): the short waves keep 0.35 of their height in sheltered
// water, the long ones only come with the open sea (PlanetWaves::ExposureScale and LongShare).
float openness = saturate(Exposure);
float swellScale = 0.35 + 0.65 * saturate(1.3 * openness);
float longShare = saturate(2.0 * openness - 1.0);
// The level of the sea itself: tsunami, storm, and the sheet that runs up the sand (PlanetSurge).
@EDGE@FEdge Edge;
Edge.Read(P, Bed, saturate(Depth), longShare, UV1.y, SurgeAt, SurgeWhen, t);
float depth = saturate(Depth + (Edge.Level - max(Bed, 0.0)) / 1500.0);
float gain = SeaState * (1.0 + 0.35 * sin(t * 0.061) + 0.15 * sin(t * 0.17)) * saturate(depth * 1500.0 / 400.0);
float height = 0;
float3 tilt = 0;
for (int j = 0; j < 4; ++j)
{
    float k = 6.28318530718 / lengths[j];
    float along = dot(Q, swellDirs[j]);
    float phase = along * k + t * sqrt(980.0 * k) + j * 1.7;
    float keep = KEPT(along, lengths[j]) * SEEN(lengths[j]);
    float amp = amps[j] * swellScale;
    float steep = amp * gain * k;
    height += amp * gain * sin(phase);
    tilt += swellDirs[j] * (steep * cos(phase) * keep);
    lost += 0.5 * steep * steep * (1.0 - keep * keep);
}
@LONG@FLong Long;
float longGain = longShare * SeaState * SeaState * (1.0 + 0.3 * (0.35 * sin(t * 0.061) + 0.15 * sin(t * 0.17))) * depth * depth;
Long.Read(Q, t, longGain, dist);
FGiant Giant;
Giant.Read(P, GiantAt, GiantWay, GiantLook, 0.0, saturate(4.0 * longShare) * depth * depth);
lost += Long.Lost;

// Rollers on the shores (same function as PlanetSurf in PlanetWaves.cpp): crests parallel to the isobaths, running to the shore,
// sized by the fetch (third texture coordinate), shaped by the slope of the bed and broken where the depth no longer holds them.
struct FSurf
{
    float Height(float depthCm, float tanB, float hsCm, float period, float time, out float foam)
    {
        foam = 0;
        float hsM = hsCm / 100.0;
        float roll = smoothstep(0.10, 0.14, hsM);
        if (depthCm <= 0.0 || depthCm >= 1000.0 || tanB < 0.002 || roll <= 0.0) return 0;
        float xi = tanB / sqrt(max(hsM, 0.0001) / (1.56 * period * period));
        float skew = lerp(0.3, 0.85, smoothstep(0.4, 0.8, xi)) * (1.0 - smoothstep(3.3, 4.5, xi));
        float fade = 1.0 - smoothstep(600.0, 1000.0, depthCm);
        float omega = 6.28318530718 / max(period, 0.5);
        float group = 0.8 + 0.2 * sin(omega * time / 6.0);
        float dM = depthCm / 100.0;
        float shoaled = hsM * pow(15.0 / max(dM, 0.05), 0.25);
        float hM = min(dM >= 15.0 ? hsM : shoaled, 0.78 * dM) * 100.0 * group;
        float phase = 2.0 * omega * sqrt(depthCm / 981.0) / max(tanB, 0.001) + omega * time;
        float prof = sin(phase + skew * sin(phase));
        // Breaking: where the wave the shoaling asks for is taller than the water allows; foam rides the crest.
        float broken = saturate((shoaled / max(0.78 * dM, 0.001) - 0.9) * 4.0);
        foam = broken * saturate(prof * 1.2) * 0.85 * (1.0 - smoothstep(3.3, 4.5, xi)) * roll * fade;
        return 0.5 * hM * fade * roll * prof;
    }
};
FSurf Surf;
float3 bedSlope = float3(UV0.x, UV0.y, UV1.x);
float bedTan = clamp(length(bedSlope), 0.4 * SurfSlope, 2.5 * SurfSlope);
float3 bedDown = -normalize(bedSlope + 0.000001) * bedTan;
float surfFoam = 0;
float3 seaTilt = tilt;
float swell = height;   // the short waves alone: the rollers and the giants have a foam of their own
// The crests of the long waves break in a storm, and in streaks down the back.
float longCaps = saturate((Long.High / max(210.0 * longGain, 1.0) - 0.45) * 2.2) * saturate((SeaState * SeaState - 1.15) * 0.8) * longShare;
height += Long.High + Giant.High;
tilt += Long.Tilt + Giant.Tilt;
if (bedTan > 0.002 && SurfHs > 0.0)
{
    float depthCm = depth * 1500.0, unused;
    // Crowded crests lift nothing either: row by row, they drew a comb of water on the bank (T251).
    float h0 = Surf.Height(depthCm, bedTan, SurfHs, SurfPeriod, t, surfFoam) * saturate(Apart);
    float h1 = Surf.Height(depthCm + 4.0, bedTan, SurfHs, SurfPeriod, t, unused) * saturate(Apart);
    height += h0;
    // The surface falls away from the shore as the water deepens: its gradient is (dh/dd) times the downhill slope.
    tilt += bedDown * ((h1 - h0) / 4.0) * saturate(1.0 - dist / 9000.0);
}
@STRIP@Near.Read(Strip, StripSampler, P, Curl, CurlSea, t, 0.0);
float stripShare = Near.Share, stripFoam = Near.Foam;
if (stripShare > 0.0)
{
    float here = Near.Lift;
    Near.Read(Strip, StripSampler, P + CurlSea.xyz * 25.0, Curl, CurlSea, t, 0.0);
    tilt = lerp(tilt, seaTilt + CurlSea.xyz * ((Near.Lift - here) / 25.0) * saturate(1.0 - dist / 9000.0), stripShare);
}
#undef KEPT
#undef SEEN
if (SurgeAt.w > 0.0)
{
    // The wall of a tsunami catches the light: its slope along the way it goes.
    FEdge Ahead;
    float3 away = P - SurgeAt.xyz;
    away = normalize(away - up * dot(away, up));
    Ahead.Read(P + away * 100.0, Bed, saturate(Depth), longShare, UV1.y, SurgeAt, SurgeWhen, t);
    tilt += away * (Ahead.Level - Edge.Level) / 100.0;
}
Edge.Run(P, Bed, depth * 1500.0, SurfHs, SurfSlope, SurfPeriod, t);
// The froth travels with the sheet: up the sand, then back.
float3 carried = -bedDown / max(length(bedDown), 0.0001) * min(Edge.Sheet / max(SurfSlope, 0.04), 350.0);
tilt += Rings + Solids;
NormalOut = normalize(NormalOut - (tilt - up * dot(tilt, up)));

// Sea current (same table as PlanetWaves::Current).
float3 gyreA = float3(0.62,-0.35,0.70), gyreB = float3(-0.48,0.80,0.36);
float3 current = cross(up, gyreA) * 90.0 * cos(dot(P, gyreA) * 6.28318530718 / 90000.0)
               + cross(up, gyreB) * 60.0 * cos(dot(P, gyreB) * 6.28318530718 / 37000.0 + 1.3);
current *= 1.0 - saturate(Turbid * 6.0);   // the gyres belong to the sea (AProceduralPlanet::CurrentAt)
float speed = saturate(length(current) / 150.0);

// Two octaves of drifting value noise: irregular foam, never a grid.
float breakup = 0;
// Froth closes in a web, not in sheets: the ridges of the same noise.
float web = 0;
#define LACE(a) (smoothstep(1.02 - (a), 1.42 - (a), web) * 0.9)
// Foam rides the current: two half-cycle copies, cross-faded, so the pattern never stretches.
float cycle = frac(t / 8.0);
float blend = abs(cycle * 2.0 - 1.0);
for (int o = 0; o < 4; ++o)
{
    float drift = (frac(cycle + (o < 2 ? 0.0 : 0.5)) - 0.5) * 8.0;
    float fine = o % 2;
    float3 q = (P - current * drift - carried) / (fine ? 47.0 : 190.0) + t * float3(0.04, -0.03, 0.02) * (fine + 1.0) + (o < 2 ? 0.0 : 7.3);
    float3 c = floor(q), f = frac(q);
    f = f * f * (3.0 - 2.0 * f);
    #define H3(v) (float(Ripple.Hash(asuint(int3(v))).x >> 8u) / 16777215.0)
    float n = lerp(lerp(lerp(H3(c), H3(c + float3(1,0,0)), f.x), lerp(H3(c + float3(0,1,0)), H3(c + float3(1,1,0)), f.x), f.y),
                   lerp(lerp(H3(c + float3(0,0,1)), H3(c + float3(1,0,1)), f.x), lerp(H3(c + float3(0,1,1)), H3(c + float3(1,1,1)), f.x), f.y), f.z);
    #undef H3
    breakup += (n - 0.5) * (fine ? 0.8 : 1.4) * (o < 2 ? 1.0 - blend : blend);
    float ridge = 1.0 - abs(n * 2.0 - 1.0);
    web += ridge * ridge * (fine ? 0.6 : 0.4) * (o < 2 ? 1.0 - blend : blend);
}
// Where an uneven bed crowds the crests no foam rides them: given by the vertices (PlanetRollers::Apart). Worked out here from
// derivatives, it changed at every triangle and cut the foam along them (T248).
float surfDepth = depth * 1500.0;
float single = saturate(Apart);
// A roller breaks by stretches of some fifteen metres, not all along the coast at once.
float3 sq = P / 1500.0 + t * float3(0.05, 0.04, -0.03);
float3 sc = floor(sq), sf = frac(sq);
sf = sf * sf * (3.0 - 2.0 * sf);
#define H3(v) (float(Ripple.Hash(asuint(int3(v))).x >> 8u) / 16777215.0)
float stretch = lerp(lerp(lerp(H3(sc), H3(sc + float3(1,0,0)), sf.x), lerp(H3(sc + float3(0,1,0)), H3(sc + float3(1,1,0)), sf.x), sf.y),
                     lerp(lerp(H3(sc + float3(0,0,1)), H3(sc + float3(1,0,1)), sf.x), lerp(H3(sc + float3(0,1,1)), H3(sc + float3(1,1,1)), sf.x), sf.y), sf.z);
#undef H3
// The last hand of water before the sand: white while it rushes up, a thin lace while it slides back. No crest there: the one that was
// drawn ran out to sea (T314).
float lip = 1.0 - smoothstep(5.0, 26.0, length(P) - PlanetRadius - Bed);
float foam = LACE(saturate((0.03 - depth) * 45.0) * lerp(0.28, lerp(0.46, 0.88, lip), Edge.Rush) * saturate(0.55 + 0.9 * stretch));
// Then the broken rollers.
surfFoam = lerp(surfFoam * single, stripFoam, stripShare) * smoothstep(0.30, 0.62, stretch);
foam = max(foam, LACE(surfFoam * saturate(0.75 + breakup * 0.6)) * saturate(surfFoam * 3.0));
// What the broken rollers leave behind: a thin lace drifting over the shallows, crest or not.
float wash = saturate(1.0 - surfDepth / max(SurfHs * 1.6, 1.0)) * smoothstep(0.0, 12.0, surfDepth) * smoothstep(0.35, 0.75, stretch);
foam = max(foam, LACE(wash * 0.5) * wash);
// Whitecaps on the highest crests when the wind picks up. The crests of four waves meet on a regular lattice,
// which shows from a plane (T170): from further away, where no crest can be told apart, they fall in gusts.
float3 gq = P / 3700.0 + t * float3(0.03, -0.02, 0.015);
float3 gc = floor(gq), gf = frac(gq);
gf = gf * gf * (3.0 - 2.0 * gf);
#define H3(v) (float(Ripple.Hash(asuint(int3(v))).x >> 8u) / 16777215.0)
float gust = lerp(lerp(lerp(H3(gc), H3(gc + float3(1,0,0)), gf.x), lerp(H3(gc + float3(0,1,0)), H3(gc + float3(1,1,0)), gf.x), gf.y),
                  lerp(lerp(H3(gc + float3(0,0,1)), H3(gc + float3(1,0,1)), gf.x), lerp(H3(gc + float3(0,1,1)), H3(gc + float3(1,1,1)), gf.x), gf.y), gf.z);
#undef H3
// Inside a gust, single crests of a few metres, and only where the swell is open: a sheltered lake stays bare.
float3 bq = P / 520.0 + t * float3(0.10, -0.07, 0.05);
float3 bc = floor(bq), bf = frac(bq);
bf = bf * bf * (3.0 - 2.0 * bf);
#define H3(v) (float(Ripple.Hash(asuint(int3(v))).x >> 8u) / 16777215.0)
float crestlet = lerp(lerp(lerp(H3(bc), H3(bc + float3(1,0,0)), bf.x), lerp(H3(bc + float3(0,1,0)), H3(bc + float3(1,1,0)), bf.x), bf.y),
                      lerp(lerp(H3(bc + float3(0,0,1)), H3(bc + float3(1,0,1)), bf.x), lerp(H3(bc + float3(0,1,1)), H3(bc + float3(1,1,1)), bf.x), bf.y), bf.z);
#undef H3
float farCaps = saturate((gust - 0.45 + 0.35 * (SeaState - 1.0)) * 3.0) * saturate((crestlet - 0.72) * 8.0) * smoothstep(0.45, 0.8, openness);
float caps = lerp(saturate((swell - 42.0) / 22.0), farCaps, saturate((dist - 4000.0) / 6000.0));
// Seen from the water a crest is froth, a web with holes, not a white roll; from afar the web is finer than a pixel.
float froth = lerp(LACE(caps * saturate(0.7 + breakup * 0.8)) * saturate(caps * 2.0), caps * saturate(breakup * 1.6), saturate((dist - 2500.0) / 5000.0));
foam = max(foam, LACE(SolidFoam * 0.9) * saturate(SolidFoam * 3.0));
// The wake of a hull; from afar its web is finer than a pixel.
#undef LACE
// Half way through the cross-fade the two copies of the web flatten each other and the foam went out: the contrast is given back.
float torn = 0.5 + (web - 0.5) / sqrt(blend * blend + (1.0 - blend) * (1.0 - blend));
float churned = smoothstep(1.0 - WakeFoam, 1.35 - WakeFoam, torn) * saturate(WakeFoam * 3.0) * 0.92;
foam = max(foam, lerp(churned, WakeFoam * WakeFoam * 0.8, saturate((dist - 4000.0) / 9000.0)));
foam = max(foam, froth * saturate(1.0 - dist / 40000.0));
float white = max(max(longCaps * 0.85, Giant.Foam), max(Edge.Wall, 0.26 * Edge.Flood * saturate(1.0 - depth)));
foam = max(foam, lerp(smoothstep(1.0 - white, 1.45 - white, torn) * saturate(white * 3.0) * 0.92, white * white * 0.8, saturate((dist - 8000.0) / 20000.0)) * saturate(1.0 - dist / 300000.0));
foam = max(foam, RingFoam * saturate(0.55 + breakup));
// Streaks of foam where the current runs fast.
foam = max(foam, saturate((speed - 0.55) * 2.0) * saturate(breakup * 1.3 - 0.25) * saturate(1.0 - dist / 30000.0));
// GGX: alpha is roughness squared, and alpha squared grows by the variance of the unseen slopes.
// The water thins out over the sand along the straight sides of the mesh: the foam dies before that line, raggedly (T251).
float thin = length(P) - PlanetRadius - Bed;
foam *= smoothstep(0.0, 1.0, thin / (2.0 + 16.0 * saturate(web)));
Roughness = lerp(pow(pow(0.07, 4.0) + lost, 0.25), 0.6, foam);

// Murk: sand lifted by the surf, the current over shallows, and whatever moves through the water.
float wake = saturate(1.0 - length(World - Walker.xyz) / 160.0);
float murk = saturate(saturate((0.12 - depth) * 9.0) * 0.55 + speed * saturate(1.0 - depth * 2.0) * 0.45
                      + wake * wake * (0.45 + breakup * 0.6));
// Per centimetre. Red dies first, so depth alone turns clear water from turquoise to deep blue.
Absorption = float3(0.0045, 0.0009, 0.0006) * (1.0 + murk * 0.6);
Scattering = lerp(float3(0.00006, 0.00016, 0.00020), float3(0.0042, 0.0050, 0.0036), murk);
// A flood carries the sand and the earth it tore away.
Turbid = max(Turbid, 0.92 * Edge.Flood * saturate(1.4 - depth));
Mud = max(Mud, Edge.Flood);
// The body of water itself: green in lakes and bogs, brown in rivers (same table as FPlanetShape::WaterVisibility).
Absorption = lerp(Absorption, lerp(float3(0.009, 0.0045, 0.012), float3(0.006, 0.009, 0.016), Mud), Turbid);
Scattering = lerp(Scattering, lerp(float3(0.002, 0.006, 0.002), float3(0.006, 0.0045, 0.002), Mud), Turbid);
// The bubbles under the wake make the water milky.
Scattering += float3(0.0022, 0.0040, 0.0038) * pow(WakeFoam, 3.0);
// A shadow on water darkens less than on the ground: light entering the lit water around it scatters into the
// shaded column. The engine takes all the scattered sunlight away, so a share of it (Spread) is moved out of the
// water body and given back as emissive light, which no shadow touches. Lit water keeps the same brightness.
// The engine lights the inside of the water without asking whether the sun is up: past the terminator only the shadow of
// the planet put it out, and that shadow ends in a straight line far from the eye (T241). The height of the sun does it.
float day = smoothstep(-0.02, 0.06, dot(WorldUp, SunDir));
float3 spread = Scattering * lerp(1.0, Spread, day) * saturate(Side);   // nothing changes seen from below
Absorption += spread;   // the same extinction: the water is not clearer
Scattering -= spread;
float3 extinction = max(Absorption + Scattering, 0.00001);
float fresnel = 0.02 + 0.98 * pow(1.0 - saturate(dot(-normalize(Camera), WorldUp)), 5.0);
// Deep water sends it all back, shallows only what their column holds. Sun and sky light the water, as in the engine.
Glow = (SunLight * day + 3.14159 * SkyLight) * spread / extinction * (1.0 - exp(-extinction * depth * 3000.0))
       * (1.0 - fresnel) / 12.56637 * (1.0 - foam);
// Only the foam covers the surface; elsewhere one looks through it.
Coverage = foam;
return float3(0.75, 0.78, 0.80);
'''

SWELL = r'''
float3 up = normalize(P);
float3 dirs[4] = { float3(0.82,0.33,0.47), float3(-0.41,0.79,0.45), float3(0.21,-0.55,0.81), float3(-0.76,-0.28,-0.59) };
float lengths[4] = { 5200.0, 3100.0, 1900.0, 1100.0 };
float amps[4] = { 38.0, 22.0, 12.0, 7.0 };
float dist = length(Camera);
// A wave goes flat before the mesh becomes too coarse to carry it (a vertex every fortieth of the distance): else it is a noise of facets.
#define KEPT(along, len) 1.0
#define SEEN(len) saturate((16.0 - dist / (len)) / 12.0)
float t = Time;
float height = 0;
float openness = saturate(Exposure);
float swellScale = 0.35 + 0.65 * saturate(1.3 * openness);
float longShare = saturate(2.0 * openness - 1.0);
@EDGE@FEdge Edge;
Edge.Read(P, Bed, saturate(Depth), longShare, UV1.y, SurgeAt, SurgeWhen, t);
float depth = saturate(Depth + (Edge.Level - max(Bed, 0.0)) / 1500.0);
Edge.Run(P, Bed, depth * 1500.0, SurfHs, SurfSlope, SurfPeriod, t);
@BEND@for (int i = 0; i < 4; ++i)
{
    float k = 6.28318530718 / lengths[i];
    height += amps[i] * swellScale * SEEN(lengths[i]) * sin(dot(Q, dirs[i]) * k + t * sqrt(980.0 * k) + i * 1.7);
}

// Rollers on the shores (same function as PlanetSurf in PlanetWaves.cpp): crests parallel to the isobaths, running to the shore,
// sized by the fetch (third texture coordinate), shaped by the slope of the bed and broken where the depth no longer holds them.
struct FSurf
{
    float Height(float depthCm, float tanB, float hsCm, float period, float time, out float foam)
    {
        foam = 0;
        float hsM = hsCm / 100.0;
        float roll = smoothstep(0.10, 0.14, hsM);
        if (depthCm <= 0.0 || depthCm >= 1000.0 || tanB < 0.002 || roll <= 0.0) return 0;
        float xi = tanB / sqrt(max(hsM, 0.0001) / (1.56 * period * period));
        float skew = lerp(0.3, 0.85, smoothstep(0.4, 0.8, xi)) * (1.0 - smoothstep(3.3, 4.5, xi));
        float fade = 1.0 - smoothstep(600.0, 1000.0, depthCm);
        float omega = 6.28318530718 / max(period, 0.5);
        float group = 0.8 + 0.2 * sin(omega * time / 6.0);
        float dM = depthCm / 100.0;
        float shoaled = hsM * pow(15.0 / max(dM, 0.05), 0.25);
        float hM = min(dM >= 15.0 ? hsM : shoaled, 0.78 * dM) * 100.0 * group;
        float phase = 2.0 * omega * sqrt(depthCm / 981.0) / max(tanB, 0.001) + omega * time;
        float prof = sin(phase + skew * sin(phase));
        return 0.5 * hM * fade * roll * prof;
    }
};
FSurf Surf;
height *= SeaState * (1.0 + 0.35 * sin(t * 0.061) + 0.15 * sin(t * 0.17)) * saturate(depth * 1500.0 / 400.0);
@LONG@FLong Long;
float deepShare = depth * depth;
Long.Read(Q, t, longShare * SeaState * SeaState * (1.0 + 0.3 * (0.35 * sin(t * 0.061) + 0.15 * sin(t * 0.17))) * deepShare, dist);
FGiant Giant;
Giant.Read(P, GiantAt, GiantWay, GiantLook, 1.0, saturate(4.0 * longShare) * deepShare);
height += Long.High + Giant.High;
#undef KEPT
#undef SEEN
float3 bedSlope = float3(UV0.x, UV0.y, UV1.x);
float surfFoam;
float roller = Surf.Height(depth * 1500.0, clamp(length(bedSlope), 0.4 * SurfSlope, 2.5 * SurfSlope), SurfHs, SurfPeriod, t, surfFoam) * saturate(Apart);
@STRIP@Near.Read(Strip, StripSampler, P, Curl, CurlSea, t, 1.0);
height += lerp(roller, Near.Lift, Near.Share) + Edge.Level + Edge.Sheet;
return up * height;
'''
# Slope each ripple octave adds (standard deviation).
RIPPLE_RMS = 0.07
# Whatever stands in the water (T292): rocks, trunks, hulls. The scene knows how far the nearest solid is; the ground is not among them,
# it has the surf. The water climbs and falls back along it: a collar of foam that breathes, wavelets sent back.
SOLID = r'''
Foam = 0;
float away = length(World - Eye), busy = Busy.x;
if (away > 6000.0 || Near.x > 260.0) return 0;
float d = max(Near.x, 0.0);
float fade = saturate(2.0 - away / 3000.0);
float surge = 0.5 + 0.5 * sin(Time * 1.6 + dot(P, float3(0.0031, -0.0043, 0.0037)));
float width = 8.0 + busy * (14.0 + 50.0 * surge);
float edge = saturate(1.0 - d / width);
Foam = edge * saturate(0.35 + busy) * fade;
float3 out_ = Slant - Up * dot(Slant, Up);
out_ /= max(length(out_), 0.001);
float k = 6.2831853 / 34.0;
return out_ * ((0.4 + 1.1 * busy) * k * cos(d * k - Time * 6.5) * exp(-d / 75.0) * fade);
'''


def solids(material, world, eye, up, planet, busy):
    """The water around what stands in it: its slope in the space of the mesh, and the node whose Foam output to read."""
    if os.environ.get('NO_SOLIDS'):
        # Only to measure what the distance field costs: never saved in the repository.
        near = node(material, unreal.MaterialExpressionConstant, -1250, 2300, r=1.0e4)
        slant = node(material, unreal.MaterialExpressionConstant3Vector, -1250, 2380)
    else:
        near = node(material, unreal.MaterialExpressionDistanceToNearestSurface, -1250, 2300)
        slant = node(material, unreal.MaterialExpressionDistanceFieldGradient, -1250, 2380)
    clock = node(material, unreal.MaterialExpressionTime, -1250, 2460)
    shader = custom(material, SOLID, ['World', 'Eye', 'Up', 'P', 'Near', 'Slant', 'Time', 'Busy'], [('Foam', unreal.CustomMaterialOutputType.CMOT_FLOAT1)], -1000, 2300)
    for pin, source in (('World', world), ('Eye', eye), ('Up', up), ('P', planet), ('Near', near), ('Slant', slant), ('Time', clock), ('Busy', busy)):
        assert MEL.connect_material_expressions(source, '', shader, pin), pin
    turn = node(material, unreal.MaterialExpressionTransform, -800, 2300,
                transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD,
                transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
    assert MEL.connect_material_expressions(shader, '', turn, '')
    return turn, shader


# Share of the sunlight scattered by the water that shadows do not take away (T174).
SHADOW_SPREAD = 0.5
# The long waves of the open sea and the rogue wave of the moment, the same as PlanetWaves::Swell and PlanetGiants::Lift.
LONG = r'''struct FLong
{
    float High, Lost;
    float3 Tilt;
    void Read(float3 q, float time, float gain, float dist)
    {
        High = Lost = 0;
        Tilt = 0;
        if (gain <= 0.0) return;
        const float3 ways[3] = { float3(0.62,-0.35,0.70), float3(0.50,-0.60,0.62), float3(0.80,0.05,0.60) };
        const float longs[3] = { 15000.0, 23000.0, 9700.0 }, highs[3] = { 70.0, 95.0, 45.0 };
        for (int j = 0; j < 3; ++j)
        {
            float k = 6.28318530718 / longs[j], a = highs[j] * gain, along = dot(q, ways[j]);
            float phase = along * k + time * sqrt(980.0 * k) + 6.8 + j * 2.1, s = sin(phase), sharp = min(2.5 * a * k, 0.5);
            float shown = SEEN(longs[j]), keep = KEPT(along, longs[j]) * shown;
            High += a * (s + 0.5 * sharp * (2.0 * s * s - 1.0)) * shown;
            Tilt += ways[j] * (a * k * cos(phase) * (1.0 + 2.0 * sharp * s) * keep);
            Lost += 0.5 * a * a * k * k * (1.0 - keep * keep);
        }
    }
};
struct FGiant
{
    float High, Foam;
    float3 Tilt;
    // at: crest and height; way: where it goes and its length; look: half width, steepness of the face, foam, share of its skin.
    void Read(float3 p, float4 at, float4 way, float4 look, float room, float share)
    {
        High = Foam = 0;
        Tilt = 0;
        if (at.w <= 0.0) return;
        float3 off = p - at.xyz, side = cross(normalize(at.xyz), way.xyz);
        float bell = 0.5 * way.w / 1.73205081, e = dot(off, side) / look.x;
        float x = dot(off, way.xyz) + 0.12 * look.x * e * e;
        if (abs(e) > 3.0 || abs(x) > 5.0 * bell) return;
        float f = x > 0.0 ? look.y : 1.0, u = x * f / bell, a = at.w * share * exp(-e * e), g = exp(-0.5 * u * u);
        High = a * (1.0 - u * u) * g;
        Tilt = way.xyz * (a * (u * u * u - 3.0 * u) * g * f / bell) - side * (2.0 * e / look.x * High);
        // Ahead of the crest the skin has its own froth.
        Foam = look.z * share * exp(-1.5 * e * e) * smoothstep(-1.1, -0.1, u) * (1.0 - smoothstep(0.9, 1.7, u)) * (x > 0.0 ? 1.0 - look.w : 1.0);
        // Room for the skin of the breaking crest (UPlanetGiants::Build).
        float low = room * look.w * smoothstep(-0.24, -0.12, x / way.w) * (1.0 - smoothstep(1.7, 2.6, u)) * (1.0 - smoothstep(0.95, 1.08, abs(e)));
        High = lerp(High, -0.5 * a, low);
    }
};
'''
# The level of the sea: the same as PlanetSurge.cpp.
EDGE = r'''struct FEdge
{
    float Level, Sheet, Rush, Wall, Flood;
    float Bump(float t, float from, float up, float to, float down) { return smoothstep(from, from + up, t) * (1.0 - smoothstep(to, to + down, t)); }
    float Rings(float t)
    {
        if (t <= 0.0 || t >= 460.0) return 0.0;
        return -0.45 * Bump(t, 0.0, 40.0, 70.0, 3.0) + Bump(t, 70.0, 3.0, 105.0, 70.0) - 0.22 * Bump(t, 140.0, 40.0, 195.0, 25.0)
            + 0.7 * Bump(t, 200.0, 14.0, 235.0, 70.0) - 0.12 * Bump(t, 280.0, 30.0, 320.0, 20.0) + 0.35 * Bump(t, 330.0, 25.0, 375.0, 85.0);
    }
    // No front is a straight line: seconds it comes early or late.
    float Ragged(float3 p) { return 1.1 * sin(dot(p, float3(0.00037, -0.00052, 0.00029))) + 0.6 * sin(dot(p, float3(-0.0011, 0.0009, 0.0013))) + 0.25 * sin(dot(p, float3(0.0031, 0.0027, -0.0024))); }
    // at: where the bed moved and how high the wave is; when: its hour, its speed, the rise of a storm along the coasts.
    void Read(float3 p, float bed, float depth, float open, float sill, float4 at, float4 when, float time)
    {
        Sheet = Rush = Wall = Flood = 0;
        Level = when.z * (1.0 - open);
        if (at.w > 0.0)
        {
            float far = length(p - at.xyz), since = time - when.x - far / when.y - max(bed, 0.0) / 60.0 + Ragged(p);
            float high = at.w / sqrt(0.5 + far / 4.0e6) * (1.0 - 0.7 * depth) * (1.0 - 0.6 * open), rings = Rings(since);
            Level += high * rings;
            Wall = saturate(high / 150.0) * max(max(Bump(since, 69.2, 0.5, 70.3, 0.7), 0.52 * Bump(since, 69.6, 0.8, 74.0, 25.0)), max(0.8 * Bump(since, 71.9, 0.8, 73.6, 2.5), 0.5 * Bump(since, 204.0, 5.0, 212.0, 14.0))) * saturate(1.3 - depth);
            Flood = saturate(high / 200.0) * smoothstep(66.0, 74.0, since) * (1.0 - smoothstep(400.0, 460.0, since)) * (1.0 - open);
        }
        // What it loses on the way inland.
        Level = Level > 0.0 ? max(Level - sill, 0.0) : Level * saturate(1.0 - sill / 300.0);
    }
    void Run(float3 p, float bed, float depthCm, float hs, float slope, float period, float time)
    {
        if (hs < 10.0 || depthCm > 120.0) return;
        float t0 = max(period, 0.5), up = min(clamp(slope, 0.02, 0.25) * sqrt(hs * 156.0 * t0 * t0), 0.7 * hs);
        float bays = sin(dot(p, float3(0.0021, 0.0013, -0.0028))) + 0.6 * sin(dot(p, float3(-0.0009, 0.0041, 0.0017)));
        float x = frac(time / t0 + 0.06 * bays);
        float run = x < 0.34 ? 0.5 - 0.5 * cos(3.14159265 * x / 0.34) : 0.5 + 0.5 * cos(3.14159265 * (x - 0.34) / 0.66);
        float share = 1.0 - smoothstep(20.0, 120.0, depthCm);
        Sheet = up * run * (0.8 + 0.2 * sin(6.28318531 * time / (6.0 * t0))) * (0.8 + 0.12 * bays) * share;
        Rush = share * (x < 0.34 ? smoothstep(0.0, 0.08, x) : 1.0 - smoothstep(0.34, 0.62, x));
    }
};
'''
OCEAN, SWELL = OCEAN.replace('@LONG@', LONG).replace('@EDGE@', EDGE), SWELL.replace('@LONG@', LONG).replace('@EDGE@', EDGE)
OCEAN = OCEAN.replace('@BEND@', BEND).replace('@RMS@', str(RIPPLE_RMS))
SWELL = SWELL.replace('@BEND@', BEND)
# As in PlanetCurl.h: rows and steps of the strip, cm between them, cm of it on the land side.
ROWS, STEPS, ROW_GAP, STEP_GAP, LANDWARD = 81, 84, 160.0, 100.0, 2000.0
STRIP = r'''// Near the player a strip of shore has rollers of its own (UPlanetCurl::Finish, picture RT_PlanetSurf): phase, half height, skew and share of
// the sea in its first half; crests with a skin and broken water in the second. CurlSea: the way out to sea, and the period.
struct FStrip
{
    float Share, Foam, Lift;
    void Read(Texture2D Tex, SamplerState Samp, float3 p, float4 curl, float4 sea, float time, float room)
    {
        Share = Foam = Lift = 0;
        float3 off = p - curl.xyz;
        if (curl.w <= 0.0 || dot(off, off) >= curl.w * curl.w) return;
        float2 uv = float2(((dot(off, sea.xyz) + @LAND@) / @STEP@ + 0.5) / @STEPS@, ((dot(off, cross(normalize(curl.xyz), sea.xyz)) / @GAP@ + (@ROWS@ - 1.0) / 2.0) + 0.5) / (2.0 * @ROWS@));
        if (uv.x <= 0.0 || uv.x >= 1.0 || uv.y <= 0.0 || uv.y >= 0.5) return;
        uv.y = clamp(uv.y, 0.25 / @ROWS@, 0.5 - 0.25 / @ROWS@);
        float4 a = Tex.SampleLevel(Samp, uv, 0), b = Tex.SampleLevel(Samp, uv + float2(0.0, 0.5), 0);
        float omega = 6.28318530718 / max(sea.w, 0.5);
        float phase = a.x + omega * time, prof = sin(phase + a.z * sin(phase));
        // Room for the skins (PlanetCurl::Room): around a crest the sea lowers itself to its trough, the skin draws what stands there.
        float crest = 1.0;
        for (int c = 0; c < 6; ++c) crest = 1.57079632679 - a.z * sin(crest);
        float past = phase - crest;
        past -= 6.28318530718 * floor(past / 6.28318530718 + 0.5);
        float low = b.x * (past < -2.0 * crest ? 0.0 : 1.0 - smoothstep(0.12 * 6.28318530718, 0.24 * 6.28318530718, past));
        Share = a.w;
        Foam = b.y * saturate(prof * 1.2) * 0.85;
        Lift = (0.8 + 0.2 * sin(omega * time / 6.0)) * a.y * lerp(prof, -1.0, low * room);
    }
};
FStrip Near;
'''
for mark, value in (('@ROWS@', float(ROWS)), ('@STEPS@', float(STEPS)), ('@GAP@', ROW_GAP), ('@STEP@', STEP_GAP), ('@LAND@', LANDWARD)):
    STRIP = STRIP.replace(mark, str(value))
OCEAN, SWELL = OCEAN.replace('@STRIP@', STRIP), SWELL.replace('@STRIP@', STRIP)
strip_path = FOLDER + '/RT_PlanetSurf'
strip = unreal.load_asset(strip_path) if unreal.EditorAssetLibrary.does_asset_exist(strip_path) else unreal.AssetToolsHelpers.get_asset_tools().create_asset(
    'RT_PlanetSurf', FOLDER, unreal.TextureRenderTarget2D, unreal.TextureRenderTargetFactoryNew())
for key, value in (('render_target_format', unreal.TextureRenderTargetFormat.RTF_RGBA32F), ('size_x', STEPS), ('size_y', 2 * ROWS),
                   ('address_x', unreal.TextureAddress.TA_CLAMP), ('address_y', unreal.TextureAddress.TA_CLAMP), ('filter', unreal.TextureFilter.TF_BILINEAR),
                   ('clear_color', unreal.LinearColor(0, 0, 0, 0))):
    strip.set_editor_property(key, value)
assert unreal.EditorAssetLibrary.save_loaded_asset(strip, False), 'strip not saved'
mpc = unreal.load_asset(FOLDER + '/MPC_PlanetWind')
vectors = list(mpc.get_editor_property('vector_parameters'))
known = [str(p.get_editor_property('parameter_name')) for p in vectors]
for name in ('Curl', 'CurlSea', 'GiantAt', 'GiantWay', 'GiantLook', 'SurgeAt', 'SurgeWhen', 'SeaWet'):
    if name not in known:
        added = unreal.CollectionVectorParameter()
        added.set_editor_property('parameter_name', name)
        added.set_editor_property('default_value', unreal.LinearColor(0, 0, 0, 0))
        vectors.append(added)
mpc.set_editor_property('vector_parameters', vectors)
scalars = list(mpc.get_editor_property('scalar_parameters'))
if 'SeaState' not in [str(p.get_editor_property('parameter_name')) for p in scalars]:
    # How much the storm raises the swell (PlanetWaves::SeaState).
    added = unreal.CollectionScalarParameter()
    added.set_editor_property('parameter_name', 'SeaState')
    added.set_editor_property('default_value', 1.0)
    mpc.set_editor_property('scalar_parameters', scalars + [added])
assert unreal.EditorAssetLibrary.save_loaded_asset(mpc, False), 'collection not saved'


def near_strip(material, shader, y):
    picture = node(material, unreal.MaterialExpressionTextureObjectParameter, -800, y, parameter_name='Strip', texture=strip,
                   sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    assert MEL.connect_material_expressions(picture, '', shader, 'Strip')
    for k, name in enumerate(('Curl', 'CurlSea', 'SeaState', 'GiantAt', 'GiantWay', 'GiantLook', 'SurgeAt', 'SurgeWhen')):
        source = node(material, unreal.MaterialExpressionCollectionParameter, -800, y + 80 * (k + 1), collection=mpc, parameter_name=name)
        assert MEL.connect_material_expressions(source, '', shader, name), name


# The skins of the breaking crests (PlanetCurl.h) are the same water: their mesh carries the shape, so its normal replaces that of the
# rollers, and says how white each point is.
# The second coordinate of the skin holds its froth, not what a flood loses inland.
SKIN = OCEAN.replace('longShare, UV1.y, SurgeAt', 'longShare, 0.0, SurgeAt')
for old, new in (('NormalOut = normalize(up - slope);', 'NormalOut = normalize(N - (slope - N * dot(slope, N)));'),
                 ('    tilt += bedDown * ((h1 - h0) / 4.0) * saturate(1.0 - dist / 9000.0);\n', ''),
                 ('tilt += Long.Tilt + Giant.Tilt;', 'tilt += Long.Tilt * saturate(1.0 - GiantLook.w * 2.0);'),
                 ('float white = max(max(longCaps * 0.85, Giant.Foam), max(Edge.Wall, 0.26 * Edge.Flood * saturate(1.0 - depth)));', 'float white = max(longCaps * 0.85 * saturate(1.0 - GiantLook.w * 2.0), Edge.Wall);'),
                 (' + CurlSea.xyz * ((Near.Lift - here) / 25.0) * saturate(1.0 - dist / 9000.0)', ''),
                 ('foam = max(foam, LACE(SolidFoam * 0.9) * saturate(SolidFoam * 3.0));',
                  'foam = max(foam, LACE(SolidFoam * 0.9) * saturate(SolidFoam * 3.0));\nfoam = max(foam, LACE(White * 1.15) * saturate(White * 2.5));\n'
                  '// Froth is a heap of bubbles: lumps of a hand and of a fist, darker in between.\n'
                  'float heap = saturate(White * 1.5 - 0.4) * saturate(1.0 - dist / 6000.0);\n'
                  'float3 rough = Ripple.Slope(P / 46.0 + t * 0.5) * 0.55 + Ripple.Slope(P / 17.0 - t * 0.8) * 0.45;\n'
                  'NormalOut = normalize(NormalOut - (rough - NormalOut * dot(rough, NormalOut)) * heap);'),
                 ('return float3(0.75, 0.78, 0.80);', 'return float3(0.75, 0.78, 0.80) * lerp(1.0, lerp(0.62, 1.05, smoothstep(0.15, 0.8, web)), saturate(White));')):
    assert SKIN.count(old) == 1, old
    SKIN = SKIN.replace(old, new)


FLOAT4 = unreal.CustomMaterialOutputType.CMOT_FLOAT4
SEA_LOOKS = {
    # What each vertex of the sea says, and the same in the coarser square, packed by UPlanetGroundMesh. Blend: how much of the second (T319).
    'Water': 'return lerp(Own, float4(saturate(-A.x / 1500.0), floor(A.y) / 1023.0, frac(A.y) / 0.99, floor(C.y) / 1023.0), Blend);',
    'Bed4': 'return float4(lerp(float3(Uv0.xy, Uv1.x), float3(B.xy, C.x), Blend), Uv1.y);',
    'Surf4': 'return lerp(float4(Uv2.xy, Uv3.xy), float4(D.xy, frac(C.y) / 0.99, A.x), Blend);',
}


def sea_attributes(material, vertex, blended):
    """Name of an attribute -> node, as read by the vertices ('vertex') and by the pixels ('pixel'). Blended before the triangles are drawn."""
    colour = node(material, unreal.MaterialExpressionAppendVector, -2700, 200)
    assert MEL.connect_material_expressions(vertex, '', colour, 'A') and MEL.connect_material_expressions(vertex, 'A', colour, 'B')
    uvs = [node(material, unreal.MaterialExpressionTextureCoordinate, -2900, 300 + 80 * i, coordinate_index=i) for i in range(8 if blended else 4)]
    sources = {'Own': colour, **{'Uv%d' % i: uvs[i] for i in range(4)}}
    if blended:
        sources.update({pin: uvs[4 + i] for i, pin in enumerate('ABCD')})
        sources['Blend'] = node(material, unreal.MaterialExpressionScalarParameter, -2900, 1000, parameter_name='Blend', default_value=0.0,
                                use_custom_primitive_data=True, primitive_data_index=9)
    out = {'vertex': {}, 'pixel': {}}
    for k, (look, code) in enumerate(SEA_LOOKS.items()):
        if not blended:
            code = {'Water': 'return Own;', 'Bed4': 'return float4(Uv0.xy, Uv1.xy);', 'Surf4': 'return float4(Uv2.xy, Uv3.xy);'}[look]
        used = [pin for pin in sources if re.search(r'\b%s\b' % pin, code)]
        told = custom(material, code, used, [], -2400, 300 * k)
        told.set_editor_property('output_type', FLOAT4)
        for pin in used:
            assert MEL.connect_material_expressions(sources[pin], '', told, pin), pin
        carried = node(material, unreal.MaterialExpressionVertexInterpolator, -2150, 300 * k)
        assert MEL.connect_material_expressions(told, '', carried, '')
        for stage, source in (('vertex', told), ('pixel', carried)):
            for pin, channels in {'Water': {'Depth': 'r', 'Turbid': 'g', 'Mud': 'b', 'Exposure': 'a'}, 'Bed4': {'UV0': 'rg', 'UV1': 'ba'},
                                  'Surf4': {'SurfHs': 'r', 'SurfSlope': 'g', 'Apart': 'b', 'Bed': 'a'}}[look].items():
                mask = node(material, unreal.MaterialExpressionComponentMask, -1900, 300 * k, **{c: c in channels for c in 'rgba'})
                assert MEL.connect_material_expressions(source, '', mask, ''), pin
                out[stage][pin] = mask
    return out


def sea(name, skin):
    ocean = new_material(name)
    ocean.set_editor_property('two_sided', True)   # the surface is also seen from below
    position, normal = planet_space(ocean)
    vertex = node(ocean, unreal.MaterialExpressionVertexColor, -1250, 200)
    camera = node(ocean, unreal.MaterialExpressionSubtract, -1000, 350)
    told = sea_attributes(ocean, vertex, not skin)
    world = node(ocean, unreal.MaterialExpressionWorldPosition, -1250, 400)
    eye = node(ocean, unreal.MaterialExpressionCameraPositionWS, -1250, 520)
    MEL.connect_material_expressions(world, '', camera, 'A')
    MEL.connect_material_expressions(eye, '', camera, 'B')
    time = node(ocean, unreal.MaterialExpressionTime, -1000, 500)
    # See-through water: the seabed shows, tinted by absorption and scattering along the path.
    ocean.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_SINGLE_LAYER_WATER)
    walker = node(ocean, unreal.MaterialExpressionCollectionParameter, -1000, 650,
                  collection=unreal.load_asset(FOLDER + '/MPC_PlanetWind'), parameter_name='Walker')
    sunlight = node(ocean, unreal.MaterialExpressionSkyAtmosphereLightIlluminance, -1000, 800)
    sun_dir = node(ocean, unreal.MaterialExpressionSkyAtmosphereLightDirection, -1000, 760)
    skylight = node(ocean, unreal.MaterialExpressionSkyAtmosphereDistantLightScatteredLuminance, -1000, 850)
    side = node(ocean, unreal.MaterialExpressionTwoSidedSign, -1000, 900)
    world_up = node(ocean, unreal.MaterialExpressionVertexNormalWS, -1000, 960)
    spread = node(ocean, unreal.MaterialExpressionScalarParameter, -1000, 1020, parameter_name='ShadowSpread',
                  default_value=SHADOW_SPREAD)
    shader = custom(ocean, SKIN if skin else OCEAN, (['N', 'White'] if skin else []) + ['P', 'Depth', 'Camera', 'Time', 'World', 'Walker', 'Turbid', 'Mud', 'Exposure', 'UV0', 'UV1', 'SurfHs', 'SurfPeriod', 'SurfSlope', 'Apart', 'Bed', 'PlanetRadius',
                                   'SunLight', 'SunDir', 'SkyLight', 'Side', 'WorldUp', 'Spread', 'Rings', 'RingFoam', 'WakeFoam', 'Solids', 'SolidFoam', 'Strip', 'Curl', 'CurlSea', 'SeaState', 'GiantAt', 'GiantWay', 'GiantLook', 'SurgeAt', 'SurgeWhen'],
                    [('NormalOut', unreal.CustomMaterialOutputType.CMOT_FLOAT3),
                     ('Roughness', unreal.CustomMaterialOutputType.CMOT_FLOAT1),
                     ('Scattering', unreal.CustomMaterialOutputType.CMOT_FLOAT3),
                     ('Absorption', unreal.CustomMaterialOutputType.CMOT_FLOAT3),
                     ('Coverage', unreal.CustomMaterialOutputType.CMOT_FLOAT1),
                     ('Glow', unreal.CustomMaterialOutputType.CMOT_FLOAT3)], -600, 0)
    for pin, source in (('SunLight', sunlight), ('SunDir', sun_dir), ('SkyLight', skylight), ('Side', side), ('WorldUp', world_up), ('Spread', spread)):
        assert MEL.connect_material_expressions(source, '', shader, pin), pin
    ring_slope, ring_shader, wake_shader = rings(ocean, world, eye, world_up, position)
    assert MEL.connect_material_expressions(wake_shader, 'Wake', shader, 'WakeFoam')
    assert MEL.connect_material_expressions(ring_slope, '', shader, 'Rings')
    assert MEL.connect_material_expressions(ring_shader, 'Foam', shader, 'RingFoam')
    # How much the water moves there: the swell let in, the rollers of the coast.
    busy = custom(ocean, 'return saturate(0.2 + 0.5 * Exposure + SurfHs / 90.0);', ['Exposure', 'SurfHs'], [], -1250, 2560)
    solid_slope, solid_shader = solids(ocean, world, eye, world_up, position, busy)
    assert MEL.connect_material_expressions(solid_slope, '', shader, 'Solids')
    assert MEL.connect_material_expressions(solid_shader, 'Foam', shader, 'SolidFoam')
    assert MEL.connect_material_property(shader, 'Glow', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.connect_material_property(shader, 'Coverage', unreal.MaterialProperty.MP_OPACITY)
    MEL.connect_material_expressions(world, '', shader, 'World')
    MEL.connect_material_expressions(walker, '', shader, 'Walker')
    water = node(ocean, unreal.MaterialExpressionSingleLayerWaterMaterialOutput, -100, 100)
    assert MEL.connect_material_expressions(shader, 'Scattering', water, 'ScatteringCoefficients')
    assert MEL.connect_material_expressions(shader, 'Absorption', water, 'AbsorptionCoefficients')
    MEL.connect_material_expressions(position, '', shader, 'P')
    # Height of the rollers and mean slope of the bed ride with the vertices, or the foam breaks at the edge of a square (T248).
    for pin, source in told['pixel'].items():
        assert MEL.connect_material_expressions(source, '', shader, pin), pin
    surf_period = node(ocean, unreal.MaterialExpressionScalarParameter, -1250, 1000, parameter_name='SurfPeriod', default_value=5.0,
                       use_custom_primitive_data=True, primitive_data_index=8)
    for pin in ('Exposure', 'SurfHs'):
        assert MEL.connect_material_expressions(told['pixel'][pin], '', busy, pin), pin
    assert MEL.connect_material_expressions(surf_period, '', shader, 'SurfPeriod')
    MEL.connect_material_expressions(camera, '', shader, 'Camera')
    MEL.connect_material_expressions(time, '', shader, 'Time')
    MEL.connect_material_property(shader, '', unreal.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(shader, 'Roughness', unreal.MaterialProperty.MP_ROUGHNESS)
    to_world_normal(ocean, shader, 'NormalOut', -200, 250)
    near_strip(ocean, shader, 2700)
    if not skin:
        swell = custom(ocean, SWELL, ['P', 'Depth', 'Time', 'Exposure', 'UV0', 'UV1', 'SurfHs', 'SurfPeriod', 'SurfSlope', 'Apart', 'Strip', 'Curl', 'CurlSea', 'SeaState', 'GiantAt', 'GiantWay', 'GiantLook', 'SurgeAt', 'SurgeWhen', 'Bed', 'Camera'], [], -600, 500)
        near_strip(ocean, swell, 620)
        for pin in ('Depth', 'Exposure', 'UV0', 'UV1', 'SurfHs', 'SurfSlope', 'Apart', 'Bed'):
            assert MEL.connect_material_expressions(told['vertex'][pin], '', swell, pin), pin
        assert MEL.connect_material_expressions(camera, '', swell, 'Camera')
        MEL.connect_material_expressions(position, '', swell, 'P')
        MEL.connect_material_expressions(surf_period, '', swell, 'SurfPeriod')
        MEL.connect_material_expressions(time, '', swell, 'Time')
        offset = node(ocean, unreal.MaterialExpressionTransform, -200, 500,
                      transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,
                      transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
        MEL.connect_material_expressions(swell, '', offset, '')
    # The position holds the lift the vertices got: the edge of the water is where the mesh meets the sand. Never read the lift through
    # a vertex interpolator: the depth pass and the colour pass then place the vertices differently and the sea vanishes in patches (T251).
    sea_radius = node(ocean, unreal.MaterialExpressionScalarParameter, -1250, 1400, parameter_name='PlanetRadius', default_value=10000000.0,
                      use_custom_primitive_data=True, primitive_data_index=3)
    assert MEL.connect_material_expressions(sea_radius, '', shader, 'PlanetRadius')
    if not skin:
        MEL.connect_material_property(offset, '', unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    if skin:
        uv1 = node(ocean, unreal.MaterialExpressionTextureCoordinate, -1450, 860, coordinate_index=1)
        white = node(ocean, unreal.MaterialExpressionComponentMask, -1250, 860, r=False, g=True, b=False, a=False)
        assert MEL.connect_material_expressions(uv1, '', white, '') and MEL.connect_material_expressions(white, '', shader, 'White')
        assert MEL.connect_material_expressions(normal, '', shader, 'N')
    MEL.recompile_material(ocean)
    return ocean


ocean, curl_skin = sea('M_PlanetOcean', False), sea('M_PlanetCurl', True)

# ---------------------------------------------------------------- rivers, lakes and waterfalls (R88)
# The surfaces laid by FPlanetHydrology::Sheets: vertex colour R white water, G turbidity, B brown;
# texture coordinates 1 and 2 hold the direction of the flow in planet space and its speed in m/s.
RIVER = r'''
struct FFlowNoise
{
    uint3 Hash(uint3 v)
    {
        v = v * 1664525u + 1013904223u;
        v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
        v ^= v >> 16u;
        v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
        return v;
    }
    float3 Corner(int3 c) { return float3(Hash(asuint(c))) / 2147483647.5 - 1.0; }
    // Value of 3D Perlin noise in xyz's gradient (returned) and itself (in value).
    float3 Slope(float3 q, out float value)
    {
        int3 c = int3(floor(q));
        float3 f = frac(q);
        float3 u = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
        float3 du = 30.0 * f * f * (f * (f - 2.0) + 1.0);
        float3 sum = 0;
        value = 0;
        for (int k = 0; k < 8; ++k)
        {
            int3 o = int3(k & 1, (k >> 1) & 1, (k >> 2) & 1);
            float3 g = Corner(c + o);
            float v = dot(g, f - float3(o));
            float3 w = lerp(1.0 - u, u, float3(o));
            float3 dw = du * (float3(o) * 2.0 - 1.0);
            sum += g * (w.x * w.y * w.z) + v * dw * w.yzx * w.zxy;
            value += v * w.x * w.y * w.z;
        }
        return sum;
    }
};
FFlowNoise Noise;
float3 face = normalize(N);
float3 flow = float3(FlowXY, FlowZ.x);
float speed = FlowZ.y * 100.0;
#if PIXELSHADER
float wideA = length(ddx(P)), wideB = length(ddy(P));
float footprint = max(sqrt(wideA * wideB), max(wideA, wideB) / 4.0);
#else
float footprint = 0.0;
#endif
// The water carries its ripples: two copies half a cycle apart, cross-faded, so that they never stretch.
// Long enough for the eye to follow a ripple downstream: over 1.6 s they boiled on the spot (T239).
float cycle = frac(Time / 5.0);
float blend = abs(cycle * 2.0 - 1.0);
float3 slope = 0;
float lost = 0;
float froth = 0;
const float3x3 Turn = float3x3(0.00, 0.80, 0.60, -0.80, 0.36, -0.48, -0.60, -0.48, 0.64);
for (int c = 0; c < 2; ++c)
{
    float3 carried = P - flow * speed * (frac(cycle + 0.5 * c) - 0.5) * 5.0 + c * 317.0;
    float weight = c == 0 ? 1.0 - blend : blend;
    float3x3 R = Turn;
    for (int i = 0; i < 4; ++i)
    {
        float cell = 180.0 * pow(0.45, i);
        float keep = saturate((cell / max(footprint, 0.001) - 1.5) / 3.0);
        // Faster water is rougher.
        float rms = 0.045 + 0.02 * saturate(speed / 300.0) + 0.12 * White;
        float value;
        float3 g = Noise.Slope(mul(R, carried + Time * float3(3.0, -2.0, 2.5) * (i + 1)) / cell, value);
        slope += mul(g, R) * (rms / 0.705 * keep * weight);
        lost += 0.5 * rms * rms * (1.0 - keep * keep);
        R = mul(Turn, R);
    }
    // Not drawn out along the flow: 100 km from the centre, dot(P, flow) races wherever the flow turns.
    float a, b;
    Noise.Slope(carried / 90.0, a);
    Noise.Slope(carried / 31.0 + 5.1, b);
    froth += (a * 1.3 + b * 0.7) * weight;
}
slope += Rings + Solids;
slope -= face * dot(slope, face);
NormalOut = normalize(face - slope);
// Still water wears no foam; white water is almost covered.
float foam = saturate(White * 1.15 - 0.35 + froth * 1.3 * White) * saturate(White * 3.0);
foam = max(foam, RingFoam * saturate(0.6 + froth));
foam = max(foam, saturate(WakeFoam * 1.6 - 0.55 + froth * 0.9) * saturate(WakeFoam * 3.0));
foam = max(foam, SolidFoam * saturate(0.4 + froth) * saturate(0.25 + speed / 80.0));
// A few flecks of froth ride the calm reaches and tell which way they run.
foam = max(foam, 0.22 * saturate((froth - 0.46) * 2.5) * saturate(speed / 60.0));
Roughness = lerp(pow(pow(0.07, 4.0) + lost, 0.25), 0.65, foam);
Absorption = lerp(float3(0.0045, 0.0009, 0.0006), lerp(float3(0.009, 0.0045, 0.012), float3(0.006, 0.009, 0.016), Mud), Turbid);
Scattering = lerp(float3(0.00006, 0.00016, 0.00020), lerp(float3(0.002, 0.006, 0.002), float3(0.006, 0.0045, 0.002), Mud), Turbid);
// As on the sea (T174): a share of the scattered sunlight escapes the shadows.
float day = smoothstep(-0.02, 0.06, dot(WorldUp, SunDir));   // as on the sea (T241)
float3 spread = Scattering * lerp(1.0, @SPREAD@, day) * saturate(Side);
Absorption += spread;
Scattering -= spread;
float3 extinction = max(Absorption + Scattering, 0.00001);
float fresnel = 0.02 + 0.98 * pow(1.0 - saturate(dot(-normalize(Camera), WorldUp)), 5.0);
Glow = (SunLight * day + 3.14159 * SkyLight) * spread / extinction * (1.0 - exp(-extinction * 250.0))
       * (1.0 - fresnel) / 12.56637 * (1.0 - foam);
Coverage = foam;
return float3(0.75, 0.78, 0.80);
'''.replace('@SPREAD@', str(SHADOW_SPREAD))

river = new_material('M_PlanetRiver')
river.set_editor_property('two_sided', True)
river.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_SINGLE_LAYER_WATER)
position, normal = planet_space(river)
vertex = node(river, unreal.MaterialExpressionVertexColor, -1250, 200)
camera = node(river, unreal.MaterialExpressionSubtract, -1000, 350)
world = node(river, unreal.MaterialExpressionWorldPosition, -1250, 400)
eye = node(river, unreal.MaterialExpressionCameraPositionWS, -1250, 520)
MEL.connect_material_expressions(world, '', camera, 'A')
MEL.connect_material_expressions(eye, '', camera, 'B')
sources = {
    'P': (position, ''), 'N': (normal, ''), 'Camera': (camera, ''),
    'Time': (node(river, unreal.MaterialExpressionTime, -1000, 500), ''),
    'White': (vertex, 'R'), 'Turbid': (vertex, 'G'), 'Mud': (vertex, 'B'),
    'FlowXY': (node(river, unreal.MaterialExpressionTextureCoordinate, -1000, 600, coordinate_index=1), ''),
    'FlowZ': (node(river, unreal.MaterialExpressionTextureCoordinate, -1000, 660, coordinate_index=2), ''),
    'SunLight': (node(river, unreal.MaterialExpressionSkyAtmosphereLightIlluminance, -1000, 800), ''),
    'SunDir': (node(river, unreal.MaterialExpressionSkyAtmosphereLightDirection, -1000, 760), ''),
    'SkyLight': (node(river, unreal.MaterialExpressionSkyAtmosphereDistantLightScatteredLuminance, -1000, 850), ''),
    'Side': (node(river, unreal.MaterialExpressionTwoSidedSign, -1000, 900), ''),
    'WorldUp': (node(river, unreal.MaterialExpressionVertexNormalWS, -1000, 960), ''),
}
ring_slope, ring_shader, wake_shader = rings(river, world, eye, sources['WorldUp'][0], position)
sources['WakeFoam'] = (wake_shader, 'Wake')
sources['Rings'] = (ring_slope, '')
sources['RingFoam'] = (ring_shader, 'Foam')
busy = custom(river, 'return saturate(0.15 + White);', ['White'], [], -1250, 2560)
assert MEL.connect_material_expressions(vertex, 'R', busy, 'White')
solid_slope, solid_shader = solids(river, world, eye, sources['WorldUp'][0], position, busy)
sources['Solids'] = (solid_slope, '')
sources['SolidFoam'] = (solid_shader, 'Foam')
shader = custom(river, RIVER, list(sources),
                [('NormalOut', unreal.CustomMaterialOutputType.CMOT_FLOAT3),
                 ('Roughness', unreal.CustomMaterialOutputType.CMOT_FLOAT1),
                 ('Scattering', unreal.CustomMaterialOutputType.CMOT_FLOAT3),
                 ('Absorption', unreal.CustomMaterialOutputType.CMOT_FLOAT3),
                 ('Coverage', unreal.CustomMaterialOutputType.CMOT_FLOAT1),
                 ('Glow', unreal.CustomMaterialOutputType.CMOT_FLOAT3)], -600, 0)
for pin, (source, output) in sources.items():
    assert MEL.connect_material_expressions(source, output, shader, pin), pin
water = node(river, unreal.MaterialExpressionSingleLayerWaterMaterialOutput, -100, 100)
assert MEL.connect_material_expressions(shader, 'Scattering', water, 'ScatteringCoefficients')
assert MEL.connect_material_expressions(shader, 'Absorption', water, 'AbsorptionCoefficients')
# The light of the sky in the water is worked out, not cast: 0 for a stream in a cave (PlanetSitesView.cpp).
open_sky = node(river, unreal.MaterialExpressionScalarParameter, -400, 420, parameter_name='OpenSky', default_value=1.0)
lit = node(river, unreal.MaterialExpressionMultiply, -200, 400)
assert MEL.connect_material_expressions(shader, 'Glow', lit, 'A') and MEL.connect_material_expressions(open_sky, '', lit, 'B')
assert MEL.connect_material_property(lit, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.connect_material_property(shader, '', unreal.MaterialProperty.MP_BASE_COLOR)
MEL.connect_material_property(shader, 'Coverage', unreal.MaterialProperty.MP_OPACITY)
MEL.connect_material_property(shader, 'Roughness', unreal.MaterialProperty.MP_ROUGHNESS)
to_world_normal(river, shader, 'NormalOut', -200, 250)
MEL.recompile_material(river)

# ---------------------------------------------------------------- footprints and ruts (deferred decal)
mark = new_material('M_PlanetMark')
mark.set_editor_property('material_domain', unreal.MaterialDomain.MD_DEFERRED_DECAL)
mark.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
mark.set_editor_property('tangent_space_normal', True)
MARK = r'''
float2 d = UV * 2.0 - 1.0;
// A ragged edge: a sole never leaves a perfect oval.
float r2 = dot(d, d) * (1.0 + 0.22 * sin(d.x * 9.0 + d.y * 4.0) * sin(d.y * 11.0));
float hollow = saturate(1.0 - r2);
// Snow keeps the blue light of its depth; sand is only a little darker, the shade of the hollow.
Opacity = smoothstep(0.0, 0.5, hollow) * lerp(0.3, 0.72, Snow);
// The rim of the hollow leans toward its centre.
NormalOut = normalize(float3(-d * smoothstep(0.1, 0.9, r2) * hollow * lerp(9.0, 4.0, Snow), 1.0));
return lerp(float3(0.075, 0.05, 0.03), float3(0.33, 0.39, 0.52), Snow);
'''
uv = node(mark, unreal.MaterialExpressionTextureCoordinate, -800, 0)
deep = node(mark, unreal.MaterialExpressionScalarParameter, -800, 150, parameter_name='Snow', default_value=1.0)
shape = custom(mark, MARK, ['UV', 'Snow'], [('Opacity', unreal.CustomMaterialOutputType.CMOT_FLOAT1),
                                   ('NormalOut', unreal.CustomMaterialOutputType.CMOT_FLOAT3)], -500, 0)
MEL.connect_material_expressions(uv, '', shape, 'UV')
MEL.connect_material_expressions(deep, '', shape, 'Snow')
MEL.connect_material_property(shape, '', unreal.MaterialProperty.MP_BASE_COLOR)
MEL.connect_material_property(shape, 'Opacity', unreal.MaterialProperty.MP_OPACITY)
MEL.connect_material_property(shape, 'NormalOut', unreal.MaterialProperty.MP_NORMAL)
MEL.recompile_material(mark)

for material in (terrain, ocean, curl_skin, river, mark):
    unreal.EditorAssetLibrary.save_loaded_asset(material)
    stats = MEL.get_statistics(material)
    print(material.get_name(), 'ps instructions', stats.num_pixel_shader_instructions, 'samplers', stats.num_samplers)
