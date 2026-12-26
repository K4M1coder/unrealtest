// The shape in real metres (docs/specs/planete-100km.md, step 2): the same kinds of ground, of the same size in
// metres, whatever the radius and the height of the mountains. Water, snow, cliffs, rivers and slopes keep their share.
#include "Misc/AutomationTest.h"
#include "PlanetShape.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr auto ScaleFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	struct FConfig { const TCHAR* Name; double Radius, Mountains, Depth; };
	// The home planet, compared with a small world (Mars at 1 %) and a super-Earth (R107): sizes the game really has.
	const FConfig SizeHome = { TEXT("100 km"), 10000000.0, 150000.0, 45000.0 };
	const FConfig SizeSmall = { TEXT("34 km"), 3390000.0, 50850.0, 15255.0 };
	const FConfig SizeLarge = { TEXT("300 km"), 30000000.0, 450000.0, 135000.0 };

	struct FShares
	{
		double Sea = 0, Snow = 0, Cliffs = 0, Rivers = 0, Slope = 0, Land = 0;
		double Highest = -1e30, Lowest = 1e30;
	};

	/** Shares of the whole surface (sea, snow, rivers) or of the land (cliffs, mean slope), over three seeds. */
	FShares Measure(const FConfig& Config, int32 PerSeed)
	{
		FShares S;
		double Sea = 0, Snow = 0, Cliffs = 0, Rivers = 0, Slope = 0, Land = 0, Total = 0;
		for (const int32 Seed : { 1337, 7, 42 })
		{
			FPlanetShape Shape;
			Shape.bHydrology = false;
			Shape.Init(Seed, Config.Radius, Config.Mountains, Config.Depth);
			FRandomStream Rng(Seed * 3 + 1);
			for (int32 i = 0; i < PerSeed; ++i)
			{
				const FVector Dir = Rng.GetUnitVector();
				const double H = Shape.Height(Dir);
				S.Highest = FMath::Max(S.Highest, H);
				S.Lowest = FMath::Min(S.Lowest, H);
				++Total;
				if (H < 0.0) { ++Sea; continue; }
				const double Cos = FVector::DotProduct(Shape.Normal(Dir, 200.0), Dir);
				const FLinearColor W = Shape.Weights(Dir, H, Cos);
				++Land;
				Snow += W.A > 0.5f;
				Cliffs += Cos < 0.7;
				Rivers += Shape.River(Dir) > 0.5;
				Slope += 1.0 - Cos;
			}
		}
		S.Sea = Sea / Total;
		S.Snow = Snow / Total;
		S.Land = Land / Total;
		S.Cliffs = Cliffs / FMath::Max(1.0, Land);
		S.Rivers = Rivers / Total;
		S.Slope = Slope / FMath::Max(1.0, Land);
		return S;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetScaleSharesTest, "UnrealMCPTest.Planet.Scale.Shares", ScaleFlags)
bool FPlanetScaleSharesTest::RunTest(const FString&)
{
	const FShares Base = Measure(SizeHome, 4000);
	AddInfo(FString::Printf(TEXT("100 km: sea %.3f snow %.3f cliffs %.3f rivers %.4f slope %.4f"), Base.Sea, Base.Snow, Base.Cliffs, Base.Rivers, Base.Slope));
	for (const FConfig* Config : { &SizeSmall, &SizeLarge })
	{
		const FShares S = Measure(*Config, 4000);
		AddInfo(FString::Printf(TEXT("%s: sea %.3f snow %.3f cliffs %.3f rivers %.4f slope %.4f, from %.0f m to %.0f m"), Config->Name,
			S.Sea, S.Snow, S.Cliffs, S.Rivers, S.Slope, S.Lowest / 100.0, S.Highest / 100.0));
		TestTrue(*FString::Printf(TEXT("%s: the sea keeps its share"), Config->Name), FMath::Abs(S.Sea - Base.Sea) < 0.15);
		TestTrue(*FString::Printf(TEXT("%s: some land stands"), Config->Name), S.Land > 0.2);
		TestTrue(*FString::Printf(TEXT("%s: snow keeps its share"), Config->Name), FMath::Abs(S.Snow - Base.Snow) < 0.06);
		TestTrue(*FString::Printf(TEXT("%s: cliffs keep their share"), Config->Name), S.Cliffs > Base.Cliffs * 0.5 && S.Cliffs < Base.Cliffs * 2.0);
		TestTrue(*FString::Printf(TEXT("%s: rivers keep their share"), Config->Name), S.Rivers > Base.Rivers * 0.5 && S.Rivers < Base.Rivers * 2.0);
		TestTrue(*FString::Printf(TEXT("%s: slopes are not stretched"), Config->Name), S.Slope > Base.Slope * 0.6 && S.Slope < Base.Slope * 1.6);
		TestTrue(*FString::Printf(TEXT("%s: within the limits"), Config->Name), S.Highest <= Config->Mountains && S.Lowest >= -Config->Depth);
		TestTrue(*FString::Printf(TEXT("%s: the heights are reached"), Config->Name), S.Highest > 0.4 * Config->Mountains);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetScaleVolcanoTest, "UnrealMCPTest.Planet.Scale.Volcanoes", ScaleFlags)
bool FPlanetScaleVolcanoTest::RunTest(const FString&)
{
	FPlanetShape Today;
	Today.bHydrology = false;
	Today.Init(1337, SizeSmall.Radius, SizeSmall.Mountains, SizeSmall.Depth);
	TestTrue(TEXT("many, below the most a height can test"), Today.VolcanoCount >= FPlanetShape::MostVolcanoes / 2 && Today.VolcanoCount <= FPlanetShape::MostVolcanoes);

	FPlanetShape Wider;
	Wider.bHydrology = false;
	Wider.Init(1337, SizeHome.Radius, SizeHome.Mountains, SizeHome.Depth);
	TestTrue(TEXT("their number follows the surface"), Wider.VolcanoCount >= Today.VolcanoCount);
	int32 Small = 0, Large = 0, Asleep = 0;
	for (const float Share : Wider.VolcanoShare)
	{
		Small += FMath::Abs(Share) < 0.5f;
		Large += FMath::Abs(Share) > 1.f;
		Asleep += Share < 0.f;
	}
	TestTrue(FString::Printf(TEXT("few large (%d), many small (%d), most asleep (%d)"), Large, Small, Asleep),
		Large > 0 && Small > 2 * Large && Asleep > Wider.VolcanoCount / 2);
	TestEqual(TEXT("the array holds them all"), Wider.Volcanoes.Num(), Wider.VolcanoCount);
	TestTrue(TEXT("a volcano is as big as a mountain: radius follows the height"),
		FMath::IsNearlyEqual(Wider.VolcanoSize(), SizeHome.Mountains / SizeSmall.Mountains * Today.VolcanoSize(), 0.01 * Today.VolcanoSize()));
	for (int32 i = 0; i < Wider.VolcanoCount; ++i)
	{
		if (!TestTrue(TEXT("on land"), Wider.Continent(Wider.Volcanoes[i]) >= 0.08)) return false;
		const FVector Foot = Wider.Volcanoes[i];
		if (!TestTrue(TEXT("the cone stands"), Wider.VolcanoDistance(Foot) < 0.01)) return false;
	}
	return true;
}

#endif
