#pragma once

#include "CoreMinimal.h"

struct FPlanetShape;

/** The level of the sea itself (docs/specs/mer-du-large.md): tsunamis, the rise of the water in a storm, the sheet that runs up a beach and back.
 *  M_PlanetOcean draws the same (EDGE in build_materials.py). Pure. */
namespace PlanetSurge
{
	/** One tsunami: rings that leave the place where the bed moved. Planet space, cm. */
	struct FQuake
	{
		FVector Source = FVector::ZeroVector;
		double Start = 0.0;     // world seconds
		double Height = 0.0;    // where it meets a coast twenty kilometres away, cm; 0: none
		double Speed = 2000.0;  // cm/s
		bool IsSet() const { return Height > 0.0; }
	};
	/** The sea at a coast, seconds after the first ring reached it, as a share of the height: it draws back, then comes in three waves. */
	UNREALMCPTEST_API double Rings(double Since);
	/** When it draws back the most, when the great wave arrives, and when all is over. */
	constexpr double Ebb = 40.0, Arrival = 70.0, Over = 460.0;
	/** Highest water that is drawn on land, cm: the squares lower than that keep a sheet of sea for it. */
	constexpr double Highest = 1200.0;

	/** The tsunami of the moment and the state of the sea. DepthCm under the still sea, below zero on land; Open: PlanetWaves::LongShare. */
	/** Sill: what it has lost on the way inland, cm. On land the water comes later the higher the ground. */
	UNREALMCPTEST_API double Level(const FQuake& Event, const FVector& Local, double Time, double DepthCm, double Open, double SeaState, double Sill = 0.0);
	/** What a flood loses between the coast and a place on land, cm: four metres in a kilometre. */
	UNREALMCPTEST_API double Sill(const FPlanetShape& Shape, const FVector& Dir);
	/** How fast the water runs away from the source, cm/s; below zero when it draws back. */
	UNREALMCPTEST_API double Flow(const FQuake& Event, const FVector& Local, double Time, double DepthCm, double Open, double Sill = 0.0);
	/** Rise of the water along the coasts in a storm, cm. */
	UNREALMCPTEST_API double StormRise(double SeaState);
	UNREALMCPTEST_API double Since(const FQuake& Event, const FVector& Local, double Time);

	/** How much earth the flood carries there, 0 to 1 (Edge.Flood in the ocean shader). */
	UNREALMCPTEST_API double Mud(const FQuake& Event, const FVector& Local, double Time, double DepthCm, double Open);

	/** The sheet of water that runs up the sand after each roller and slides back: height over the sea, cm. No crest: it thins out. */
	UNREALMCPTEST_API double Swash(const FVector& Local, double DepthCm, double SurfHsCm, double Slope, double PeriodS, double Time);

	/** Which event an hour of the game brings around a place; most hours bring none, most tsunamis are small. */
	constexpr double Slot = 2400.0;
	UNREALMCPTEST_API FQuake EventFor(const FPlanetShape& Shape, const FVector& Around, int64 SlotNumber);
	/** The nearest deep sea around a place, for a quake. False: none within Reach, cm. */
	UNREALMCPTEST_API bool FindSource(const FPlanetShape& Shape, const FVector& Around, double Least, double Reach, FVector& OutDir);

	/** What the water carries of a car, in weights, with that much of it over the floor (cm) and after that long in it (s): it floats, fills up and sinks. */
	UNREALMCPTEST_API double Lift(double DepthCm, double SoakedS);

	/** The one the whole game shares. */
	UNREALMCPTEST_API void Set(const FQuake& Event);
	UNREALMCPTEST_API const FQuake& Get();
}
