#include "Misc/AutomationTest.h"
#include "PlanetDash.h"
#include "PlanetFleet.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetDashPlacesTest, "UnrealMCPTest.Craft.DashPlaces", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetDashPlacesTest::RunTest(const FString&)
{
	using namespace PlanetDash;
	for (const EPlanetCraftKind Kind : { EPlanetCraftKind::Bicycle, EPlanetCraftKind::Motorbike, EPlanetCraftKind::Car, EPlanetCraftKind::Boat, EPlanetCraftKind::Plane, EPlanetCraftKind::Helicopter, EPlanetCraftKind::Submarine })
	{
		const FCabin* Cabin = Find(Kind);
		const PlanetFleet::FMachine* Machine = PlanetFleet::Fit(Kind);
		if (!TestNotNull(TEXT("every machine but the ship has instruments"), Cabin) || !TestNotNull(TEXT("and a seat"), Machine)) return false;
		const FVector From = Machine->Seat + Eye;
		// Half the height of a 16:9 picture.
		const double Half = FMath::RadiansToDegrees(FMath::Atan(FMath::Tan(FMath::DegreesToRadians(Cabin->View * 0.5)) * 9.0 / 16.0));
		const FPanel& Main = Cabin->Panels[0];
		const FVector To = Main.Place - From;
		const double Down = FMath::RadiansToDegrees(FMath::Atan2(To.Z, To.X));
		TestTrue(FString::Printf(TEXT("machine %d: its panel is in the picture at rest (%.0f from %.0f)"), int32(Kind), Down, Cabin->Look), FMath::Abs(Down - Cabin->Look) < Half);
		TestTrue(FString::Printf(TEXT("machine %d: under the horizon"), int32(Kind)), FMath::RadiansToDegrees(FMath::Atan2((Main.Place + Main.Up() * Main.Size.Y * 0.5 - From).Z, To.X)) < -8.0);
		TestTrue(TEXT("its face looks at the driver"), FVector::DotProduct(Main.Out(), -To.GetSafeNormal()) > 0.6);
		for (const FPanel& Panel : Cabin->Panels)
		{
			TestTrue(TEXT("it hangs on a part that is there"), Panel.On < Machine->Turning.Num());
			for (const FDial& Dial : Panel.Dials)
			{
				const double Wide = Dial.Face == EFace::Digits ? 0.0 : Dial.Radius;
				const double High = Dial.Face == EFace::Bar ? 1.0 : Dial.Radius;
				TestTrue(TEXT("every dial is on its panel"), FMath::Abs(Dial.At.X) + Wide <= Panel.Size.X * 0.5 && FMath::Abs(Dial.At.Y) + High <= Panel.Size.Y * 0.5);
				if (Dial.Face != EFace::Needle) continue;
				for (int32 i = 1; i < Dial.Marks.Num(); ++i) TestTrue(TEXT("marks go up"), Dial.Marks[i] > Dial.Marks[i - 1]);
			}
		}
	}
	TestNull(TEXT("the ship keeps its own cockpit"), Find(EPlanetCraftKind::Hybrid));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetDashNeedlesTest, "UnrealMCPTest.Craft.DashNeedles", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetDashNeedlesTest::RunTest(const FString&)
{
	using namespace PlanetDash;
	FDial Dial;
	Dial.Marks = { 0.0, 100.0, 200.0, 1000.0 };
	Dial.First = -120.0, Dial.Last = 120.0;
	TestEqual(TEXT("nothing"), Angle(Dial, 0.0), -120.0, 1e-6);
	TestEqual(TEXT("on a mark"), Angle(Dial, 200.0), 40.0, 1e-6);
	TestEqual(TEXT("between marks that are not even"), Angle(Dial, 600.0), 80.0, 1e-6);
	TestEqual(TEXT("it stops at the end"), Angle(Dial, 5000.0), 120.0, 1e-6);
	TestEqual(TEXT("and at the start"), Angle(Dial, -50.0), -120.0, 1e-6);
	TestTrue(TEXT("2 250 m: a quarter turn, and the short hand past 2"), Hands(2250.0).Equals(FVector2D(90.0, 81.0), 1e-6));

	FReading Now;
	Now.Speed = 18.52;
	TestEqual(TEXT("ten knots"), Value(Now, ERead::Knots), 10.0, 1e-6);

	// The engine climbs in each gear, drops when it changes, and stays inside its scale.
	int32 Changes = 0;
	double Before = 0.0;
	for (double Speed = 0.0; Speed <= 4600.0; Speed += 10.0)
	{
		const double Turns = Revs(EPlanetCraftKind::Motorbike, Speed, 4600.0, 1.0);
		TestTrue(TEXT("between idling and the red"), Turns >= 1.3 && Turns <= 10.6);
		Changes += Turns < Before - 0.5;
		Before = Turns;
	}
	TestEqual(TEXT("six gears, five changes"), Changes, 5);
	TestTrue(TEXT("it idles when stopped"), Revs(EPlanetCraftKind::Car, 0.0, 3900.0, 0.0) < 1.0);
	return true;
}

#endif
