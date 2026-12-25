#pragma once

#include "CoreMinimal.h"

/** Pure level-of-detail rules (docs/specs/niveaux-de-detail.md). Units: cm, s, radians. */
struct FPlanetShape;

namespace PlanetDetail
{
	/**
	 * True when a patch cannot be seen: its whole angular extent is beyond the horizon, even for its
	 * highest possible point. Heights are above sea level.
	 */
	bool IsBelowHorizon(const FVector& PatchDir, double PatchHalfAngle, const FVector& ViewerDir,
		double ViewerHeight, double MaxRelief, double Radius);

	/**
	 * Distance from the viewer to a square of the ground, taken at the square's true height: the viewer is
	 * level with it when his altitude lies between its lowest and highest ground (docs/specs/planete-100km.md,
	 * step 1). Measured to the sea-level centre, a summit stood on would count its own height as distance and
	 * the ground under the feet would stay coarse, without collision. TileSize is the side of the square.
	 */
	double TileDistance(const FVector& View, const FVector& TileDir, double Radius, double LowestGround,
		double HighestGround, double TileSize);

	/**
	 * Ground textures repeat every 150, 220, 600 and 900 cm; 19 800 cm is a whole number of each of them. A square
	 * far from the planet centre hands its shader the centre modulo this period (docs/specs/planete-100km.md,
	 * step 3): the sum with the local position stays small, so a 32-bit float keeps its fine digits (at 100 km it
	 * would have 1 cm steps) and the textures stay seamless from one square to the next.
	 */
	constexpr double TexturePeriod = 19800.0;
	FVector TextureOffset(const FVector& Centre);

	/**
	 * Finest level of the quadtree for a planet: the first whose vertices (a square holds 32 quads) are at most
	 * MaxSpacing apart. 9 on the Moon (17.4 km), 11 at 100 km (2.4 m). Never below the root level.
	 */
	int32 FinestLevel(double Radius, double MaxSpacing = 240.0, int32 RootLevel = 3);

	/**
	 * Relief that follows the radius (T178, decision R84): the highest summit is 1.5 % of the radius, never under
	 * 200 m (small moons) and never over 8.85 km (Everest); the deepest abyss is 0.3 times that,
	 * at most 11 km. Centimetres. 17.4 km (the Moon): 261 m and 78 m; 100 km: 1.5 km and 450 m.
	 */
	void ReliefFromRadius(double Radius, double& MountainHeight, double& OceanDepth);

	/**
	 * Levels the vegetation cells go deeper by on a bigger planet, so that a cell keeps its size in metres and the
	 * plants their density per hectare (docs/specs/planete-100km.md, step 5): a power of two.
	 * 3 on the Moon (17.4 km), 5 at 100 km.
	 */
	int32 ScatterShift(double Radius);

	/**
	 * Where each vertex of a square stood in its parent, which has half its resolution (Vertices: the (Quads+1)^2
	 * grid, row by row, then the four skirts of BuildGrid). Even vertices are the parent's own; the others lie on the
	 * middle of a parent edge or of the diagonal the parent cut its quad along; a skirt point keeps under its vertex.
	 * A new square is morphed from this shape to its own so the change of detail does not show.
	 */
	TArray<FVector> ParentShape(const TArray<FVector>& Vertices, int32 Quads);

	/**
	 * Trees are split between near cells (to the tree radius) and big far cells (to the far radius, seen from a plane).
	 * The far cells draw each tree species at Share of its density; the near cells leave a candidate to them when its
	 * Thin draw (0 to 1) falls under Share, so where both overlap the forest keeps its density.
	 */
	float FarTreeDensity(float Density, double Share);
	bool LeftToFarTrees(float Thin, double Share);
	/** Woods all around this place, as far as Reach (cm): its trees hide one another, none stands out against the sky. */
	CODEXMCPTEST_API bool IsDeepInWoods(const FPlanetShape& Shape, const FVector& Dir, double Reach);

	/** Lowers the detail factor when frames are too slow, raises it back slowly. */
	struct FGovernor
	{
		static constexpr double BudgetMs = 16.7;
		static constexpr double Step = 0.15;
		/** 0.4 spared 1 to 2 ms of 17 and broke the channels into beads seen from a plane (T246): the picture gives way next. */
		static constexpr double MinFactor = 0.7;
		/** Share of the picture's resolution kept once the relief is at its floor and frames are still slow. */
		static constexpr double MinResolution = 0.7;
		/** Vegetation instances alive at most (criteria): more is as bad as slow frames. */
		static constexpr int32 InstanceBudget = 60000;

		/** Share of the plant range kept so that no more than InstanceBudget plants live (1 to MinCrowd). */
		static constexpr double MinCrowd = 0.1;

		double Factor = 1.0;
		double Resolution = 1.0;
		double Crowd = 1.0;
		double Over = 0.0;
		double Under = 0.0;
		/** Mean of the last frames: one long frame says nothing. */
		double Smooth = 0.0;
		/** Seconds of fast frames asked before the next rise: longer each time a rise had to be taken back. */
		double Patience = 5.0;
		double SinceRise = 1.e6;

		/** Terrain squares alive at most; more lowers the detail like slow frames do. */
		static constexpr int32 TileBudget = 400;
		/** Physical memory of the process at most, MB; more sheds terrain and plants. */
		static constexpr double MemoryBudgetMB = 12000.0;

		void Update(double FrameMs, double Dt, int32 Instances = 0, int32 Tiles = 0, double MemoryMB = 0.0);

		/** What a frame weighs: its length, except at the screen's pace (60 a second) where the render thread and the card
		 *  only waited; there the game thread says what it cost, and a frame on time counts as having some room. */
		static CODEXMCPTEST_API double WeighedFrameMs(double FrameMs, double GameThreadMs);
	};

	/** A vehicle on the ground at this speed (cm/s) flattens the plants under it. */
	CODEXMCPTEST_API bool Mows(double SpeedCms);
	/** A vehicle hitting a tree at this speed (cm/s) fells it. */
	CODEXMCPTEST_API bool Fells(double SpeedCms);
	/** Scale of a plant once run over: low and a little spread. */
	CODEXMCPTEST_API FVector Crushed(const FVector& Scale);
	CODEXMCPTEST_API bool IsCrushed(const FVector& Scale);
	/** A rock of this size (cm across) hit at this speed (cm/s) breaks into pieces. */
	CODEXMCPTEST_API bool Breaks(double SpeedCms, double RockSizeCm);
	/** Pieces a broken rock leaves. */
	CODEXMCPTEST_API int32 FragmentCount(double RockSizeCm);
}
