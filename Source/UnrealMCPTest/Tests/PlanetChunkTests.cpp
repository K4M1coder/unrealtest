// The ground a character walks on is built from the squares of the planet: no vertex out of range, no triangle without a
// surface (a trace that hits one returns a normal of zero length, and the foot placement of the animation then divides
// by it: AnimNode_FootPlacement `ContainsNaN`, T178).
#include "Misc/AutomationTest.h"
#include "ProceduralPlanet.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr auto ChunkFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	/** Triangles of a section that cannot be given a normal. */
	int32 Degenerate(const FPlanetSection& S, bool& bFinite)
	{
		int32 Bad = 0;
		for (const FVector& V : S.Vertices) bFinite &= !V.ContainsNaN() && V.GetAbsMax() < 1.0e9;
		for (const FVector& N : S.Normals) bFinite &= !N.ContainsNaN();
		for (int32 i = 0; i + 2 < S.Triangles.Num(); i += 3)
		{
			const FVector& A = S.Vertices[S.Triangles[i]];
			const FVector& B = S.Vertices[S.Triangles[i + 1]];
			const FVector& C = S.Vertices[S.Triangles[i + 2]];
			// Single precision is what the physics engine cooks: the area must survive it.
			const FVector3f Face = FVector3f::CrossProduct(FVector3f(B - A), FVector3f(C - A));
			if (Face.SizeSquared() < 1.0e-6f) ++Bad;
		}
		return Bad;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetChunkSurfaceTest, "UnrealMCPTest.Planet.ChunkSurfaces", ChunkFlags)
bool FPlanetChunkSurfaceTest::RunTest(const FString&)
{
	for (const double Radius : { 10000000.0, 30000000.0, 100000000.0 })
	{
		double Mountains = 0, Depth = 0;
		PlanetDetail::ReliefFromRadius(Radius, Mountains, Depth);
		FPlanetShape Shape;
		Shape.Init(1337, Radius, Mountains, Depth);
		const int32 Level = PlanetDetail::FinestLevel(Radius);
		int32 Squares = 0, Bad = 0;
		bool bFinite = true;
		// Square corners (seams of the cube), poles, and a spread of the rest, at the finest level.
		const int32 Last = (1 << Level) - 1;
		for (int32 Face = 0; Face < 6; ++Face)
		{
			for (const FIntPoint& Cell : { FIntPoint(0, 0), FIntPoint(Last, 0), FIntPoint(0, Last), FIntPoint(Last, Last), FIntPoint(Last / 2, Last / 2), FIntPoint(Last / 3, Last / 5) })
			{
				const FPlanetKey Key{ uint8(Face), uint8(Level), Cell.X, Cell.Y };
				const TSharedPtr<FPlanetChunkData> Data = BuildPlanetChunk(Shape, Key);
				if (!Data.IsValid()) continue;
				++Squares;
				Bad += Degenerate(Data->Land, bFinite) + Degenerate(Data->Water, bFinite);
			}
		}
		TestTrue(FString::Printf(TEXT("%.0f km: every vertex and normal is finite"), Radius / 100000.0), bFinite);
		TestEqual(FString::Printf(TEXT("%.0f km: no triangle without a surface in %d squares"), Radius / 100000.0, Squares), Bad, 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetChunkFarTest, "UnrealMCPTest.Planet.PondsFromAfar", ChunkFlags)
bool FPlanetChunkFarTest::RunTest(const FString&)
{
	// Seen from high up, a pond smaller than the mesh must not become a ring of sand around one sunken point.
	FPlanetShape Shape;
	Shape.Init(1337, 10000000.0, 150000.0, 45000.0);
	for (const int32 Level : { 4, 6 })   // 300 and 80 m between two vertices
	{
	int32 Ground = 0, Sandy = 0;
	FRandomStream Rng(5);
	for (int32 k = 0; k < 60; ++k)
	{
		const FPlanetKey Key{ uint8(Rng.RandHelper(6)), uint8(Level), Rng.RandHelper(1 << Level), Rng.RandHelper(1 << Level) };
		const TSharedPtr<FPlanetChunkData> Data = BuildPlanetChunk(Shape, Key);
		for (int32 i = 0; i < 33 * 33; ++i)
		{
			const FVector P = Data->Center + Data->Land.Vertices[i];
			const FVector Dir = P.GetSafeNormal();
			const double H = P.Size() - Shape.Radius;
			if (Shape.Continent(Dir) * Shape.Radius / 2.2 < 60000.0 || Shape.Climate(Dir, H).TemperatureC > 14.0) continue;
			++Ground;
			Sandy += Data->Land.Colors[i].B > 0.4f;
		}
	}
	TestTrue(FString::Printf(TEXT("level %d: %d of %d inland points are sand"), Level, Sandy, Ground), Ground > 5000 && Sandy * 200 < Ground);
	}
	return true;
}

// A square starts as the very picture of the one it was cut from: shape, light and colours (T319).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetChunkBeforeTest, "UnrealMCPTest.Planet.SquaresStartAsTheirParent", ChunkFlags)
bool FPlanetChunkBeforeTest::RunTest(const FString&)
{
	constexpr double Radius = 10000000.0;
	double Mountains = 0, Depth = 0;
	PlanetDetail::ReliefFromRadius(Radius, Mountains, Depth);
	FPlanetShape Shape;
	Shape.Init(1337, Radius, Mountains, Depth);
	constexpr int32 N = 33;
	double Wave = 0.0;
	int32 Wet = 0;
	double Off = 0.0, Dull = 0.0, Tone = 0.0, Moves = 0.0, Spent = 0.0;
	int32 Checked = 0;
	for (int32 Level = 4; Level <= PlanetDetail::FinestLevel(Radius); ++Level)
	{
		const int32 Last = (1 << (Level - 1)) - 1;
		for (const FIntPoint& Cell : { FIntPoint(Last / 3, Last / 5), FIntPoint(Last / 2, Last), FIntPoint(0, 0) })
		{
			const FPlanetKey Parent{ 2, uint8(Level - 1), Cell.X, Cell.Y };
			const TSharedPtr<FPlanetChunkData> Whole = BuildPlanetChunk(Shape, Parent);
			for (int32 c = 0; c < 4; ++c)
			{
				const double Began = FPlatformTime::Seconds();
				const TSharedPtr<FPlanetChunkData> Part = BuildPlanetChunk(Shape, Parent.Child(c));
				Spent += FPlatformTime::Seconds() - Began;
				if (!TestEqual(TEXT("one look for each vertex"), Part->Before.Num(), Part->Land.Vertices.Num())) return false;
				for (int32 j = 0; j < N; j += 2)
				{
					for (int32 i = 0; i < N; i += 2)
					{
						const int32 I = j * N + i, P = (j / 2 + (c >> 1) * 16) * N + i / 2 + (c & 1) * 16;
						const FPlanetGroundBefore& B = Part->Before[I];
						const FVector Place = Part->Land.Vertices[I] + Part->Center, Up = Place.GetSafeNormal();
						Off = FMath::Max(Off, FVector::Dist(Place + Up * B.Rise, Whole->Land.Vertices[P] + Whole->Center));
						Dull = FMath::Max(Dull, FVector::Dist(FVector(B.Normal), Whole->Land.Normals[P]));
						const FLinearColor D = B.Weights - Whole->Land.Colors[P];
						Tone = FMath::Max(Tone, double(FMath::Max3(FMath::Abs(D.R), FMath::Abs(D.G), FMath::Max(FMath::Abs(D.B), FMath::Abs(D.A)))));
						Tone = FMath::Max(Tone, FMath::Abs(B.Tint.R - Whole->Land.TintRG[P].X) + FMath::Abs(B.Tint.A - Whole->Land.TintB[P].Y));
						++Checked;
						// And the sea over it: bed, light, rollers.
						if (!Part->Water.SeaBefore.IsValidIndex(I) || !Whole->Water.Crest.IsValidIndex(P)) continue;
						const FPlanetSeaBefore& W = Part->Water.SeaBefore[I];
						Wave = FMath::Max(Wave, FMath::Abs(W.Bed - Whole->Water.Crest[P].Y) / 100.0);
						Wave = FMath::Max(Wave, double(FMath::Abs(W.Turbid - Whole->Water.Colors[P].G) + FMath::Abs(W.Open - Whole->Water.Colors[P].A)));
						// A quarter that is deep everywhere works out no roller: none stands there.
						if (W.Bed > -1500.f && W.Bed < 150.f) Wave = FMath::Max(Wave, FMath::Abs(W.Hs - Whole->Water.Surf[P].X) / 100.0);
						Wave = FMath::Max(Wave, FVector2D::Distance(FVector2D(W.Uphill.X, W.Uphill.Y), Whole->Water.TintRG[P]));
						++Wet;
					}
				}
				for (const FPlanetGroundBefore& B : Part->Before) Moves = FMath::Max(Moves, double(FMath::Abs(B.Rise)));
			}
		}
	}
	AddInfo(FString::Printf(TEXT("%d points; a square takes %.2f ms to work out"), Checked, 1000.0 * Spent / (Checked / 289.0)));
	TestTrue(FString::Printf(TEXT("same place (%.4f cm)"), Off), Off < 0.5);
	TestTrue(FString::Printf(TEXT("same light (%.6f)"), Dull), Dull < 1.0e-3);
	TestTrue(FString::Printf(TEXT("same colours (%.6f)"), Tone), Tone < 1.0e-3);
	TestTrue(TEXT("the two shapes differ in between"), Moves > 10.0);
	TestTrue(FString::Printf(TEXT("same sea (%.6f over %d points)"), Wave, Wet), Wet > 500 && Wave < 1.0e-3);
	return true;
}

#endif
