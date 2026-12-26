#include "PlanetSystem.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PlanetSystemTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	constexpr double HomeRadius = 1.0e7;
}

// The same seed gives the same system, another seed another one; sizes are 1 % of the real ones; every kind exists.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSystemBodiesTest, "UnrealMCPTest.System.Bodies", PlanetSystemTests::Flags)
bool FPlanetSystemBodiesTest::RunTest(const FString&)
{
	using namespace PlanetSystem;
	const FSystem Home = FSystem::MakeHome(1337, PlanetSystemTests::HomeRadius), Again = FSystem::MakeHome(1337, PlanetSystemTests::HomeRadius);
	if (!TestTrue(FString::Printf(TEXT("%d bodies around the home star"), Home.Bodies.Num()), Home.Bodies.Num() >= 9)) return false;
	if (!TestTrue(TEXT("there is a home"), Home.Bodies.IsValidIndex(Home.Home))) return false;
	const FBody& H = Home.Bodies[Home.Home];
	TestEqual(TEXT("with the radius of the map"), H.Radius, PlanetSystemTests::HomeRadius);
	TestEqual(TEXT("its seed"), H.Seed, 1337);
	TestTrue(TEXT("temperate, with its air and gravity"), H.Kind == EKind::Temperate && H.Air == 1.0 && H.Gravity == 1.0);
	TestEqual(TEXT("at the distance of the Earth"), H.Distance, Astronomical);
	const FBody* Moon = Home.Bodies.FindByPredicate([&Home](const FBody& B) { return B.Kind == EKind::Moon && B.Parent == Home.Home; });
	if (!TestNotNull(TEXT("it has a moon"), Moon)) return false;
	TestTrue(FString::Printf(TEXT("as big as ours at 1 %% (%.1f km)"), Moon->Radius / KmToCm), FMath::IsNearlyEqual(Moon->Radius / KmToCm, 17.37, 0.1));
	TestTrue(FString::Printf(TEXT("as far as ours at 1 %% (%.0f km)"), Moon->Distance / KmToCm), FMath::IsNearlyEqual(Moon->Distance / KmToCm, 3844.0, 5.0));

	bool bSame = Home.Bodies.Num() == Again.Bodies.Num();
	for (int32 i = 0; bSame && i < Home.Bodies.Num(); ++i)
	{
		bSame &= Home.Bodies[i].Radius == Again.Bodies[i].Radius && Home.Bodies[i].Name == Again.Bodies[i].Name && Home.At(i, 12345.0) == Again.At(i, 12345.0);
	}
	TestTrue(TEXT("the same every time"), bSame);

	TSet<int32> Seeds, Kinds, KindsHere;
	TSet<FString> Names;
	int32 Wrong = 0, Giants = 0, Bodies = 0;
	for (int32 Seed = 1; Seed <= 80; ++Seed)
	{
		const FSystem S = FSystem::Make(Seed);
		if (!TestTrue(TEXT("a star and planets"), S.Bodies.Num() >= 4 && S.Bodies[0].Kind == EKind::Star && S.Bodies[0].Parent == INDEX_NONE)) return false;
		Names.Reset();
		bool bLands = false;
		for (int32 i = 0; i < S.Bodies.Num(); ++i)
		{
			const FBody& B = S.Bodies[i];
			Kinds.Add(int32(B.Kind));
			Names.Add(B.Name);
			Seeds.Add(B.Seed);
			++Bodies;
			const FVector2D Real = RealRadiusKm(B.Kind) * SizeShare * KmToCm;
			if (B.Radius < Real.X * 0.999 || B.Radius > Real.Y * 1.001) ++Wrong;
			if (i > 0 && !(B.Parent >= 0 && B.Parent < i)) ++Wrong;
			if (i > 0 && B.Distance < S.Bodies[B.Parent].Radius * 2.0) ++Wrong;
			if ((B.Kind == EKind::Moon || B.Kind == EKind::Rocky || B.Kind == EKind::Dwarf) && B.Air > 0.02) ++Wrong;
			bLands |= HasGround(B.Kind);
			Giants += B.Kind == EKind::GasGiant || B.Kind == EKind::IceGiant;
		}
		TestEqual(TEXT("every body has its own name"), Names.Num(), S.Bodies.Num());
		TestTrue(TEXT("one can land somewhere"), bLands);
	}
	for (const FBody& B : Home.Bodies) KindsHere.Add(int32(B.Kind));
	TestEqual(TEXT("bodies out of rule"), Wrong, 0);
	TestEqual(TEXT("every kind is somewhere"), Kinds.Num(), int32(EKind::Count));
	TestTrue(FString::Printf(TEXT("the home system holds %d kinds"), KindsHere.Num()), KindsHere.Num() == int32(EKind::Count));
	TestTrue(TEXT("there are giants, not only"), Giants > 40 && Giants < Bodies / 2);
	TestTrue(TEXT("each body has its own ground"), Seeds.Num() > Bodies * 99 / 100);
	TestTrue(TEXT("no ground on giants and stars"), !HasGround(EKind::Star) && !HasGround(EKind::GasGiant) && !HasGround(EKind::IceGiant) && HasGround(EKind::Moon));
	return true;
}

// Three stars in four are red dwarfs, one in twenty-five outshines the sun: the shares counted around us.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSystemStarsTest, "UnrealMCPTest.System.Stars", PlanetSystemTests::Flags)
bool FPlanetSystemStarsTest::RunTest(const FString&)
{
	using namespace PlanetSystem;
	constexpr int32 Many = 20000;
	int32 Red = 0, Orange = 0, Big = 0, Wrong = 0;
	double Sum = 0.0, Before = 0.0;
	for (int32 i = 0; i < Many; ++i)
	{
		const double M = MassAt((i + 0.5) / Many);
		Wrong += M < Before || M < 0.1 || M > 8.0;
		Before = M;
		Sum += M;
		Red += M < 0.45;
		Orange += M >= 0.45 && M < 0.8;
		Big += M > 1.0;
	}
	TestEqual(TEXT("masses grow with the rank, within bounds"), Wrong, 0);
	TestTrue(FString::Printf(TEXT("%.1f %% of red dwarfs"), 100.0 * Red / Many), FMath::IsNearlyEqual(double(Red) / Many, 0.745, 0.01));
	TestTrue(FString::Printf(TEXT("%.1f %% of orange dwarfs"), 100.0 * Orange / Many), FMath::IsNearlyEqual(double(Orange) / Many, 0.174, 0.01));
	TestTrue(FString::Printf(TEXT("%.1f %% above the sun"), 100.0 * Big / Many), FMath::IsNearlyEqual(double(Big) / Many, 0.041, 0.005));
	TestTrue(FString::Printf(TEXT("mean mass %.3f"), Sum / Many), FMath::IsNearlyEqual(Sum / Many, 0.357, 0.01));
	int32 RedDrawn = 0;
	for (int32 Seed = 1; Seed <= 4000; ++Seed) RedDrawn += StarMass(int32(HashCombineFast(uint32(Seed), 0x9e3779b9u) & 0x7fffffffu)) < 0.45;
	TestTrue(FString::Printf(TEXT("%.1f %% of red dwarfs among drawn stars"), RedDrawn / 40.0), FMath::IsNearlyEqual(RedDrawn / 4000.0, 0.745, 0.04));
	TestEqual(TEXT("the sun gives the light of the sun"), StarLight(1.0), 1.0);
	TestTrue(TEXT("no jump where the laws meet"), FMath::IsNearlyEqual(StarLight(0.4299) / StarLight(0.4301), 1.0, 0.06) && FMath::IsNearlyEqual(StarLight(1.999) / StarLight(2.001), 1.0, 0.03));
	TestTrue(TEXT("a small star is a thousandth of the sun, not three ten-thousandths"), StarLight(0.1) > 1.0e-3 && StarLight(0.1) < 1.3e-3);
	return true;
}

// Orbits and spins follow time alone: closed, obeying Kepler, never crossing.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSystemOrbitsTest, "UnrealMCPTest.System.Orbits", PlanetSystemTests::Flags)
bool FPlanetSystemOrbitsTest::RunTest(const FString&)
{
	using namespace PlanetSystem;
	const FSystem S = FSystem::MakeHome(1337, PlanetSystemTests::HomeRadius);
	if (!TestTrue(TEXT("bodies"), S.Bodies.Num() > 3)) return false;
	TestTrue(TEXT("the star stays"), S.At(0, 5000.0).IsZero());
	const FBody& Home = S.Bodies[S.Home];
	for (int32 i = 1; i < S.Bodies.Num(); ++i)
	{
		const FBody& B = S.Bodies[i];
		double Near = UE_BIG_NUMBER, Far = 0.0, Off = 0.0;
		for (int32 k = 0; k < 200; ++k)
		{
			const double T = B.Period * k / 200.0;
			const FVector P = S.At(i, T) - S.At(B.Parent, T);
			Near = FMath::Min(Near, P.Size());
			Far = FMath::Max(Far, P.Size());
			const double Step = B.Period * 1.0e-5;
			Off = FMath::Max(Off, FVector::Dist((S.At(i, T + Step) - S.At(i, T - Step)) / (2.0 * Step), S.VelocityAt(i, T)) / FMath::Max(S.VelocityAt(i, T).Size(), 1.0));
		}
		TestTrue(B.Name + TEXT(": ellipse"), Near > B.Distance * (1.0 - B.Eccentricity) * 0.999 && Far < B.Distance * (1.0 + B.Eccentricity) * 1.001 && Far > B.Distance);
		TestTrue(FString::Printf(TEXT("%s: its speed is the slope of its path (%.5f)"), *B.Name, Off), Off < 1.0e-3);
		const FVector Once = S.At(i, 777.0) - S.At(B.Parent, 777.0), Back = S.At(i, 777.0 + B.Period) - S.At(B.Parent, 777.0 + B.Period);
		TestTrue(B.Name + TEXT(": comes back"), FVector::Dist(Once, Back) < B.Distance * 1.0e-6);
		TestTrue(B.Name + TEXT(": zone between the ground and the orbit"), B.Influence > B.Radius * 1.5 && B.Influence < B.Distance * 0.5);
		if (B.Parent == 0)
		{
			const double Third = FMath::Pow(B.Distance / Home.Distance, 1.5) * Home.Period;
			TestTrue(B.Name + TEXT(": third law"), FMath::IsNearlyEqual(B.Period / Third, 1.0, 1.0e-6));
		}
		for (int32 j = i + 1; j < S.Bodies.Num(); ++j)
		{
			const FBody& C = S.Bodies[j];
			if (C.Parent != B.Parent) continue;
			const FBody& In = B.Distance < C.Distance ? B : C, & Out = B.Distance < C.Distance ? C : B;
			TestTrue(In.Name + TEXT(" and ") + Out.Name + TEXT(": their zones never meet"),
				In.Distance * (1.0 + In.Eccentricity) + In.Influence < Out.Distance * (1.0 - Out.Eccentricity) - Out.Influence);
		}
	}
	// A turn of the home planet against the stars, then noon where asked.
	const FQuat Q0 = S.SpinAt(S.Home, 100.0), Q1 = S.SpinAt(S.Home, 100.0 + Home.SpinPeriod);
	TestTrue(TEXT("one turn a day"), Q0.AngularDistance(Q1) < 1.0e-6 && Q0.AngularDistance(S.SpinAt(S.Home, 100.0 + Home.SpinPeriod * 0.5)) > 3.1);
	FSystem Morning = S;
	const FVector Dir = FVector(0.3, -0.5, 0.6).GetSafeNormal();
	auto Elevation = [&](double T) { return FVector::DotProduct(-Morning.Inward(S.Home, FVector::ZeroVector, T).GetSafeNormal() * -1.0, Dir); };
	Morning.SetMorning(S.Home, Dir, 0.0);
	const double Noon = Elevation(0.0);
	double Highest = -1.0, Lowest = 1.0;
	for (int32 k = 0; k < 96; ++k) { Highest = FMath::Max(Highest, Elevation(Day * k / 96.0)); Lowest = FMath::Min(Lowest, Elevation(Day * k / 96.0)); }
	TestTrue(FString::Printf(TEXT("the sun is highest at noon (%.3f of %.3f)"), Noon, Highest), Noon > Highest - 0.002);
	TestTrue(FString::Printf(TEXT("and there is a night (%.2f)"), Lowest), Lowest < -0.05);
	Morning.SetMorning(S.Home, Dir, -3.0);
	TestTrue(TEXT("rising in the morning"), Elevation(60.0) > Elevation(0.0) && Elevation(0.0) < Noon);
	return true;
}

// The zone one is in, and the passage from one body to another without a jolt.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSystemFramesTest, "UnrealMCPTest.System.Frames", PlanetSystemTests::Flags)
bool FPlanetSystemFramesTest::RunTest(const FString&)
{
	using namespace PlanetSystem;
	const FSystem S = FSystem::MakeHome(1337, PlanetSystemTests::HomeRadius);
	if (!TestTrue(TEXT("bodies"), S.Bodies.Num() > 3)) return false;
	const int32 Moon = S.Bodies.IndexOfByPredicate([&S](const FBody& B) { return B.Kind == EKind::Moon && B.Parent == S.Home; });
	if (!TestTrue(TEXT("a moon"), Moon != INDEX_NONE)) return false;
	const double T = 4321.0;
	const FVector Ground = FVector(0.2, 0.4, 0.8).GetSafeNormal() * S.Bodies[S.Home].Radius;
	TestEqual(TEXT("at home on the ground"), S.Strongest(S.Outward(S.Home, Ground, T), T), S.Home);
	TestEqual(TEXT("on the moon near it"), S.Strongest(S.At(Moon, T) + FVector(S.Bodies[Moon].Influence * 0.9, 0, 0), T), Moon);
	TestEqual(TEXT("back home farther"), S.Strongest(S.At(Moon, T) + FVector(S.Bodies[Moon].Influence * 1.1, 0, 0), T), S.Home);
	TestEqual(TEXT("with the star between worlds"), S.Strongest(FVector(0, 0, Astronomical * 0.5), T), 0);
	TestTrue(TEXT("a place goes out and back"), FVector::Dist(S.Inward(S.Home, S.Outward(S.Home, Ground, T), T), Ground) < 0.1);

	FVector Local = S.Inward(S.Home, S.At(Moon, T) + FVector(0, S.Bodies[Moon].Influence, 0), T), Velocity(120000.0, -5000.0, 30000.0);
	const FVector Was = Local, How = Velocity;
	// The same path followed for a hundredth of a second in both frames ends at the same place.
	FVector A = Local, Va = Velocity;
	S.Change(S.Home, Moon, T, A, Va);
	const double Dt = 0.01;   // a straight line bends by acceleration * Dt^2 / 2 in a turning frame
	const FVector EndHome = S.Outward(S.Home, Local + Velocity * Dt, T + Dt), EndMoon = S.Outward(Moon, A + Va * Dt, T + Dt);
	TestTrue(FString::Printf(TEXT("no jolt at the passage (%.2f cm after %.0f m)"), FVector::Dist(EndHome, EndMoon), Velocity.Size() * Dt / 100.0), FVector::Dist(EndHome, EndMoon) < 0.3);
	TestTrue(TEXT("the speed did change of frame"), FVector::Dist(Va.GetAbs(), Velocity.GetAbs()) > 100.0);
	S.Change(Moon, S.Home, T, A, Va);
	TestTrue(TEXT("and back again"), FVector::Dist(A, Was) < 1.0 && FVector::Dist(Va, How) < 0.1);
	// Still exact after a year of play.
	const double Late = 3.15e7;
	const FVector Place = S.Outward(S.Home, Ground, Late);
	TestTrue(TEXT("a year later the ground is still where it is, to the millimetre"), FVector::Dist(S.Inward(S.Home, Place, Late), Ground) < 0.1);
	return true;
}

#endif
