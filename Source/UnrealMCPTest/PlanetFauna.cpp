#include "PlanetFauna.h"
#include "PlanetHydrology.h"
#include "PlanetRandom.h"

namespace PlanetFauna
{
	namespace
	{
		constexpr uint32 Biomes(EPlanetBiome A) { return BiomeBit(A); }
		constexpr uint32 Biomes(EPlanetBiome A, EPlanetBiome B) { return BiomeBit(A) | BiomeBit(B); }
		template <typename... TMore> constexpr uint32 Biomes(EPlanetBiome A, EPlanetBiome B, TMore... More) { return BiomeBit(A) | Biomes(B, More...); }
		constexpr uint8 Depths(EDepth A) { return DepthBit(A); }
		constexpr uint8 Depths(EDepth A, EDepth B) { return uint8(DepthBit(A) | DepthBit(B)); }

		// Length/wingspan cm, group size, cruise & flee speed cm/s, activity, temperature band C, abundance.
		const FSpecies GSpecies[] = {
			// --- Land, one mammal per emerged biome, insects to mastodons -------------------------------
			{ TEXT("Sand Crab"),        EHabitat::Land, Biomes(EPlanetBiome::Beach),          0, 15.0,  20, 10.0,   40.0,  EActivity::Night, 10.0, 35.0, 0.5f, EBand::Swarm },
			{ TEXT("Camel"),            EHabitat::Land, Biomes(EPlanetBiome::Desert),         0, 300.0,  6, 150.0, 1800.0, EActivity::Day,   -5.0, 48.0, 0.3f, EBand::Herd },
			{ TEXT("Desert Scorpion"),  EHabitat::Land, Biomes(EPlanetBiome::Desert, EPlanetBiome::Volcanic),         0, 10.0,   1, 15.0,    40.0,  EActivity::Night, 20.0, 50.0, 0.35f, EBand::Solitary },
			{ TEXT("Wild Horse"),       EHabitat::Land, Biomes(EPlanetBiome::Grassland),      0, 240.0, 12, 300.0, 1600.0, EActivity::AllDay,-10.0, 35.0, 0.3f, EBand::Herd },
			{ TEXT("Plains Locust"),    EHabitat::Land, Biomes(EPlanetBiome::Grassland, EPlanetBiome::Savanna, EPlanetBiome::Desert), 0, 5.0, 200, 20.0, 150.0, EActivity::Day, 18.0, 40.0, 0.25f, EBand::Swarm },
			{ TEXT("Red Deer"),         EHabitat::Land, Biomes(EPlanetBiome::Forest),         0, 200.0,  8, 200.0, 1700.0, EActivity::Dawn, -15.0, 30.0, 0.3f, EBand::Herd },
			{ TEXT("Mountain Ibex"),    EHabitat::Land, Biomes(EPlanetBiome::Rock),           0, 150.0,  6, 100.0,  900.0,  EActivity::Day,  -20.0, 25.0, 0.3f, EBand::Herd },
			{ TEXT("Snow Hare"),        EHabitat::Land, Biomes(EPlanetBiome::Snow),           0, 50.0,   2, 150.0, 1400.0, EActivity::Dawn, -35.0,  5.0, 0.35f, EBand::Solitary },
			{ TEXT("Marsh Capybara"),   EHabitat::Land, Biomes(EPlanetBiome::Marsh),          0, 110.0,  8,  90.0,  900.0,  EActivity::Dawn,  10.0, 35.0, 0.3f, EBand::Herd },
			{ TEXT("Elephant"),         EHabitat::Land, Biomes(EPlanetBiome::Savanna),        0, 600.0, 12, 180.0, 1100.0, EActivity::AllDay, 15.0, 45.0, 0.2f, EBand::Herd },
			{ TEXT("Wild Yak"),         EHabitat::Land, Biomes(EPlanetBiome::HighPlains),     0, 320.0,  8, 130.0,  900.0,  EActivity::Day,  -30.0, 15.0, 0.3f, EBand::Herd },
			{ TEXT("Tapir"),            EHabitat::Land, Biomes(EPlanetBiome::TropicalForest), 0, 200.0,  2, 100.0,  800.0,  EActivity::Night, 18.0, 32.0, 0.3f, EBand::Solitary },
			{ TEXT("Wild Boar"),        EHabitat::Land, Biomes(EPlanetBiome::MountainForest), 0, 150.0,  6, 120.0, 1100.0, EActivity::Night,  -5.0, 30.0, 0.3f, EBand::Herd },
			{ TEXT("Woolly Mammoth"),   EHabitat::Land, Biomes(EPlanetBiome::Glacier),        0, 550.0, 10, 150.0,  700.0,  EActivity::AllDay,-40.0,  5.0, 0.2f, EBand::Herd },
			{ TEXT("Fire Lizard"),      EHabitat::Land, Biomes(EPlanetBiome::Volcanic),       0, 40.0,   3,  60.0,  300.0,  EActivity::Day,    0.0, 55.0, 0.45f, EBand::Solitary },

			// --- Air, one bird (or swarm) per emerged biome, up to the great raptors --------------------
			{ TEXT("Seagull"),          EHabitat::Air, Biomes(EPlanetBiome::Beach),           0, 45.0,  15, 900.0, 1600.0, EActivity::Day,   -5.0, 35.0, 0.45f, EBand::Flock },
			{ TEXT("Desert Falcon"),    EHabitat::Air, Biomes(EPlanetBiome::Desert),          0, 40.0,   2,1200.0, 2500.0, EActivity::Day,   10.0, 48.0, 0.25f, EBand::Orbit },
			{ TEXT("Skylark"),          EHabitat::Air, Biomes(EPlanetBiome::Grassland),       0, 18.0,  25, 600.0, 1200.0, EActivity::Day,   -5.0, 30.0, 0.4f, EBand::Flock },
			{ TEXT("Forest Owl"),       EHabitat::Air, Biomes(EPlanetBiome::Forest, EPlanetBiome::TropicalForest), 0, 40.0, 1, 500.0, 1300.0, EActivity::Night, -10.0, 32.0, 0.3f, EBand::Solitary },
			{ TEXT("Forest Butterfly"), EHabitat::Air, Biomes(EPlanetBiome::Forest, EPlanetBiome::TropicalForest, EPlanetBiome::Grassland, EPlanetBiome::Rock), 0, 6.0, 40, 100.0, 250.0, EActivity::Day, 10.0, 33.0, 0.3f, EBand::Swarm },
			{ TEXT("Golden Eagle"),     EHabitat::Air, Biomes(EPlanetBiome::Rock),            0, 85.0,   2,1000.0, 2200.0, EActivity::Day,  -20.0, 20.0, 0.2f, EBand::Orbit },
			{ TEXT("Snowy Owl"),        EHabitat::Air, Biomes(EPlanetBiome::Snow, EPlanetBiome::Glacier),            0, 60.0,   1, 700.0, 1500.0, EActivity::Day,  -40.0,  0.0, 0.25f, EBand::Solitary },
			{ TEXT("Marsh Heron"),      EHabitat::Air, Biomes(EPlanetBiome::Marsh),           0, 90.0,   4, 500.0, 1300.0, EActivity::Dawn,   5.0, 35.0, 0.3f, EBand::Vee },
			{ TEXT("Marsh Dragonfly"),  EHabitat::Air, Biomes(EPlanetBiome::Marsh),           0, 8.0,   30, 400.0,  900.0,  EActivity::Day,   15.0, 35.0, 0.35f, EBand::Swarm },
			{ TEXT("Vulture"),          EHabitat::Air, Biomes(EPlanetBiome::Savanna, EPlanetBiome::Desert, EPlanetBiome::Volcanic),         0, 100.0, 10, 800.0, 1800.0, EActivity::Day,   15.0, 45.0, 0.25f, EBand::Orbit },
			{ TEXT("Plateau Condor"),   EHabitat::Air, Biomes(EPlanetBiome::HighPlains),      0, 120.0,  2, 900.0, 2000.0, EActivity::Day,  -10.0, 20.0, 0.2f, EBand::Orbit },
			{ TEXT("Macaw"),            EHabitat::Air, Biomes(EPlanetBiome::TropicalForest),  0, 85.0,   8, 700.0, 1600.0, EActivity::Day,   20.0, 35.0, 0.3f, EBand::Flock },
			{ TEXT("Forest Hawk"),      EHabitat::Air, Biomes(EPlanetBiome::MountainForest),  0, 50.0,   2, 900.0, 2000.0, EActivity::Day,   -5.0, 28.0, 0.25f, EBand::Orbit },
			{ TEXT("Snow Petrel"),      EHabitat::Air, Biomes(EPlanetBiome::Glacier, EPlanetBiome::Snow),         0, 35.0,  20, 850.0, 1700.0, EActivity::AllDay,-45.0, -5.0, 0.3f, EBand::Flock },
			{ TEXT("Ash Swift"),        EHabitat::Air, Biomes(EPlanetBiome::Volcanic),        0, 15.0,  12,1100.0, 2200.0, EActivity::Day,    0.0, 55.0, 0.4f, EBand::Flock },

			// --- Sea, by depth: surface, seabed, trench ---------------------------------------------------
			{ TEXT("Blue Whale"),       EHabitat::Sea, Biomes(EPlanetBiome::Underwater), Depths(EDepth::Surface),                  2500.0,  3, 400.0, 1100.0, EActivity::AllDay, 0.0, 34.0, 0.15f, EBand::Herd },
			{ TEXT("Dolphin"),          EHabitat::Sea, Biomes(EPlanetBiome::Underwater), Depths(EDepth::Surface),                   250.0, 12, 500.0, 1000.0, EActivity::Day,     10.0, 35.0, 0.3f, EBand::Herd },
			{ TEXT("Sea Turtle"),       EHabitat::Sea, Biomes(EPlanetBiome::Underwater), Depths(EDepth::Surface),                   120.0,  1, 150.0,  600.0,  EActivity::AllDay, 18.0, 35.0, 0.3f, EBand::Solitary },
			{ TEXT("Sardine School"),   EHabitat::Sea, Biomes(EPlanetBiome::Underwater), Depths(EDepth::Surface),                    15.0,500, 250.0,  700.0,  EActivity::AllDay,  6.0, 33.0, 0.4f, EBand::School },
			{ TEXT("Great White Shark"),EHabitat::Sea, Biomes(EPlanetBiome::Underwater), Depths(EDepth::Surface, EDepth::Seabed),    500.0,  1, 300.0, 1600.0, EActivity::AllDay, 10.0, 33.0, 0.2f, EBand::Solitary },
			{ TEXT("Deep Sea Crab"),    EHabitat::Sea, Biomes(EPlanetBiome::Underwater), Depths(EDepth::Seabed),                      25.0, 15,  20.0,   60.0,  EActivity::AllDay,  2.0, 10.0, 0.4f, EBand::Swarm },
			{ TEXT("Flatfish"),         EHabitat::Sea, Biomes(EPlanetBiome::Underwater), Depths(EDepth::Seabed),                      40.0,  3,  30.0,  150.0,  EActivity::AllDay,  3.0, 24.0, 0.35f, EBand::Solitary },
			{ TEXT("Deep Squid"),       EHabitat::Sea, Biomes(EPlanetBiome::Underwater, EPlanetBiome::Trench), Depths(EDepth::Seabed, EDepth::Trench), 150.0, 4, 200.0, 900.0, EActivity::AllDay, 1.0, 6.0, 0.25f, EBand::School },
			{ TEXT("Anglerfish"),       EHabitat::Sea, Biomes(EPlanetBiome::Trench),     Depths(EDepth::Trench),                      20.0,  1,  10.0,   40.0,  EActivity::AllDay,  1.0,  4.0, 0.3f, EBand::Solitary },
			{ TEXT("Giant Isopod"),     EHabitat::Sea, Biomes(EPlanetBiome::Trench),     Depths(EDepth::Trench),                      30.0,  1,   5.0,   20.0,  EActivity::AllDay,  1.0,  4.0, 0.3f, EBand::Solitary },

			// --- 2026-12-25 (T274): company for the first ones; new species go at the end, their number seeds their places ---
			{ TEXT("Bison"), EHabitat::Land, Biomes(EPlanetBiome::Grassland, EPlanetBiome::HighPlains), 0, 310.0, 36, 120.0, 1500.0, EActivity::AllDay, -30.0, 32.0, 0.30f, EBand::Herd },
			{ TEXT("Zebra"), EHabitat::Land, Biomes(EPlanetBiome::Savanna), 0, 240.0, 24, 170.0, 1700.0, EActivity::Day, 12.0, 45.0, 0.35f, EBand::Herd },
			{ TEXT("Gazelle"), EHabitat::Land, Biomes(EPlanetBiome::Savanna, EPlanetBiome::Desert), 0, 115.0, 30, 130.0, 2200.0, EActivity::Day, 10.0, 46.0, 0.35f, EBand::Herd },
			{ TEXT("Giraffe"), EHabitat::Land, Biomes(EPlanetBiome::Savanna), 0, 300.0, 7, 130.0, 1400.0, EActivity::Day, 15.0, 42.0, 0.25f, EBand::Herd },
			{ TEXT("Lioness"), EHabitat::Land, Biomes(EPlanetBiome::Savanna), 0, 185.0, 5, 110.0, 1900.0, EActivity::Dawn, 12.0, 42.0, 0.15f, EBand::Herd },
			{ TEXT("Tiger"), EHabitat::Land, Biomes(EPlanetBiome::TropicalForest), 0, 200.0, 1, 110.0, 1700.0, EActivity::Dawn, 15.0, 36.0, 0.20f, EBand::Solitary },
			{ TEXT("Grey Wolf"), EHabitat::Land, Biomes(EPlanetBiome::Forest, EPlanetBiome::MountainForest, EPlanetBiome::Snow, EPlanetBiome::Rock), 0, 140.0, 6, 190.0, 1600.0, EActivity::Dawn, -40.0, 25.0, 0.20f, EBand::Herd },
			{ TEXT("Red Fox"), EHabitat::Land, Biomes(EPlanetBiome::Forest, EPlanetBiome::Grassland, EPlanetBiome::MountainForest), 0, 75.0, 1, 120.0, 1300.0, EActivity::Dawn, -25.0, 30.0, 0.30f, EBand::Solitary },
			{ TEXT("Reindeer"), EHabitat::Land, Biomes(EPlanetBiome::Snow, EPlanetBiome::Glacier), 0, 200.0, 40, 150.0, 1600.0, EActivity::AllDay, -45.0, 8.0, 0.30f, EBand::Herd },
			{ TEXT("Water Buffalo"), EHabitat::Land, Biomes(EPlanetBiome::Marsh), 0, 290.0, 14, 90.0, 1000.0, EActivity::Day, 12.0, 38.0, 0.30f, EBand::Herd },
			{ TEXT("Harbour Seal"), EHabitat::Land, Biomes(EPlanetBiome::Beach), 0, 170.0, 16, 35.0, 140.0, EActivity::AllDay, -35.0, 22.0, 0.40f, EBand::Herd },
			{ TEXT("Emperor Penguin"), EHabitat::Land, Biomes(EPlanetBiome::Glacier), 0, 110.0, 40, 45.0, 180.0, EActivity::AllDay, -50.0, 3.0, 0.35f, EBand::Herd },
			{ TEXT("Starling"), EHabitat::Air, Biomes(EPlanetBiome::Grassland, EPlanetBiome::Forest, EPlanetBiome::HighPlains), 0, 37.0, 200, 950.0, 1900.0, EActivity::Day, -8.0, 32.0, 0.30f, EBand::Flock },
			{ TEXT("Weaver Finch"), EHabitat::Air, Biomes(EPlanetBiome::Savanna, EPlanetBiome::Desert), 0, 18.0, 180, 750.0, 1500.0, EActivity::Day, 12.0, 45.0, 0.35f, EBand::Flock },
			{ TEXT("Alpine Chough"), EHabitat::Air, Biomes(EPlanetBiome::Rock, EPlanetBiome::MountainForest, EPlanetBiome::HighPlains, EPlanetBiome::Volcanic), 0, 75.0, 30, 800.0, 1700.0, EActivity::Day, -20.0, 28.0, 0.35f, EBand::Flock },
			{ TEXT("Wild Goose"), EHabitat::Air, Biomes(EPlanetBiome::Grassland, EPlanetBiome::Marsh, EPlanetBiome::Beach, EPlanetBiome::Forest, EPlanetBiome::Snow), 0, 160.0, 19, 1300.0, 2100.0, EActivity::Day, -20.0, 28.0, 0.30f, EBand::Vee },
			{ TEXT("Flamingo"), EHabitat::Air, Biomes(EPlanetBiome::Marsh, EPlanetBiome::Beach, EPlanetBiome::Savanna), 0, 150.0, 23, 1000.0, 1700.0, EActivity::Day, 12.0, 42.0, 0.25f, EBand::Vee },
			{ TEXT("Honey Bee"), EHabitat::Air, Biomes(EPlanetBiome::Grassland, EPlanetBiome::Forest, EPlanetBiome::MountainForest, EPlanetBiome::Savanna, EPlanetBiome::HighPlains, EPlanetBiome::Rock), 0, 2.5, 80, 250.0, 650.0, EActivity::Day, 10.0, 40.0, 0.40f, EBand::Swarm },
			{ TEXT("Midge"), EHabitat::Air, Biomes(EPlanetBiome::Marsh, EPlanetBiome::TropicalForest, EPlanetBiome::Beach, EPlanetBiome::Volcanic, EPlanetBiome::Snow, EPlanetBiome::Forest), 0, 1.2, 160, 60.0, 150.0, EActivity::AllDay, 3.0, 40.0, 0.35f, EBand::Swarm },
			{ TEXT("Firefly"), EHabitat::Air, Biomes(EPlanetBiome::Forest, EPlanetBiome::TropicalForest, EPlanetBiome::Marsh, EPlanetBiome::Grassland), 0, 2.5, 90, 50.0, 140.0, EActivity::Night, 10.0, 34.0, 0.50f, EBand::Swarm },
			{ TEXT("Bluefin Tuna"), EHabitat::Sea, Biomes(EPlanetBiome::Underwater), Depths(EDepth::Surface), 220.0, 60, 450.0, 1800.0, EActivity::AllDay, 5.0, 31.0, 0.25f, EBand::School },
			{ TEXT("Reef Fish"), EHabitat::Sea, Biomes(EPlanetBiome::Underwater), Depths(EDepth::Surface), 22.0, 160, 90.0, 500.0, EActivity::Day, 19.0, 36.0, 0.55f, EBand::School },
			{ TEXT("Manta Ray"), EHabitat::Sea, Biomes(EPlanetBiome::Underwater), Depths(EDepth::Surface), 420.0, 3, 180.0, 900.0, EActivity::AllDay, 18.0, 34.0, 0.20f, EBand::Herd },
			{ TEXT("Moon Jellyfish"), EHabitat::Sea, Biomes(EPlanetBiome::Underwater), Depths(EDepth::Surface), 35.0, 60, 12.0, 30.0, EActivity::AllDay, 4.0, 33.0, 0.30f, EBand::Swarm },
			{ TEXT("Atlantic Cod"), EHabitat::Sea, Biomes(EPlanetBiome::Underwater), Depths(EDepth::Seabed), 90.0, 60, 90.0, 500.0, EActivity::AllDay, 1.0, 14.0, 0.35f, EBand::School },
			{ TEXT("Lanternfish"), EHabitat::Sea, Biomes(EPlanetBiome::Underwater, EPlanetBiome::Trench), Depths(EDepth::Seabed, EDepth::Trench), 12.0, 300, 70.0, 300.0, EActivity::AllDay, 1.0, 9.0, 0.45f, EBand::School },
		};
	}

	int32 NumSpecies()
	{
		return UE_ARRAY_COUNT(GSpecies);
	}

	const FSpecies& GetSpecies(int32 Index)
	{
		return GSpecies[FMath::Clamp(Index, 0, NumSpecies() - 1)];
	}

	EDepth DepthAt(EPlanetBiome Biome, double HeightCm, double OceanDepthCm)
	{
		if (Biome == EPlanetBiome::Trench) return EDepth::Trench;
		const double BelowSeaLevel = -HeightCm;
		return BelowSeaLevel > 0.6 * FMath::Max(1.0, OceanDepthCm) ? EDepth::Seabed : EDepth::Surface;
	}

	bool CanInhabit(const FSpecies& Species, EPlanetBiome Biome, double TemperatureC, EDepth Depth)
	{
		if ((Species.BiomeMask & BiomeBit(Biome)) == 0) return false;
		if (TemperatureC < Species.MinTemperatureC || TemperatureC > Species.MaxTemperatureC) return false;
		if (Species.Medium == EHabitat::Sea)
		{
			return (Species.DepthMask & DepthBit(Depth)) != 0;
		}
		return true;
	}

	namespace
	{
		/** Stable pseudo-random value in [0,1), the same for a given (Seed, CellId, SpeciesIndex) everywhere. */
		float Hash01(int32 Seed, int64 CellId, int32 SpeciesIndex)
		{
			const uint64 UCell = uint64(CellId);
			uint32 H = uint32(Seed) * 747796405u + 2891336453u;
			H ^= uint32(UCell) * 2654435761u;
			H ^= uint32(UCell >> 32) * 1597334677u;
			H ^= uint32(SpeciesIndex) * 668265263u;
			H ^= H >> 15; H *= 0x85ebca6bu;
			H ^= H >> 13; H *= 0xc2b2ae35u;
			H ^= H >> 16;
			return float(H) / float(MAX_uint32);
		}
	}

	void SpeciesInCell(int32 Seed, int64 CellId, EPlanetBiome Biome, double TemperatureC, EDepth Depth, TArray<int32>& OutSpeciesIndices)
	{
		OutSpeciesIndices.Reset();
		for (int32 i = 0; i < NumSpecies(); ++i)
		{
			const FSpecies& S = GetSpecies(i);
			if (!CanInhabit(S, Biome, TemperatureC, Depth)) continue;
			if (Hash01(Seed, CellId, i) < S.Abundance)
			{
				OutSpeciesIndices.Add(i);
			}
		}
	}

	namespace
	{
		/** The way of a group: a wobbly closed curve around its home, travelled at a near constant pace. */
		struct FWay
		{
			double R = 1.0, A2 = 0.12, A3 = 0.06, P2 = 0.0, P3 = 0.0, Turn = 1.0, Start = 0.0;

			FWay(double Radius, FRandomStream& Rng) : R(Radius)
			{
				P2 = Rng.FRand() * 2.0 * PI;
				P3 = Rng.FRand() * 2.0 * PI;
				Turn = Rng.FRand() < 0.5f ? -1.0 : 1.0;
				Start = Rng.FRand() * 2.0 * PI * R;
			}
			FVector2D At(double S) const
			{
				const double T = S / R;
				// Slower round the bulges, faster round the hollows: feet keep their pace.
				const double F = T - A2 * 0.5 * FMath::Sin(2.0 * T + P2) - A3 / 3.0 * FMath::Sin(3.0 * T + P3);
				const double Q = R * (1.0 + A2 * FMath::Cos(2.0 * F + P2) + A3 * FMath::Cos(3.0 * F + P3));
				return FVector2D(FMath::Cos(F), Turn * FMath::Sin(F)) * Q;
			}
			FVector2D Heading(double S) const { return (At(S + R * 0.01) - At(S - R * 0.01)).GetSafeNormal(); }
		};

		/** Points spread evenly in a ball, irregular to the eye: m-th of N, in the unit ball. */
		FVector InBall(int32 m, int32 N)
		{
			const double Z = 1.0 - 2.0 * FMath::Frac((m + 0.5) * 0.7548776662), A = 2.0 * PI * FMath::Frac((m + 0.5) * 0.5698402910);
			const double Q = FMath::Pow((m + 0.5) / N, 1.0 / 3.0), H = FMath::Sqrt(FMath::Max(0.0, 1.0 - Z * Z));
			return FVector(FMath::Cos(A) * H, FMath::Sin(A) * H, Z) * Q;
		}

		int32 Members(const FSpecies& S) { return ShownCount(S, BandLimit(S.Band)); }

		/** Size of the group itself: radius of a herd's patch, of a school's ball, of a swarm's cloud. */
		double Extent(const FSpecies& S)
		{
			const double N = Members(S);
			switch (S.Band)
			{
			case EBand::Herd: return N < 2.0 ? 0.0 : 0.53 * 1.9 * S.SizeCm * FMath::Sqrt(N);
			case EBand::School: return 0.62 * 1.7 * S.SizeCm * FMath::Pow(N, 1.0 / 3.0);
			case EBand::Flock: return 0.62 * (2.2 * S.SizeCm + 60.0) * FMath::Pow(N, 1.0 / 3.0);
			case EBand::Vee: return 0.8 * S.SizeCm * N;
			case EBand::Swarm: return FMath::Max(60.0, 8.0 * S.SizeCm) * FMath::Pow(N, 1.0 / 3.0);
			default: return 0.0;
			}
		}

		double WayRadius(const FSpecies& S)
		{
			const double Pace = FMath::Clamp(S.CruiseSpeedCms * 25.0, 2500.0, 12000.0);
			switch (S.Band)
			{
			case EBand::Orbit: return FMath::Max(2500.0, S.SizeCm * 40.0);
			case EBand::Swarm: return 2.0 * Extent(S);
			// Wide enough for those inside the bend not to mark time.
			default: return FMath::Max(Pace, 4.0 * Extent(S));
			}
		}
	}

	bool TravelsAsOne(EBand Band)
	{
		return Band == EBand::School || Band == EBand::Flock || Band == EBand::Vee;
	}

	int32 BandLimit(EBand Band)
	{
		return Band == EBand::School ? 300 : Band == EBand::Flock || Band == EBand::Swarm ? 200 : 40;
	}

	double GroupReach(const FSpecies& Species)
	{
		// The way swings out to 1.18 radius; a loner's own way is also set 0.35 aside.
		return WayRadius(Species) * (Species.Band == EBand::Solitary ? 1.55 : 1.45) + Extent(Species) * 2.6;
	}

	double GroupHalfHeight(const FSpecies& Species)
	{
		return Species.Band == EBand::School ? Extent(Species) * 1.1 + 0.3 * Species.SizeCm : 0.0;
	}

	bool IsAwake(const FSpecies& Species, double SunHeight)
	{
		switch (Species.Activity)
		{
		case EActivity::Day: return SunHeight > -0.03;
		case EActivity::Night: return SunHeight < 0.03;
		default: return true;
		}
	}

	FVector MemberOffset(const FSpecies& Species, int32 GroupSeed, int32 Member, double TimeSeconds)
	{
		const EBand Band = Species.Band;
		const double Size = Species.SizeCm, Cruise = Species.CruiseSpeedCms, T = TimeSeconds;
		const int32 N = FMath::Max(Members(Species), Member + 1);
		const double E = Extent(Species), Radius = WayRadius(Species);
		FRandomStream Own(PlanetRandom::Numbered(Member, GroupSeed));
		Own.FRand();
		const double H1 = Own.FRand() * 2.0 * PI, H2 = Own.FRand() * 2.0 * PI, H3 = Own.FRand() * 2.0 * PI;

		if (Band == EBand::Solitary)
		{
			FWay Way(Radius, Own);
			const double Home = 0.35 * Radius;
			const FVector2D P = Way.At(Way.Start + Cruise * T) + FVector2D(FMath::Cos(H1), FMath::Sin(H1)) * Home;
			return FVector(P, Species.Medium == EHabitat::Land ? 0.0 : 0.02 * Radius * FMath::Sin(T * Cruise / Radius * 2.3 + H2));
		}

		FRandomStream Shared(GroupSeed);
		Shared.FRand();
		const FWay Way(Radius, Shared);
		const double G1 = Shared.FRand() * 2.0 * PI, G2 = Shared.FRand() * 2.0 * PI;

		if (Band == EBand::Orbit)
		{
			// Birds of one thermal all turn the same way, each at its own distance.
			const double Q = Radius * (0.7 + 0.6 * (Member + 0.5) / N);
			const double A = Cruise * T / Q + H1;
			return FVector(FMath::Cos(A) * Q, Way.Turn * FMath::Sin(A) * Q, 0.25 * Radius * FMath::Sin(T * Cruise / Radius * 0.21 + H2));
		}
		if (Band == EBand::Swarm)
		{
			const double Slow = Cruise * 0.1 / Radius * T + G1;
			const FVector Place = InBall(Member, N) * E * 0.7;
			const double Amplitude = E * 0.3, W = 0.75 * Cruise / Amplitude;
			const FVector P = FVector(FMath::Cos(Slow), FMath::Sin(Slow), 0.0) * Radius + Place
				+ FVector(FMath::Sin(W * T + H1), FMath::Sin(1.31 * W * T + H2), 0.5 * FMath::Sin(1.73 * W * T + H3)) * Amplitude;
			// Those who walk or crawl keep to the surface under them.
			return FVector(P.X, P.Y, BodyPlanOf(Species) == EBodyPlan::Crawler ? 0.0 : P.Z * 0.5);
		}

		// The others follow the group's way: Back behind its head, Side across it, Up above it.
		double Back = 0.0, Side = 0.0, Up = 0.0;
		if (Band == EBand::Herd)
		{
			const double Q = E * FMath::Sqrt((Member + 0.5) / N), A = Member * 2.399963;
			Back = 1.35 * Q * FMath::Cos(A) + 0.25 * Size * FMath::Sin(H1);
			Side = 0.75 * Q * FMath::Sin(A) + 0.25 * Size * FMath::Sin(H2);
			// Each one dawdles, then catches up.
			const double Dawdle = 0.45 * Size, W = FMath::Min(0.4, 0.2 * Cruise / Dawdle);
			Back += Dawdle * FMath::Sin(W * T + H3);
			Side += 0.3 * Dawdle * FMath::Sin(0.7 * W * T + H1);
			if (Species.Medium != EHabitat::Land) Up = 0.4 * Size * FMath::Sin(0.6 * W * T + H2);
		}
		else if (Band == EBand::Vee)
		{
			const int32 Rank = (Member + 1) / 2;
			Back = Rank * 1.35 * Size;
			Side = (Member % 2 ? 1.0 : -1.0) * Rank * 0.95 * Size;
			Back += 0.15 * Size * FMath::Sin(0.31 * T + H1);
			Side += 0.15 * Size * FMath::Sin(0.23 * T + H2);
			Up = 0.15 * Size * FMath::Sin(0.27 * T + H3) + 0.02 * Radius * FMath::Sin((Way.Start + Cruise * T - Back) / Radius * 3.0 + G1);
		}
		else
		{
			const bool bFlock = Band == EBand::Flock;
			const FVector P = InBall(Member, N) * E;
			Back = P.X * (bFlock ? 1.5 : 1.8);
			// Swells, thins and twists; what happens at the head reaches the tail later.
			const double Late = T - Back / FMath::Max(1.0, Cruise);
			const double Breath = 1.0 + (bFlock ? 0.35 : 0.22) * FMath::Sin(0.23 * Late + G1) + 0.12 * FMath::Sin(0.41 * Late + G2);
			const double Twist = 0.8 * FMath::Sin(0.17 * Late + G2) + 0.5 * Back / E;
			const double Y = P.Y * Breath, Z = P.Z * (bFlock ? 0.55 : 0.65) / Breath;
			Side = Y * FMath::Cos(Twist) - Z * FMath::Sin(Twist) + 0.2 * Size * FMath::Sin(0.9 * T + H1);
			Up = (Y * FMath::Sin(Twist) + Z * FMath::Cos(Twist)) * 0.8 + 0.2 * Size * FMath::Sin(0.8 * T + H2);
			if (bFlock) Up += 0.05 * Radius * FMath::Sin((Way.Start + Cruise * T - Back) / Radius * 3.0 + G1);
		}
		const double S = Way.Start + Cruise * T - Back;
		const FVector2D F = Way.Heading(S);
		return FVector(Way.At(S) + FVector2D(-F.Y, F.X) * Side, Up);
	}

	double Aside(double X, double Y, double Room, int8& Side)
	{
		const double Share = Room > 1.0 ? 1.0 - FMath::SmoothStep(Room, 3.0 * Room, FMath::Abs(X)) : 0.0;
		if (Share <= 0.0)
		{
			Side = 0;
			return Y;
		}
		if (Side == 0) Side = Y < 0.0 ? -1 : 1;
		const double Away = Side * Y;
		if (Away >= 3.0 * Room) return Y;
		const double Round = Room + FMath::Max(0.0, Away) * (2.0 / 3.0);
		return Side * FMath::Lerp(Away, Round, Share);
	}

	FQuat FacingAlong(const FVector& Dir, const FVector& Ahead, const FVector& Fallback, double Rise)
	{
		FVector Forward = (Ahead - Dir) - Dir * FVector::DotProduct(Ahead - Dir, Dir);
		// A step seen from the centre of a large planet is far under the engine's tolerance: it would read as standing still.
		if (!Forward.Normalize(FPlanetHydrology::Tiny)) Forward = Fallback;
		return FRotationMatrix::MakeFromXZ(Forward + Dir * Rise, Dir).ToQuat();
	}

	EBodyPlan BodyPlanOf(const FSpecies& Species)
	{
		const FString Name(Species.Name);
		switch (Species.Medium)
		{
		case EHabitat::Air: return EBodyPlan::Flier;
		case EHabitat::Sea: return Name.Contains(TEXT("Crab")) || Name.Contains(TEXT("Isopod")) ? EBodyPlan::Crawler : EBodyPlan::Swimmer;
		default: return Species.SizeCm < 60.0 ? EBodyPlan::Crawler : EBodyPlan::Quadruped;
		}
	}

	double CarryHeight(const FSpecies& Species, double Ground, double Water, double U)
	{
		U = FMath::Clamp(U, 0.0, 1.0);
		switch (BodyPlanOf(Species))
		{
		case EBodyPlan::Flier:
			// Insects stay over the plants, birds keep well clear of the trees.
			return Species.SizeCm < 20.0 ? Ground + 80.0 + 300.0 * U : Ground + FMath::Max(1500.0, Species.SizeCm * 20.0) * (1.0 + U);
		case EBodyPlan::Swimmer:
		{
			// Flatfish lie on the sand.
			if (FCString::Strstr(Species.Name, TEXT("Flatfish"))) return Ground + Species.SizeCm * 0.12;
			double Top = Water - FMath::Max(60.0, Species.SizeCm * 0.5);
			double Bottom = Ground + FMath::Max(50.0, Species.SizeCm * 0.5);
			// Over the deep, those of the surface keep to the light and those of the bottom keep to it.
			if (Species.DepthMask & DepthBit(EDepth::Surface)) Bottom = FMath::Max(Bottom, Top - 3000.0 - 2.0 * Species.SizeCm);
			else Top = FMath::Min(Top, Bottom + 1500.0 + 2.0 * Species.SizeCm);
			// Too shallow for its size: midway in the water.
			return Top < Bottom ? 0.5 * (Ground + Water) : FMath::Lerp(Bottom, Top, 0.2 + 0.6 * U);
		}
		case EBodyPlan::Crawler:
			return Ground;
		default:
			return Ground;
		}
	}

	double WaterTemperature(double SurfaceC, double DepthCm, double OceanDepthCm)
	{
		return FMath::Lerp(3.0, SurfaceC, FMath::Exp(-FMath::Max(0.0, DepthCm) / FMath::Max(3000.0, 0.15 * OceanDepthCm)));
	}

	double LeastDepth(const FSpecies& Species)
	{
		return Species.SizeCm < 200.0 ? FMath::Min(100.0, Species.SizeCm) : Species.SizeCm;
	}

	int32 ShownCount(const FSpecies& Species, int32 Cap)
	{
		return FMath::Clamp(Species.GroupSize, 1, FMath::Max(1, Cap));
	}

	double WingRate(const FSpecies& Species)
	{
		return FMath::Clamp(25.0 / FMath::Sqrt(FMath::Max(1.0, Species.SizeCm)), 1.5, 12.0);
	}

	double BeatRate(const FSpecies& Species)
	{
		if (BodyPlanOf(Species) == EBodyPlan::Flier) return WingRate(Species);
		// A stride covers about seven tenths of a body length, as does a stroke of the tail.
		return FMath::Clamp(Species.CruiseSpeedCms / (0.7 * FMath::Max(1.0, Species.SizeCm)), 0.15, 5.0);
	}

	double GlideShare(const FSpecies& Species)
	{
		if (BodyPlanOf(Species) != EBodyPlan::Flier || Species.SizeCm < 30.0) return 0.0;
		return FMath::GetMappedRangeValueClamped(FVector2D(30.0, 85.0), FVector2D(0.4, 0.95), Species.SizeCm);
	}
}
