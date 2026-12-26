#pragma once

#include "CoreMinimal.h"

/**
 * A light sheet of cloth hung by its top row (cape, end of a scarf), in world space with Z up, cm and seconds.
 * The caller brings the hanging points, the air and the body each frame; nothing here knows the engine.
 */
namespace PlanetCloth
{
	struct FCapsule
	{
		FVector A = FVector::ZeroVector, B = FVector::ZeroVector;
		double Radius = 0.0;
	};

	struct FAir
	{
		FVector Gravity = FVector(0.0, 0.0, -981.0);
		/** How fast the air (or the water) itself moves, cm/s. */
		FVector Flow = FVector::ZeroVector;
		/** 1 for air, 0 for nothing at all. */
		double Density = 1.0;
	};

	struct UNREALMCPTEST_API FSheet
	{
		int32 Columns = 0, Rows = 0;
		/** Row after row from the top. */
		TArray<FVector> Points;

		/** Hangs a new sheet of Length cm, its lower edge Flare times as wide as the top. */
		void Cut(TConstArrayView<FVector> Top, double Length, int32 NumRows, double Flare);
		/** Moves the sheet by Dt. A jump of the hanging points (respawn, turn of the planet) carries it along. */
		void Step(double Dt, TConstArrayView<FVector> Top, const FAir& Air, TConstArrayView<FCapsule> Body);
		/** Longest thread compared with its length at rest. */
		double Stretch() const;

	private:
		struct FThread { int32 A, B; double Length; double Hold; };
		TArray<FThread> Threads;
		TArray<FVector> Before, Hung;
		TArray<double> Reach;      // how far from its hanging point each place may go
		double Age = 0.0;
	};
}
