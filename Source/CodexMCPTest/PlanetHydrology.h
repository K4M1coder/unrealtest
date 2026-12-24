#pragma once

#include "CoreMinimal.h"

/** One point of a water course, from its source downwards. */
struct FPlanetRiverNode
{
	FVector Dir = FVector::UpVector;
	double Level = 0.0;       // water surface, cm above sea level
	double Depth = 80.0;      // of the bed under the surface, cm
	double HalfWidth = 150.0; // cm
	int32 Lake = INDEX_NONE;  // the lake this point crosses
	bool bFall = false;       // the water falls between this point and the next
};

enum class EPlanetCourseEnd : uint8 { Sea, Course, Lake };

struct FPlanetCourse
{
	TArray<FPlanetRiverNode> Nodes;
	EPlanetCourseEnd End = EPlanetCourseEnd::Sea;
	int32 Joins = INDEX_NONE;     // the course this one flows into
	int32 JoinNode = INDEX_NONE;  // and where
};

/** A filled hollow: the cells under water on a flat grid laid at its deepest point. */
struct FPlanetLake
{
	FVector Dir = FVector::UpVector;
	FVector East = FVector::ForwardVector;
	FVector North = FVector::RightVector;
	double Level = 0.0;
	double Cell = 600.0;
	double Reach = 0.0;       // farthest cell from Dir, cm
	TSet<FIntPoint> Cells;
};

/** One piece of water surface to draw: a ribbon along a course, or the face of a lake. */
struct FPlanetSheet
{
	bool bRibbon = false;                   // five vertices per point of a course, in order
	FVector Center = FVector::ZeroVector;   // planet space
	TArray<FVector> Vertices;               // relative to Center
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FLinearColor> Colors;            // R white water, G turbidity, B brown
	TArray<FVector2D> FlowXY, FlowZ;        // direction of the flow in planet space, then its speed in m/s
};

struct FPlanetFall
{
	FVector Dir = FVector::UpVector;
	double Top = 0.0, Bottom = 0.0;
	int32 Course = 0, Node = 0;
};

/**
 * Rivers, lakes and waterfalls of a planet (R88, first version of docs/specs/cascades.md): from each source
 * the water follows the steepest way down until the sea, another course or a lake. Deterministic, built once
 * from the relief and then read only, so worker threads may share it.
 */
class CODEXMCPTEST_API FPlanetHydrology
{
public:
	using FRelief = TFunctionRef<double(const FVector&)>;

	static constexpr double Step = 600.0;          // between two points of a course, cm
	static constexpr double FallDrop = 300.0;      // a waterfall loses at least this, cm
	static constexpr double FallSlope = 0.6;       // 3 m over 5 m
	static constexpr double Influence = 4000.0;    // how far a course shapes the ground, cm
	static constexpr double WidestHalf = 2000.0;   // no course is wider than 40 m

	/** Half width of a course this far from its source, cm: a stream within a kilometre, 30 m across after 50 km. */
	static double HalfWidthAfter(double Travelled);

	/** For GetSafeNormal: two points of a course are 1e-4 apart or less as directions, under its usual tolerance. */
	static constexpr double Tiny = 1e-24;

	TArray<FPlanetCourse> Courses;
	TArray<FPlanetLake> Lakes;
	TArray<FPlanetFall> Falls;

	/** Traces one course per source over Height (cm above sea level) on a planet of this radius, for MaxSteps steps at most. */
	void Build(FRelief Height, double Radius, const TArray<FVector>& Sources, int32 InMaxSteps = 6000);

	/** The ground once the bed, the banks and the valley are cut into it. */
	double Carve(const FVector& Dir, double Height) const;

	struct FWaterAt
	{
		double Level = 0.0;              // water surface, cm above sea level
		FVector Flow = FVector::ZeroVector;  // planet space, cm/s
		bool bLake = false;
		bool bFall = false;
	};
	/** Whether a course or a lake covers Dir. Ground above the returned level stays dry. */
	bool Water(const FVector& Dir, FWaterAt& Out) const;

	/** Distance to the nearest channel edge, cm, negative inside it; Influence or more when far. */
	double BankDistance(const FVector& Dir) const;

	/** The water surfaces to draw over the carved ground Height; Look gives turbidity and brownness of a place. */
	TArray<FPlanetSheet> Sheets(FRelief Height, TFunctionRef<FVector2f(const FVector&)> Look) const;

	double GetRadius() const { return Radius; }

private:
	struct FSegment { int32 Course; int32 Node; };

	double Radius = 10000000.0;
	int32 MaxSteps = 0;
	TMap<FIntVector, TArray<FSegment>> Index;
	TMap<FIntVector, TArray<FSegment>> Meetings;   // points of the courses already traced, while tracing

	struct FWalk;
	/** The way down from a source as if it were alone: the slow part, which touches nothing shared. */
	static FWalk Descend(FRelief Height, const FVector& Source, double Radius, int32 MaxSteps);
	bool Trace(FRelief Height, const FWalk& Walk);
	void Finish();
	const TArray<FSegment>* Near(const FVector& Dir) const;
	/** Nearest point of a segment to P: distance and place along it; false before the lip of a fall. */
	bool Project(const FSegment& Segment, const FVector& P, double& Distance, double& Along) const;
	int32 LakeAt(const FVector& Dir) const;
	/** Level of the reach nearest Dir, the one that shapes the ground there. */
	bool ReachLevel(const FVector& Dir, double& Level) const;
};
