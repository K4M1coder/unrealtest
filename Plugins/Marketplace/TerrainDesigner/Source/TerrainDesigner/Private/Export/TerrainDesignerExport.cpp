// Copyright 2026 Anjo. All Rights Reserved.

#include "Export/TerrainDesignerExport.h"

#include "Level/TerrainDesignerLevelSpace.h"
#include "TerrainDesignerGraphAsset.h"

#include "ActorFactories/ActorFactory.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Components/SplineComponent.h"
#include "Editor.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "ScopedTransaction.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"

#define LOCTEXT_NAMESPACE "TerrainDesignerExport"

namespace
{
    FString SafeName(const FString& In)
    {
        FString Out = In;
        for (TCHAR& C : Out)
        {
            if (!FChar::IsAlnum(C) && C != TEXT('_') && C != TEXT('-'))
            {
                C = TEXT('_');
            }
        }
        return Out.IsEmpty() ? FString(TEXT("Mask")) : Out;
    }

    TArray<uint16> ToWords(const FTerrainHeightfield& Field)
    {
        TArray<uint16> Words;
        Words.SetNumUninitialized(Field.Num());
        for (int32 I = 0; I < Field.Num(); ++I)
        {
            Words[I] = uint16(FMath::RoundToInt32(FMath::Clamp(Field.Data[I], 0.0f, 1.0f) * 65535.0f));
        }
        return Words;
    }

    TArray<uint8> ToBytes(const FTerrainHeightfield& Field)
    {
        TArray<uint8> Bytes;
        Bytes.SetNumUninitialized(Field.Num());
        for (int32 I = 0; I < Field.Num(); ++I)
        {
            Bytes[I] = uint8(FMath::RoundToInt32(FMath::Clamp(Field.Data[I], 0.0f, 1.0f) * 255.0f));
        }
        return Bytes;
    }

    FName WaterTag(const UTerrainDesignerGraphAsset* Asset)
    {
        return FName(*FString::Printf(TEXT("TerrainDesigner.%s"), *Asset->GetName()));
    }

    // Writes a curve value at every spline point of a spline metadata object (reflection).
    void SetMetadataCurve(UObject* Metadata, FName CurveName, const TArray<float>& Values)
    {
        FStructProperty* Property = Metadata ? FindFProperty<FStructProperty>(Metadata->GetClass(), CurveName) : nullptr;
        if (!Property || Property->Struct != TBaseStructure<FInterpCurveFloat>::Get())
        {
            return;
        }
        FInterpCurveFloat* Curve = Property->ContainerPtrToValuePtr<FInterpCurveFloat>(Metadata);
        Curve->Points.Reset();
        for (int32 I = 0; I < Values.Num(); ++I)
        {
            Curve->Points.Emplace(float(I), Values[I]);
        }
    }

    void SetBoolProperty(UObject* Object, FName Name, bool bValue)
    {
        if (FBoolProperty* Property = Object ? FindFProperty<FBoolProperty>(Object->GetClass(), Name) : nullptr)
        {
            Property->SetPropertyValue_InContainer(Object, bValue);
        }
    }

    AActor* SpawnWithFactory(UWorld* World, UClass* Class, const FTransform& Transform)
    {
        UActorFactory* Factory = GEditor ? GEditor->FindActorFactoryForActorClass(Class) : nullptr;
        if (Factory)
        {
            return Factory->CreateActor(Class, World->GetCurrentLevel(), Transform);
        }
        FActorSpawnParameters Params;
        Params.ObjectFlags |= RF_Transactional;
        return World->SpawnActor(Class, &Transform, Params);
    }

    // Ramer-Douglas-Peucker on an open polyline (closed: call with first == last).
    void Simplify(const TArray<FVector2f>& In, float Tolerance, TArray<FVector2f>& Out)
    {
        if (In.Num() < 3)
        {
            Out = In;
            return;
        }
        TArray<bool> Keep;
        Keep.Init(false, In.Num());
        Keep[0] = Keep.Last() = true;
        TArray<TPair<int32, int32>> Stack;
        Stack.Emplace(0, In.Num() - 1);
        while (!Stack.IsEmpty())
        {
            const TPair<int32, int32> Range = Stack.Pop();
            const FVector2f A = In[Range.Key], B = In[Range.Value];
            const FVector2f AB = B - A;
            const float Len2 = FMath::Max(1e-6f, AB.SizeSquared());
            float Worst = 0.0f;
            int32 WorstIndex = INDEX_NONE;
            for (int32 I = Range.Key + 1; I < Range.Value; ++I)
            {
                const float T = FMath::Clamp(FVector2f::DotProduct(In[I] - A, AB) / Len2, 0.0f, 1.0f);
                const float D = FVector2f::Distance(In[I], A + AB * T);
                if (D > Worst)
                {
                    Worst = D;
                    WorstIndex = I;
                }
            }
            if (WorstIndex != INDEX_NONE && Worst > Tolerance)
            {
                Keep[WorstIndex] = true;
                Stack.Emplace(Range.Key, WorstIndex);
                Stack.Emplace(WorstIndex, Range.Value);
            }
        }
        Out.Reset();
        for (int32 I = 0; I < In.Num(); ++I)
        {
            if (Keep[I])
            {
                Out.Add(In[I]);
            }
        }
    }
}

// ---------------------------------------------------------------------------
// Files
// ---------------------------------------------------------------------------

bool TerrainDesignerExport::WriteFiles(const UTerrainDesignerGraphAsset* Asset, const FString& Folder,
    const FTerrainHeightfield& Height, const TArray<FMaskLayer>& Masks, const FTerrainDesignerEvalContext& Context,
    FString& OutMessage)
{
    if (!Asset || !Height.IsValid() || Folder.IsEmpty())
    {
        OutMessage = TEXT("Nothing to export.");
        return false;
    }
    IFileManager::Get().MakeDirectory(*Folder, true);
    const FString Base = Folder / SafeName(Asset->GetName());
    const int32 Size = Height.Size;

    // 0..1 maps to 0..65535, which is what Create Landscape writes as well.
    TArray<uint16> Height16;
    Height16.SetNumUninitialized(Height.Num());
    for (int32 I = 0; I < Height.Num(); ++I)
    {
        Height16[I] = uint16(FMath::RoundToInt32(FMath::Clamp(Height.Data[I], 0.0f, 1.0f) * 65535.0f));
    }

    int32 Written = 0;
    // R16 = raw little endian (Windows / UE are little endian).
    if (FFileHelper::SaveArrayToFile(TArrayView<const uint8>(reinterpret_cast<const uint8*>(Height16.GetData()),
        Height16.Num() * sizeof(uint16)), *(Base + TEXT("_Height.r16"))))
    {
        ++Written;
    }
    const FImageView HeightView(Height16.GetData(), Size, Size, ERawImageFormat::G16);
    if (FImageUtils::SaveImageByExtension(*(Base + TEXT("_Height.png")), HeightView))
    {
        ++Written;
    }

    for (const FMaskLayer& Mask : Masks)
    {
        if (!Mask.Mask.IsValid())
        {
            continue;
        }
        TArray<uint8> Bytes;
        TArray<uint16> Words;
        if (Mask.b16Bit)
        {
            Words = ToWords(Mask.Mask);
        }
        else
        {
            Bytes = ToBytes(Mask.Mask);
        }
        const FImageView MaskView = Mask.b16Bit
            ? FImageView(Words.GetData(), Mask.Mask.Size, Mask.Mask.Size, ERawImageFormat::G16)
            : FImageView(Bytes.GetData(), Mask.Mask.Size, Mask.Mask.Size, ERawImageFormat::G8);
        if (FImageUtils::SaveImageByExtension(*(Base + TEXT("_") + SafeName(Mask.Name) + TEXT(".png")), MaskView))
        {
            ++Written;
        }
    }

    // Values for the Landscape "Import from File" panel, matching Create Landscape.
    const double ScaleXY = double(Context.TerrainScaleMeters) * 100.0 / double(FMath::Max(1, Size - 1));
    const double ScaleZ = double(Context.TerrainHeightMeters) * 100.0 / 512.0;
    const double LocationZ = double(Asset->BaseElevationMeters) * 100.0 + 256.0 * ScaleZ;
    const FString Settings = FString::Printf(
        TEXT("Terrain Designer export: %s\r\n")
        TEXT("Resolution: %d x %d\r\n")
        TEXT("Terrain: %.1f m wide, %.1f m high, base elevation %.1f m\r\n\r\n")
        TEXT("Landscape import settings:\r\n")
        TEXT("  Scale X / Y: %.4f\r\n")
        TEXT("  Scale Z:     %.4f\r\n")
        TEXT("  Location:    X %.1f  Y %.1f  Z %.1f (centered on the world origin)\r\n"),
        *Asset->GetName(), Size, Size, Context.TerrainScaleMeters, Context.TerrainHeightMeters, Asset->BaseElevationMeters,
        ScaleXY, ScaleZ, -0.5 * (Size - 1) * ScaleXY, -0.5 * (Size - 1) * ScaleXY, LocationZ);
    FFileHelper::SaveStringToFile(Settings, *(Base + TEXT("_ImportSettings.txt")));

    OutMessage = FString::Printf(TEXT("Exported %d files to %s"), Written, *Folder);
    return Written > 0;
}

// ---------------------------------------------------------------------------
// Mask textures
// ---------------------------------------------------------------------------

bool TerrainDesignerExport::CreateMaskTextures(UTerrainDesignerGraphAsset* Asset, const TArray<FMaskLayer>& Masks,
    FString& OutMessage)
{
    if (!Asset || Masks.IsEmpty())
    {
        OutMessage = TEXT("No Paint Layer / Mask Export nodes to export.");
        return false;
    }
    const FString GraphFolder = FPackageName::GetLongPackagePath(Asset->GetPackage()->GetName());
    const FString Folder = GraphFolder / (SafeName(Asset->GetName()) + TEXT("_Masks"));

    int32 Count = 0;
    for (const FMaskLayer& Mask : Masks)
    {
        if (!Mask.Mask.IsValid())
        {
            continue;
        }
        const FString AssetName = FString::Printf(TEXT("T_%s_%s"), *SafeName(Asset->GetName()), *SafeName(Mask.Name));
        UPackage* Package = CreatePackage(*(Folder / AssetName));
        Package->FullyLoad();
        UTexture2D* Texture = FindObject<UTexture2D>(Package, *AssetName);
        const bool bCreated = Texture == nullptr;
        if (bCreated)
        {
            Texture = NewObject<UTexture2D>(Package, *AssetName, RF_Public | RF_Standalone | RF_Transactional);
        }
        Texture->PreEditChange(nullptr);
        if (Mask.b16Bit)
        {
            const TArray<uint16> Words = ToWords(Mask.Mask);
            Texture->Source.Init(Mask.Mask.Size, Mask.Mask.Size, 1, 1, TSF_G16, reinterpret_cast<const uint8*>(Words.GetData()));
        }
        else
        {
            const TArray<uint8> Bytes = ToBytes(Mask.Mask);
            Texture->Source.Init(Mask.Mask.Size, Mask.Mask.Size, 1, 1, TSF_G8, Bytes.GetData());
        }
        // Grayscale = uncompressed G8, or G16 for a 16-bit source.
        Texture->CompressionSettings = TC_Grayscale;
        Texture->SRGB = false;
        if (Mask.bGenerateMips)
        {
            // Mips need power-of-two sizes: stretch (keeps the 0..1 UV mapping, unlike padding).
            Texture->MipGenSettings = TMGS_SimpleAverage;
            Texture->PowerOfTwoMode = FMath::IsPowerOfTwo(Mask.Mask.Size)
                ? ETexturePowerOfTwoSetting::None : ETexturePowerOfTwoSetting::StretchToPowerOfTwo;
        }
        else
        {
            Texture->MipGenSettings = TMGS_NoMipmaps;
            Texture->PowerOfTwoMode = ETexturePowerOfTwoSetting::None;
        }
        Texture->AddressX = TA_Clamp;
        Texture->AddressY = TA_Clamp;
        Texture->PostEditChange();
        Package->MarkPackageDirty();
        if (bCreated)
        {
            FAssetRegistryModule::AssetCreated(Texture);
        }
        ++Count;
    }
    OutMessage = FString::Printf(TEXT("Created / updated %d mask textures in %s (save them with Save All)."), Count, *Folder);
    return Count > 0;
}

// ---------------------------------------------------------------------------
// Water shapes
// ---------------------------------------------------------------------------

bool TerrainDesignerExport::BuildRiverShapes(const FTerrainHeightfield& Input, const FTerrainHeightfield* Headwaters,
    const FTerrainDesignerEvalContext& Context, const TerrainHydrology::FRiverParams& Params,
    float BaseElevationMeters, TArray<FRiverShape>& OutRivers)
{
    TArray<TerrainHydrology::FRiverPath> Paths;
    if (!TerrainHydrology::BuildRiverPaths(Input, Headwaters, Context, Params, Paths))
    {
        return false;
    }
    const float PixelM = Context.PixelSizeMeters();
    const float Half = 0.5f * float(Input.Size - 1);
    const float HeightM = Context.TerrainHeightMeters;

    for (const TerrainHydrology::FRiverPath& Path : Paths)
    {
        const int32 Count = Path.Points.Num();
        if (Count < 2)
        {
            continue;
        }
        float Length = 0.0f, MeanWidth = 0.0f;
        for (int32 I = 0; I < Count; ++I)
        {
            MeanWidth += 2.0f * Path.HalfWidthPx[I] * PixelM / Count;
            if (I > 0)
            {
                Length += FVector2f::Distance(Path.Points[I], Path.Points[I - 1]) * PixelM;
            }
        }
        if (Length < FMath::Max(60.0f, 4.0f * MeanWidth))
        {
            continue; // too short to be worth a water body
        }

        // One spline point every few river widths keeps the spline light but faithful.
        FRiverShape& Shape = OutRivers.AddDefaulted_GetRef();
        float SinceLast = 0.0f;
        for (int32 I = 0; I < Count; ++I)
        {
            const float WidthM = 2.0f * Path.HalfWidthPx[I] * PixelM;
            if (I > 0)
            {
                SinceLast += FVector2f::Distance(Path.Points[I], Path.Points[I - 1]) * PixelM;
            }
            const bool bEnd = I == 0 || I == Count - 1;
            if (!bEnd && SinceLast < FMath::Max(25.0f, 3.0f * WidthM))
            {
                continue;
            }
            SinceLast = 0.0f;
            const FVector2f P = (Path.Points[I] - FVector2f(Half)) * PixelM;
            Shape.Points.Emplace(P.X, P.Y, Path.Bed[I] * HeightM + BaseElevationMeters);
            Shape.WidthMeters.Add(WidthM);
            Shape.DepthMeters.Add(FMath::Max(0.5f, Path.DepthN[I] * HeightM));
        }
    }
    return true;
}

namespace
{
    // Labels 4-connected regions where (Mask >= 0.5) == bWater. StartCell is the
    // first cell in raster order (topmost, then leftmost), which the tracer needs.
    int32 LabelRegions(const TArray<float>& Mask, int32 Size, bool bWater,
        TArray<int32>& OutLabel, TArray<int32>& OutStartCell, TArray<int32>& OutAreaPx)
    {
        const int32 Num = Size * Size;
        OutLabel.Init(INDEX_NONE, Num);
        OutStartCell.Reset();
        OutAreaPx.Reset();
        auto Match = [&](int32 C) { return (Mask[C] >= 0.5f) == bWater; };
        TArray<int32> Stack;
        int32 NumLabels = 0;
        for (int32 Seed = 0; Seed < Num; ++Seed)
        {
            if (OutLabel[Seed] != INDEX_NONE || !Match(Seed))
            {
                continue;
            }
            const int32 Id = NumLabels++;
            OutStartCell.Add(Seed);
            OutAreaPx.Add(0);
            OutLabel[Seed] = Id;
            Stack.Add(Seed);
            while (!Stack.IsEmpty())
            {
                const int32 C = Stack.Pop(EAllowShrinking::No);
                ++OutAreaPx[Id];
                const int32 X = C % Size, Y = C / Size;
                const int32 Neighbours[4] = { X > 0 ? C - 1 : -1, X < Size - 1 ? C + 1 : -1, Y > 0 ? C - Size : -1, Y < Size - 1 ? C + Size : -1 };
                for (int32 N : Neighbours)
                {
                    if (N >= 0 && OutLabel[N] == INDEX_NONE && Match(N))
                    {
                        OutLabel[N] = Id;
                        Stack.Add(N);
                    }
                }
            }
        }
        return NumLabels;
    }

    // Outer boundary of region Id (Moore-neighbour tracing), simplified to at
    // most MaxPoints, in graph meters. Returns false for degenerate regions.
    bool TraceRegionOutline(const TArray<int32>& Label, int32 Size, int32 Id, int32 StartCell, int32 AreaPx,
        const FTerrainDesignerEvalContext& Context, int32 MaxPoints, TArray<FVector2f>& OutMeters)
    {
        static const FIntPoint Dirs[8] = { {0, -1}, {1, -1}, {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1} };
        auto Inside = [&](int32 X, int32 Y) { return X >= 0 && Y >= 0 && X < Size && Y < Size && Label[Y * Size + X] == Id; };
        const FIntPoint Start(StartCell % Size, StartCell / Size);
        TArray<FVector2f> Loop;
        FIntPoint P = Start;
        int32 SearchFrom = 6; // west: nothing above or left of the start cell
        const int32 MaxSteps = 4 * AreaPx + 16;
        for (int32 Step = 0; Step < MaxSteps; ++Step)
        {
            Loop.Emplace(float(P.X), float(P.Y));
            bool bMoved = false;
            for (int32 K = 0; K < 8; ++K)
            {
                const int32 D = (SearchFrom + K) % 8;
                const FIntPoint Q = P + Dirs[D];
                if (Inside(Q.X, Q.Y))
                {
                    P = Q;
                    SearchFrom = (D + 6) % 8; // start next search just past the cell we came from
                    bMoved = true;
                    break;
                }
            }
            if (!bMoved || (P == Start && Step > 1))
            {
                break;
            }
        }
        if (Loop.Num() < 4)
        {
            return false;
        }
        const FVector2f First = Loop[0]; // copy: Add may reallocate
        Loop.Add(First);
        TArray<FVector2f> Simple;
        float Tolerance = 1.0f;
        do
        {
            Simplify(Loop, Tolerance, Simple);
            Tolerance *= 1.5f;
        }
        while (Simple.Num() > MaxPoints);
        Simple.Pop(); // closed loop: drop the duplicated start point
        if (Simple.Num() < 3)
        {
            return false;
        }
        const float PixelM = Context.PixelSizeMeters();
        const float Half = 0.5f * float(Size - 1);
        OutMeters.Reset(Simple.Num());
        for (const FVector2f& V : Simple)
        {
            OutMeters.Add((V - FVector2f(Half)) * PixelM);
        }
        return true;
    }
}

bool TerrainDesignerExport::BuildLakeShapes(const FTerrainHeightfield& Terrain, const FTerrainHeightfield& WaterMask,
    const FTerrainDesignerEvalContext& Context, float BaseElevationMeters, TArray<FLakeShape>& OutLakes,
    float MinAreaM2)
{
    const int32 Size = Terrain.Size;
    if (WaterMask.Size != Size)
    {
        return false;
    }
    TerrainHydrology::FDrainage Drainage;
    if (!TerrainHydrology::ComputeDrainage(Terrain, Context, Drainage))
    {
        return false;
    }

    TArray<int32> Label, StartCell, AreaPx;
    const int32 NumLabels = LabelRegions(WaterMask.Data, Size, true, Label, StartCell, AreaPx);

    // Lake level: spill height of the filled surface over the lake.
    TArray<float> Level;
    Level.Init(-TNumericLimits<float>::Max(), NumLabels);
    for (int32 C = 0; C < Label.Num(); ++C)
    {
        if (Label[C] != INDEX_NONE)
        {
            Level[Label[C]] = FMath::Max(Level[Label[C]], Drainage.Filled[C]);
        }
    }

    const float PixelM = Context.PixelSizeMeters();
    const int32 MinArea = FMath::Max(12, FMath::CeilToInt32(FMath::Max(0.0f, MinAreaM2) / (PixelM * PixelM)));
    for (int32 Id = 0; Id < NumLabels && OutLakes.Num() < 128; ++Id)
    {
        FLakeShape Lake;
        if (AreaPx[Id] >= MinArea && TraceRegionOutline(Label, Size, Id, StartCell[Id], AreaPx[Id], Context, 96, Lake.Outline))
        {
            Lake.LevelMeters = Level[Id] * Context.TerrainHeightMeters + BaseElevationMeters;
            OutLakes.Add(MoveTemp(Lake));
        }
    }
    return true;
}

void TerrainDesignerExport::ConformRiversToLakes(FWaterShapes& InOutShapes)
{
    struct FLakeBounds
    {
        const FLakeShape* Lake;
        FBox2f Box;
    };
    TArray<FLakeBounds> Lakes;
    for (const FLakeShape& Lake : InOutShapes.Lakes)
    {
        Lakes.Add({ &Lake, FBox2f(Lake.Outline) });
    }
    auto InsidePolygon = [](const TArray<FVector2f>& Poly, const FVector2f& P)
    {
        bool bInside = false;
        for (int32 I = 0, J = Poly.Num() - 1; I < Poly.Num(); J = I++)
        {
            if ((Poly[I].Y > P.Y) != (Poly[J].Y > P.Y)
                && P.X < (Poly[J].X - Poly[I].X) * (P.Y - Poly[I].Y) / (Poly[J].Y - Poly[I].Y) + Poly[I].X)
            {
                bInside = !bInside;
            }
        }
        return bInside;
    };

    // 1. Inside a lake the river surface is the lake surface (or lower).
    for (FRiverShape& River : InOutShapes.Rivers)
    {
        for (FVector3f& P : River.Points)
        {
            const FVector2f XY(P.X, P.Y);
            for (const FLakeBounds& L : Lakes)
            {
                if (L.Box.IsInside(XY) && InsidePolygon(L.Lake->Outline, XY))
                {
                    P.Z = FMath::Min(P.Z, L.Lake->LevelMeters);
                }
            }
        }
    }

    // 2. Never rising downstream, also across confluences (reaches share end / start points).
    auto Key = [](const FVector3f& P) { return FIntPoint(FMath::RoundToInt32(P.X * 0.5f), FMath::RoundToInt32(P.Y * 0.5f)); };
    for (int32 Pass = 0; Pass < 8; ++Pass)
    {
        TMap<FIntPoint, float> EndLevel; // lowest tributary end per confluence
        for (const FRiverShape& River : InOutShapes.Rivers)
        {
            if (River.Points.Num() >= 2)
            {
                const FVector3f& End = River.Points.Last();
                float& Level = EndLevel.FindOrAdd(Key(End), End.Z);
                Level = FMath::Min(Level, End.Z);
            }
        }
        bool bChanged = false;
        for (FRiverShape& River : InOutShapes.Rivers)
        {
            if (River.Points.IsEmpty())
            {
                continue;
            }
            if (const float* Level = EndLevel.Find(Key(River.Points[0])))
            {
                if (*Level < River.Points[0].Z - 1e-3f)
                {
                    River.Points[0].Z = *Level;
                    bChanged = true;
                }
            }
            for (int32 I = 1; I < River.Points.Num(); ++I)
            {
                if (River.Points[I].Z > River.Points[I - 1].Z + 1e-3f)
                {
                    River.Points[I].Z = River.Points[I - 1].Z;
                    bChanged = true;
                }
            }
        }
        if (!bChanged)
        {
            break;
        }
    }
}

bool TerrainDesignerExport::BuildSeaShape(const FTerrainHeightfield& WaterMask, const FTerrainDesignerEvalContext& Context,
    float LevelMeters, TArray<FLakeShape>& OutOceans)
{
    // UE Water oceans fill everything outside a closed spline around the land.
    // The largest land region becomes that "island"; smaller islands stick out
    // of the water surface on their own.
    const int32 Size = WaterMask.Size;
    TArray<int32> Label, StartCell, AreaPx;
    const int32 NumLand = LabelRegions(WaterMask.Data, Size, false, Label, StartCell, AreaPx);
    int32 WaterPx = WaterMask.Num();
    int32 Largest = INDEX_NONE;
    for (int32 Id = 0; Id < NumLand; ++Id)
    {
        WaterPx -= AreaPx[Id];
        if (Largest == INDEX_NONE || AreaPx[Id] > AreaPx[Largest])
        {
            Largest = Id;
        }
    }
    if (WaterPx <= 0 || Largest == INDEX_NONE)
    {
        return true; // no sea, or nothing but sea: nothing to export
    }
    FLakeShape Ocean;
    Ocean.LevelMeters = LevelMeters;
    if (TraceRegionOutline(Label, Size, Largest, StartCell[Largest], AreaPx[Largest], Context, 256, Ocean.Outline))
    {
        OutOceans.Add(MoveTemp(Ocean));
    }
    return true;
}

// ---------------------------------------------------------------------------
// UE Water bodies
// ---------------------------------------------------------------------------

bool TerrainDesignerExport::SpawnWaterBodies(UTerrainDesignerGraphAsset* Asset, const FWaterShapes& Shapes,
    const FTerrainDesignerEvalContext& Context, FString& OutMessage)
{
    UWorld* World = TerrainDesignerLevel::GetEditorWorld();
    UClass* RiverClass = FindObject<UClass>(FTopLevelAssetPath(TEXT("/Script/Water"), TEXT("WaterBodyRiver")));
    UClass* LakeClass = FindObject<UClass>(FTopLevelAssetPath(TEXT("/Script/Water"), TEXT("WaterBodyLake")));
    UClass* OceanClass = FindObject<UClass>(FTopLevelAssetPath(TEXT("/Script/Water"), TEXT("WaterBodyOcean")));
    UClass* ZoneClass = FindObject<UClass>(FTopLevelAssetPath(TEXT("/Script/Water"), TEXT("WaterZone")));
    if (!World || !Asset)
    {
        OutMessage = TEXT("No editor world.");
        return false;
    }
    if (!RiverClass || !LakeClass)
    {
        OutMessage = TEXT("UE Water is not available. Enable the \"Water\" plugin (Edit > Plugins) and restart the editor.");
        return false;
    }

    const FScopedTransaction Transaction(LOCTEXT("CreateWaterBodies", "Create Water Bodies from Terrain Graph"));
    const FName Tag = WaterTag(Asset);
    const FVector2D CenterCm = TerrainDesignerLevel::GetTerrainCenterCm(Asset);
    const FName Folder(*FString::Printf(TEXT("TerrainDesigner/%s"), *Asset->GetName()));

    // Regenerate: remove what the previous export created.
    int32 Removed = 0;
    for (TActorIterator<AActor> It(World); It; ++It)
    {
        if (It->ActorHasTag(Tag))
        {
            World->EditorDestroyActor(*It, true);
            ++Removed;
        }
    }

    // Water bodies need a Water Zone covering them.
    bool bHasZone = false;
    if (ZoneClass)
    {
        for (TActorIterator<AActor> It(World, ZoneClass); It; ++It)
        {
            bHasZone = true;
            break;
        }
        if (!bHasZone)
        {
            AActor* Zone = SpawnWithFactory(World, ZoneClass, FTransform(FVector(CenterCm.X, CenterCm.Y, Asset->BaseElevationMeters * 100.0)));
            if (Zone)
            {
                if (FStructProperty* Extent = FindFProperty<FStructProperty>(ZoneClass, TEXT("ZoneExtent")))
                {
                    const double Side = double(Context.TerrainScaleMeters) * 100.0 * 1.1;
                    *Extent->ContainerPtrToValuePtr<FVector2D>(Zone) = FVector2D(Side, Side);
                    FPropertyChangedEvent Changed(Extent);
                    Zone->PostEditChangeProperty(Changed);
                }
                Zone->Tags.Add(Tag);
                Zone->SetFolderPath(Folder);
                FActorLabelUtilities::SetActorLabelUnique(Zone, FString::Printf(TEXT("WaterZone_%s"), *Asset->GetName()));
            }
        }
    }

    auto ToWorld = [&CenterCm](const FVector3f& P)
    {
        return FVector(CenterCm.X + P.X * 100.0, CenterCm.Y + P.Y * 100.0, P.Z * 100.0);
    };

    // The terrain is already carved: water bodies must not modify the landscape again.
    auto Configure = [&](AActor* Actor, const FString& Label)
    {
        TInlineComponentArray<UActorComponent*> Components(Actor);
        for (UActorComponent* Component : Components)
        {
            SetBoolProperty(Component, TEXT("bAffectsLandscape"), false);
        }
        Actor->Tags.Add(Tag);
        Actor->SetFolderPath(Folder);
        FActorLabelUtilities::SetActorLabelUnique(Actor, Label);
    };

    auto FillSpline = [](AActor* Actor, const TArray<FVector>& Points, bool bClosed) -> USplineComponent*
    {
        USplineComponent* Spline = Actor->FindComponentByClass<USplineComponent>();
        if (!Spline)
        {
            return nullptr;
        }
        Spline->Modify();
        Spline->ClearSplinePoints(false);
        for (const FVector& P : Points)
        {
            Spline->AddSplinePoint(P, ESplineCoordinateSpace::World, false);
        }
        Spline->SetClosedLoop(bClosed, false);
        Spline->UpdateSpline();
        if (USplineMetadata* Metadata = Spline->GetSplinePointsMetadata())
        {
            Metadata->Fixup(Points.Num(), Spline);
        }
        return Spline;
    };

    int32 NumRivers = 0;
    for (const FRiverShape& River : Shapes.Rivers)
    {
        if (River.Points.Num() < 2)
        {
            continue;
        }
        TArray<FVector> Points;
        for (const FVector3f& P : River.Points)
        {
            Points.Add(ToWorld(P));
        }
        AActor* Actor = SpawnWithFactory(World, RiverClass, FTransform(Points[0]));
        if (!Actor)
        {
            continue;
        }
        Configure(Actor, FString::Printf(TEXT("River_%s"), *Asset->GetName()));
        if (USplineComponent* Spline = FillSpline(Actor, Points, false))
        {
            UObject* Metadata = Spline->GetSplinePointsMetadata();
            TArray<float> WidthCm, DepthCm;
            for (int32 I = 0; I < River.WidthMeters.Num(); ++I)
            {
                WidthCm.Add(River.WidthMeters[I] * 100.0f);
                DepthCm.Add(River.DepthMeters[I] * 100.0f);
            }
            SetMetadataCurve(Metadata, TEXT("RiverWidth"), WidthCm);
            SetMetadataCurve(Metadata, TEXT("Depth"), DepthCm);
            Spline->PostEditChange();
        }
        Actor->PostEditChange();
        ++NumRivers;
    }

    int32 NumLakes = 0;
    for (const FLakeShape& Lake : Shapes.Lakes)
    {
        TArray<FVector> Points;
        for (const FVector2f& P : Lake.Outline)
        {
            Points.Add(ToWorld(FVector3f(P.X, P.Y, Lake.LevelMeters)));
        }
        if (Points.Num() < 3)
        {
            continue;
        }
        FVector Center = FVector::ZeroVector;
        for (const FVector& P : Points)
        {
            Center += P / Points.Num();
        }
        AActor* Actor = SpawnWithFactory(World, LakeClass, FTransform(Center));
        if (!Actor)
        {
            continue;
        }
        Configure(Actor, FString::Printf(TEXT("Lake_%s"), *Asset->GetName()));
        if (USplineComponent* Spline = FillSpline(Actor, Points, true))
        {
            Spline->PostEditChange();
        }
        Actor->PostEditChange();
        ++NumLakes;
    }

    // Ocean: closed spline around the land at sea level; the water fills the
    // Water Zone outside it (Ocean Extents follow the zone).
    int32 NumOceans = 0;
    for (const FLakeShape& Ocean : Shapes.Oceans)
    {
        if (!OceanClass || Ocean.Outline.Num() < 3)
        {
            continue;
        }
        TArray<FVector> Points;
        for (const FVector2f& P : Ocean.Outline)
        {
            Points.Add(ToWorld(FVector3f(P.X, P.Y, Ocean.LevelMeters)));
        }
        AActor* Actor = SpawnWithFactory(World, OceanClass,
            FTransform(FVector(CenterCm.X, CenterCm.Y, Ocean.LevelMeters * 100.0)));
        if (!Actor)
        {
            continue;
        }
        Configure(Actor, FString::Printf(TEXT("Ocean_%s"), *Asset->GetName()));
        if (USplineComponent* Spline = FillSpline(Actor, Points, true))
        {
            Spline->PostEditChange();
        }
        Actor->PostEditChange();
        ++NumOceans;
    }

    OutMessage = FString::Printf(TEXT("Created %d rivers, %d lakes and %d oceans (UE Water)%s."), NumRivers, NumLakes, NumOceans,
        Removed > 0 ? *FString::Printf(TEXT(", replaced %d old actors"), Removed) : TEXT(""));
    return NumRivers + NumLakes + NumOceans > 0;
}

#undef LOCTEXT_NAMESPACE
