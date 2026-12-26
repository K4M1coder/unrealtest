#pragma once

#include "CoreMinimal.h"
#include "PlanetHydrology.h"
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

	/** Middle of the tunnel, floor, half width and headroom at X. Each cave has its own bends, slope and halls: one great
	 *  hall, a string of rooms, or two halls (the only build that may hold a stream). */
	UNREALMCPTEST_API double Axis(const PlanetSites::FSite& Site, double X);
	UNREALMCPTEST_API double Floor(const PlanetSites::FSite& Site, double X);
	UNREALMCPTEST_API double HalfWidth(const PlanetSites::FSite& Site, double X);
	UNREALMCPTEST_API double Headroom(const PlanetSites::FSite& Site, double X);

	/** Whether the point at Height (cm above sea level) over Dir is in the hollow, widened by Margin. */
	UNREALMCPTEST_API bool Inside(const PlanetSites::FSite& Site, double Radius, const FVector& Dir, double Height, double Margin = 0.0);

	/** The same, up to the uneven rock that the walls are made of. */
	UNREALMCPTEST_API bool Hollow(const PlanetSites::FSite& Site, double Radius, const FVector& Dir, double Height);

	/** Whether the hill can hold the cave whose mouth is at Site.Dir, entered along Site.Forward. */
	UNREALMCPTEST_API bool Fits(const FPlanetShape& Shape, const PlanetSites::FSite& Site);

	/** Daylight left at a point, 1 outside to 0 in the depths: the sky must not shine through the rock. */
	UNREALMCPTEST_API double Daylight(const PlanetSites::FSite& Site, double Radius, const FVector& Dir, double Height);

	// The stream of some caves (T257): it falls from the wall of the first chamber, follows the floor down and sinks at the
	// foot of the second one. One wades through it; the way in stays dry beside it.
	constexpr double FallX = 2750.0, SinkX = 5650.0;
	constexpr double FallHeight = 330.0;         // of the lip over the floor, cm

	/** Whether water runs in the cave: the wetter the land above, the more often; never under frozen ground. */
	UNREALMCPTEST_API bool HasStream(const FPlanetShape& Shape, const PlanetSites::FSite& Site);
	/** Face of the water over the smooth floor at X, cm. */
	UNREALMCPTEST_API double StreamLevel(const PlanetSites::FSite& Site, double X);
	/** Middle of the stream at X, on its face, in planet space; the ends are the foot of the fall and the sink. */
	UNREALMCPTEST_API FVector StreamPoint(const PlanetSites::FSite& Site, double Radius, double X);
	/** How far under the face of the stream a point is, cm; 0 out of the water. */
	UNREALMCPTEST_API double StreamDepth(const PlanetSites::FSite& Site, double Radius, const FVector& Dir, double Height);

	/** Distance from a point in the cave that covers all of it, the mouth and the far end, cm; 0 outside. The mist of the
	 *  land above only begins there. */
	UNREALMCPTEST_API double FogStart(const PlanetSites::FSite& Site, double Radius, const FVector& Dir, double Height);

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
		TArray<FPlanetSheet> Water;              // the stream, then its fall; none in most caves
		int32 Concretions = 0;
	};
	UNREALMCPTEST_API void Build(const FPlanetShape& Shape, const PlanetSites::FSite& Site, FMesh& Out);
}
