// Caves (B12): a tunnel in a hillside, covered, dry and walkable, whose mouth is open in the ground.
#include "Misc/AutomationTest.h"
#include "PlanetCaves.h"
#include "PlanetDetail.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PlanetCavesTests
{
	constexpr auto Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	PlanetSites::FAtlas& Atlas()
	{
		static PlanetSites::FAtlas A([]
		{
			FPlanetShape S;
			double Mountains = 0.0, Depth = 0.0;
			PlanetDetail::ReliefFromRadius(1.0e7, Mountains, Depth);
			S.Init(1337, 1.0e7, Mountains, Depth);
			return S;
		}());
		return A;
	}

	bool Find(PlanetSites::FSite& Out)
	{
		return Atlas().Nearest(Atlas().GetShape().FindSpawnDirection(), PlanetSites::EKind::Cave, 4.0e6, Out);
	}
}

// The hill covers the tunnel, the mouth is open, the floor can be walked and stays out of the water.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetCavesHillTest, "CodexMCPTest.Caves.Hill", PlanetCavesTests::Flags)
bool FPlanetCavesHillTest::RunTest(const FString&)
{
	using namespace PlanetCaves;
	PlanetSites::FSite Site;
	if (!TestTrue(TEXT("a cave within 40 km of the landing site"), PlanetCavesTests::Find(Site))) return false;
	const FPlanetShape& Shape = PlanetCavesTests::Atlas().GetShape();
	const double R = Shape.Radius;
	for (double X = 0.0; X <= Length - 600.0; X += 100.0)
	{
		const FVector D = Site.At(R, X, Axis(Site, X));
		const double Ground = Shape.Height(D), Bottom = Site.Level + Floor(X);
		if (!TestTrue(FString::Printf(TEXT("%.0f: a person stands (%.0f cm) and passes (%.0f cm)"), X, Headroom(X), 2.0 * HalfWidth(X)), Headroom(X) >= 250.0 && HalfWidth(X) >= 150.0)) return false;
		TestTrue(FString::Printf(TEXT("%.0f: above the water"), X), Bottom > Shape.WaterLevel(D) + 50.0);
		TestTrue(TEXT("the floor can be walked"), FMath::Abs(Floor(X + 100.0) - Floor(X)) < 50.0);
		TestTrue(TEXT("the middle of the tunnel is hollow"), Inside(Site, R, D, Bottom + 100.0));
		TestFalse(TEXT("above the vault is not"), Inside(Site, R, D, Bottom + Headroom(X) + 60.0));
		if (X >= MouthEnd) TestTrue(FString::Printf(TEXT("%.0f: roof of %.0f cm"), X, Ground - Bottom - Headroom(X)), Ground - Bottom - Headroom(X) >= Cover);
	}
	const FVector In = Site.At(R, 250.0, 0.0);
	TestTrue(TEXT("the ground is open at the mouth"), Inside(Site, R, In, Shape.Height(In)));
	const FVector Over = Site.At(R, 3000.0, Axis(Site, 3000.0));
	TestFalse(TEXT("and whole above the chamber"), Inside(Site, R, Over, Shape.Height(Over)));
	return true;
}

// The walls face the visitor, follow the hollow, and leave nothing standing above the ground.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetCavesMeshTest, "CodexMCPTest.Caves.Mesh", PlanetCavesTests::Flags)
bool FPlanetCavesMeshTest::RunTest(const FString&)
{
	using namespace PlanetCaves;
	PlanetSites::FSite Site;
	if (!TestTrue(TEXT("found"), PlanetCavesTests::Find(Site))) return false;
	const FPlanetShape& Shape = PlanetCavesTests::Atlas().GetShape();
	const double R = Shape.Radius;
	FMesh Mesh;
	Build(Shape, Site, Mesh);
	TestTrue(TEXT("walls and ground"), Mesh.Walls.Triangles.Num() > 3000 && Mesh.Patch.Triangles.Num() > 3000);
	TestTrue(TEXT("light in the chambers"), Mesh.Lights.Num() >= 2);
	int32 Away = 0, Aloft = 0;
	const FPlanetSection& W = Mesh.Walls;
	for (int32 t = 0; t + 2 < W.Triangles.Num(); t += 3)
	{
		const FVector A = W.Vertices[W.Triangles[t]], B = W.Vertices[W.Triangles[t + 1]], C = W.Vertices[W.Triangles[t + 2]];
		const FVector M = (A + B + C) / 3.0 + Mesh.Origin;
		const FVector Dir = M.GetSafeNormal();
		const double X = Site.Where(R, Dir).X;
		const FVector Heart = Site.At(R, X, Axis(Site, X)) * (R + Site.Level + Floor(X) + Headroom(X) * 0.4);
		// Unreal's front face normal is (V1-V2)x(V0-V2).
		const FVector Face = FVector::CrossProduct(B - C, A - C);
		if (Face.Size() > 1.0 && X < Length - 700.0 && FVector::DotProduct(Face, Heart - M) < 0.0) ++Away;
		if (M.Size() - R > Shape.Height(Dir) + 15.0) ++Aloft;
	}
	TestTrue(FString::Printf(TEXT("%d of %d faces turned away"), Away, W.Triangles.Num() / 3), Away < W.Triangles.Num() / 3 / 50);
	TestEqual(TEXT("no wall above the ground"), Aloft, 0);
	// The patch is open over the hollow.
	int32 Closed = 0;
	const FPlanetSection& G = Mesh.Patch;
	for (int32 t = 0; t + 2 < G.Triangles.Num(); t += 3)
	{
		const FVector M = (G.Vertices[G.Triangles[t]] + G.Vertices[G.Triangles[t + 1]] + G.Vertices[G.Triangles[t + 2]]) / 3.0 + Mesh.Origin;
		if (Inside(Site, R, M.GetSafeNormal(), M.Size() - R, -15.0)) ++Closed;
	}
	TestEqual(TEXT("no ground across the mouth"), Closed, 0);
	return true;
}

// The finest squares open over the mouth; the coarse ones, seen from afar, stay whole.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetCavesGroundTest, "CodexMCPTest.Caves.Ground", PlanetCavesTests::Flags)
bool FPlanetCavesGroundTest::RunTest(const FString&)
{
	PlanetSites::FSite Site;
	if (!TestTrue(TEXT("found"), PlanetCavesTests::Find(Site))) return false;
	const FPlanetShape& Shape = PlanetCavesTests::Atlas().GetShape();
	const FVector Mouth = Site.At(Shape.Radius, 250.0, 0.0);
	const int32 Finest = PlanetDetail::FinestLevel(Shape.Radius);
	// Down the quadtree to the square that holds the mouth.
	FPlanetKey Key;
	double Best = -2.0;
	for (uint8 Face = 0; Face < 6; ++Face)
	{
		const FPlanetKey Root{ Face, 0, 0, 0 };
		const double Dot = FVector::DotProduct(PlanetKeyDirection(Root, 0.5, 0.5), Mouth);
		if (Dot > Best) { Best = Dot; Key = Root; }
	}
	for (int32 Level = 1; Level <= Finest; ++Level)
	{
		Best = -2.0;
		const FPlanetKey Parent = Key;
		for (int32 c = 0; c < 4; ++c)
		{
			const FPlanetKey Child = Parent.Child(c);
			const double Dot = FVector::DotProduct(PlanetKeyDirection(Child, 0.5, 0.5), Mouth);
			if (Dot > Best) { Best = Dot; Key = Child; }
		}
		if (Level < Finest - 3) continue;
		const int32 Whole = BuildPlanetChunk(Shape, Key)->Land.Triangles.Num();
		const int32 Opened = BuildPlanetChunk(Shape, Key, &PlanetCavesTests::Atlas())->Land.Triangles.Num();
		if (Level >= Finest - 1) TestTrue(FString::Printf(TEXT("level %d opens over the mouth (%d of %d)"), Level, Opened / 3, Whole / 3), Opened < Whole && Opened > Whole / 2);
		else TestEqual(FString::Printf(TEXT("level %d stays whole"), Level), Opened, Whole);
	}
	return true;
}

#endif
