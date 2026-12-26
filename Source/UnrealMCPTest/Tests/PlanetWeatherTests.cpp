#include "Misc/AutomationTest.h"
#include "PlanetWeather.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetWeatherTest, "UnrealMCPTest.Weather.FollowsTheClimate",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetWeatherTest::RunTest(const FString&)
{
	const FPlanetClimate Desert{ 30.0, 0.1 }, Jungle{ 27.0, 0.85 }, Tundra{ -12.0, 0.7 }, Marsh{ 15.0, 0.8 };
	double DesertRain = 0.0, JungleRain = 0.0, TundraRain = 0.0, TundraSnow = 0.0, MarshFog = 0.0, DesertFog = 0.0;
	float Clearest = 1.f, Greyest = 0.f;
	FRandomStream Rng(5);
	for (int32 i = 0; i < 3000; ++i)
	{
		const FVector Dir = Rng.GetUnitVector();
		const double Time = Rng.FRandRange(0.f, 20000.f);
		const PlanetWeather::FState D = PlanetWeather::At(1, Time, Dir, Desert, EPlanetBiome::Desert);
		const PlanetWeather::FState J = PlanetWeather::At(1, Time, Dir, Jungle, EPlanetBiome::TropicalForest);
		const PlanetWeather::FState T = PlanetWeather::At(1, Time, Dir, Tundra, EPlanetBiome::Snow);
		const PlanetWeather::FState M = PlanetWeather::At(1, Time, Dir, Marsh, EPlanetBiome::Marsh);
		for (const float Value : { J.Cloud, J.Rain, J.Snow, J.Fog, M.Fog })
		{
			if (!TestTrue(TEXT("within 0..1"), Value >= 0.f && Value <= 1.f)) return false;
		}
		DesertRain += D.Rain;
		JungleRain += J.Rain;
		TundraRain += T.Rain;
		TundraSnow += T.Snow;
		MarshFog += M.Fog;
		DesertFog += D.Fog;
		Clearest = FMath::Min(Clearest, J.Cloud);
		Greyest = FMath::Max(Greyest, J.Cloud);
	}
	TestEqual(TEXT("it never rains on the desert"), DesertRain, 0.0);
	TestTrue(TEXT("the jungle is rained on"), JungleRain > 100.0);
	TestEqual(TEXT("freezing air brings no rain"), TundraRain, 0.0);
	TestTrue(TEXT("but snow"), TundraSnow > 50.0);
	TestTrue(TEXT("the marsh is the foggy place"), MarshFog > DesertFog * 5.0 + 100.0);
	TestTrue(TEXT("skies both clear and overcast"), Clearest < 0.3f && Greyest > 0.9f);

	const PlanetWeather::FState A = PlanetWeather::At(7, 100.0, FVector::UpVector, Jungle, EPlanetBiome::TropicalForest);
	const PlanetWeather::FState B = PlanetWeather::At(7, 100.0, FVector::UpVector, Jungle, EPlanetBiome::TropicalForest);
	TestEqual(TEXT("same moment, same weather"), A.Cloud, B.Cloud);
	return true;
}

#endif
