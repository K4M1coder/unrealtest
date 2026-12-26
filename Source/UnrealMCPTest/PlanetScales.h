#pragma once

#include "CoreMinimal.h"

struct FPlanetShape;

/** The world as maps, each ten times closer than the one before it or more (docs/specs/systeme-solaire.md, "puissances de dix").
 *  Each is computed alone, from the seed and a place: for the tests, a map on screen, or the HUD. Pure and the same at every run. */
namespace PlanetScales
{
	enum class EScale : uint8
	{
		Galaxy,      // the density of the stars, the whole disc
		System,      // the pull of each body, log of the distances
		Body,        // the whole surface, unrolled
		Continent,   // 10^5 m across
		Region,      // 10^4 m
		Terrain,     // 10^3 m
		Ground,      // 10^2 m
		Detail,      // 10 m
		Count
	};

	UNREALMCPTEST_API const TCHAR* Name(EScale Scale);
	/** Width of the map, cm; 0 for the first three, which show everything there is. */
	UNREALMCPTEST_API double Width(EScale Scale);

	struct FMap
	{
		int32 Side = 0;
		TArray<double> Values;   // Side x Side, row by row: share of stars, zone of influence, or height in cm
		/** Tells two maps apart by a single bit of a single value. */
		UNREALMCPTEST_API uint32 Hash() const;
	};

	/** Centre: the place looked at, for the maps of the ground. Same result whatever the number of threads. */
	UNREALMCPTEST_API FMap Make(EScale Scale, const FPlanetShape& Shape, const FVector& Centre, int32 Side);
	/** Where on the planet the point (I, J) of a map of the ground lies. */
	UNREALMCPTEST_API FVector Place(EScale Scale, const FPlanetShape& Shape, const FVector& Centre, int32 Side, int32 I, int32 J);
}
