#include "PlanetFauna.h"
#include "PlanetHydrology.h"

namespace PlanetFauna
{
	namespace
	{
		constexpr uint32 Biomes(EPlanetBiome A) { return BiomeBit(A); }
		constexpr uint32 Biomes(EPlanetBiome A, EPlanetBiome B) { return BiomeBit(A) | BiomeBit(B); }
		constexpr uint8 Depths(EDepth A) { return DepthBit(A); }
		constexpr uint8 Depths(EDepth A, EDepth B) { return uint8(DepthBit(A) | DepthBit(B)); }

		// Length/wingspan cm, group size, cruise & flee speed cm/s, activity, temperature band C, abundance.
		const FSpecies GSpecies[] = {
			// --- Land, one mammal per emerged biome, insects to mastodons -------------------------------
			{ TEXT("Sand Crab"),        EHabitat::Land, Biomes(EPlanetBiome::Beach),          0, 15.0,  20, 10.0,   40.0,  EActivity::Night, 10.0, 35.0, 0.5f },
			{ TEXT("Camel"),            EHabitat::Land, Biomes(EPlanetBiome::Desert),         0, 300.0,  6, 150.0, 1800.0, EActivity::Day,   -5.0, 48.0, 0.3f },
			{ TEXT("Desert Scorpion"),  EHabitat::Land, Biomes(EPlanetBiome::Desert),         0, 10.0,   1, 15.0,    40.0,  EActivity::Night, 20.0, 50.0, 0.35f },
			{ TEXT("Wild Horse"),       EHabitat::Land, Biomes(EPlanetBiome::Grassland),      0, 240.0, 12, 300.0, 1600.0, EActivity::AllDay,-10.0, 35.0, 0.3f },
			{ TEXT("Plains Locust"),    EHabitat::Land, Biomes(EPlanetBiome::Grassland, EPlanetBiome::Savanna), 0, 5.0, 200, 20.0, 150.0, EActivity::Day, 18.0, 40.0, 0.25f },
			{ TEXT("Red Deer"),         EHabitat::Land, Biomes(EPlanetBiome::Forest),         0, 200.0,  8, 200.0, 1700.0, EActivity::Dawn, -15.0, 30.0, 0.3f },
			{ TEXT("Mountain Ibex"),    EHabitat::Land, Biomes(EPlanetBiome::Rock),           0, 150.0,  6, 100.0,  900.0,  EActivity::Day,  -20.0, 25.0, 0.3f },
			{ TEXT("Snow Hare"),        EHabitat::Land, Biomes(EPlanetBiome::Snow),           0, 50.0,   2, 150.0, 1400.0, EActivity::Dawn, -35.0,  5.0, 0.35f },
			{ TEXT("Marsh Capybara"),   EHabitat::Land, Biomes(EPlanetBiome::Marsh),          0, 110.0,  8,  90.0,  900.0,  EActivity::Dawn,  10.0, 35.0, 0.3f },
			{ TEXT("Elephant"),         EHabitat::Land, Biomes(EPlanetBiome::Savanna),        0, 600.0, 12, 180.0, 1100.0, EActivity::AllDay, 15.0, 45.0, 0.2f },
			{ TEXT("Wild Yak"),         EHabitat::Land, Biomes(EPlanetBiome::HighPlains),     0, 320.0,  8, 130.0,  900.0,  EActivity::Day,  -30.0, 15.0, 0.3f },
			{ TEXT("Tapir"),            EHabitat::Land, Biomes(EPlanetBiome::TropicalForest), 0, 200.0,  2, 100.0,  800.0,  EActivity::Night, 18.0, 32.0, 0.3f },
			{ TEXT("Wild Boar"),        EHabitat::Land, Biomes(EPlanetBiome::MountainForest), 0, 150.0,  6, 120.0, 1100.0, EActivity::Night,  -5.0, 30.0, 0.3f },
			{ TEXT("Woolly Mammoth"),   EHabitat::Land, Biomes(EPlanetBiome::Glacier),        0, 550.0, 10, 150.0,  700.0,  EActivity::AllDay,-40.0,  5.0, 0.2f },
			{ TEXT("Fire Lizard"),      EHabitat::Land, Biomes(EPlanetBiome::Volcanic),       0, 40.0,   3,  60.0,  300.0,  EActivity::Day,    0.0, 55.0, 0.45f },

			// --- Air, one bird (or swarm) per emerged biome, up to the great raptors --------------------
			{ TEXT("Seagull"),          EHabitat::Air, Biomes(EPlanetBiome::Beach),           0, 45.0,  15, 900.0, 1600.0, EActivity::Day,   -5.0, 35.0, 0.45f },
			{ TEXT("Desert Falcon"),    EHabitat::Air, Biomes(EPlanetBiome::Desert),          0, 40.0,   2,1200.0, 2500.0, EActivity::Day,   10.0, 48.0, 0.25f },
			{ TEXT("Skylark"),          EHabitat::Air, Biomes(EPlanetBiome::Grassland),       0, 18.0,  25, 600.0, 1200.0, EActivity::Day,   -5.0, 30.0, 0.4f },
			{ TEXT("Forest Owl"),       EHabitat::Air, Biomes(EPlanetBiome::Forest, EPlanetBiome::TropicalForest), 0, 40.0, 1, 500.0, 1300.0, EActivity::Night, -10.0, 32.0, 0.3f },
			{ TEXT("Forest Butterfly"), EHabitat::Air, Biomes(EPlanetBiome::Forest, EPlanetBiome::TropicalForest), 0, 6.0, 40, 100.0, 250.0, EActivity::Day, 10.0, 33.0, 0.3f },
			{ TEXT("Golden Eagle"),     EHabitat::Air, Biomes(EPlanetBiome::Rock),            0, 85.0,   2,1000.0, 2200.0, EActivity::Day,  -20.0, 20.0, 0.2f },
			{ TEXT("Snowy Owl"),        EHabitat::Air, Biomes(EPlanetBiome::Snow),            0, 60.0,   1, 700.0, 1500.0, EActivity::Day,  -40.0,  0.0, 0.25f },
			{ TEXT("Marsh Heron"),      EHabitat::Air, Biomes(EPlanetBiome::Marsh),           0, 90.0,   4, 500.0, 1300.0, EActivity::Dawn,   5.0, 35.0, 0.3f },
			{ TEXT("Marsh Dragonfly"),  EHabitat::Air, Biomes(EPlanetBiome::Marsh),           0, 8.0,   30, 400.0,  900.0,  EActivity::Day,   15.0, 35.0, 0.35f },
			{ TEXT("Vulture"),          EHabitat::Air, Biomes(EPlanetBiome::Savanna),         0, 100.0, 10, 800.0, 1800.0, EActivity::Day,   15.0, 45.0, 0.25f },
			{ TEXT("Plateau Condor"),   EHabitat::Air, Biomes(EPlanetBiome::HighPlains),      0, 120.0,  2, 900.0, 2000.0, EActivity::Day,  -10.0, 20.0, 0.2f },
			{ TEXT("Macaw"),            EHabitat::Air, Biomes(EPlanetBiome::TropicalForest),  0, 85.0,   8, 700.0, 1600.0, EActivity::Day,   20.0, 35.0, 0.3f },
			{ TEXT("Forest Hawk"),      EHabitat::Air, Biomes(EPlanetBiome::MountainForest),  0, 50.0,   2, 900.0, 2000.0, EActivity::Day,   -5.0, 28.0, 0.25f },
			{ TEXT("Snow Petrel"),      EHabitat::Air, Biomes(EPlanetBiome::Glacier),         0, 35.0,  20, 850.0, 1700.0, EActivity::AllDay,-45.0, -5.0, 0.3f },
			{ TEXT("Ash Swift"),        EHabitat::Air, Biomes(EPlanetBiome::Volcanic),        0, 15.0,  12,1100.0, 2200.0, EActivity::Day,    0.0, 55.0, 0.4f },

			// --- Sea, by depth: surface, seabed, trench ---------------------------------------------------
			{ TEXT("Blue Whale"),       EHabitat::Sea, Biomes(EPlanetBiome::Underwater), Depths(EDepth::Surface),                  2500.0,  3, 400.0, 1100.0, EActivity::AllDay, 0.0, 34.0, 0.15f },
			{ TEXT("Dolphin"),          EHabitat::Sea, Biomes(EPlanetBiome::Underwater), Depths(EDepth::Surface),                   250.0, 12, 500.0, 1000.0, EActivity::Day,     10.0, 35.0, 0.3f },
			{ TEXT("Sea Turtle"),       EHabitat::Sea, Biomes(EPlanetBiome::Underwater), Depths(EDepth::Surface),                   120.0,  1, 150.0,  600.0,  EActivity::AllDay, 18.0, 35.0, 0.3f },
			{ TEXT("Sardine School"),   EHabitat::Sea, Biomes(EPlanetBiome::Underwater), Depths(EDepth::Surface),                    15.0,500, 250.0,  700.0,  EActivity::AllDay,  6.0, 33.0, 0.4f },
			{ TEXT("Great White Shark"),EHabitat::Sea, Biomes(EPlanetBiome::Underwater), Depths(EDepth::Surface, EDepth::Seabed),    500.0,  1, 300.0, 1600.0, EActivity::AllDay, 10.0, 33.0, 0.2f },
			{ TEXT("Deep Sea Crab"),    EHabitat::Sea, Biomes(EPlanetBiome::Underwater), Depths(EDepth::Seabed),                      25.0, 15,  20.0,   60.0,  EActivity::AllDay,  2.0, 10.0, 0.4f },
			{ TEXT("Flatfish"),         EHabitat::Sea, Biomes(EPlanetBiome::Underwater), Depths(EDepth::Seabed),                      40.0,  3,  30.0,  150.0,  EActivity::AllDay,  3.0, 24.0, 0.35f },
			{ TEXT("Deep Squid"),       EHabitat::Sea, Biomes(EPlanetBiome::Underwater, EPlanetBiome::Trench), Depths(EDepth::Seabed, EDepth::Trench), 150.0, 4, 200.0, 900.0, EActivity::AllDay, 1.0, 6.0, 0.25f },
			{ TEXT("Anglerfish"),       EHabitat::Sea, Biomes(EPlanetBiome::Trench),     Depths(EDepth::Trench),                      20.0,  1,  10.0,   40.0,  EActivity::AllDay,  1.0,  4.0, 0.3f },
			{ TEXT("Giant Isopod"),     EHabitat::Sea, Biomes(EPlanetBiome::Trench),     Depths(EDepth::Trench),                      30.0,  1,   5.0,   20.0,  EActivity::AllDay,  1.0,  4.0, 0.3f },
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

	FVector MemberOffset(const FSpecies& Species, int32 GroupSeed, int32 Member, double TimeSeconds)
	{
		FRandomStream Rng(Member * 92821 + GroupSeed);
		const double Radius = Species.SizeCm * (1.5 + 2.5 * Rng.FRand()) * FMath::Sqrt(double(FMath::Max(1, Species.GroupSize)));
		const double Own = 0.6 + 0.8 * Rng.FRand();
		const double Phase = Rng.FRand() * 2.0 * PI;
		const double AngularSpeed = Species.CruiseSpeedCms * Own / FMath::Max(1.0, Radius);
		const double Angle = TimeSeconds * AngularSpeed + Phase;
		// Fliers and swimmers bob up and down over their orbit; ground animals keep to the surface they walk on.
		const double Bob = Species.Medium == EHabitat::Land ? 0.0 : Radius * 0.3 * FMath::Sin(Angle * 1.3 + Phase);
		return FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, Bob);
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
