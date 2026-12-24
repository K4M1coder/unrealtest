// Where the middle and high clouds are: read by the sheets (build_high_clouds.py) and by their shadow (build_cloud_shadow.py).
struct FSheetNoise
{
    uint3 Hash(uint3 v)
    {
        v = v * 1664525u + 1013904223u;
        v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
        v ^= v >> 16u;
        v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
        return v;
    }
    // Perlin noise, about -0.7 to 0.7, standard deviation 0.25.
    float At(float3 q)
    {
        int3 c = int3(floor(q));
        float3 f = frac(q);
        float3 u = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
        float sum = 0;
        for (int k = 0; k < 8; ++k)
        {
            int3 o = int3(k & 1, (k >> 1) & 1, (k >> 2) & 1);
            float3 g = float3(Hash(asuint(c + o))) / 2147483647.5 - 1.0;
            float3 w = lerp(1.0 - u, u, float3(o));
            sum += dot(g, f - float3(o)) * (w.x * w.y * w.z);
        }
        return sum;
    }
    /** How present the clouds of a sheet are around q, a place on it carried by the wind: 0 to 1. */
    float Presence(float3 q, float High, float cover)
    {
        float field = 0.8 * At(q / 4.0e6 + High * 17.0) + 0.6 * At(q / 9.0e5 + High * 31.0) + 0.35 * At(q / 3.5e5 + High * 43.0);
        return smoothstep(0.0, 0.5, field + (cover - 0.5) * 1.5 + 0.2);
    }
    /** Where the clouds now over at were at the start: each sheet has its own wind. */
    float3 Carried(float3 at, float High, float Time)
    {
        return at + (High > 0.5 ? float3(2300.0, -1500.0, 900.0) : float3(-700.0, 1100.0, 500.0)) * Time;
    }
    /** The cells of the middle sheet are bent by slow eddies. */
    float3 Bent(float3 q)
    {
        return q + float3(At(q / 3.0e5 + 5.3), At(q / 3.0e5 + 13.1), At(q / 3.0e5 + 29.7)) * 9.0e4;
    }
};
