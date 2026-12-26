#pragma once

#include "CoreMinimal.h"
#include "HAL/CriticalSection.h"
#include "PlanetShape.h"

/**
 * Points of interest (B7): a camp, a dock, an airstrip, ruins or a cave, at most one per 2 km cell, chosen by the seed
 * and by what the ground allows. Pure description: UPlanetSitesComponent draws them, the scatter clears their place.
 */
namespace PlanetSites
{
	enum class EKind : uint8 { Camp, Dock, Strip, Ruins, Cave, Count };
	UNREALMCPTEST_API const TCHAR* KindName(EKind Kind);

	/** What a piece is made of; the view picks a mesh of about those proportions. */
	enum class EPart : uint8 { Log, Plank, Stone, Block, Fence, Count };

	struct FSite
	{
		EKind Kind = EKind::Camp;
		int32 Seed = 0;
		FVector Dir = FVector::ZeroVector;       // planet-space direction of its middle (of the shore for a dock)
		FVector Forward = FVector::ForwardVector;// tangent: along the strip, out to sea for the dock
		double Level = 0.0;                      // height of the dock's deck or of the cave's mouth, cm above sea level
		double Back = 0.0;                       // how far the dock reaches inland, cm
		bool bStream = false;                    // a cave with a stream and a waterfall in it

		FVector Right() const { return FVector::CrossProduct(Dir, Forward); }
		/** Planet-space direction of the point X forward and Y to the right, cm. */
		FVector At(double Radius, double X, double Y) const { return (Dir + (Forward * X + Right() * Y) / Radius).GetSafeNormal(); }
		/** X forward and Y to the right of a direction near the site, cm. */
		FVector2D Where(double Radius, const FVector& Place) const
		{
			const FVector Off = (Place - Dir) * Radius;
			return FVector2D(FVector::DotProduct(Off, Forward), FVector::DotProduct(Off, Right()));
		}
	};

	/** A piece laid on the planet: a box of Size (cm, long side along X) centred on the transform. */
	struct FPiece
	{
		EPart Part = EPart::Log;
		FTransform Place;                        // planet space, scale 1
		FVector Size = FVector::OneVector;
	};

	constexpr double CellSize = 200000.0;        // one site at most per cell, cm
	constexpr double StripLength = 18000.0, StripWidth = 2400.0;
	constexpr double DockLength = 2100.0, DockHeight = 120.0, DockWidth = 300.0;

	/** Distance from its middle to its farthest piece, at most, cm. */
	UNREALMCPTEST_API double Reach(EKind Kind);

	/** The site of one cell of space, if the planet's surface crosses it and the ground allows one. */
	UNREALMCPTEST_API bool InCell(const FPlanetShape& Shape, const FIntVector& Cell, FSite& Out);

	/** Everything the site is built of. */
	UNREALMCPTEST_API void Build(const FPlanetShape& Shape, const FSite& Site, TArray<FPiece>& Out);

	/** Share, 0 to 1, of what may lie around a camp or ruins at X and Y cm from its middle: 0 on its pieces, where people
	 *  pass, in the water and far from it. */
	UNREALMCPTEST_API double OpenGround(const FPlanetShape& Shape, const FSite& Site, const TArray<FPiece>& Pieces, double X, double Y);

	/** Whether the plants leave this place: bGrass for the low ones, else trees and rocks. */
	UNREALMCPTEST_API bool Clears(const FSite& Site, double Radius, const FVector& Dir, bool bGrass);

	/** Sites already worked out, shared by the game and the worker threads. */
	class UNREALMCPTEST_API FAtlas
	{
	public:
		explicit FAtlas(const FPlanetShape& InShape);

		/** Sites whose middle is within Range of a surface direction, cm. */
		void Near(const FVector& Dir, double Range, TArray<FSite>& Out);

		/** The nearest site of a kind, searched outwards to MaxRange cm; false when none. */
		bool Nearest(const FVector& Dir, EKind Kind, double MaxRange, FSite& Out, bool bWithStream = false);

		const FPlanetShape& GetShape() const { return Shape; }

	private:
		const FPlanetShape Shape;
		const FVector Landing;                   // kept free for the parked vehicles
		FCriticalSection Lock;
		TMap<FIntVector, TOptional<FSite>> Known;
	};
}
