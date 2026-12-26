#pragma once

#include "CoreMinimal.h"

/** What the HUD shows and when, without any widget (docs/specs/affichage.md). */
namespace PlanetHudModel
{
	/** "3,4": a number the French way. */
	UNREALMCPTEST_API FString Number(double Value, int32 Decimals = 0);
	/** Speed to read at a glance: the number and its unit; km/h, then km/s from 3 600 km/h up. */
	UNREALMCPTEST_API void Speed(double CmPerSecond, FString& OutNumber, FString& OutUnit);
	/** "412 m", "12,4 km", or "profondeur 7 m" under the surface. */
	UNREALMCPTEST_API FString Height(double AltitudeCm, double DepthCm);
	/** "monte 4 m/s", "descend 25 m/s"; empty when it hardly changes. */
	UNREALMCPTEST_API FString Climb(double UpCmPerSecond);

	/** A thin bar that shows only while it matters. */
	struct UNREALMCPTEST_API FGauge
	{
		float Share = 0.f;
		float Opacity = 0.f;
		bool bLow = false;
		/** bWanted: worth showing now. It stays Linger seconds after, then fades. LowUnder: turns to warning below that share. */
		void Step(float InShare, bool bWanted, float LowUnder, float Dt);
	private:
		float Left = 0.f;
	};

	/** Radius of the ring around something Angle (radians) wide from its middle to its edge, share of the height of the picture. A little
	 *  room is left around it; never too small to see. 0: it fills the view, a ring would say nothing. ViewDegrees: across the width. */
	UNREALMCPTEST_API double RingShare(double Angle, double ViewDegrees, double Aspect);

	/** The ring around what one looks at in the sky: it closes on it when it changes, and fades away with it. */
	struct UNREALMCPTEST_API FMark
	{
		float Opacity = 0.f;
		/** Radius now, share of the height of the picture. */
		float Radius = 0.f;
		void Step(int32 What, bool bSeen, float Wanted, float Dt);
	private:
		int32 Held = INDEX_NONE;
		float Loose = 0.f;
		float Base = 0.f;
	};

	/** The help: shown by itself for a while whenever the player gets somewhere new, or as the player asked. */
	struct FHelp
	{
		static constexpr float FirstTime = 14.f, Again = 6.f;
		/** Place and device, as one number. Opacity follows. */
		UNREALMCPTEST_API void Step(uint64 Where, float Dt);
		UNREALMCPTEST_API void Toggle();
		float Opacity = 0.f;
	private:
		TMap<uint64, int32> Times;
		uint64 Last = MAX_uint64;
		float Left = 0.f;
		bool bKept = false;
	};
}
