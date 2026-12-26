// What the generator makes, watched from one version to the next (T280), and its relief held against the laws measured on real
// worlds (T282, docs/specs/echelle-cosmique-evaluation.md).
#include "Misc/AutomationTest.h"
#include "Misc/Crc.h"
#include "PlanetGalaxy.h"
#include "PlanetShape.h"
#include "PlanetSystem.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PlanetFingerprint
{
	constexpr auto Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	/** Whole numbers only: the last bits of a double may change with the compiler, a centimetre does not. */
	void Add(uint32& Print, double Value, double Step)
	{
		const int64 Whole = FMath::RoundToInt64(Value / Step);
		Print = FCrc::MemCrc32(&Whole, sizeof(Whole), Print);
	}

	FPlanetShape Home()
	{
		FPlanetShape Shape;
		Shape.Init(1337, 10000000.0, 150000.0, 45000.0);
		return Shape;
	}

	/** Share of the climb kept from one distance to the next: 1 for a smooth slope, 0 for loose noise (Hurst's exponent). */
	double Roughness(const FPlanetShape& Shape, double Near, double Far, bool bLand)
	{
		auto Climb = [&](double Step)
		{
			FRandomStream Rng(5);
			double Sum = 0.0;
			int32 Count = 0;
			for (int32 i = 0; i < 6000; ++i)
			{
				const FVector Dir = Rng.GetUnitVector(), Side = FVector::CrossProduct(Dir, Rng.GetUnitVector()).GetSafeNormal(1.0e-12);
				const double A = Shape.RawHeight(Dir), B = Shape.RawHeight((Dir + Side * (Step / Shape.Radius)).GetSafeNormal(1.0e-12));
				if (bLand && (A < 0.0 || B < 0.0)) continue;
				Sum += FMath::Square(A - B);
				++Count;
			}
			return Sum / FMath::Max(Count, 1);
		};
		return 0.5 * FMath::Loge(Climb(Far) / Climb(Near)) / FMath::Loge(Far / Near);
	}
}

// A changed print is not a fault by itself: when the change is wanted, the new value goes here with a line in the changelog.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFingerprintTest, "UnrealMCPTest.Planet.Fingerprint", PlanetFingerprint::Flags)
bool FPlanetFingerprintTest::RunTest(const FString&)
{
	using namespace PlanetFingerprint;
	const FPlanetShape Shape = Home();
	uint32 Relief = 0, Life = 0, Worlds = 0, Stars = 0;
	FRandomStream Rng(280);
	for (int32 i = 0; i < 4000; ++i)
	{
		const FVector Dir = Rng.GetUnitVector();
		const double H = Shape.Height(Dir);
		Add(Relief, H, 1.0);
		const FLinearColor W = Shape.Weights(Dir, H, 1.0);
		Add(Life, double(Shape.Biome(Dir, H, W)), 1.0);
	}
	const PlanetSystem::FSystem System = PlanetSystem::FSystem::MakeHome(1337, 10000000.0);
	for (int32 i = 0; i < System.Bodies.Num(); ++i)
	{
		const FVector At = System.At(i, 1000.0);
		Add(Worlds, System.Bodies[i].Radius, 100.0);
		for (int32 Axis = 0; Axis < 3; ++Axis) Add(Worlds, At[Axis], 1.0e5);
	}
	for (const PlanetGalaxy::FStar& Star : PlanetGalaxy::Sky(1337, PlanetGalaxy::HomeCell(1337), 12, 500))
	{
		Add(Stars, double(Star.Seed), 1.0);
		Add(Stars, Star.Mass, 1.0e-4);
	}
	TestEqual(FString::Printf(TEXT("relief (now 0x%08Xu)"), Relief), Relief, 0x56087860u);
	TestEqual(FString::Printf(TEXT("biomes (now 0x%08Xu)"), Life), Life, 0x636C8425u);
	TestEqual(FString::Printf(TEXT("worlds of the home star (now 0x%08Xu)"), Worlds), Worlds, 0xDE2BA91Cu);
	TestEqual(FString::Printf(TEXT("stars of the home sky (now 0x%08Xu)"), Stars), Stars, 0xB3CB75A2u);
	return true;
}

// Measured, then held within what is seen on real worlds: it says where the relief is off, it does not change it.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetLawsTest, "UnrealMCPTest.Planet.Laws", PlanetFingerprint::Flags)
bool FPlanetLawsTest::RunTest(const FString&)
{
	using namespace PlanetFingerprint;
	const FPlanetShape Shape = Home();
	FRandomStream Rng(282);
	constexpr int32 Many = 40000, Slots = 24;
	int32 Land = 0, Count[Slots] = {};
	double Low = 0.0, High = 0.0, OnLand = 0.0, AtSea = 0.0;
	for (int32 i = 0; i < Many; ++i)
	{
		const double H = Shape.RawHeight(Rng.GetUnitVector()) / 100.0;
		Low = FMath::Min(Low, H);
		High = FMath::Max(High, H);
		Land += H > 0.0;
		(H > 0.0 ? OnLand : AtSea) += H;
		++Count[FMath::Clamp(FMath::FloorToInt32((H + 500.0) / 50.0), 0, Slots - 1)];
	}
	FString Table;
	for (int32 i = 0; i < Slots; ++i) Table += FString::Printf(TEXT(" %d:%.1f"), i * 50 - 500, 100.0 * Count[i] / Many);
	AddInfo(FString::Printf(TEXT("LAWS land %.1f %%, mean land %.0f m, mean sea %.0f m, from %.0f to %.0f m; share per 50 m:%s"), 100.0 * Land / Many,
		OnLand / FMath::Max(Land, 1), AtSea / FMath::Max(Many - Land, 1), Low, High, *Table));
	const double Steps[] = { 1000.0, 10000.0, 100000.0, 1000000.0 };
	for (int32 i = 0; i < 3; ++i)
	{
		AddInfo(FString::Printf(TEXT("LAWS roughness on land from %.0f to %.0f m: %.2f"), Steps[i] / 100.0, Steps[i + 1] / 100.0, Roughness(Shape, Steps[i], Steps[i + 1], true)));
	}
	const PlanetSystem::FSystem System = PlanetSystem::FSystem::MakeHome(1337, 10000000.0);
	const PlanetSystem::FBody* Moon = System.Bodies.FindByPredicate([&](const PlanetSystem::FBody& B) { return B.Kind == PlanetSystem::EKind::Moon && B.Parent == System.Home; });
	if (!TestNotNull(TEXT("a moon"), Moon)) return false;
	const FPlanetShape Bare = FPlanetShape::Of(*Moon);
	AddInfo(FString::Printf(TEXT("LAWS roughness of the moon from 20 to 200 m: %.2f, to 2000 m: %.2f"), Roughness(Bare, 2000.0, 20000.0, false), Roughness(Bare, 20000.0, 200000.0, false)));
	TestTrue(TEXT("land and sea both"), Land > Many / 10 && Land < Many * 9 / 10);
	return true;
}

#endif
