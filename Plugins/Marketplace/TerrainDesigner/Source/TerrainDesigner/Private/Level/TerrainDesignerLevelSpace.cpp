// Copyright 2026 Anjo. All Rights Reserved.

#include "Level/TerrainDesignerLevelSpace.h"

#include "TerrainDesignerGraphAsset.h"

#include "Async/ParallelFor.h"
#include "Components/SplineComponent.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "Landscape.h"
#include "LandscapeInfo.h"

namespace TerrainDesignerLevel
{
    UWorld* GetEditorWorld()
    {
        return GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
    }

    UTerrainDesignerGraphAsset* GetOwningAsset(const UEdGraphNode* Node)
    {
        return Node ? Node->GetTypedOuter<UTerrainDesignerGraphAsset>() : nullptr;
    }

    FVector2D GetTerrainCenterCm(const UTerrainDesignerGraphAsset* Asset)
    {
        UWorld* World = GetEditorWorld();
        const ALandscape* Landscape = Asset ? Asset->TargetLandscape.Get() : nullptr;
        if (!Landscape || Landscape->GetWorld() != World)
        {
            return FVector2D::ZeroVector;
        }
        ULandscapeInfo* Info = Landscape->GetLandscapeInfo();
        int32 MinX, MinY, MaxX, MaxY;
        if (!Info || !Info->GetLandscapeExtent(MinX, MinY, MaxX, MaxY))
        {
            return FVector2D::ZeroVector;
        }
        const FTransform Transform = Landscape->GetActorTransform();
        const FVector Center = Transform.TransformPosition(FVector(0.5 * (MinX + MaxX), 0.5 * (MinY + MaxY), 0.0));
        return FVector2D(Center.X, Center.Y);
    }

    TArray<AActor*> FindActors(const TSoftObjectPtr<AActor>& Actor, FName Tag)
    {
        TArray<AActor*> Result;
        UWorld* World = GetEditorWorld();
        if (!World)
        {
            return Result;
        }
        if (AActor* Direct = Actor.Get())
        {
            if (Direct->GetWorld() == World)
            {
                Result.Add(Direct);
            }
        }
        if (!Tag.IsNone())
        {
            for (TActorIterator<AActor> It(World); It; ++It)
            {
                if (It->ActorHasTag(Tag))
                {
                    Result.AddUnique(*It);
                }
            }
        }
        // Stable order so the hash does not depend on iteration order.
        Result.Sort([](const AActor& A, const AActor& B) { return A.GetPathName() < B.GetPathName(); });
        return Result;
    }

    void SampleSplines(const TArray<AActor*>& Actors, const FVector2D& CenterCm, float SpacingMeters,
        TArray<FPolyline>& OutPolylines)
    {
        const float SpacingCm = FMath::Max(10.0f, SpacingMeters * 100.0f);
        for (AActor* Actor : Actors)
        {
            TInlineComponentArray<USplineComponent*> Splines(Actor);
            for (USplineComponent* Spline : Splines)
            {
                const float Length = Spline->GetSplineLength();
                if (Spline->GetNumberOfSplinePoints() < 2 || Length <= 1.0f)
                {
                    continue;
                }
                FPolyline& Polyline = OutPolylines.AddDefaulted_GetRef();
                Polyline.bClosed = Spline->IsClosedLoop();
                const int32 Steps = FMath::Clamp(FMath::CeilToInt32(Length / SpacingCm), 1, 100000);
                for (int32 I = 0; I <= Steps; ++I)
                {
                    const FVector P = Spline->GetLocationAtDistanceAlongSpline(Length * float(I) / float(Steps),
                        ESplineCoordinateSpace::World);
                    Polyline.Points.Emplace(float((P.X - CenterCm.X) * 0.01), float((P.Y - CenterCm.Y) * 0.01),
                        float(P.Z * 0.01));
                }
            }
        }
    }

    uint32 HashPolylines(const TArray<FPolyline>& Polylines)
    {
        uint32 Hash = GetTypeHash(Polylines.Num());
        for (const FPolyline& Polyline : Polylines)
        {
            Hash = FCrc::MemCrc32(Polyline.Points.GetData(), Polyline.Points.Num() * sizeof(FVector3f), Hash);
            Hash = HashCombine(Hash, GetTypeHash(Polyline.bClosed));
        }
        return Hash;
    }

    float Length2D(const FPolyline& Polyline)
    {
        float Length = 0.0f;
        for (int32 I = 1; I < Polyline.Points.Num(); ++I)
        {
            Length += FVector2f::Distance(FVector2f(Polyline.Points[I]), FVector2f(Polyline.Points[I - 1]));
        }
        return Length;
    }

    FVector2f PointAlong(const FPolyline& Polyline, float T)
    {
        const TArray<FVector3f>& Points = Polyline.Points;
        if (Points.IsEmpty())
        {
            return FVector2f::ZeroVector;
        }
        float Remaining = FMath::Clamp(T, 0.0f, 1.0f) * Length2D(Polyline);
        for (int32 I = 1; I < Points.Num(); ++I)
        {
            const FVector2f A(Points[I - 1]), B(Points[I]);
            const float Segment = FVector2f::Distance(A, B);
            if (Remaining <= Segment && Segment > 0.0f)
            {
                return FMath::Lerp(A, B, Remaining / Segment);
            }
            Remaining -= Segment;
        }
        return FVector2f(Points.Last());
    }

    void RasterizeDistance(const TArray<FPolyline>& Polylines, const FTerrainDesignerEvalContext& Context,
        float MaxDistanceMeters, TArray<float>& OutDistance, TArray<float>* OutAlong, TArray<float>* OutZ,
        TArray<int32>* OutPolylineIndex)
    {
        const int32 Size = Context.Resolution;
        const int32 Num = Size * Size;
        OutDistance.Init(TNumericLimits<float>::Max(), Num);
        if (OutAlong)
        {
            OutAlong->Init(0.0f, Num);
        }
        if (OutZ)
        {
            OutZ->Init(0.0f, Num);
        }
        if (OutPolylineIndex)
        {
            OutPolylineIndex->Init(0, Num);
        }

        // Graph meters -> pixels.
        const float MetersPerPixel = Context.TerrainScaleMeters / float(FMath::Max(1, Size - 1));
        const float PixelsPerMeter = 1.0f / MetersPerPixel;
        const float Half = 0.5f * float(Size - 1);
        const float MaxPx = MaxDistanceMeters * PixelsPerMeter;

        for (int32 PolylineIndex = 0; PolylineIndex < Polylines.Num(); ++PolylineIndex)
        {
            const FPolyline& Polyline = Polylines[PolylineIndex];
            const TArray<FVector3f>& Points = Polyline.Points;
            if (Points.Num() < 2)
            {
                continue;
            }
            const float TotalLength = FMath::Max(1e-3f, Length2D(Polyline));
            // Merge short segments: bounding boxes overlap less, quality is unchanged.
            const float MinSegment = FMath::Max(MetersPerPixel, 0.25f * MaxDistanceMeters);

            float Arc = 0.0f;
            int32 Prev = 0;
            float PrevArc = 0.0f;
            for (int32 I = 1; I < Points.Num(); ++I)
            {
                Arc += FVector2f::Distance(FVector2f(Points[I]), FVector2f(Points[I - 1]));
                if (I != Points.Num() - 1 && FVector2f::Distance(FVector2f(Points[I]), FVector2f(Points[Prev])) < MinSegment)
                {
                    continue;
                }
                const FVector2f P0 = FVector2f(Points[Prev]) * PixelsPerMeter + FVector2f(Half);
                const FVector2f P1 = FVector2f(Points[I]) * PixelsPerMeter + FVector2f(Half);
                const float Z0 = Points[Prev].Z, Z1 = Points[I].Z;
                const float A0 = PrevArc / TotalLength, A1 = Arc / TotalLength;
                const FVector2f Seg = P1 - P0;
                const float SegLen2 = FMath::Max(1e-6f, Seg.SizeSquared());

                const int32 MinX = FMath::Max(0, FMath::FloorToInt32(FMath::Min(P0.X, P1.X) - MaxPx));
                const int32 MaxX = FMath::Min(Size - 1, FMath::CeilToInt32(FMath::Max(P0.X, P1.X) + MaxPx));
                const int32 MinY = FMath::Max(0, FMath::FloorToInt32(FMath::Min(P0.Y, P1.Y) - MaxPx));
                const int32 MaxY = FMath::Min(Size - 1, FMath::CeilToInt32(FMath::Max(P0.Y, P1.Y) + MaxPx));
                if (MinX <= MaxX && MinY <= MaxY)
                {
                    // Rows are independent within one segment.
                    ParallelFor(MaxY - MinY + 1, [&](int32 Row)
                    {
                        const int32 Y = MinY + Row;
                        for (int32 X = MinX; X <= MaxX; ++X)
                        {
                            const FVector2f P{ float(X), float(Y) };
                            const float T = FMath::Clamp(FVector2f::DotProduct(P - P0, Seg) / SegLen2, 0.0f, 1.0f);
                            const float D = FVector2f::Distance(P, P0 + Seg * T) * MetersPerPixel;
                            const int32 Index = Y * Size + X;
                            if (D > MaxDistanceMeters || D >= OutDistance[Index])
                            {
                                continue;
                            }
                            OutDistance[Index] = D;
                            if (OutAlong)
                            {
                                (*OutAlong)[Index] = FMath::Lerp(A0, A1, T);
                            }
                            if (OutZ)
                            {
                                (*OutZ)[Index] = FMath::Lerp(Z0, Z1, T);
                            }
                            if (OutPolylineIndex)
                            {
                                (*OutPolylineIndex)[Index] = PolylineIndex;
                            }
                        }
                    }, EParallelForFlags::Unbalanced);
                }
                Prev = I;
                PrevArc = Arc;
            }
        }
    }

    void RasterizeInside(const TArray<FPolyline>& Polylines, const FTerrainDesignerEvalContext& Context,
        TArray<float>& OutInside)
    {
        const int32 Size = Context.Resolution;
        OutInside.Init(0.0f, Size * Size);
        const float PixelsPerMeter = float(FMath::Max(1, Size - 1)) / Context.TerrainScaleMeters;
        const float Half = 0.5f * float(Size - 1);

        for (const FPolyline& Polyline : Polylines)
        {
            if (!Polyline.bClosed || Polyline.Points.Num() < 3)
            {
                continue;
            }
            TArray<FVector2f> Poly;
            for (const FVector3f& P : Polyline.Points)
            {
                Poly.Add(FVector2f(P) * PixelsPerMeter + FVector2f(Half));
            }
            // Scanline even-odd fill; overlapping closed splines toggle.
            ParallelFor(Size, [&](int32 Y)
            {
                const float SY = float(Y);
                TArray<float, TInlineAllocator<32>> Crossings;
                for (int32 I = 0, J = Poly.Num() - 1; I < Poly.Num(); J = I++)
                {
                    const FVector2f A = Poly[J], B = Poly[I];
                    if ((A.Y > SY) != (B.Y > SY))
                    {
                        Crossings.Add(A.X + (SY - A.Y) / (B.Y - A.Y) * (B.X - A.X));
                    }
                }
                Crossings.Sort();
                for (int32 C = 0; C + 1 < Crossings.Num(); C += 2)
                {
                    const int32 X0 = FMath::Max(0, FMath::CeilToInt32(Crossings[C]));
                    const int32 X1 = FMath::Min(Size - 1, FMath::FloorToInt32(Crossings[C + 1]));
                    for (int32 X = X0; X <= X1; ++X)
                    {
                        float& V = OutInside[Y * Size + X];
                        V = 1.0f - V;
                    }
                }
            });
        }
    }
}
