#include "Misc/AutomationTest.h"
#include "PlanetFauna.h"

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

// Every emerged biome has at least one land walker and one flier, from insects to mastodons.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFaunaBiomeCoverageTest, "CodexMCPTest.Fauna.BiomeCoverage", FaunaTestFlags)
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
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFaunaMediumMatchesHabitatTest, "CodexMCPTest.Fauna.MediumMatchesHabitat", FaunaTestFlags)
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
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFaunaPlausibleTraitsTest, "CodexMCPTest.Fauna.PlausibleTraits", FaunaTestFlags)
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
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFaunaDepthTest, "CodexMCPTest.Fauna.MarineDepth", FaunaTestFlags)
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
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFaunaDeterminismTest, "CodexMCPTest.Fauna.Determinism", FaunaTestFlags)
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
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFaunaGroupMovementTest, "CodexMCPTest.Fauna.GroupMovesAroundCentre", FaunaTestFlags)
bool FPlanetFaunaGroupMovementTest::RunTest(const FString&)
{
	for (int32 i = 0; i < NumSpecies(); ++i)
	{
		const FSpecies& S = GetSpecies(i);
		// 1.1x covers the extra bob fliers and swimmers add on top of their orbit radius.
		const double MaxRadius = S.SizeCm * 4.0 * FMath::Sqrt(double(FMath::Max(1, S.GroupSize))) * 1.1;

		const FVector A0 = MemberOffset(S, 42, 0, 0.0);
		const FVector A1 = MemberOffset(S, 42, 0, 0.0);
		if (!TestTrue(FString::Printf(TEXT("%s offset is deterministic"), S.Name), A0.Equals(A1, KINDA_SMALL_NUMBER))) return false;
		if (!TestTrue(FString::Printf(TEXT("%s stays within its group's radius"), S.Name), A0.Size() <= MaxRadius)) return false;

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

#endif
