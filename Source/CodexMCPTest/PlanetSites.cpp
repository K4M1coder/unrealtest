#include "PlanetSites.h"
#include "PlanetCaves.h"
#include "Misc/ScopeLock.h"

namespace PlanetSites
{
namespace
{
	constexpr double MaxStep = 50.0;      // height difference over 3 m that a camp or a strip accepts, cm
	constexpr double DryMargin = 60.0;    // above the water, cm
	constexpr double MaxBack = 1200.0;    // longest part of a dock over the land, cm
	constexpr double SpawnClear = 6000.0; // around the landing site, where the vehicles are parked, cm

	bool Dry(const FPlanetShape& Shape, const FVector& Dir, double& OutHeight)
	{
		OutHeight = Shape.Height(Dir);
		return OutHeight > Shape.WaterLevel(Dir) + DryMargin;
	}

	/** Dry and gentle over a rectangle of half sides HalfX and HalfY, looked at every 3 m. */
	bool Gentle(const FPlanetShape& Shape, const FSite& Site, double HalfX, double HalfY)
	{
		const int32 Nx = FMath::RoundToInt32(HalfX * 2.0 / 300.0), Ny = FMath::RoundToInt32(HalfY * 2.0 / 300.0);
		TArray<double> Last;
		Last.SetNum(Ny + 1);
		for (int32 x = 0; x <= Nx; ++x)
		{
			double Beside = 0.0;
			for (int32 y = 0; y <= Ny; ++y)
			{
				double H = 0.0;
				if (!Dry(Shape, Site.At(Shape.Radius, x * 300.0 - HalfX, y * 300.0 - HalfY), H)) return false;
				if (x > 0 && FMath::Abs(H - Last[y]) > MaxStep) return false;
				if (y > 0 && FMath::Abs(H - Beside) > MaxStep) return false;
				Beside = Last[y] = H;
			}
		}
		return true;
	}

	/** A dock where the sample points straddle a shore with deep water in front of it. */
	bool TryDock(const FPlanetShape& Shape, const FVector& Wet, const FVector& Land, FSite& Site)
	{
		const double R = Shape.Radius;
		FVector A = Wet, B = Land;
		for (int32 i = 0; i < 24; ++i)
		{
			const FVector M = (A + B).GetSafeNormal();
			(Shape.Height(M) < Shape.WaterLevel(M) ? A : B) = M;
		}
		Site.Dir = B;
		const FVector N = Shape.Normal(B, 500.0);
		Site.Forward = N - B * FVector::DotProduct(N, B);   // downhill
		if (!Site.Forward.Normalize()) return false;
		const FVector End = Site.At(R, DockLength, 0.0);
		const double Water = Shape.WaterLevel(End);
		const double Deep = Water - Shape.Height(End);
		if (Deep < 150.0 || Deep > 900.0 || FMath::Abs(Water - Shape.WaterLevel(B)) > 20.0) return false;
		Site.Level = Water + DockHeight;
		// Inland until the ground comes up to the deck.
		for (double X = 0.0; X <= MaxBack; X += 25.0)
		{
			const double H = Shape.Height(Site.At(R, -X, 0.0));
			if (H < Site.Level - 30.0) continue;
			Site.Back = X;
			return H <= Site.Level - 8.0;
		}
		return false;
	}

	/** Lays pieces in the frame of a site. */
	struct FLayer
	{
		const FPlanetShape& Shape;
		const FSite& Site;
		TArray<FPiece>& Out;

		double Ground(double X, double Y) const { return Shape.Height(Site.At(Shape.Radius, X, Y)); }

		/** A box at X, Y and Height cm above sea level, turned in the frame of the place (X along the site). */
		void Add(EPart Part, double X, double Y, double Height, const FRotator& Turn, const FVector& Size)
		{
			const FVector Up = Site.At(Shape.Radius, X, Y);
			const FQuat Frame = FRotationMatrix::MakeFromZX(Up, Site.Forward).ToQuat();
			FPiece& P = Out.AddDefaulted_GetRef();
			P.Part = Part;
			P.Place = FTransform(Frame * Turn.Quaternion(), Up * (Shape.Radius + Height));
			P.Size = Size;
		}
		/** Standing: from Bottom to Top, cm above sea level. */
		void Stand(EPart Part, double X, double Y, double Bottom, double Top, double Yaw, double Wide, double Thick)
		{
			Add(Part, X, Y, (Bottom + Top) * 0.5, FRotator(90.0, Yaw, 0.0), FVector(Top - Bottom, Wide, Thick));
		}
	};

	void BuildCamp(FLayer& L, FRandomStream& Rng)
	{
		for (int32 i = 0; i < 9; ++i)
		{
			const double A = 2.0 * PI * i / 9.0, X = 60.0 * FMath::Cos(A), Y = 60.0 * FMath::Sin(A);
			L.Add(EPart::Stone, X, Y, L.Ground(X, Y) + 6.0, FRotator(0.0, Rng.FRand() * 360.0, 0.0), FVector(34.0, 28.0, 24.0));
		}
		for (int32 i = 0; i < 3; ++i) L.Add(EPart::Log, 0.0, 0.0, L.Ground(0.0, 0.0) + 8.0 + 7.0 * i, FRotator(0.0, 60.0 * i + 10.0, 0.0), FVector(80.0, 11.0, 11.0));
		// Seats around the fire, open towards the shelter.
		for (const double Deg : { -80.0, 0.0, 80.0 })
		{
			const double A = FMath::DegreesToRadians(Deg), X = 210.0 * FMath::Cos(A), Y = 210.0 * FMath::Sin(A);
			L.Add(EPart::Log, X, Y, L.Ground(X, Y) + 14.0, FRotator(0.0, Deg + 90.0, 0.0), FVector(200.0, 36.0, 36.0));
		}
		// Lean-to: two posts, a ridge, a roof of planks down to the ground behind.
		const double Base = L.Ground(-340.0, 0.0), Ridge = Base + 200.0;
		for (const double Y : { -150.0, 150.0 }) L.Stand(EPart::Log, -340.0, Y, L.Ground(-340.0, Y) - 40.0, Ridge + 15.0, 0.0, 15.0, 15.0);
		L.Add(EPart::Log, -340.0, 0.0, Ridge, FRotator(0.0, 90.0, 0.0), FVector(350.0, 14.0, 14.0));
		const double Foot = L.Ground(-560.0, 0.0) - 20.0, Run = 240.0, Rise = Ridge + 18.0 - Foot;
		for (int32 i = 0; i < 12; ++i)
		{
			L.Add(EPart::Plank, -445.0, -154.0 + 28.0 * i, (Ridge + 18.0 + Foot) * 0.5,
				FRotator(FMath::RadiansToDegrees(FMath::Atan2(Rise, Run)), 0.0, 0.0), FVector(FMath::Sqrt(Run * Run + Rise * Rise), 29.0, 5.0));
		}
		// Firewood.
		const double Wood = L.Ground(-40.0, 420.0);
		for (int32 Row = 0; Row < 3; ++Row)
		{
			for (int32 i = 0; i < 4 - Row; ++i)
			{
				L.Add(EPart::Log, -40.0, 420.0 + (i - 0.5 * (3 - Row)) * 19.0, Wood + 8.0 + 16.0 * Row, FRotator(0.0, Rng.FRandRange(-4.0f, 4.0f), 0.0), FVector(110.0, 18.0, 18.0));
			}
		}
	}

	void BuildDock(FLayer& L, FRandomStream& Rng)
	{
		const double From = -L.Site.Back, Level = L.Site.Level;
		const int32 Planks = FMath::CeilToInt32((DockLength - From) / 32.0);
		for (int32 i = 0; i < Planks; ++i)
		{
			L.Add(EPart::Plank, From + 15.0 + 32.0 * i, Rng.FRandRange(-5.0f, 5.0f), Level, FRotator(0.0, 90.0, 0.0), FVector(DockWidth, 30.0, 6.0));
		}
		for (double X = From + 180.0; X <= DockLength - 140.0; X += 300.0)
		{
			for (const double Y : { -115.0, 115.0 }) L.Add(EPart::Log, X, Y, Level - 11.0, FRotator::ZeroRotator, FVector(305.0, 16.0, 16.0));
		}
		for (double X = DockLength - 30.0; X > From + 60.0; X -= 300.0)
		{
			for (const double Y : { -140.0, 140.0 }) L.Stand(EPart::Log, X, Y, L.Ground(X, Y) - 60.0, Level + 70.0, 0.0, 22.0, 22.0);
		}
	}

	void BuildStrip(FLayer& L, FRandomStream& Rng)
	{
		const double HalfX = StripLength * 0.5, HalfY = StripWidth * 0.5;
		for (int32 i = 0; i <= 12; ++i)
		{
			const double X = -HalfX + StripLength * i / 12.0;
			for (const double Y : { -HalfY, HalfY })
			{
				L.Add(EPart::Stone, X, Y, L.Ground(X, Y) + 14.0, FRotator(0.0, Rng.FRand() * 360.0, 0.0), FVector(80.0, 60.0, 55.0));
			}
		}
		// Threshold bars at both ends.
		for (const double End : { -1.0, 1.0 })
		{
			for (int32 i = 0; i < 8; ++i)
			{
				const double X = End * (HalfX - 250.0), Y = (i - 3.5) * 240.0;
				const double Pitch = FMath::RadiansToDegrees(FMath::Atan2(L.Ground(X + 150.0, Y) - L.Ground(X - 150.0, Y), 300.0));
				L.Add(EPart::Plank, X, Y, L.Ground(X, Y) + 5.0, FRotator(Pitch, 0.0, 0.0), FVector(300.0, 60.0, 6.0));
			}
		}
		// A mast, and a fence behind it.
		const double Side = HalfY + 250.0;
		L.Stand(EPart::Log, 0.0, Side, L.Ground(0.0, Side) - 60.0, L.Ground(0.0, Side) + 550.0, 0.0, 18.0, 18.0);
		for (int32 i = -3; i <= 3; ++i)
		{
			const double X = i * 290.0;
			L.Add(EPart::Fence, X, Side + 60.0, L.Ground(X, Side + 60.0) + 62.0, FRotator::ZeroRotator, FVector(290.0, 21.0, 167.0));
		}
	}

	void BuildRuins(FLayer& L, FRandomStream& Rng)
	{
		constexpr int32 Stones = 10;
		constexpr double Ring = 560.0;
		double X[Stones], Y[Stones], G[Stones], Top = -1.0e30;
		bool bUp[Stones], bLow[Stones];
		for (int32 i = 0; i < Stones; ++i)
		{
			const double A = 2.0 * PI * i / Stones;
			X[i] = Ring * FMath::Cos(A);
			Y[i] = Ring * FMath::Sin(A);
			G[i] = L.Ground(X[i], Y[i]);
			bUp[i] = Rng.FRand() > 0.3f;
			bLow[i] = Rng.FRand() < 0.35f;
			Top = FMath::Max(Top, G[i] + 270.0);
		}
		bUp[0] = bUp[1] = true;   // always a gate left
		bLow[0] = bLow[1] = false;
		for (int32 i = 0; i < Stones; ++i)
		{
			const double Yaw = 360.0 * i / Stones;
			if (bUp[i]) L.Stand(EPart::Block, X[i], Y[i], G[i] - 60.0, Top - (bLow[i] ? Rng.FRandRange(60.0f, 140.0f) : 0.0), Yaw, 130.0, 80.0);
			else L.Add(EPart::Block, X[i] * 1.15, Y[i] * 1.15, L.Ground(X[i] * 1.15, Y[i] * 1.15) + 25.0, FRotator(0.0, Yaw + Rng.FRandRange(-30.0f, 30.0f), 0.0), FVector(290.0, 130.0, 80.0));
			// Stones still lying across two whole ones.
			const int32 Next = (i + 1) % Stones;
			if (bUp[i] && bUp[Next] && !bLow[i] && !bLow[Next])
			{
				L.Add(EPart::Block, (X[i] + X[Next]) * 0.5, (Y[i] + Y[Next]) * 0.5, Top + 22.0, FRotator(0.0, Yaw + 180.0 / Stones + 90.0, 0.0), FVector(440.0, 110.0, 62.0));
			}
		}
		L.Add(EPart::Block, 0.0, 0.0, L.Ground(0.0, 0.0) + 35.0, FRotator(0.0, 20.0, 0.0), FVector(240.0, 130.0, 90.0));
		// What is left of a wall: two courses, the upper one broken.
		for (int32 i = 0; i < 7; ++i)
		{
			const double Px = -300.0 + 95.0 * i, H = L.Ground(Px, -250.0);
			L.Add(EPart::Stone, Px, -250.0, H + 18.0, FRotator(0.0, Rng.FRandRange(-8.0f, 8.0f), 0.0), FVector(105.0, 70.0, 60.0));
			if (Rng.FRand() < 0.55f) L.Add(EPart::Stone, Px + 20.0, -250.0, H + 62.0, FRotator(0.0, Rng.FRandRange(-12.0f, 12.0f), 0.0), FVector(95.0, 62.0, 50.0));
		}
	}

	/** Boulders along both sides of a cave's mouth; the tunnel itself is PlanetCaves::Build. */
	void BuildMouth(FLayer& L, FRandomStream& Rng)
	{
		// Fallen from the brow: heaps at its feet, a few strays farther out, never a row. One side holds more than the other.
		const double Fuller = Rng.FRand() < 0.5f ? -1.0 : 1.0;
		for (const double Side : { -1.0, 1.0 })
		{
			const int32 Heaps = Side == Fuller ? 3 : 2;
			for (int32 h = 0; h < Heaps; ++h)
			{
				const double Hx = Rng.FRandRange(-60.0f, 820.0f), Out = 70.0 + 190.0 * FMath::Square(Rng.FRand());
				const int32 Stones = Rng.RandRange(3, 6);
				for (int32 i = 0; i < Stones; ++i)
				{
					// The first is the big one, the others lie against it.
					const double Big = i == 0 ? Rng.FRandRange(0.9f, 2.1f) : FMath::Lerp(0.18, 0.8, FMath::Square(Rng.FRand()));
					const double X = Hx + (i == 0 ? 0.0 : Rng.FRandRange(-130.0f, 130.0f));
					const double Y = Side * (PlanetCaves::HalfWidth(L.Site, 0.0) + 45.0 * Big + Out + (i == 0 ? 0.0 : Rng.FRandRange(-60.0f, 110.0f)));
					const FVector Size = FVector(120.0 * Rng.FRandRange(0.8f, 1.3f), 95.0 * Rng.FRandRange(0.8f, 1.3f), 90.0 * Rng.FRandRange(0.6f, 1.1f)) * Big;
					L.Add(EPart::Stone, X, Y, L.Ground(X, Y) + 0.12 * Size.Z, FRotator(Rng.FRandRange(-22.0f, 22.0f), Rng.FRand() * 360.0, Rng.FRandRange(-14.0f, 14.0f)), Size);
				}
			}
		}
	}
}
}

const TCHAR* PlanetSites::KindName(EKind Kind)
{
	switch (Kind)
	{
	case EKind::Camp: return TEXT("camp");
	case EKind::Dock: return TEXT("dock");
	case EKind::Strip: return TEXT("strip");
	case EKind::Ruins: return TEXT("ruins");
	case EKind::Cave: return TEXT("cave");
	default: return TEXT("");
	}
}

double PlanetSites::Reach(EKind Kind)
{
	switch (Kind)
	{
	case EKind::Strip: return 9600.0;
	case EKind::Dock: return 2500.0;
	case EKind::Cave: return 7500.0;
	default: return 1000.0;
	}
}

bool PlanetSites::InCell(const FPlanetShape& Shape, const FIntVector& Cell, FSite& Out)
{
	// Cubes of space cut by the sea-level sphere: which ones does not depend on who is looking.
	const FVector Middle = (FVector(Cell) + FVector(0.5)) * CellSize;
	if (FMath::Abs(Middle.Size() - Shape.Radius) > CellSize * 0.5) return false;
	Out = FSite();
	Out.Seed = int32(HashCombineFast(GetTypeHash(Cell), uint32(Shape.Seed) * 2654435761u));
	FRandomStream Rng(Out.Seed);
	if (Rng.FRand() > 0.8f) return false;
	const FVector Centre = Middle.GetSafeNormal();
	FVector T, B;
	Centre.FindBestAxisVectors(T, B);
	auto Somewhere = [&](double Share)
	{
		const double S = CellSize * Share / Shape.Radius;
		const double U = Rng.FRandRange(-1.0f, 1.0f), V = Rng.FRandRange(-1.0f, 1.0f);
		return (Centre + (T * U + B * V) * S).GetSafeNormal();
	};

	// A shore is rare: it always gets its dock when one fits.
	TArray<FVector, TInlineAllocator<10>> Wet, Land;
	for (int32 i = 0; i < 10; ++i)
	{
		const FVector D = Somewhere(0.35);
		(Shape.Height(D) < Shape.WaterLevel(D) ? Wet : Land).Add(D);
	}
	if (Land.Num() == 0) return false;
	Out.Kind = EKind::Dock;
	for (int32 i = 0; i < FMath::Min(6, FMath::Max(Wet.Num(), Land.Num())) && Wet.Num() > 0; ++i)
	{
		if (TryDock(Shape, Wet[i % Wet.Num()], Land[i % Land.Num()], Out)) return true;
	}
	Out.Level = Out.Back = 0.0;

	// A hillside that can hold a cave is rare too.
	Out.Kind = EKind::Cave;
	for (int32 Try = 0; Try < 40; ++Try)
	{
		Out.Dir = Somewhere(0.2);
		const FVector N = Shape.Normal(Out.Dir, 800.0);
		const double Flat = FVector::DotProduct(N, Out.Dir);
		if (Flat > 0.965 || Flat < 0.75) continue;
		Out.Forward = (Out.Dir * Flat - N).GetSafeNormal();   // uphill
		Out.Level = Shape.Height(Out.Dir);
		Out.bStream = PlanetCaves::HasStream(Shape, Out);   // first: it decides the build the hill has to hold
		if (PlanetCaves::Fits(Shape, Out)) return true;
	}
	Out.Level = 0.0;
	Out.bStream = false;

	const float Wish = Rng.FRand();
	const EKind First = Wish < 0.3f ? EKind::Strip : Wish < 0.65f ? EKind::Camp : EKind::Ruins;
	for (int32 Try = 0; Try < 24; ++Try)
	{
		// A strip needs rare ground: after half of the tries, settle for something smaller.
		Out.Kind = First == EKind::Strip && Try >= 12 ? EKind::Camp : First;
		Out.Dir = Somewhere(0.2);
		const double Turn = 2.0 * PI * Rng.FRand();
		FVector E, F;
		Out.Dir.FindBestAxisVectors(E, F);
		Out.Forward = E * FMath::Cos(Turn) + F * FMath::Sin(Turn);
		const bool bStrip = Out.Kind == EKind::Strip;
		if (Gentle(Shape, Out, bStrip ? StripLength * 0.5 : 600.0, bStrip ? StripWidth * 0.5 : 600.0)) return true;
	}
	return false;
}

void PlanetSites::Build(const FPlanetShape& Shape, const FSite& Site, TArray<FPiece>& Out)
{
	Out.Reset();
	FLayer L{ Shape, Site, Out };
	FRandomStream Rng(Site.Seed);
	switch (Site.Kind)
	{
	case EKind::Camp: BuildCamp(L, Rng); break;
	case EKind::Dock: BuildDock(L, Rng); break;
	case EKind::Strip: BuildStrip(L, Rng); break;
	case EKind::Ruins: BuildRuins(L, Rng); break;
	case EKind::Cave: BuildMouth(L, Rng); break;
	default: break;
	}
}

double PlanetSites::OpenGround(const FPlanetShape& Shape, const FSite& Site, const TArray<FPiece>& Pieces, double X, double Y)
{
	const double Inner = Site.Kind == EKind::Camp ? 260.0 : 0.0, Outer = Site.Kind == EKind::Camp ? 1500.0 : 1800.0;
	const double Far = FMath::Sqrt(X * X + Y * Y);
	if (Far <= Inner || Far >= Outer) return 0.0;
	const FVector Dir = Site.At(Shape.Radius, X, Y);
	const double Height = Shape.Height(Dir);
	if (Height < Shape.WaterLevel(Dir) + 20.0) return 0.0;
	const FVector At = Dir * (Shape.Radius + Height);
	// A step around each piece stays free, wider at the camp where what lies about is long.
	const double Free = Site.Kind == EKind::Camp ? 110.0 : 45.0;
	for (const FPiece& P : Pieces)
	{
		const FVector Off = P.Place.InverseTransformPositionNoScale(At).GetAbs() - P.Size * 0.5;
		if (Off.GetMax() < Free) return 0.0;
	}
	return 1.0 - FMath::SmoothStep(Outer * 0.45, Outer, Far);
}

bool PlanetSites::Clears(const FSite& Site, double Radius, const FVector& Dir, bool bGrass)
{
	const FVector2D P = Site.Where(Radius, Dir);
	// Crowns and rocks reach farther than the blades.
	const double Margin = bGrass ? 0.0 : 600.0;
	switch (Site.Kind)
	{
	case EKind::Strip: return FMath::Abs(P.X) <= StripLength * 0.5 + Margin && FMath::Abs(P.Y) <= StripWidth * 0.5 + Margin;
	case EKind::Dock: return P.X >= -Site.Back - Margin && P.X <= DockLength + Margin && FMath::Abs(P.Y) <= DockWidth * 0.5 + Margin * 0.5;
	case EKind::Camp: return P.SizeSquared() <= FMath::Square(bGrass ? 330.0 : 1000.0);
	case EKind::Cave: return P.X >= -100.0 - Margin && P.X <= PlanetCaves::MouthEnd && FMath::Abs(P.Y) <= PlanetCaves::HalfWidth(Site, 0.0) + 40.0 + Margin * 0.5;
	case EKind::Ruins: return !bGrass && P.SizeSquared() <= FMath::Square(1000.0);
	default: return false;
	}
}

PlanetSites::FAtlas::FAtlas(const FPlanetShape& InShape) : Shape(InShape), Landing(InShape.FindSpawnDirection()) {}

void PlanetSites::FAtlas::Near(const FVector& Dir, double Range, TArray<FSite>& Out)
{
	Out.Reset();
	const FVector Here = Dir * Shape.Radius;
	const double Reach = Range + CellSize;   // a site strays from the middle of its cell
	const FIntVector Low(FMath::FloorToInt32((Here.X - Reach) / CellSize), FMath::FloorToInt32((Here.Y - Reach) / CellSize), FMath::FloorToInt32((Here.Z - Reach) / CellSize));
	const FIntVector High(FMath::FloorToInt32((Here.X + Reach) / CellSize), FMath::FloorToInt32((Here.Y + Reach) / CellSize), FMath::FloorToInt32((Here.Z + Reach) / CellSize));
	for (int32 x = Low.X; x <= High.X; ++x)
	for (int32 y = Low.Y; y <= High.Y; ++y)
	for (int32 z = Low.Z; z <= High.Z; ++z)
	{
		const FIntVector Cell(x, y, z);
		const FVector Middle = (FVector(Cell) + FVector(0.5)) * CellSize;
		if (FMath::Abs(Middle.Size() - Shape.Radius) > CellSize * 0.5 || FVector::DistSquared(Middle, Here) > FMath::Square(Reach)) continue;
		TOptional<FSite> Site;
		bool bKnown = false;
		{
			FScopeLock Guard(&Lock);
			if (const TOptional<FSite>* Found = Known.Find(Cell))
			{
				Site = *Found;
				bKnown = true;
			}
		}
		if (!bKnown)
		{
			// Worked out outside the lock: two threads may do it twice, with the same result.
			FSite New;
			if (InCell(Shape, Cell, New) && FVector::Dist(New.Dir, Landing) * Shape.Radius > PlanetSites::Reach(New.Kind) + SpawnClear) Site = New;
			FScopeLock Guard(&Lock);
			Known.Add(Cell, Site);
		}
		if (Site.IsSet() && FVector::Dist(Site->Dir, Dir) * Shape.Radius <= Range) Out.Add(*Site);
	}
}

bool PlanetSites::FAtlas::Nearest(const FVector& Dir, EKind Kind, double MaxRange, FSite& Out, bool bWithStream)
{
	TArray<FSite> Here;
	for (double Range = FMath::Min(300000.0, MaxRange); ; Range = FMath::Min(Range * 2.0, MaxRange))
	{
		Near(Dir, Range, Here);
		double Best = TNumericLimits<double>::Max();
		for (const FSite& S : Here)
		{
			const double D = FVector::DistSquared(S.Dir, Dir);
			if (S.Kind != Kind || D >= Best || (bWithStream && !S.bStream)) continue;
			Best = D;
			Out = S;
		}
		if (Best < TNumericLimits<double>::Max()) return true;
		if (Range >= MaxRange) return false;
	}
}
