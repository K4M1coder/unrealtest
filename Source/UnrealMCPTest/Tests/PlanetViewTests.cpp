#include "Misc/AutomationTest.h"
#include "../PlanetOutfit.h"
#include "../PlanetView.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetViewPassageTest, "UnrealMCPTest.View.Passage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FPlanetViewPassageTest::RunTest(const FString&)
{
	using namespace PlanetView;
	TestEqual(TEXT("starts where it was"), Share(0.0, 0.5), 0.0);
	TestEqual(TEXT("and ends there"), Share(0.5, 0.5), 1.0);
	TestEqual(TEXT("no time: at once"), Share(0.0, 0.0), 1.0);
	TestTrue(TEXT("without a jerk at either end"), Share(0.01, 0.5) < 1.e-3 && Share(0.49, 0.5) > 1.0 - 1.e-3);

	// From behind to in front of the body: round it, never through.
	const FEye Behind{ FVector(-400.0, 0.0, 50.0), FQuat::Identity, 90.f }, Ahead{ FVector(600.0, 1.0, 100.0), FRotator(0.0, 180.0, 0.0).Quaternion(), 60.f };
	double Nearest = 1.e9, Longest = 0.0;
	FVector Last = Behind.From;
	for (int32 i = 1; i <= 25; ++i)
	{
		const FEye Now = Between(Behind, Ahead, Share(i * 0.02, 0.5));
		Nearest = FMath::Min(Nearest, Now.From.Size());
		Longest = FMath::Max(Longest, FVector::Dist(Now.From, Last));
		Last = Now.From;
	}
	TestTrue(TEXT("round the body"), Nearest > 390.0);
	TestTrue(TEXT("no frame takes a third of the way"), Longest < 0.33 * PI * 500.0);
	TestTrue(TEXT("arrived"), Last.Equals(Ahead.From, 0.1));

	// To the orbit: metres to 250 km, each frame multiplies the distance by a moderate ratio.
	const FEye Orbit{ FVector(0.0, -1.5e7, 2.0e7), FQuat::Identity, 90.f };
	double Ratio = 1.0, Before = Behind.From.Size();
	for (int32 i = 1; i <= 110; ++i)
	{
		const double Far = Between(Behind, Orbit, Share(i * 0.02, 2.2)).From.Size();
		Ratio = FMath::Max(Ratio, Far / Before);
		Before = Far;
	}
	TestTrue(FString::Printf(TEXT("equal ratios, at most x%.2f a frame"), Ratio), Ratio < 1.3);

	TestFalse(TEXT("a view that trails is no jump"), IsJump(Behind, FEye{ Behind.From * 1.2 }));
	TestTrue(TEXT("two metres in a frame is one"), IsJump(Behind, FEye{ Behind.From + FVector(0.0, 200.0, 0.0) }));
	TestFalse(TEXT("nor the orbit that turns"), IsJump(Orbit, FEye{ Orbit.From + FVector(2.e4, 0.0, 0.0) }));

	TestEqual(TEXT("the space suit is one of the outfits, the last"), PlanetOutfit::All()[PlanetOutfit::Suit()].Name, FString(TEXT("Combinaison spatiale")));
	return true;
}
#endif
