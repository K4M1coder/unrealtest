#include "Misc/AutomationTest.h"
#include "PlanetFauna.h"
#include "PlanetFaunaModel.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace PlanetFauna;

namespace
{
	constexpr auto FaunaTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	bool IsEmergedBiome(EPlanetBiome Biome)
	{
		return Biome != EPlanetBiome::Underwater && Biome != EPlanetBiome::Trench && Biome != EPlanetBiome::Count;
	}
}

// An animal whose way crosses the player goes round them, without a jump and without turning on the spot.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFaunaAsideTest, "UnrealMCPTest.Fauna.GoesRoundThePlayer", FaunaTestFlags)
bool FPlanetFaunaAsideTest::RunTest(const FString&)
{
	const double Room = 700.0;
	for (double Y0 = -2500.0; Y0 <= 2500.0; Y0 += 62.5)
	{
		int8 Side = 0;
		double Nearest = 1.0e9, Steepest = 0.0, Last = Y0;
		for (double X = -4000.0; X <= 4000.0; X += 10.0)
		{
			// Its own way wavers across the player: the side it chose holds.
			const double Y = Y0 + 60.0 * FMath::Sin(X * 0.004);
			const double Now = Aside(X, Y, Room, Side);
			Nearest = FMath::Min(Nearest, FMath::Sqrt(X * X + Now * Now));
			if (X > -4000.0) Steepest = FMath::Max(Steepest, FMath::Abs(Now - Last) / 10.0);
			Last = Now;
		}
		if (!TestTrue(FString::Printf(TEXT("way at %.0f: nearest %.0f"), Y0, Nearest), Nearest > Room - 1.0)) return false;
		if (!TestTrue(FString::Printf(TEXT("way at %.0f: steepest %.2f"), Y0, Steepest), Steepest < 1.2)) return false;
		if (!TestTrue(TEXT("back on its way after"), Side == 0)) return false;
	}
	int8 One = 0, Two = 0;
	TestTrue(TEXT("two side by side stay side by side"), Aside(0.0, 200.0, Room, Two) - Aside(0.0, 50.0, Room, One) > 90.0);
	int8 None = 0;
	TestEqual(TEXT("nobody in the way"), Aside(0.0, 50.0, 0.0, None), 50.0);
	return true;
}

// Every emerged biome has at least one land walker and one flier, from insects to mastodons.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFaunaBiomeCoverageTest, "UnrealMCPTest.Fauna.BiomeCoverage", FaunaTestFlags)
bool FPlanetFaunaBiomeCoverageTest::RunTest(const FString&)
{
	for (int32 B = 0; B < int32(EPlanetBiome::Count); ++B)
	{
		const EPlanetBiome Biome = EPlanetBiome(B);
		if (!IsEmergedBiome(Biome)) continue;

		bool bHasLand = false, bHasAir = false;
		for (int32 i = 0; i < NumSpecies(); ++i)
		{
			const FSpecies& S = GetSpecies(i);
			if ((S.BiomeMask & BiomeBit(Biome)) == 0) continue;
			bHasLand |= S.Medium == EHabitat::Land;
			bHasAir |= S.Medium == EHabitat::Air;
		}
		if (!TestTrue(FString::Printf(TEXT("%s has a land species"), FPlanetShape::BiomeName(Biome)), bHasLand)) return false;
		if (!TestTrue(FString::Printf(TEXT("%s has a flying species"), FPlanetShape::BiomeName(Biome)), bHasAir)) return false;
	}
	return true;
}

// No fish wander onto dry land, no land mammal swims the open sea: medium and habitat always agree.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFaunaMediumMatchesHabitatTest, "UnrealMCPTest.Fauna.MediumMatchesHabitat", FaunaTestFlags)
bool FPlanetFaunaMediumMatchesHabitatTest::RunTest(const FString&)
{
	for (int32 i = 0; i < NumSpecies(); ++i)
	{
		const FSpecies& S = GetSpecies(i);
		const bool bTouchesWater = (S.BiomeMask & (BiomeBit(EPlanetBiome::Underwater) | BiomeBit(EPlanetBiome::Trench))) != 0;
		bool bTouchesLand = false;
		for (int32 B = 0; B < int32(EPlanetBiome::Count); ++B)
		{
			if (IsEmergedBiome(EPlanetBiome(B)) && (S.BiomeMask & BiomeBit(EPlanetBiome(B))) != 0) bTouchesLand = true;
		}
		if (S.Medium == EHabitat::Sea)
		{
			if (!TestFalse(FString::Printf(TEXT("%s (sea) never lives on land"), S.Name), bTouchesLand)) return false;
			if (!TestTrue(FString::Printf(TEXT("%s (sea) lives in the water"), S.Name), bTouchesWater)) return false;
			if (!TestTrue(FString::Printf(TEXT("%s (sea) has a depth"), S.Name), S.DepthMask != 0)) return false;
		}
		else
		{
			if (!TestFalse(FString::Printf(TEXT("%s (%s) never lives in open water"), S.Name, S.Medium == EHabitat::Land ? TEXT("land") : TEXT("air")), bTouchesWater)) return false;
			if (!TestTrue(FString::Printf(TEXT("%s lives somewhere"), S.Name), bTouchesLand)) return false;
		}
	}
	return true;
}

// Sizes, groups and speeds stay in a plausible range, and fleeing never trails a calm cruise.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFaunaPlausibleTraitsTest, "UnrealMCPTest.Fauna.PlausibleTraits", FaunaTestFlags)
bool FPlanetFaunaPlausibleTraitsTest::RunTest(const FString&)
{
	for (int32 i = 0; i < NumSpecies(); ++i)
	{
		const FSpecies& S = GetSpecies(i);
		if (!TestTrue(FString::Printf(TEXT("%s has a positive size"), S.Name), S.SizeCm > 0.0)) return false;
		if (!TestTrue(FString::Printf(TEXT("%s is no bigger than a blue whale"), S.Name), S.SizeCm <= 3000.0)) return false;
		if (!TestTrue(FString::Printf(TEXT("%s has at least one individual per group"), S.Name), S.GroupSize >= 1)) return false;
		if (!TestTrue(FString::Printf(TEXT("%s has a positive cruise speed"), S.Name), S.CruiseSpeedCms > 0.0)) return false;
		if (!TestTrue(FString::Printf(TEXT("%s flees at least as fast as it cruises"), S.Name), S.FleeSpeedCms >= S.CruiseSpeedCms)) return false;
		if (!TestTrue(FString::Printf(TEXT("%s has a sane temperature band"), S.Name), S.MinTemperatureC <= S.MaxTemperatureC)) return false;
		if (!TestTrue(FString::Printf(TEXT("%s has an abundance within 0..1"), S.Name), S.Abundance >= 0.f && S.Abundance <= 1.f)) return false;
	}
	return true;
}

// Marine species respect their depth: a trench dweller never turns up at the surface, and vice versa.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFaunaDepthTest, "UnrealMCPTest.Fauna.MarineDepth", FaunaTestFlags)
bool FPlanetFaunaDepthTest::RunTest(const FString&)
{
	for (int32 i = 0; i < NumSpecies(); ++i)
	{
		const FSpecies& S = GetSpecies(i);
		if (S.Medium != EHabitat::Sea) continue;
		// A temperature safely inside the species' own band, so only the depth mask is on trial below.
		const double MidTemperature = 0.5 * (S.MinTemperatureC + S.MaxTemperatureC);
		const EPlanetBiome WetBiome = (S.BiomeMask & BiomeBit(EPlanetBiome::Trench)) != 0 ? EPlanetBiome::Trench : EPlanetBiome::Underwater;
		for (EDepth D : { EDepth::Surface, EDepth::Seabed, EDepth::Trench })
		{
			const bool bAt = (S.DepthMask & DepthBit(D)) != 0;
			const bool bCan = CanInhabit(S, WetBiome, MidTemperature, D);
			if (!TestEqual(FString::Printf(TEXT("%s depth agrees with its mask"), S.Name), bAt, bCan)) return false;
		}
	}

	// DepthAt classifies the water column the same way everywhere for the same inputs.
	TestTrue(TEXT("trench biome is always Trench depth"), DepthAt(EPlanetBiome::Trench, -50000.0, 6000.0) == EDepth::Trench);
	TestTrue(TEXT("just below sea level is the surface"), DepthAt(EPlanetBiome::Underwater, -50.0, 6000.0) == EDepth::Surface);
	TestTrue(TEXT("deep in the ocean is the seabed"), DepthAt(EPlanetBiome::Underwater, -5900.0, 6000.0) == EDepth::Seabed);
	return true;
}

// Same seed and cell always answer the same way; different seeds eventually disagree.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFaunaDeterminismTest, "UnrealMCPTest.Fauna.Determinism", FaunaTestFlags)
bool FPlanetFaunaDeterminismTest::RunTest(const FString&)
{
	TArray<int32> A, B, Other;
	int32 Differences = 0;
	for (int64 Cell = 0; Cell < 200; ++Cell)
	{
		SpeciesInCell(1337, Cell, EPlanetBiome::Grassland, 18.0, EDepth::Surface, A);
		SpeciesInCell(1337, Cell, EPlanetBiome::Grassland, 18.0, EDepth::Surface, B);
		if (!TestTrue(TEXT("same seed and cell give the same species"), A == B)) return false;

		SpeciesInCell(99, Cell, EPlanetBiome::Grassland, 18.0, EDepth::Surface, Other);
		Differences += (A == Other) ? 0 : 1;
	}
	TestTrue(TEXT("another seed picks a different mix somewhere"), Differences > 0);

	// Species outside their habitat never appear, whatever the seed.
	for (int64 Cell = 0; Cell < 50; ++Cell)
	{
		SpeciesInCell(7, Cell, EPlanetBiome::Underwater, 15.0, EDepth::Surface, A);
		for (const int32 Index : A)
		{
			if (!TestTrue(TEXT("only sea species appear underwater"), GetSpecies(Index).Medium == EHabitat::Sea)) return false;
		}
	}
	return true;
}

// A group member orbits its centre within a bounded radius and moves: no drift, no frozen individuals.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFaunaGroupMovementTest, "UnrealMCPTest.Fauna.GroupMovesAroundCentre", FaunaTestFlags)
bool FPlanetFaunaGroupMovementTest::RunTest(const FString&)
{
	for (int32 i = 0; i < NumSpecies(); ++i)
	{
		const FSpecies& S = GetSpecies(i);
		const double MaxRadius = GroupReach(S);

		const FVector A0 = MemberOffset(S, 42, 0, 0.0);
		const FVector A1 = MemberOffset(S, 42, 0, 0.0);
		if (!TestTrue(FString::Printf(TEXT("%s offset is deterministic"), S.Name), A0.Equals(A1, KINDA_SMALL_NUMBER))) return false;
		if (!TestTrue(FString::Printf(TEXT("%s stays within its group's radius"), S.Name), FVector2D(A0).Size() <= MaxRadius)) return false;

		const FVector Later = MemberOffset(S, 42, 0, 5.0);
		if (!TestFalse(FString::Printf(TEXT("%s moves over time"), S.Name), Later.Equals(A0, 1.0))) return false;

		if (S.GroupSize > 1)
		{
			const FVector Peer = MemberOffset(S, 42, 1, 0.0);
			if (!TestFalse(FString::Printf(TEXT("%s members do not all stack on the centre"), S.Name), Peer.Equals(A0, 1.0))) return false;
		}
	}
	return true;
}

namespace
{
	const FSpecies& Named(const TCHAR* Name)
	{
		for (int32 i = 0; i < NumSpecies(); ++i)
		{
			if (FCString::Strcmp(GetSpecies(i).Name, Name) == 0) return GetSpecies(i);
		}
		return GetSpecies(0);
	}
}

// Each species is drawn with a body plan that fits it.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFaunaBodyPlanTest, "UnrealMCPTest.Fauna.BodyPlan", FaunaTestFlags)
bool FPlanetFaunaBodyPlanTest::RunTest(const FString&)
{
	TestTrue(TEXT("horse walks on four legs"), BodyPlanOf(Named(TEXT("Wild Horse"))) == EBodyPlan::Quadruped);
	TestTrue(TEXT("crab crawls"), BodyPlanOf(Named(TEXT("Sand Crab"))) == EBodyPlan::Crawler);
	TestTrue(TEXT("sea crab crawls"), BodyPlanOf(Named(TEXT("Deep Sea Crab"))) == EBodyPlan::Crawler);
	TestTrue(TEXT("eagle flies"), BodyPlanOf(Named(TEXT("Golden Eagle"))) == EBodyPlan::Flier);
	TestTrue(TEXT("butterfly flies"), BodyPlanOf(Named(TEXT("Forest Butterfly"))) == EBodyPlan::Flier);
	TestTrue(TEXT("dolphin swims"), BodyPlanOf(Named(TEXT("Dolphin"))) == EBodyPlan::Swimmer);
	return true;
}

// Animals stay in their medium: walkers on the ground, fliers above it, swimmers between the sea floor and the surface.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFaunaCarryHeightTest, "UnrealMCPTest.Fauna.CarryHeight", FaunaTestFlags)
bool FPlanetFaunaCarryHeightTest::RunTest(const FString&)
{
	TestEqual(TEXT("horse on the ground"), CarryHeight(Named(TEXT("Wild Horse")), 1200.0, 0.0, 0.5), 1200.0);
	const double Eagle = CarryHeight(Named(TEXT("Golden Eagle")), 1200.0, 0.0, 0.5);
	TestTrue(TEXT("eagle well above the ground"), Eagle > 1200.0 + 1500.0);
	const double Butterfly = CarryHeight(Named(TEXT("Forest Butterfly")), 1200.0, 0.0, 0.5);
	TestTrue(TEXT("butterfly low over the plants"), Butterfly > 1250.0 && Butterfly < 1600.0);
	for (double U : { 0.0, 0.5, 1.0 })
	{
		const double Dolphin = CarryHeight(Named(TEXT("Dolphin")), -900.0, 0.0, U);
		TestTrue(TEXT("dolphin under the surface"), Dolphin < -50.0);
		TestTrue(TEXT("dolphin above the floor"), Dolphin > -900.0);
	}
	const double Crab = CarryHeight(Named(TEXT("Deep Sea Crab")), -3000.0, 0.0, 0.5);
	TestTrue(TEXT("crab on the sea floor"), Crab >= -3000.0 && Crab < -2900.0);
	TestTrue(TEXT("a whale over the abyss stays near the surface"), CarryHeight(Named(TEXT("Blue Whale")), -400000.0, 0.0, 0.0) > -12000.0);
	TestTrue(TEXT("an anglerfish stays near the bottom"), CarryHeight(Named(TEXT("Anglerfish")), -400000.0, 0.0, 1.0) < -396000.0);
	TestTrue(TEXT("cold in the deep"), WaterTemperature(28.0, 400000.0, 500000.0) < 4.0 && WaterTemperature(28.0, 0.0, 500000.0) == 28.0);
	TestTrue(TEXT("no whale in five metres of water"), LeastDepth(Named(TEXT("Blue Whale"))) > 2000.0);
	TestTrue(TEXT("sardines come inshore"), LeastDepth(Named(TEXT("Sardine School"))) < 50.0);
	// A lake: the surface is the lake's, not the sea's.
	TestTrue(TEXT("swimmer under a lake surface"), CarryHeight(Named(TEXT("Dolphin")), 5000.0, 5600.0, 1.0) < 5600.0);
	return true;
}

// A school of five hundred is drawn with at most the cap, and a solitary animal with one.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFaunaShownCountTest, "UnrealMCPTest.Fauna.ShownCount", FaunaTestFlags)
bool FPlanetFaunaShownCountTest::RunTest(const FString&)
{
	TestEqual(TEXT("sardines capped"), ShownCount(Named(TEXT("Sardine School")), 40), 40);
	TestEqual(TEXT("owl alone"), ShownCount(Named(TEXT("Forest Owl")), 40), 1);
	TestEqual(TEXT("horses all shown"), ShownCount(Named(TEXT("Wild Horse")), 40), 12);
	return true;
}

// Wings beat within a fixed angle, small fliers faster than big ones.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFaunaWingTest, "UnrealMCPTest.Fauna.Wing", FaunaTestFlags)
bool FPlanetFaunaWingTest::RunTest(const FString&)
{
	TestTrue(TEXT("a lark never glides"), GlideShare(Named(TEXT("Skylark"))) == 0.0);
	TestTrue(TEXT("a condor mostly glides"), GlideShare(Named(TEXT("Plateau Condor"))) > 0.9);
	TestTrue(TEXT("a hare steps faster than an elephant"), BeatRate(Named(TEXT("Snow Hare"))) > 4.0 * BeatRate(Named(TEXT("Elephant"))));
	TestTrue(TEXT("small fliers beat faster"), WingRate(Named(TEXT("Forest Butterfly"))) > WingRate(Named(TEXT("Golden Eagle"))));
	return true;
}

// Every species has a whole skin: closed, one body length long, feet on the ground, with sane motion data.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFaunaModelTest, "UnrealMCPTest.Fauna.Model", FaunaTestFlags)
bool FPlanetFaunaModelTest::RunTest(const FString&)
{
	for (int32 s = 0; s < NumSpecies(); ++s)
	{
		const FString Name(GetSpecies(s).Name);
		const PlanetSkin::FMesh M = PlanetFaunaModel::Build(s, 1.f / 50.f);
		TestTrue(Name + TEXT(" has a skin"), M.Triangles.Num() > 600);
		FBox3f Box(ForceInit);
		int32 Wrong = 0, Moving = 0;
		for (const PlanetSkin::FVertex& V : M.Vertices)
		{
			Box += V.Position;
			const bool bSane = !V.Position.ContainsNaN() && V.Normal.IsNormalized() && FMath::IsFinite(V.Weight.X) && V.Weight.X >= 0.f && V.Weight.X <= 1.f;
			Wrong += bSane ? 0 : 1;
			Moving += V.Weight.X > 0.01f ? 1 : 0;
		}
		TestEqual(Name + TEXT(": bad vertices"), Wrong, 0);
		TestTrue(Name + TEXT(" moves"), Moving > M.Vertices.Num() / 50);
		const EBodyPlan Plan = BodyPlanOf(GetSpecies(s));
		// Penguins and jellyfish stand: their size is their height.
		const double Long = Plan == EBodyPlan::Flier ? Box.GetSize().Y : FMath::Max(Box.GetSize().X, Box.GetSize().Z > 0.95f && Box.GetSize().X < 0.75f ? Box.GetSize().Z : 0.f);
		TestTrue(FString::Printf(TEXT("%s: length %.2f"), *Name, Long), Long > 0.6 && Long < 1.35);
		if (Plan == EBodyPlan::Quadruped || Plan == EBodyPlan::Crawler)
		{
			TestTrue(FString::Printf(TEXT("%s: feet at %.3f"), *Name, Box.Min.Z), FMath::Abs(Box.Min.Z) < 0.03);
		}
		// Closed: every edge is walked as often one way as the other.
		TMap<uint64, int32> Edges;
		for (int32 t = 0; t < M.Triangles.Num(); ++t)
		{
			const uint32 A = M.Triangles[t], B = M.Triangles[t - t % 3 + (t + 1) % 3];
			Edges.FindOrAdd((uint64(FMath::Min(A, B)) << 32) | FMath::Max(A, B)) += A < B ? 1 : -1;
		}
		int32 Open = 0;
		for (const TPair<uint64, int32>& E : Edges) Open += E.Value != 0 ? 1 : 0;
		TestEqual(Name + TEXT(": open edges"), Open, 0);
	}
	return true;
}

// Life everywhere: on every land at least two that walk and two birds, insects wherever it is not frozen all year, a school at every depth.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFaunaCoverageTest, "UnrealMCPTest.Fauna.LifeInEveryBiome", FaunaTestFlags)
bool FPlanetFaunaCoverageTest::RunTest(const FString&)
{
	for (int32 B = 0; B < int32(EPlanetBiome::Count); ++B)
	{
		if (!IsEmergedBiome(EPlanetBiome(B))) continue;
		int32 Walkers = 0, Birds = 0, Insects = 0;
		for (int32 i = 0; i < NumSpecies(); ++i)
		{
			const FSpecies& S = GetSpecies(i);
			if ((S.BiomeMask & BiomeBit(EPlanetBiome(B))) == 0) continue;
			const bool bInsect = S.SizeCm < 9.0 && S.Band == EBand::Swarm;
			Insects += bInsect ? 1 : 0;
			Walkers += !bInsect && S.Medium == EHabitat::Land ? 1 : 0;
			Birds += !bInsect && S.Medium == EHabitat::Air ? 1 : 0;
		}
		TestTrue(FString::Printf(TEXT("biome %d: %d on the ground"), B, Walkers), Walkers >= 2);
		TestTrue(FString::Printf(TEXT("biome %d: %d in the air"), B, Birds), Birds >= 2);
		if (EPlanetBiome(B) != EPlanetBiome::Glacier) TestTrue(FString::Printf(TEXT("biome %d: %d insects"), B, Insects), Insects >= 1);
	}
	for (EDepth D : { EDepth::Surface, EDepth::Seabed, EDepth::Trench })
	{
		int32 Schools = 0;
		for (int32 i = 0; i < NumSpecies(); ++i) Schools += GetSpecies(i).Band == EBand::School && (GetSpecies(i).DepthMask & DepthBit(D)) ? 1 : 0;
		TestTrue(FString::Printf(TEXT("depth %d: %d schools"), int32(D), Schools), Schools >= 1);
	}
	return true;
}

// Herds, schools, flocks and files of geese look the same way and stay together; nobody jumps, stops dead or outruns its flight.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFaunaBandTest, "UnrealMCPTest.Fauna.GroupsTravelTogether", FaunaTestFlags)
bool FPlanetFaunaBandTest::RunTest(const FString&)
{
	for (int32 i = 0; i < NumSpecies(); ++i)
	{
		const FSpecies& S = GetSpecies(i);
		const int32 Count = ShownCount(S, BandLimit(S.Band));
		const bool bTogether = S.Band == EBand::Herd || TravelsAsOne(S.Band);
		double Fastest = 0.0, Slowest = 1.0e9, Farthest = 0.0, Turn = 0.0, Aligned = 1.0, Closest = 1.0e9;
		for (const double T : { 3.0, 71.0, 640.0, 5000.0 })
		{
			TArray<FVector> At;
			FVector2D Mean = FVector2D::ZeroVector;
			TArray<FVector2D> Ways;
			for (int32 m = 0; m < Count; ++m)
			{
				const FVector A = MemberOffset(S, 4242, m, T), B = MemberOffset(S, 4242, m, T + 0.1), C = MemberOffset(S, 4242, m, T + 0.2);
				const double Speed = FVector::Dist(A, B) / 0.1;
				Fastest = FMath::Max(Fastest, Speed);
				Slowest = FMath::Min(Slowest, Speed);
				Farthest = FMath::Max(Farthest, FVector2D(A).Size());
				const FVector2D V1 = FVector2D(B - A).GetSafeNormal(), V2 = FVector2D(C - B).GetSafeNormal();
				Turn = FMath::Max(Turn, FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector2D::DotProduct(V1, V2), -1.0, 1.0))));
				Mean += V1;
				Ways.Add(V1);
				At.Add(A);
			}
			if (bTogether && Count > 1)
			{
				// Neighbours, not head and tail: the way bends.
				for (int32 m = 0; m < Count; ++m)
				{
					double Near = 1.0e18;
					int32 Who = m;
					for (int32 n = 0; n < Count; ++n) if (n != m && FVector::DistSquared(At[m], At[n]) < Near) { Near = FVector::DistSquared(At[m], At[n]); Who = n; }
					Closest = FMath::Min(Closest, FMath::Sqrt(Near));
					Aligned = FMath::Min(Aligned, FVector2D::DotProduct(Ways[m], Ways[Who]));
				}
				Mean /= Count;
				TestTrue(FString::Printf(TEXT("%s go the same way: %.2f"), S.Name, Mean.Size()), Mean.Size() > 0.8);
			}
		}
		TestTrue(FString::Printf(TEXT("%s: %.0f cm/s at most, flees at %.0f"), S.Name, Fastest, S.FleeSpeedCms), Fastest <= S.FleeSpeedCms * 1.05);
		TestTrue(FString::Printf(TEXT("%s within reach: %.0f of %.0f"), S.Name, Farthest, GroupReach(S)), Farthest <= GroupReach(S));
		if (S.Band == EBand::Swarm) continue;
		TestTrue(FString::Printf(TEXT("%s: %.0f cm/s at least, cruises at %.0f"), S.Name, Slowest, S.CruiseSpeedCms), Slowest >= S.CruiseSpeedCms * 0.3);
		TestTrue(FString::Printf(TEXT("%s turns %.1f degrees in a tenth of a second"), S.Name, Turn), Turn < 9.0);
		if (!bTogether || Count < 2) continue;
		TestTrue(FString::Printf(TEXT("%s: neighbours aligned, %.2f"), S.Name, Aligned), Aligned > 0.7);
		TestTrue(FString::Printf(TEXT("%s: neighbours %.0f cm apart, %.0f long"), S.Name, Closest, S.SizeCm), Closest > S.SizeCm * 0.3);
	}
	TestTrue(TEXT("fireflies at night only"), IsAwake(Named(TEXT("Firefly")), -0.3) && !IsAwake(Named(TEXT("Firefly")), 0.4));
	TestTrue(TEXT("bees by day only"), IsAwake(Named(TEXT("Honey Bee")), 0.4) && !IsAwake(Named(TEXT("Honey Bee")), -0.3));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFaunaFacingTest, "UnrealMCPTest.Fauna.WalksNoseFirst", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetFaunaFacingTest::RunTest(const FString&)
{
	using namespace PlanetFauna;
	// At the real sizes two places a step apart are almost the same direction: an animal that then keeps a fixed
	// heading walks sideways or backwards. From the Moon to the largest planet of the menu.
	const FVector Home = FVector(0.3, -0.5, 0.81).GetSafeNormal();
	const FQuat Climbing = FacingAlong(FVector::UpVector, FVector(1.0e-6, 0.0, 1.0).GetSafeNormal(), FVector::RightVector, 0.5);
	TestTrue(TEXT("nose up where the ground climbs"), FMath::IsNearlyEqual(Climbing.GetForwardVector().Z / Climbing.GetForwardVector().X, 0.5, 1.0e-3)
		&& Climbing.GetUpVector().Z > 0.85);
	FVector East, North;
	Home.FindBestAxisVectors(East, North);
	for (const double Radius : { 1.737e6, 1.0e7, 1.0e9 })
	{
		double Worst = 1.0;
		FString Who;
		for (int32 s = 0; s < NumSpecies(); ++s)
		{
			for (double T = 0.0; T < 400.0; T += 16.7)
			{
				auto At = [&](double Time)
				{
					const FVector Off = MemberOffset(GetSpecies(s), 77, 2, Time);
					return (Home + (East * Off.X + North * Off.Y) / Radius).GetSafeNormal();
				};
				const FVector Steps = MemberOffset(GetSpecies(s), 77, 2, T + 0.2) - MemberOffset(GetSpecies(s), 77, 2, T);
				const FVector Way = (East * Steps.X + North * Steps.Y) / FVector2D(Steps).Size();
				const FQuat Facing = FacingAlong(At(T), At(T + 0.2), East);
				const double Along = FVector::DotProduct(Facing.GetForwardVector(), Way);
				if (Along < Worst) { Worst = Along; Who = GetSpecies(s).Name; }
				if (FVector::DotProduct(Facing.GetUpVector(), At(T)) < 0.999) AddError(TEXT("not upright"));
			}
		}
		TestTrue(FString::Printf(TEXT("radius %.0f km, nose along the way: worst %.3f (%s)"), Radius / 1.0e5, Worst, *Who), Worst > 0.98);
	}
	return true;
}

#endif
