// Copyright 2026 Anjo. All Rights Reserved.

#include "STerrainDesignerPreviewViewport.h"

#include "EditorViewportClient.h"
#include "ProceduralMeshComponent.h"
#include "TerrainDesignerColorize.h"
#include "TerrainDesignerMeshBuilder.h"

#include "Async/ParallelFor.h"
#include "SceneView.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "UObject/Package.h"

namespace
{
    // Above this size the mesh is resampled; the heightfield itself is untouched.
    constexpr int32 MaxPreviewMeshSize = 1025;

    FTerrainHeightfield Resample(const FTerrainHeightfield& Source, int32 NewSize)
    {
        FTerrainHeightfield Result;
        Result.Initialize(NewSize);
        const float Inv = 1.0f / float(NewSize - 1);
        for (int32 Y = 0; Y < NewSize; ++Y)
        {
            for (int32 X = 0; X < NewSize; ++X)
            {
                Result.Set(X, Y, Source.SampleUV(X * Inv, Y * Inv));
            }
        }
        return Result;
    }

    // Max over each destination cell's footprint: channels thinner than one mesh
    // cell stay visible and connected instead of breaking up under point sampling.
    FTerrainHeightfield ResampleMax(const FTerrainHeightfield& Source, int32 NewSize)
    {
        FTerrainHeightfield Result;
        Result.Initialize(NewSize);
        const float Ratio = float(Source.Size - 1) / float(NewSize - 1);
        const int32 Reach = FMath::CeilToInt32(0.5f * Ratio);
        ParallelFor(NewSize, [&](int32 Y)
        {
            const int32 CY = FMath::RoundToInt32(Y * Ratio);
            for (int32 X = 0; X < NewSize; ++X)
            {
                const int32 CX = FMath::RoundToInt32(X * Ratio);
                float M = 0.0f;
                for (int32 SY = FMath::Max(0, CY - Reach); SY <= FMath::Min(Source.Size - 1, CY + Reach); ++SY)
                {
                    for (int32 SX = FMath::Max(0, CX - Reach); SX <= FMath::Min(Source.Size - 1, CX + Reach); ++SX)
                    {
                        M = FMath::Max(M, Source.Data[SY * Source.Size + SX]);
                    }
                }
                Result.Data[Y * NewSize + X] = M;
            }
        });
        return Result;
    }
}


// ---------------------------------------------------------------------------
// Viewport client: stock camera controls plus the sculpt brush (left mouse).
// ---------------------------------------------------------------------------
class FTerrainDesignerPreviewViewportClient : public FEditorViewportClient
{
public:
    FTerrainDesignerPreviewViewportClient(FPreviewScene* InScene, const TSharedRef<STerrainDesignerPreviewViewport>& InOwner)
        : FEditorViewportClient(nullptr, InScene, StaticCastSharedRef<SEditorViewport>(InOwner))
        , Owner(InOwner)
    {
    }

    virtual bool InputKey(const FInputKeyEventArgs& Args) override
    {
        if (Args.Key == EKeys::LeftMouseButton && bPainting && Args.Event == IE_Released)
        {
            EndStroke();
            return true;
        }
        if (IsSculpting())
        {
            const FTerrainSculptHooks& Hooks = Owner.Pin()->SculptHooks;
            if (Args.Key == EKeys::LeftMouseButton && !IsAltPressed())
            {
                if (Args.Event == IE_Pressed)
                {
                    UpdateHover();
                    bPainting = bHasHover && Hooks.BeginStroke && Hooks.BeginStroke(HoverUV);
                }
                return true; // never select / drag the camera with the brush button
            }
            if (Args.Event == IE_Pressed && (Args.Key == EKeys::LeftBracket || Args.Key == EKeys::RightBracket))
            {
                if (Hooks.AdjustRadius)
                {
                    Hooks.AdjustRadius(Args.Key == EKeys::RightBracket);
                }
                Invalidate();
                return true;
            }
        }
        return FEditorViewportClient::InputKey(Args);
    }

    virtual bool InputAxis(const FInputKeyEventArgs& Args) override
    {
        if (bPainting)
        {
            return true; // the camera stays put while painting
        }
        return FEditorViewportClient::InputAxis(Args);
    }

    virtual void MouseEnter(FViewport* InViewport, int32 X, int32 Y) override
    {
        bMouseInside = true;
        FEditorViewportClient::MouseEnter(InViewport, X, Y);
    }

    virtual void MouseLeave(FViewport* InViewport) override
    {
        bMouseInside = false;
        FEditorViewportClient::MouseLeave(InViewport);
    }

    virtual void Tick(float DeltaSeconds) override
    {
        FEditorViewportClient::Tick(DeltaSeconds);
        if (!IsSculpting())
        {
            if (bPainting)
            {
                EndStroke();
            }
            bHasHover = false;
            return;
        }
        UpdateHover();
        if (bPainting && bHasHover)
        {
            const FTerrainSculptHooks& Hooks = Owner.Pin()->SculptHooks;
            if (Hooks.StrokeDab)
            {
                Hooks.StrokeDab(HoverUV, DeltaSeconds, IsShiftPressed());
            }
        }
        Invalidate();
    }

    virtual void Draw(const FSceneView* View, FPrimitiveDrawInterface* PDI) override
    {
        FEditorViewportClient::Draw(View, PDI);
        TSharedPtr<STerrainDesignerPreviewViewport> Pinned = Owner.Pin();
        if (!Pinned || !IsSculpting() || !bHasHover || !Pinned->SculptHooks.GetBrush)
        {
            return;
        }
        float Radius = 0.0f, Falloff = 0.0f;
        Pinned->SculptHooks.GetBrush(Radius, Falloff);
        const FLinearColor Outer = bPainting ? FLinearColor(1.0f, 0.55f, 0.1f) : FLinearColor(1.0f, 0.85f, 0.2f);
        DrawBrushCircle(*Pinned, PDI, Radius, Outer);
        if (Falloff > 0.02f && Falloff < 0.98f)
        {
            DrawBrushCircle(*Pinned, PDI, Radius * (1.0f - Falloff), Outer * 0.6f);
        }
    }

private:
    bool IsSculpting() const
    {
        TSharedPtr<STerrainDesignerPreviewViewport> Pinned = Owner.Pin();
        return Pinned && Pinned->SculptHooks.IsActive && Pinned->SculptHooks.IsActive();
    }

    void EndStroke()
    {
        bPainting = false;
        if (TSharedPtr<STerrainDesignerPreviewViewport> Pinned = Owner.Pin())
        {
            if (Pinned->SculptHooks.EndStroke)
            {
                Pinned->SculptHooks.EndStroke();
            }
        }
    }

    void UpdateHover()
    {
        bHasHover = false;
        TSharedPtr<STerrainDesignerPreviewViewport> Pinned = Owner.Pin();
        if (!Pinned || !Viewport || (!bMouseInside && !bPainting))
        {
            return;
        }
        const FIntPoint Mouse(Viewport->GetMouseX(), Viewport->GetMouseY());
        const FIntPoint ViewSize = Viewport->GetSizeXY();
        if (Mouse.X < 0 || Mouse.Y < 0 || Mouse.X >= ViewSize.X || Mouse.Y >= ViewSize.Y)
        {
            return;
        }
        FSceneViewFamilyContext ViewFamily(FSceneViewFamily::ConstructionValues(Viewport, GetScene(), EngineShowFlags)
            .SetRealtimeUpdate(IsRealtime()));
        FSceneView* View = CalcSceneView(&ViewFamily);
        const FViewportCursorLocation Cursor(View, this, Mouse.X, Mouse.Y);
        bHasHover = Pinned->TraceTerrain(Cursor.GetOrigin(), Cursor.GetDirection(), HoverUV);
    }

    void DrawBrushCircle(const STerrainDesignerPreviewViewport& Pinned, FPrimitiveDrawInterface* PDI, float RadiusMeters, const FLinearColor& Color) const
    {
        const float ScaleM = Pinned.PickContext.TerrainScaleMeters;
        if (ScaleM <= 0.0f || RadiusMeters <= 0.0f)
        {
            return;
        }
        constexpr int32 Segments = 64;
        const float RadiusUV = RadiusMeters / ScaleM;
        FVector Previous;
        for (int32 I = 0; I <= Segments; ++I)
        {
            const float A = UE_TWO_PI * I / Segments;
            const FVector2f UV = HoverUV + FVector2f(FMath::Cos(A), FMath::Sin(A)) * RadiusUV;
            const FVector P = Pinned.UVToWorld(UV) + FVector(0.0, 0.0, 50.0); // lift a little above the surface
            if (I > 0)
            {
                PDI->DrawLine(Previous, P, Color, SDPG_Foreground, 2.0f);
            }
            Previous = P;
        }
        const FVector Center = Pinned.UVToWorld(HoverUV);
        PDI->DrawLine(Center, Center + FVector(0.0, 0.0, RadiusMeters * 20.0), Color, SDPG_Foreground, 1.0f);
    }

    TWeakPtr<STerrainDesignerPreviewViewport> Owner;
    bool bPainting = false;
    bool bHasHover = false;
    bool bMouseInside = false;
    FVector2f HoverUV = FVector2f::ZeroVector;
};

void STerrainDesignerPreviewViewport::Construct(const FArguments& InArgs)
{
    // Terrain content is pushed in by the asset editor via UpdateTerrain().
    SEditorViewport::Construct(SEditorViewport::FArguments());
}

TSharedRef<FEditorViewportClient> STerrainDesignerPreviewViewport::MakeEditorViewportClient()
{
    TSharedRef<FEditorViewportClient> NewViewportClient =
        MakeShared<FTerrainDesignerPreviewViewportClient>(&PreviewScene, SharedThis(this));

    NewViewportClient->SetViewportType(LVT_Perspective);
    NewViewportClient->SetViewMode(VMI_Lit);

    // Shading is baked; disable everything that adds temporal noise or pumping.
    FEngineShowFlags& Flags = NewViewportClient->EngineShowFlags;
    Flags.SetEyeAdaptation(false);
    Flags.SetMotionBlur(false);
    Flags.SetBloom(false);
    Flags.SetGrid(false);
    Flags.SetFog(false);
    Flags.SetAtmosphere(false);

    NewViewportClient->ExposureSettings.bFixed = true;
    // Exposure = 1 / (1.2 * 2^EV100) -> EV100 = log2(1 / 1.2) gives exposure 1.
    NewViewportClient->ExposureSettings.FixedEV100 = -0.263f;

    NewViewportClient->SetRealtime(true);
    NewViewportClient->bSetListenerPosition = false;
    NewViewportClient->SetViewLocation(FVector(-300000.0, -300000.0, 300000.0));
    NewViewportClient->SetViewRotation(FRotator(-35.0, 45.0, 0.0));

    ViewportClient = NewViewportClient;
    return NewViewportClient;
}

UMaterial* STerrainDesignerPreviewViewport::GetVertexColorMaterial()
{
    if (!VertexColorMaterial.IsValid())
    {
        // Unlit material that outputs the baked vertex colors.
        UMaterial* Material = NewObject<UMaterial>(GetTransientPackage(), NAME_None, RF_Transient);
        UMaterialExpressionVertexColor* VertexColor = NewObject<UMaterialExpressionVertexColor>(Material);
        VertexColor->Material = Material;
        Material->GetExpressionCollection().AddExpression(VertexColor);
        Material->GetEditorOnlyData()->EmissiveColor.Expression = VertexColor;
        Material->SetShadingModel(MSM_Unlit);
        // Opaque and single-sided on purpose: backface culling must stay on so
        // a winding error shows up instead of being hidden.
        Material->BlendMode = BLEND_Opaque;
        Material->TwoSided = false;
        Material->PreEditChange(nullptr);
        Material->PostEditChange();
        VertexColorMaterial.Reset(Material);
    }
    return VertexColorMaterial.Get();
}

bool STerrainDesignerPreviewViewport::UpdateTerrain(
    const FTerrainHeightfield& Geometry,
    const FTerrainHeightfield* Mask,
    const FTerrainHeightfield* Water,
    const FTerrainDesignerEvalContext& Context,
    ETerrainPreviewMode Mode
)
{
    if (!Geometry.IsValid())
    {
        return false;
    }

    // Keep the mesh light enough for interactive use.
    const FTerrainHeightfield* MeshGeometry = &Geometry;
    const FTerrainHeightfield* MeshMask = Mask;
    const FTerrainHeightfield* MeshWater = (Water && Water->Size == Geometry.Size) ? Water : nullptr;
    FTerrainHeightfield ResampledGeometry, ResampledMask, ResampledWater;
    FTerrainDesignerEvalContext MeshContext = Context;
    if (Geometry.Size > MaxPreviewMeshSize)
    {
        ResampledGeometry = Resample(Geometry, MaxPreviewMeshSize);
        MeshGeometry = &ResampledGeometry;
        if (Mask && Mask->Size == Geometry.Size)
        {
            ResampledMask = Resample(*Mask, MaxPreviewMeshSize);
            MeshMask = &ResampledMask;
        }
        if (MeshWater)
        {
            ResampledWater = ResampleMax(*MeshWater, MaxPreviewMeshSize);
            MeshWater = &ResampledWater;
        }
        MeshContext.Resolution = MaxPreviewMeshSize;
    }
    PickGeometry = *MeshGeometry;
    PickContext = MeshContext;

    TArray<FLinearColor> LinearColors;
    TerrainDesignerColorize::Build(*MeshGeometry, MeshMask, MeshContext, Mode, /*bApplyShade*/ true, LinearColors);
    if (MeshWater && !MeshMask)
    {
        // Water overlay on height views (mask views keep their own coloring).
        TerrainDesignerColorize::ApplyWaterTint(LinearColors, *MeshWater);
    }
    TArray<FColor> Colors;
    Colors.SetNumUninitialized(LinearColors.Num());
    for (int32 I = 0; I < LinearColors.Num(); ++I)
    {
        // Vertex colors are read as linear values by the material.
        Colors[I] = LinearColors[I].ToFColor(false);
    }

    FTerrainDesignerMeshData MeshData;
    const float PixelSizeCm = MeshContext.PixelSizeMeters() * 100.0f;
    const float HeightScaleCm = MeshContext.TerrainHeightMeters * 100.0f;
    if (!FTerrainDesignerMeshBuilder::Build(*MeshGeometry, PixelSizeCm, HeightScaleCm, Colors, MeshData))
    {
        return false;
    }

    if (!MeshComponent)
    {
        MeshComponent = NewObject<UProceduralMeshComponent>(GetTransientPackage(), NAME_None, RF_Transient);
        MeshComponent->bUseAsyncCooking = true;
        MeshComponent->SetCastShadow(false);
        PreviewScene.AddComponent(MeshComponent, FTransform::Identity, false);
    }
    MeshComponent->SetMaterial(0, GetVertexColorMaterial());

    MeshComponent->CreateMeshSection(
        0,
        MeshData.Vertices,
        MeshData.Triangles,
        MeshData.Normals,
        MeshData.UVs,
        MeshData.Colors,
        MeshData.Tangents,
        /*bCreateCollision*/ false
    );

    if (ViewportClient.IsValid())
    {
        // Frame the terrain on first display and whenever the terrain size changes.
        if (!FMath::IsNearlyEqual(FramedTerrainScale, Context.TerrainScaleMeters))
        {
            const FBox Bounds = MeshComponent->Bounds.GetBox();
            if (Bounds.IsValid)
            {
                ViewportClient->FocusViewportOnBox(Bounds, true);
                FramedTerrainScale = Context.TerrainScaleMeters;
            }
        }
        ViewportClient->Invalidate();
    }
    return true;
}

// Mesh layout (TerrainDesignerMeshBuilder): centred on the origin, X/Y = (UV - 0.5) * scale, Z = height.
FVector STerrainDesignerPreviewViewport::UVToWorld(const FVector2f& UV) const
{
    const double ScaleCm = double(PickContext.TerrainScaleMeters) * 100.0;
    const float H = PickGeometry.IsValid()
        ? PickGeometry.SampleUV(FMath::Clamp(UV.X, 0.0f, 1.0f), FMath::Clamp(UV.Y, 0.0f, 1.0f)) : 0.0f;
    return FVector((UV.X - 0.5) * ScaleCm, (UV.Y - 0.5) * ScaleCm, double(H) * PickContext.TerrainHeightMeters * 100.0);
}

bool STerrainDesignerPreviewViewport::TraceTerrain(const FVector& Origin, const FVector& Direction, FVector2f& OutUV) const
{
    if (!PickGeometry.IsValid() || Direction.IsNearlyZero())
    {
        return false;
    }
    const double ScaleCm = double(PickContext.TerrainScaleMeters) * 100.0;
    const double HeightCm = double(PickContext.TerrainHeightMeters) * 100.0;
    const FVector Dir = Direction.GetSafeNormal();

    // Clip the ray to the terrain's bounding box.
    const FBox Box(FVector(-0.5 * ScaleCm, -0.5 * ScaleCm, -1.0), FVector(0.5 * ScaleCm, 0.5 * ScaleCm, HeightCm + 1.0));
    double TMin = 0.0, TMax = TNumericLimits<double>::Max();
    for (int32 Axis = 0; Axis < 3; ++Axis)
    {
        if (FMath::Abs(Dir[Axis]) < 1e-12)
        {
            if (Origin[Axis] < Box.Min[Axis] || Origin[Axis] > Box.Max[Axis])
            {
                return false;
            }
            continue;
        }
        double T0 = (Box.Min[Axis] - Origin[Axis]) / Dir[Axis];
        double T1 = (Box.Max[Axis] - Origin[Axis]) / Dir[Axis];
        if (T0 > T1)
        {
            Swap(T0, T1);
        }
        TMin = FMath::Max(TMin, T0);
        TMax = FMath::Min(TMax, T1);
    }
    if (TMin > TMax)
    {
        return false;
    }

    auto Below = [&](double T, FVector2f& UV)
    {
        const FVector P = Origin + Dir * T;
        UV = FVector2f(float(P.X / ScaleCm + 0.5), float(P.Y / ScaleCm + 0.5));
        const double Ground = double(PickGeometry.SampleUV(FMath::Clamp(UV.X, 0.0f, 1.0f), FMath::Clamp(UV.Y, 0.0f, 1.0f))) * HeightCm;
        return P.Z <= Ground;
    };

    // March in steps of about one mesh cell, then refine by bisection.
    const double Step = FMath::Max(ScaleCm / double(FMath::Max(2, PickGeometry.Size - 1)), (TMax - TMin) / 8192.0);
    FVector2f UV;
    double Previous = TMin;
    if (Below(TMin, UV))
    {
        OutUV = UV;
        return true;
    }
    for (double T = TMin + Step; ; T += Step)
    {
        const double Clamped = FMath::Min(T, TMax);
        if (Below(Clamped, UV))
        {
            double Lo = Previous, Hi = Clamped;
            for (int32 I = 0; I < 12; ++I)
            {
                const double Mid = 0.5 * (Lo + Hi);
                FVector2f MidUV;
                if (Below(Mid, MidUV))
                {
                    Hi = Mid;
                    UV = MidUV;
                }
                else
                {
                    Lo = Mid;
                }
            }
            OutUV = FVector2f(FMath::Clamp(UV.X, 0.0f, 1.0f), FMath::Clamp(UV.Y, 0.0f, 1.0f));
            return true;
        }
        Previous = Clamped;
        if (Clamped >= TMax)
        {
            return false;
        }
    }
}
