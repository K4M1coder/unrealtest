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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetChunkSurfaceTest, "CodexMCPTest.Planet.ChunkSurfaces", ChunkFlags)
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetChunkFarTest, "CodexMCPTest.Planet.PondsFromAfar", ChunkFlags)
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

#endif
