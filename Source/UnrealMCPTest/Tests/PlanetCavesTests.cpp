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
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetCavesHillTest, "UnrealMCPTest.Caves.Hill", PlanetCavesTests::Flags)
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
		const double Ground = Shape.Height(D), Bottom = Site.Level + Floor(Site, X);
		if (!TestTrue(FString::Printf(TEXT("%.0f: a person stands (%.0f cm) and passes (%.0f cm)"), X, Headroom(Site, X), 2.0 * HalfWidth(Site, X)), Headroom(Site, X) >= 250.0 && HalfWidth(Site, X) >= 150.0)) return false;
		TestTrue(FString::Printf(TEXT("%.0f: above the water"), X), Bottom > Shape.WaterLevel(D) + 50.0);
		TestTrue(TEXT("the floor can be walked"), FMath::Abs(Floor(Site, X + 100.0) - Floor(Site, X)) < 50.0);
		TestTrue(TEXT("the middle of the tunnel is hollow"), Inside(Site, R, D, Bottom + 100.0));
		TestFalse(TEXT("above the vault is not"), Inside(Site, R, D, Bottom + Headroom(Site, X) + 60.0));
		if (X >= MouthEnd) TestTrue(FString::Printf(TEXT("%.0f: roof of %.0f cm"), X, Ground - Bottom - Headroom(Site, X)), Ground - Bottom - Headroom(Site, X) >= Cover);
	}
	const FVector In = Site.At(R, 250.0, 0.0);
	TestTrue(TEXT("the ground is open at the mouth"), Inside(Site, R, In, Shape.Height(In)));
	const FVector Over = Site.At(R, 3000.0, Axis(Site, 3000.0));
	TestFalse(TEXT("and whole above the chamber"), Inside(Site, R, Over, Shape.Height(Over)));
	return true;
}

// The walls face the visitor, follow the hollow, and leave nothing standing above the ground.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetCavesMeshTest, "UnrealMCPTest.Caves.Mesh", PlanetCavesTests::Flags)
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
	int32 Away = 0, Aloft = 0;
	const FPlanetSection& W = Mesh.Walls;
	for (int32 t = 0; t + 2 < W.Triangles.Num(); t += 3)
	{
		const FVector A = W.Vertices[W.Triangles[t]], B = W.Vertices[W.Triangles[t + 1]], C = W.Vertices[W.Triangles[t + 2]];
		const FVector M = (A + B + C) / 3.0 + Mesh.Origin;
		const FVector Dir = M.GetSafeNormal();
		const double X = Site.Where(R, Dir).X;
		const FVector Heart = Site.At(R, X, Axis(Site, X)) * (R + Site.Level + Floor(Site, X) + Headroom(Site, X) * 0.4);
		// Unreal's front face normal is (V1-V2)x(V0-V2).
		const FVector Face = FVector::CrossProduct(B - C, A - C);
		if (Face.Size() > 1.0 && X < Length - 700.0 && FVector::DotProduct(Face, Heart - M) < 0.0) ++Away;
		if (M.Size() - R > Shape.Height(Dir) + 15.0) ++Aloft;
	}
	TestTrue(FString::Printf(TEXT("%d of %d faces turned away"), Away, W.Triangles.Num() / 3), Away < W.Triangles.Num() / 3 / 20);
	TestEqual(TEXT("no wall above the ground"), Aloft, 0);
	// No hole in the rock: each side of a triangle is shared with a neighbour turned the same way.
	TSet<FIntPoint> Sides;
	for (int32 t = 0; t + 2 < W.Triangles.Num(); t += 3)
	{
		for (int32 e = 0; e < 3; ++e) Sides.Add(FIntPoint(W.Triangles[t + e], W.Triangles[t + (e + 1) % 3]));
	}
	int32 Torn = 0;
	for (const FIntPoint& E : Sides)
	{
		const double X = Site.Where(R, (W.Vertices[E.X] + Mesh.Origin).GetSafeNormal()).X;
		if (X > MouthEnd + 450.0 && X < Length - 100.0 && !Sides.Contains(FIntPoint(E.Y, E.X))) ++Torn;
	}
	TestEqual(TEXT("torn sides in the walls"), Torn, 0);
	// The mouth is no perfect arch: its rock is uneven too.
	double Least = 1.0e30, Most = 0.0;
	for (double A = 0.5; A < 2.6; A += 0.1)
	{
		double Far = 0.0;
		while (Far < 500.0 && Hollow(Site, R, Site.At(R, 700.0, Axis(Site, 700.0) + Far * FMath::Cos(A)), Site.Level + Floor(Site, 700.0) + Far * FMath::Sin(A))) Far += 2.0;
		const double Smooth = 1.0 / FMath::Sqrt(FMath::Square(FMath::Cos(A) / HalfWidth(Site, 700.0)) + FMath::Square(FMath::Sin(A) / Headroom(Site, 700.0)));
		Least = FMath::Min(Least, Smooth - Far);
		Most = FMath::Max(Most, Smooth - Far);
	}
	TestTrue(FString::Printf(TEXT("the rock of the mouth varies by %.0f cm"), Most - Least), Most - Least >= 25.0);
	// The patch, laid 2 cm under the ground, is open over the hollow. Lower, one would probe under the lip of the arch.
	int32 Closed = 0;
	const FPlanetSection& G = Mesh.Patch;
	for (int32 t = 0; t + 2 < G.Triangles.Num(); t += 3)
	{
		const FVector M = (G.Vertices[G.Triangles[t]] + G.Vertices[G.Triangles[t + 1]] + G.Vertices[G.Triangles[t + 2]]) / 3.0 + Mesh.Origin;
		// The edge is drawn with triangles 40 cm wide: what counts is ground further than 15 cm over the void.
		bool bOver = true;
		for (int32 k = 0; k < 8; ++k)
		{
			const FVector2D Near = Site.Where(R, M.GetSafeNormal()) + 15.0 * FVector2D(FMath::Cos(k * PI / 4.0), FMath::Sin(k * PI / 4.0));
			const FVector Dir = Site.At(R, Near.X, Near.Y);
			bOver &= Hollow(Site, R, Dir, Shape.Height(Dir));
		}
		if (bOver) ++Closed;
	}
	TestEqual(TEXT("no ground across the mouth"), Closed, 0);
	return true;
}

// No daylight in the depths, no light without its mushrooms, dark stretches between them.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetCavesLightTest, "UnrealMCPTest.Caves.Light", PlanetCavesTests::Flags)
bool FPlanetCavesLightTest::RunTest(const FString&)
{
	using namespace PlanetCaves;
	PlanetSites::FSite Site;
	if (!TestTrue(TEXT("found"), PlanetCavesTests::Find(Site))) return false;
	const FPlanetShape& Shape = PlanetCavesTests::Atlas().GetShape();
	const double R = Shape.Radius;
	auto Day = [&](double X) { return Daylight(Site, R, Site.At(R, X, Axis(Site, X)), Site.Level + Floor(Site, X) + 160.0); };
	TestEqual(TEXT("full daylight in front of the cave"), Day(-400.0), 1.0);
	const FVector Over = Site.At(R, 3000.0, 0.0);
	TestEqual(TEXT("and on the hill above it"), Daylight(Site, R, Over, Shape.Height(Over) + 160.0), 1.0);
	double Last = 1.0;
	for (double X = 0.0; X < Length - 600.0; X += 100.0)
	{
		TestTrue(TEXT("it only fades going in"), Day(X) <= Last + 1e-9);
		Last = Day(X);
		if (X >= 2200.0) TestTrue(FString::Printf(TEXT("none left at %.0f (%.3f)"), X, Last), Last <= 0.0);
	}
	for (double X = 700.0; X < Length - 600.0; X += 300.0)
	{
		const double Start = FogStart(Site, R, Site.At(R, X, Axis(Site, X)), Site.Level + Floor(Site, X) + 160.0);
		TestTrue(TEXT("no mist from the mouth to the far end"), Start >= X && Start >= Length - X);
	}
	TestEqual(TEXT("but in front of the cave"), FogStart(Site, R, Site.At(R, -400.0, 0.0), Site.Level + 160.0), 0.0);
	TestTrue(TEXT("half light under the porch"), Day(900.0) > 0.2 && Day(900.0) < 0.9);

	FMesh Mesh;
	Build(Shape, Site, Mesh);
	TestTrue(FString::Printf(TEXT("%d patches of mushrooms give light"), Mesh.Glows.Num()), Mesh.Glows.Num() >= 5);
	for (const FGlow& G : Mesh.Glows)
	{
		const int32 Sources = Mesh.Decor.FilterByPredicate([&G](const FDecor& D)
			{ return (D.Kind == EDecor::Mushroom || D.Kind == EDecor::TallMushroom) && FVector::Dist(D.Place.GetLocation(), G.At) < 120.0; }).Num();
		TestTrue(FString::Printf(TEXT("a light comes from %d mushrooms"), Sources), Sources >= 4);
	}
	int32 Dark = 0, Black = 0, All = 0, Caves = 0;
	TSet<int32> Seen;
	// The draw of one cave says little: judged over several, found from places 20 km around the landing site.
	for (int32 c = 0; c < 8; ++c)
	{
	PlanetSites::FSite Other;
	FVector East, North;
	Site.Dir.FindBestAxisVectors(East, North);
	const FVector From = (Site.Dir + (East * FMath::Cos(c * PI / 4.0) + North * FMath::Sin(c * PI / 4.0)) * (c ? 2.0e6 / R : 0.0)).GetSafeNormal();
	if (!PlanetCavesTests::Atlas().Nearest(From, PlanetSites::EKind::Cave, 4.0e6, Other) || Seen.Contains(Other.Seed)) continue;
	Seen.Add(Other.Seed);
	++Caves;
	Build(Shape, Other, Mesh);
	// Along the path and by both walls.
	for (int32 k = 0; k < 3 * 76; ++k, ++All)
	{
		const double X = 2000.0 + 50.0 * (k / 3);
		const FVector P = Other.At(R, X, Axis(Other, X) + (k % 3 - 1) * 0.85 * HalfWidth(Site, X)) * (R + Other.Level + Floor(Site, X) + 160.0) - Mesh.Origin;
		double Light = 0.0;
		for (const FGlow& G : Mesh.Glows) Light += FMath::Pow(FMath::Max(0.0, 1.0 - FVector::DistSquared(G.At, P) / FMath::Square(G.Reach)), GlowFalloff);
		if (Light < 0.25) ++Dark;
		if (Light < 0.01) ++Black;
	}
	}
	TestTrue(FString::Printf(TEXT("%d caves compared"), Caves), Caves >= 3);
	TestTrue(FString::Printf(TEXT("%d of %d places stay dark"), Dark, All), Dark * 100 >= All * 5 && Dark * 100 <= All * 70);
	TestTrue(FString::Printf(TEXT("%d of %d pitch black: half light, not night"), Black, All), Black * 100 <= All * 15);
	return true;
}

// Rough walls, concretions, rubble, moss where the day comes in, and still room to walk through.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetCavesLookTest, "UnrealMCPTest.Caves.Look", PlanetCavesTests::Flags)
bool FPlanetCavesLookTest::RunTest(const FString&)
{
	using namespace PlanetCaves;
	PlanetSites::FSite Site;
	if (!TestTrue(TEXT("found"), PlanetCavesTests::Find(Site))) return false;
	const FPlanetShape& Shape = PlanetCavesTests::Atlas().GetShape();
	const double R = Shape.Radius;
	FMesh Mesh;
	Build(Shape, Site, Mesh);
	double Sum = 0.0, Sum2 = 0.0;
	int32 N = 0, InTheWay = 0, MossInTheDark = 0, Moss = 0, Lichen = 0;
	auto Look = [&](const FPlanetSection& S, bool bWalls)
	{
		for (int32 i = 0; i < S.Vertices.Num(); ++i)
		{
			const FVector P = S.Vertices[i] + Mesh.Origin;
			const FVector Dir = P.GetSafeNormal();
			const FVector2D Q = Site.Where(R, Dir);
			const double Y = Q.Y - Axis(Site, Q.X), Z = P.Size() - R - Site.Level - Floor(Site, Q.X);
			if (Q.X < Length - 700.0 && FMath::Abs(Y) < 45.0 && Z > 45.0 && Z < 195.0) ++InTheWay;
			if (!bWalls) continue;
			if (S.Colors[i].R > 0.1f) { ++Moss; if (Q.X > 2400.0) ++MossInTheDark; }
			if (S.Colors[i].G > 0.3f) ++Lichen;
			if (Q.X < 2500.0 || Q.X > 3500.0 || Z < 150.0) continue;
			// How far the wall stands inside the smooth vault, cm.
			const double In = (1.0 - FMath::Sqrt(FMath::Square(Y / HalfWidth(Site, Q.X)) + FMath::Square(Z / Headroom(Site, Q.X)))) * HalfWidth(Site, Q.X);
			Sum += In; Sum2 += In * In; ++N;
		}
	};
	Look(Mesh.Walls, true);
	Look(Mesh.Columns, false);
	const double Spread = N > 0 ? FMath::Sqrt(FMath::Max(0.0, Sum2 / N - FMath::Square(Sum / N))) : 0.0;
	TestTrue(FString::Printf(TEXT("the walls of the chamber vary by %.0f cm"), Spread), Spread >= 20.0);
	TestEqual(TEXT("nothing in the way"), InTheWay, 0);
	TestTrue(FString::Printf(TEXT("%d concretions"), Mesh.Concretions), Mesh.Concretions >= 25);
	TestTrue(TEXT("moss near the mouth"), Moss > 50);
	// Ten rings of nine points each (Spike): the first one, the root, is in the rock.
	int32 Loose = 0;
	for (int32 First = 0; First + 90 <= Mesh.Columns.Vertices.Num(); First += 90)
	{
		bool bBare = false;
		for (int32 j = 0; j < 9; ++j)
		{
			const FVector P = Mesh.Columns.Vertices[First + j] + Mesh.Origin;
			bBare |= Hollow(Site, R, P.GetSafeNormal(), P.Size() - R);
		}
		Loose += bBare;
	}
	TestEqual(TEXT("concretions that hang in the air"), Loose, 0);
	bool bFree = Mesh.Drips.Num() >= 15;
	for (const FDrip& D : Mesh.Drips) bFree &= D.Height > 50.0 && D.Height < 700.0;
	TestTrue(FString::Printf(TEXT("%d stalactites drip over free air"), Mesh.Drips.Num()), bFree);
	// The weather gets through the thin rock of the entrance, hardly to the far end.
	double Near = 0.0, Deep = 0.0;
	int32 Nears = 0, Deeps = 0;
	for (int32 i = 0; i < Mesh.Walls.Vertices.Num(); ++i)
	{
		const double X = Site.Where(R, (Mesh.Walls.Vertices[i] + Mesh.Origin).GetSafeNormal()).X;
		if (X < 800.0) { Near += Mesh.Walls.TintB[i].Y; ++Nears; }
		else if (X > 5000.0 && X < 6000.0) { Deep += Mesh.Walls.TintB[i].Y; ++Deeps; }
	}
	TestTrue(FString::Printf(TEXT("weather let through: %.2f at the entrance, %.2f at the end"), Near / Nears, Deep / Deeps), Near / Nears > 0.5 && Deep / Deeps < Near / Nears * 0.7);
	TestEqual(TEXT("no moss without light"), MossInTheDark, 0);
	TestTrue(TEXT("lichen around the mushrooms"), Lichen > 50);
	int32 Count[int32(EDecor::Count)] = { 0 };
	for (const FDecor& D : Mesh.Decor) ++Count[int32(D.Kind)];
	TestTrue(FString::Printf(TEXT("%d stones, %d pebbles, %d ferns"), Count[2], Count[3], Count[4]), Count[2] >= 30 && Count[3] >= 20 && Count[4] >= 5);
	return true;
}

// The finest squares open over the mouth; the coarse ones, seen from afar, stay whole.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetCavesGroundTest, "UnrealMCPTest.Caves.Ground", PlanetCavesTests::Flags)
bool FPlanetCavesGroundTest::RunTest(const FString&)
{
	PlanetSites::FSite Site;
	if (!TestTrue(TEXT("found"), PlanetCavesTests::Find(Site))) return false;
	const FPlanetShape& Shape = PlanetCavesTests::Atlas().GetShape();
	const FVector Mouth = Site.At(Shape.Radius, 250.0, 0.0);
	const int32 Finest = PlanetDetail::FinestLevel(Shape.Radius);
	// The face, then the square of each level that holds the mouth: the one with the nearest centre may be its neighbour.
	FPlanetKey Key, Face;
	double Best = -2.0;
	for (uint8 f = 0; f < 6; ++f)
	{
		const FPlanetKey Root{ f, 0, 0, 0 };
		const double Dot = FVector::DotProduct(PlanetKeyDirection(Root, 0.5, 0.5), Mouth);
		if (Dot > Best) { Best = Dot; Face = Root; }
	}
	for (int32 Level = 1; Level <= Finest; ++Level)
	{
		if (Level < Finest - 3) continue;
		const FVector Out = PlanetKeyDirection(Face, 0.5, 0.5);
		auto Place = [&](const FVector& Edge)
		{
			const FVector Axis = (Edge - Out * FVector::DotProduct(Edge, Out)).GetSafeNormal();
			const double Turn = FMath::Atan2(FVector::DotProduct(Mouth, Axis), FVector::DotProduct(Mouth, Out)) / (PI / 4.0);
			return FMath::FloorToInt32((Turn + 1.0) * 0.5 * double(1 << Level));
		};
		Key = FPlanetKey{ Face.Face, uint8(Level), Place(PlanetKeyDirection(Face, 1.0, 0.5)), Place(PlanetKeyDirection(Face, 0.5, 1.0)) };
		const TSharedPtr<FPlanetChunkData> Before = BuildPlanetChunk(Shape, Key), After = BuildPlanetChunk(Shape, Key, &PlanetCavesTests::Atlas());
		const int32 Whole = Before->Land.Triangles.Num(), Ground = Before->Land.Vertices.Num();
		// The relief given up, without the hem sewn along the cut.
		int32 Opened = 0;
		auto Edges = [](const FPlanetSection& Land)
		{
			TSet<FIntPoint> Out;
			for (int32 t = 0; t + 2 < Land.Triangles.Num(); t += 3)
			{
				for (int32 e = 0; e < 3; ++e) Out.Add(FIntPoint(Land.Triangles[t + e], Land.Triangles[t + (e + 1) % 3]));
			}
			return Out;
		};
		for (int32 t = 0; t + 2 < After->Land.Triangles.Num(); t += 3)
		{
			if (FMath::Max3(After->Land.Triangles[t], After->Land.Triangles[t + 1], After->Land.Triangles[t + 2]) < Ground) Opened += 3;
		}
		// One must not see under the edge of the cut, which lies a few centimetres over the fine ground.
		const TSet<FIntPoint> Old = Edges(Before->Land), New = Edges(After->Land);
		int32 Bare = 0;
		for (const FIntPoint& E : Old) Bare += Old.Contains(FIntPoint(E.Y, E.X)) && New.Contains(E) && !New.Contains(FIntPoint(E.Y, E.X));
		TestEqual(TEXT("sides of the cut left bare"), Bare, 0);
		TestEqual(TEXT("each vertex has its place at the coarser level"), After->Before.Num(), After->Land.Vertices.Num());
		if (Level >= Finest - 1) TestTrue(FString::Printf(TEXT("level %d opens over the mouth (%d of %d)"), Level, Opened / 3, Whole / 3), Opened < Whole && Opened > Whole / 2);
		else TestEqual(FString::Printf(TEXT("level %d stays whole"), Level), Opened, Whole);
	}
	return true;
}

// Some caves have a stream: it runs downhill in its bed, one wades in it, and the way in stays dry.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetCavesStreamTest, "UnrealMCPTest.Caves.Stream", PlanetCavesTests::Flags)
bool FPlanetCavesStreamTest::RunTest(const FString&)
{
	using namespace PlanetCaves;
	TArray<PlanetSites::FSite> Near;
	PlanetCavesTests::Atlas().Near(PlanetCavesTests::Atlas().GetShape().FindSpawnDirection(), 4.0e6, Near);
	int32 All = 0, Wet = 0;
	PlanetSites::FSite Site;
	for (const PlanetSites::FSite& S : Near)
	{
		if (S.Kind != PlanetSites::EKind::Cave) continue;
		++All;
		if (S.bStream && Wet++ == 0) Site = S;
	}
	if (!TestTrue(FString::Printf(TEXT("%d of %d caves have a stream: some, not all"), Wet, All), Wet > 0 && Wet < All)) return false;
	const FPlanetShape& Shape = PlanetCavesTests::Atlas().GetShape();
	const double R = Shape.Radius;
	double Last = TNumericLimits<double>::Max(), Deepest = 0.0;
	int32 Uphill = 0, Dry = 0, WetWay = 0, Walled = 0;
	for (double X = FallX; X <= SinkX; X += 25.0)
	{
		const double Level = Floor(Site, X) + StreamLevel(Site, X);
		if (Level > Last + 0.01) ++Uphill;
		Last = Level;
		const FVector Dir = StreamPoint(Site, R, X).GetSafeNormal();
		// Down from the face of the water to the bed.
		double Deep = 0.0;
		while (Deep < 150.0 && Hollow(Site, R, Dir, Site.Level + Level + 60.0 - Deep)) Deep += 2.0;
		Walled += Deep == 0.0;
		if (StreamDepth(Site, R, Dir, Site.Level + Level - 15.0) < 14.0) ++Dry;
		Deepest = FMath::Max(Deepest, Deep - 60.0);
		if (StreamDepth(Site, R, Site.At(R, X, Axis(Site, X)), Site.Level + Floor(Site, X) - 30.0) > 0.0) ++WetWay;
	}
	TestEqual(TEXT("it never runs uphill"), Uphill, 0);
	TestEqual(TEXT("water all along"), Dry, 0);
	TestEqual(TEXT("in the open, not in the rock"), Walled, 0);
	TestEqual(TEXT("the middle of the way stays dry"), WetWay, 0);
	TestTrue(FString::Printf(TEXT("one wades: %.0f cm at most"), Deepest), Deepest < 80.0);
	FMesh Mesh;
	Build(Shape, Site, Mesh);
	if (!TestEqual(TEXT("a run and a fall"), Mesh.Water.Num(), 2)) return false;
	// The banks hide the edge of the water: no border vertex hangs over the floor.
	const FPlanetSheet& Run = Mesh.Water[0];
	TMap<TPair<int32, int32>, int32> Uses;
	for (int32 t = 0; t < Run.Triangles.Num(); ++t)
	{
		const int32 A = Run.Triangles[t], B = Run.Triangles[t % 3 == 2 ? t - 2 : t + 1];
		++Uses.FindOrAdd({ FMath::Min(A, B), FMath::Max(A, B) });
	}
	int32 Hanging = 0, Borders = 0;
	for (const auto& Use : Uses)
	{
		if (Use.Value != 1) continue;
		++Borders;
		const FVector P = Run.Vertices[Use.Key.Key] + Mesh.Origin;
		Hanging += Hollow(Site, R, P.GetSafeNormal(), P.Size() - R);
	}
	TestTrue(TEXT("it has a border"), Borders > 100);
	TestEqual(TEXT("border points of the water that hang over the floor"), Hanging, 0);
	return true;
}

// The caves of a country do not repeat one plan, and in every one of them one stands and passes.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetCavesFormsTest, "UnrealMCPTest.Caves.Forms", PlanetCavesTests::Flags)
bool FPlanetCavesFormsTest::RunTest(const FString&)
{
	using namespace PlanetCaves;
	TArray<PlanetSites::FSite> Near;
	PlanetCavesTests::Atlas().Near(PlanetCavesTests::Atlas().GetShape().FindSpawnDirection(), 4.0e6, Near);
	TArray<TArray<double>> Plans;
	double Least = 1.0e9, Steepest = 0.0;
	int32 Halls[4] = {};
	for (const PlanetSites::FSite& Site : Near)
	{
		if (Site.Kind != PlanetSites::EKind::Cave) continue;
		TArray<double>& Plan = Plans.AddDefaulted_GetRef();
		int32 Tops = 0;
		for (double X = 200.0; X <= Length - 700.0; X += 50.0)
		{
			Least = FMath::Min(Least, FMath::Min(Headroom(Site, X) - 100.0, HalfWidth(Site, X)));
			Steepest = FMath::Max(Steepest, FMath::Abs(Floor(Site, X + 100.0) - Floor(Site, X)) / 100.0);
			if (int32(X) % 200 == 0) Plan.Add(HalfWidth(Site, X));
			Tops += HalfWidth(Site, X) > 350.0 && HalfWidth(Site, X) > HalfWidth(Site, X - 50.0) && HalfWidth(Site, X) >= HalfWidth(Site, X + 50.0);
		}
		++Halls[FMath::Clamp(Tops, 0, 3)];
	}
	if (!TestTrue(TEXT("several caves"), Plans.Num() >= 6)) return false;
	TestTrue(FString::Printf(TEXT("one hall in %d caves, two in %d, three in %d"), Halls[1], Halls[2], Halls[3]), Halls[1] > 0 && Halls[2] > 0 && Halls[3] > 0);
	TestTrue(TEXT("one stands and passes"), Least >= 150.0);
	TestTrue(TEXT("one walks"), Steepest < 0.2);
	double Closest = 1.0e9;
	for (int32 a = 0; a < Plans.Num(); ++a) for (int32 b = a + 1; b < Plans.Num(); ++b)
	{
		double Most = 0.0;
		for (int32 i = 0; i < Plans[a].Num(); ++i) Most = FMath::Max(Most, FMath::Abs(Plans[a][i] - Plans[b][i]));
		Closest = FMath::Min(Closest, Most);
	}
	AddInfo(FString::Printf(TEXT("%d caves; the two most alike differ by %.1f cm in half width"), Plans.Num(), Closest));
	return true;
}

#endif
