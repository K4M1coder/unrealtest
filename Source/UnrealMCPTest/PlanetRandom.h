#pragma once

#include "CoreMinimal.h"

/** Seeds for things that are only numbered. */
namespace PlanetRandom
{
	/**
	 * Seed of the Number-th thing of a set. FRandomStream only multiplies and adds: seeds a fixed step apart give draws a
	 * fixed step apart, so numbered flakes fall in curtains and numbered animals sway in ranks. Stirred first (SplitMix64),
	 * neighbours have nothing in common. Not for the seeds of the relief: they are few, and changing them changes the world.
	 */
	inline int32 Numbered(int32 Number, int32 Set = 0)
	{
		uint64 X = ((uint64(uint32(Set)) << 32) | uint32(Number)) + 0x9E3779B97F4A7C15ull;
		X = (X ^ (X >> 30)) * 0xBF58476D1CE4E5B9ull;
		X = (X ^ (X >> 27)) * 0x94D049BB133111EBull;
		return int32(uint32((X ^ (X >> 31)) >> 32));
	}
}
