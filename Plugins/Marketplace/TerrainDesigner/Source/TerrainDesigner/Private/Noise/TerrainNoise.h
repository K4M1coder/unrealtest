// Copyright 2026 Anjo. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

// Seeded, deterministic noise functions. Pure math on plain floats so they can
// be ported 1:1 to HLSL for the future GPU backend.
namespace TerrainNoise
{
    // ------------------------------------------------------------------
    // Hashing
    // ------------------------------------------------------------------

    FORCEINLINE uint32 Pcg(uint32 V)
    {
        const uint32 State = V * 747796405u + 2891336453u;
        const uint32 Word = ((State >> ((State >> 28u) + 4u)) ^ State) * 277803737u;
        return (Word >> 22u) ^ Word;
    }

    FORCEINLINE uint32 Hash2(int32 X, int32 Y, uint32 Seed)
    {
        return Pcg(uint32(X) ^ Pcg(uint32(Y) ^ Pcg(Seed)));
    }

    // 0..1
    FORCEINLINE float Hash01(uint32 H)
    {
        return float(H & 0x00FFFFFFu) / float(0x01000000u);
    }

    FORCEINLINE uint32 SeedForOctave(uint32 Seed, int32 Octave)
    {
        return Pcg(Seed + uint32(Octave) * 0x9E3779B9u);
    }

    FORCEINLINE FVector2f GradientAt(int32 X, int32 Y, uint32 Seed)
    {
        const float Angle = Hash01(Hash2(X, Y, Seed)) * UE_TWO_PI;
        return FVector2f(FMath::Cos(Angle), FMath::Sin(Angle));
    }

    // ------------------------------------------------------------------
    // Gradient noise with analytic derivatives (quintic interpolation).
    // Value range is roughly -1..1 after the internal scale.
    // ------------------------------------------------------------------

    struct FNoiseSample
    {
        float Value;
        FVector2f Derivative;
    };

    FORCEINLINE FNoiseSample GradientD(FVector2f P, uint32 Seed)
    {
        const int32 IX = FMath::FloorToInt32(P.X);
        const int32 IY = FMath::FloorToInt32(P.Y);
        const FVector2f F(P.X - IX, P.Y - IY);

        const FVector2f U(
            F.X * F.X * F.X * (F.X * (F.X * 6.0f - 15.0f) + 10.0f),
            F.Y * F.Y * F.Y * (F.Y * (F.Y * 6.0f - 15.0f) + 10.0f));
        const FVector2f DU(
            30.0f * F.X * F.X * (F.X * (F.X - 2.0f) + 1.0f),
            30.0f * F.Y * F.Y * (F.Y * (F.Y - 2.0f) + 1.0f));

        const FVector2f GA = GradientAt(IX,     IY,     Seed);
        const FVector2f GB = GradientAt(IX + 1, IY,     Seed);
        const FVector2f GC = GradientAt(IX,     IY + 1, Seed);
        const FVector2f GD = GradientAt(IX + 1, IY + 1, Seed);

        const float VA = GA.X * F.X          + GA.Y * F.Y;
        const float VB = GB.X * (F.X - 1.0f) + GB.Y * F.Y;
        const float VC = GC.X * F.X          + GC.Y * (F.Y - 1.0f);
        const float VD = GD.X * (F.X - 1.0f) + GD.Y * (F.Y - 1.0f);

        const float K = VA - VB - VC + VD;
        const float Value = VA + U.X * (VB - VA) + U.Y * (VC - VA) + U.X * U.Y * K;

        const FVector2f Deriv =
            GA + U.X * (GB - GA) + U.Y * (GC - GA) + U.X * U.Y * (GA - GB - GC + GD)
            + FVector2f(DU.X * (U.Y * K + VB - VA), DU.Y * (U.X * K + VC - VA));

        constexpr float Scale = 1.4142f;
        return { Value * Scale, Deriv * Scale };
    }

    FORCEINLINE float Gradient(FVector2f P, uint32 Seed)
    {
        return GradientD(P, Seed).Value;
    }

    // Rotation between octaves breaks up lattice-aligned artifacts.
    FORCEINLINE FVector2f RotateOctave(FVector2f P)
    {
        // ~36.87 degrees (3-4-5 triangle).
        return FVector2f(0.8f * P.X - 0.6f * P.Y, 0.6f * P.X + 0.8f * P.Y);
    }

    // ------------------------------------------------------------------
    // Band limiting
    // ------------------------------------------------------------------
    //
    // Octave O has a wavelength of 1 / Lacunarity^O noise units. MinWavelength
    // (noise units, 0 = off) is the shortest wavelength that may appear:
    // octaves at or below it are not evaluated, octaves up to twice that fade in
    // with a smoothstep. Nodes pass 2 * pixel size (and optionally a detail
    // scale) converted to noise units, so a preview and a build show the same
    // features and nothing finer than the grid aliases.
    //
    // The normalization always covers every requested octave, and faded octaves
    // are replaced by their expected value, so band limiting removes detail
    // without shifting the mean or the amplitude.

    FORCEINLINE float OctaveWeight(float Wavelength, float MinWavelength)
    {
        if (MinWavelength <= 0.0f)
        {
            return 1.0f;
        }
        const float T = FMath::Clamp(Wavelength / MinWavelength - 1.0f, 0.0f, 1.0f);
        return T * T * (3.0f - 2.0f * T);
    }

    // Mean of |Gradient|, measured once.
    inline float MeanAbsGradient()
    {
        static const float Mean = []()
        {
            double Sum = 0.0;
            constexpr int32 Count = 128;
            for (int32 Y = 0; Y < Count; ++Y)
            {
                for (int32 X = 0; X < Count; ++X)
                {
                    Sum += FMath::Abs(Gradient(FVector2f(X * 0.618034f + 0.11f, Y * 0.754878f + 0.37f), 12345u));
                }
            }
            return float(Sum / (Count * Count));
        }();
        return Mean;
    }

    // Sum of the amplitudes from octave O to Octaves - 1 (geometric series).
    FORCEINLINE float RemainingNorm(float Amp, float Gain, int32 Count)
    {
        float Norm = 0.0f;
        for (int32 I = 0; I < Count; ++I)
        {
            Norm += Amp;
            Amp *= Gain;
        }
        return Norm;
    }

    // ------------------------------------------------------------------
    // Fractals. All return roughly 0..1.
    // ------------------------------------------------------------------

    inline float Fbm(FVector2f P, uint32 Seed, int32 Octaves, float Lacunarity = 2.0f, float Gain = 0.5f,
        float MinWavelength = 0.0f)
    {
        float Sum = 0.0f, Amp = 1.0f, Norm = 0.0f, Wavelength = 1.0f;
        for (int32 O = 0; O < Octaves; ++O)
        {
            const float W = OctaveWeight(Wavelength, MinWavelength);
            if (W <= 0.0f)
            {
                Norm += RemainingNorm(Amp, Gain, Octaves - O); // zero-mean octaves: nothing to add
                break;
            }
            Sum += Gradient(P, SeedForOctave(Seed, O)) * Amp * W;
            Norm += Amp;
            Amp *= Gain;
            Wavelength /= Lacunarity;
            P = RotateOctave(P) * Lacunarity;
        }
        return FMath::Clamp(Sum / FMath::Max(Norm, 1e-6f) * 0.5f + 0.5f, 0.0f, 1.0f);
    }

    // Ridged multifractal: detail concentrates on the ridges (weight feedback).
    // SoftAbs > 0 rounds the ridge crests: |n| becomes sqrt(n^2 + k^2) - k.
    inline float Ridged(FVector2f P, uint32 Seed, int32 Octaves, float Lacunarity = 2.0f, float Gain = 0.5f,
        float Sharpness = 2.0f, float SoftAbs = 0.0f, float MinWavelength = 0.0f)
    {
        // Expected ridge value of one octave, used in place of faded octaves.
        const float MeanAbs = MeanAbsGradient();
        const float MeanSoftAbs = SoftAbs > 0.0f ? FMath::Sqrt(MeanAbs * MeanAbs + SoftAbs * SoftAbs) - SoftAbs : MeanAbs;
        const float MeanRidge = FMath::Pow(FMath::Clamp(1.0f - MeanSoftAbs, 0.0f, 1.0f), Sharpness);

        float Sum = 0.0f, Amp = 1.0f, Norm = 0.0f, Weight = 1.0f, Wavelength = 1.0f;
        for (int32 O = 0; O < Octaves; ++O)
        {
            const float Fade = OctaveWeight(Wavelength, MinWavelength);
            float N = MeanRidge;
            if (Fade > 0.0f)
            {
                const float G = Gradient(P, SeedForOctave(Seed, O));
                const float AbsG = SoftAbs > 0.0f ? FMath::Sqrt(G * G + SoftAbs * SoftAbs) - SoftAbs : FMath::Abs(G);
                N = FMath::Lerp(MeanRidge, FMath::Pow(FMath::Clamp(1.0f - AbsG, 0.0f, 1.0f), Sharpness), Fade);
            }
            N *= Weight;
            Weight = FMath::Clamp(N * 1.5f, 0.0f, 1.0f);
            Sum += N * Amp;
            Norm += Amp;
            Amp *= Gain;
            Wavelength /= Lacunarity;
            P = RotateOctave(P) * Lacunarity;
        }
        return FMath::Clamp(Sum / FMath::Max(Norm, 1e-6f), 0.0f, 1.0f);
    }

    inline float Billow(FVector2f P, uint32 Seed, int32 Octaves, float Lacunarity = 2.0f, float Gain = 0.5f,
        float MinWavelength = 0.0f)
    {
        const float MeanAbs = MeanAbsGradient();
        float Sum = 0.0f, Amp = 1.0f, Norm = 0.0f, Wavelength = 1.0f;
        for (int32 O = 0; O < Octaves; ++O)
        {
            const float W = OctaveWeight(Wavelength, MinWavelength);
            if (W <= 0.0f)
            {
                const float Rest = RemainingNorm(Amp, Gain, Octaves - O);
                Sum += MeanAbs * Rest;
                Norm += Rest;
                break;
            }
            Sum += FMath::Lerp(MeanAbs, FMath::Abs(Gradient(P, SeedForOctave(Seed, O))), W) * Amp;
            Norm += Amp;
            Amp *= Gain;
            Wavelength /= Lacunarity;
            P = RotateOctave(P) * Lacunarity;
        }
        return FMath::Clamp(Sum / FMath::Max(Norm, 1e-6f), 0.0f, 1.0f);
    }

    // "Eroded" fBm: accumulated derivatives damp detail on steep slopes, which
    // produces the gully / spur look of eroded terrain.
    inline float ErodedFbm(FVector2f P, uint32 Seed, int32 Octaves, float Lacunarity = 2.0f, float Gain = 0.5f,
        float Erosion = 1.0f, float MinWavelength = 0.0f)
    {
        float Sum = 0.0f, Amp = 1.0f, Norm = 0.0f, Wavelength = 1.0f;
        FVector2f D(0.0f, 0.0f);
        float Freq = 1.0f;
        for (int32 O = 0; O < Octaves; ++O)
        {
            const float W = OctaveWeight(Wavelength, MinWavelength);
            if (W <= 0.0f)
            {
                Norm += RemainingNorm(Amp, Gain, Octaves - O);
                break;
            }
            const FNoiseSample N = GradientD(P, SeedForOctave(Seed, O));
            D += N.Derivative * (Amp * Freq * W);
            Sum += W * Amp * N.Value / (1.0f + Erosion * (D.X * D.X + D.Y * D.Y));
            Norm += Amp;
            Amp *= Gain;
            Freq *= Lacunarity;
            Wavelength /= Lacunarity;
            P = RotateOctave(P) * Lacunarity;
        }
        return FMath::Clamp(Sum / FMath::Max(Norm, 1e-6f) * 0.5f + 0.5f, 0.0f, 1.0f);
    }

    // Domain warp offset in the same units as P.
    FORCEINLINE FVector2f WarpOffset(FVector2f P, uint32 Seed, int32 Octaves)
    {
        return FVector2f(
            Fbm(P, Seed ^ 0x68E31DA4u, Octaves) * 2.0f - 1.0f,
            Fbm(P + FVector2f(5.2f, 1.3f), Seed ^ 0xB5297A4Du, Octaves) * 2.0f - 1.0f);
    }

    // ------------------------------------------------------------------
    // Voronoi / cellular
    // ------------------------------------------------------------------

    struct FVoronoiSample
    {
        float F1;
        float F2;
        float CellValue; // 0..1 random value of the nearest cell
    };

    inline FVoronoiSample Voronoi(FVector2f P, uint32 Seed, float Jitter)
    {
        const int32 IX = FMath::FloorToInt32(P.X);
        const int32 IY = FMath::FloorToInt32(P.Y);

        float F1 = 1e9f, F2 = 1e9f;
        uint32 NearestHash = 0;
        for (int32 OY = -1; OY <= 1; ++OY)
        {
            for (int32 OX = -1; OX <= 1; ++OX)
            {
                const int32 CX = IX + OX;
                const int32 CY = IY + OY;
                const uint32 H = Hash2(CX, CY, Seed);
                const FVector2f Feature(
                    CX + 0.5f + (Hash01(H) - 0.5f) * Jitter,
                    CY + 0.5f + (Hash01(Pcg(H)) - 0.5f) * Jitter);
                const float Dist = FVector2f::Distance(P, Feature);
                if (Dist < F1)
                {
                    F2 = F1;
                    F1 = Dist;
                    NearestHash = H;
                }
                else if (Dist < F2)
                {
                    F2 = Dist;
                }
            }
        }
        return { F1, F2, Hash01(Pcg(NearestHash ^ 0x27D4EB2Fu)) };
    }

    // ------------------------------------------------------------------
    // Helpers
    // ------------------------------------------------------------------

    FORCEINLINE float SmoothStep(float Edge0, float Edge1, float X)
    {
        const float T = FMath::Clamp((X - Edge0) / FMath::Max(Edge1 - Edge0, 1e-6f), 0.0f, 1.0f);
        return T * T * (3.0f - 2.0f * T);
    }
}
