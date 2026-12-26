// Record biome extent samples for additional seeds at the L0 radius. This is a
// coverage experiment, not evidence that every point or every seed is walkable.
#include "Misc/AutomationTest.h"
#include "PlanetDetail.h"
#include "PlanetShape.h"
#include "Algo/Sort.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetBiomeSeedsTest, "UnrealMCPTest.Planet.BiomeSeeds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPlanetBiomeSeedsTest::RunTest(const FString&)
{
	constexpr double Radius = 10000000.0;
	constexpr int32 Count = 1200;
	constexpr double WalkStep = 10000.0;
	constexpr int32 MaxWalkSteps = 100;
	const double Golden = PI * (3.0 - FMath::Sqrt(5.0));
	double Mountains = 0.0, Depth = 0.0;
	PlanetDetail::ReliefFromRadius(Radius, Mountains, Depth);

	for (const int32 Seed : {1337, 7, 42})
	{
		FPlanetShape Shape;
		Shape.Init(Seed, Radius, Mountains, Depth);
		auto At = [&Shape](const FVector& Dir)
		{
			const double H = Shape.Height(Dir);
			const double Slope = FVector::DotProduct(Shape.Normal(Dir, 300.0), Dir);
			return Shape.Biome(Dir, H, Shape.Weights(Dir, H, Slope), Slope);
		};
		TArray<TArray<double>> Stretch;
		Stretch.SetNum(int32(EPlanetBiome::Count));
		TArray<int32> BestMetres;
		BestMetres.Init(0, Stretch.Num());
		// Keep the historical distribution intact. Search a denser grid only
		// for segment witnesses still missing after the first pass.
		constexpr int32 DenseCount = 20000;
		for (int32 Sample = 0; Sample < Count + DenseCount; ++Sample)
		{
			const bool bDense = Sample >= Count;
			if (bDense && !BestMetres.ContainsByPredicate([](int32 M) { return M < 400; })) break;
			const int32 i = bDense ? Sample - Count : Sample;
			const double Z = 1.0 - 2.0 * (i + 0.5) / (bDense ? DenseCount : Count);
			const double R = FMath::Sqrt(FMath::Max(0.0, 1.0 - Z * Z));
			const FVector Dir(FMath::Cos(Golden * i) * R, FMath::Sin(Golden * i) * R, Z);
			const int32 Here = int32(At(Dir));
			if (!TestTrue(TEXT("Biome index is valid"), Here >= 0 && Here < Stretch.Num())) return false;
			if (bDense && BestMetres[Here] >= 400) continue;
			FVector T, B;
			Dir.FindBestAxisVectors(T, B);
			// A strip may run diagonally across both of the historical axes.
			for (int32 Axis = 0; Axis < 8 && BestMetres[Here] < 400; ++Axis)
			{
				const double Theta = Axis * PI / 8.0;
				const FVector Along = T * FMath::Cos(Theta) + B * FMath::Sin(Theta);
				int32 LengthM = 0;
				for (const int32 Sign : {-1, 1})
				{
					for (int32 M = 10; LengthM < 400; M += 10)
					{
						const double Arc = Sign * M * 100.0 / Radius;
						if (int32(At(Dir * FMath::Cos(Arc) + Along * FMath::Sin(Arc))) != Here) break;
						LengthM += 10;
					}
				}
				BestMetres[Here] = FMath::Max(BestMetres[Here], LengthM);
			}
			if (bDense) continue;
			double Sum = 0.0;
			for (int32 k = 0; k < 4; ++k)
			{
				const double Angle = k * PI / 2.0;
				const FVector Way = T * FMath::Cos(Angle) + B * FMath::Sin(Angle);
				int32 n = 1;
				for (; n <= MaxWalkSteps; ++n)
				{
					if (int32(At((Dir + Way * (WalkStep * n / Radius)).GetSafeNormal())) != Here) break;
				}
				Sum += (n - 1) * WalkStep;
			}
			Stretch[Here].Add(Sum / 4.0);
		}
		for (int32 b = 0; b < Stretch.Num(); ++b)
		{
			TArray<double>& S = Stretch[b];
			Algo::Sort(S);
			const FString Segment = FString::Printf(TEXT("SEGMENT %d %s %d m (cap 400)"),
				Seed, FPlanetShape::BiomeName(EPlanetBiome(b)), BestMetres[b]);
			AddInfo(Segment);
			TestTrue(Segment, BestMetres[b] >= 400);
			if (S.IsEmpty())
			{
				AddError(FString::Printf(TEXT("Missing biome %d on seed %d in primary sample"), b, Seed));
				AddInfo(FString::Printf(TEXT("BIOME_SEED %d %s samples 0 (unmeasured)"), Seed, FPlanetShape::BiomeName(EPlanetBiome(b))));
				continue;
			}
			AddInfo(FString::Printf(TEXT("BIOME_SEED %d %s samples %d median_m %.0f p90_m %.0f"),
				Seed, FPlanetShape::BiomeName(EPlanetBiome(b)), S.Num(), S[S.Num() / 2] / 100.0,
				S[FMath::Min(S.Num() - 1, S.Num() * 9 / 10)] / 100.0));
		}
	}
	return true;
}

#endif
