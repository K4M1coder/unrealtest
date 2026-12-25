// The middle and high clouds as volumes inside the engine's cloud layer (build_clouds.py). Where they are and how thick comes from
// RT_PlanetCloudMap (build_cloud_shadow.py), drawn with the noise of the sheets that take over farther on: see sheet_noise.hlsl.
struct FUpper
{
    Texture2D Map; SamplerState MapSampler;
    float3 P, Viewer, Anchor, East, North;
    float HalfAngle, Age, Reach, Volume;

    /** Thickness of the sheet over this place, 0 where the flat sheet draws it. */
    float Body(int k, float R)
    {
        float3 up = normalize(P);
        float share = Volume * (1.0 - smoothstep(0.75, 1.0, length(up - Viewer) * R / Reach));
        if (share <= 0.0) return 0.0;
        FSheetNoise Noise;
        float3 then = normalize(Noise.Carried(up * R, k, Age));
        float2 uv = float2(dot(then, East), dot(then, North)) / (max(dot(then, Anchor), 0.1) * HalfAngle);
        return share * Map.SampleLevel(MapSampler, uv * 0.5 + 0.5, 0)[k];
    }
};
