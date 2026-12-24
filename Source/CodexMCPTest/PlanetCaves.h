#pragma once

#include "CoreMinimal.h"
#include "PlanetSites.h"
#include "ProceduralPlanet.h"

/**
 * Caves (B12): a tunnel dug into a hillside, with two chambers. The relief is one height per direction, so a cave is a
 * separate mesh, and the squares of ground give up the quads that would close its mouth. A cave is a site like the
 * others (PlanetSites::EKind::Cave): X runs into the hill, Y to the right, heights count from the site's Level.
 */
namespace PlanetCaves
{
	constexpr double Length = 6400.0;            // cm, from the mouth to the far end
	constexpr double MouthEnd = 1400.0;          // past it, the hill covers the tunnel
	constexpr double Cover = 200.0;              // least thickness of the roof there, cm
	constexpr double PatchMargin = 750.0;        // fine ground laid around the mouth: wider than a quad given up, cm
	constexpr double LargestQuad = 500.0;        // bigger quads keep the mouth closed: nobody is near enough to see, cm

	/** Middle of the tunnel, floor, half width and headroom at X. */
	CODEXMCPTEST_API double Axis(const PlanetSites::FSite& Site, double X);
	CODEXMCPTEST_API double Floor(double X);
	CODEXMCPTEST_API double HalfWidth(double X);
	CODEXMCPTEST_API double Headroom(double X);

	/** Whether the point at Height (cm above sea level) over Dir is in the hollow, widened by Margin. */
	CODEXMCPTEST_API bool Inside(const PlanetSites::FSite& Site, double Radius, const FVector& Dir, double Height, double Margin = 0.0);

	/** The same, up to the uneven rock that the walls are made of. */
	CODEXMCPTEST_API bool Hollow(const PlanetSites::FSite& Site, double Radius, const FVector& Dir, double Height);

	/** Whether the hill can hold the cave whose mouth is at Site.Dir, entered along Site.Forward. */
	CODEXMCPTEST_API bool Fits(const FPlanetShape& Shape, const PlanetSites::FSite& Site);

	/** Daylight left at a point, 1 outside to 0 in the depths: the sky must not shine through the rock. */
	CODEXMCPTEST_API double Daylight(const PlanetSites::FSite& Site, double Radius, const FVector& Dir, double Height);

	/** What lies on the floor of a cave. */
	enum class EDecor : uint8 { Mushroom, TallMushroom, Stone, Pebbles, Fern, Count };
	struct FDecor
	{
		EDecor Kind = EDecor::Stone;
		FTransform Place;                        // from Origin, scale 1
		double Size = 1.0;                       // scale of the mesh
		FLinearColor Glow = FLinearColor::Black; // of a mushroom
	};
	/** Light left at a distance from a patch: (1 - (distance / Reach)^2) ^ GlowFalloff. */
	constexpr double GlowFalloff = 4.0;

	/** The light of one patch of glowing mushrooms: never one without them. */
	struct FGlow
	{
		FVector At = FVector::ZeroVector;        // from Origin
		FLinearColor Color = FLinearColor::White;
		double Reach = 500.0;                    // cm
	};

	/** The tip of a stalactite over free air: water drips from it. */
	struct FDrip
	{
		FVector Tip = FVector::ZeroVector;       // from Origin
		double Height = 0.0;                     // to the floor, cm
	};

	struct FMesh
	{
		FVector Origin = FVector::ZeroVector;    // planet space; the vertices count from it
		// Colours of the walls and concretions: R moss, G glowing lichen, B sand, A where water would run first (0..1).
		// The tint is the lichen's colour, its A how much of the weather gets through the rock (PlanetUnderground::Infiltration).
		FPlanetSection Walls;                    // seen from inside
		FPlanetSection Columns;                  // stalactites, stalagmites and pillars
		FPlanetSection Patch;                    // the ground around the mouth, finer than the squares, with the hole
		TArray<FDecor> Decor;
		TArray<FGlow> Glows;
		TArray<FDrip> Drips;
		int32 Concretions = 0;
	};
	CODEXMCPTEST_API void Build(const FPlanetShape& Shape, const PlanetSites::FSite& Site, FMesh& Out);
}
