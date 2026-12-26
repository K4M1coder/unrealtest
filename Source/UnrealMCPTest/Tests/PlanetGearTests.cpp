#include "PlanetGear.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
using namespace PlanetGear;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetGearGestureTest, "UnrealMCPTest.Gear.Gestures",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetGearGestureTest::RunTest(const FString&)
{
	// No gesture jumps, and no hand is asked for further than an arm goes.
	auto Smooth = [this](const TCHAR* What, double Length, TFunctionRef<FArms(double)> At)
	{
		constexpr double Dt = 1.0 / 60.0;
		FArms Was = At(0.0);
		for (double T = Dt; T <= Length; T += Dt)
		{
			const FArms Now = At(T);
			for (int32 i = 0; i < 2; ++i)
			{
				if (Now.Hold[i] <= 0.0 || Was.Hold[i] <= 0.0) continue;
				TestTrue(FString::Printf(TEXT("%s: the hand goes on, %.2f s, %.1f cm"), What, T, FVector::Dist(Now.Hands[i], Was.Hands[i])), FVector::Dist(Now.Hands[i], Was.Hands[i]) < 16.0);
				const double Swung = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Now.Shaft[i], Was.Shaft[i]), -1.0, 1.0)));
				TestTrue(FString::Printf(TEXT("%s: so does what it holds, %.2f s, %.1f degrees"), What, T, Swung), Swung < 28.0);
				TestTrue(FString::Printf(TEXT("%s: within reach, %.2f s"), What, T), Now.Hands[i].Size() < 82.0);
				TestTrue(TEXT("across the shaft"), FMath::Abs(FVector::DotProduct(Now.Shaft[i], Now.Fingers[i])) < 0.02);
			}
			Was = Now;
		}
	};
	Smooth(TEXT("axe"), SwingLength, [](double T) { return Swing(T); });
	Smooth(TEXT("bow"), 1.0, [](double T) { return Draw(T); });
	Smooth(TEXT("cast"), CastLength, [](double T) { return Cast(T); });
	Smooth(TEXT("reel"), 2.0, [](double T) { return Fish(T * 0.5, T * 1.5, 1.0); });

	TestTrue(TEXT("cocked, the head of the axe is behind"), Swing(0.31).Shaft[1].X < -0.3);
	const FArms Hit = Swing(SwingImpact);
	const FVector Bit = Hit.Hands[1] + Hit.Shaft[1] * 50.0;
	TestTrue(TEXT("it strikes ahead"), Bit.X > 80.0 && FMath::Abs(Bit.Y) < 25.0);
	TestTrue(TEXT("its edge first"), Hit.Fingers[1].Y < -0.6);
	TestEqual(TEXT("the arms are given back"), Swing(SwingLength).Hold[1], 0.0);
	TestTrue(TEXT("carried near the head"), Grasp(-1.0) > Grasp(SwingImpact) + 20.0);
	TestTrue(TEXT("the string comes back in line"), FMath::Abs(Draw(1.0).Hands[1].Y - Draw(1.0).Hands[0].Y) < 12.0);
	TestTrue(TEXT("a thick trunk takes longer"), Blows(0.1) < Blows(0.4) && Blows(2.0) == 16);
	TestTrue(TEXT("the last gear leaves the hands free"), After(EGear::Rod) == EGear::None);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetGearArrowTest, "UnrealMCPTest.Gear.Arrow",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetGearArrowTest::RunTest(const FString&)
{
	auto Shoot = [](double Weight, double Air, double Dt)
	{
		FArrow A;
		A.Speed = FVector(Launch(1.0), 0.0, 0.0);
		for (double T = 0.0; T < 0.9999; T += Dt) Fly(A, FVector(0.0, 0.0, -Weight), Air, Dt);
		return A;
	};
	const FArrow Earth = Shoot(981.0, 1.0, 1.0 / 60.0), Moon = Shoot(162.0, 0.0, 1.0 / 60.0);
	TestTrue(FString::Printf(TEXT("one second takes it down nearly five metres: %.0f cm"), -Earth.Place.Z), -Earth.Place.Z > 420.0 && -Earth.Place.Z < 500.0);
	TestTrue(TEXT("much less on the Moon"), Moon.Place.Z > Earth.Place.Z * 0.25);
	TestTrue(TEXT("the air slows it"), Earth.Speed.X < Moon.Speed.X);
	TestTrue(TEXT("the same at another frame rate"), FMath::Abs(Shoot(981.0, 1.0, 1.0 / 240.0).Place.Z - Earth.Place.Z) < 4.0);
	TestEqual(TEXT("a string hardly pulled lets nothing go"), Launch(0.2), 0.0);
	TestTrue(TEXT("a mammoth is no rabbit"), Arrows(40.0) == 1 && Arrows(500.0) > 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetGearFishingTest, "UnrealMCPTest.Gear.Fishing",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetGearFishingTest::RunTest(const FString&)
{
	constexpr double Dt = 1.0 / 60.0;
	auto UntilBite = [&](int32 Seed)
	{
		FFishing F;
		F.Throw();
		F.Afloat(14.0, Seed);
		for (int32 i = 0; i < 60 * 30 && F.Phase == EFishing::Waiting; ++i) F.Step(false, false, true, Dt);
		return F;
	};
	int32 Careful = 0, Greedy = 0;
	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		FFishing F = UntilBite(Seed);
		TestTrue(TEXT("it bites within half a minute"), F.Phase == EFishing::Bite);
		FFishing G = F;
		F.Step(false, true, true, Dt);
		G.Step(false, true, true, Dt);
		for (int32 i = 0; i < 60 * 90 && F.Phase == EFishing::Fight; ++i) F.Step(F.Tension < 0.65 && (F.Pull < 0.6 || F.Tension < 0.3), false, true, Dt);
		for (int32 i = 0; i < 60 * 90 && G.Phase == EFishing::Fight; ++i) G.Step(true, false, true, Dt);
		Careful += F.Phase == EFishing::Landed;
		Greedy += G.Phase == EFishing::Landed;
	}
	TestTrue(FString::Printf(TEXT("giving line lands it: %d of 20"), Careful), Careful >= 18);
	TestTrue(FString::Printf(TEXT("pulling without a stop snaps it: %d landed of 20"), Greedy), Greedy <= 6);
	FFishing Late = UntilBite(3);
	for (int32 i = 0; i < 150; ++i) Late.Step(false, false, true, Dt);
	TestTrue(TEXT("missed, it goes on waiting"), Late.Phase == EFishing::Waiting);
	FFishing Dead;
	Dead.Throw();
	Dead.Afloat(10.0, 5);
	for (int32 i = 0; i < 60 * 60; ++i) Dead.Step(false, false, false, Dt);
	TestTrue(TEXT("nothing bites where nothing lives"), Dead.Phase == EFishing::Waiting);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetGearFireTest, "UnrealMCPTest.Gear.Fire",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetGearFireTest::RunTest(const FString&)
{
	const double Full = FireLogs * LogBurns;
	TestTrue(TEXT("burns minutes in the dry"), Burn(Full, 0.0, 240.0) > 0.0);
	TestEqual(TEXT("heavy rain drowns it within a minute"), Burn(Full, 1.0, 60.0), 0.0);
	TestTrue(TEXT("it takes time to catch"), Flames(Full, 1.0) < 0.2 && Flames(Full, 8.0) > 0.95);
	TestTrue(TEXT("and dies down"), Flames(15.0, 300.0) < 0.2 && Flames(0.0, 300.0) == 0.0);
	for (double T = 0.0; T < 20.0; T += 0.05) TestTrue(TEXT("never out, never blinding"), Flicker(T) > 0.7 && Flicker(T) < 1.3);
	return true;
}
#endif
