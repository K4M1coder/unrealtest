#pragma once

#include "CoreMinimal.h"

/** A square of the planet: a face of the cube, a level of detail, a place on it. */
struct FPlanetKey
{
	uint8 Face = 0;
	uint8 Level = 0;
	int32 X = 0;
	int32 Y = 0;

	bool operator==(const FPlanetKey& O) const { return Face == O.Face && Level == O.Level && X == O.X && Y == O.Y; }
	friend uint32 GetTypeHash(const FPlanetKey& K)
	{
		return HashCombineFast(HashCombineFast(::GetTypeHash(uint32(K.Face) << 8 | K.Level), ::GetTypeHash(K.X)), ::GetTypeHash(K.Y));
	}
	FPlanetKey Child(int32 i) const { return { Face, uint8(Level + 1), X * 2 + (i & 1), Y * 2 + (i >> 1) }; }
	FPlanetKey Parent() const { return { Face, uint8(Level - 1), X >> 1, Y >> 1 }; }
};

/**
 * Chooses the squares to draw. What is on the screen leaves only when its replacement is ready: a square that is missing keeps
 * the finer or coarser ones already drawn there, and never takes its neighbours down with it (a whole valley once fell back to
 * a distant ancestor for one frame, each time a single square was late).
 */
struct UNREALMCPTEST_API FPlanetCover
{
	enum class EWant : uint8 { Nothing, Whole, Split };

	/** What is on the screen of a square: itself, finer ones, or nothing. What is drawn must be asked to stay a little longer than
	 *  what is not is asked to come, or a square on the line between two levels blinks at each frame. */
	enum class ENow : uint8 { Absent, Whole, Finer };
	/** What the viewer needs of a square. */
	TFunctionRef<EWant(const FPlanetKey&, ENow)> Want;
	/** Asks for a square, and tells whether it is ready. */
	TFunctionRef<bool(const FPlanetKey&)> Ready;

	FPlanetCover(TFunctionRef<EWant(const FPlanetKey&, ENow)> InWant, TFunctionRef<bool(const FPlanetKey&)> InReady, const TArray<FPlanetKey>& InShown);

	/** Adds to Visible the squares that cover Key. False while nothing at all can be drawn there. */
	bool Resolve(const FPlanetKey& Key, TArray<FPlanetKey>& Visible);

	/** Squares needed where nothing was drawn and nothing is ready: just come over the horizon. */
	int32 Gaps = 0;

private:
	void Keep(const FPlanetKey& Key, TArray<FPlanetKey>& Visible) const;

	TSet<FPlanetKey> Shown;
	/** The ancestors of what is drawn. */
	TSet<FPlanetKey> Above;
};

/**
 * No change of fineness shows (T319). The four squares born of one another share a number: at 1 they look exactly like the square they came from, at 0 like
 * themselves. It follows the distance, so nothing changes unless the viewer moves, and no faster than MostPerSecond, for the squares that came late.
 * They appear at 1, and leave the ground to the coarser square only once back at 1. What it blends does not matter here: ground today, towns tomorrow.
 */
struct UNREALMCPTEST_API FPlanetBlend
{
	/** Between these shares of the distance at which a square splits, the four go from their own look to that of the square. */
	static constexpr double Own = 0.70;
	static constexpr double Coarse = 0.97;
	static constexpr double MostPerSecond = 1.0;

	/** What the number tends to when the square they came from is at this share of the distance at which it splits. */
	static double Target(double Away);

	/** The four squares under Key look like it and hide nothing finer: Key may take their place. */
	bool MayMerge(const FPlanetKey& Key) const;
	/** Key shows its own look: finer squares may start from it. */
	bool MaySplit(const FPlanetKey& Key) const;

	/** Before and Now: what was and what is drawn. Away: see Target. */
	void Update(const TArray<FPlanetKey>& Before, const TArray<FPlanetKey>& Now, TFunctionRef<double(const FPlanetKey&)> Away, double Dt);

	/** The number of a drawn square. */
	double Of(const FPlanetKey& Key) const;

private:
	/** By the square the four came from. */
	TMap<FPlanetKey, double> Shares;
};
