#pragma once

#include "CoreMinimal.h"

/**
 * A star and everything that turns around it (docs/specs/systeme-solaire.md), drawn from a seed: sizes at 1 % of the
 * real ones, distances likewise, orbits and spins as functions of time. Pure; cm and seconds, axes of the star.
 */
namespace PlanetSystem
{
	enum class EKind : uint8
	{
		Star,
		Rocky,        // airless, cratered
		Desert,
		Temperate,
		Ocean,
		Ice,
		Volcanic,
		Dense,        // under a thick sky
		GasGiant,
		IceGiant,
		Dwarf,
		Moon,
		Count
	};

	UNREALMCPTEST_API const TCHAR* KindName(EKind Kind);
	/** What can be told of a star from its seed alone, without drawing its system: suns, colour, name. */
	UNREALMCPTEST_API double StarMass(int32 Seed);
	/** The mass below which a share Rank (0 to 1) of the living stars lie, suns. */
	UNREALMCPTEST_API double MassAt(double Rank);
	/** The light a star of this mass gives, suns. */
	UNREALMCPTEST_API double StarLight(double Mass);
	UNREALMCPTEST_API FLinearColor StarColour(double Mass);
	UNREALMCPTEST_API FString StarName(int32 Seed);
	/** False for the star and the giants, where one only flies. */
	UNREALMCPTEST_API bool HasGround(EKind Kind);
	/** Smallest and largest real radius of the kind, km. */
	UNREALMCPTEST_API FVector2D RealRadiusKm(EKind Kind);
	/** Everything is this share of its real size. */
	constexpr double SizeShare = 0.01;
	constexpr double KmToCm = 1.0e5;
	/** The distance from the Earth to the Sun in the game, cm. */
	constexpr double Astronomical = 149.6e6 * SizeShare * KmToCm;
	/** A day of the home planet, seconds. */
	constexpr double Day = 2880.0;

	struct FBody
	{
		FString Name;
		EKind Kind = EKind::Star;
		int32 Parent = INDEX_NONE;
		int32 Seed = 0;
		double Radius = 0.0;          // cm
		double Gravity = 1.0;         // share of the home planet's
		double Air = 0.0;             // 0 none, 1 the home planet's, more: thicker
		double TemperatureC = 15.0;   // mean, at the ground
		FLinearColor Tint = FLinearColor::White;   // seen from afar

		double Distance = 0.0;        // half the long axis of the orbit, cm
		double Eccentricity = 0.0;
		double Inclination = 0.0;     // radians
		double Node = 0.0;            // where the orbit crosses the plane of the system
		double Phase = 0.0;           // place on the orbit at time 0
		double Period = 0.0;          // s

		double SpinPeriod = Day;      // s, against the stars
		double SpinPhase = 0.0;
		double Tilt = 0.0;            // of the axis
		double TiltToward = 0.0;      // heading of the tilt

		/** Within this distance everything moves with the body, cm. */
		double Influence = 0.0;
		double Mass() const { return Gravity * Radius * Radius; }
	};

	struct UNREALMCPTEST_API FSystem
	{
		TArray<FBody> Bodies;         // 0 is the star; a parent comes before its moons
		int32 Home = INDEX_NONE;      // the planet one starts on

		/** Any star system. */
		static FSystem Make(int32 Seed);
		/** The system one starts in: its third planet is the one of the map, with one big moon. */
		static FSystem MakeHome(int32 PlanetSeed, double PlanetRadius);

		/** Centre of a body at a time, cm from the star. */
		FVector At(int32 Body, double Time) const;
		FVector VelocityAt(int32 Body, double Time) const;
		/** Turns a place of the body (its north along Z) to the axes of the star. */
		FQuat SpinAt(int32 Body, double Time) const;
		/** Turn rate, radians per second, axes of the star. */
		FVector SpinRate(int32 Body) const;

		/** The body whose zone holds a place; the deepest one (a moon before its planet). */
		int32 Strongest(const FVector& Place, double Time) const;

		/** A place on (or around) Body to the axes of the star, and back. */
		FVector Outward(int32 Body, const FVector& Local, double Time) const;
		FVector Inward(int32 Body, const FVector& Place, double Time) const;
		/** Where and how fast something known from From is, seen from To (both turn and travel). */
		void Change(int32 From, int32 To, double Time, FVector& Local, FVector& Velocity) const;

		/** Turns the body at time 0 so that the sun stands HoursFromNoon from the meridian of Dir (24 hours a turn). */
		void SetMorning(int32 Body, const FVector& Dir, double HoursFromNoon);
	};
}
