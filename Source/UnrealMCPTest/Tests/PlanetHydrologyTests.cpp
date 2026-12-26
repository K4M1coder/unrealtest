// Acceptance tests of docs/specs/cascades.md, first version
#include "Misc/AutomationTest.h"
#include "PlanetHydrology.h"
#include "PlanetShape.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	constexpr auto HydroTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
	constexpr double HydroR = 10000000.0;

	/** Distance along the ground from the north pole, cm. */
	double FromPole(const FVector& Dir) { return FMath::Acos(FMath::Clamp(Dir.Z, -1.0, 1.0)) * HydroR; }

	/** A dome falling 1 m in 10 to the sea, 2 km from the pole. */
	double Dome(const FVector& Dir) { return (200000.0 - FromPole(Dir)) * 0.1; }

	FVector At(double Distance, double Bearing)
	{
		const double A = Distance / HydroR;
		return FVector(FMath::Sin(A) * FMath::Cos(Bearing), FMath::Sin(A) * FMath::Sin(Bearing), FMath::Cos(A));
	}

	bool Descends(FAutomationTestBase& Test, const FPlanetCourse& Course)
	{
		for (int32 i = 1; i < Course.Nodes.Num(); ++i)
		{
			if (!Test.TestTrue(TEXT("a course never climbs"), Course.Nodes[i].Level <= Course.Nodes[i - 1].Level + 0.01)) return false;
		}
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHydroSeaTest, "UnrealMCPTest.Hydrology.ReachesSea", HydroTestFlags)
bool FHydroSeaTest::RunTest(const FString&)
{
	FPlanetHydrology Water;
	Water.Build(Dome, HydroR, { At(20000.0, 0.3) });
	if (!TestEqual(TEXT("one course"), Water.Courses.Num(), 1)) return false;
	const FPlanetCourse& C = Water.Courses[0];
	TestTrue(TEXT("ends in the sea"), C.End == EPlanetCourseEnd::Sea);
	TestTrue(TEXT("runs for 1.8 km"), C.Nodes.Num() > 250);
	TestEqual(TEXT("at sea level"), C.Nodes.Last().Level, 0.0, 0.01);
	TestTrue(TEXT("wider downstream"), C.Nodes.Last().HalfWidth > 2.0 * C.Nodes[0].HalfWidth);
	const FPlanetRiverNode& Inland = C.Nodes[C.Nodes.Num() - 40];
	TestTrue(TEXT("deeper downstream"), Inland.Depth > C.Nodes[0].Depth + 50.0);
	TestTrue(TEXT("the mouth shoals and opens"), C.Nodes.Last().Depth < 20.0 && C.Nodes.Last().HalfWidth > 1.4 * Inland.HalfWidth);
	for (int32 i = C.Nodes.Num() - 39; i < C.Nodes.Num(); ++i)
	{
		if (!TestTrue(TEXT("without a step"), FMath::Abs(C.Nodes[i].Depth - C.Nodes[i - 1].Depth) < 30.0)) return false;
	}
	TestEqual(TEXT("no fall on a gentle slope"), Water.Falls.Num(), 0);
	return Descends(*this, C);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHydroLakeTest, "UnrealMCPTest.Hydrology.HollowMakesALake", HydroTestFlags)
bool FHydroLakeTest::RunTest(const FString&)
{
	const FVector Hollow = At(60000.0, 0.0);
	auto Relief = [&Hollow](const FVector& Dir)
	{
		const double D = FVector::Dist(Dir, Hollow) * HydroR;
		return Dome(Dir) - 1500.0 * FMath::Max(0.0, 1.0 - FMath::Square(D / 6000.0));
	};
	FPlanetHydrology Water;
	Water.Build(Relief, HydroR, { At(20000.0, 0.0) });
	if (!TestEqual(TEXT("one lake"), Water.Lakes.Num(), 1)) return false;
	const FPlanetLake& Lake = Water.Lakes[0];
	TestTrue(TEXT("filled above its bottom"), Lake.Level > Relief(Hollow) + 100.0);
	TestTrue(TEXT("but not above the dome at its upper shore"), Lake.Level < Dome(At(54000.0, 0.0)));
	TestTrue(TEXT("holds several cells"), Lake.Cells.Num() > 20);
	const FPlanetCourse& C = Water.Courses[0];
	TestTrue(TEXT("flows out and on to the sea"), C.End == EPlanetCourseEnd::Sea);
	FPlanetHydrology::FWaterAt Here;
	TestTrue(TEXT("water in the hollow"), Water.Water(Hollow, Here));
	TestEqual(TEXT("at the lake level"), Here.Level, Lake.Level, 1.0);
	return Descends(*this, C);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHydroJoinTest, "UnrealMCPTest.Hydrology.CoursesJoin", HydroTestFlags)
bool FHydroJoinTest::RunTest(const FString&)
{
	// A valley along bearing 0: both courses end up in it.
	auto Valley = [](const FVector& Dir) { return Dome(Dir) + FMath::Min(3000.0, FMath::Abs(Dir.Y) * HydroR * 0.2); };
	FPlanetHydrology Water;
	Water.Build(Valley, HydroR, { At(20000.0, 0.0), At(50000.0, 0.15) });
	if (!TestEqual(TEXT("two courses"), Water.Courses.Num(), 2)) return false;
	const FPlanetCourse& Second = Water.Courses[1];
	TestTrue(TEXT("the second joins the first"), Second.End == EPlanetCourseEnd::Course && Second.Joins == 0);
	if (Second.Joins != 0) return false;
	const FPlanetRiverNode& Into = Water.Courses[0].Nodes[Second.JoinNode];
	TestEqual(TEXT("level with it"), Second.Nodes.Last().Level, Into.Level, 1.0);
	return Descends(*this, Second) && Descends(*this, Water.Courses[0]);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHydroGrowthTest, "UnrealMCPTest.Hydrology.LongRiversAreWide", HydroTestFlags)
bool FHydroGrowthTest::RunTest(const FString&)
{
	auto Across = [](double Km) { return 2.0 * FPlanetHydrology::HalfWidthAfter(Km * 100000.0) / 100.0; };
	TestTrue(FString::Printf(TEXT("a stream at 100 m (%.0f m)"), Across(0.1)), Across(0.1) < 8.0);
	TestTrue(FString::Printf(TEXT("a river at 10 km (%.0f m)"), Across(10.0)), Across(10.0) > 18.0);
	TestTrue(FString::Printf(TEXT("a large one at 49 km (%.0f m)"), Across(49.0)), Across(49.0) > 28.0);
	TestTrue(TEXT("never wider than what the ground is cut for"), FPlanetHydrology::HalfWidthAfter(1.0e9) <= FPlanetHydrology::WidestHalf);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHydroFallTest, "UnrealMCPTest.Hydrology.CliffMakesAFall", HydroTestFlags)
bool FHydroFallTest::RunTest(const FString&)
{
	// A ten metre scarp 600 m from the pole.
	auto Scarp = [](const FVector& Dir) { return Dome(Dir) + (FromPole(Dir) < 60000.0 ? 1000.0 : 0.0); };
	FPlanetHydrology Water;
	Water.Build(Scarp, HydroR, { At(20000.0, 1.0) });
	if (!TestEqual(TEXT("one fall"), Water.Falls.Num(), 1)) return false;
	const FPlanetFall& Fall = Water.Falls[0];
	TestTrue(TEXT("at least 3 m"), Fall.Top - Fall.Bottom >= FPlanetHydrology::FallDrop);
	// The same fall right by the sea: its pool keeps its width.
	auto Shore = [](const FVector& Dir) { return Dome(Dir) + (FromPole(Dir) < 196000.0 ? 1000.0 : 0.0); };
	FPlanetHydrology Close;
	Close.Build(Shore, HydroR, { At(20000.0, 1.0) });
	if (!TestEqual(TEXT("one fall by the sea"), Close.Falls.Num(), 1)) return false;
	const TArray<FPlanetRiverNode>& Reach = Close.Courses[0].Nodes;
	for (int32 i = Close.Falls[0].Node; i < Reach.Num(); ++i)
	{
		if (!TestTrue(TEXT("the pool keeps its width"), Reach[i].HalfWidth < 1.1 * Reach[Close.Falls[0].Node].HalfWidth)) return false;
	}
	TestEqual(TEXT("at the scarp"), FromPole(Fall.Dir), 60000.0, 1500.0);
	const FPlanetRiverNode& Lip = Water.Courses[0].Nodes[Fall.Node];
	const FPlanetRiverNode& Foot = Water.Courses[0].Nodes[Fall.Node + 1];
	TestTrue(TEXT("marked on the course"), Lip.bFall);
	TestTrue(TEXT("steeper than 3 m over 5 m"),
		(Lip.Level - Foot.Level) / (FVector::Dist(Lip.Dir, Foot.Dir) * HydroR) >= FPlanetHydrology::FallSlope);
	TestTrue(TEXT("a pool at the foot"), Foot.Depth > Lip.Depth + 50.0);
	return Descends(*this, Water.Courses[0]);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHydroCarveTest, "UnrealMCPTest.Hydrology.BedAndValley", HydroTestFlags)
bool FHydroCarveTest::RunTest(const FString&)
{
	FPlanetHydrology Water;
	Water.Build(Dome, HydroR, { At(20000.0, 0.3) });
	const FPlanetRiverNode& N = Water.Courses[0].Nodes[150];
	const FVector Side = FVector::CrossProduct(N.Dir, Water.Courses[0].Nodes[151].Dir - N.Dir).GetSafeNormal(1e-24);
	auto Aside = [&](double Distance) { return (N.Dir + Side * (Distance / HydroR)).GetSafeNormal(); };

	const double Bed = Water.Carve(N.Dir, Dome(N.Dir));
	TestTrue(TEXT("the bed lies under the water"), Bed < N.Level - 50.0);
	for (const double Sign : { -1.0, 1.0 })
	{
		const FVector Bank = Aside(Sign * (N.HalfWidth + 150.0));
		TestTrue(TEXT("the banks hold the water"), Water.Carve(Bank, Dome(Bank)) >= N.Level);
	}
	const FVector Far = Aside(FPlanetHydrology::Influence + 1000.0);
	TestEqual(TEXT("far ground is untouched"), Water.Carve(Far, Dome(Far)), Dome(Far), 0.01);

	// High ground beside the course is cut into a valley, without a step where the course stops acting.
	auto Cut = [&](double Distance) { return Water.Carve(Aside(Distance), Dome(Aside(Distance)) + 3000.0); };
	double Previous = Cut(N.HalfWidth);
	for (double D = N.HalfWidth + 100.0; D < FPlanetHydrology::Influence + 500.0; D += 100.0)
	{
		const double Here = Cut(D);
		if (!TestTrue(TEXT("the valley side has no step"), FMath::Abs(Here - Previous) < 700.0)) return false;
		Previous = Here;
	}

	FPlanetHydrology::FWaterAt Here;
	TestTrue(TEXT("water over the bed"), Water.Water(N.Dir, Here) && FMath::Abs(Here.Level - N.Level) < 30.0);
	TestTrue(TEXT("it flows down the course"), FVector::DotProduct(Here.Flow, Water.Courses[0].Nodes[151].Dir - N.Dir) > 0.0);
	TestFalse(TEXT("none far away"), Water.Water(Far, Here));
	TestTrue(TEXT("bank distance"), Water.BankDistance(N.Dir) < 0.0 && Water.BankDistance(Far) >= FPlanetHydrology::Influence);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHydroSheetTest, "UnrealMCPTest.Hydrology.WaterToDraw", HydroTestFlags)
bool FHydroSheetTest::RunTest(const FString&)
{
	auto Scarp = [](const FVector& Dir) { return Dome(Dir) + (FromPole(Dir) < 60000.0 ? 1000.0 : 0.0); };
	FPlanetHydrology Water;
	Water.Build(Scarp, HydroR, { At(20000.0, 1.0) });
	const TArray<FPlanetSheet> Sheets = Water.Sheets([&](const FVector& Dir) { return Water.Carve(Dir, Scarp(Dir)); },
		[](const FVector&) { return FVector2f(0.2f, 0.1f); });
	if (!TestEqual(TEXT("a ribbon and the falling sheet"), Sheets.Num(), 2)) return false;
	const FPlanetSheet& S = Sheets[0];
	const FPlanetSheet& Nappe = Sheets[1];
	TestTrue(TEXT("faces to draw"), S.Triangles.Num() > 1000 && S.Triangles.Num() % 3 == 0);
	TestEqual(TEXT("one colour and one flow per vertex"), S.Colors.Num() + S.FlowZ.Num(), 2 * S.Vertices.Num());
	const FPlanetFall& Fall = Water.Falls[0];
	double Lowest = UE_BIG_NUMBER, Highest = -UE_BIG_NUMBER;
	for (int32 i = 0; i < Nappe.Vertices.Num(); ++i)
	{
		const double Level = (Nappe.Center + Nappe.Vertices[i]).Size() - HydroR;
		Lowest = FMath::Min(Lowest, Level);
		Highest = FMath::Max(Highest, Level);
		TestEqual(TEXT("white water"), Nappe.Colors[i].R, 1.f);
	}
	TestEqual(TEXT("from the lip"), Highest, Fall.Top, 2.0);
	TestEqual(TEXT("to the foot"), Lowest, Fall.Bottom, 2.0);
	// Every triangle keeps its corners close: no sheet stretched across the planet.
	for (int32 i = 0; i < S.Triangles.Num(); i += 3)
	{
		if (!TestTrue(TEXT("small faces"), FVector::Dist(S.Vertices[S.Triangles[i]], S.Vertices[S.Triangles[i + 1]]) < 3000.0)) return false;
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHydroWidthTest, "UnrealMCPTest.Hydrology.WidthAtEverySize", HydroTestFlags)
bool FHydroWidthTest::RunTest(const FString&)
{
	// Two points of a course are so close, seen from the centre of a real planet, that a careless normal is zero:
	// the ribbon and the falling sheet then shrink to a line nobody sees.
	for (const double Km : { 17.37, 100.0, 1000.0, 10000.0 })
	{
		const double R = Km * 100000.0;
		auto Away = [R](const FVector& Dir) { return FVector2D(Dir.X, Dir.Y).Size() * R; };
		auto Scarp = [&](const FVector& Dir) { return (200000.0 - Away(Dir)) * 0.1 + (Away(Dir) < 60000.0 ? 1000.0 : 0.0); };
		FPlanetHydrology Water;
		Water.Build(Scarp, R, { FVector(20000.0 / R, 0.0, 1.0).GetSafeNormal() });
		const TArray<FPlanetSheet> Sheets = Water.Sheets([&](const FVector& Dir) { return Water.Carve(Dir, Scarp(Dir)); },
			[](const FVector&) { return FVector2f(0.2f, 0.1f); });
		if (!TestEqual(FString::Printf(TEXT("%.0f km: a ribbon and a fall"), Km), Sheets.Num(), 2)) return false;
		const TArray<FPlanetRiverNode>& Nodes = Water.Courses[0].Nodes;
		double Narrowest = UE_BIG_NUMBER;
		for (int32 i = 10; i < Nodes.Num(); ++i)
		{
			const TArray<FVector>& V = Sheets[0].Vertices;
			if (Nodes[i].bFall)
			{
				// The lip is as wide as the sheet that leaves it.
				TestEqual(TEXT("no corner over the drop"), FVector::Dist(V[i * 5], V[i * 5 + 4]), FVector::Dist(Sheets[1].Vertices[0], Sheets[1].Vertices[4]), 2.0);
				continue;
			}
			Narrowest = FMath::Min(Narrowest, FVector::Dist(V[i * 5], V[i * 5 + 4]) / (2.0 * Nodes[i].HalfWidth));
		}
		TestTrue(FString::Printf(TEXT("%.0f km: the ribbon spans its bed everywhere (%.2f)"), Km, Narrowest), Narrowest > 0.95);
		const TArray<FVector>& N = Sheets[1].Vertices;
		const double Across = FVector::Dist(N[0], N[4]), Thrown = FVector::Dist2D(N[2], N[N.Num() - 3]);
		TestTrue(FString::Printf(TEXT("%.0f km: the fall is a sheet (%.0f cm wide)"), Km, Across), Across > 200.0);
		TestTrue(FString::Printf(TEXT("%.0f km: thrown over its lip (%.0f cm)"), Km, Thrown), Thrown > 100.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHydroPlanetTest, "UnrealMCPTest.Hydrology.StartingPlanet", HydroTestFlags)
bool FHydroPlanetTest::RunTest(const FString&)
{
	FPlanetShape Shape;
	Shape.Init(1337, HydroR, 150000.0, 45000.0);
	if (!TestTrue(TEXT("the planet has water courses"), Shape.Hydrology.IsValid())) return false;
	const FPlanetHydrology& Water = *Shape.Hydrology;
	TestTrue(TEXT("about twenty of them"), Water.Courses.Num() >= 15);

	int32 ToSea = 0, ToCourse = 0, ToLake = 0, Wet = 0, Points = 0;
	double Longest = 0.0;
	for (const FPlanetCourse& Course : Water.Courses)
	{
		if (!Descends(*this, Course)) return false;
		ToSea += Course.End == EPlanetCourseEnd::Sea;
		ToCourse += Course.End == EPlanetCourseEnd::Course;
		ToLake += Course.End == EPlanetCourseEnd::Lake;
		TestTrue(TEXT("springs from high ground"), Shape.RawHeight(Course.Nodes[0].Dir) > 2000.0);
		double Length = 0.0;
		for (int32 i = 1; i < Course.Nodes.Num(); ++i)
		{
			const FPlanetRiverNode& Node = Course.Nodes[i];
			Length += FVector::Dist(Node.Dir, Course.Nodes[i - 1].Dir) * HydroR;
			if (Node.Level < 30.0 || Node.bFall || Course.Nodes[i - 1].bFall) continue;
			++Points;
			const double Level = Shape.WaterLevel(Node.Dir);
			Wet += Shape.Height(Node.Dir) < Level - 30.0;
		}
		Longest = FMath::Max(Longest, Length);
	}
	int32 Widest = 0;
	for (const FPlanetLake& Lake : Water.Lakes) Widest = FMath::Max(Widest, Lake.Cells.Num());
	AddInfo(FString::Printf(TEXT("%d courses (%d to the sea, %d into another, %d into a lake), longest %.0f m, %d lakes (widest %d cells), %d falls, %d of %d points under water"),
		Water.Courses.Num(), ToSea, ToCourse, ToLake, Longest / 100.0, Water.Lakes.Num(), Widest, Water.Falls.Num(), Wet, Points));
	TestTrue(TEXT("most reach the sea or another course"), ToSea + ToCourse > Water.Courses.Num() / 2);
	TestTrue(TEXT("their beds hold water"), Points > 200 && Wet > Points * 98 / 100);
	TestTrue(TEXT("some are deep enough to swim"), Water.Courses.ContainsByPredicate([&](const FPlanetCourse& C)
		{ return C.Nodes.ContainsByPredicate([&](const FPlanetRiverNode& N) { return N.Level > 100.0 && N.Level - Shape.Height(N.Dir) > 150.0; }); }));

	const FVector Spawn = Shape.FindSpawnDirection();
	TestEqual(TEXT("one lands on dry ground"), Shape.WaterLevel(Spawn), 0.0);
	double Closest = UE_BIG_NUMBER;
	for (const FPlanetFall& Fall : Water.Falls)
	{
		TestTrue(TEXT("a fall loses at least 3 m"), Fall.Top - Fall.Bottom >= FPlanetHydrology::FallDrop);
		Closest = FMath::Min(Closest, FVector::Dist(Fall.Dir, Spawn) * HydroR);
	}
	AddInfo(FString::Printf(TEXT("nearest fall %.0f m from the landing site"), Closest / 100.0));
	TestTrue(TEXT("a fall near the start"), Closest < 80000.0);

	// The same seed gives the same rivers, traced anew.
	FPlanetShape Raw;
	Raw.bHydrology = false;
	Raw.Init(1337, HydroR, 150000.0, 45000.0);
	FPlanetHydrology Again;
	TArray<FVector> Sources;
	for (const FPlanetCourse& Course : Water.Courses) Sources.Add(Course.Nodes[0].Dir);
	Again.Build([&Raw](const FVector& Dir) { return Raw.RawHeight(Dir); }, HydroR, Sources);
	TestEqual(TEXT("same falls"), Again.Falls.Num(), Water.Falls.Num());
	TestEqual(TEXT("same lakes"), Again.Lakes.Num(), Water.Lakes.Num());

	// The edges of the ribbons go into the banks: no water hanging in the air.
	int32 Edges = 0, Hanging = 0;
	for (const FPlanetSheet& Sheet : Water.Sheets([&](const FVector& Dir) { return Shape.Height(Dir); },
		[](const FVector&) { return FVector2f::ZeroVector; }))
	{
		if (!Sheet.bRibbon) continue;
		for (int32 i = 0; i + 4 < Sheet.Vertices.Num(); i += 5)
		{
			for (const int32 Side : { i, i + 4 })
			{
				const FVector P = Sheet.Center + Sheet.Vertices[Side];
				FPlanetHydrology::FWaterAt There;
				// The sea and the lakes cover their own edges.
				// Inside the channel the bed lies under it by design.
				if (Water.BankDistance(P.GetSafeNormal()) < 0.0) continue;
				if (P.Size() - HydroR < 40.0 || (Water.Water(P.GetSafeNormal(), There) && There.bLake)) continue;
				++Edges;
				Hanging += Shape.Height(P.GetSafeNormal()) < P.Size() - HydroR - 60.0;
			}
		}
	}
	AddInfo(FString::Printf(TEXT("%d of %d ribbon edge points hang over lower ground"), Hanging, Edges));
	TestTrue(TEXT("few edges hang"), Edges > 500 && Hanging < Edges / 10);

	// The shores are walked down to, the sides are those of a valley (T238). Falls and torrents aside.
	TArray<double> Shores, Sides, Cuts, Wild;
	for (const FPlanetCourse& Course : Water.Courses)
	{
		for (int32 i = 20; i + 20 < Course.Nodes.Num(); i += 7)
		{
			const FPlanetRiverNode& Node = Course.Nodes[i];
			if (Node.Level < 100.0 || Node.Lake != INDEX_NONE || Course.Nodes[i - 15].Level - Course.Nodes[i + 15].Level > 1500.0) continue;
			const FVector Side = FVector::CrossProduct(Node.Dir, Course.Nodes[i + 1].Dir - Node.Dir).GetSafeNormal(FPlanetHydrology::Tiny);
			for (const double Sign : { -1.0, 1.0 })
			{
				const auto Ground = [&](double Beside) { return Shape.Height((Node.Dir + Side * (Sign * (Node.HalfWidth + Beside) / HydroR)).GetSafeNormal()); };
				const auto Raw2 = [&](double Beside) { return Shape.RawHeight((Node.Dir + Side * (Sign * (Node.HalfWidth + Beside) / HydroR)).GetSafeNormal()); };
				Shores.Add(FMath::Abs(Ground(600.0) - Ground(50.0)) / 550.0);
				for (double D = 600.0; D < 13000.0; D += 400.0)
				{
					Sides.Add(FMath::Abs(Ground(D + 400.0) - Ground(D)) / 400.0);
					Wild.Add(FMath::Abs(Raw2(D + 400.0) - Raw2(D)) / 400.0);
				}
				Cuts.Add(Shape.RawHeight((Node.Dir + Side * (Sign * (Node.HalfWidth + 4000.0) / HydroR)).GetSafeNormal()) - Node.Level);
			}
		}
	}
	const auto Share = [](TArray<double>& Values, double At) { Values.Sort(); return Values.IsEmpty() ? 0.0 : Values[FMath::Min(Values.Num() - 1, int32(At * Values.Num()))]; };
	const FString Told = FString::Printf(TEXT("shore: half under %.2f, 95 %% under %.2f; sides: %.2f, %.2f; the same ground uncut: %.2f, %.2f; 40 m away over the water: %.0f cm, %.0f cm"),
		Share(Shores, 0.5), Share(Shores, 0.95), Share(Sides, 0.5), Share(Sides, 0.95), Share(Wild, 0.5), Share(Wild, 0.95), Share(Cuts, 0.5), Share(Cuts, 0.95));
	UE_LOG(LogTemp, Display, TEXT("HYDRO %s"), *Told);
	TestTrue(TEXT("one walks down to the water; ") + Told, Share(Shores, 0.5) < 0.2 && Share(Shores, 0.95) < 0.45);
	TestTrue(TEXT("no trench: the sides hardly steeper than the land they are cut in; ") + Told, Share(Sides, 0.95) < Share(Wild, 0.95) + 0.25);

	// Places to go and see.
	for (const TCHAR* Kind : { TEXT("source"), TEXT("torrent"), TEXT("tarn"), TEXT("fall"), TEXT("fall-view") })
	{
		TestFalse(FString::Printf(TEXT("a place called %s"), Kind), Shape.FindWaterDirection(Kind).IsZero());
	}
	for (const TCHAR* Kind : { TEXT("torrent"), TEXT("tarn"), TEXT("fall") })
	{
		const FVector Dir = Shape.FindWaterDirection(Kind);
		TestTrue(FString::Printf(TEXT("%s is in water"), Kind), Shape.Height(Dir) < Shape.WaterLevel(Dir));
	}
	const FPlanetFall* Seen = Shape.LandingFall();
	if (!TestNotNull(TEXT("a fall to see"), Seen)) return false;
	TestTrue(TEXT("seen from close by"), FVector::Dist(Shape.FindWaterDirection(TEXT("fall-view")), Seen->Dir) * HydroR < 3500.0);
	AddInfo(FString::Printf(TEXT("landing fall: %.1f m, lip at %s, view from %s"), (Seen->Top - Seen->Bottom) / 100.0,
		*Seen->Dir.ToString(), *Shape.FindWaterDirection(TEXT("fall-view")).ToString()));

	// Neither snow nor grass in the beds.
	for (const FPlanetRiverNode& Node : Water.Courses[0].Nodes)
	{
		const FLinearColor W = Shape.Weights(Node.Dir, Shape.Height(Node.Dir), 1.0);
		if (Shape.Height(Node.Dir) < Shape.WaterLevel(Node.Dir) - 60.0 && !TestTrue(TEXT("bare bed"), W.A == 0.f && W.G == 0.f)) return false;
	}
	return true;
}

#endif
