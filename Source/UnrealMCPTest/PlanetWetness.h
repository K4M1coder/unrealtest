#pragma once

#include "CoreMinimal.h"
#include "PlanetShape.h"

/**
 * Water and snow on whatever is out in the open: ground, leaves, clothes, rock or paint. Pure rules, the same
 * for every surface; the matter only changes how fast it soaks and dries (docs/specs/humidite.md).
 */
namespace PlanetWetness
{
	enum class ELevel : uint8 { Parched, Dry, Damp, Humid, Wet, Soaked, Waterlogged, Drowned };
	enum class EMatter : uint8 { Ground, Foliage, Cloth, Hard };

	/** How the film of water and snow lies on a mesh: skin is warm and keeps no snow, hair and copied particles show none. */
	enum class EFilm : uint8 { Full, Skin, None };
	UNREALMCPTEST_API EFilm FilmOn(EMatter Matter, FName Mesh, bool bHair, bool bCopies);

	/** What a surface carries. Water and Snow run from 0 to 1; 0.1 is the look the assets were made with. */
	struct FSurface
	{
		float Water = 0.1f;
		float Snow = 0.f;
	};

	/** What the surface is going through. */
	struct FExposure
	{
		float Rain = 0.f;            // 0..1; each intensity keeps its own level of water
		float Snow = 0.f;            // 0..1, snow falling
		double TemperatureC = 15.0;
		float Sun = 0.f;             // 0..1
		float WindCmS = 0.f;
		bool bSubmerged = false;
		float Baseline = 0.1f;       // the water this place settles back to
		float Shelter = 0.f;         // 0 open sky .. 1 roofed: how much of the falling snow is kept off
	};

	/** Something standing up, which may wade: wet by the sky above, and apart from the feet to the line it reached. */
	struct FBody
	{
		FSurface Top;
		float LineCm = 0.f;      // height above the feet that the water reached
		FSurface Low{ 0.f, 0.f }; // what the part below that line still carries
	};

	UNREALMCPTEST_API ELevel Level(float Water, bool bSubmerged);
	UNREALMCPTEST_API const TCHAR* LevelName(ELevel Level);
	UNREALMCPTEST_API FSurface Step(const FSurface& Before, EMatter Matter, const FExposure& Exposure, double Dt);
	/** ImmersedCm is how deep the feet are under water; HeightCm the height of the body. */
	UNREALMCPTEST_API FBody StepBody(const FBody& Before, EMatter Matter, const FExposure& Exposure, float ImmersedCm,
		float HeightCm, double Dt);
	/** How much of its snow a wheel or a propeller has thrown off, 0 to 1: gone within a turn, back only as new snow falls (0..1) on it at rest. */
	UNREALMCPTEST_API float Thrown(float Before, double TurnedRad, float Falling, double Dt);
	/** Water the ground of a place holds in fair weather: parched in deserts, waterlogged in marshes. */
	UNREALMCPTEST_API float GroundBaseline(const FPlanetClimate& Climate, EPlanetBiome Biome);
	/** The same at a given height above sea level: banks and shores stay wet. */
	UNREALMCPTEST_API float ShoreBaseline(const FPlanetClimate& Climate, EPlanetBiome Biome, double HeightCm);
}

/**
 * How snow settles, from photographs of every stage (docs/veille/neige.md): a dusting speckles the tops, patches
 * leave bare spots, a blanket joins them, deep snow rounds everything and clings to walls. The same law is
 * written in the materials (M_PlanetTerrain, vegetation, M_PlanetWet): keep them equal.
 */
namespace PlanetSnow
{
	enum class EStage : uint8 { Clear, Dusting, Patches, Blanket, Deep };

	/** Stage of a cover from 0 to 1. */
	UNREALMCPTEST_API EStage StageOf(float Cover);
	/** Settled thickness in cm on a surface whose normal has Up (-1..1) along the vertical. */
	UNREALMCPTEST_API float DepthCm(float Cover, float Up);
	/** What a surface can hold of the cover: tops first, slopes sooner shed, walls only when deep, roofs keep it off. */
	UNREALMCPTEST_API float Reach(float Cover, float Up, float Shelter);
	/** 1 where snow lies, 0 where the surface shows, for a noise sample from 0 to 1 (soft edge). */
	UNREALMCPTEST_API float Mask(float Reach, float Noise);
}
