#include "PlanetAmbience.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetAmbienceTest, "UnrealMCPTest.Ambience.Mix", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlanetAmbienceTest::RunTest(const FString&)
{
	using namespace PlanetAmbience;
	using PlanetHair::EMedium;

	FSurroundings Meadow;
	Meadow.WindSpeed = 130.f;
	Meadow.GroundHeight = 2000.f;
	const FLevels Calm = Levels(Meadow);
	TestTrue(TEXT("wind inland"), Calm.Wind > 0.f);
	TestEqual(TEXT("no surf inland"), Calm.Surf, 0.f);

	FSurroundings Shore = Meadow;
	Shore.GroundHeight = 0.f;
	TestTrue(TEXT("surf on the shore"), Levels(Shore).Surf > 0.f);

	FSurroundings Sprint = Meadow;
	Sprint.ListenerSpeed = 2000.f;
	TestTrue(TEXT("speed rushes in the ears"), Levels(Sprint).Wind > Calm.Wind);

	FSurroundings Under = Shore;
	Under.Medium = EMedium::Water;
	TestTrue(TEXT("underwater rumbles"), Levels(Under).Deep > 0.f && Levels(Under).Wind == 0.f);

	FSurroundings Orbit = Meadow;
	Orbit.Altitude = 90000.f;
	TestEqual(TEXT("silence in orbit"), Levels(Orbit).Wind, 0.f);
	Orbit.Medium = EMedium::Vacuum;
	TestEqual(TEXT("silence in vacuum"), Levels(Orbit).Deep, 0.f);

	FSurroundings Wood = Meadow;
	Wood.Biome = EPlanetBiome::Forest;
	Wood.GroundHeight = Wood.Altitude = 2000.f;
	TestTrue(TEXT("birds in the forest"), Levels(Wood).Birds > 0.f && Levels(Wood).Insects == 0.f);
	Wood.Biome = EPlanetBiome::Snow;
	TestEqual(TEXT("no life on snow"), Levels(Wood).Birds + Levels(Wood).Insects, 0.f);
	Wood.Biome = EPlanetBiome::Grassland;
	TestTrue(TEXT("insects in the grass"), Levels(Wood).Insects > 0.f);
	Wood.WindSpeed = 600.f;
	TestEqual(TEXT("birds hush in a gale"), Levels(Wood).Birds, 0.f);

	// Signal: silent with no levels, audible and bounded otherwise.
	auto Rms = [](FDsp& Dsp, float& Peak)
	{
		TArray<float> Block;
		Block.SetNumZeroed(48000);
		Dsp.Generate(Block.GetData(), Block.Num());  // lets the levels settle
		Dsp.Generate(Block.GetData(), Block.Num());
		double Sum = 0.0;
		Peak = 0.f;
		for (float S : Block)
		{
			Sum += double(S) * S;
			Peak = FMath::Max(Peak, FMath::Abs(S));
		}
		return float(FMath::Sqrt(Sum / Block.Num()));
	};

	float Peak = 0.f;
	FDsp Silent;
	TestEqual(TEXT("silent"), Rms(Silent, Peak), 0.f);
	FDsp Windy;
	Windy.Target = Calm;
	const float Quiet = Rms(Windy, Peak);
	TestTrue(TEXT("audible"), Quiet > 0.005f);
	FDsp Storm;
	Storm.Target = Levels(Sprint);
	TestTrue(TEXT("louder when rushing"), Rms(Storm, Peak) > Quiet);
	TestTrue(TEXT("never clips"), Peak < 1.f);
	for (float FLevels::* Voice : { &FLevels::Birds, &FLevels::Insects })
	{
		FDsp Alone;
		Alone.Target.*Voice = 0.5f;
		TestTrue(TEXT("a living voice is heard by itself"), Rms(Alone, Peak) > 0.001f && Peak < 1.f);
	}
	return true;
}

#endif
