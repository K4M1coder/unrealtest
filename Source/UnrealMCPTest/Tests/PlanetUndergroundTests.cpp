// The medium under the ground (T256): damp by depth, land and weather; drops; no wind in the depths.
#include "Misc/AutomationTest.h"
#include "PlanetAmbience.h"
#include "PlanetUnderground.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetUndergroundDampTest, "UnrealMCPTest.Underground.Damp", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetUndergroundDampTest::RunTest(const FString&)
{
	using namespace PlanetUnderground;
	TestTrue(TEXT("a marsh above: streaming"), Damp(0.9, 1500.0, 0.0) > 0.6);
	TestTrue(TEXT("a desert above: dry"), Damp(0.03, 1500.0, 0.0) < 0.15);
	const double Thin = Damp(0.3, 200.0, 1.0) - Damp(0.3, 200.0, 0.0), Thick = Damp(0.3, 4000.0, 1.0) - Damp(0.3, 4000.0, 0.0);
	TestTrue(TEXT("the weather is felt under a thin roof"), Thin > 0.3);
	TestTrue(TEXT("hardly in the depths"), Thick < 0.03);
	// A shower: nothing at once, most of it after some minutes, and it drains more slowly than it came.
	const double Early = StepSoak(0.0, 1.0, 12.0, 10.0), Late = StepSoak(0.0, 1.0, 12.0, 600.0);
	TestTrue(TEXT("with a delay"), Early < 0.06 && Late > 0.9);
	TestTrue(TEXT("drains slowly"), StepSoak(Late, 0.0, 12.0, 600.0) > 0.4 && StepSoak(Late, 0.0, 12.0, 6000.0) < 0.01);
	TestEqual(TEXT("frost lets nothing in"), StepSoak(0.0, 1.0, -5.0, 600.0), 0.0);
	double Steps = 0.0;
	for (int32 i = 0; i < 600; ++i) Steps = StepSoak(Steps, 1.0, 12.0, 1.0);
	TestTrue(TEXT("whatever the frame rate"), FMath::IsNearlyEqual(Steps, Late, 1.0e-6));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetUndergroundDropTest, "UnrealMCPTest.Underground.Drops", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetUndergroundDropTest::RunTest(const FString&)
{
	using namespace PlanetUnderground;
	auto InTheAir = [](double Wet)
	{
		int32 N = 0;
		for (int32 i = 0; i < 60; ++i) for (double T = 0.0; T < 60.0; T += 0.05)
		{
			const double Fallen = Drop(i, T, Wet, 300.0);
			if (Fallen >= 0.0 && Fallen < 300.0) ++N;
		}
		return N / 1200.0;
	};
	TestEqual(TEXT("a dry cave does not drip"), InTheAir(0.1), 0.0);
	TestTrue(TEXT("a damp one drips"), InTheAir(0.4) > 0.5);
	TestTrue(TEXT("a wet one more, and it is no rain"), InTheAir(0.9) > InTheAir(0.4) && InTheAir(0.9) < 10.0);
	TestTrue(TEXT("no weight, no drop"), Drop(3, 1.0, 1.0, 300.0, 0.0) < 0.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetUndergroundSoundTest, "UnrealMCPTest.Underground.Sound", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetUndergroundSoundTest::RunTest(const FString&)
{
	using namespace PlanetAmbience;
	FSurroundings In;
	In.WindSpeed = 300.f;
	In.Biome = EPlanetBiome::TropicalForest;
	In.Altitude = In.GroundHeight = 0.f;
	const FLevels Open = Levels(In);
	TestEqual(TEXT("no drip outside"), Open.Drips, 0.f);
	In.Outside = 0.f;
	In.Damp = 0.6f;
	const FLevels Deep = Levels(In);
	TestTrue(TEXT("neither wind, nor surf, nor birds in the depths"), Deep.Wind + Deep.Surf + Deep.Birds + Deep.Insects < 0.01f);
	TestTrue(TEXT("the drops are heard"), Deep.Drips > 0.f);
	In.Damp = 0.1f;
	TestEqual(TEXT("not in a dry cave"), Levels(In).Drips, 0.f);
	FDsp Dsp;
	Dsp.Target.Drips = 0.6f;
	TArray<float> Block;
	Block.SetNumZeroed(48000 * 12);
	Dsp.Generate(Block.GetData(), Block.Num());
	float Peak = 0.f;
	int32 Loud = 0;
	for (float V : Block) { Peak = FMath::Max(Peak, FMath::Abs(V)); Loud += FMath::Abs(V) > 0.01f; }
	TestTrue(FString::Printf(TEXT("isolated drops: peak %.2f, heard %.1f %% of the time"), Peak, 100.0 * Loud / Block.Num()), Peak > 0.03f && Peak < 0.6f && Loud < Block.Num() / 3);
	return true;
}

#endif
