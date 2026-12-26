#pragma once

#include "CoreMinimal.h"
#include "PlanetShape.h"

/** Things drifting in the air around the viewer: pollen, falling leaves, snow flakes, rain drops; under water, the fine debris of the sea. */
namespace PlanetMotes
{
	enum class EKind : uint8 { None, Pollen, Leaves, Snow, Rain, Marine };

	/** Falling weather uses them all, what drifts on a fair day only half. */
	constexpr int32 Count = 1800;
	/** Closer to the camera than this a mote covers a large part of the screen: it is not drawn, cm. */
	constexpr double Clearance = 180.0;
	/** Half extent of the box around the eye that holds them, cm. */
	constexpr double HalfWidth = 700.0;
	constexpr double HalfHeight = 350.0;
	// Share of the box the debris of the sea fills.
	constexpr double MarineReach = 0.45;

	/**
	 * How high the sky begins around the eye: the ground, a rock or a roof, column by column. What falls shows only above
	 * it. The planet asks for the real heights (Measure) a few columns at a time; a column not measured yet lets nothing by.
	 */
	struct FSkyline
	{
		static constexpr double Column = 200.0;
		static constexpr int32 Side = 32;      // more than the box of the far drops (PlanetFalling), so that no two columns in sight share a place
		static constexpr int32 PerFrame = 64;

		/** World height of the lowest open sky over this place. */
		UNREALMCPTEST_API double Over(const FVector& Place) const;
		/** Measures the columns around the eye that are new, then the oldest, PerFrame at most (all of them the first time). */
		UNREALMCPTEST_API void Refresh(const FVector& Eye, TFunctionRef<double(const FVector&)> Measure);
		/** Height of every column around the eye of the last Refresh, by its slot, for the graphics card; one not measured yet is closed. */
		UNREALMCPTEST_API void Tops(TArrayView<float> Out) const;
		/** The viewer is somewhere else altogether: everything is to be looked at again. */
		void Forget() { *this = FSkyline(); }

	private:
		struct FColumn { FIntPoint At = FIntPoint(MAX_int32, MAX_int32); double Top = 0.0; };
		static FIntPoint Which(const FVector& Place) { return FIntPoint(FMath::FloorToInt32(Place.X / Column), FMath::FloorToInt32(Place.Y / Column)); }
		static int32 Slot(const FIntPoint& C) { return ((C.X % Side + Side) % Side) * Side + (C.Y % Side + Side) % Side; }
		FColumn Columns[Side * Side];
		int32 Next = 0;
		FIntPoint Middle = FIntPoint(MAX_int32, MAX_int32);
	};

	/** Share of the wind that carries a mote along. */
	constexpr double WindDrag = 0.8;

	UNREALMCPTEST_API EKind KindFor(EPlanetBiome Biome);
	/** Downward speed of each kind, cm/s. */
	UNREALMCPTEST_API double FallSpeed(EKind Kind);

	/**
	 * Where mote Index is at Time: no state, the box wraps around the eye, so motes stay put in the
	 * world while the viewer walks past. Carried: the way the wind has carried them since the start, cm, added up frame
	 * after frame by the caller. Never the wind of now times Time: each gust would redo the whole way at once, and the
	 * flakes would shoot sideways, faster and faster as the hours pass (T272).
	 */
	UNREALMCPTEST_API FVector Position(EKind Kind, int32 Index, double Time, const FVector& Eye, const FVector& Carried);
}
