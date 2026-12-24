#pragma once

#include "CoreMinimal.h"

/** What the HUD shows and when, without any widget (docs/specs/affichage.md). */
namespace PlanetHudModel
{
	/** "3,4": a number the French way. */
	CODEXMCPTEST_API FString Number(double Value, int32 Decimals = 0);
	/** Speed to read at a glance: the number and its unit; km/h, then km/s from 3 600 km/h up. */
	CODEXMCPTEST_API void Speed(double CmPerSecond, FString& OutNumber, FString& OutUnit);
	/** "412 m", "12,4 km", or "profondeur 7 m" under the surface. */
	CODEXMCPTEST_API FString Height(double AltitudeCm, double DepthCm);
	/** "monte 4 m/s", "descend 25 m/s"; empty when it hardly changes. */
	CODEXMCPTEST_API FString Climb(double UpCmPerSecond);

	/** A thin bar that shows only while it matters. */
	struct CODEXMCPTEST_API FGauge
	{
		float Share = 0.f;
		float Opacity = 0.f;
		bool bLow = false;
		/** bWanted: worth showing now. It stays Linger seconds after, then fades. LowUnder: turns to warning below that share. */
		void Step(float InShare, bool bWanted, float LowUnder, float Dt);
	private:
		float Left = 0.f;
	};

	/** The help: shown by itself for a while whenever the player gets somewhere new, or as the player asked. */
	struct FHelp
	{
		static constexpr float FirstTime = 14.f, Again = 6.f;
		/** Place and device, as one number. Opacity follows. */
		CODEXMCPTEST_API void Step(uint64 Where, float Dt);
		CODEXMCPTEST_API void Toggle();
		float Opacity = 0.f;
	private:
		TMap<uint64, int32> Times;
		uint64 Last = MAX_uint64;
		float Left = 0.f;
		bool bKept = false;
	};
}
