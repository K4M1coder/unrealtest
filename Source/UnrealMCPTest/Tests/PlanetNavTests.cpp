#include "PlanetNav.h"
#include "PlanetShape.h"
#include "PlanetSystem.h"
#include "PlanetWeather.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PlanetNavTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** Seconds to fly from just above one ground to just above another one Distance further. */
	double Trip(double Distance, bool bBoost)
	{
		double X = 100000.0, T = 0.0;
		const double Dt = 1.0 / 60.0;
		while (X < Distance - 100000.0 && T < 1000.0)
		{
			X += PlanetNav::TopSpeed(FMath::Min(X, Distance - X), bBoost) * Dt;
			T += Dt;
		}
		return T;
	}
}

// The trips last about a minute, never go through a world, and end slowly.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetNavTest, "UnrealMCPTest.System.Navigation", PlanetNavTests::Flags)
bool FPlanetNavTest::RunTest(const FString&)
{
	using namespace PlanetNav;
	TestEqual(TEXT("slow near the ground"), TopSpeed(0.0, false), SlowSpeed);
	TestTrue(TEXT("faster with room, faster still with the boost"), TopSpeed(1.0e8, false) > 1.0e7 && TopSpeed(1.0e8, true) > 1.5 * TopSpeed(1.0e8, false));
	const double Moon = PlanetNavTests::Trip(3.8e8, false), Planet = PlanetNavTests::Trip(1.5e11, false), Quick = PlanetNavTests::Trip(1.5e11, true);
	TestTrue(FString::Printf(TEXT("the moon in %.0f s"), Moon), Moon > 15.0 && Moon < 75.0);
	TestTrue(FString::Printf(TEXT("another planet in %.0f s, %.0f s with the boost"), Planet, Quick), Planet > 40.0 && Planet < 130.0 && Quick < 0.6 * Planet);
	TestTrue(TEXT("one frame never crosses what is ahead"), TopSpeed(1.0e6, true) / 20.0 < 1.0e6);

	// Straight when the way is free, around when the world stands between, whatever the start.
	const double R = 1.0e7;
	const FVector Side(0.0, 3.0e8, 0.0);
	TestTrue(TEXT("straight"), FVector::DotProduct(Aim(FVector(2.0e7, 0, 0), FVector(3.8e8, 0, 0), R), FVector::ForwardVector) > 0.9999);
	for (const FVector Goal : { FVector(-3.8e8, 0.0, 0.0), FVector(-3.8e8, 2.0e6, 0.0), FVector(0.0, 3.8e8, 0.0), FVector(-1.5e11, 0.0, 1.0e6) })
	{
		FVector At(1.02e7, 0.0, 0.0);
		double Lowest = UE_BIG_NUMBER;
		int32 Steps = 0;
		for (; Steps < 20000 && FVector::Dist(At, Goal) > 1.0e7; ++Steps)
		{
			const FVector Way = Aim(At, Goal, R);
			if (!Way.IsNormalized()) break;
			At += Way * FMath::Min(FVector::Dist(At, Goal), TopSpeed(FMath::Max(0.0, At.Size() - R), false) / 30.0);
			Lowest = FMath::Min(Lowest, At.Size());
		}
		TestTrue(FString::Printf(TEXT("round the world to %s (lowest %.0f km, %d steps)"), *Goal.ToCompactString(), (Lowest - R) / 1.0e5, Steps), Lowest > R * 1.01 && Steps < 20000);
	}

	double Before = 0.0;
	for (double D = 1.0e6; D < 1.0e14; D *= 1.7)
	{
		const double S = Shown(D);
		if (S <= Before || S > D * 1.000001) AddError(FString::Printf(TEXT("drawn at %g from %g"), S, D));
		Before = S;
	}
	TestEqual(TEXT("near things where they are"), Shown(3.8e8), 3.8e8);
	TestTrue(TEXT("far things within what is drawn well"), Shown(1.0e14) < 5.0e10);

	TestTrue(TEXT("the light of the Earth"), FMath::IsNearlyEqual(Sunlight(1.0, PlanetSystem::Astronomical), 1.0, 0.01));
	TestTrue(TEXT("less light farther, more near, never blinding nor black"), Sunlight(1.0, PlanetSystem::Astronomical * 2.0) < 0.5 && Sunlight(1.0, PlanetSystem::Astronomical * 0.6) > 1.5
		&& Sunlight(1.0, 1.0) < 10.0 && Sunlight(0.1, 1.0e14) > 0.01);
	return true;
}

// No weather without air, and that of each world.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetWorldWeatherTest, "UnrealMCPTest.System.Weather", PlanetNavTests::Flags)
bool FPlanetWorldWeatherTest::RunTest(const FString&)
{
	using PlanetSystem::EKind;
	PlanetWeather::FState Storm;
	Storm.Cloud = 1.f; Storm.Rain = 0.8f; Storm.Snow = 0.4f; Storm.Fog = 0.5f;
	auto On = [&Storm](EKind Kind, double Air) { FPlanetShape W; W.Nature = Kind; W.AirShare = Air; return PlanetWeather::OnWorld(Storm, W); };
	const PlanetWeather::FState Home = On(EKind::Temperate, 1.0), Moon = On(EKind::Moon, 0.0), Desert = On(EKind::Desert, 0.4), Dense = On(EKind::Dense, 3.0), Ice = On(EKind::Ice, 0.4);
	TestTrue(TEXT("home unchanged"), Home.Cloud == 1.f && Home.Rain == 0.8f && Home.Snow == 0.4f && Home.Fog == 0.5f);
	TestTrue(TEXT("nothing without air"), Moon.Cloud == 0.f && Moon.Rain == 0.f && Moon.Snow == 0.f && Moon.Fog == 0.f);
	TestTrue(TEXT("dust but no rain on the desert"), Desert.Rain == 0.f && Desert.Snow == 0.f && Desert.Fog > 0.f);
	TestTrue(TEXT("always overcast under the thick sky"), Dense.Cloud > 0.9f && Dense.Fog > 0.3f && Dense.Rain == 0.f);
	TestTrue(TEXT("snow, never rain, on the ice"), Ice.Rain == 0.f && Ice.Snow > 0.f);

	// The worlds without ground are smooth balls.
	PlanetSystem::FBody Giant;
	Giant.Kind = EKind::GasGiant;
	Giant.Radius = 7.0e7;
	Giant.Seed = 3;
	const FPlanetShape Ball = FPlanetShape::Of(Giant);
	double Most = 0.0;
	FRandomStream Rng(2);
	for (int32 i = 0; i < 300; ++i) Most = FMath::Max(Most, FMath::Abs(Ball.Height(Rng.VRand())));
	TestTrue(FString::Printf(TEXT("a giant has no relief (%.0f cm)"), Most), Most < 1.0);
	return true;
}

#endif
