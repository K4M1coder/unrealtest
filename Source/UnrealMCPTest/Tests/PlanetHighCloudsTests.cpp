#include "Misc/AutomationTest.h"
#include "PlanetHighClouds.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetCloudStoreysTest, "UnrealMCPTest.Sky.CloudStoreys",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetCloudStoreysTest::RunTest(const FString&)
{
	using namespace PlanetClouds;
	// From the smallest world with air to one like the Earth.
	for (const double Space : { 0.6, 1.0, 1.9, 5.0, 9.5 })
	{
		const FStoreys S = StoreysUnder(Space, 0.6, 1.75);
		TestTrue(FString::Printf(TEXT("space at %.1f km: three storeys one over the other, all under it"), Space),
			S.LowBase > 0.0 && S.LowBase < S.LowTop && S.LowTop < S.Middle && S.Middle < S.High && S.High < Space);
		const FLayer L = LayerFor(S);
		TestTrue(TEXT("and in the layer of the engine none touches another"),
			L.Low > 0.1 && L.Low < L.Middle.X && L.Middle.X + L.Middle.Y < L.High.X && L.High.X + L.High.Y < 1.0 && L.Middle.Y > 0.05 && L.High.Y > 0.03);
		TestTrue(TEXT("whose top is still under space"), S.LowBase + L.Height < 1.02 * Space);
	}
	const FStoreys Home = StoreysUnder(1.9, 0.6, 1.75);
	TestTrue(TEXT("a gap to fly in between two storeys"), Home.Middle - Home.LowTop > 0.1 && Home.High - Home.Middle > 0.2);

	PlanetWeather::FState Clear, Grey, Wet;
	Grey.Cloud = 0.7f;
	Wet.Cloud = 1.f;
	Wet.Rain = 1.f;
	const FSheets A = SheetsFor(Clear), B = SheetsFor(Grey), C = SheetsFor(Wet);
	TestTrue(TEXT("a clear sky keeps some cirrus and little else"), A.High > 0.2f && A.High < 0.55f && A.Middle < 0.4f);
	TestTrue(TEXT("the sheets close as the weather worsens"), A.Middle < B.Middle && B.Middle < C.Middle && A.High < B.High && C.Middle > 0.85f);
	float Last = 0.f;
	for (int32 i = 0; i <= 100; ++i)
	{
		PlanetWeather::FState W;
		W.Cloud = i / 100.f;
		const float Next = SheetsFor(W).Middle;
		if (i && !TestTrue(TEXT("without a jump"), Next >= Last && Next - Last < 0.03f)) return false;
		Last = Next;
	}
	// No cloud is a sheet: wherever the eye is, the maps of the volume hold every cloud it can see, even once it has drifted from their middle.
	for (const double EyeKm : { 0.0, 1.5, 10.0, 40.0, 400.0, 20000.0 })
	{
		TestTrue(FString::Printf(TEXT("%.1f km up: the whole face is drawn"), EyeKm), SeenAngle(EyeKm, 100.0, Home) + MapDrift + 0.05 < GlobeAngle);
	}
	TestTrue(TEXT("fine where they are near, thrifty on the ground"), SamplesAt(0.0, Home) == 32 && SamplesAt(Home.LowBase, Home) == 96 && SamplesAt(400.0, Home) == 96);
	TestTrue(TEXT("the higher, the more of it"), SeenAngle(40.0, 100.0, Home) > 2.0 * SeenAngle(0.0, 100.0, Home));
	TestEqual(TEXT("the weather of the place, seen from the ground"), LocalShare(0.0, Home), 1.0);
	TestEqual(TEXT("and from the top of the clouds"), LocalShare(Home.High, Home), 1.0);
	TestEqual(TEXT("not from space"), LocalShare(20.0, Home), 0.0);
	TestEqual(TEXT("scattered clouds lay their whole shadow"), ShadowShare(0.2f, 0.0), 1.f);
	TestTrue(TEXT("a closed sky has dimmed the sun already"), ShadowShare(1.f, 0.0) < 0.4f && ShadowShare(1.f, 0.0) > 0.f);
	TestEqual(TEXT("no shadow to draw from orbit"), ShadowShare(0.2f, 30.0), 0.f);
	return true;
}

#endif
