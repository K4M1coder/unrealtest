#include "PlanetWetness.h"

namespace PlanetWetness
{
	namespace
	{
		struct FMatterRates
		{
			double Soak;  // seconds of downpour from bone dry to full
			double Dry;   // seconds from full to bone dry on a mild, still, overcast day
			float Hold;   // most that rain alone leaves on it
		};
		// Ground, foliage, cloth, hard.
		constexpr FMatterRates Rates[] = { { 150.0, 600.0, 1.f }, { 40.0, 150.0, 0.8f }, { 75.0, 300.0, 0.9f }, { 20.0, 90.0, 0.7f } };

		/** Seconds of steady snowfall for a full cover, and of thaw at 9 degrees to lose it. */
		constexpr double CoverSeconds = 120.0;
		constexpr double ThawSeconds = 60.0;
	}

	ELevel Level(float Water, bool bSubmerged)
	{
		if (bSubmerged) return ELevel::Drowned;
		constexpr float Floors[] = { 0.06f, 0.2f, 0.4f, 0.6f, 0.75f, 0.9f };
		int32 Index = 0;
		while (Index < UE_ARRAY_COUNT(Floors) && Water >= Floors[Index]) ++Index;
		return ELevel(Index);
	}

	const TCHAR* LevelName(ELevel Level)
	{
		static const TCHAR* Names[] = { TEXT("parched"), TEXT("dry"), TEXT("damp"), TEXT("humid"), TEXT("wet"),
			TEXT("soaked"), TEXT("waterlogged"), TEXT("drowned") };
		return Names[int32(Level)];
	}

	FSurface Step(const FSurface& Before, EMatter Matter, const FExposure& Exposure, double Dt)
	{
		if (Exposure.bSubmerged) return { 1.f, 0.f };

		const FMatterRates& Rate = Rates[int32(Matter)];
		FSurface After = Before;

		if (Exposure.TemperatureC <= 1.0)
		{
			After.Snow = FMath::Min(1.f, After.Snow + float(Exposure.Snow * (1.f - Exposure.Shelter) * Dt / CoverSeconds));
		}
		else
		{
			const float Melt = FMath::Min(After.Snow, float((Exposure.TemperatureC - 1.0) / 8.0 * Dt / ThawSeconds));
			After.Snow -= Melt;
			After.Water = FMath::Min(1.f, After.Water + Melt * 0.6f);
		}

		// Each supply keeps its own level: the harder it rains, the higher. Below it the surface soaks, above it
		// it dries, through every state.
		const bool bRain = Exposure.Rain > 0.05f;
		const float Kept = bRain ? FMath::Max(Exposure.Baseline, Rate.Hold * (0.4f + 0.6f * Exposure.Rain)) : Exposure.Baseline;
		if (After.Water < Kept)
		{
			const double Gain = bRain ? Exposure.Rain * Dt / Rate.Soak : Dt / Rate.Dry;
			After.Water = FMath::Min(Kept, After.Water + float(Gain));
		}
		else if (After.Water > Kept && After.Snow < 0.3f)
		{
			const double Warmth = FMath::Clamp((Exposure.TemperatureC + 10.0) / 30.0, 0.0, 2.0);
			const double Air = (1.0 + Exposure.Sun) * (1.0 + Exposure.WindCmS / 600.0);
			After.Water = FMath::Max(Kept, After.Water - float(Warmth * Air * Dt / Rate.Dry));
		}
		return After;
	}

	float Thrown(float Before, double TurnedRad, float Falling, double Dt)
	{
		constexpr double Still = 0.02;   // the tremor of a parked suspension
		if (FMath::Abs(TurnedRad) > Still) return FMath::Min(1.f, Before + float(FMath::Abs(TurnedRad) / (2.0 * UE_DOUBLE_PI)));
		return FMath::Max(0.f, Before - float(FMath::Clamp(Falling, 0.f, 1.f) * Dt / 120.0));
	}

	FBody StepBody(const FBody& Before, EMatter Matter, const FExposure& Exposure, float ImmersedCm, float HeightCm,
		double Dt)
	{
		FBody After = Before;
		FExposure Sky = Exposure;
		Sky.bSubmerged = ImmersedCm >= HeightCm;
		After.Top = Step(Before.Top, Matter, Sky, Dt);
		if (ImmersedCm > 0.f)
		{
			After.LineCm = FMath::Min(HeightCm, FMath::Max(After.LineCm, ImmersedCm));
			After.Low = { 1.f, 0.f };
		}
		else if (After.LineCm > 0.f)
		{
			// Out of the water the low part lives under the same sky; once it looks like the rest, forget the line.
			After.Low = Step(After.Low, Matter, Exposure, Dt);
			const bool bDried = Level(After.Low.Water, false) <= FMath::Max(ELevel::Dry, Level(After.Top.Water, false));
			if (bDried && After.Top.Snow - After.Low.Snow < 0.02f) After.LineCm = 0.f;
		}
		return After;
	}

	float ShoreBaseline(const FPlanetClimate& Climate, EPlanetBiome Biome, double HeightCm)
	{
		const double Bank = 1.0 - FMath::Clamp((HeightCm - 20.0) / 100.0, 0.0, 1.0);
		const float Base = GroundBaseline(Climate, Biome);
		return FMath::Lerp(Base, FMath::Max(Base, 0.8f), float(Bank));
	}

	float GroundBaseline(const FPlanetClimate& Climate, EPlanetBiome Biome)
	{
		switch (Biome)
		{
		case EPlanetBiome::Underwater:
		case EPlanetBiome::Trench: return 1.f;
		case EPlanetBiome::Marsh: return 0.93f;
		case EPlanetBiome::Beach: return 0.45f;
		case EPlanetBiome::Snow:
		case EPlanetBiome::Glacier: return 0.3f;
		default: return float(0.02 + 0.5 * FMath::Square(FMath::Clamp(Climate.Moisture, 0.0, 1.0)));
		}
	}
}

PlanetWetness::EFilm PlanetWetness::FilmOn(EMatter Matter, FName Mesh, bool bHair, bool bCopies)
{
	// Copies are the rain, the snow and what drifts around the body, not the body; the film cannot be drawn on them.
	if (bHair || bCopies) return EFilm::None;
	// The names MetaHuman gives the meshes that are bare skin.
	const bool bSkin = Matter == EMatter::Cloth && (Mesh == TEXT("Face") || Mesh == TEXT("Body"));
	return bSkin ? EFilm::Skin : EFilm::Full;
}

namespace PlanetSnow
{
	EStage StageOf(float Cover)
	{
		if (Cover < 0.02f) return EStage::Clear;
		if (Cover < 0.25f) return EStage::Dusting;
		if (Cover < 0.55f) return EStage::Patches;
		if (Cover < 0.85f) return EStage::Blanket;
		return EStage::Deep;
	}

	namespace
	{
		float Smooth(float A, float B, float X) { const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f); return T * T * (3.f - 2.f * T); }

		/** Share of the cover a face can keep: flat is 1, a wall only clings once the snow is deep. */
		float Lean(float Cover, float Up)
		{
			const float Cling = 0.35f * Smooth(0.85f, 1.f, Cover);
			return FMath::Max(Smooth(0.1f, 0.9f, Up), Up > -0.2f ? Cling : 0.f);
		}
	}

	float DepthCm(float Cover, float Up)
	{
		return 30.f * Cover * Cover * Cover * Lean(Cover, Up);
	}

	float Reach(float Cover, float Up, float Shelter)
	{
		return Cover * Lean(Cover, Up) * (1.f - FMath::Clamp(Shelter, 0.f, 1.f));
	}

	float Mask(float ReachValue, float Noise)
	{
		return FMath::Clamp((ReachValue - Noise * 0.9f) / 0.1f, 0.f, 1.f);
	}
}
