#include "Misc/AutomationTest.h"
#include "PlanetFleet.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PlanetFleetTest
{
	constexpr double G = 980.0, Dt = 1.0 / 60.0;

	PlanetFleet::FRoad Run(const PlanetFleet::FMachine& M, PlanetFleet::FRoad R, double Throttle, double Steer, bool bSprint, double Seconds, double Slope = 0.0, double Water = 0.0)
	{
		for (double T = 0.0; T < Seconds; T += Dt) R = PlanetFleet::Roll(M, R, Throttle, Steer, bSprint, Slope, Water, G, Dt);
		return R;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFleetRoadTest, "UnrealMCPTest.Fleet.Road", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetFleetRoadTest::RunTest(const FString&)
{
	using PlanetFleet::FRoad;
	using PlanetFleetTest::Run;
	using PlanetFleetTest::G;
	const PlanetFleet::FMachine& Bike = *PlanetFleet::Find(EPlanetCraftKind::Bicycle);
	const PlanetFleet::FMachine& Moto = *PlanetFleet::Find(EPlanetCraftKind::Motorbike);
	const PlanetFleet::FMachine& Car = *PlanetFleet::Find(EPlanetCraftKind::Car);
	for (const PlanetFleet::FMachine* M : { &Bike, &Moto, &Car })
	{
		const FRoad Flat = Run(*M, FRoad(), 1.0, 0.0, false, 40.0);
		TestTrue(FString::Printf(TEXT("%s reaches its cruise (%.0f of %.0f)"), M->Name, Flat.Speed, M->Cruise), FMath::IsNearlyEqual(Flat.Speed, M->Cruise, M->Cruise * 0.03));
		TestTrue(TEXT("faster with the boost"), Run(*M, FRoad(), 1.0, 0.0, true, 60.0).Speed > M->Cruise * 1.4);
		TestTrue(TEXT("stops when braked"), FMath::Abs(Run(*M, Flat, -1.0, 0.0, false, 4.0).Speed) < M->Cruise * 0.5);
		TestTrue(TEXT("held back uphill"), Run(*M, FRoad(), 1.0, 0.0, false, 4.0, 0.35).Speed < Run(*M, FRoad(), 1.0, 0.0, false, 4.0).Speed * 0.95);
		TestTrue(TEXT("drowned in deep water"), Run(*M, Flat, 1.0, 0.0, false, 10.0, 0.0, 150.0).Speed < M->Cruise * 0.2);

		TestTrue(TEXT("a steep bank stops it like a wall"), Run(*M, Flat, 1.0, 0.0, true, 1.0, 0.85).Speed < 300.0);

		const FRoad Turn = Run(*M, Flat, 1.0, 1.0, false, 3.0);
		TestTrue(FString::Printf(TEXT("never past the grip (%.2f g)"), Turn.YawRate * Turn.Speed / G), Turn.YawRate > 0.0 && Turn.YawRate * Turn.Speed < 0.9 * G);
		TestTrue(TEXT("no turning on the spot"), FMath::IsNearlyZero(Run(*M, FRoad(), 0.0, 1.0, false, 1.0).YawRate, 1.0e-6));
		if (M->bLeans) TestTrue(TEXT("leans into the turn by what balances it"), FMath::IsNearlyEqual(FMath::Tan(Turn.Lean), Turn.YawRate * Turn.Speed / G, 0.01));
		else TestTrue(TEXT("four wheels hardly lean, outwards"), Turn.Lean < 0.0 && Turn.Lean > -0.1);
	}
	TestTrue(TEXT("bicycle, then car, then motorbike"), Bike.Sprint < Car.Sprint && Car.Sprint < Moto.Sprint);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFleetDiveTest, "UnrealMCPTest.Fleet.Dive", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetFleetDiveTest::RunTest(const FString&)
{
	using PlanetFleetTest::Dt;
	constexpr double Bottom = 5000.0;
	auto Swim = [&](double Depth, double Lift, double Seconds)
	{
		for (double T = 0.0; T < Seconds; T += Dt) Depth -= PlanetFleet::Dive(Lift, Depth, Bottom - Depth) * Dt;
		return Depth;
	};
	TestTrue(TEXT("floats with its deck out"), FMath::IsNearlyEqual(Swim(0.0, 0.0, 10.0), PlanetFleet::Afloat, 5.0));
	const double Deep = Swim(PlanetFleet::Afloat, -1.0, 5.0);
	TestTrue(FString::Printf(TEXT("dives (%.0f)"), Deep), Deep > 1500.0 && Deep < 3000.0);
	TestTrue(TEXT("holds its depth"), FMath::IsNearlyEqual(Swim(Deep, 0.0, 10.0), Deep, 1.0));
	TestTrue(TEXT("stops over the bottom"), Swim(Deep, -1.0, 30.0) < Bottom - 30.0);
	TestTrue(TEXT("never leaps out"), Swim(Deep, 1.0, 30.0) > PlanetFleet::Afloat - 10.0);
	return true;
}

#endif
