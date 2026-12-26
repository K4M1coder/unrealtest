// D12: each scale is computed fast, alone, and the same from one run to the next. The figures go to
// Saved/scales.json; Scripts/agent/scales.sh runs this twice and compares the prints of the two runs.
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PlanetDetail.h"
#include "PlanetScales.h"
#include "PlanetShape.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetScalesTest, "UnrealMCPTest.Scales", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetScalesTest::RunTest(const FString&)
{
	using PlanetScales::EScale;
	constexpr int32 Side = 129;
	const double Radius = 10000000.0;
	double Mountains = 0.0, Depth = 0.0;
	PlanetDetail::ReliefFromRadius(Radius, Mountains, Depth);
	FString Json = TEXT("{\n");
	for (const int32 Seed : { 1337, 42 })
	{
		FPlanetShape Shape, Again;
		Shape.Init(Seed, Radius, Mountains, Depth);
		Again.Init(Seed, Radius, Mountains, Depth);
		const FVector Centre = Shape.FindSpawnDirection();
		TArray<PlanetScales::FMap> Maps;
		for (int32 i = 0; i < int32(EScale::Count); ++i)
		{
			const double Start = FPlatformTime::Seconds();
			Maps.Add(PlanetScales::Make(EScale(i), Shape, Centre, Side));
			const double Ms = (FPlatformTime::Seconds() - Start) * 1000.0;
			TestTrue(FString::Printf(TEXT("%s in %.1f ms"), PlanetScales::Name(EScale(i)), Ms), Ms < 100.0);
			Json += FString::Printf(TEXT("  \"%d %d\": { \"hash\": \"%08x\", \"ms\": %.2f },\n"), Seed, i, Maps[i].Hash(), Ms);
			AddInfo(FString::Printf(TEXT("seed %d, %s: %.2f ms for %d points, %08x"), Seed, PlanetScales::Name(EScale(i)), Ms, Side * Side, Maps[i].Hash()));
		}
		// Alone and in the other order, from another shape of the same seed: not a bit of difference.
		for (int32 i = int32(EScale::Count) - 1; i >= 0; --i)
		{
			TestEqual(FString::Printf(TEXT("%s: the same again"), PlanetScales::Name(EScale(i))), PlanetScales::Make(EScale(i), Again, Centre, Side).Hash(), Maps[i].Hash());
		}
		// Coming closer changes nothing at the place looked at, nor adds more than the detail there is at that size.
		for (int32 i = int32(EScale::Continent); i < int32(EScale::Count); ++i)
		{
			const double Middle = Maps[i].Values[Side * Side / 2];
			TestTrue(FString::Printf(TEXT("%s: the same height in the middle"), PlanetScales::Name(EScale(i))), FMath::IsNearlyEqual(Middle, Shape.Height(Centre), 0.01));
			double Low = Middle, High = Middle;
			for (const double H : Maps[i].Values) { Low = FMath::Min(Low, H); High = FMath::Max(High, H); }
			TestTrue(FString::Printf(TEXT("%s: something to see (%.1f m)"), PlanetScales::Name(EScale(i)), (High - Low) / 100.0), High - Low > 1.0);
			TestTrue(FString::Printf(TEXT("%s: no more relief than width"), PlanetScales::Name(EScale(i))), High - Low < PlanetScales::Width(EScale(i)) * 1.5);
		}
		TSet<uint32> Different;
		for (const PlanetScales::FMap& Map : Maps) Different.Add(Map.Hash());
		TestEqual(TEXT("eight different maps"), Different.Num(), int32(EScale::Count));
	}
	Json += TEXT("  \"side\": 129\n}\n");
	FFileHelper::SaveStringToFile(Json, *(FPaths::ProjectSavedDir() / TEXT("scales.json")));
	return true;
}

#endif
