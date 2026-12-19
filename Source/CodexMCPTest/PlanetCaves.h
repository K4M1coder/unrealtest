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

	/** Whether the hill can hold the cave whose mouth is at Site.Dir, entered along Site.Forward. */
	CODEXMCPTEST_API bool Fits(const FPlanetShape& Shape, const PlanetSites::FSite& Site);

	struct FMesh
	{
		FVector Origin = FVector::ZeroVector;    // planet space; the vertices count from it
		FPlanetSection Walls;                    // seen from inside
		FPlanetSection Patch;                    // the ground around the mouth, finer than the squares, with the hole
		TArray<FVector> Lights;                  // in the chambers, from Origin
	};
	CODEXMCPTEST_API void Build(const FPlanetShape& Shape, const PlanetSites::FSite& Site, FMesh& Out);
}
