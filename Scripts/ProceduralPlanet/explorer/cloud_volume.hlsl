// The middle and high clouds as volumes inside the engine's cloud layer (build_clouds.py), wherever they are and from wherever they
// are seen: no cloud is a sheet (R156). Where they are and how thick comes from two maps (build_cloud_shadow.py): one of 40 km around
// the viewer, one of the whole face of the planet he can see.
struct FUpper
{
    Texture2D Map; SamplerState MapSampler;
    Texture2D Globe; SamplerState GlobeSampler;
    float3 P, Anchor, East, North, GlobeAnchor, GlobeEast, GlobeNorth;
    float HalfAngle, Age, GlobeAge, GlobeSpan;

    /** Thickness of the clouds of a storey over this place. */
    float Body(int k, float R)
    {
        FSheetNoise Noise;
        float3 at = normalize(P) * R;
        float3 then = normalize(Noise.Carried(at, k, Age));
        float2 uv = float2(dot(then, East), dot(then, North)) / (max(dot(then, Anchor), 0.1) * HalfAngle);
        float2 side = abs(uv);
        float near = 1.0 - smoothstep(0.75, 0.95, max(side.x, side.y));
        if (dot(then, Anchor) < 0.5) near = 0.0;
        float body = near > 0.0 ? near * Map.SampleLevel(MapSampler, uv * 0.5 + 0.5, 0)[k] : 0.0;
        if (near < 1.0)
        {
            // Equal areas: the same fineness from the middle to the edge.
            then = normalize(Noise.Carried(at, k, GlobeAge));
            uv = float2(dot(then, GlobeEast), dot(then, GlobeNorth)) * sqrt(2.0 / max(1.0 + dot(then, GlobeAnchor), 0.01)) / GlobeSpan;
            body += (1.0 - near) * Globe.SampleLevel(GlobeSampler, uv * 0.5 + 0.5, 0)[k];
        }
        return body;
    }
};
