#pragma once

#include "CoreMinimal.h"

/**
 * The latest marks pressed into snow and sand, in planet space so they stay put when the planet turns.
 * A ring: the oldest mark is forgotten first, and its decal reused.
 */
struct UNREALMCPTEST_API FPlanetTrails
{
	static constexpr int32 Count = 192;

	/** XYZ planet space position, W radius (0: unused). */
	TArray<FVector4f> Marks;

	FPlanetTrails() { Clear(); }
	void Clear();

	/** Slot of the new mark, or INDEX_NONE when this source's previous one is closer than Spacing. */
	int32 Add(int32 Source, const FVector& Local, double Radius, double Spacing);

private:
	int32 Next = 0;
	TMap<int32, FVector> Last;
};
