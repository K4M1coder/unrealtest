#include "PlanetReadout.h"
#include "PlanetMotes.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

namespace PlanetReadout
{
	FString Mode(const TCHAR* Quality, bool bVSync, const TCHAR* CommandLine)
	{
		FString Line = FString::Printf(TEXT("%s · synchro %s"), Quality, bVSync ? TEXT("activée") : TEXT("désactivée"));
		FString Scenario;
		if (FParse::Value(CommandLine, TEXT("PlanetScenario="), Scenario))
		{
			return Line + TEXT(" · scénario ") + FPaths::GetBaseFilename(Scenario);
		}
		// A survey script runs inside the game (-ExecCmds="...,py <path>/name.py").
		const FString Text(CommandLine);
		const int32 End = Text.Find(TEXT(".py"));
		if (End != INDEX_NONE)
		{
			int32 Start = End;
			while (Start > 0 && (FChar::IsAlnum(Text[Start - 1]) || Text[Start - 1] == '_')) --Start;
			if (Start < End) return Line + TEXT(" · relevé ") + Text.Mid(Start, End - Start);
		}
		return Line;
	}

	bool FRate::Add(double Now)
	{
		const double Frame = Now - Last;
		const bool bFirst = Last < 0.0;
		Last = Now;
		if (bFirst || Frame <= 0.0) return false;
		Span += Frame;
		Longest = FMath::Max(Longest, Frame);
		++Frames;
		if (Span < Window) return false;
		Text = FString::Printf(TEXT("%.0f FPS   %.1f ms   max %.0f ms"), Frames / Span, Span * 1000.0 / Frames, Longest * 1000.0);
		Span = Longest = 0.0;
		Frames = 0;
		return true;
	}

	double Bearing(const FVector& V, const FVector& Up, const FVector& North)
	{
		const FVector Ahead = FVector::VectorPlaneProject(North, Up).GetSafeNormal();
		const FVector East = FVector::CrossProduct(Up, Ahead);
		const double Degrees = FMath::RadiansToDegrees(FMath::Atan2(FVector::DotProduct(V, East), FVector::DotProduct(V, Ahead)));
		return Degrees < 0.0 ? Degrees + 360.0 : Degrees;
	}

	const TCHAR* Cardinal(double Degrees)
	{
		static const TCHAR* Names[] = { TEXT("N"), TEXT("NE"), TEXT("E"), TEXT("SE"), TEXT("S"), TEXT("SO"), TEXT("O"), TEXT("NO") };
		return Names[FMath::RoundToInt32(Degrees / 45.0) & 7];
	}

	float AirHumidity(double Moisture, float Rain, float Fog)
	{
		return FMath::Clamp(float(20.0 + 60.0 * Moisture) + 20.f * Rain + 25.f * Fog, 5.f, 100.f);
	}

	double Lux(double SunUp, float Cloud, double DepthCm)
	{
		// Direct sun, then the sky glow that lingers a little after sunset.
		double Light = FMath::Max(0.0, SunUp) * 100000.0 * (1.0 - 0.7 * Cloud)
			+ 500.0 * FMath::Clamp(1.0 + SunUp * 8.0, 0.0, 1.0) + 0.1;
		return Light * FMath::Exp(-FMath::Max(0.0, DepthCm) / 800.0);
	}

	FString Format(const FData& Data)
	{
		auto Going = [&Data](const FVector& V)
		{
			const double KmH = FVector::VectorPlaneProject(V, Data.Up).Size() * 0.036;
			if (KmH < 0.5) return FString(TEXT("nul"));
			const double Degrees = Bearing(V, Data.Up, Data.North);
			return FString::Printf(TEXT("%.0f km/h vers %s (%.0f°)"), KmH, Cardinal(Degrees), Degrees);
		};
		auto Falling = [&Data, &Going](const TCHAR* Name, float Strength, double FallSpeed)
		{
			if (Strength < 0.02f) return FString::Printf(TEXT("%s aucune\n"), Name);
			return FString::Printf(TEXT("%s %.0f %%, chute %.1f m/s, dérive %s\n"), Name, Strength * 100.f, FallSpeed / 100.0,
				*Going(Data.Wind * PlanetMotes::WindDrag));
		};

		FString Text = FString::Printf(TEXT("Graine %d\n"), Data.Seed);
		Text += FString::Printf(TEXT("Température %d °C\nHumidité de l’air %.0f %%\nSol %s (%.0f %%), neige %.0f %%\n"),
			FMath::RoundToInt32(Data.TemperatureC), Data.AirHumidity, Data.Ground, Data.GroundWater * 100.f, Data.SnowCover * 100.f);
		Text += FString::Printf(TEXT("Déplacement %s, vertical %+.1f m/s\n"), *Going(Data.Velocity),
			FVector::DotProduct(Data.Velocity, Data.Up) / 100.0);
		Text += FString::Printf(TEXT("Vent %s\n"), *Going(Data.Wind));
		Text += Falling(TEXT("Pluie"), Data.Rain, PlanetMotes::FallSpeed(PlanetMotes::EKind::Rain));
		Text += Falling(TEXT("Neige"), Data.Snow, PlanetMotes::FallSpeed(PlanetMotes::EKind::Snow));
		if (Data.bAtWater) Text += FString::Printf(TEXT("Courant %s\n"), *Going(Data.Current));
		Text += Data.Lux >= 10.0 ? FString::Printf(TEXT("Lumière %.0f lux"), Data.Lux)
			: FString::Printf(TEXT("Lumière %.1f lux"), Data.Lux);
		return Text;
	}
}
