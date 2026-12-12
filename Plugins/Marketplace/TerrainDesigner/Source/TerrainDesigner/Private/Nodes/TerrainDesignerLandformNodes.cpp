// Copyright 2026 Anjo. All Rights Reserved.

#include "Nodes/TerrainDesignerLandformNodes.h"

#include "Noise/TerrainNoise.h"
#include "Level/TerrainDesignerLevelSpace.h"
#include "TerrainDesignerGraphAsset.h"

#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"

#define LOCTEXT_NAMESPACE "TerrainDesignerLandformNodes"

using namespace TerrainNoise;

const FName UTerrainDesignerLandmassNode::LandPinName(TEXT("Land"));
const FName UTerrainDesignerValleyNode::FloorPinName(TEXT("Floor"));

namespace
{
    using FInputs = TConstArrayView<const FTerrainHeightfield*>;
    using FOutputs = TArray<FTerrainHeightfield>;

    FVector2f SeedOffset(uint32 Seed)
    {
        return FVector2f(Hash01(Pcg(Seed * 7u + 3u)) * 1000.0f, Hash01(Pcg(Seed * 7u + 5u)) * 1000.0f);
    }

    // World position in meters from the terrain center.
    FORCEINLINE FVector2f WorldMeters(const FTerrainDesignerEvalContext& Context, float U, float V)
    {
        return FVector2f((U - 0.5f) * Context.TerrainScaleMeters, (V - 0.5f) * Context.TerrainScaleMeters);
    }

    FORCEINLINE float Saturate(float V) { return FMath::Clamp(V, 0.0f, 1.0f); }

    // Remaps fBm (clustered around 0.5) to a fuller 0..1 range.
    FORCEINLINE float Spread(float N) { return Saturate((N - 0.5f) * 2.5f + 0.5f); }

    // A wandering line from Start to End. Distance queries are approximate
    // (the meander is a sideways offset of the straight line) but smooth.
    struct FPath
    {
        FVector2f A, Dir, Perp;
        float Length = 1.0f;
        float Meander = 0.0f;
        float MeanderWavelength = 1000.0f;
        uint32 Seed = 0;

        FPath(FVector2D Start, FVector2D End, float InMeander, float InWavelength, uint32 InSeed)
        {
            A = FVector2f(Start);
            const FVector2f Delta = FVector2f(End) - A;
            Length = FMath::Max(1.0f, Delta.Size());
            Dir = Delta / Length;
            Perp = FVector2f(-Dir.Y, Dir.X);
            Meander = InMeander;
            MeanderWavelength = FMath::Max(1.0f, InWavelength);
            Seed = InSeed;
        }

        // Sideways offset at distance Along; zero at both ends.
        float Offset(float Along) const
        {
            if (Meander <= 0.0f)
            {
                return 0.0f;
            }
            const float T = Saturate(Along / Length);
            const float N = Fbm(FVector2f(Along / MeanderWavelength, 3.7f), Seed ^ 0x2C1B3C6Du, 3) * 2.0f - 1.0f;
            return N * 2.0f * Meander * FMath::Sin(T * UE_PI);
        }

        FVector2f PointAt(float T) const
        {
            const float Along = T * Length;
            return A + Dir * Along + Perp * Offset(Along);
        }

        // Distance to the line (meters), and the clamped position along it (0..1).
        void Query(FVector2f P, float& OutDistance, float& OutT) const
        {
            const FVector2f Rel = P - A;
            const float Along = FVector2f::DotProduct(Rel, Dir);
            const float Clamped = FMath::Clamp(Along, 0.0f, Length);
            const float Side = FVector2f::DotProduct(Rel, Perp) - Offset(Clamped);
            const float Over = Along - Clamped; // beyond the ends: rounded caps
            OutDistance = FMath::Sqrt(Side * Side + Over * Over);
            OutT = Clamped / Length;
        }
    };

    // The Start / End line, or level splines when the node's Path Spline is set.
    // An actor may hold several spline components (e.g. branching ranges); each
    // one is its own path, and every pixel uses the nearest of them.
    struct FPathSource
    {
        FPath Line;
        TArray<TerrainDesignerLevel::FPolyline> Splines;
        TArray<float> Lengths; // per spline, meters

        bool HasSpline() const { return !Splines.IsEmpty(); }
        int32 NumPaths() const { return HasSpline() ? Splines.Num() : 1; }
        float LengthOf(int32 Path) const { return HasSpline() ? Lengths[Path] : Line.Length; }
        FVector2f PointAt(int32 Path, float T) const
        {
            return HasSpline() ? TerrainDesignerLevel::PointAlong(Splines[Path], T) : Line.PointAt(T);
        }
    };

    // Game thread: samples the splines (if any). OutHash changes when they do.
    FPathSource MakePathSource(const UEdGraphNode* Node, const TSoftObjectPtr<AActor>& Actor, const FPath& Line, uint32& OutHash)
    {
        FPathSource Source{ Line };
        if (!Actor.IsNull())
        {
            const UTerrainDesignerGraphAsset* Asset = TerrainDesignerLevel::GetOwningAsset(Node);
            const float Spacing = Asset ? Asset->TerrainScaleMeters / 2048.0f : 2.0f;
            TerrainDesignerLevel::SampleSplines(TerrainDesignerLevel::FindActors(Actor, NAME_None),
                TerrainDesignerLevel::GetTerrainCenterCm(Asset), FMath::Max(0.5f, Spacing), Source.Splines);
            Source.Splines.RemoveAll([](const TerrainDesignerLevel::FPolyline& P) { return P.Points.Num() < 2; });
            for (const TerrainDesignerLevel::FPolyline& Polyline : Source.Splines)
            {
                Source.Lengths.Add(FMath::Max(1.0f, TerrainDesignerLevel::Length2D(Polyline)));
            }
        }
        OutHash = TerrainDesignerLevel::HashPolylines(Source.Splines);
        return Source;
    }

    // Spline paths are rasterized once per evaluation (distance, position along
    // the nearest spline and which spline that is).
    struct FPathField
    {
        TArray<float> Distance;
        TArray<float> Along;
        TArray<int32> PathIndex;

        void Build(const FPathSource& Source, const FTerrainDesignerEvalContext& Context, float MaxDistanceMeters)
        {
            if (Source.HasSpline())
            {
                TerrainDesignerLevel::RasterizeDistance(Source.Splines, Context, MaxDistanceMeters, Distance, &Along, nullptr, &PathIndex);
            }
        }

        void Query(const FPathSource& Source, FVector2f World, int32 Index, float& OutDistance, float& OutT, int32& OutPath) const
        {
            if (Source.HasSpline())
            {
                OutDistance = Distance[Index];
                OutT = Along[Index];
                OutPath = PathIndex[Index];
            }
            else
            {
                Source.Line.Query(World, OutDistance, OutT);
                OutPath = 0;
            }
        }
    };

    bool IsPathSplineObject(const TSoftObjectPtr<AActor>& PathSpline, const UObject* Object)
    {
        const AActor* Actor = Cast<AActor>(Object);
        if (const UActorComponent* Component = Cast<UActorComponent>(Object))
        {
            Actor = Component->GetOwner();
        }
        return Actor && !PathSpline.IsNull() && PathSpline.Get() == Actor;
    }
}

bool UTerrainDesignerMountainRangeNode::DependsOnLevelObject(const UObject* Object) const
{
    return IsPathSplineObject(PathSpline, Object);
}

bool UTerrainDesignerValleyNode::DependsOnLevelObject(const UObject* Object) const
{
    return IsPathSplineObject(PathSpline, Object);
}

FText UTerrainDesignerLandformNodeBase::GetMenuCategory() const
{
    return LOCTEXT("Category", "Landforms");
}

// ---------------------------------------------------------------------------
// Landmass
// ---------------------------------------------------------------------------

TSharedPtr<FTerrainOp> UTerrainDesignerLandmassNode::CreateOp() const
{
    const float LocalFeature = FMath::Max(10.0f, FeatureSizeMeters);
    const float LocalCoverage = Saturate(Coverage);
    const ETerrainLandmassEdge LocalEdge = Edge;
    const float LocalFalloff = FMath::Max(0.0f, EdgeFalloffMeters);
    const float LocalHeight = Saturate(Height);
    const float LocalRoughness = Saturate(Roughness);
    const uint32 LocalSeed = uint32(FMath::Max(0, Seed));

    return MakeTerrainOp([=](const FTerrainDesignerEvalContext& Context, FInputs, FOutputs& Outputs, FString& OutError)
    {
        const int32 Size = Context.Resolution;
        if (!Outputs[0].Initialize(Size) || !Outputs[1].Initialize(Size))
        {
            OutError = TEXT("Invalid resolution.");
            return false;
        }
        const FVector2f Offset = SeedOffset(LocalSeed);
        const int32 Octaves = 4 + FMath::RoundToInt32(LocalRoughness * 4.0f);
        const float MinW = 2.0f * Context.PixelSizeMeters() / LocalFeature;
        const float Gain = FMath::Lerp(0.4f, 0.55f, LocalRoughness);
        const float Bias = (LocalCoverage - 0.5f) * 1.6f;

        TerrainOpUtils::ForEachPixel(Context, Size, [&](int32, int32, float U, float V, int32 Index)
        {
            const FVector2f P = WorldMeters(Context, U, V) / LocalFeature + Offset;
            const FVector2f Warped = P + WarpOffset(P * 0.5f, LocalSeed ^ 0x7F4A7C15u, 3) * (0.7f * LocalRoughness);
            // Signed land value: > 0 is land.
            float Land = (Fbm(Warped, LocalSeed, Octaves, 2.0f, Gain, MinW) - 0.5f) * 3.0f + Bias;

            if (LocalEdge != ETerrainLandmassEdge::None && LocalFalloff > 0.0f)
            {
                const float Border = FMath::Min(FMath::Min(U, 1.0f - U), FMath::Min(V, 1.0f - V)) * Context.TerrainScaleMeters;
                const float E = FMath::SmoothStep(0.0f, LocalFalloff, Border);
                Land = LocalEdge == ETerrainLandmassEdge::Island
                    ? Land * E - (1.0f - E) * 1.5f
                    : FMath::Lerp(-0.2f, Land, E);
            }

            // Lowlands stay flat at 0 (plains / sea floor), uplands rise smoothly.
            Outputs[0].Data[Index] = LocalHeight * FMath::SmoothStep(0.0f, 1.0f, Saturate(Land / 1.2f));
            Outputs[1].Data[Index] = FMath::SmoothStep(-0.04f, 0.04f, Land);
        });
        return true;
    });
}

// ---------------------------------------------------------------------------
// Mountain Range
// ---------------------------------------------------------------------------

TSharedPtr<FTerrainOp> UTerrainDesignerMountainRangeNode::CreateOp() const
{
    const float LocalWidth = FMath::Max(10.0f, WidthMeters);
    uint32 PathHash = 0;
    const FPathSource Path = MakePathSource(this, PathSpline,
        FPath(StartMeters, EndMeters, FMath::Max(0.0f, MeanderMeters), LocalWidth * 2.5f, uint32(FMath::Max(0, Seed))), PathHash);
    const float LocalHeight = Saturate(Height);
    const float LocalSpacing = FMath::Max(10.0f, PeakSpacingMeters);
    const float LocalVariation = Saturate(PeakVariation);
    const float S = Saturate(Smoothness);
    const uint32 LocalSeed = uint32(FMath::Max(0, Seed));
    const float LocalDetailScale = FMath::Max(1.0f, DetailScaleMeters);

    TSharedRef<FTerrainOp> Op = MakeTerrainOp([=](const FTerrainDesignerEvalContext& Context, FInputs, FOutputs& Outputs, FString& OutError)
    {
        if (!Outputs[0].Initialize(Context.Resolution))
        {
            OutError = TEXT("Invalid resolution.");
            return false;
        }
        FTerrainHeightfield& Out = Outputs[0];
        const FVector2f Offset = SeedOffset(LocalSeed);
        const float HalfWidth = LocalWidth * 0.5f;
        FPathField Field;
        Field.Build(Path, Context, HalfWidth);
        const float BodyExponent = FMath::Lerp(1.6f, 1.15f, S);
        const float DetailFloor = FMath::Lerp(0.45f, 0.62f, S);
        const float Gain = FMath::Lerp(0.5f, 0.4f, S);
        const float Sharpness = FMath::Lerp(2.2f, 1.4f, S);
        const int32 Octaves = 7 - FMath::RoundToInt32(S * 2.0f);
        // Band limit in detail-domain units (D = meters / (0.7 * Width)).
        const float MinW = FMath::Max(2.0f * Context.PixelSizeMeters(), LocalDetailScale) / (LocalWidth * 0.7f);

        TerrainOpUtils::ForEachPixel(Context, Out.Size, [&](int32, int32, float U, float V, int32 Index)
        {
            const FVector2f W = WorldMeters(Context, U, V);
            float Distance, T;
            int32 PathI;
            Field.Query(Path, W, Index, Distance, T, PathI);
            const float X = Distance / HalfWidth;
            if (X >= 1.0f)
            {
                Out.Data[Index] = 0.0f;
                return;
            }

            // Cross-section: broad foothills rising to the crest.
            const float Body = FMath::Pow(1.0f - FMath::SmoothStep(0.0f, 1.0f, X), BodyExponent);

            // Peaks and saddles along the ridge.
            const float Along = Spread(Fbm(FVector2f(T * Path.LengthOf(PathI) / LocalSpacing, 11.3f + 17.0f * PathI) + Offset, LocalSeed + 5u, 3));
            const float Peaks = FMath::Lerp(1.0f - LocalVariation, 1.0f, Along);
            const float EndTaper = FMath::Lerp(0.35f, 1.0f,
                FMath::SmoothStep(0.0f, 0.15f, T) * FMath::SmoothStep(0.0f, 0.15f, 1.0f - T));

            // Spurs and side ridges (ridged noise), damped on steep ground when smooth.
            const FVector2f D = W / (LocalWidth * 0.7f) + Offset;
            const float R = Ridged(D, LocalSeed, Octaves, 2.0f, Gain, Sharpness, 0.25f * S, MinW);
            const float E = S > 0.0f ? ErodedFbm(D, LocalSeed + 9u, Octaves, 2.0f, Gain, 1.5f, MinW) : R;
            const float Detail = FMath::Lerp(R, E, S * 0.5f);

            Out.Data[Index] = LocalHeight * Body * Peaks * EndTaper * FMath::Lerp(DetailFloor, 1.0f, Detail);
        });

        const float BlurPixels = Context.MetersToPixels(S * S * 0.01f * LocalWidth);
        if (BlurPixels >= 0.5f)
        {
            TerrainOpUtils::GaussianBlur(Out, BlurPixels);
        }
        return true;
    });
    Op->DataHash = PathHash;
    return Op;
}

// ---------------------------------------------------------------------------
// Hills
// ---------------------------------------------------------------------------

TSharedPtr<FTerrainOp> UTerrainDesignerHillsNode::CreateOp() const
{
    const float LocalSize = FMath::Max(10.0f, SizeMeters);
    const float LocalHeight = Saturate(Height);
    const float Threshold = FMath::Lerp(0.62f, 0.25f, Saturate(Density));
    const float LocalDetail = Saturate(Detail);
    const uint32 LocalSeed = uint32(FMath::Max(0, Seed));
    const float LocalDetailScale = FMath::Max(1.0f, DetailScaleMeters);

    return MakeTerrainOp([=](const FTerrainDesignerEvalContext& Context, FInputs, FOutputs& Outputs, FString& OutError)
    {
        if (!Outputs[0].Initialize(Context.Resolution))
        {
            OutError = TEXT("Invalid resolution.");
            return false;
        }
        FTerrainHeightfield& Out = Outputs[0];
        const float MinMeters = FMath::Max(2.0f * Context.PixelSizeMeters(), LocalDetailScale);
        const FVector2f Offset = SeedOffset(LocalSeed);
        TerrainOpUtils::ForEachPixel(Context, Out.Size, [&](int32, int32, float U, float V, int32 Index)
        {
            const FVector2f W = WorldMeters(Context, U, V);
            const float N = Spread(Fbm(W / LocalSize + Offset, LocalSeed, 4, 2.0f, 0.4f, MinMeters / LocalSize));
            // Rounded humps above the threshold, flat ground between them.
            const float Hump = FMath::SmoothStep(0.0f, 1.0f, Saturate((N - Threshold) / FMath::Max(0.05f, 1.0f - Threshold)));
            float H = Hump;
            if (LocalDetail > 0.0f)
            {
                const float Bumps = Fbm(W / (LocalSize * 0.25f) + Offset, LocalSeed + 3u, 4, 2.0f, 0.5f, MinMeters / (LocalSize * 0.25f)) - 0.5f;
                H += Bumps * 0.4f * LocalDetail * (0.3f + 0.7f * Hump);
            }
            Out.Data[Index] = LocalHeight * Saturate(H);
        });
        return true;
    });
}

// ---------------------------------------------------------------------------
// Plateau
// ---------------------------------------------------------------------------

TSharedPtr<FTerrainOp> UTerrainDesignerPlateauNode::CreateOp() const
{
    const float LocalSize = FMath::Max(10.0f, SizeMeters);
    const float LocalHeight = Saturate(Height);
    const float Threshold = FMath::Lerp(0.72f, 0.3f, Saturate(Coverage));
    // Cliff band in noise units: noise changes by ~1 per feature size.
    const float Band = FMath::Max(0.005f, FMath::Max(1.0f, CliffWidthMeters) / LocalSize * 0.6f);
    const int32 LocalTiers = FMath::Clamp(Tiers, 1, 6);
    const uint32 LocalSeed = uint32(FMath::Max(0, Seed));

    return MakeTerrainOp([=](const FTerrainDesignerEvalContext& Context, FInputs, FOutputs& Outputs, FString& OutError)
    {
        if (!Outputs[0].Initialize(Context.Resolution))
        {
            OutError = TEXT("Invalid resolution.");
            return false;
        }
        FTerrainHeightfield& Out = Outputs[0];
        const FVector2f Offset = SeedOffset(LocalSeed);
        const float TierStep = (1.0f - Threshold) / float(LocalTiers + 1);
        const float MinW = 2.0f * Context.PixelSizeMeters() / LocalSize;
        TerrainOpUtils::ForEachPixel(Context, Out.Size, [&](int32, int32, float U, float V, int32 Index)
        {
            const FVector2f P = WorldMeters(Context, U, V) / LocalSize + Offset;
            const FVector2f Warped = P + WarpOffset(P * 0.7f, LocalSeed ^ 0x3C6EF372u, 3) * 0.25f;
            const float N = Spread(Fbm(Warped, LocalSeed, 5, 2.0f, 0.5f, MinW));
            float H = 0.0f;
            for (int32 Tier = 0; Tier < LocalTiers; ++Tier)
            {
                const float Level = Threshold + Tier * TierStep;
                H += FMath::SmoothStep(Level - Band, Level + Band, N);
            }
            Out.Data[Index] = LocalHeight * H / float(LocalTiers);
        });
        return true;
    });
}

// ---------------------------------------------------------------------------
// Valley
// ---------------------------------------------------------------------------

TSharedPtr<FTerrainOp> UTerrainDesignerValleyNode::CreateOp() const
{
    const float LocalWidth = FMath::Max(5.0f, WidthMeters);
    uint32 PathHash = 0;
    const FPathSource Path = MakePathSource(this, PathSpline,
        FPath(StartMeters, EndMeters, FMath::Max(0.0f, MeanderMeters), LocalWidth * 4.0f, uint32(FMath::Max(0, Seed))), PathHash);
    const ETerrainValleyShape LocalShape = Shape;
    const float LocalDepth = FMath::Max(0.0f, DepthMeters);
    const float LocalDrop = FMath::Max(0.0f, FloorDropMeters);

    TSharedRef<FTerrainOp> Op = MakeTerrainOp([=](const FTerrainDesignerEvalContext& Context, FInputs Inputs, FOutputs& Outputs, FString&)
    {
        const FTerrainHeightfield& Input = *Inputs[0];
        const FTerrainHeightfield* Mask = Inputs[1];
        const int32 Size = Input.Size;
        Outputs[0].Initialize(Size);
        Outputs[1].Initialize(Size);

        // Floor profile along the path: input height at the centerline minus
        // depth, made monotonic (running minimum) and tilted by Floor Drop so
        // the valley always drains from Start to End. One profile per spline
        // (each drains towards its own end point).
        constexpr int32 NumSamples = 1024;
        TArray<float> Floor;
        Floor.SetNumUninitialized(NumSamples * Path.NumPaths());
        const float DepthN = LocalDepth / Context.TerrainHeightMeters;
        const float DropN = LocalDrop / Context.TerrainHeightMeters;
        for (int32 PathI = 0; PathI < Path.NumPaths(); ++PathI)
        {
            float Running = TNumericLimits<float>::Max();
            for (int32 I = 0; I < NumSamples; ++I)
            {
                const float T = float(I) / float(NumSamples - 1);
                const FVector2f C = Path.PointAt(PathI, T);
                const float CU = Saturate(C.X / Context.TerrainScaleMeters + 0.5f);
                const float CV = Saturate(C.Y / Context.TerrainScaleMeters + 0.5f);
                Running = FMath::Min(Running, Input.SampleUV(CU, CV) - DepthN);
                Floor[PathI * NumSamples + I] = Running - DropN * T;
            }
        }

        const float HalfWidth = LocalWidth * 0.5f;
        FPathField Field;
        Field.Build(Path, Context, HalfWidth);
        TerrainOpUtils::ForEachPixel(Context, Size, [&](int32, int32, float U, float V, int32 Index)
        {
            const float H = Input.Data[Index];
            float Distance, T;
            int32 PathI;
            Field.Query(Path, WorldMeters(Context, U, V), Index, Distance, T, PathI);
            const float X = Distance / HalfWidth;
            if (X >= 1.0f)
            {
                Outputs[0].Data[Index] = H;
                Outputs[1].Data[Index] = 0.0f;
                return;
            }

            // Cross-section weight: 1 on the floor, 0 at the rim.
            float Profile = 0.0f;
            switch (LocalShape)
            {
            case ETerrainValleyShape::VShaped:
                Profile = FMath::Pow(1.0f - FMath::SmoothStep(0.0f, 1.0f, X), 1.3f);
                break;
            case ETerrainValleyShape::UShaped:
                Profile = 1.0f - FMath::SmoothStep(0.4f, 1.0f, X);
                Profile = Profile * Profile * (3.0f - 2.0f * Profile);
                break;
            case ETerrainValleyShape::Canyon:
                Profile = FMath::Max(1.0f - FMath::SmoothStep(0.22f, 0.36f, X),
                                     0.12f * (1.0f - FMath::SmoothStep(0.36f, 1.0f, X)));
                break;
            }
            if (Mask)
            {
                Profile *= Saturate(Mask->Data[Index]);
            }

            const float FloorH = Floor[PathI * NumSamples + FMath::Clamp(FMath::RoundToInt32(T * (NumSamples - 1)), 0, NumSamples - 1)];
            Outputs[0].Data[Index] = FMath::Min(H, FMath::Lerp(H, FloorH, Profile));
            Outputs[1].Data[Index] = FMath::SmoothStep(0.75f, 0.97f, Profile);
        });
        return true;
    });
    Op->DataHash = PathHash;
    return Op;
}

#undef LOCTEXT_NAMESPACE
