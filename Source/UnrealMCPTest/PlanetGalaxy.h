#pragma once

#include "CoreMinimal.h"
#include "PlanetSystem.h"

/**
 * The stars (G25): a spiral galaxy drawn from a seed, cell by cell, a thousand cells across. Any cell can be asked for alone and
 * always gives the same star, so nothing is stored. Cells are whole numbers; the light of a star and its system come from
 * the same seed (PlanetSystem::FSystem::Make).
 */
namespace PlanetGalaxy
{
	/** Distance between neighbour stars, cm: 400 million km (the real ones, shrunk about 100 000 times). */
	constexpr double CellSize = 4.0e13;
	/** Half the width of the galaxy, cells. */
	constexpr double Reach = 500.0;

	struct FStar
	{
		FIntVector Cell = FIntVector::ZeroValue;
		/** Place from the corner of the cell, cells (0 to 1). */
		FVector Offset = FVector(0.5);
		int32 Seed = 0;
		double Mass = 1.0;                         // suns
		FLinearColor Colour = FLinearColor::White;
		double Light() const { return PlanetSystem::StarLight(Mass); }
		FVector Place() const { return FVector(Cell) + Offset; }
	};

	/** Share of the cells that hold a star there: bulge, disc and arms, 0 to 1. */
	UNREALMCPTEST_API double Density(int32 Galaxy, const FVector& Place);
	/** The star of a cell; false when the cell is empty. */
	UNREALMCPTEST_API bool StarAt(int32 Galaxy, const FIntVector& Cell, FStar& Out);
	/** The cell the game starts in: out in the disc, like ours. It always holds a star. */
	UNREALMCPTEST_API FIntVector HomeCell(int32 Galaxy);
	/** The Most brightest stars seen from a cell, within Range cells, brightest first. The star of the cell itself is left out. */
	UNREALMCPTEST_API TArray<FStar> Sky(int32 Galaxy, const FIntVector& From, int32 Range, int32 Most);
	/** Directions drawn over the whole galaxy as seen from a cell: the glow of the stars too faint to be told apart. */
	UNREALMCPTEST_API TArray<FVector> Haze(int32 Galaxy, const FIntVector& From, int32 Count);
	/** Light of the whole galaxy that way, 0 to 1: the continuous band behind the stars, cut by lanes of dust. */
	UNREALMCPTEST_API double Glow(int32 Galaxy, const FIntVector& From, const FVector& Dir);
	/** Distance between the stars of two cells, cm. */
	UNREALMCPTEST_API double Distance(const FStar& A, const FStar& B);
	/** "naine rouge", "naine jaune"... */
	UNREALMCPTEST_API const TCHAR* Sort(double Mass);
}
