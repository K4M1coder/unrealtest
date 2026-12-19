#include "PlanetCaves.h"

namespace
{
	double CaveBump(double X, double Middle, double Wide) { return FMath::Exp(-FMath::Square((X - Middle) / Wide)); }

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
		Tint = FPlanetShape::GroundTint(Biome);
		Tint.A = PlanetWetness::ShoreBaseline(Shape.Climate(Dir, H), Biome, H);
	}

	void CaveVertex(FPlanetSection& S, const FVector& P, const FVector& N, const FLinearColor& C, const FLinearColor& Tint)
	{
		S.Vertices.Add(P);
		S.Normals.Add(N);
		S.Colors.Add(C);
		S.TintRG.Add(FVector2D(Tint.R, Tint.G));
		S.TintB.Add(FVector2D(Tint.B, Tint.A));
	}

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
	return (Site.Seed & 1 ? 350.0 : -350.0) * (1.0 - FMath::Cos(Past / 1150.0));
}

double PlanetCaves::Floor(double X)
{
	return -0.1 * FMath::Clamp(X, 0.0, Length);
}

double PlanetCaves::HalfWidth(double X)
{
	return (230.0 + 520.0 * CaveBump(X, 3000.0, 900.0) + 330.0 * CaveBump(X, 5400.0, 600.0)) * CaveEnd(X);
}

double PlanetCaves::Headroom(double X)
{
	return (300.0 + 300.0 * CaveBump(X, 3000.0, 900.0) + 200.0 * CaveBump(X, 5400.0, 600.0)) * CaveEnd(X);
}

bool PlanetCaves::Inside(const PlanetSites::FSite& Site, double Radius, const FVector& Dir, double Height, double Margin)
{
	const FVector2D P = Site.Where(Radius, Dir);
	if (P.X < -Margin || P.X > Length + Margin) return false;
	const double W = HalfWidth(P.X) + Margin, Y = P.Y - Axis(Site, P.X);
	if (W <= 0.0 || FMath::Abs(Y) >= W) return false;
	const double Z = Height - Site.Level - Floor(P.X);
	return Z > -Margin && Z < (Headroom(P.X) + Margin) * FMath::Sqrt(1.0 - FMath::Square(Y / W));
}

bool PlanetCaves::Fits(const FPlanetShape& Shape, const PlanetSites::FSite& Site)
{
	const double R = Shape.Radius;
	auto Ground = [&](double X, double Y) { return Shape.Height(Site.At(R, X, Y)) - Site.Level; };
	// Dry to the bottom.
	if (Site.Level + Floor(Length) < 100.0) return false;
	for (const double X : { 0.0, Length * 0.5, Length })
	{
		const FVector D = Site.At(R, X, Axis(Site, X));
		if (Site.Level + Floor(X) < Shape.WaterLevel(D) + 100.0) return false;
	}
	// One walks up to the mouth, and goes straight in.
	double Last = Ground(0.0, 0.0);
	for (double X = -100.0; X >= -600.0; X -= 100.0)
	{
		const double H = Ground(X, 0.0);
		if (FMath::Abs(H - Last) > 60.0 || H > 40.0) return false;
		Last = H;
	}
	for (const double Y : { -230.0, 230.0 }) if (FMath::Abs(Ground(0.0, Y)) > 120.0) return false;
	for (double X = 100.0; X < MouthEnd; X += 100.0) if (Ground(X, Axis(Site, X)) < Floor(X) + 10.0) return false;
	// Then the hill covers everything.
	for (double X = MouthEnd; X <= Length + 300.0; X += 100.0)
	{
		const double Roof = Floor(X) + Headroom(FMath::Min(X, Length)) + Cover;
		const double W = HalfWidth(FMath::Min(X, Length)) + 100.0;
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

	// Walls: rings of 12 steps across the floor and 20 over the vault.
	constexpr int32 FloorSteps = 12, VaultSteps = 20, Ring = FloorSteps + VaultSteps;
	constexpr double Step = 40.0;
	const int32 Rings = FMath::CeilToInt32(Length / Step) + 1;
	const float Offset = float(Site.Seed & 4095) * 0.37f;
	TArray<bool> Above;       // vertices that stand over the ground
	TArray<FVector> Hearts;
	FPlanetSection& W = Out.Walls;
	for (int32 r = 0; r < Rings; ++r)
	{
		const double X = FMath::Min(r * Step, Length);
		const double Middle = Axis(Site, X), Half = HalfWidth(X), High = Headroom(X);
		// Smooth where it meets the ground, rough inside.
		const double Rough = FMath::Clamp((X - MouthEnd + 400.0) / 800.0, 0.0, 1.0) * CaveEnd(X);
		auto Vault = [&](double Angle)
		{
			const FVector Q(X / 260.0, FMath::Cos(Angle) * Half / 260.0, FMath::Sin(Angle) * High / 260.0 + Offset);
			const double Bulge = 0.5 + 0.35 * FMath::PerlinNoise3D(Q) + 0.2 * FMath::PerlinNoise3D(Q * 3.1);
			return 1.0 - Rough * 0.22 * FMath::Clamp(Bulge, 0.0, 1.0);
		};
		const double Right = Half * Vault(0.0), Left = -Half * Vault(PI);
		for (int32 k = 0; k < Ring; ++k)
		{
			double Y, Z;
			if (k < FloorSteps)
			{
				const double T = double(k) / FloorSteps;
				Y = FMath::Lerp(Left, Right, T);
				Z = k == 0 ? 0.0 : Rough * 14.0 * FMath::PerlinNoise3D(FVector(X / 120.0, Y / 120.0, Offset));
			}
			else
			{
				const double Angle = PI * double(k - FloorSteps) / VaultSteps;
				const double Pull = Vault(Angle);
				Y = Half * FMath::Cos(Angle) * Pull;
				Z = High * FMath::Sin(Angle) * Pull;
			}
			const FVector Dir = Site.At(R, X, Middle + Y);
			const double H = Site.Level + Floor(X) + Z;
			// Bare rock, sand gathered on the floor.
			const FLinearColor C = k < FloorSteps && k > 0 ? FLinearColor(0.45f, 0.f, 0.55f, 0.f) : FLinearColor(1.f, 0.f, 0.f, 0.f);
			CaveVertex(W, Dir * (R + H) - Out.Origin, FVector::ZeroVector, C, FLinearColor(1.f, 1.f, 1.f, 0.f));
			Above.Add(X < MouthEnd + 400.0 && H > Shape.Height(Dir) + 1.0);
		}
		const FVector Dir = Site.At(R, X, Middle);
		Hearts.Add(Dir * (R + Site.Level + Floor(X) + High * 0.4) - Out.Origin);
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
			const FVector Towards = (Hearts[r] + Hearts[r + 1]) * 0.5 - (W.Vertices[A] + W.Vertices[D]) * 0.5;
			// The tunnel stops where it would come out of the ground: the edge of the mouth.
			if (!(Above[A] && Above[B] && Above[C])) CaveTriangle(W, A, B, C, Towards);
			if (!(Above[B] && Above[D] && Above[C])) CaveTriangle(W, B, D, C, Towards);
		}
	}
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
	const double FromX = -PatchMargin, ToX = MouthEnd + PatchMargin, HalfY = HalfWidth(0.0) + PatchMargin;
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
			Hole.Add(Inside(Site, R, Dir, H));
		}
	}
	// Likewise for the ground: its edge follows the mouth instead of the grid.
	auto Open = [&](const FVector& P)
	{
		const FVector Dir = (P + Out.Origin).GetSafeNormal();
		return Inside(Site, R, Dir, Shape.Height(Dir));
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

	for (const double X : { 3000.0, 5400.0 })
	{
		Out.Lights.Add(Site.At(R, X, Axis(Site, X)) * (R + Site.Level + Floor(X) + Headroom(X) * 0.6) - Out.Origin);
	}
}
