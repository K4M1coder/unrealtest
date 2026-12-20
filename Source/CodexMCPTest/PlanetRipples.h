#pragma once

#include "CoreMinimal.h"

/**
 * Rings that spread on the water around whatever crosses its surface: a swimmer, a boat, a piece of rock falling in.
 * Kept in planet space, so that they stay put when the planet turns. The water materials draw the latest ones
 * (RINGS in build_materials.py).
 */
struct CODEXMCPTEST_API FPlanetRipples
{
	static constexpr int32 Count = 12;
	/** Seconds after which a ring has died out. */
	static constexpr double Life = 5.0;

	struct FRing
	{
		FVector Local = FVector::ZeroVector;
		double Born = -100.0;
		float Strength = 0.f;   // height of the first wavelet, cm
	};
	TStaticArray<FRing, Count> Rings;

	/**
	 * Tells where a body is. Rise: its centre above the water, cm; Size: its half height. Velocity along the surface
	 * and down, cm/s. A ring leaves when it breaks the surface, when it has moved on, and now and then when it stays.
	 */
	bool Touch(uint32 Source, const FVector& Local, double Rise, double Size, double Along, double Down, double Time);

	/** What the material reads in W: the strength in half centimetres times ten, plus the age. Zero: no ring. */
	static float Pack(const FRing& Ring, double Time);

private:
	struct FBody
	{
		FVector Last = FVector::ZeroVector;
		double Time = -100.0;
		bool bCrossing = false;
	};
	TMap<uint32, FBody> Bodies;
	int32 Next = 0;
};
