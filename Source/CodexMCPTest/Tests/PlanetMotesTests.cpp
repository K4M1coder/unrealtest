#include "PlanetMotes.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetMotesTest, "CodexMCPTest.Motes.DriftAroundTheViewer", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlanetMotesTest::RunTest(const FString&)
{
	using namespace PlanetMotes;
	TestTrue(TEXT("pollen in the grass"), KindFor(EPlanetBiome::Grassland) == EKind::Pollen);
	TestTrue(TEXT("snow on snow"), KindFor(EPlanetBiome::Snow) == EKind::Snow);
	TestTrue(TEXT("nothing over the sea"), KindFor(EPlanetBiome::Underwater) == EKind::None);

	const FVector Eye(12345.0, -6789.0, 300000.0), Wind(130.0, 0.0, 0.0);
	int32 Fell = 0, Stayed = 0;
	for (int32 i = 0; i < Count; ++i)
	{
		const FVector A = Position(EKind::Snow, i, 10.0, Eye, Wind);
		const FVector Offset = A - Eye;
		if (!TestTrue(TEXT("inside the box around the eye"), FMath::Abs(Offset.X) <= HalfWidth + 0.1
			&& FMath::Abs(Offset.Y) <= HalfWidth + 0.1 && FMath::Abs(Offset.Z) <= HalfHeight + 0.1)) return false;
		const FVector Later = Position(EKind::Snow, i, 10.1, Eye, Wind);
		Fell += Later.Z < A.Z ? 1 : 0;
		// A step of the viewer leaves the motes where they are in the world.
		Stayed += Position(EKind::Snow, i, 10.0, Eye + FVector(50.0, 0.0, 0.0), Wind).Equals(A, 0.1) ? 1 : 0;
	}
	TestTrue(TEXT("snow falls"), Fell > Count * 0.9);
	TestTrue(TEXT("motes belong to the world, not to the camera"), Stayed > Count * 0.9);
	// The debris of the sea hangs: a hand's breadth in a second at the most, never the pace of rain.
	double Fastest = 0.0;
	for (int32 i = 0; i < 200; ++i)
	{
		const FVector A = Position(EKind::Marine, i, 5.0, Eye, Wind * 0.03), B = Position(EKind::Marine, i, 6.0, Eye, Wind * 0.03);
		TestTrue(TEXT("the debris of the sea stays close to the eye"), FVector::Dist(A, Eye) < 1.75 * HalfWidth * MarineReach);
		if (FVector::Dist(A, B) < HalfHeight * MarineReach) Fastest = FMath::Max(Fastest, FVector::Dist(A, B));
	}
	TestTrue(FString::Printf(TEXT("the debris of the sea drifts slowly (%.0f cm/s)"), Fastest), Fastest > 0.5 && Fastest < 30.0);
	return true;
}

#endif
