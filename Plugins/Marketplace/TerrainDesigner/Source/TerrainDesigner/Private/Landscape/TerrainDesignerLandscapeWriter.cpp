// Copyright 2026 Anjo. All Rights Reserved.

#include "Landscape/TerrainDesignerLandscapeWriter.h"

#include "TerrainDesignerGraphAsset.h"

#include "Async/ParallelFor.h"
#include "Editor.h"
#include "Engine/World.h"
#include "Landscape.h"
#include "LandscapeEdit.h"
#include "LandscapeEditLayer.h"
#include "LandscapeInfo.h"
#include "LandscapeLayerInfoObject.h"
#include "LandscapeSubsystem.h"
#include "LandscapeUtils.h"
#include "Misc/PackageName.h"
#include "Materials/MaterialInterface.h"
#include "ScopedTransaction.h"

#define LOCTEXT_NAMESPACE "TerrainDesignerLandscapeWriter"

namespace
{
    struct FLandscapeLayout
    {
        int32 QuadsPerSection = 0;
        int32 SectionsPerComponent = 0;
        int32 ComponentsPerSide = 0;
    };

    // Same component layout rules as the Landscape tool's import.
    bool FindLayout(int32 Size, FLandscapeLayout& Out)
    {
        static const int32 QuadsPerSectionOptions[] = { 255, 127, 63, 31, 15, 7 };
        const int32 Quads = Size - 1;
        bool bFound = false;
        for (const int32 SectionsPerComponent : { 2, 1 })
        {
            for (const int32 QuadsPerSection : QuadsPerSectionOptions)
            {
                const int32 QuadsPerComponent = QuadsPerSection * SectionsPerComponent;
                if (Quads % QuadsPerComponent != 0)
                {
                    continue;
                }
                const int32 Components = Quads / QuadsPerComponent;
                // Fewest components wins (larger components = fewer draw calls).
                if (!bFound || Components < Out.ComponentsPerSide)
                {
                    Out = { QuadsPerSection, SectionsPerComponent, Components };
                    bFound = true;
                }
            }
        }
        return bFound;
    }

    // Recommended Landscape sizes (Epic's table: 63 quads, 2x2 sections).
    int32 NearestLandscapeSize(int32 Size)
    {
        static const int32 Sizes[] = { 505, 1009, 2017, 4033, 8065, 8129, 8161 };
        int32 Best = Sizes[0];
        for (const int32 Candidate : Sizes)
        {
            if (FMath::Abs(Candidate - Size) < FMath::Abs(Best - Size))
            {
                Best = Candidate;
            }
        }
        return Best;
    }

    void Resample(const FTerrainHeightfield& Source, int32 NewSize, FTerrainHeightfield& Out)
    {
        Out.Initialize(NewSize);
        const float Inv = 1.0f / float(NewSize - 1);
        ParallelFor(NewSize, [&](int32 Y)
        {
            for (int32 X = 0; X < NewSize; ++X)
            {
                Out.Set(X, Y, Source.SampleUV(X * Inv, Y * Inv));
            }
        });
    }

    // Landscape height = (Value - 32768) / 128 * ScaleZ (cm). Full 16-bit range
    // spans 512 * ScaleZ cm, so 0..1 maps to 0..65535 for TerrainHeight.
    void ToLandscapeData(const FTerrainHeightfield& Heights, TArray<uint16>& Out)
    {
        Out.SetNumUninitialized(Heights.Num());
        for (int32 I = 0; I < Heights.Num(); ++I)
        {
            Out[I] = uint16(FMath::RoundToInt(FMath::Clamp(Heights.Data[I], 0.0f, 1.0f) * 65535.0f));
        }
    }

    FVector ComputeScale(const FTerrainDesignerEvalContext& Context, int32 Size)
    {
        const double XY = double(Context.TerrainScaleMeters) * 100.0 / double(Size - 1);
        const double Z = double(Context.TerrainHeightMeters) * 100.0 / 512.0;
        return FVector(XY, XY, Z);
    }

    // Z offset that puts height 0 at the landscape's base (value 0 -> base).
    double BaseOffsetZ(double ScaleZ)
    {
        return 256.0 * ScaleZ;
    }

    // Stacks the layer masks like paint strokes (lowest Order = base, fills
    // everywhere) into 8-bit weights that add up to 255. Layers with
    // bWeightBlended off are written as their own mask. Works per pixel, so the
    // only full-size buffers are the 8-bit outputs (matters at 8k).
    void ComputeLayerWeightsImpl(TArray<TerrainDesignerLandscapeWriter::FPaintLayer>& Layers, int32 Size,
        TArray<TArray<uint8>>& OutWeights)
    {
        Layers.StableSort([](const TerrainDesignerLandscapeWriter::FPaintLayer& A, const TerrainDesignerLandscapeWriter::FPaintLayer& B)
        {
            return A.Order < B.Order;
        });
        const int32 NumLayers = Layers.Num();
        const int32 Num = Size * Size;

        // Masks at the landscape size (resampled copies only where needed).
        TArray<FTerrainHeightfield> Resized;
        Resized.SetNum(NumLayers);
        TArray<const float*> Masks;
        Masks.SetNum(NumLayers);
        for (int32 L = 0; L < NumLayers; ++L)
        {
            const FTerrainHeightfield* Mask = &Layers[L].Mask;
            if (Mask->Size != Size)
            {
                Resample(*Mask, Size, Resized[L]);
                Mask = &Resized[L];
            }
            Masks[L] = Mask->Data.GetData();
        }

        TArray<bool> Blended;
        Blended.SetNum(NumLayers);
        int32 BaseLayer = INDEX_NONE; // the first weight-blended layer fills everywhere
        for (int32 L = 0; L < NumLayers; ++L)
        {
            Blended[L] = Layers[L].bWeightBlended;
            if (Blended[L] && BaseLayer == INDEX_NONE)
            {
                BaseLayer = L;
            }
        }

        OutWeights.SetNum(NumLayers);
        for (int32 L = 0; L < NumLayers; ++L)
        {
            OutWeights[L].SetNumUninitialized(Num);
        }

        ParallelFor(Size, [&](int32 Y)
        {
            TArray<float, TInlineAllocator<32>> W;
            W.SetNumUninitialized(NumLayers);
            for (int32 X = 0; X < Size; ++X)
            {
                const int32 I = Y * Size + X;
                for (int32 L = 0; L < NumLayers; ++L)
                {
                    const float M = FMath::Clamp(Masks[L][I], 0.0f, 1.0f);
                    if (!Blended[L])
                    {
                        W[L] = M;
                        continue;
                    }
                    // A higher blended layer paints over (scales down) the ones below.
                    const float Paint = L == BaseLayer ? 1.0f : M;
                    for (int32 Below = 0; Below < L; ++Below)
                    {
                        if (Blended[Below])
                        {
                            W[Below] *= 1.0f - Paint;
                        }
                    }
                    W[L] = Paint;
                }
                for (int32 L = 0; L < NumLayers; ++L)
                {
                    OutWeights[L][I] = uint8(FMath::RoundToInt32(W[L] * 255.0f));
                }
            }
        });
    }

    // Density layers must not be weight-blended against the material layers.
    ULandscapeLayerInfoObject* ApplyBlendMethod(ULandscapeLayerInfoObject* Info, const TerrainDesignerLandscapeWriter::FPaintLayer& Layer)
    {
        if (Info && !Layer.bWeightBlended && Info->GetBlendMethod() != ELandscapeTargetLayerBlendMethod::None)
        {
            Info->SetBlendMethod(ELandscapeTargetLayerBlendMethod::None, /*bInModify*/ true);
        }
        return Info;
    }

    // Existing layer info on the landscape, or a new asset next to the graph.
    ULandscapeLayerInfoObject* ResolveLayerInfo(const TerrainDesignerLandscapeWriter::FPaintLayer& Layer,
        const ALandscape* Landscape, const UTerrainDesignerGraphAsset* Asset)
    {
        if (Layer.Info)
        {
            return Layer.Info;
        }
        if (Landscape)
        {
            if (const FLandscapeTargetLayerSettings* Existing = Landscape->GetTargetLayers().Find(Layer.Name))
            {
                if (Existing->LayerInfoObj)
                {
                    return Existing->LayerInfoObj;
                }
            }
        }
        const FString Folder = FPackageName::GetLongPackagePath(Asset->GetPackage()->GetName()) / TEXT("LayerInfos");
        return UE::Landscape::CreateTargetLayerInfo(Layer.Name, Folder);
    }

    // Registers the layer on the landscape so it shows in the Paint tool.
    void RegisterTargetLayer(ALandscape* Landscape, const TerrainDesignerLandscapeWriter::FPaintLayer& Layer)
    {
        if (!Landscape->HasTargetLayer(Layer.Name))
        {
            Landscape->AddTargetLayer(Layer.Name, FLandscapeTargetLayerSettings(Layer.Info));
        }
        if (ULandscapeInfo* Info = Landscape->GetLandscapeInfo())
        {
            Info->UpdateLayerInfoMap(Landscape);
            const int32 Index = Info->GetLayerInfoIndex(Layer.Name);
            if (Info->Layers.IsValidIndex(Index))
            {
                Info->Layers[Index].LayerInfoObj = Layer.Info;
            }
        }
    }
}

bool TerrainDesignerLandscapeWriter::GetLandscapeLayout(int32 Size, int32& OutQuadsPerSection, int32& OutSectionsPerComponent, int32& OutComponentsPerSide)
{
    FLandscapeLayout Layout;
    if (!FindLayout(Size, Layout))
    {
        return false;
    }
    OutQuadsPerSection = Layout.QuadsPerSection;
    OutSectionsPerComponent = Layout.SectionsPerComponent;
    OutComponentsPerSide = Layout.ComponentsPerSide;
    return true;
}

void TerrainDesignerLandscapeWriter::ComputeLayerWeights(TArray<FPaintLayer>& Layers, int32 Size, TArray<TArray<uint8>>& OutWeights)
{
    ComputeLayerWeightsImpl(Layers, Size, OutWeights);
}

TerrainDesignerLandscapeWriter::FResult TerrainDesignerLandscapeWriter::CreateOrUpdate(
    UTerrainDesignerGraphAsset* Asset,
    const FTerrainHeightfield& InHeights,
    const FTerrainDesignerEvalContext& Context,
    TArray<FPaintLayer>& Layers
)
{
    FResult Result;

    UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
    if (!Asset || !World || !InHeights.IsValid())
    {
        Result.Message = TEXT("No editor world or no build result.");
        return Result;
    }
    if (World->WorldType != EWorldType::Editor)
    {
        Result.Message = TEXT("Stop Play In Editor before creating a landscape.");
        return Result;
    }

    // Landscape needs (components * quads per component + 1) vertices per side.
    const FTerrainHeightfield* Heights = &InHeights;
    FTerrainHeightfield Resampled;
    FLandscapeLayout Layout;
    if (!FindLayout(InHeights.Size, Layout))
    {
        Resample(InHeights, NearestLandscapeSize(InHeights.Size), Resampled);
        Heights = &Resampled;
        Result.bResampled = true;
        verify(FindLayout(Heights->Size, Layout));
    }
    const int32 Size = Heights->Size;
    Result.Size = Size;

    TArray<uint16> HeightData;
    ToLandscapeData(*Heights, HeightData);
    const FVector Scale = ComputeScale(Context, Size);
    // Height 0 sits at Base Elevation in world space.
    const double BaseZ = double(Asset->BaseElevationMeters) * 100.0 + BaseOffsetZ(Scale.Z);
    UMaterialInterface* Material = Asset->LandscapeMaterial.LoadSynchronous();

    // Paint layer weights at the landscape size.
    TArray<TArray<uint8>> LayerWeights;
    Layers.RemoveAll([](const FPaintLayer& Layer) { return Layer.Name.IsNone() || !Layer.Mask.IsValid(); });
    ComputeLayerWeightsImpl(Layers, Size, LayerWeights);

    // Existing landscape of this graph, in this world, with the same size.
    ALandscape* Landscape = Asset->TargetLandscape.Get();
    if (Landscape && (Landscape->GetWorld() != World || !IsValid(Landscape)))
    {
        Landscape = nullptr;
    }
    if (Landscape)
    {
        ULandscapeInfo* Info = Landscape->GetLandscapeInfo();
        int32 MinX, MinY, MaxX, MaxY;
        if (!Info || !Info->GetLandscapeExtent(MinX, MinY, MaxX, MaxY)
            || MaxX - MinX + 1 != Size || MaxY - MinY + 1 != Size)
        {
            Result.Message = FString::Printf(
                TEXT("'%s' has a different size; created a new landscape instead (the old one was kept)."),
                *Landscape->GetActorLabel());
            Landscape = nullptr;
        }
        else
        {
            const FScopedTransaction Transaction(LOCTEXT("UpdateLandscape", "Update Landscape from Terrain Graph"));
            Landscape->Modify();

            // Keep the user's X/Y placement; Z comes from Base Elevation.
            FVector Location = Landscape->GetActorLocation();
            Location.Z = BaseZ;
            Landscape->SetActorScale3D(Scale);
            Landscape->SetActorLocation(Location);
            if (Material)
            {
                Landscape->LandscapeMaterial = Material;
            }

            // Layer infos and target layers must exist before writing weights.
            for (FPaintLayer& Layer : Layers)
            {
                Layer.Info = ApplyBlendMethod(ResolveLayerInfo(Layer, Landscape, Asset), Layer);
                if (Layer.Info)
                {
                    RegisterTargetLayer(Landscape, Layer);
                }
            }

            int32 ClearedLayers = 0;
            {
                const ULandscapeEditLayerBase* EditLayer = Landscape->GetEditLayerConst(0);
                TOptional<FScopedSetLandscapeEditingLayer> EditingLayer;
                if (EditLayer)
                {
                    EditingLayer.Emplace(Landscape, EditLayer->GetGuid(),
                        [Landscape]() { Landscape->RequestLayersContentUpdateForceAll(); });
                }
                FLandscapeEditDataInterface Edit(Info);
                Edit.SetHeightData(MinX, MinY, MaxX, MaxY, HeightData.GetData(), 0, /*bCalcNormals*/ true);

                for (int32 L = 0; L < Layers.Num(); ++L)
                {
                    if (!Layers[L].Info)
                    {
                        continue;
                    }
                    // Weights are already normalized across our layers.
                    Edit.SetAlphaData(Layers[L].Info, MinX, MinY, MaxX, MaxY, LayerWeights[L].GetData(), 0,
                        ELandscapeLayerPaintingRestriction::None);
                }

                // Our layers already sum to 255, so layers the graph no longer
                // paints (removed or renamed) are cleared to keep weights valid.
                // Without any graph paint layer, hand-painted weights are kept.
                if (!LayerWeights.IsEmpty())
                {
                    TArray<uint8> Zeros;
                    for (const FLandscapeInfoLayerSettings& Existing : Info->Layers)
                    {
                        ULandscapeLayerInfoObject* ExistingInfo = Existing.LayerInfoObj;
                        if (ExistingInfo && !Layers.ContainsByPredicate([ExistingInfo](const FPaintLayer& L) { return L.Info == ExistingInfo; }))
                        {
                            if (Zeros.IsEmpty())
                            {
                                Zeros.SetNumZeroed(Size * Size);
                            }
                            Edit.SetAlphaData(ExistingInfo, MinX, MinY, MaxX, MaxY, Zeros.GetData(), 0,
                                ELandscapeLayerPaintingRestriction::None);
                            ++ClearedLayers;
                        }
                    }
                }
                Edit.Flush();
            }

            if (Material)
            {
                FPropertyChangedEvent MaterialChanged(
                    ALandscapeProxy::StaticClass()->FindPropertyByName(GET_MEMBER_NAME_CHECKED(ALandscapeProxy, LandscapeMaterial)));
                Landscape->PostEditChangeProperty(MaterialChanged);
            }
            Landscape->PostEditChange();

            Result.bSuccess = true;
            Result.bCreated = false;
            Result.Message = FString::Printf(TEXT("Updated '%s' (%d x %d, %d paint layers%s)."),
                *Landscape->GetActorLabel(), Size, Size, Layers.Num(),
                ClearedLayers > 0 ? *FString::Printf(TEXT(", %d unused layers cleared"), ClearedLayers) : TEXT(""));
            return Result;
        }
    }

    // Create a new landscape centred on the world origin, base at Base Elevation.
    const FScopedTransaction Transaction(LOCTEXT("CreateLandscape", "Create Landscape from Terrain Graph"));
    const double HalfExtent = 0.5 * double(Size - 1) * Scale.X;
    const FVector Location(-HalfExtent, -HalfExtent, BaseZ);

    FActorSpawnParameters SpawnParams;
    SpawnParams.ObjectFlags |= RF_Transactional;
    ALandscape* NewLandscape = World->SpawnActor<ALandscape>(Location, FRotator::ZeroRotator, SpawnParams);
    if (!NewLandscape)
    {
        Result.Message = TEXT("Failed to spawn a Landscape actor.");
        return Result;
    }
    NewLandscape->SetActorRelativeScale3D(Scale);
    NewLandscape->LandscapeMaterial = Material;
    NewLandscape->StaticLightingLOD = FMath::DivideAndRoundUp(FMath::CeilLogTwo((Size * Size) / (2048 * 2048) + 1), uint32(2));

    TMap<FGuid, TArray<uint16>> HeightDataPerLayer;
    HeightDataPerLayer.Add(FGuid(), MoveTemp(HeightData));
    TMap<FGuid, TArray<FLandscapeImportLayerInfo>> MaterialLayersPerLayer;
    TArray<FLandscapeImportLayerInfo>& ImportLayers = MaterialLayersPerLayer.Add(FGuid());
    for (int32 L = 0; L < Layers.Num(); ++L)
    {
        Layers[L].Info = ApplyBlendMethod(ResolveLayerInfo(Layers[L], nullptr, Asset), Layers[L]);
        if (!Layers[L].Info)
        {
            continue;
        }
        FLandscapeImportLayerInfo& ImportLayer = ImportLayers.Emplace_GetRef(Layers[L].Name);
        ImportLayer.LayerInfo = Layers[L].Info;
        ImportLayer.LayerData = MoveTemp(LayerWeights[L]);
    }

    NewLandscape->Import(FGuid::NewGuid(), 0, 0, Size - 1, Size - 1,
        Layout.SectionsPerComponent, Layout.QuadsPerSection,
        HeightDataPerLayer, TEXT(""), MaterialLayersPerLayer,
        ELandscapeImportAlphamapType::Additive, TArrayView<const FLandscapeLayer>());

    const FString Label = FString::Printf(TEXT("Landscape_%s"), *Asset->GetName());
    FActorLabelUtilities::SetActorLabelUnique(NewLandscape, Label);
    if (ULandscapeInfo* Info = NewLandscape->GetLandscapeInfo())
    {
        Info->UpdateLayerInfoMap(NewLandscape);
        for (const FPaintLayer& Layer : Layers)
        {
            if (Layer.Info)
            {
                RegisterTargetLayer(NewLandscape, Layer);
            }
        }

        // World Partition: split into streaming proxies so the landscape streams.
        ULandscapeSubsystem* LandscapeSubsystem = World->GetSubsystem<ULandscapeSubsystem>();
        if (LandscapeSubsystem && LandscapeSubsystem->IsGridBased())
        {
            LandscapeSubsystem->ChangeGridSize(Info, uint32(FMath::Clamp(Asset->WorldPartitionGridSize, 1, 64)));
        }
    }

    Asset->Modify();
    Asset->TargetLandscape = NewLandscape;

    Result.bSuccess = true;
    Result.bCreated = true;
    const FString Created = FString::Printf(TEXT("Created '%s' (%d x %d, %d x %d components, %d paint layers)."),
        *NewLandscape->GetActorLabel(), Size, Size, Layout.ComponentsPerSide, Layout.ComponentsPerSide, Layers.Num());
    Result.Message = Result.Message.IsEmpty() ? Created : Created + TEXT("\n") + Result.Message;
    return Result;
}

#undef LOCTEXT_NAMESPACE
