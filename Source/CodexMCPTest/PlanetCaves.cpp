#include "PlanetCaves.h"
#include "PlanetUnderground.h"

namespace
{
	double CaveBump(double X, double Middle, double Wide) { return FMath::Exp(-FMath::Square((X - Middle) / Wide)); }

	/** The build of a cave: its halls, drawn from its seed. */
	struct FCaveForm
	{
		struct FHall { double At, Long, Wide, High; } Halls[3];
		int32 Count = 0;

		explicit FCaveForm(const PlanetSites::FSite& Site)
		{
			// 0 to 1, on their own bits: the low ones choose the side of the bends and of the stream.
			auto Pick = [&Site](int32 k) { return FMath::Frac(((Site.Seed >> 2) & 0xffff) * (0.618034 + 0.137 * k)); };
			const double Big = FMath::Lerp(0.75, 1.25, Pick(1));
			switch (Site.bStream ? 0 : int32(Pick(0) * 3.0))
			{
			case 1:    // one great hall, late
				Halls[Count++] = { FMath::Lerp(3700.0, 4500.0, Pick(2)), 1150.0, 620.0 * Big, 400.0 * Big };
				break;
			case 2:    // a string of small rooms
				Halls[Count++] = { FMath::Lerp(2100.0, 2500.0, Pick(2)), 380.0, 250.0 * Big, 130.0 * Big };
				Halls[Count++] = { FMath::Lerp(3500.0, 3900.0, Pick(3)), 430.0, 330.0 * Big, 230.0 * Big };
				Halls[Count++] = { FMath::Lerp(5000.0, 5350.0, Pick(4)), 480.0, 380.0 * Big, 260.0 * Big };
				break;
			default:   // a hall, then a smaller one: where a stream falls and sinks
				Halls[Count++] = { 3000.0, 900.0, 520.0 * Big, 300.0 * FMath::Max(1.0, Big) };
				Halls[Count++] = { 5400.0, 600.0, 330.0 * Big, 200.0 * Big };
			}
		}
		double Wide(double X) const { double Sum = 0.0; for (int32 i = 0; i < Count; ++i) Sum += Halls[i].Wide * CaveBump(X, Halls[i].At, Halls[i].Long); return Sum; }
		double High(double X) const { double Sum = 0.0; for (int32 i = 0; i < Count; ++i) Sum += Halls[i].High * CaveBump(X, Halls[i].At, Halls[i].Long); return Sum; }
	};

	/** 1 along the tunnel, closing round over its last 6 m. */
	double CaveEnd(double X)
	{
		const double T = FMath::Clamp((PlanetCaves::Length - X) / 600.0, 0.0, 1.0);
		return FMath::Max(0.05, FMath::Sqrt(1.0 - FMath::Square(1.0 - T)));
	}

	/** The colours and the tint the ground material expects, as on the squares of the planet. */
	void CaveGroundLook(const FPlanetShape& Shape, const FVector& Dir, double H, const FVector& Normal, FLinearColor& C, FLinearColor& Tint)
	{
		const double Slope = FVector::DotProduct(Normal, Dir);
		C = Shape.Weights(Dir, H, Slope);
		const EPlanetBiome Biome = Shape.Biome(Dir, H, C, Slope);
		Tint = Shape.Tint(Biome, Dir);
		Tint.A = Shape.GroundWater(Shape.Climate(Dir, H), Biome, H);
	}

	void CaveVertex(FPlanetSection& S, const FVector& P, const FVector& N, const FLinearColor& C, const FLinearColor& Tint)
	{
		S.Vertices.Add(P);
		S.Normals.Add(N);
		S.Colors.Add(C);
		S.TintRG.Add(FVector2D(Tint.R, Tint.G));
		S.TintB.Add(FVector2D(Tint.B, Tint.A));
	}

	/** Upright at a place, turned and leaning a little (radians). */
	FQuat CaveUpright(const FVector& Up, double Turn, double Lean)
	{
		return FQuat(Up, Turn) * FQuat::FindBetweenNormals(FVector::UpVector, Up) * FQuat(FVector::ForwardVector, Lean);
	}

	/** The relief of the rock: what it takes from the smooth hollow. */
	struct FCaveRock
	{
		float Offset;

		const PlanetSites::FSite Site;
		// The stream: side of the cave it runs on (0: none), where its fall leaves the wall and where that lands.
		double Bank = 0.0, Lip = 0.0, Foot = 0.0;

		explicit FCaveRock(const PlanetSites::FSite& Of) : Offset(float(Of.Seed & 4095) * 0.37f), Site(Of)
		{
			if (!Site.bStream) return;
			const double On = Site.Seed & 2 ? 1.0 : -1.0;
			for (int32 i = 1; i < 30; ++i)
			{
				const FVector2D V = Vault(PlanetCaves::FallX, On > 0.0 ? i * 0.05 : PI - i * 0.05);
				Lip = FMath::Abs(V.X);
				if (V.Y > PlanetCaves::FallHeight) break;
			}
			Foot = Lip - 95.0;
			Bank = On;
		}

		/** Middle of the stream, across the axis. */
		double Course(double X) const
		{
			const double Along = FMath::Max(150.0, 0.42 * PlanetCaves::HalfWidth(Site, FMath::Min(X, PlanetCaves::SinkX)));
			return Bank * FMath::Lerp(Foot, Along, FMath::SmoothStep(PlanetCaves::FallX + 100.0, PlanetCaves::FallX + 700.0, X));
		}
		/** Distance to the edge of the water, negative in it, cm. */
		double Shore(double X, double Y) const
		{
			if (Bank == 0.0) return 1.0e6;
			const double Off = FMath::Abs(Y - Course(X));
			const double Plunge = FVector2D(X - PlanetCaves::FallX, Y - Course(PlanetCaves::FallX)).Size() - 130.0;
			const double Sink = FVector2D(X - PlanetCaves::SinkX, Y - Course(PlanetCaves::SinkX)).Size() - 170.0;
			const double Run = X > PlanetCaves::FallX && X < PlanetCaves::SinkX ? Off - 60.0 : 1.0e6;
			return FMath::Min3(Plunge, Sink, Run);
		}

		/** Uneven from the mouth, more so inside. */
		static double Rough(double X) { return FMath::Clamp((X + 150.0) / 800.0, 0.0, 1.0) * CaveEnd(X); }

		/** Point of the vault at an angle from the right hand side: across the axis, and above the floor. */
		FVector2D Vault(double X, double Angle) const
		{
			const double Half = PlanetCaves::HalfWidth(Site, X), High = PlanetCaves::Headroom(Site, X);
			const double C = FMath::Cos(Angle), S = FMath::Sin(Angle);
			const FVector P(X, C * Half, S * High);
			const FVector Seed(Offset, Offset * 0.7f, -Offset);
			// Bulges and recesses, boulders' worth of knobs, then cracks and the edges of the strata.
			double In = 0.45 + 0.75 * FMath::PerlinNoise3D(P / 310.0 + Seed) + 0.4 * FMath::PerlinNoise3D(P / 125.0 + Seed);
			In += 0.22 * (1.0 - 2.0 * FMath::Abs(FMath::PerlinNoise3D(P / 70.0 + Seed)));
			const double Bed = P.Z / 62.0 + 0.8 * FMath::PerlinNoise3D(P / 400.0 + Seed);
			In += 0.22 * FMath::SmoothStep(0.55, 0.8, Bed - FMath::FloorToDouble(Bed));
			const double Pull = Rough(X) * FMath::Min(0.3 * FMath::Min(Half, High), 175.0) * FMath::Clamp(In, 0.0, 1.0);
			const double Y = C * (Half - Pull);
			return FVector2D(Y, FMath::Lerp(Dug(X, Y, Half), High - Pull, S));
		}
		/** How far the wall stands on one side, at the floor. */
		double Side(double X, double Which) const { return FMath::Abs(Vault(X, Which > 0.0 ? 0.0 : PI).X); }
		/** Height of the uneven floor over the smooth one; rubble banks up against the walls. */
		double Ground(double X, double Y) const { return Dug(X, Y, PlanetCaves::HalfWidth(Site, X)); }

	private:
		/** The floor, with the bed the stream has dug. */
		double Dug(double X, double Y, double Half) const
		{
			const double Dry = Bumps(X, Y, Half);
			const double Edge = Shore(X, Y);
			if (Edge > 80.0) return Dry;
			const double Level = PlanetCaves::StreamLevel(Site, X);
			if (Edge < 0.0) return Level - 26.0 * FMath::SmoothStep(0.0, 45.0, -Edge) - 30.0 * FMath::SmoothStep(40.0, 110.0, -Edge);
			return FMath::Lerp(Level + 0.5 * Edge, FMath::Max(Dry, Level + 6.0), FMath::SmoothStep(0.0, 80.0, Edge));
		}
		double Bumps(double X, double Y, double Half) const
		{
			const FVector P(X, Y, Offset * 100.0);
			const double T = FMath::Min(1.0, FMath::Abs(Y) / FMath::Max(Half, 1.0));
			// Flat at the threshold: one walks in without a step.
			return FMath::Clamp((X - 150.0) / 900.0, 0.0, 1.0) * CaveEnd(X) * (20.0 * FMath::PerlinNoise3D(P / 130.0) + 7.0 * FMath::PerlinNoise3D(P / 45.0) + 50.0 * FMath::Pow(T, 4.0));
		}
	};

	/** The point between From and To where Past becomes true: false at From, true at To. */
	FVector CaveEdge(FVector From, FVector To, TFunctionRef<bool(const FVector&)> Past)
	{
		for (int32 i = 0; i < 8; ++i)
		{
			const FVector Middle = (From + To) * 0.5;
			(Past(Middle) ? To : From) = Middle;
		}
		return From;
	}

	/** Unreal's front face normal is (V1-V2)x(V0-V2): turned to face Towards. */
	void CaveTriangle(FPlanetSection& S, int32 A, int32 B, int32 C, const FVector& Towards)
	{
		const FVector Face = FVector::CrossProduct(S.Vertices[B] - S.Vertices[C], S.Vertices[A] - S.Vertices[C]);
		if (Face.SizeSquared() < 1.0e-4) return;
		if (FVector::DotProduct(Face, Towards) < 0.0) Swap(B, C);
		S.Triangles.Append({ A, B, C });
	}
}

double PlanetCaves::Axis(const PlanetSites::FSite& Site, double X)
{
	// Straight in, then winding one way and back.
	const double Past = FMath::Max(0.0, X - 1200.0);
	return (Site.Seed & 1 ? 1.0 : -1.0) * FMath::Lerp(180.0, 400.0, FMath::Frac((Site.Seed >> 3 & 0xffff) * 0.754878)) * (1.0 - FMath::Cos(Past / 1150.0));
}

double PlanetCaves::Floor(const PlanetSites::FSite& Site, double X)
{
	return -FMath::Lerp(0.05, 0.13, FMath::Frac((Site.Seed >> 4 & 0xffff) * 0.569840)) * FMath::Clamp(X, 0.0, Length);
}

double PlanetCaves::HalfWidth(const PlanetSites::FSite& Site, double X)
{
	return (270.0 + FCaveForm(Site).Wide(X)) * CaveEnd(X);
}

double PlanetCaves::Headroom(const PlanetSites::FSite& Site, double X)
{
	return (350.0 + FCaveForm(Site).High(X)) * CaveEnd(X);
}

bool PlanetCaves::HasStream(const FPlanetShape& Shape, const PlanetSites::FSite& Site)
{
	const FVector Over = Site.At(Shape.Radius, 0.5 * Length, Axis(Site, 0.5 * Length));
	const double H = Shape.Height(Over);
	const FPlanetClimate Climate = Shape.Climate(Over, H);
	if (Shape.IsDry() || Climate.TemperatureC < 1.0) return false;
	const double Water = Shape.GroundWater(Climate, Shape.Biome(Over, H, Shape.Weights(Over, H, 1.0)), H);
	return FMath::Frac((Site.Seed & 0xffff) * 0.618034) < 0.1 + 0.8 * Water;
}

double PlanetCaves::StreamLevel(const PlanetSites::FSite& Site, double X)
{
	// A thread of water a hand below the floor; both pools lie flat, held by their lower edge.
	constexpr double Under = 14.0, PlungeEnd = FallX + 130.0, SinkEnd = SinkX + 170.0;
	if (X < PlungeEnd) return Floor(Site, PlungeEnd) - Under - Floor(Site, X);
	const double Pool = Floor(Site, SinkEnd) - Under - Floor(Site, X);
	return FMath::Lerp(-Under, Pool, FMath::Clamp((X - (SinkX - 220.0)) / 100.0, 0.0, 1.0));
}

FVector PlanetCaves::StreamPoint(const PlanetSites::FSite& Site, double Radius, double X)
{
	X = FMath::Clamp(X, FallX, SinkX);
	return Site.At(Radius, X, Axis(Site, X) + FCaveRock(Site).Course(X)) * (Radius + Site.Level + Floor(Site, X) + StreamLevel(Site, X));
}

double PlanetCaves::StreamDepth(const PlanetSites::FSite& Site, double Radius, const FVector& Dir, double Height)
{
	if (!Site.bStream || !Inside(Site, Radius, Dir, Height, 120.0)) return 0.0;
	const FVector2D P = Site.Where(Radius, Dir);
	if (FCaveRock(Site).Shore(P.X, P.Y - Axis(Site, P.X)) > 0.0) return 0.0;
	return FMath::Max(0.0, Site.Level + Floor(Site, P.X) + StreamLevel(Site, P.X) - Height);
}

bool PlanetCaves::Inside(const PlanetSites::FSite& Site, double Radius, const FVector& Dir, double Height, double Margin)
{
	const FVector2D P = Site.Where(Radius, Dir);
	// A tenth of a millimetre of play: that is how well a place is known this far from the centre.
	if (P.X < -Margin - 0.01 || P.X > Length + Margin) return false;
	const double W = HalfWidth(Site, P.X) + Margin, Y = P.Y - Axis(Site, P.X);
	if (W <= 0.0 || FMath::Abs(Y) >= W) return false;
	const double Z = Height - Site.Level - Floor(Site, P.X);
	return Z > -Margin && Z < (Headroom(Site, P.X) + Margin) * FMath::Sqrt(1.0 - FMath::Square(Y / W));
}

bool PlanetCaves::Hollow(const PlanetSites::FSite& Site, double Radius, const FVector& Dir, double Height)
{
	if (Site.bStream)
	{
		// The bed of the stream is dug under the smooth floor.
		const FVector2D P = Site.Where(Radius, Dir);
		const double Under = Height - Site.Level - Floor(Site, P.X);
		if (Under <= 0.0 && P.X > FallX - 250.0 && P.X < SinkX + 300.0)
		{
			const FCaveRock Rock(Site);
			const double Off = P.Y - Axis(Site, P.X);
			return FMath::Abs(Off) < Rock.Side(P.X, Off) && Under > Rock.Ground(P.X, Off);
		}
	}
	if (!Inside(Site, Radius, Dir, Height)) return false;
	const double X = Site.Where(Radius, Dir).X;
	const double Y = Site.Where(Radius, Dir).Y - Axis(Site, X), Z = Height - Site.Level - Floor(Site, X);
	const FCaveRock Rock(Site);
	if (Z <= Rock.Ground(X, Y)) return false;
	// Compared with the rock in the same direction from the middle of the floor.
	const double Half = HalfWidth(Site, X), High = Headroom(Site, X);
	const FVector2D Wall = Rock.Vault(X, FMath::Atan2(Z / High, Y / Half));
	return FMath::Square(Y / Half) + FMath::Square(Z / High) < FMath::Square(Wall.X / Half) + FMath::Square(Wall.Y / High);
}

bool PlanetCaves::Fits(const FPlanetShape& Shape, const PlanetSites::FSite& Site)
{
	const double R = Shape.Radius;
	auto Ground = [&](double X, double Y) { return Shape.Height(Site.At(R, X, Y)) - Site.Level; };
	// Dry to the bottom.
	if (Site.Level + Floor(Site, Length) < 100.0) return false;
	for (const double X : { 0.0, Length * 0.5, Length })
	{
		const FVector D = Site.At(R, X, Axis(Site, X));
		if (Site.Level + Floor(Site, X) < Shape.WaterLevel(D) + 100.0) return false;
	}
	// The hill leaves the mouth open: on a steeper one the ground climbs over the vault at once, and seals it.
	for (const double X : { 100.0, 250.0 })
	{
		const FVector D = Site.At(R, X, 0.0);
		if (!Inside(Site, R, D, Shape.Height(D))) return false;
	}
	// One walks up to the mouth, and goes straight in.
	double Last = Ground(0.0, 0.0);
	for (double X = -100.0; X >= -600.0; X -= 100.0)
	{
		const double H = Ground(X, 0.0);
		if (FMath::Abs(H - Last) > 60.0 || H > 40.0) return false;
		Last = H;
	}
	for (const double Y : { -270.0, 270.0 }) if (FMath::Abs(Ground(0.0, Y)) > 120.0) return false;
	for (double X = 100.0; X < MouthEnd; X += 100.0) if (Ground(X, Axis(Site, X)) < Floor(Site, X) + 10.0) return false;
	// Then the hill covers everything.
	for (double X = MouthEnd; X <= Length + 300.0; X += 100.0)
	{
		const double Roof = Floor(Site, X) + Headroom(Site, FMath::Min(X, Length)) + Cover;
		const double W = HalfWidth(Site, FMath::Min(X, Length)) + 100.0;
		for (const double Side : { 0.0, -1.0, 1.0, -0.5, 0.5 }) if (Ground(X, Axis(Site, X) + Side * W) < Roof) return false;
	}
	return true;
}

void PlanetCaves::Build(const FPlanetShape& Shape, const PlanetSites::FSite& Site, FMesh& Out)
{
	Out = FMesh();
	const double R = Shape.Radius;
	Out.Origin = Shape.Surface(Site.Dir);
	const FVector Up = Site.Dir;

	// Walls: rings across the floor and over the vault, fine enough for the relief of the rock.
	// The bed of a stream is a metre wide: its floor is cut finer.
	const int32 FloorSteps = Site.bStream ? 64 : 28;
	constexpr int32 VaultSteps = 44;
	const int32 Ring = FloorSteps + VaultSteps;
	constexpr double Step = 40.0, RingStep = 26.0;
	const int32 Rings = FMath::CeilToInt32(Length / RingStep) + 1;
	const FCaveRock Rock(Site);
	FRandomStream Rng(Site.Seed ^ 0x5ca1e);
	auto Place = [&](double X, double Y, double Z) { return Site.At(R, X, Axis(Site, X) + Y) * (R + Site.Level + Floor(Site, X) + Z) - Out.Origin; };

	// Glowing mushrooms: patches at the foot of the walls, with gaps left to the dark.
	struct FPatch { FVector At; FLinearColor Color; };
	TArray<FPatch> Patches;
	// Living light is blue-green, a little to one side or the other: no orange, no violet.
	const FLinearColor Hues[] = { FLinearColor(0.12f, 0.75f, 0.55f), FLinearColor(0.14f, 0.58f, 0.75f), FLinearColor(0.24f, 0.7f, 0.34f) };
	int32 Family = Rng.RandRange(0, 2);
	double Wall = Rng.FRand() < 0.5f ? -1.0 : 1.0;
	bool bFallLit = false;
	for (double X = 1500.0; X < Length - 500.0; X += Rng.FRandRange(330.0f, 760.0f))
	{
		// Mostly from one wall to the other, or a whole side of a hall stays black.
		if (Rng.FRand() < 0.85f) Wall = -Wall;
		// One of them stands by the fall: it would be heard and never seen.
		if (Site.bStream && !bFallLit && X > FallX)
		{
			bFallLit = true;
			Wall = Rock.Bank;
			X = FallX + 210.0;
		}
		const double Side = Wall;
		double Y = Side * (Rock.Side(X, Side) - Rng.FRandRange(45.0f, 90.0f));
		// The narrow bank between the water and the wall holds none: they grow on the near side of the stream.
		if (Rock.Shore(X, Y) < 40.0) Y = Rock.Course(X) - Side * 125.0;
		const FLinearColor Color = Hues[(Family += Rng.RandRange(1, 2)) % 3];
		// Small patches among the big ones: pools of shade between the lit stretches, whatever the cave.
		const int32 Count = Rng.FRand() < 0.35f ? Rng.RandRange(7, 14) : Rng.RandRange(18, 34);
		FVector Middle = FVector::ZeroVector;
		int32 Grown = 0;
		for (int32 i = 0; i < Count; ++i)
		{
			const double Turn = Rng.FRand() * 2.0 * PI, Far = 70.0 * FMath::Sqrt(Rng.FRand());
			const double Mx = X + Far * FMath::Cos(Turn);
			const double Edge = Rock.Side(Mx, Side) - 12.0;
			const double My = Side * FMath::Clamp(Side * (Y + Far * FMath::Sin(Turn)), -Edge, Edge);
			if (Rock.Shore(Mx, My) < 8.0 || (Site.bStream && FMath::Abs(My) < 45.0)) continue;   // neither in the water nor underfoot
			FDecor& D = Out.Decor.AddDefaulted_GetRef();
			D.Kind = Rng.FRand() < 0.5f ? EDecor::Mushroom : EDecor::TallMushroom;
			D.Place = FTransform(CaveUpright(Up, Rng.FRand() * 2.0 * PI, Rng.FRandRange(-0.2f, 0.2f)), Place(Mx, My, Rock.Ground(Mx, My) - 2.0));
			D.Size = FMath::Lerp(0.12, 0.75, FMath::Pow(double(Rng.FRand()), 1.8));   // 4 to 25 cm tall
			D.Glow = Color;
			Middle += D.Place.GetLocation();
			++Grown;
		}
		if (Grown < 4)
		{
			Out.Decor.SetNum(Out.Decor.Num() - Grown);   // too few to give light
			continue;
		}
		Middle /= Grown;
		FGlow& G = Out.Glows.AddDefaulted_GetRef();
		G.At = Middle + Up * 45.0;
		G.Color = Color;
		G.Reach = 420.0 + 18.0 * Grown;
		Patches.Add({ Middle, Color });
	}

	// Height of the hill over the axis, every metre: what the weather has to get through.
	TArray<double> Hill;
	for (double X = 0.0; X < Length + 100.0; X += 100.0) Hill.Add(Shape.Height(Site.At(R, X, Axis(Site, X))));
	auto Through = [&](double X, const FVector& P)
	{
		const double T = FMath::Clamp(X / 100.0, 0.0, Hill.Num() - 1.001);
		const int32 i = int32(T);
		return float(PlanetUnderground::Infiltration(FMath::Lerp(Hill[i], Hill[i + 1], T - i) - ((P + Out.Origin).Size() - R)));
	};

	// What grows on a point of the rock, and how wet it is. No moss at a mouth that never thaws.
	const double Mild = FMath::SmoothStep(0.0, 5.0, Shape.Climate(Site.Dir, Site.Level).TemperatureC);
	auto Grow = [&](double X, const FVector& P, double Upward, bool bFloor, FLinearColor& C, FLinearColor& Tint)
	{
		const FVector Q = P / 90.0 + FVector(Rock.Offset);
		const double Patchy = FMath::Clamp(0.5 + 1.1 * FMath::PerlinNoise3D(Q) + 0.4 * FMath::PerlinNoise3D(Q * 2.7), 0.0, 1.0);
		// Moss needs daylight, and holds on what faces up.
		const double Day = Mild * FMath::Square(1.0 - FMath::SmoothStep(700.0, 2200.0, X));
		C.R = float(FMath::Clamp(Day * (0.55 + 0.6 * Upward) * FMath::SmoothStep(0.35, 0.7, Patchy), 0.0, 1.0));
		double Lichen = 0.0;
		Tint = FLinearColor(Hues[0].R, Hues[0].G, Hues[0].B, 0.f);
		for (const FPatch& Near : Patches)
		{
			const double Here = FMath::Exp(-FVector::DistSquared(P, Near.At) / FMath::Square(260.0));
			if (Here <= Lichen) continue;
			Lichen = Here;
			Tint = FLinearColor(Near.Color.R, Near.Color.G, Near.Color.B, 0.f);
		}
		C.G = float(FMath::Clamp(Lichen * (0.35 + Patchy), 0.0, 1.0));
		C.B = bFloor ? float(FMath::Clamp(0.25 + Patchy, 0.0, 1.0)) : 0.f;
		// Seeping water runs down in streaks: the damper the cave, the more of them fill.
		C.A = float(FMath::Clamp(0.5 + 0.8 * FMath::PerlinNoise3D(FVector(X / 70.0, Upward * 0.6, Rock.Offset)) + 0.25 * FMath::PerlinNoise3D(Q * 1.6), 0.0, 1.0));
		Tint.A = Through(X, P);
		if (Site.bStream)
		{
			const FVector2D Flat = Site.Where(R, (P + Out.Origin).GetSafeNormal());
			C.A = FMath::Min(1.f, C.A + float(0.7 * FMath::Exp(-FMath::Max(0.0, Rock.Shore(Flat.X, Flat.Y - Axis(Site, Flat.X))) / 90.0)));
		}
	};

	TArray<bool> Above;       // vertices that stand over the ground
	FPlanetSection& W = Out.Walls;
	for (int32 r = 0; r < Rings; ++r)
	{
		const double X = FMath::Min(r * RingStep, Length);
		const double Right = Rock.Side(X, 1.0), Left = -Rock.Side(X, -1.0);
		for (int32 k = 0; k < Ring; ++k)
		{
			double Y, Z;
			const bool bFloor = k < FloorSteps;
			if (bFloor)
			{
				Y = FMath::Lerp(Left, Right, double(k) / FloorSteps);
				Z = Rock.Ground(X, Y);
			}
			else
			{
				const FVector2D V = Rock.Vault(X, PI * double(k - FloorSteps) / VaultSteps);
				Y = V.X;
				Z = V.Y;
			}
			const FVector P = Place(X, Y, Z);
			const double Upward = bFloor ? 1.0 : FMath::Max(0.0, 1.0 - 1.6 * double(k - FloorSteps) / VaultSteps * (1.0 - double(k - FloorSteps) / VaultSteps) * 4.0);
			FLinearColor C, Tint;
			Grow(X, P, Upward, bFloor, C, Tint);
			CaveVertex(W, P, FVector::ZeroVector, C, Tint);
			const FVector At = P + Out.Origin;
			Above.Add(X < MouthEnd + 400.0 && At.Size() - R > Shape.Height(At.GetSafeNormal()) + 1.0);
		}
	}
	// The last vertices out in the open come back to the line where the wall meets the ground.
	auto Aloft = [&](const FVector& P)
	{
		const FVector At = P + Out.Origin;
		return At.Size() - R > Shape.Height(At.GetSafeNormal()) + 1.0;
	};
	const TArray<FVector> Before = W.Vertices;
	for (int32 i = 0; i < Before.Num(); ++i)
	{
		if (!Above[i]) continue;
		const int32 r = i / Ring, k = i % Ring;
		for (const FIntPoint& Step2 : { FIntPoint(0, 1), FIntPoint(0, -1), FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(1, 1), FIntPoint(1, -1) })
		{
			if (r + Step2.X < 0 || r + Step2.X >= Rings) continue;
			const int32 Other = (r + Step2.X) * Ring + (k + Step2.Y + Ring) % Ring;
			if (Above[Other]) continue;
			W.Vertices[i] = CaveEdge(Before[Other], Before[i], Aloft);
			break;
		}
	}
	for (int32 r = 0; r + 1 < Rings; ++r)
	{
		for (int32 k = 0; k < Ring; ++k)
		{
			const int32 A = r * Ring + k, B = r * Ring + (k + 1) % Ring, C = A + Ring, D = B + Ring;
			// Always the same turn, facing in: an overhang may look away from the middle, it must not be flipped.
			// The tunnel stops where it would come out of the ground: the edge of the mouth.
			if (!(Above[A] && Above[B] && Above[C])) W.Triangles.Append({ A, B, C });
			if (!(Above[B] && Above[D] && Above[C])) W.Triangles.Append({ B, D, C });
		}
	}
	// The far end is closed.
	const int32 LastRing = (Rings - 1) * Ring;
	const int32 Tip = W.Vertices.Num();
	const FLinearColor LastColor = W.Colors[LastRing];
	CaveVertex(W, Place(Length + 10.0, 0.0, 10.0), FVector::ZeroVector, LastColor, FLinearColor(0.f, 0.f, 0.f, 0.f));
	for (int32 k = 0; k < Ring; ++k) W.Triangles.Append({ LastRing + k, LastRing + (k + 1) % Ring, Tip });
	for (int32 t = 0; t + 2 < W.Triangles.Num(); t += 3)
	{
		const int32 A = W.Triangles[t], B = W.Triangles[t + 1], C = W.Triangles[t + 2];
		const FVector Face = FVector::CrossProduct(W.Vertices[B] - W.Vertices[C], W.Vertices[A] - W.Vertices[C]);
		W.Normals[A] += Face;
		W.Normals[B] += Face;
		W.Normals[C] += Face;
	}
	for (FVector& N : W.Normals) if (!N.Normalize()) N = Up;

	// Ground around the mouth, fine enough to follow its edge.
	const double FromX = -PatchMargin, ToX = MouthEnd + PatchMargin, HalfY = HalfWidth(Site, 0.0) + PatchMargin;
	const int32 Nx = FMath::CeilToInt32((ToX - FromX) / Step) + 1, Ny = FMath::CeilToInt32(2.0 * HalfY / Step) + 1;
	FPlanetSection& G = Out.Patch;
	TArray<bool> Hole;
	for (int32 x = 0; x < Nx; ++x)
	{
		for (int32 y = 0; y < Ny; ++y)
		{
			const FVector Dir = Site.At(R, FromX + x * Step, -HalfY + y * Step);
			const double H = Shape.Height(Dir);
			const FVector N = Shape.Normal(Dir, 100.0);
			FLinearColor C, Tint;
			CaveGroundLook(Shape, Dir, H, N, C, Tint);
			CaveVertex(G, Dir * (R + H - 2.0) - Out.Origin, N, C, Tint);
			Hole.Add(Hollow(Site, R, Dir, H));
		}
	}
	// Likewise for the ground: its edge follows the mouth instead of the grid.
	auto Open = [&](const FVector& P)
	{
		const FVector Dir = (P + Out.Origin).GetSafeNormal();
		return Hollow(Site, R, Dir, Shape.Height(Dir));
	};
	const TArray<FVector> Flat = G.Vertices;
	for (int32 i = 0; i < Flat.Num(); ++i)
	{
		if (!Hole[i]) continue;
		const int32 x = i / Ny, y = i % Ny;
		for (const FIntPoint& To : { FIntPoint(0, 1), FIntPoint(0, -1), FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(1, 1), FIntPoint(1, -1), FIntPoint(-1, 1), FIntPoint(-1, -1) })
		{
			if (x + To.X < 0 || x + To.X >= Nx || y + To.Y < 0 || y + To.Y >= Ny) continue;
			const int32 Other = (x + To.X) * Ny + y + To.Y;
			if (Hole[Other]) continue;
			G.Vertices[i] = CaveEdge(Flat[Other], Flat[i], Open);
			break;
		}
	}
	for (int32 x = 0; x + 1 < Nx; ++x)
	{
		for (int32 y = 0; y + 1 < Ny; ++y)
		{
			const int32 A = x * Ny + y, B = A + 1, C = A + Ny, D = C + 1;
			if (!(Hole[A] && Hole[B] && Hole[C])) CaveTriangle(G, A, B, C, Up);
			if (!(Hole[B] && Hole[D] && Hole[C])) CaveTriangle(G, B, D, C, Up);
		}
	}


	// Stalactites, stalagmites, and pillars where they met.
	FPlanetSection& K = Out.Columns;
	auto Spike = [&](double X, double Y, double From, double To, double Wide, double Tip, bool bBlunt = false)
	{
		constexpr int32 Sides = 9, Steps = 9;
		const int32 First = K.Vertices.Num();
		const float Own = Rng.FRand() * 100.f;
		auto Knot = [Own](double A, double T) { return 1.0 + 0.35 * FMath::PerlinNoise3D(FVector(FMath::Cos(A), FMath::Sin(A), T * 5.0 + Own)) + 0.12 * FMath::Sin(T * 23.0 + Own); };
		// The root goes on into the rock until none of it shows: the vault slopes, and is uneven.
		const double Into = From > To ? 10.0 : -10.0;
		auto Bare = [&]()
		{
			for (int32 j = 0; j < Sides; ++j)
			{
				const double A = 2.0 * PI * j / Sides;
				const double Radius = Wide * Knot(A, 0.0);
				const FVector At = Place(X + Radius * FMath::Cos(A), Y + Radius * FMath::Sin(A), From) + Out.Origin;
				if (Hollow(Site, R, At.GetSafeNormal(), At.Size() - R)) return true;
			}
			return false;
		};
		for (int32 i = 0; i < 25 && Bare(); ++i) From += Into;
		for (int32 i = 0; i <= Steps; ++i)
		{
			const double T = double(i) / Steps;
			for (int32 j = 0; j < Sides; ++j)
			{
				const double A = 2.0 * PI * j / Sides;
				// Drops build a blunt stalagmite under a slender stalactite.
				const double Shape01 = bBlunt ? 1.0 - FMath::Sqrt(FMath::Max(0.0, 1.0 - T)) * (1.0 - 0.45 * T) : FMath::Pow(T, 0.6);
				const double Radius = FMath::Lerp(Wide, Tip, Shape01) * Knot(A, T);
				const FVector P = Place(X + Radius * FMath::Cos(A), Y + Radius * FMath::Sin(A), FMath::Lerp(From, To, T));
				FLinearColor C, Tint;
				Grow(X, P, 0.3, false, C, Tint);
				C.A = FMath::Min(1.f, C.A + 0.3f);   // water made them
				CaveVertex(K, P, (Site.Forward * FMath::Cos(A) + Site.Right() * FMath::Sin(A)), C, Tint);
			}
		}
		for (int32 i = 0; i < Steps; ++i)
		{
			for (int32 j = 0; j < Sides; ++j)
			{
				const int32 A = First + i * Sides + j, B = First + i * Sides + (j + 1) % Sides, C = A + Sides, D = B + Sides;
				const FVector Outward = K.Normals[A] + K.Normals[B];
				CaveTriangle(K, A, B, C, Outward);
				CaveTriangle(K, B, D, C, Outward);
			}
		}
		++Out.Concretions;
	};
	for (int32 i = 0; i < 70; ++i)
	{
		const double X = Rng.FRandRange(1900.0f, float(Length - 500.0));
		const double Angle = Rng.FRandRange(0.2f, 0.8f) * PI;
		const FVector2D Root = Rock.Vault(X, Angle);
		const double Ground = Rock.Ground(X, Root.X), Gap = Root.Y - Ground;
		const bool bAside = FMath::Abs(Root.X) > 130.0;
		if (bAside && Gap > 120.0 && Gap < 420.0 && Rng.FRand() < 0.18f)
		{
			Spike(X, Root.X, Root.Y + 15.0, Ground + Gap * 0.45, 34.0, 13.0);
			Spike(X, Root.X, Ground - 10.0, Ground + Gap * 0.5, 38.0, 12.0);
			continue;
		}
		// Over the path they stop above the head.
		const double Room = bAside ? Gap * 0.75 : Gap - 235.0;
		const double Long = FMath::Min(Rng.FRandRange(35.0f, 190.0f), Room);
		if (Long > 25.0)
		{
			Spike(X, Root.X, Root.Y + 12.0, Root.Y - Long, 7.0 + Long * 0.11, 1.2);
			Out.Drips.Add({ Place(X, Root.X, Root.Y - Long), Gap - Long });
		}
		if (bAside && Rng.FRand() < 0.6f) Spike(X, Root.X, Ground - 10.0, Ground + FMath::Min(Long * 0.6, Gap * 0.4), 14.0 + Long * 0.13, 0.5, true);
	}

	// Rubble fallen from the vault, pebbles everywhere, ferns under the porch.
	auto Lay = [&](EDecor Kind, double X, double Y, double Sink, double Size)
	{
		FDecor& D = Out.Decor.AddDefaulted_GetRef();
		D.Kind = Kind;
		if (Kind == EDecor::Fern && Rock.Shore(X, Y) < 10.0) D.Kind = EDecor::Pebbles;
		D.Place = FTransform(CaveUpright(Up, Rng.FRand() * 2.0 * PI, Kind == EDecor::Stone ? Rng.FRandRange(-0.5f, 0.5f) : 0.0), Place(X, Y, Rock.Ground(X, Y) - Sink));
		D.Size = Size;
	};
	for (int32 i = 0; i < 90; ++i)
	{
		const double X = Rng.FRandRange(500.0f, float(Length - 400.0)), Side = Rng.FRand() < 0.5f ? -1.0 : 1.0;
		const double Size = FMath::Lerp(0.08, 0.6, FMath::Pow(double(Rng.FRand()), 2.5));   // of a rock 1.7 m wide
		const double Edge = Rock.Side(X, Side) - 15.0;
		const double Near = FMath::Min(Edge, 60.0 + 100.0 * Size);
		Lay(EDecor::Stone, X, Side * FMath::Lerp(Near, Edge, FMath::Sqrt(Rng.FRand())), 20.0 * Size, Size);
	}
	for (int32 i = 0; i < 70; ++i)
	{
		const double X = Rng.FRandRange(300.0f, float(Length - 400.0)), Side = Rng.FRand() < 0.5f ? -1.0 : 1.0;
		Lay(EDecor::Pebbles, X, Side * Rng.FRand() * (Rock.Side(X, Side) - 25.0), 0.5, Rng.FRandRange(0.6f, 1.5f));
	}
	for (int32 i = 0; i < 12; ++i)
	{
		const double X = Rng.FRandRange(650.0f, 1500.0f), Side = i & 1 ? -1.0 : 1.0;
		Lay(EDecor::Fern, X, Side * (Rock.Side(X, Side) - Rng.FRandRange(10.0f, 60.0f)), 2.0, Rng.FRandRange(0.35f, 0.75f));
	}

	if (!Site.bStream) return;
	const FLinearColor Clear(0.f, 0.05f, 0.08f, 1.f);
	auto Wet = [&](FPlanetSheet& Sheet, const FVector& P, const FVector& N, double White, const FVector& Flow, double Speed)
	{
		Sheet.Vertices.Add(P);
		Sheet.Normals.Add(N);
		Sheet.Colors.Add(FLinearColor(float(White), Clear.G, Clear.B, 1.f));
		Sheet.FlowXY.Emplace(Flow.X, Flow.Y);
		Sheet.FlowZ.Emplace(Flow.Z, Speed);
	};
	auto Face = [](FPlanetSheet& Sheet, int32 A, int32 B, int32 C, const FVector& Towards)
	{
		const FVector N = FVector::CrossProduct(Sheet.Vertices[B] - Sheet.Vertices[C], Sheet.Vertices[A] - Sheet.Vertices[C]);
		if (FVector::DotProduct(N, Towards) < 0.0) Swap(B, C);
		Sheet.Triangles.Append({ A, B, C });
	};

	// One face for the pools and the run between them, a little wider than the bed so that the banks draw its edge.
	FPlanetSheet& Face1 = Out.Water.AddDefaulted_GetRef();
	Face1.Center = Out.Origin;
	constexpr double Cell = 20.0;
	constexpr int32 Half = 11;
	const int32 Longs = FMath::CeilToInt32((SinkX - FallX + 400.0) / Cell) + 1, Wides = 2 * Half + 1;
	TArray<double> Edge;
	for (int32 i = 0; i < Longs; ++i)
	{
		const double X = FallX - 180.0 + i * Cell, Middle = Rock.Course(X);
		const FVector Flow = (Place(X + 20.0, Rock.Course(X + 20.0), 0.0) - Place(X, Middle, 0.0)).GetSafeNormal();
		const bool bRun = X > FallX + 100.0 && X < SinkX - 120.0;
		const double Rapid = FMath::Clamp(1.0 - FMath::Abs(X - (SinkX - 170.0)) / 110.0, 0.0, 1.0);
		for (int32 k = -Half; k <= Half; ++k)
		{
			const double Y = Middle + k * Cell;
			const double Splash = FMath::Exp(-FVector2D(X - FallX, Y - Rock.Course(FallX)).Size() / 75.0);
			Wet(Face1, Place(X, Y, StreamLevel(Site, X)), Up, FMath::Clamp(0.9 * Splash + 0.45 * Rapid + (bRun ? 0.08 : 0.0), 0.0, 1.0), Flow, bRun ? 1.2 + Rapid : 0.25);
			Edge.Add(Rock.Shore(X, Y));
		}
	}
	for (int32 i = 0; i + 1 < Longs; ++i)
	{
		for (int32 k = 0; k + 1 < Wides; ++k)
		{
			const int32 A = i * Wides + k, B = A + 1, C = A + Wides, D = C + 1;
			if (FMath::Min(FMath::Min3(Edge[A], Edge[B], Edge[C]), Edge[D]) > 12.0) continue;
			Face(Face1, A, B, C, Up);
			Face(Face1, B, D, C, Up);
		}
	}

	// The fall comes out of the rock and bends down into the pool: three thin sheets, torn by their material (M_CaveFall),
	// which reads across (-1..1) and the way fallen (cm) in the first pair, the number of the sheet in the second.
	FPlanetSheet Nappe;
	Nappe.Center = Out.Origin;
	const FVector Ahead = Site.Right() * -Rock.Bank;
	const double Bottom = StreamLevel(Site, FallX) - 6.0;
	constexpr int32 Rows = 14, Across = 7;
	for (int32 Layer = 0; Layer < 3; ++Layer)
	{
		const int32 First = Nappe.Vertices.Num();
		const double Shift = Layer == 0 ? 0.0 : Layer == 1 ? 13.0 : -12.0, Throw = Layer == 0 ? 0.0 : Layer == 1 ? 16.0 : -13.0;
		for (int32 r = 0; r <= Rows; ++r)
		{
			const double T = double(r) / Rows;
			for (int32 k = 0; k < Across; ++k)
			{
				const double Aside = 2.0 * k / (Across - 1) - 1.0;
				const double Forward = -45.0 + (140.0 + Throw + 20.0 * (1.0 - Aside * Aside)) * T;
				const double Fallen = (FallHeight - Bottom) * T * T;
				Nappe.Vertices.Add(Place(FallX + (Shift + Aside * 34.0) * (0.55 + 0.45 * T), Rock.Bank * (Rock.Lip - Forward), FallHeight - Fallen));
				Nappe.Normals.Add((Ahead + Site.Forward * (0.6 * Aside) + Up * 0.3).GetSafeNormal());
				Nappe.Colors.Add(FLinearColor::White);
				Nappe.FlowXY.Emplace(Aside, Fallen);
				Nappe.FlowZ.Emplace(Layer, 0.0);
			}
		}
		for (int32 r = 0; r < Rows; ++r)
		{
			for (int32 k = 0; k + 1 < Across; ++k)
			{
				const int32 A = First + r * Across + k, B = A + 1, D = A + Across;
				Face(Nappe, A, B, D, Ahead + Up);
				Face(Nappe, B, D + 1, D, Ahead + Up);
			}
		}
	}
	Out.Water.Add(MoveTemp(Nappe));
}

double PlanetCaves::FogStart(const PlanetSites::FSite& Site, double Radius, const FVector& Dir, double Height)
{
	if (!Inside(Site, Radius, Dir, Height, 60.0)) return 0.0;
	const double X = Site.Where(Radius, Dir).X;
	return FMath::SmoothStep(-60.0, 600.0, X) * (FMath::Max(X, Length - X) + 300.0);
}

double PlanetCaves::Daylight(const PlanetSites::FSite& Site, double Radius, const FVector& Dir, double Height)
{
	if (!Inside(Site, Radius, Dir, Height, 60.0)) return 1.0;
	return 1.0 - FMath::SmoothStep(500.0, 2150.0, Site.Where(Radius, Dir).X);
}
