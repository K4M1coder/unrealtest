#pragma once

#include "CoreMinimal.h"

/** The figures of the information panel: what surrounds the viewer and how it moves. Pure. */
namespace PlanetReadout
{
	struct FData
	{
		int32 Seed = 0;
		double TemperatureC = 15.0;
		float AirHumidity = 50.f;        // percent
		const TCHAR* Ground = TEXT("");  // state of the surface under the feet
		float GroundWater = 0.f;         // 0..1
		float SnowCover = 0.f;           // 0..1
		float Rain = 0.f;                // 0..1
		float Snow = 0.f;                // 0..1
		FVector Up = FVector::UpVector;
		FVector North = FVector::ForwardVector;
		FVector Velocity = FVector::ZeroVector;   // cm/s, world
		FVector Wind = FVector::ZeroVector;       // cm/s, world, where it blows to
		FVector Current = FVector::ZeroVector;    // cm/s, world
		bool bAtWater = false;                    // in or over water: the current matters
		double Lux = 0.0;
	};

	/** Compass bearing of V seen along the ground, degrees, 0 north and 90 east. */
	UNREALMCPTEST_API double Bearing(const FVector& V, const FVector& Up, const FVector& North);
	UNREALMCPTEST_API const TCHAR* Cardinal(double Degrees);
	UNREALMCPTEST_API float AirHumidity(double Moisture, float Rain, float Fog);
	/** Rough light on the ground: SunUp is the sine of the sun's elevation; DepthCm under water, 0 in air. */
	UNREALMCPTEST_API double Lux(double SunUp, float Cloud, double DepthCm);
	UNREALMCPTEST_API FString Format(const FData& Data);

	/** What sets the picture and who drives the game, under the frames per second: "Équilibré · synchro activée · scénario gait",
	 *  the scenario (-PlanetScenario=) or the survey script (py .../name.py) read from the command line. */
	UNREALMCPTEST_API FString Mode(const TCHAR* Quality, bool bVSync, const TCHAR* CommandLine);

	/** Frames per second as a person can read them: the mean of the last half second, and the longest frame of it. */
	struct UNREALMCPTEST_API FRate
	{
		static constexpr double Window = 0.5;

		/** At the start of each frame, with the time of the clock on the wall. True when Text has just changed. */
		bool Add(double Now);
		FString Text;

	private:
		double Last = -1.0;
		double Span = 0.0;
		double Longest = 0.0;
		int32 Frames = 0;
	};
}
