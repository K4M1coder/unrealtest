#pragma once

#include "CoreMinimal.h"
#include "PlanetCraft.h"

/** The instruments of each machine: where they are, what they read, which way the needle points (docs/specs/tableaux-de-bord.md). Pure. */
namespace PlanetDash
{
	/** What a dial reads. */
	enum class ERead : uint8 { Speed, Knots, Revs, Rotor, Climb, Altitude, Heading, Attitude, Turn, Depth, Power, Count };

	enum class EFace : uint8
	{
		Needle,     // marks around, one needle
		Height,     // two hands as on a clock: hundreds, then thousands of metres
		Horizon,    // the world outside, tilted as it is
		Compass,    // the card turns, the lubber line stays
		Digits,     // a figure with its unit
		Bar         // filled from the left
	};

	/** What the machine knows of itself, in the units people read. */
	struct FReading
	{
		double Speed = 0.0;        // km/h
		double Revs = 0.0;         // thousands per minute
		double Rotor = 0.0;        // percent
		double Climb = 0.0;        // m/s
		double Altitude = 0.0;     // m over the sea
		double Heading = 0.0;      // degrees, 0 north
		double Pitch = 0.0;        // degrees, nose up
		double Roll = 0.0;         // degrees, to the right
		double Turn = 0.0;         // degrees a second, to the right
		double Depth = 0.0;        // m
		double Power = 0.0;        // percent
		bool bLights = false;
	};
	UNREALMCPTEST_API double Value(const FReading& Now, ERead What);

	struct FDial
	{
		EFace Face = EFace::Needle;
		ERead What = ERead::Speed;
		/** Middle from the middle of the panel, to the right and up, and radius (half the height of figures), cm. */
		FVector2D At = FVector2D::ZeroVector;
		double Radius = 5.0;
		const TCHAR* Unit = TEXT("");
		/** Values written around it, evenly spread from First to Last, degrees clockwise from the top. */
		TArray<double> Marks;
		double First = -130.0, Last = 130.0;
		/** From here on the marks are red; 0: never. */
		double Red = 0.0;
	};
	/** Where the needle points, degrees clockwise from the top; it stops at the ends of the scale. */
	UNREALMCPTEST_API double Angle(const FDial& Dial, double Value);
	/** The two hands of an altimeter: hundreds of metres, then thousands. */
	UNREALMCPTEST_API FVector2D Hands(double Metres);

	struct FPanel
	{
		/** Middle of its face from the pivot of the machine, how far it leans back from upright (degrees), width and height, cm. */
		FVector Place = FVector::ZeroVector;
		double Lean = 0.0;
		FVector2D Size = FVector2D::ZeroVector;
		/** The box behind it, cm. */
		double Deep = 4.0;
		/** The part it hangs on (a fork), -1 the body. */
		int32 On = -1;
		TArray<FDial> Dials;

		FVector Up() const { const double A = FMath::DegreesToRadians(Lean); return FVector(FMath::Sin(A), 0.0, FMath::Cos(A)); }
		/** Out of its face, to the driver. */
		FVector Out() const { const double A = FMath::DegreesToRadians(Lean); return FVector(-FMath::Cos(A), 0.0, FMath::Sin(A)); }
	};
	/** A bar of the frame around the driver: part of an ellipse, from the pivot, cm and degrees. */
	struct FHoop
	{
		FVector Middle, A, B;
		double From = 0.0, To = 360.0, Thick = 2.0;
	};
	struct FCabin
	{
		TArray<FPanel> Panels;
		TArray<FHoop> Hoops;
		/** Rest of the eyes: down, degrees, and width of the view. */
		double Look = -16.0, View = 90.0;
		/** Share of the lean of the machine the head follows. */
		double Follow = 1.0;
	};
	/** Null: this machine has none (the ship has its own, PlanetCockpit). */
	UNREALMCPTEST_API const FCabin* Find(EPlanetCraftKind Kind);
	/** An open car that came without a wheel or dials (the buggy of Epic), for its seat. */
	UNREALMCPTEST_API FCabin Open(const FVector& Seat);
	/** Eyes of the driver over the pelvis, cm. */
	inline const FVector Eye(16.0, 0.0, 72.0);

	/** Turns of the engine, thousands a minute: Speed and Top cm/s, Throttle -1..1. It climbs in each gear and drops at the change. */
	UNREALMCPTEST_API double Revs(EPlanetCraftKind Kind, double Speed, double Top, double Throttle);
}
