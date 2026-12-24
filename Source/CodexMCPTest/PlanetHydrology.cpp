#include "PlanetHydrology.h"
#include "Algo/Reverse.h"
#include "Async/ParallelFor.h"

namespace
{
	constexpr double UnderGround = 40.0;          // the water runs this far under the ground it found, cm
	// A wide hollow is searched again on coarser grids. It fills like any other: cut through its rim, the course ran in a
	// gorge as deep as the hollow, 75 m half of the time (T238).
	struct FGrid { double Cell; int32 Limit; };
	constexpr FGrid FloodGrids[] = { { 600.0, 8000 }, { 3000.0, 16000 }, { 12000.0, 4000 } };
	constexpr double LakeMin = 100.0;      // a shallower hollow is just cut through
	constexpr double HighestFall = 1200.0; // a higher drop falls in several steps
	constexpr double PoolDepth = 150.0;
	constexpr int32 MouthPoints = 30;      // points of a course over which it opens on the sea: 180 m
	constexpr int32 Piece = 400;           // points of a course drawn as one mesh: 2.4 km, so that the far ones are culled

	FVector Aside(const FVector& Dir, const FVector& T, const FVector& B, double X, double Y, double Radius)
	{
		return (Dir + (T * X + B * Y) / Radius).GetSafeNormal();
	}

	constexpr double ValleyCell = 60000.0;
	constexpr double Meeting = 1.5 * FPlanetHydrology::Step;   // a course this close to another flows into it

	FIntVector Bucket(const FVector& P, double Size = FPlanetHydrology::Influence)
	{
		return FIntVector(FMath::FloorToInt32(P.X / Size), FMath::FloorToInt32(P.Y / Size), FMath::FloorToInt32(P.Z / Size));
	}

	struct FFlood
	{
		TArray<FVector> Path;   // from the hollow to the way out, both ends excluded and included
		FPlanetLake Lake;
		int32 Over = 0;         // points of the path up to the far side of the rim
		bool bOut = false;
	};

	/** Fills the hollow around Pit like water would, until it finds a way down on the other side of the rim. */
	FFlood Flood(FPlanetHydrology::FRelief Height, const FVector& Pit, double Radius, double FloodCell, int32 FloodLimit)
	{
		struct FCell
		{
			double H;
			FIntPoint At;
			bool operator<(const FCell& Other) const { return H < Other.H; }
		};
		FFlood Out;
		FVector T, B;
		Pit.FindBestAxisVectors(T, B);
		auto DirOf = [&](FIntPoint P) { return Aside(Pit, T, B, P.X * FloodCell, P.Y * FloodCell, Radius); };

		const double Bottom = Height(Pit);
		double Level = Bottom;
		FIntPoint Saddle(0, 0), Exit(0, 0);
		TMap<FIntPoint, FIntPoint> Parent;
		Parent.Add(Saddle, Saddle);
		TArray<FCell> Heap, Filled;
		Heap.HeapPush({ Bottom, Saddle });
		while (Heap.Num() > 0 && Filled.Num() < FloodLimit)
		{
			FCell Cell;
			Heap.HeapPop(Cell, EAllowShrinking::No);
			if (Cell.H > Level)
			{
				Level = Cell.H;
				Saddle = Cell.At;
			}
			Filled.Add(Cell);
			if (Cell.H < Bottom - 50.0 || Cell.H <= 0.0)
			{
				Out.bOut = true;
				Exit = Cell.At;
				break;
			}
			for (int32 y = -1; y <= 1; ++y)
			{
				for (int32 x = -1; x <= 1; ++x)
				{
					const FIntPoint Next = Cell.At + FIntPoint(x, y);
					if (Parent.Contains(Next)) continue;
					Parent.Add(Next, Cell.At);
					Heap.HeapPush({ Height(DirOf(Next)), Next });
				}
			}
		}

		Out.Lake.Dir = Pit;
		Out.Lake.East = T;
		Out.Lake.North = B;
		Out.Lake.Level = Level;
		Out.Lake.Cell = FloodCell;
		for (const FCell& Cell : Filled)
		{
			if (Cell.H >= Level) continue;
			// Cells reached over the saddle lie on the way down, not in the lake.
			bool bBeyond = false;
			if (Out.bOut && Saddle != FIntPoint(0, 0))
			{
				for (FIntPoint P = Cell.At; P != FIntPoint(0, 0) && !bBeyond; P = Parent[P]) bBeyond = P == Saddle;
			}
			if (bBeyond) continue;
			Out.Lake.Cells.Add(Cell.At);
			Out.Lake.Reach = FMath::Max(Out.Lake.Reach, FloodCell * FMath::Sqrt(double(Cell.At.SizeSquared())));
		}
		if (Out.bOut && Saddle != FIntPoint(0, 0))
		{
			// The way out crosses the rim between two points of the grid: at the highest ground around the saddle.
			FIntPoint After = Exit;
			for (FIntPoint P = Exit; P != Saddle && P != FIntPoint(0, 0); P = Parent[P]) After = P;
			const FVector Middle = DirOf(Saddle);
			const FVector Ends[] = { DirOf(Parent[Saddle]), Middle, DirOf(After) };
			double Crest = -UE_BIG_NUMBER;
			for (int32 i = 0; i <= 40; ++i)
			{
				const double S = i / 20.0;
				const FVector At = (S < 1.0 ? FMath::Lerp(Ends[0], Ends[1], S) : FMath::Lerp(Ends[1], Ends[2], S - 1.0)).GetSafeNormal();
				const double Ground = Height(At);
				if (Ground <= Crest) continue;
				Crest = Ground;
				Out.Lake.Gate = At;
			}
			Out.Lake.Through = (Ends[2] - Ends[0]).GetSafeNormal(FPlanetHydrology::Tiny);
		}
		for (const FIntPoint& Cell : Out.Lake.Cells)
		{
			for (int32 k = 0; k < 9; ++k)
			{
				const FIntPoint Next = Cell + FIntPoint(k % 3 - 1, k / 3 - 1);
				if (!Out.Lake.Face.Contains(Next) && Height(DirOf(Next)) >= Level - 50.0) Out.Lake.Face.Add(Next);
			}
			Out.Lake.Face.Add(Cell);
		}
		if (Out.bOut)
		{
			// A point every Step, whatever the grid.
			const int32 Cuts = FMath::Max(1, FMath::RoundToInt32(FloodCell / FPlanetHydrology::Step));
			int32 Past = 0;   // points beyond the saddle
			bool bPast = Saddle != FIntPoint(0, 0);
			for (FIntPoint P = Exit; P != FIntPoint(0, 0); P = Parent[P])
			{
				bPast &= P != Saddle;
				if (bPast) Past += Cuts;
				const FVector To = DirOf(P), From = DirOf(Parent[P]);
				for (int32 i = Cuts; i > 0; --i) Out.Path.Add(FMath::Lerp(From, To, double(i) / Cuts).GetSafeNormal());
			}
			Algo::Reverse(Out.Path);
			// Just over the rim, where the water runs on by itself: there may be another hollow to fill before the way out.
			Out.Over = Out.Path.Num();
			for (int32 i = FMath::Max(0, Out.Path.Num() - Past); i < Out.Path.Num(); ++i)
			{
				if (Height(Out.Path[i]) > Level - 30.0) continue;
				Out.Over = i + 1;
				break;
			}
		}
		return Out;
	}

	bool InCells(const FPlanetLake& Lake, const FVector& Dir, double Radius)
	{
		const double Facing = FVector::DotProduct(Dir, Lake.Dir);
		if (Facing < FMath::Cos(FMath::Min(1.0, (Lake.Reach + 2.0 * Lake.Cell) / Radius))) return false;
		const FIntPoint At(
			FMath::RoundToInt32(FVector::DotProduct(Dir, Lake.East) / Facing * Radius / Lake.Cell),
			FMath::RoundToInt32(FVector::DotProduct(Dir, Lake.North) / Facing * Radius / Lake.Cell));
		return Lake.Face.Contains(At) && !Lake.Beyond(Dir, Radius);
	}
}

struct FPlanetHydrology::FWalk
{
	struct FStride
	{
		FVector Dir;
		double Here;
		int32 Hollow = INDEX_NONE;
	};
	struct FHollow
	{
		FFlood Flood;
		TArray<FVector> Full;   // the path all the way to lower ground, over any hollow in between
	};
	TArray<FStride> Strides;
	TArray<FHollow> Hollows;
};

double FPlanetHydrology::HalfWidthAfter(double Travelled)
{
	const double Root = FMath::Sqrt(FMath::Max(0.0, Travelled) / 100.0);
	return FMath::Min(1600.0, FMath::Min(800.0, 200.0 + Root * 16.0) + FMath::Max(0.0, Root - 37.5) * 4.0);
}

void FPlanetHydrology::Build(FRelief Height, double InRadius, const TArray<FVector>& Sources, int32 InMaxSteps)
{
	Radius = InRadius;
	MaxSteps = InMaxSteps;
	Courses.Reset();
	Lakes.Reset();
	Falls.Reset();
	Index.Reset();
	Meetings.Reset();
	Basins.Reset();
	// Each way down is searched on its own thread; the meetings are then settled in order, so the result does not
	// depend on the threads.
	TArray<FWalk> Walks;
	Walks.SetNum(Sources.Num());
	ParallelFor(Sources.Num(), [&](int32 i) { Walks[i] = Descend(Height, Sources[i], Radius, MaxSteps); }, EParallelForFlags::Unbalanced);
	for (const FWalk& Walk : Walks) Trace(Height, Walk);
	Finish(Height);
}

FPlanetHydrology::FWalk FPlanetHydrology::Descend(FRelief Height, const FVector& Source, double Radius, int32 MaxSteps)
{
	FWalk Walk;
	FVector Dir = Source.GetSafeNormal();
	for (int32 Guard = 0; Guard < MaxSteps; ++Guard)
	{
		const double Here = Height(Dir);
		FWalk::FStride& Stride = Walk.Strides.Add_GetRef({ Dir, Here });
		if (Here <= 0.0) break;

		FVector T, B;
		Dir.FindBestAxisVectors(T, B);
		FVector Down = Dir;
		double Lowest = Here - 1.0;
		for (int32 k = 0; k < 16; ++k)
		{
			const double A = k * UE_DOUBLE_PI / 8.0;
			const FVector Next = Aside(Dir, T, B, Step * FMath::Cos(A), Step * FMath::Sin(A), Radius);
			const double H = Height(Next);
			if (H < Lowest)
			{
				Lowest = H;
				Down = Next;
			}
		}
		if (Down != Dir)
		{
			Dir = Down;
			continue;
		}

		Stride.Hollow = Walk.Hollows.AddDefaulted();
		FWalk::FHollow& Hollow = Walk.Hollows.Last();
		for (const FGrid& Grid : FloodGrids)
		{
			Hollow.Flood = Flood(Height, Dir, Radius, Grid.Cell, Grid.Limit);
			if (Hollow.Flood.bOut) break;
		}
		if (!Hollow.Flood.bOut) break;
		// Back in a hollow already met, one goes straight to the way out.
		int32 Times = 0;
		for (int32 i = 0; i + 1 < Walk.Hollows.Num(); ++i) Times += FVector::Dist(Walk.Hollows[i].Flood.Lake.Dir, Dir) * Radius < 2.0 * Hollow.Flood.Lake.Cell;
		if (Times > 5) break;   // round and round: it ends there
		const bool bAgain = Times > 0;
		Hollow.Full = Hollow.Flood.Path;
		if (!bAgain) Hollow.Flood.Path.SetNum(Hollow.Flood.Over);
		// Two hollows side by side, the second spilling back into the first: the way out is the one found from the first.
		for (int32 i = Walk.Hollows.Num() - 2; i >= 0 && !bAgain; --i)
		{
			const FWalk::FHollow& First = Walk.Hollows[i];
			const FVector End = Hollow.Flood.Path.Last();
			if (!InCells(First.Flood.Lake, End, Radius) || Height(End) >= First.Flood.Lake.Level) continue;
			int32 From = First.Flood.Over - 1;
			for (int32 k = From; k < First.Full.Num(); ++k)
			{
				if (FVector::DistSquared(First.Full[k], Dir) < FVector::DistSquared(First.Full[From], Dir)) From = k;
			}
			int32 Peak = From;
			for (int32 k = From; k < First.Full.Num(); ++k) if (Height(First.Full[k]) > Height(First.Full[Peak])) Peak = k;
			int32 To = Peak;
			while (To + 1 < First.Full.Num() && Height(First.Full[To]) > Height(First.Full[Peak]) - 30.0) ++To;
			if (To == Peak) break;
			TArray<FVector> Way;
			const int32 Cuts = FMath::Max(1, FMath::RoundToInt32(FVector::Dist(Dir, First.Full[From]) * Radius / Step));
			for (int32 k = 1; k < Cuts; ++k) Way.Add(FMath::Lerp(Dir, First.Full[From], double(k) / Cuts).GetSafeNormal());
			Way.Append(MakeArrayView(First.Full).Slice(From, To - From + 1));
			Hollow.Flood.Path = MoveTemp(Way);
			Hollow.Flood.Lake.Gate = First.Full[Peak];
			Hollow.Flood.Lake.Through = (First.Full[To] - First.Full[Peak]).GetSafeNormal(Tiny);
			break;
		}
		Dir = Hollow.Flood.Path.Last();
	}
	return Walk;
}

bool FPlanetHydrology::Trace(FRelief Height, const FWalk& Walk)
{
	TArray<FVector> Path;
	TArray<int32> Lake;
	FPlanetCourse Course;
	Course.End = EPlanetCourseEnd::Lake;
	double Floor = -UE_BIG_NUMBER;   // the level the course must end at

	for (const FWalk::FStride& Stride : Walk.Strides)
	{
		const FVector Dir = Stride.Dir;
		const double Here = Stride.Here;
		if (Here <= 0.0)
		{
			Path.Add(Dir);
			Lake.Add(INDEX_NONE);
			Course.End = EPlanetCourseEnd::Sea;
			Floor = 0.0;
			break;
		}

		// A course already runs here: flow into it.
		double Best = FMath::Square(Meeting / Radius);
		const FIntVector Cell = Bucket(Dir * Radius, Meeting);
		for (int32 k = 0; k < 27 && Meetings.Num() > 0; ++k)
		{
			const TArray<FSegment>* Points = Meetings.Find(Cell + FIntVector(k % 3 - 1, k / 3 % 3 - 1, k / 9 - 1));
			if (!Points) continue;
			for (const FSegment& Point : *Points)
			{
				const FPlanetRiverNode& Node = Courses[Point.Course].Nodes[Point.Node];
				const double D = FVector::DistSquared(Node.Dir, Dir);
				if (D < Best && Node.Level <= Here + 100.0)
				{
					Best = D;
					Course.Joins = Point.Course;
					Course.JoinNode = Point.Node;
				}
			}
		}
		if (Course.Joins != INDEX_NONE)
		{
			const FPlanetRiverNode& Into = Courses[Course.Joins].Nodes[Course.JoinNode];
			Path.Add(Into.Dir);
			Lake.Add(Into.Lake);
			Course.End = EPlanetCourseEnd::Course;
			Floor = Into.Level;
			break;
		}
		const int32 Standing = LakeAt(Dir);
		if (Standing != INDEX_NONE && Here < Lakes[Standing].Level)
		{
			Path.Add(Dir);
			Lake.Add(Standing);
			Floor = Lakes[Standing].Level;
			break;
		}

		Path.Add(Dir);
		Lake.Add(INDEX_NONE);

		if (Stride.Hollow == INDEX_NONE) continue;
		const FFlood& Hollow = Walk.Hollows[Stride.Hollow].Flood;
		int32 Filled = INDEX_NONE;
		if (!Hollow.bOut || (Hollow.Lake.Level - Here >= LakeMin && Hollow.Lake.Cells.Num() >= (Hollow.Lake.Cell > Step ? 1 : 4)))
		{
			Filled = Lakes.Add(Hollow.Lake);
			Lake.Last() = Filled;
		}
		if (!Hollow.bOut)
		{
			Floor = Hollow.Lake.Level;
			break;
		}
		for (const FVector& P : MakeArrayView(Hollow.Path).LeftChop(1))   // the next stride starts at the last one
		{
			Path.Add(P);
			Lake.Add(Filled != INDEX_NONE && InCells(Lakes[Filled], P, Radius) && Height(P) < Lakes[Filled].Level ? Filled : INDEX_NONE);
		}
	}
	if (Path.Num() < 3) return false;

	// The search steps in sixteen directions: round off its zigzags. A wide river turns more slowly than a stream,
	// or its inner bank would fold.
	for (int32 Pass = 0; Pass < 12; ++Pass)
	{
		TArray<FVector> Smooth = Path;
		for (int32 i = Pass < 2 ? 1 : Pass * 120; i + 1 < Path.Num(); ++i)
		{
			if (Lake[i] == INDEX_NONE) Smooth[i] = (Path[i] * 0.5 + (Path[i - 1] + Path[i + 1]) * 0.25).GetSafeNormal();
		}
		Path = MoveTemp(Smooth);
	}

	// Water never climbs: each level is at most the one before, and a lake holds up what runs into it.
	TArray<double> Level;
	Level.SetNum(Path.Num());
	for (int32 i = 0; i < Path.Num(); ++i)
	{
		if (Lake[i] != INDEX_NONE)
		{
			Level[i] = Lakes[Lake[i]].Level;
			for (int32 j = i - 1; j >= 0 && Level[j] < Level[i]; --j)
			{
				Level[j] = Level[i];
				// What the lake raised lies in it.
				Lake[j] = Lake[i];
			}
		}
		else
		{
			Level[i] = Height(Path[i]) - UnderGround;
			if (i > 0) Level[i] = FMath::Min(Level[i], Level[i - 1]);
		}
	}
	for (double& L : Level) L = FMath::Max(L, Floor);
	if (Course.End != EPlanetCourseEnd::Lake) Level.Last() = Floor;

	auto Metres = [this](const FVector& A, const FVector& B) { return FVector::Dist(A, B) * Radius; };
	auto Steep = [&](int32 i) { return Level[i] - Level[i + 1] >= FallSlope * FMath::Max(1.0, Metres(Path[i], Path[i + 1])); };

	// Where the way down is as steep as a fall, gather the drop at its head, with a pool under it.
	TMap<int32, double> Lips;   // index of a lip in Path to the level below it
	for (int32 i = 0; i + 1 < Path.Num(); )
	{
		if (!Steep(i)) { ++i; continue; }
		int32 End = i + 1;
		while (End + 1 < Path.Num() && Steep(End)) ++End;
		for (int32 From = i; From < End; )
		{
			int32 To = From + 1;
			while (To < End && Level[From] - Level[To] < HighestFall) ++To;
			if (Level[From] - Level[To] >= FallDrop)
			{
				Lips.Add(From, Level[To]);
				for (int32 k = From + 1; k < To; ++k) Level[k] = Level[To];
			}
			From = To;
		}
		i = End;
	}

	double Travelled = 0.0;
	auto Add = [&](const FVector& At, double AtLevel, int32 InLake)
	{
		if (Course.Nodes.Num() > 0) Travelled += Metres(Course.Nodes.Last().Dir, At);
		const double Root = FMath::Sqrt(Travelled / 100.0);
		FPlanetRiverNode Node;
		Node.Dir = At;
		Node.Level = AtLevel;
		Node.HalfWidth = HalfWidthAfter(Travelled);
		Node.Depth = FMath::Min(350.0, 80.0 + Root * 8.0);
		Node.Lake = InLake;
		Course.Nodes.Add(Node);
	};
	for (int32 i = 0; i < Path.Num(); ++i)
	{
		Add(Path[i], Level[i], Lake[i]);
		if (const double* Below = Lips.Find(i))
		{
			FPlanetFall Fall;
			Fall.Dir = Path[i];
			Fall.Top = Level[i];
			Fall.Bottom = *Below;
			Fall.Course = Courses.Num();
			Fall.Node = Course.Nodes.Num() - 1;
			Falls.Add(Fall);
			Course.Nodes.Last().bFall = true;
			// The foot: one metre past the lip.
			const double Share = FMath::Min(0.5, 100.0 / FMath::Max(1.0, Metres(Path[i], Path[i + 1])));
			Add(FMath::Lerp(Path[i], Path[i + 1], Share).GetSafeNormal(), *Below, INDEX_NONE);
			Course.Nodes.Last().Depth += PoolDepth;
		}
	}
	if (Course.End == EPlanetCourseEnd::Sea)
	{
		// The mouth: the river drops its sand, so its bed rises to the sea floor while its banks draw apart. Cut at full
		// depth to its last point, it ended in a trench with square corners.
		const int32 Count = Course.Nodes.Num(), LastFall = Course.Nodes.FindLastByPredicate([](const FPlanetRiverNode& Node) { return Node.bFall; });
		// Not in the pool of a fall by the shore: widened there, the water folded over its banks.
		const int32 Mouth = FMath::Clamp(Count - LastFall - 12, 0, FMath::Min(MouthPoints, Count / 3));
		for (int32 k = 0; k < Mouth; ++k)
		{
			FPlanetRiverNode& Node = Course.Nodes[Count - 1 - k];
			const double Up = FMath::SmoothStep(0.0, 1.0, double(k) / Mouth);
			Node.Depth = FMath::Lerp(FMath::Min(Node.Depth, 15.0), Node.Depth, Up);
			Node.HalfWidth = FMath::Min(WidestHalf, Node.HalfWidth * FMath::Lerp(1.7, 1.0, Up));
		}
	}
	const int32 Traced = Courses.Add(MoveTemp(Course));
	const TArray<FPlanetRiverNode>& Nodes = Courses[Traced].Nodes;
	for (int32 n = 0; n < Nodes.Num(); ++n) Meetings.FindOrAdd(Bucket(Nodes[n].Dir * Radius, Meeting)).Add({ Traced, n });
	return true;
}

void FPlanetHydrology::Finish(FRelief Height)
{
	Meetings.Empty();
	// A river carries what its tributaries bring: they were all traced after it.
	for (int32 c = Courses.Num() - 1; c >= 0; --c)
	{
		const FPlanetCourse& Tributary = Courses[c];
		if (Tributary.Joins == INDEX_NONE) continue;
		const double Brought = Tributary.Nodes.Last().HalfWidth;
		TArray<FPlanetRiverNode>& Into = Courses[Tributary.Joins].Nodes;
		for (int32 n = Tributary.JoinNode; n < Into.Num(); ++n)
		{
			Into[n].HalfWidth = FMath::Min(WidestHalf, FMath::Sqrt(FMath::Square(Into[n].HalfWidth) + FMath::Square(Brought)));
		}
	}

	for (int32 c = 0; c < Courses.Num(); ++c)
	{
		const TArray<FPlanetRiverNode>& Nodes = Courses[c].Nodes;
		for (int32 n = 0; n + 1 < Nodes.Num(); ++n)
		{
			const FVector A = Nodes[n].Dir * Radius, B = Nodes[n + 1].Dir * Radius;
			const FIntVector Low = Bucket(A.ComponentMin(B) - FVector(Influence + WidestHalf)), High = Bucket(A.ComponentMax(B) + FVector(Influence + WidestHalf));
			for (int32 z = Low.Z; z <= High.Z; ++z)
			{
				for (int32 y = Low.Y; y <= High.Y; ++y)
				{
					for (int32 x = Low.X; x <= High.X; ++x) Index.FindOrAdd(FIntVector(x, y, z)).Add({ c, n });
				}
			}
		}
	}
	LayValleys(Height);
}

const TArray<FPlanetHydrology::FSegment>* FPlanetHydrology::Near(const FVector& Dir) const
{
	return Index.Find(Bucket(Dir * Radius));
}

int32 FPlanetHydrology::LakeAt(const FVector& Dir) const
{
	// A small lake may lie inside a bigger one filled later: the highest water wins.
	int32 Best = INDEX_NONE;
	const TArray<int32>* Around = Basins.Find(Bucket(Dir * Radius, ValleyCell));
	if (!Around && Basins.Num() > 0) return Best;
	for (int32 k = 0; k < (Around ? Around->Num() : Lakes.Num()); ++k)
	{
		const int32 i = Around ? (*Around)[k] : k;
		if ((Best == INDEX_NONE || Lakes[i].Level > Lakes[Best].Level) && InCells(Lakes[i], Dir, Radius)) Best = i;
	}
	return Best;
}

bool FPlanetHydrology::Project(const FSegment& Segment, const FVector& P, double& Distance, double& Along) const
{
	const TArray<FPlanetRiverNode>& Nodes = Courses[Segment.Course].Nodes;
	const int32 n = Segment.Node;
	const FVector A = Nodes[n].Dir * Radius, AB = Nodes[n + 1].Dir * Radius - A;
	const double Length = AB.SizeSquared();
	const double T = Length > 1.0 ? FVector::DotProduct(P - A, AB) / Length : 0.0;
	// The two levels of a fall must not reach past its lip: no round ends there (30 cm of play for the bends).
	const bool bFromLip = Nodes[n].bFall || (n > 0 && Nodes[n - 1].bFall);
	const bool bToLip = Nodes[n].bFall || Nodes[n + 1].bFall;
	const double Play = Length > 1.0 ? 30.0 / FMath::Sqrt(Length) : 0.0;
	if ((T < -Play && bFromLip) || (T > 1.0 + Play && bToLip)) return false;
	Along = FMath::Clamp(T, 0.0, 1.0);
	Distance = FVector::Dist(P, A + AB * Along);
	return true;
}

double FPlanetHydrology::Rise(double Beside, double Steep)
{
	// A shore one walks down to, then the side of the valley, which leans back little by little.
	const double Shore = 0.13, Side = FMath::Lerp(0.17, 0.55, FMath::Clamp(Steep, 0.0, 1.0));
	const double Past = FMath::Max(0.0, Beside - 250.0);
	return Shore * Beside + (Side - Shore) * Past * Past / (Past + 2500.0);
}

bool FPlanetHydrology::Shore(const FVector& Dir, double& Level, double& Edge) const
{
	const TArray<FSegment>* Segments = Near(Dir);
	if (!Segments) return false;
	const FVector P = Dir * Radius;
	double Nearest = UE_BIG_NUMBER;
	for (const FSegment& Segment : *Segments)
	{
		double Distance, T;
		if (!Project(Segment, P, Distance, T) || Distance >= Nearest) continue;
		const FPlanetRiverNode& A = Courses[Segment.Course].Nodes[Segment.Node];
		const FPlanetRiverNode& B = Courses[Segment.Course].Nodes[Segment.Node + 1];
		Nearest = Distance;
		Level = FMath::Lerp(A.Level, B.Level, T);
		Edge = Distance - FMath::Lerp(A.HalfWidth, B.HalfWidth, T);
	}
	return Nearest < UE_BIG_NUMBER && Edge < Influence;
}

void FPlanetHydrology::LayValleys(FRelief Height)
{
	Reaches.Reset();
	Valleys.Reset();
	const auto Lay = [this](const FVector& Low, const FVector& High, TMap<FIntVector, TArray<int32>>& Into, int32 What)
	{
		const FIntVector From = Bucket(Low, ValleyCell), To = Bucket(High, ValleyCell);
		for (int32 z = From.Z; z <= To.Z; ++z)
		{
			for (int32 y = From.Y; y <= To.Y; ++y)
			{
				for (int32 x = From.X; x <= To.X; ++x)
				{
					// Only the cells the ground passes through.
					const FVector Centre = (FVector(x, y, z) + 0.5) * ValleyCell;
					if (FMath::Abs(Centre.Size() - Radius) < ValleyCell) Into.FindOrAdd(FIntVector(x, y, z)).Add(What);
				}
			}
		}
	};
	ParallelFor(Lakes.Num(), [this](int32 i)
	{
		FPlanetLake& Lake = Lakes[i];
		TArray<FIntPoint> Last = Lake.Face.Array(), Next;
		for (const FIntPoint& Cell : Last) Lake.Around.Add(Cell, 0);
		for (int32 Ring = 1; Ring <= FPlanetLake::Rings; ++Ring, Last = MoveTemp(Next), Next.Reset())
		{
			for (const FIntPoint& Cell : Last)
			{
				for (const FIntPoint Step4 : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
				{
					if (Lake.Around.Contains(Cell + Step4)) continue;
					Lake.Around.Add(Cell + Step4, uint8(Ring));
					Next.Add(Cell + Step4);
				}
			}
		}
	}, EParallelForFlags::Unbalanced);
	for (int32 i = 0; i < Lakes.Num(); ++i)
	{
		const FVector Centre = Lakes[i].Dir * Radius, Wide(Lakes[i].Reach + 2.0 * Lakes[i].Cell + 100000.0);
		Lay(Centre - Wide, Centre + Wide, Basins, i);
	}
	constexpr int32 Every = 10;
	struct FMark { int32 Course, Node; double Width; };
	TArray<FMark> Marks;
	for (int32 c = 0; c < Courses.Num(); ++c)
	{
		const int32 Last = Courses[c].Nodes.Num() - 1;
		for (int32 n = 0; n < Last; n += Every) Marks.Add({ c, n, NarrowValley });
		if (Last > 0) Marks.Add({ c, Last, NarrowValley });
	}
	// The deeper the course runs under the land around it, the wider the valley it has dug.
	ParallelFor(Marks.Num(), [&](int32 i)
	{
		const TArray<FPlanetRiverNode>& Nodes = Courses[Marks[i].Course].Nodes;
		const int32 n = Marks[i].Node;
		const FVector Run = Nodes[FMath::Min(n + 1, Nodes.Num() - 1)].Dir - Nodes[FMath::Max(n - 1, 0)].Dir;
		const FVector Side = FVector::CrossProduct(Nodes[n].Dir, Run).GetSafeNormal(Tiny);
		double Deep = 0.0;
		for (const double Beside : { 1500.0, 4000.0, 10000.0, 25000.0, 50000.0 })
		{
			for (const double Sign : { -1.0, 1.0 })
			{
				const FVector At = (Nodes[n].Dir + Side * (Sign * (Nodes[n].HalfWidth + Beside) / Radius)).GetSafeNormal();
				Deep = FMath::Max(Deep, Height(At) - Nodes[n].Level - Rise(Beside, 0.5));
			}
		}
		Marks[i].Width = FMath::Clamp(4.0 * Deep, NarrowValley, WideValley);
	});
	for (int32 i = 0; i + 1 < Marks.Num(); ++i)
	{
		const FMark& From = Marks[i];
		const FMark& To = Marks[i + 1];
		if (From.Course != To.Course) continue;
		const FPlanetRiverNode& A = Courses[From.Course].Nodes[From.Node];
		const FPlanetRiverNode& B = Courses[To.Course].Nodes[To.Node];
		const FReach& Reach = Reaches.Add_GetRef({ A.Dir * Radius, B.Dir * Radius, A.Level, B.Level, FMath::Min(A.HalfWidth, B.HalfWidth), From.Width, To.Width });
		const FVector Wide(FMath::Max(From.Width, To.Width) + WidestHalf);
		Lay(Reach.A.ComponentMin(Reach.B) - Wide, Reach.A.ComponentMax(Reach.B) + Wide, Valleys, Reaches.Num() - 1);
	}
}

double FPlanetHydrology::Hold(const FPlanetLake& Lake, const FVector& Dir) const
{
	const double Facing = FVector::DotProduct(Dir, Lake.Dir);
	const double X = FVector::DotProduct(Dir, Lake.East) / Facing * Radius / Lake.Cell, Y = FVector::DotProduct(Dir, Lake.North) / Facing * Radius / Lake.Cell;
	const int32 X0 = FMath::FloorToInt32(X), Y0 = FMath::FloorToInt32(Y);
	double Away[4];
	bool bNear = false;
	for (int32 k = 0; k < 4; ++k)
	{
		const uint8* Ring = Lake.Around.Find(FIntPoint(X0 + (k & 1), Y0 + (k >> 1)));
		Away[k] = Ring ? *Ring : FPlanetLake::Rings + 1;
		bNear |= Ring != nullptr;
	}
	if (!bNear) return -UE_BIG_NUMBER;
	return Lake.Level + 50.0 - 0.3 * Lake.Cell * FMath::BiLerp(Away[0], Away[1], Away[2], Away[3], X - X0, Y - Y0);
}

double FPlanetHydrology::Carve(const FVector& Dir, double Height) const
{
	const FVector P = Dir * Radius;
	const TArray<int32>* Around = Valleys.Find(Bucket(P, ValleyCell));
	if (!Around) return Height;

	// Close by, the nearest reach alone shapes bed and shore: on a steep course the next one, lower, would eat them.
	double Nearest = UE_BIG_NUMBER, Level = 0.0, Half = 0.0, Depth = 0.0;
	if (const TArray<FSegment>* Segments = Near(Dir))
	{
		for (const FSegment& Segment : *Segments)
		{
			double Distance, T;
			if (!Project(Segment, P, Distance, T) || Distance >= Nearest) continue;
			const FPlanetRiverNode& A = Courses[Segment.Course].Nodes[Segment.Node];
			const FPlanetRiverNode& B = Courses[Segment.Course].Nodes[Segment.Node + 1];
			Nearest = Distance;
			Level = FMath::Lerp(A.Level, B.Level, T);
			Half = FMath::Lerp(A.HalfWidth, B.HalfWidth, T);
			Depth = FMath::Lerp(A.Depth, B.Depth, T);
		}
		if (Nearest < Half) return FMath::Min(Height, Level - Depth * (1.0 - FMath::Square(Nearest / Half)));
	}
	const double Beside = Nearest - Half;
	const bool bShore = Beside < Influence;

	// Further out every reach has its say, the nearer the louder, so that nothing steps where the nearest one changes.
	double Weights = 0.0, Levels = 0.0, Far = UE_BIG_NUMBER, Ratio = 1.0;
	for (const int32 i : *Around)
	{
		const FReach& Reach = Reaches[i];
		const FVector AB = Reach.B - Reach.A;
		const double T = FMath::Clamp(FVector::DotProduct(P - Reach.A, AB) / FMath::Max(1.0, AB.SizeSquared()), 0.0, 1.0);
		const double Edge = FMath::Max(0.0, FVector::Dist(P, Reach.A + AB * T) - Reach.Half);
		const double Share = Edge / FMath::Lerp(Reach.WidthA, Reach.WidthB, T);
		if (Share >= 1.0) continue;
		const double Loud = FMath::Square(FMath::Square((1.0 - Share) * 1000.0 / (Edge + 200.0)));
		Weights += Loud;
		Levels += Loud * FMath::Lerp(Reach.LevelA, Reach.LevelB, T);
		Far = FMath::Min(Far, Edge);
		Ratio = FMath::Min(Ratio, Share);
	}
	if (Weights <= 0.0) return Height;

	double Water = Levels / Weights, Away = Far;
	if (bShore)
	{
		Water = FMath::Lerp(Level, Water, FMath::SmoothStep(300.0, 1500.0, Beside));
		Away = FMath::Lerp(Beside, Far, FMath::SmoothStep(1500.0, 0.9 * Influence, Beside));
	}
	// Open here, narrower there: waves of a few hundred metres that owe nothing to one another.
	const double Steep = 0.5 + 0.25 * FMath::Sin(P.X / 5300.0 + 1.7 * FMath::Sin(P.Y / 9100.0)) + 0.25 * FMath::Sin(P.Z / 6700.0 + 1.3 * FMath::Sin(P.X / 8300.0));
	// The valley fades into the ground it was cut in, long before the course stops acting.
	double Out = FMath::Lerp(FMath::Min(Height, Water + Rise(Away, Steep)), Height, FMath::SmoothStep(0.4, 1.0, Ratio));
	if (Out < Height - 1.0)
	{
		// The valley of one course does not drain the lake of another: the ground around a lake holds it.
		double Held = Out;
		const TArray<int32>* Basin = Basins.Find(Bucket(P, ValleyCell));
		for (int32 k = 0; Basin && k < Basin->Num(); ++k)
		{
			const FPlanetLake& Lake = Lakes[(*Basin)[k]];
			if (Lake.Level + 50.0 > Held) Held = FMath::Max(Held, FMath::Min(Height, Hold(Lake, Dir)));
		}
		Out = FMath::Lerp(Out, Held, bShore ? FMath::SmoothStep(1500.0, Influence, Beside) : 1.0);
	}
	// Where the ground falls away beside the water, a low bank holds it, and melts into the plain.
	if (bShore && Level > 20.0 && Beside < 1500.0 && LakeAt(Dir) == INDEX_NONE)
	{
		const double Levee = Level + FMath::Min(Beside * 0.3, 35.0);
		if (Levee > Out) Out = FMath::Lerp(Levee, Out, FMath::SmoothStep(250.0, 1500.0, Beside));
	}
	return Out;
}

bool FPlanetHydrology::ReachLevel(const FVector& Dir, double& Level) const
{
	const TArray<FSegment>* Segments = Near(Dir);
	if (!Segments) return false;
	const FVector P = Dir * Radius;
	double Nearest = UE_BIG_NUMBER;
	for (const FSegment& Segment : *Segments)
	{
		double Distance, T;
		if (!Project(Segment, P, Distance, T) || Distance >= Nearest) continue;
		Nearest = Distance;
		Level = FMath::Lerp(Courses[Segment.Course].Nodes[Segment.Node].Level, Courses[Segment.Course].Nodes[Segment.Node + 1].Level, T);
	}
	return Nearest < UE_BIG_NUMBER;
}

bool FPlanetHydrology::Water(const FVector& Dir, FWaterAt& Out) const
{
	Out = FWaterAt();
	bool bWet = false;
	if (const TArray<FSegment>* Segments = Near(Dir))
	{
		const FVector P = Dir * Radius;
		double Nearest = UE_BIG_NUMBER;
		for (const FSegment& Segment : *Segments)
		{
			double Distance, T;
			if (!Project(Segment, P, Distance, T)) continue;
			const FPlanetRiverNode& A = Courses[Segment.Course].Nodes[Segment.Node];
			const FPlanetRiverNode& B = Courses[Segment.Course].Nodes[Segment.Node + 1];
			const double Level = FMath::Lerp(A.Level, B.Level, T);
			// The nearest reach decides the level: a wider one upstream would raise it.
			if (Distance > FMath::Lerp(A.HalfWidth, B.HalfWidth, T) + 30.0 || Distance >= Nearest) continue;
			Nearest = Distance;
			bWet = true;
			Out.Level = Level;
			Out.bFall = A.bFall;
			const FVector Run = B.Dir * Radius - A.Dir * Radius;
			const double Slope = (A.Level - B.Level) / FMath::Max(1.0, Run.Size());
			Out.Flow = A.Lake != INDEX_NONE && B.Lake != INDEX_NONE ? FVector::ZeroVector
				: Run.GetSafeNormal() * FMath::Min(300.0, 90.0 + Slope * 400.0);
		}
	}
	const int32 Lake = LakeAt(Dir);
	if (Lake != INDEX_NONE && (!bWet || Lakes[Lake].Level >= Out.Level))
	{
		bWet = true;
		Out.Level = Lakes[Lake].Level;
		Out.Flow = FVector::ZeroVector;
		Out.bLake = true;
		Out.bFall = false;
	}
	return bWet;
}

double FPlanetHydrology::BankDistance(const FVector& Dir) const
{
	double Best = Influence;
	if (const TArray<FSegment>* Segments = Near(Dir))
	{
		const FVector P = Dir * Radius;
		for (const FSegment& Segment : *Segments)
		{
			double Distance, T;
			if (!Project(Segment, P, Distance, T)) continue;
			const TArray<FPlanetRiverNode>& Nodes = Courses[Segment.Course].Nodes;
			Best = FMath::Min(Best, Distance - FMath::Lerp(Nodes[Segment.Node].HalfWidth, Nodes[Segment.Node + 1].HalfWidth, T));
		}
	}
	return Best;
}

namespace
{
	/** Adds a triangle facing Outward (Unreal's front face normal is (V1-V2)x(V0-V2)). */
	void AddFace(FPlanetSheet& Sheet, int32 A, int32 B, int32 C, const FVector& Outward)
	{
		const FVector Face = FVector::CrossProduct(Sheet.Vertices[B] - Sheet.Vertices[C], Sheet.Vertices[A] - Sheet.Vertices[C]);
		if (FVector::DotProduct(Face, Outward) < 0.0) Swap(B, C);
		Sheet.Triangles.Append({ A, B, C });
	}

	int32 AddWaterVertex(FPlanetSheet& Sheet, const FVector& P, const FVector& Normal, const FLinearColor& Color, const FVector& Flow, double Speed)
	{
		Sheet.Normals.Add(Normal);
		Sheet.Colors.Add(Color);
		Sheet.FlowXY.Emplace(Flow.X, Flow.Y);
		Sheet.FlowZ.Emplace(Flow.Z, Speed);
		return Sheet.Vertices.Add(P - Sheet.Center);
	}
}

TArray<FPlanetSheet> FPlanetHydrology::Sheets(FRelief Height, TFunctionRef<FVector2f(const FVector&)> Look) const
{
	TArray<FPlanetSheet> Out;
	for (const FPlanetCourse& Course : Courses)
	{
		const TArray<FPlanetRiverNode>& Nodes = Course.Nodes;
		const int32 Count = Nodes.Num();
		constexpr int32 Across = 5;
		if (Count < 2) continue;
		for (int32 Start = 0; Start + 1 < Count; Start += Piece)
		{
		const int32 Stop = FMath::Min(Start + Piece, Count - 1);   // shared with the next piece
		const FPlanetRiverNode& Middle = Nodes[(Start + Stop) / 2];
		FPlanetSheet Sheet;
		Sheet.bRibbon = true;
		Sheet.Center = Middle.Dir * (Radius + Middle.Level);
		auto At = [&](int32 i) { return Nodes[i].Dir * (Radius + Nodes[i].Level); };
		for (int32 i = Start; i <= Stop; ++i)
		{
			const FPlanetRiverNode& Node = Nodes[i];
			const int32 Before = FMath::Max(0, i - 1), After = FMath::Min(Count - 1, i + 1);
			// Beside a fall, the reach on its own side: across the drop the surface would be shaded as a wall.
			const FVector Along = At(Node.bFall && i > 0 ? i : After) - At(i > 0 && Nodes[i - 1].bFall ? i : Before);
			// Across the course, measured on the ground: at a fall the line between two points is almost vertical.
			FVector Run2 = Nodes[After].Dir - Nodes[Before].Dir;
			if (Node.bFall && i > 0) Run2 = Node.Dir - Nodes[Before].Dir;
			else if (i > 0 && Nodes[i - 1].bFall) Run2 = Nodes[After].Dir - Node.Dir;
			const FVector Side = FVector::CrossProduct(Node.Dir, Run2).GetSafeNormal(Tiny);
			FVector Normal = FVector::CrossProduct(Along, Side).GetSafeNormal();
			if (FVector::DotProduct(Normal, Node.Dir) < 0.0) Normal = -Normal;

			// The reach leaving this point gives the speed and the white of the water.
			const int32 From = FMath::Min(i, Count - 2);
			const FVector Run = At(From + 1) - At(From);
			const double Slope = (Nodes[From].Level - Nodes[From + 1].Level) / FMath::Max(1.0, FVector::Dist(Nodes[From].Dir, Nodes[From + 1].Dir) * Radius);
			const bool bStill = Node.Lake != INDEX_NONE;
			// Torn foam at most: whiter, a steep reach is a blank panel. Only the falling sheet is all white.
			double White = 0.55 * FMath::Clamp((Slope - 0.15) / 0.45, 0.0, 1.0);
			double Speed = bStill ? 0.0 : FMath::Min(3.0, 0.9 + Slope * 4.0);
			if (Node.bFall)
			{
				White = 0.5;
				Speed = 6.0;
			}
			else
			{
				// The foam thins out over the pool.
				constexpr double Froth[] = { 0.65, 0.5, 0.35, 0.18 };
				for (int32 k = 0; k < 4; ++k) if (i > k && Nodes[i - 1 - k].bFall) { White = FMath::Max(White, Froth[k]); break; }
			}
			const FVector2f Water = Look(Node.Dir);
			const FLinearColor Color(float(White), Water.X, Water.Y, 1.f);

			// Past the channel on each side, so that the bank hides the edge.
			// The first metres of a spring are a thread of water.
			const double Grown = FMath::Min(1.0, 0.15 + 0.2 * i);
			// At the lip the water draws in to the width of the falling sheet: wider, its corners hung in the air.
			const double Edge = (Node.bFall ? Node.HalfWidth * 0.65 : Node.HalfWidth + 160.0) * Grown, Inner = (Node.bFall ? 0.325 : 0.9) * Node.HalfWidth * Grown;
			const double Offsets[Across] = { -Edge, -Inner, 0.0, Inner, Edge };
			const bool bByFall = Node.bFall || (i > 0 && Nodes[i - 1].bFall);
			for (const double Offset : Offsets)
			{
				const FVector Dir = (Node.Dir + Side * (Offset / Radius)).GetSafeNormal();
				// On a bend of a steep course the banks follow the reach nearest the point, a little lower.
				double Level = Node.Level, Reach;
				if (!bByFall && ReachLevel(Dir, Reach)) Level = FMath::Min(Level, Reach);
				// The edge dives into the bank: level, it drew its own straight sides over the shore.
				if (!bByFall && FMath::Abs(Offset) > Node.HalfWidth) Level -= 45.0;
				AddWaterVertex(Sheet, Dir * (Radius + Level), Normal, Color, Run.GetSafeNormal(), Speed);
			}
		}
		for (int32 i = Start; i < Stop; ++i)
		{
			// The sea takes over near its level, a lake draws its own face, and a fall its own sheet.
			if (Nodes[i].bFall || FMath::Max(Nodes[i].Level, Nodes[i + 1].Level) < 40.0) continue;
			if (Nodes[i].Lake != INDEX_NONE && Nodes[i + 1].Lake != INDEX_NONE) continue;
			const FVector Outward = Sheet.Normals[(i - Start) * Across + 2];
			for (int32 k = 0; k + 1 < Across; ++k)
			{
				const int32 A = (i - Start) * Across + k, B = A + Across;
				AddFace(Sheet, A, A + 1, B, Outward);
				AddFace(Sheet, A + 1, B + 1, B, Outward);
			}
		}
		if (Sheet.Triangles.Num() > 0) Out.Add(MoveTemp(Sheet));
		}

		// The falling water: thrown over the lip, so it curves in front of the rock, and drawn in at the sides.
		for (int32 i = 0; i + 1 < Count; ++i)
		{
			const FPlanetRiverNode& Lip = Nodes[i];
			if (!Lip.bFall) continue;
			const FPlanetRiverNode& Foot = Nodes[i + 1];
			FPlanetSheet Nappe;
			Nappe.Center = Lip.Dir * (Radius + Lip.Level);
			FVector Ahead = Foot.Dir - Lip.Dir;
			Ahead = (Ahead - Lip.Dir * FVector::DotProduct(Ahead, Lip.Dir)).GetSafeNormal(Tiny);
			const FVector Side = FVector::CrossProduct(Lip.Dir, Ahead).GetSafeNormal();
			const double Drop = Lip.Level - Foot.Level;
			const double Reach = FVector::Dist(Lip.Dir, Foot.Dir) * Radius + 80.0;
			const FVector2f Water = Look(Lip.Dir);
			const FLinearColor Color(1.f, Water.X, Water.Y, 1.f);
			constexpr int32 Rows = 8;
			for (int32 Row = 0; Row <= Rows; ++Row)
			{
				const double S = double(Row) / Rows;
				const FVector Flow = (Ahead * Reach - Lip.Dir * (2.0 * S * Drop)).GetSafeNormal();
				for (int32 k = 0; k < Across; ++k)
				{
					// From -1 to 1 across; the middle bulges forward.
					const double Aside = k * 0.5 - 1.0;
					const double Forward = Reach * S + 60.0 * (1.0 - Aside * Aside) * S;
					const FVector Dir = (Lip.Dir + (Ahead * Forward + Side * (Aside * Lip.HalfWidth * (0.65 - 0.1 * S))) / Radius).GetSafeNormal();
					AddWaterVertex(Nappe, Dir * (Radius + Lip.Level - Drop * S * S), Ahead, Color, Flow, 6.0);
				}
			}
			for (int32 Row = 0; Row < Rows; ++Row)
			{
				for (int32 k = 0; k + 1 < Across; ++k)
				{
					const int32 A = Row * Across + k, B = A + Across;
					AddFace(Nappe, A, A + 1, B, Ahead + Lip.Dir);
					AddFace(Nappe, A + 1, B + 1, B, Ahead + Lip.Dir);
				}
			}
			Out.Add(MoveTemp(Nappe));
		}
	}

	for (const FPlanetLake& Lake : Lakes)
	{
		FPlanetSheet Sheet;
		Sheet.Center = Lake.Dir * (Radius + Lake.Level);
		auto DirOf = [&](double X, double Y) { return (Lake.Dir + (Lake.East * X + Lake.North * Y) * (Lake.Cell / Radius)).GetSafeNormal(); };
		const FVector2f Water = Look(Lake.Dir);
		const FLinearColor Color(0.f, Water.X, Water.Y, 1.f);
		// Around the way out wide cells are cut small, so that the water stops at the rim.
		const int32 Parts = FMath::Max(1, FMath::RoundToInt32(Lake.Cell / Step));
		TMap<FIntPoint, int32> Corners;   // in parts of a cell
		auto Corner = [&](int32 X, int32 Y)
		{
			if (const int32* Known = Corners.Find(FIntPoint(X, Y))) return *Known;
			const FVector Dir = DirOf(double(X) / Parts - 0.5, double(Y) / Parts - 0.5);
			return Corners.Add(FIntPoint(X, Y), AddWaterVertex(Sheet, Dir * (Radius + Lake.Level), Dir, Color, FVector::ZeroVector, 0.0));
		};
		auto Quad = [&](int32 X, int32 Y, int32 Size)
		{
			const int32 A = Corner(X, Y), B = Corner(X + Size, Y), C = Corner(X, Y + Size), D = Corner(X + Size, Y + Size);
			AddFace(Sheet, A, B, C, Lake.Dir);
			AddFace(Sheet, B, D, C, Lake.Dir);
		};
		for (const FIntPoint& Cell : Lake.Face)
		{
			const FVector Middle = DirOf(Cell.X, Cell.Y);
			const int32 Top = LakeAt(Middle);
			if (Top != INDEX_NONE && Lakes[Top].Level > Lake.Level + 1.0 && Lake.Cells.Contains(Cell)) continue;
			const bool bGate = !Lake.Through.IsZero() && FVector::Dist(Middle, Lake.Gate) * Radius < 5.0 * Lake.Cell;
			if (!bGate)
			{
				Quad(Cell.X * Parts, Cell.Y * Parts, Parts);
				continue;
			}
			for (int32 k = 0; k < Parts * Parts; ++k)
			{
				const int32 X = Cell.X * Parts + k % Parts, Y = Cell.Y * Parts + k / Parts;
				if (!Lake.Beyond(DirOf((X + 0.5) / Parts - 0.5, (Y + 0.5) / Parts - 0.5), Radius)) Quad(X, Y, 1);
			}
		}
		if (Sheet.Triangles.Num() > 0) Out.Add(MoveTemp(Sheet));
	}
	return Out;
}
