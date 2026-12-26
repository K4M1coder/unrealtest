#pragma once

#include "CoreMinimal.h"

/**
 * Rings that spread on the water around whatever crosses its surface: a swimmer, a boat, a piece of rock falling in.
 * Kept in planet space, so that they stay put when the planet turns. The water materials draw the latest ones
 * (RINGS in build_materials.py).
 */
struct UNREALMCPTEST_API FPlanetRipples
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

/**
 * What a hull under way leaves on the water: the line it has followed, newest point first, in planet space. The water
 * materials draw it (WAKE in build_materials.py): foam that tears as it ages, and the two waves that open behind the bow.
 */
struct UNREALMCPTEST_API FPlanetWake
{
	static constexpr int32 Count = 40;
	/** Seconds after which nothing of it shows. */
	static constexpr double Life = 11.0;

	struct FPoint
	{
		FVector Local = FVector::ZeroVector;
		double Born = -100.0;
		float Power = 0.f;      // 0 to 1
		bool bJoined = false;   // to the point after it, which is older
	};
	TArray<FPoint, TInlineAllocator<Count>> Points;
	double HalfBeam = 100.0;
	double HalfLength = 200.0;
	double Speed = 0.0;

	/** The stern is there, at that speed along the water, cm/s. Too slow, it leaves nothing. */
	void Step(const FVector& Stern, double InSpeed, double Time);
	/** The hull has left the water, or stopped: what it leaves next is another line. */
	void Leave() { bOn = false; }
	void Age(double Time);

	/** What the material reads in W: whole hundredths of the power times a hundred, plus the age; negative when not joined. */
	static float Pack(const FPoint& Point, double Time);
	/** Tangent of the angle of the waves with the track: 19.5 degrees (Kelvin), less for a hull that outruns its own waves. */
	double Opening() const;

private:
	bool bOn = false;
};
