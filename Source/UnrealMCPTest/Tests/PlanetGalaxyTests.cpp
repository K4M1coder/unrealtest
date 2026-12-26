#include "PlanetGalaxy.h"
#include "PlanetSystem.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

// A galaxy with a shape, the same every time, whose every star has the system its light promises.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetGalaxyTest, "UnrealMCPTest.System.Galaxy", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetGalaxyTest::RunTest(const FString&)
{
	using namespace PlanetGalaxy;
	const int32 Galaxy = 1337;
	TestTrue(TEXT("full at the heart, empty outside and far above"), Density(Galaxy, FVector::ZeroVector) > 0.9 && Density(Galaxy, FVector(700, 0, 0)) == 0.0 && Density(Galaxy, FVector(250, 0, 120)) < 0.01);
	double Least = 1.0, Best = 0.0;
	for (int32 a = 0; a < 360; ++a)
	{
		const double D = Density(Galaxy, FVector(FMath::Cos(a * PI / 180.0), FMath::Sin(a * PI / 180.0), 0.0) * 250.0);
		Least = FMath::Min(Least, D);
		Best = FMath::Max(Best, D);
	}
	TestTrue(FString::Printf(TEXT("arms (%.2f between, %.2f within)"), Least, Best), Best > 2.5 * Least && Least > 0.01);

	const FIntVector Home = HomeCell(Galaxy);
	FStar Sun, Again;
	TestTrue(TEXT("a star at home, like ours"), StarAt(Galaxy, Home, Sun) && Sun.Mass == 1.0);
	const double Start = FPlatformTime::Seconds();
	const TArray<FStar> Seen = Sky(Galaxy, Home, 16, 3000);
	const double Ms = (FPlatformTime::Seconds() - Start) * 1000.0;
	TestTrue(FString::Printf(TEXT("%d stars in the sky in %.0f ms"), Seen.Num(), Ms), Seen.Num() > 800 && Ms < 400.0);
	if (Seen.Num() < 30) return false;
	for (int32 i = 1; i < Seen.Num(); ++i)
	{
		const double A = Seen[i - 1].Light() / FMath::Square(Distance(Seen[i - 1], Sun)), B = Seen[i].Light() / FMath::Square(Distance(Seen[i], Sun));
		if (B > A * 1.000001) { AddError(TEXT("not sorted by brightness")); break; }
	}
	double Nearest = UE_BIG_NUMBER;
	int32 Red = 0;
	for (const FStar& S : Seen) { Nearest = FMath::Min(Nearest, Distance(S, Sun)); Red += S.Mass < 0.6; }
	TestTrue(FString::Printf(TEXT("the nearest at %.0f million km"), Nearest / 1.0e11), Nearest > 0.1 * CellSize && Nearest < 4.0 * CellSize);
	TestTrue(TEXT("small and big ones"), Red > 20 && Red < Seen.Num() - 20);

	const TArray<FStar> Twice = Sky(Galaxy, Home, 16, 3000);
	TestTrue(TEXT("the same sky again"), Twice.Num() == Seen.Num() && Twice[17].Seed == Seen[17].Seed && Twice.Last().Seed == Seen.Last().Seed);
	TestTrue(TEXT("another galaxy, another sky"), Sky(99, HomeCell(99), 8, 50)[3].Seed != Sky(Galaxy, Home, 8, 50)[3].Seed);

	// Seen from its neighbour, the sun is one of the stars.
	const TArray<FStar> Back = Sky(Galaxy, Seen[0].Cell, 16, 3000);
	TestTrue(TEXT("home shines in the sky of the neighbour"), FMath::Max(FMath::Abs(Seen[0].Cell.X - Home.X), FMath::Abs(Seen[0].Cell.Y - Home.Y)) > 15 || Back.ContainsByPredicate([&](const FStar& S) { return S.Cell == Home && S.Seed == Sun.Seed; }));
	for (int32 i = 0; i < 25; ++i)
	{
		const PlanetSystem::FSystem System = PlanetSystem::FSystem::Make(Seen[i].Seed);
		const double Mass = System.Bodies[0].Mass() / (28.0 * FMath::Square(695700.0 * PlanetSystem::SizeShare * PlanetSystem::KmToCm));
		if (!FMath::IsNearlyEqual(Mass, Seen[i].Mass, 1.0e-3)) AddError(FString::Printf(TEXT("star %d shines like %.3f suns, its system has %.3f"), i, Seen[i].Mass, Mass));
		if (System.Home == INDEX_NONE) AddError(FString::Printf(TEXT("nowhere to land around star %d"), i));
	}

	// The glow follows the disc.
	const TArray<FVector> Glow = Haze(Galaxy, Home, 2000);
	int32 Low = 0;
	for (const FVector& D : Glow) Low += FMath::Abs(D.Z) < 0.2;
	double Band = 0.0, Pole = 0.0;
	for (int32 i = 0; i < 64; ++i)
	{
		const double A = 2.0 * PI * i / 64.0;
		Band += PlanetGalaxy::Glow(Galaxy, Home, FVector(FMath::Cos(A), FMath::Sin(A), 0.05).GetSafeNormal()) / 64.0;
		Pole += PlanetGalaxy::Glow(Galaxy, Home, FVector(0.3 * FMath::Cos(A), 0.3 * FMath::Sin(A), 1.0).GetSafeNormal()) / 64.0;
	}
	TestTrue(FString::Printf(TEXT("a continuous glow along the disc (%.3f), not out of it (%.3f)"), Band, Pole), Band > 0.02 && Band > 5.0 * Pole);
	TestTrue(FString::Printf(TEXT("a band across the sky (%d of %d)"), Low, Glow.Num()), Glow.Num() == 2000 && Low > 1200);
	return true;
}

#endif
