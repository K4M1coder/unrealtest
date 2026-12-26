// Plants pushed aside and springing back (docs/specs/vegetation-ecartee.md).
#include "PlanetParting.h"

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr EAutomationTestFlags PartingFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	int32 Shown(const FPlanetParting& Parting) { int32 N = 0; for (const auto& P : Parting.Patches) N += P.Radius > 0.0; return N; }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetPartingSpringTest, "UnrealMCPTest.Parting.Spring", PartingFlags)
bool FPlanetPartingSpringTest::RunTest(const FString&)
{
	TestEqual(TEXT("down while the body is there"), FPlanetParting::Press(0.0, 90.0), 1.0);
	TestTrue(TEXT("lets go gently"), FPlanetParting::Press(0.05, 90.0) > 0.98);
	double Lowest = 1.0, Before = 1.0, Leap = 0.0;
	for (double T = 0.0; T < 12.0; T += 1.0 / 60.0)
	{
		const double Now = FPlanetParting::Press(T, 90.0);
		Leap = FMath::Max(Leap, FMath::Abs(Now - Before));
		Lowest = FMath::Min(Lowest, Now);
		Before = Now;
	}
	TestTrue(TEXT("never jumps"), Leap < 0.04);
	TestTrue(TEXT("swings a little past upright"), Lowest < -0.05 && Lowest > -0.2);
	TestEqual(TEXT("then still"), Before, 0.0);
	TestTrue(TEXT("slower behind a car"), FPlanetParting::Press(1.0, 320.0) > FPlanetParting::Press(1.0, 90.0) + 0.3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetPartingTrailTest, "UnrealMCPTest.Parting.Trail", PartingFlags)
bool FPlanetPartingTrailTest::RunTest(const FString&)
{
	// A walk of 10 s at 1.5 m/s and a run of 10 s at 6 m/s: the last second of the path is down, no patch vanishes while it shows.
	for (const double Speed : { 150.0, 600.0 })
	{
		FPlanetParting Parting;
		double Lost = 0.0;
		for (double T = 0.0; T < 10.0; T += 1.0 / 60.0)
		{
			const TStaticArray<FPlanetParting::FPatch, FPlanetParting::Count> Old = Parting.Patches;
			Parting.Touch(1, FVector(Speed * T, 0.0, 0.0), 90.0, T);
			Parting.Step(T);
			for (int32 i = 0; i < FPlanetParting::Count; ++i)
			{
				if (!Old[i].bHeld && Old[i].Radius > 0.0 && (Parting.Patches[i].bHeld || Parting.Patches[i].Radius <= 0.0))
					Lost = FMath::Max(Lost, FMath::Abs(FPlanetParting::Press(T - Old[i].Left, 90.0)));
			}
		}
		TestTrue(FString::Printf(TEXT("at %.0f cm/s nothing snaps upright (%.3f)"), Speed, Lost), Lost < 0.05);
		const double Behind = Speed * 9.9 - FMath::Min(Speed * 0.5, 300.0);
		bool bCovered = false;
		for (const auto& Patch : Parting.Patches) bCovered |= Patch.Radius > 0.0 && FMath::Abs(Patch.Local.X - Behind) < 90.0;
		TestTrue(TEXT("still down half a second behind"), bCovered);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetPartingCrowdTest, "UnrealMCPTest.Parting.Crowd", PartingFlags)
bool FPlanetPartingCrowdTest::RunTest(const FString&)
{
	// A parked car keeps its patch however far the walker goes; twenty bodies never take more than there are.
	FPlanetParting Parting;
	for (int32 i = 0; i < 1200; ++i)
	{
		Parting.Touch(7, FVector(0.0, 0.0, 0.0), 230.0, i / 60.0);
		Parting.Touch(1, FVector(500.0 + 600.0 * i / 60.0, 0.0, 0.0), 90.0, i / 60.0);
		Parting.Step(i / 60.0);
	}
	int32 Held = 0;
	for (const auto& Patch : Parting.Patches) Held += Patch.bHeld;
	TestEqual(TEXT("both held"), Held, 2);
	Parting.Step(20.0);
	Parting.Step(60.0);
	TestEqual(TEXT("all upright once everyone is gone"), Shown(Parting), 0);
	for (uint32 Body = 0; Body < 20; ++Body) Parting.Touch(Body, FVector(1000.0 * Body, 0.0, 0.0), 200.0, 61.0);
	TestEqual(TEXT("full"), Shown(Parting), FPlanetParting::Count);
	TestEqual(TEXT("the first told keep theirs"), Parting.Patches[0].Owner, 0u);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetPartingPackTest, "UnrealMCPTest.Parting.Pack", PartingFlags)
bool FPlanetPartingPackTest::RunTest(const FString&)
{
	FPlanetParting::FPatch Patch;
	TestEqual(TEXT("free: nothing"), FPlanetParting::Pack(Patch, 0.0), 0.f);
	for (const double Radius : { 60.0, 90.0, 233.7, 350.0 })
	{
		Patch.Radius = Radius;
		for (double T = 0.0; T < 8.0; T += 0.1)
		{
			const FVector2D Read = FPlanetParting::Unpack(FPlanetParting::Pack(Patch, T));
			TestEqual(TEXT("radius"), Read.X, FMath::FloorToDouble(Radius));
			TestTrue(TEXT("press"), FMath::Abs(Read.Y - FPlanetParting::Press(T, Radius)) < 0.001);
		}
	}
	return true;
}

#endif
