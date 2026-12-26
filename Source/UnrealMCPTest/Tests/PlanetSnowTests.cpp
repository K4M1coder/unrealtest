#include "Misc/AutomationTest.h"
#include "PlanetWetness.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace PlanetSnow;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSnowStagesTest, "UnrealMCPTest.Snow.Stages",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetSnowStagesTest::RunTest(const FString&)
{
	TestTrue(TEXT("bare"), StageOf(0.f) == EStage::Clear);
	TestTrue(TEXT("dusting"), StageOf(0.1f) == EStage::Dusting);
	TestTrue(TEXT("patches"), StageOf(0.4f) == EStage::Patches);
	TestTrue(TEXT("blanket"), StageOf(0.7f) == EStage::Blanket);
	TestTrue(TEXT("deep"), StageOf(0.95f) == EStage::Deep);

	// Thickness grows with the cover: nothing measurable when dusted, a hand or more when deep.
	TestTrue(TEXT("dusting is under a centimetre"), DepthCm(0.15f, 1.f) < 1.f);
	TestTrue(TEXT("patches are a few centimetres"), DepthCm(0.4f, 1.f) > 1.f && DepthCm(0.4f, 1.f) < 6.f);
	TestTrue(TEXT("blanket is several"), DepthCm(0.7f, 1.f) > 6.f && DepthCm(0.7f, 1.f) < 15.f);
	TestTrue(TEXT("deep is over 20 cm"), DepthCm(1.f, 1.f) > 20.f);
	TestTrue(TEXT("a wall carries none of the depth"), DepthCm(1.f, 0.f) < 0.5f * DepthCm(1.f, 1.f));

	// Share of a surface that is white follows the cover: sampled over the noise.
	auto Share = [](float Cover, float Up)
	{
		int32 White = 0;
		constexpr int32 N = 1000;
		for (int32 I = 0; I < N; ++I) White += Mask(Reach(Cover, Up, 0.f), (I + 0.5f) / N) > 0.5f ? 1 : 0;
		return float(White) / N;
	};
	const float Dust = Share(0.15f, 1.f), Patch = Share(0.4f, 1.f), Blanket = Share(0.7f, 1.f), Deep = Share(1.f, 1.f);
	TestTrue(TEXT("a dusting speckles a minority"), Dust > 0.05f && Dust < 0.25f);
	TestTrue(TEXT("patches cover a third to two thirds"), Patch > 0.3f && Patch < 0.65f);
	TestTrue(TEXT("a blanket leaves a few bare spots"), Blanket > 0.65f && Blanket < 0.97f);
	TestTrue(TEXT("deep snow hides everything"), Deep > 0.99f);
	TestTrue(TEXT("stages in order"), Dust < Patch && Patch < Blanket && Blanket < Deep);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSnowOrientationTest, "UnrealMCPTest.Snow.OrientationAndShelter",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetSnowOrientationTest::RunTest(const FString&)
{
	// Flat tops first, slopes next, walls last; a wall only takes it once the cover is deep.
	TestTrue(TEXT("top beats slope"), Reach(0.5f, 1.f, 0.f) > Reach(0.5f, 0.6f, 0.f));
	TestTrue(TEXT("slope beats wall"), Reach(0.5f, 0.6f, 0.f) > Reach(0.5f, 0.f, 0.f));
	TestTrue(TEXT("no snow on a wall while it is light"), Reach(0.4f, 0.f, 0.f) < 0.01f);
	TestTrue(TEXT("plastered on a wall when deep"), Reach(1.f, 0.f, 0.f) > 0.2f);
	TestTrue(TEXT("an underside keeps none"), Reach(1.f, -1.f, 0.f) < 0.01f);
	TestTrue(TEXT("a steep slope sheds"), Reach(0.5f, 0.3f, 0.f) < 0.5f * Reach(0.5f, 1.f, 0.f));

	// Shelter: under a roof or a canopy it takes less, fully roofed none.
	TestTrue(TEXT("canopy halves"), Reach(0.8f, 1.f, 0.5f) < 0.65f * Reach(0.8f, 1.f, 0.f));
	TestTrue(TEXT("roof keeps it out"), Reach(1.f, 1.f, 1.f) < 0.05f);

	// Time: falling snow lays stages one after another, and sheltered snow does not settle.
	PlanetWetness::FExposure Falling;
	Falling.TemperatureC = -5.0;
	Falling.Snow = 1.f;
	PlanetWetness::FSurface Open, Roofed;
	int32 Order = 0;
	EStage Last = EStage::Clear;
	PlanetWetness::FExposure Under = Falling;
	Under.Shelter = 1.f;
	for (int32 Second = 0; Second < 180; ++Second)
	{
		Open = PlanetWetness::Step(Open, PlanetWetness::EMatter::Ground, Falling, 1.0);
		Roofed = PlanetWetness::Step(Roofed, PlanetWetness::EMatter::Ground, Under, 1.0);
		const EStage Now = StageOf(Open.Snow);
		if (Now != Last) { TestTrue(TEXT("one stage at a time"), int32(Now) == int32(Last) + 1); Last = Now; ++Order; }
	}
	TestEqual(TEXT("every stage came by"), Order, 4);
	TestTrue(TEXT("light snow is slower"), [&]
	{
		PlanetWetness::FExposure Light = Falling;
		Light.Snow = 0.25f;
		PlanetWetness::FSurface S;
		for (int32 I = 0; I < 60; ++I) S = PlanetWetness::Step(S, PlanetWetness::EMatter::Ground, Light, 1.0);
		PlanetWetness::FSurface H;
		for (int32 I = 0; I < 60; ++I) H = PlanetWetness::Step(H, PlanetWetness::EMatter::Ground, Falling, 1.0);
		return S.Snow < 0.5f * H.Snow;
	}());
	TestTrue(TEXT("roofed ground stays bare"), Roofed.Snow < 0.01f);
	return true;
}

#endif
