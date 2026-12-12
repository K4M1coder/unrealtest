// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

// Square grid of normalized heights (nominally 0..1).
struct FTerrainHeightfield
{
    int32 Size = 0;
    TArray<float> Data;

    bool Initialize(int32 InSize)
    {
        if (InSize < 2 || int64(InSize) * int64(InSize) > MAX_int32)
        {
            return false;
        }
        Size = InSize;
        Data.SetNumZeroed(InSize * InSize);
        return true;
    }

    bool IsValid() const { return Size >= 2 && Data.Num() == Size * Size; }

    int32 Num() const { return Data.Num(); }

    int64 GetMemoryBytes() const { return int64(Data.Num()) * sizeof(float); }

    float Get(int32 X, int32 Y) const { return Data[Y * Size + X]; }

    float GetClamped(int32 X, int32 Y) const
    {
        return Data[FMath::Clamp(Y, 0, Size - 1) * Size + FMath::Clamp(X, 0, Size - 1)];
    }

    void Set(int32 X, int32 Y, float Value) { Data[Y * Size + X] = Value; }

    // Bilinear sample in pixel coordinates (clamped to the edges).
    float SamplePixel(float PX, float PY) const
    {
        PX = FMath::Clamp(PX, 0.0f, float(Size - 1));
        PY = FMath::Clamp(PY, 0.0f, float(Size - 1));
        const int32 X0 = FMath::Min(int32(PX), Size - 2);
        const int32 Y0 = FMath::Min(int32(PY), Size - 2);
        const float FX = PX - X0;
        const float FY = PY - Y0;
        const float* Row0 = &Data[Y0 * Size + X0];
        const float* Row1 = Row0 + Size;
        return FMath::Lerp(FMath::Lerp(Row0[0], Row0[1], FX), FMath::Lerp(Row1[0], Row1[1], FX), FY);
    }

    float SampleUV(float U, float V) const { return SamplePixel(U * (Size - 1), V * (Size - 1)); }

    // Central-difference gradient in normalized height per pixel.
    void Gradient(int32 X, int32 Y, float& OutGX, float& OutGY) const
    {
        const int32 L = FMath::Max(X - 1, 0), R = FMath::Min(X + 1, Size - 1);
        const int32 D = FMath::Max(Y - 1, 0), U = FMath::Min(Y + 1, Size - 1);
        OutGX = (Get(R, Y) - Get(L, Y)) / float(R - L);
        OutGY = (Get(X, U) - Get(X, D)) / float(U - D);
    }

    void GetMinMax(float& OutMin, float& OutMax) const
    {
        OutMin = TNumericLimits<float>::Max();
        OutMax = TNumericLimits<float>::Lowest();
        for (const float V : Data)
        {
            OutMin = FMath::Min(OutMin, V);
            OutMax = FMath::Max(OutMax, V);
        }
    }

    // Remaps to 0..1 (no-op for flat data).
    void Normalize()
    {
        float Min, Max;
        GetMinMax(Min, Max);
        const float Range = Max - Min;
        if (Range <= KINDA_SMALL_NUMBER)
        {
            return;
        }
        const float Inv = 1.0f / Range;
        for (float& V : Data)
        {
            V = (V - Min) * Inv;
        }
    }

    void Clamp01()
    {
        for (float& V : Data)
        {
            V = FMath::Clamp(V, 0.0f, 1.0f);
        }
    }
};
