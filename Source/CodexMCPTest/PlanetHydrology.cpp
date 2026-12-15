#include "PlanetHydrology.h"

namespace
{
	constexpr double UnderGround = 40.0;          // the water runs this far under the ground it found, cm
	constexpr double FloodCell = 600.0;
	constexpr int32 FloodLimit = 4000;     // cells: a lake some 400 m across
	constexpr double LakeMin = 100.0;      // a shallower hollow is just cut through
	constexpr double HighestFall = 1200.0; // a higher drop falls in several steps
	constexpr double PoolDepth = 150.0;
	constexpr int32 MaxSteps = 1500;

	FVector Aside(const FVector& Dir, const FVector& T, const FVector& B, double X, double Y, double Radius)
	{
		return (Dir + (T * X + B * Y) / Radius).GetSafeNormal();
	}

	FIntVector Bucket(const FVector& P)
	{
		constexpr double Size = FPlanetHydrology::Influence;
		return FIntVector(FMath::FloorToInt32(P.X / Size), FMath::FloorToInt32(P.Y / Size), FMath::FloorToInt32(P.Z / Size));
	}

	struct FFlood
	{
		TArray<FVector> Path;   // from the hollow to the way out, both ends excluded and included
		FPlanetLake Lake;
		bool bOut = false;
	};

	/** Fills the hollow around Pit like water would, until it finds a way down on the other side of the rim. */
	FFlood Flood(FPlanetHydrology::FRelief Height, const FVector& Pit, double Radius)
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
		if (Out.bOut)
		{
			for (FIntPoint P = Exit; P != FIntPoint(0, 0); P = Parent[P]) Out.Path.Insert(DirOf(P), 0);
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
		// One cell of margin: the shore lies where the ground meets the level, not on the grid.
		for (int32 y = -1; y <= 1; ++y)
		{
			for (int32 x = -1; x <= 1; ++x)
			{
				if (Lake.Cells.Contains(At + FIntPoint(x, y))) return true;
			}
		}
		return false;
	}
}

void FPlanetHydrology::Build(FRelief Height, double InRadius, const TArray<FVector>& Sources)
{
	Radius = InRadius;
	Courses.Reset();
	Lakes.Reset();
	Falls.Reset();
	Index.Reset();
	for (const FVector& Source : Sources) Trace(Height, Source);
	Finish();
}

bool FPlanetHydrology::Trace(FRelief Height, const FVector& Source)
{
	TArray<FVector> Path;
	TArray<int32> Lake;
	FPlanetCourse Course;
	Course.End = EPlanetCourseEnd::Lake;
	double Floor = -UE_BIG_NUMBER;   // the level the course must end at

	FVector Dir = Source.GetSafeNormal();
	for (int32 Guard = 0; Guard < MaxSteps; ++Guard)
	{
		const double Here = Height(Dir);
		if (Here <= 0.0)
		{
			Path.Add(Dir);
			Lake.Add(INDEX_NONE);
			Course.End = EPlanetCourseEnd::Sea;
			Floor = 0.0;
			break;
		}

		// A course already runs here: flow into it.
		double Best = FMath::Square(1.5 * Step / Radius);
		for (int32 c = 0; c < Courses.Num(); ++c)
		{
			const TArray<FPlanetRiverNode>& Nodes = Courses[c].Nodes;
			for (int32 n = 0; n < Nodes.Num(); ++n)
			{
				const double D = FVector::DistSquared(Nodes[n].Dir, Dir);
				if (D < Best && Nodes[n].Level <= Here + 100.0)
				{
					Best = D;
					Course.Joins = c;
					Course.JoinNode = n;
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

		FFlood Hollow = Flood(Height, Dir, Radius);
		int32 Filled = INDEX_NONE;
		if (!Hollow.bOut || (Hollow.Lake.Level - Here >= LakeMin && Hollow.Lake.Cells.Num() >= 4))
		{
			Filled = Lakes.Add(Hollow.Lake);
			Lake.Last() = Filled;
		}
		if (!Hollow.bOut)
		{
			Floor = Hollow.Lake.Level;
			break;
		}
		const FVector Exit = Hollow.Path.Pop();
		for (const FVector& P : Hollow.Path)
		{
			Path.Add(P);
			Lake.Add(Filled != INDEX_NONE && InCells(Lakes[Filled], P, Radius) && Height(P) < Lakes[Filled].Level ? Filled : INDEX_NONE);
		}
		Dir = Exit;
	}
	if (Path.Num() < 3) return false;

	// The search steps in sixteen directions: round off its zigzags.
	for (int32 Pass = 0; Pass < 2; ++Pass)
	{
		TArray<FVector> Smooth = Path;
		for (int32 i = 1; i + 1 < Path.Num(); ++i)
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
			for (int32 j = i - 1; j >= 0 && Level[j] < Level[i]; --j) Level[j] = Level[i];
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
		Node.HalfWidth = FMath::Min(800.0, 150.0 + Root * 18.0);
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
	Courses.Add(MoveTemp(Course));
	return true;
}

void FPlanetHydrology::Finish()
{
	// A river carries what its tributaries bring: they were all traced after it.
	for (int32 c = Courses.Num() - 1; c >= 0; --c)
	{
		const FPlanetCourse& Tributary = Courses[c];
		if (Tributary.Joins == INDEX_NONE) continue;
		const double Brought = Tributary.Nodes.Last().HalfWidth;
		TArray<FPlanetRiverNode>& Into = Courses[Tributary.Joins].Nodes;
		for (int32 n = Tributary.JoinNode; n < Into.Num(); ++n)
		{
			Into[n].HalfWidth = FMath::Min(1000.0, FMath::Sqrt(FMath::Square(Into[n].HalfWidth) + FMath::Square(Brought)));
		}
	}

	for (int32 c = 0; c < Courses.Num(); ++c)
	{
		const TArray<FPlanetRiverNode>& Nodes = Courses[c].Nodes;
		for (int32 n = 0; n + 1 < Nodes.Num(); ++n)
		{
			const FVector A = Nodes[n].Dir * Radius, B = Nodes[n + 1].Dir * Radius;
			const FIntVector Low = Bucket(A.ComponentMin(B) - FVector(Influence)), High = Bucket(A.ComponentMax(B) + FVector(Influence));
			for (int32 z = Low.Z; z <= High.Z; ++z)
			{
				for (int32 y = Low.Y; y <= High.Y; ++y)
				{
					for (int32 x = Low.X; x <= High.X; ++x) Index.FindOrAdd(FIntVector(x, y, z)).Add({ c, n });
				}
			}
		}
	}
}

const TArray<FPlanetHydrology::FSegment>* FPlanetHydrology::Near(const FVector& Dir) const
{
	return Index.Find(Bucket(Dir * Radius));
}

int32 FPlanetHydrology::LakeAt(const FVector& Dir) const
{
	for (int32 i = 0; i < Lakes.Num(); ++i)
	{
		if (InCells(Lakes[i], Dir, Radius)) return i;
	}
	return INDEX_NONE;
}

bool FPlanetHydrology::Project(const FSegment& Segment, const FVector& P, double& Distance, double& Along) const
{
	const TArray<FPlanetRiverNode>& Nodes = Courses[Segment.Course].Nodes;
	const int32 n = Segment.Node;
	const FVector A = Nodes[n].Dir * Radius, AB = Nodes[n + 1].Dir * Radius - A;
	const double Length = AB.SizeSquared();
	const double T = Length > 1.0 ? FVector::DotProduct(P - A, AB) / Length : 0.0;
	// The two levels of a fall must not reach past its lip: no round ends there.
	const bool bFromLip = Nodes[n].bFall || (n > 0 && Nodes[n - 1].bFall);
	const bool bToLip = Nodes[n].bFall || Nodes[n + 1].bFall;
	if ((T < 0.0 && bFromLip) || (T > 1.0 && bToLip)) return false;
	Along = FMath::Clamp(T, 0.0, 1.0);
	Distance = FVector::Dist(P, A + AB * Along);
	return true;
}

double FPlanetHydrology::Carve(const FVector& Dir, double Height) const
{
	const TArray<FSegment>* Segments = Near(Dir);
	if (!Segments) return Height;
	const FVector P = Dir * Radius;
	double Cut = Height, Levee = -UE_BIG_NUMBER;
	bool bChannel = false;
	for (const FSegment& Segment : *Segments)
	{
		double Distance, T;
		if (!Project(Segment, P, Distance, T)) continue;
		const FPlanetRiverNode& A = Courses[Segment.Course].Nodes[Segment.Node];
		const FPlanetRiverNode& B = Courses[Segment.Course].Nodes[Segment.Node + 1];
		const double Level = FMath::Lerp(A.Level, B.Level, T);
		const double Half = FMath::Lerp(A.HalfWidth, B.HalfWidth, T);
		if (Distance < Half)
		{
			bChannel = true;
			Cut = FMath::Min(Cut, Level - FMath::Lerp(A.Depth, B.Depth, T) * (1.0 - FMath::Square(Distance / Half)));
			continue;
		}
		const double Beside = Distance - Half;
		if (Beside > Influence) continue;
		// The valley side: gentle by the water, then so steep that nothing is cut at the edge of its reach.
		Cut = FMath::Min(Cut, Level + Beside * 0.6 + FMath::Square(FMath::Square(Beside / 1500.0)) * 200.0);
		if (Beside < 300.0 && Level > 20.0) Levee = FMath::Max(Levee, Level + FMath::Min(Beside * 0.5, 60.0));
	}
	// Where the ground falls away beside the water, a low bank holds it.
	return !bChannel && Levee > Cut && LakeAt(Dir) == INDEX_NONE ? Levee : Cut;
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
