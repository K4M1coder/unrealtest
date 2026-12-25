// The settled-snow law (PlanetSnow in PlanetWetness.cpp, docs/veille/neige.md): keep the two equal.
// Pasted at the top of the custom nodes that lay snow: terrain, vegetation and rocks, bodies and objects.
struct FSnowLaw
{
    float Hash(float3 c)
    {
        c = frac(c * 0.3183099 + 0.1);
        c *= 17.0;
        return frac(c.x * c.y * c.z * (c.x + c.y + c.z));
    }
    float Value(float3 p)
    {
        float3 i = floor(p);
        float3 f = frac(p);
        f = f * f * (3.0 - 2.0 * f);
        float a = lerp(lerp(Hash(i), Hash(i + float3(1, 0, 0)), f.x), lerp(Hash(i + float3(0, 1, 0)), Hash(i + float3(1, 1, 0)), f.x), f.y);
        float b = lerp(lerp(Hash(i + float3(0, 0, 1)), Hash(i + float3(1, 0, 1)), f.x), lerp(Hash(i + float3(0, 1, 1)), Hash(i + float3(1, 1, 1)), f.x), f.y);
        return lerp(a, b, f.z);
    }
    // Speckle when the cover is light, patches a hand to a metre wide as it grows; spread back to an even 0..1.
    float Noise(float3 p, float cover)
    {
        float fine = Value(p / 2.5) * 0.65 + Value(p / 6.0) * 0.35;
        float patch = Value(p / 45.0) * 0.6 + Value(p / 14.0) * 0.4;
        float n = lerp(fine, patch, smoothstep(0.1, 0.5, cover));
        return smoothstep(0.22, 0.78, n);
    }
    float Lean(float cover, float up)
    {
        return max(smoothstep(0.1, 0.9, up), up > -0.2 ? 0.35 * smoothstep(0.85, 1.0, cover) : 0.0);
    }
    // The same for what moves (bodies, plants). p sticks to the surface; pixel is the size of a pixel there, cm: patches smaller than that
    // turn into their mean, they flickered as soon as the eye moved (D207).
    float MaskAt(float cover, float up, float3 p, float pixel, out float depth)
    {
        float lean = Lean(cover, up);
        depth = 30.0 * cover * cover * cover * lean;
        float small = lerp(3.5, 20.0, smoothstep(0.1, 0.5, cover));
        float gone = smoothstep(0.25, 1.0, pixel / small);
        return saturate((cover * lean - lerp(Noise(p, cover), 0.5, gone) * 0.9) / lerp(0.1, 0.9, gone) + 0.5 * gone);
    }
    // 1 where snow lies. depth is its thickness in cm.
    float Mask(float cover, float up, float shelter, float3 p, out float depth)
    {
        float lean = Lean(cover, up);
        depth = 30.0 * cover * cover * cover * lean;
        float reach = cover * lean * (1.0 - saturate(shelter));
        return saturate((reach - Noise(p, cover) * 0.9) / 0.1);
    }
};
FSnowLaw SnowLaw;
