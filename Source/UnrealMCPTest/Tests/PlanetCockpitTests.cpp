#include "Misc/AutomationTest.h"
#include "PlanetCockpit.h"
#include "PlanetFleet.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetCockpitButtonsTest, "UnrealMCPTest.Craft.CockpitButtons", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetCockpitButtonsTest::RunTest(const FString&)
{
	using namespace PlanetCockpit;
	const FVector Seat = PlanetFleet::Fit(EPlanetCraftKind::Hybrid)->Seat;
	const FVector Eye = Seat + FVector(16.0, 0.0, 72.0), Shoulder = Seat + FVector(-4.0, 0.0, 50.0);
	for (int32 i = 0; i < Buttons; ++i)
	{
		const FVector To = Button(i).Place - Eye;
		TestEqual(FString::Printf(TEXT("looking at %s finds it"), Button(i).Label), Aimed(Eye, To), i);
		TestTrue(TEXT("its face looks at the pilot"), FVector::DotProduct(Face(), -To.GetSafeNormal()) > 0.6);
		// 62 cm of arm and hand; the pilot leans a little.
		const FVector From = Shoulder + FVector(0.0, HandFor(i) == 0 ? -18.0 : 18.0, 0.0);
		TestTrue(FString::Printf(TEXT("%s within reach (%.0f cm)"), Button(i).Label, FVector::Dist(From, Button(i).Place)), FVector::Dist(From, Button(i).Place) < 72.0);
		for (int32 j = 0; j < i; ++j) TestTrue(TEXT("they do not touch"), FVector::Dist(Button(i).Place, Button(j).Place) > 9.0);
	}
	TestEqual(TEXT("the horizon is no button"), Aimed(Eye, FVector::ForwardVector), INDEX_NONE);
	// The hologram leaves the way ahead free.
	const FVector Top = Centre + FVector(Disc, 0.0, 6.0) - Eye;
	TestTrue(TEXT("the hologram stays under the horizon"), FMath::RadiansToDegrees(FMath::Atan2(Top.Z, Top.X)) < -8.0);

	TestEqual(TEXT("at rest it is out"), Pushed(0.0), 0.0);
	TestTrue(TEXT("pressed in"), Pushed(0.22) > 0.99);
	TestEqual(TEXT("and out again"), Pushed(PressTime), 0.0);
	for (double T = 0.0; T < PressTime; T += 0.01) TestTrue(TEXT("nothing pushes it before the hand is there"), Pushed(T) <= Reached(T) + 0.35);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetCockpitMapTest, "UnrealMCPTest.Craft.CockpitMap", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetCockpitMapTest::RunTest(const FString&)
{
	using namespace PlanetCockpit;
	TestEqual(TEXT("1"), Nice(1.0), 1.0, 1.0e-9);
	TestEqual(TEXT("130 to 200"), Nice(130.0), 200.0, 1.0e-6);
	TestEqual(TEXT("5000 stays"), Nice(5000.0), 5000.0, 1.0e-6);
	TestEqual(TEXT("5001 to 10000"), Nice(5001.0), 10000.0, 1.0e-6);
	// The range follows without dancing.
	double R = 0.0;
	int32 Changes = 0;
	for (double T = 0.0; T < 60.0; T += 0.1)
	{
		const double Next = Range(R, 900.0 + 80.0 * FMath::Sin(T * 3.0), 120.0, 0);
		Changes += Next != R;
		R = Next;
		TestTrue(TEXT("what is under fits"), R >= 3280.0);
	}
	TestTrue(FString::Printf(TEXT("steady (%d changes)"), Changes), Changes <= 2);
	TestTrue(TEXT("the button widens it"), Range(R, 900.0, 120.0, 1) > R);
	TestTrue(TEXT("never past the flat of a small world"), Range(0.0, 1.0e6, 9000.0, 2) <= 50000.0);
	TestEqual(TEXT("mountains are drawn as they are"), Relief(5000.0, 2000.0), 1.0);
	TestEqual(TEXT("plains are raised"), Relief(5000.0, 60.0), 5.0);

	double Last = 0.0;
	for (double D = 1.0e5; D < 1.0e12; D *= 3.0)
	{
		const double Share = LogDisc(D, 1.0e6, 1.0e11);
		TestTrue(TEXT("farther is never nearer the middle, nor off the disc"), Share >= Last && Share <= 1.0);
		Last = Share;
	}
	TestTrue(TEXT("straight"), Ahead(FVector(100.0, 0.0, 5.0), 0.0, 10.0).Equals(FVector(1000.0, 0.0, 50.0), 0.01));
	// A quarter turn to the right at 100 m/s.
	const double Turn = UE_DOUBLE_PI / 20.0, Radius = 100.0 / Turn;
	TestTrue(TEXT("a quarter turn to the right"), Ahead(FVector(100.0, 0.0, 0.0), Turn, 10.0).Equals(FVector(Radius, Radius, 0.0), 0.01));
	TestEqual(TEXT("metres"), Distance(350.2), FString(TEXT("350 m")));
	TestEqual(TEXT("kilometres"), Distance(1500.0), FString(TEXT("1,5 km")));
	TestEqual(TEXT("thousands"), Distance(3.844e8), FString(TEXT("384 400 km")));
	TestEqual(TEXT("millions"), Distance(1.496e11), FString(TEXT("150 M km")));
	return true;
}

#endif
