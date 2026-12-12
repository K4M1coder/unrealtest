// Copyright 2026 Anjo. All Rights Reserved.

#include "Nodes/TerrainDesignerLevelInputNodes.h"

#include "Level/TerrainDesignerLevelSpace.h"
#include "TerrainDesignerGraphAsset.h"

#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Landscape.h"
#include "LandscapeDataAccess.h"
#include "LandscapeEdit.h"
#include "LandscapeInfo.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#define LOCTEXT_NAMESPACE "TerrainDesignerLevelInputNodes"

const FName UTerrainDesignerSplineInputNode::SplineMaskPinName(TEXT("Mask"));
const FName UTerrainDesignerLandscapeInputNode::CoveragePinName(TEXT("Coverage"));

namespace
{
    using FInputs = TConstArrayView<const FTerrainHeightfield*>;
    using FOutputs = TArray<FTerrainHeightfield>;

    float AssetBaseElevation(const UEdGraphNode* Node)
    {
        const UTerrainDesignerGraphAsset* Asset = TerrainDesignerLevel::GetOwningAsset(Node);
        return Asset ? Asset->BaseElevationMeters : 0.0f;
    }

    // Bilinear sample of a W x H float image at fractional pixel coordinates.
    float SampleImage(const TArray<float>& Pixels, int32 W, int32 H, float X, float Y)
    {
        X = FMath::Clamp(X, 0.0f, float(W - 1));
        Y = FMath::Clamp(Y, 0.0f, float(H - 1));
        const int32 X0 = FMath::FloorToInt32(X), Y0 = FMath::FloorToInt32(Y);
        const int32 X1 = FMath::Min(X0 + 1, W - 1), Y1 = FMath::Min(Y0 + 1, H - 1);
        const float FX = X - X0, FY = Y - Y0;
        const float A = FMath::Lerp(Pixels[Y0 * W + X0], Pixels[Y0 * W + X1], FX);
        const float B = FMath::Lerp(Pixels[Y1 * W + X0], Pixels[Y1 * W + X1], FX);
        return FMath::Lerp(A, B, FY);
    }
}

FText UTerrainDesignerLevelInputNodeBase::GetMenuCategory() const
{
    return LOCTEXT("Category", "Level Inputs");
}

// ---------------------------------------------------------------------------
// Spline Input
// ---------------------------------------------------------------------------

FText UTerrainDesignerSplineInputNode::GetTerrainNodeTitle() const
{
    if (!ActorTag.IsNone())
    {
        return FText::Format(LOCTEXT("SplineTagTitle", "Spline Input: #{0}"), FText::FromName(ActorTag));
    }
    if (const AActor* Actor = SplineActor.Get())
    {
        return FText::Format(LOCTEXT("SplineActorTitle", "Spline Input: {0}"), FText::FromString(Actor->GetActorLabel()));
    }
    return LOCTEXT("SplineTitle", "Spline Input");
}

bool UTerrainDesignerSplineInputNode::DependsOnLevelObject(const UObject* Object) const
{
    const AActor* Actor = Cast<AActor>(Object);
    if (!Actor)
    {
        if (const UActorComponent* Component = Cast<UActorComponent>(Object))
        {
            Actor = Component->GetOwner();
        }
    }
    if (!Actor)
    {
        return false;
    }
    return SplineActor.Get() == Actor || (!ActorTag.IsNone() && Actor->ActorHasTag(ActorTag));
}

TSharedPtr<FTerrainOp> UTerrainDesignerSplineInputNode::CreateOp() const
{
    const UTerrainDesignerGraphAsset* Asset = TerrainDesignerLevel::GetOwningAsset(this);
    const float TerrainScale = Asset ? FMath::Max(10.0f, Asset->TerrainScaleMeters) : 4000.0f;

    // Sample the splines now (game thread); the op only sees plain points.
    TArray<TerrainDesignerLevel::FPolyline> Polylines;
    TerrainDesignerLevel::SampleSplines(TerrainDesignerLevel::FindActors(SplineActor, ActorTag),
        TerrainDesignerLevel::GetTerrainCenterCm(Asset), FMath::Max(0.5f, TerrainScale / 2048.0f), Polylines);

    const ETerrainSplineOperation LocalOperation = Operation;
    const float HalfWidth = 0.5f * FMath::Max(0.0f, WidthMeters);
    const float Falloff = FMath::Max(0.0f, FalloffMeters);
    const float LocalHeight = FMath::Max(0.0f, HeightMeters);
    const float LocalOffset = HeightOffsetMeters;
    const bool bFill = bFillClosedSplines;
    const float BaseElevation = AssetBaseElevation(this);

    // Closed splines: inside pixels far from the outline use the average outline height.
    TArray<float> MeanZ;
    for (const TerrainDesignerLevel::FPolyline& Polyline : Polylines)
    {
        float Sum = 0.0f;
        for (const FVector3f& P : Polyline.Points)
        {
            Sum += P.Z;
        }
        MeanZ.Add(Polyline.Points.IsEmpty() ? 0.0f : Sum / Polyline.Points.Num());
    }
    float FillZ = 0.0f;
    for (float Z : MeanZ)
    {
        FillZ += Z / FMath::Max(1, MeanZ.Num());
    }
    const uint32 SplineHash = TerrainDesignerLevel::HashPolylines(Polylines);

    TSharedRef<FTerrainOp> Op = MakeTerrainOp([=, Polylines = MoveTemp(Polylines)](const FTerrainDesignerEvalContext& Context,
        FInputs Inputs, FOutputs& Outputs, FString& OutError)
    {
        const int32 Size = Context.Resolution;
        const int32 Num = Size * Size;
        if (!Outputs[0].Initialize(Size) || !Outputs[1].Initialize(Size))
        {
            OutError = TEXT("Invalid resolution.");
            return false;
        }
        const FTerrainHeightfield* Input = Inputs[0];

        TArray<float> Distance, Z, Inside;
        TerrainDesignerLevel::RasterizeDistance(Polylines, Context, HalfWidth + Falloff + 1.0f, Distance, nullptr, &Z);
        if (bFill)
        {
            TerrainDesignerLevel::RasterizeInside(Polylines, Context, Inside);
        }
        if (Context.IsCancelled())
        {
            OutError = TEXT("Cancelled");
            return false;
        }

        const float InvHeight = 1.0f / Context.TerrainHeightMeters;
        ParallelFor(Num, [&](int32 I)
        {
            const float D = Distance[I];
            const bool bInside = bFill && Inside[I] > 0.5f;
            float M = 0.0f;
            if (bInside || D <= HalfWidth)
            {
                M = 1.0f;
            }
            else if (D < HalfWidth + Falloff)
            {
                M = 1.0f - FMath::SmoothStep(0.0f, 1.0f, (D - HalfWidth) / FMath::Max(1e-3f, Falloff));
            }

            const float H = Input ? Input->Data[I] : 0.0f;
            float Result = H;
            switch (LocalOperation)
            {
            case ETerrainSplineOperation::Raise:
                Result = H + M * LocalHeight * InvHeight;
                break;
            case ETerrainSplineOperation::Lower:
                Result = H - M * LocalHeight * InvHeight;
                break;
            case ETerrainSplineOperation::Flatten:
            {
                const float SplineZ = D < TNumericLimits<float>::Max() ? Z[I] : FillZ;
                Result = FMath::Lerp(H, (SplineZ + LocalOffset - BaseElevation) * InvHeight, M);
                break;
            }
            case ETerrainSplineOperation::MaskOnly:
            default:
                break;
            }
            Outputs[0].Data[I] = Result;
            Outputs[1].Data[I] = M;
        });
        return true;
    });

    Op->DataHash = HashCombine(SplineHash, GetTypeHash(BaseElevation));
    return Op;
}

// ---------------------------------------------------------------------------
// Landscape Input
// ---------------------------------------------------------------------------

FText UTerrainDesignerLandscapeInputNode::GetTerrainNodeTitle() const
{
    if (const ALandscape* Actor = Landscape.Get())
    {
        return FText::Format(LOCTEXT("LandscapeActorTitle", "Landscape Input: {0}"), FText::FromString(Actor->GetActorLabel()));
    }
    return LOCTEXT("LandscapeTitle", "Landscape Input");
}

TSharedPtr<FTerrainOp> UTerrainDesignerLandscapeInputNode::CreateOp() const
{
    const UTerrainDesignerGraphAsset* Asset = TerrainDesignerLevel::GetOwningAsset(this);
    const FVector2D CenterCm = TerrainDesignerLevel::GetTerrainCenterCm(Asset);
    const float BaseElevation = AssetBaseElevation(this);

    // Read heights now (game thread) as world meters.
    TSharedPtr<TArray<float>> Heights = MakeShared<TArray<float>>();
    int32 Width = 0, Height = 0;
    // Graph meters (from the terrain center) -> landscape vertex coordinates:
    // FX = AX.X * WX + AX.Y * WY + AX.Z (same for FY with AY). Includes yaw.
    FVector3f AX(1.0f, 0.0f, 0.0f);
    FVector3f AY(0.0f, 1.0f, 0.0f);

    ALandscape* Actor = Landscape.Get();
    ULandscapeInfo* Info = Actor && Actor->GetWorld() == TerrainDesignerLevel::GetEditorWorld() ? Actor->GetLandscapeInfo() : nullptr;
    int32 MinX, MinY, MaxX, MaxY;
    if (Info && Info->GetLandscapeExtent(MinX, MinY, MaxX, MaxY))
    {
        Width = MaxX - MinX + 1;
        Height = MaxY - MinY + 1;
        TArray<uint16> Raw;
        Raw.SetNumZeroed(Width * Height);
        FLandscapeEditDataInterface Edit(Info);
        Edit.GetHeightData(MinX, MinY, MaxX, MaxY, Raw.GetData(), 0);

        const FTransform Transform = Actor->GetActorTransform();
        const FVector Scale = Transform.GetScale3D();
        const FVector Location = Transform.GetLocation();
        const double Yaw = FMath::DegreesToRadians(Transform.Rotator().Yaw);
        const double C = FMath::Cos(Yaw), S = FMath::Sin(Yaw);
        // Inverse rotation of (world - location), divided by scale, minus the extent origin.
        const double DX0 = CenterCm.X - Location.X, DY0 = CenterCm.Y - Location.Y;
        AX = FVector3f(float(C * 100.0 / Scale.X), float(S * 100.0 / Scale.X), float((C * DX0 + S * DY0) / Scale.X - MinX));
        AY = FVector3f(float(-S * 100.0 / Scale.Y), float(C * 100.0 / Scale.Y), float((-S * DX0 + C * DY0) / Scale.Y - MinY));

        Heights->SetNumUninitialized(Raw.Num());
        const double LocationZ = Transform.GetLocation().Z;
        for (int32 I = 0; I < Raw.Num(); ++I)
        {
            (*Heights)[I] = float((LocationZ + LandscapeDataAccess::GetLocalHeight(Raw[I]) * Scale.Z) * 0.01);
        }
    }

    const bool bValid = Width > 1 && Height > 1;
    TSharedRef<FTerrainOp> Op = MakeTerrainOp([=](const FTerrainDesignerEvalContext& Context,
        FInputs, FOutputs& Outputs, FString& OutError)
    {
        if (!bValid)
        {
            OutError = TEXT("Landscape Input: pick a Landscape that is in the open level.");
            return false;
        }
        const int32 Size = Context.Resolution;
        if (!Outputs[0].Initialize(Size) || !Outputs[1].Initialize(Size))
        {
            OutError = TEXT("Invalid resolution.");
            return false;
        }
        const float InvHeight = 1.0f / Context.TerrainHeightMeters;
        TerrainOpUtils::ForEachPixel(Context, Size, [&](int32, int32, float U, float V, int32 Index)
        {
            const float WX = (U - 0.5f) * Context.TerrainScaleMeters;
            const float WY = (V - 0.5f) * Context.TerrainScaleMeters;
            const float FX = AX.X * WX + AX.Y * WY + AX.Z;
            const float FY = AY.X * WX + AY.Y * WY + AY.Z;
            const bool bCovered = FX >= -0.5f && FY >= -0.5f && FX <= Width - 0.5f && FY <= Height - 0.5f;
            const float Z = SampleImage(*Heights, Width, Height, FX, FY);
            Outputs[0].Data[Index] = (Z - BaseElevation) * InvHeight;
            Outputs[1].Data[Index] = bCovered ? 1.0f : 0.0f;
        });
        return true;
    });

    uint32 Hash = bValid ? FCrc::MemCrc32(Heights->GetData(), Heights->Num() * sizeof(float)) : 0u;
    Hash = HashCombine(Hash, GetTypeHash(AX));
    Hash = HashCombine(Hash, GetTypeHash(AY));
    Hash = HashCombine(Hash, GetTypeHash(BaseElevation));
    Op->DataHash = Hash;
    return Op;
}

// ---------------------------------------------------------------------------
// Heightmap File
// ---------------------------------------------------------------------------

FText UTerrainDesignerHeightmapFileNode::GetTerrainNodeTitle() const
{
    if (!File.FilePath.IsEmpty())
    {
        return FText::Format(LOCTEXT("FileTitle", "Heightmap: {0}"), FText::FromString(FPaths::GetCleanFilename(File.FilePath)));
    }
    return LOCTEXT("HeightmapTitle", "Heightmap File");
}

TSharedPtr<FTerrainOp> UTerrainDesignerHeightmapFileNode::CreateOp() const
{
    FString Path = File.FilePath;
    if (FPaths::IsRelative(Path))
    {
        Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(), Path);
    }
    const FDateTime Timestamp = IFileManager::Get().GetTimeStamp(*Path);
    FString LoadError;

    if (ImageCache.Path != Path || ImageCache.Timestamp != Timestamp || !ImageCache.Pixels.IsValid())
    {
        ImageCache = FImageCache();
        ImageCache.Path = Path;
        ImageCache.Timestamp = Timestamp;

        TSharedPtr<TArray<float>> Pixels = MakeShared<TArray<float>>();
        const FString Extension = FPaths::GetExtension(Path).ToLower();
        if (Path.IsEmpty() || !FPaths::FileExists(Path))
        {
            LoadError = TEXT("Heightmap File: file not found.");
        }
        else if (Extension == TEXT("r16") || Extension == TEXT("raw"))
        {
            TArray<uint8> Bytes;
            FFileHelper::LoadFileToArray(Bytes, *Path);
            const int32 Count = Bytes.Num() / 2;
            const int32 Side = FMath::FloorToInt32(FMath::Sqrt(double(Count)));
            if (Side < 2 || Side * Side != Count)
            {
                LoadError = TEXT("Heightmap File: R16/RAW must be square 16-bit (e.g. 1009 x 1009).");
            }
            else
            {
                Pixels->SetNumUninitialized(Count);
                for (int32 I = 0; I < Count; ++I)
                {
                    const uint16 V = uint16(Bytes[I * 2]) | (uint16(Bytes[I * 2 + 1]) << 8);
                    (*Pixels)[I] = float(V) / 65535.0f;
                }
                ImageCache.Width = ImageCache.Height = Side;
            }
        }
        else
        {
            FImage Image;
            if (!FImageUtils::LoadImage(*Path, Image))
            {
                LoadError = TEXT("Heightmap File: could not read the image.");
            }
            else
            {
                // Linear float keeps 16-bit precision; gray = red channel of heightmaps.
                FImage Linear;
                Image.CopyTo(Linear, ERawImageFormat::R32F, EGammaSpace::Linear);
                const TArrayView64<float> Values = Linear.AsR32F();
                Pixels->SetNumUninitialized(int32(Values.Num()));
                for (int64 I = 0; I < Values.Num(); ++I)
                {
                    (*Pixels)[int32(I)] = Values[I];
                }
                ImageCache.Width = Linear.SizeX;
                ImageCache.Height = Linear.SizeY;
            }
        }
        if (LoadError.IsEmpty())
        {
            ImageCache.Pixels = Pixels;
        }
        else
        {
            ImageCache.Path.Reset(); // retry next time
        }
    }

    const TSharedPtr<const TArray<float>> Pixels = ImageCache.Pixels;
    const int32 W = ImageCache.Width, H = ImageCache.Height;
    const float Scale = HeightScale, Offset = HeightOffset;
    const bool bFlip = bFlipY;

    TSharedRef<FTerrainOp> Op = MakeTerrainOp([=](const FTerrainDesignerEvalContext& Context,
        FInputs, FOutputs& Outputs, FString& OutError)
    {
        if (!Pixels.IsValid())
        {
            OutError = LoadError;
            return false;
        }
        if (!Outputs[0].Initialize(Context.Resolution))
        {
            OutError = TEXT("Invalid resolution.");
            return false;
        }
        TerrainOpUtils::ForEachPixel(Context, Context.Resolution, [&](int32, int32, float U, float V, int32 Index)
        {
            const float Y = bFlip ? 1.0f - V : V;
            Outputs[0].Data[Index] = SampleImage(*Pixels, W, H, U * (W - 1), Y * (H - 1)) * Scale + Offset;
        });
        return true;
    });
    Op->DataHash = HashCombine(GetTypeHash(Path), GetTypeHash(Timestamp));
    return Op;
}

#undef LOCTEXT_NAMESPACE
