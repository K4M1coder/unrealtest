// Copyright 2026 Anjo. All Rights Reserved.

#include "TerrainDesignerOp.h"

void TerrainOpUtils::ApplyMask(
    const FTerrainHeightfield& Original,
    const FTerrainHeightfield* Mask,
    FTerrainHeightfield& InOutResult
)
{
    if (!Mask || Mask->Size != InOutResult.Size || Original.Size != InOutResult.Size)
    {
        return;
    }

    const int32 Size = InOutResult.Size;
    ParallelFor(Size, [&](int32 Y)
    {
        const int32 Start = Y * Size;
        for (int32 I = Start; I < Start + Size; ++I)
        {
            const float M = FMath::Clamp(Mask->Data[I], 0.0f, 1.0f);
            InOutResult.Data[I] = FMath::Lerp(Original.Data[I], InOutResult.Data[I], M);
        }
    });
}

// One box-blur pass along rows (bHorizontal) or columns with a running sum.
static void BoxBlurPass(const TArray<float>& Src, TArray<float>& Dst, int32 Size, int32 Radius, bool bHorizontal)
{
    const float Inv = 1.0f / float(2 * Radius + 1);
    ParallelFor(Size, [&](int32 Line)
    {
        auto Index = [&](int32 I) -> int32
        {
            I = FMath::Clamp(I, 0, Size - 1);
            return bHorizontal ? (Line * Size + I) : (I * Size + Line);
        };

        float Sum = 0.0f;
        for (int32 I = -Radius; I <= Radius; ++I)
        {
            Sum += Src[Index(I)];
        }
        for (int32 I = 0; I < Size; ++I)
        {
            Dst[Index(I)] = Sum * Inv;
            Sum += Src[Index(I + Radius + 1)] - Src[Index(I - Radius)];
        }
    });
}

void TerrainOpUtils::GaussianBlur(FTerrainHeightfield& InOut, float SigmaPixels)
{
    if (SigmaPixels < 0.35f || !InOut.IsValid())
    {
        return;
    }

    // Box width for 3 passes approximating the requested sigma.
    const float IdealWidth = FMath::Sqrt(12.0f * SigmaPixels * SigmaPixels / 3.0f + 1.0f);
    const int32 Radius = FMath::Clamp(FMath::RoundToInt32((IdealWidth - 1.0f) * 0.5f), 1, InOut.Size / 2);

    TArray<float> Temp;
    Temp.SetNumUninitialized(InOut.Data.Num());
    for (int32 Pass = 0; Pass < 3; ++Pass)
    {
        BoxBlurPass(InOut.Data, Temp, InOut.Size, Radius, true);
        BoxBlurPass(Temp, InOut.Data, InOut.Size, Radius, false);
    }
}

float TerrainOpUtils::SampleCubicUV(const FTerrainHeightfield& Field, float U, float V)
{
    const int32 Size = Field.Size;
    const float PX = FMath::Clamp(U, 0.0f, 1.0f) * (Size - 1);
    const float PY = FMath::Clamp(V, 0.0f, 1.0f) * (Size - 1);
    const int32 X1 = FMath::Min(int32(PX), Size - 2);
    const int32 Y1 = FMath::Min(int32(PY), Size - 2);
    const float FX = PX - X1;
    const float FY = PY - Y1;

    auto Weights = [](float T, float W[4])
    {
        const float T2 = T * T, T3 = T2 * T;
        W[0] = -0.5f * T3 + T2 - 0.5f * T;
        W[1] = 1.5f * T3 - 2.5f * T2 + 1.0f;
        W[2] = -1.5f * T3 + 2.0f * T2 + 0.5f * T;
        W[3] = 0.5f * T3 - 0.5f * T2;
    };
    float WX[4], WY[4];
    Weights(FX, WX);
    Weights(FY, WY);

    float Sum = 0.0f;
    for (int32 J = 0; J < 4; ++J)
    {
        const int32 Row = FMath::Clamp(Y1 - 1 + J, 0, Size - 1) * Size;
        float RowSum = 0.0f;
        for (int32 I = 0; I < 4; ++I)
        {
            RowSum += WX[I] * Field.Data[Row + FMath::Clamp(X1 - 1 + I, 0, Size - 1)];
        }
        Sum += WY[J] * RowSum;
    }
    return Sum;
}

void TerrainOpUtils::ResampleField(const FTerrainHeightfield& Source, int32 NewSize, FTerrainHeightfield& Out, bool bCubic)
{
    if (NewSize == Source.Size)
    {
        Out = Source;
        return;
    }
    const FTerrainHeightfield* Src = &Source;
    FTerrainHeightfield Filtered;
    const float Ratio = float(Source.Size - 1) / float(NewSize - 1);
    if (Ratio > 1.0f)
    {
        // Shrinking: low-pass first, then plain bilinear is enough.
        Filtered = Source;
        TerrainOpUtils::GaussianBlur(Filtered, Ratio * 0.5f);
        Src = &Filtered;
        bCubic = false;
    }
    Out.Initialize(NewSize);
    const float Inv = 1.0f / float(NewSize - 1);
    ParallelFor(NewSize, [&](int32 Y)
    {
        for (int32 X = 0; X < NewSize; ++X)
        {
            Out.Set(X, Y, bCubic ? SampleCubicUV(*Src, X * Inv, Y * Inv) : Src->SampleUV(X * Inv, Y * Inv));
        }
    });
}
