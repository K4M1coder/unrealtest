#include "PlanetShape.h"
#include "PlanetDetail.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

// The colour of the ground passes from one kind of country to the next without a line (T252).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetGroundLookTest, "UnrealMCPTest.Planet.GroundLookContinuous", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetGroundLookTest::RunTest(const FString&)
{
	FPlanetShape Shape;
	double Mountains = 0.0, Depth = 0.0;
	PlanetDetail::ReliefFromRadius(1.0e7, Mountains, Depth);
	Shape.Init(1337, 1.0e7, Mountains, Depth);
	FRandomStream Rng(7);
	double Worst = 0.0;
	int32 Steps = 0, Abrupt = 0, Shores = 0;
	for (int32 i = 0; i < 1500; ++i)
	{
		const FVector Dir = Rng.VRand();
		if (Shape.Height(Dir) < 60.0) continue;
		FVector T, B;
		Dir.FindBestAxisVectors(T, B);
		FLinearColor Last, Before;
		double Under = 0.0;
		for (int32 k = 0; k < 12; ++k)
		{
			const FVector At = (Dir + T * (k * 100.0 / Shape.Radius)).GetSafeNormal();
			const double H = Shape.Height(At), Slope = FVector::DotProduct(Shape.Normal(At, 300.0), At);
			const FLinearColor W = Shape.Weights(At, H, Slope), Look = Shape.GroundLook(At, H, W, Slope);
			// Low sand far inland under a desert sky is no beach.
			if (Shape.Biome(At, H, W, Slope) == EPlanetBiome::Beach && FPlanetShape::Arid(Shape.Climate(At, H)) > 0.9 && Shape.Seaside(At) < 0.1) ++Shores;
			if (k > 0)
			{
				const double Change = FMath::Max3(FMath::Abs(Look.R - Last.R), FMath::Abs(Look.G - Last.G), FMath::Abs(Look.B - Last.B));
				Worst = FMath::Max(Worst, Change);
				// Where rock gives way to earth, or a bank to its water, the ground itself changes: only the colour alone counts.
				const bool bOther = FMath::Abs(W.R - Before.R) > 0.04f || FMath::Abs(W.B - Before.B) > 0.04f || FMath::Abs(W.A - Before.A) > 0.04f;
				Abrupt += !bOther && Change > 0.12;
				if (!bOther && Change > 0.12) AddInfo(FString::Printf(TEXT("ABRUPT %.2f at %.0f then %.0f cm, water %.0f, lava %.2f, marsh %.2f, weights %s then %s, look %s then %s"), Change, Under, H,
					Shape.WaterLevel(At), Shape.LavaDistance(At), Shape.MarshShare(At, H, W), *Before.ToString(), *W.ToString(), *Last.ToString(), *Look.ToString()));
				++Steps;
			}
			Last = Look;
			Before = W;
			Under = H;
		}
	}
	TestTrue(FString::Printf(TEXT("%d steps of a metre on land"), Steps), Steps > 2000);
	TestTrue(FString::Printf(TEXT("%d abrupt steps, the worst %.2f"), Abrupt, Worst), Abrupt == 0);
	TestEqual(TEXT("beaches in the middle of a desert"), Shores, 0);
	return true;
}

#endif
