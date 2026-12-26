// Points of interest (B7): camp, dock, strip and ruins, placed by the seed where the ground allows them.
#include "Misc/AutomationTest.h"
#include "PlanetDetail.h"
#include "PlanetSites.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PlanetSitesTests
{
	constexpr auto Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	/** The game's own planet (100 km, seed 1337). */
	const FPlanetShape& Planet()
	{
		static const FPlanetShape Shape = []
		{
			FPlanetShape S;
			double Mountains = 0.0, Depth = 0.0;
			PlanetDetail::ReliefFromRadius(1.0e7, Mountains, Depth);
			S.Init(1337, 1.0e7, Mountains, Depth);
			return S;
		}();
		return Shape;
	}

	PlanetSites::FAtlas& Atlas()
	{
		static PlanetSites::FAtlas A(Planet());
		return A;
	}

	/** One site of each kind, the nearest to the landing site. */
	bool Find(PlanetSites::EKind Kind, PlanetSites::FSite& Out)
	{
		static const FVector Spawn = Planet().FindSpawnDirection();
		return Atlas().Nearest(Spawn, Kind, 4.0e6, Out);
	}
}

// Each kind exists within 40 km of the landing site.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSitesEveryKindTest, "UnrealMCPTest.Sites.EveryKind", PlanetSitesTests::Flags)
bool FPlanetSitesEveryKindTest::RunTest(const FString&)
{
	for (int32 k = 0; k < int32(PlanetSites::EKind::Count); ++k)
	{
		PlanetSites::FSite Site;
		const bool bFound = PlanetSitesTests::Find(PlanetSites::EKind(k), Site);
		TestTrue(FString::Printf(TEXT("kind %d within 40 km of the landing site"), k), bFound);
		if (bFound) TestEqual(TEXT("of the kind asked"), int32(Site.Kind), k);
	}
	return true;
}

// What PCG spreads around a camp or ruins (B7, E7) never lies on a piece, in the middle of the camp nor far away.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSitesOpenGroundTest, "UnrealMCPTest.Sites.OpenGround", PlanetSitesTests::Flags)
bool FPlanetSitesOpenGroundTest::RunTest(const FString&)
{
	const FPlanetShape& Shape = PlanetSitesTests::Planet();
	for (const PlanetSites::EKind Kind : { PlanetSites::EKind::Camp, PlanetSites::EKind::Ruins })
	{
		PlanetSites::FSite Site;
		if (!TestTrue(TEXT("a site"), PlanetSitesTests::Find(Kind, Site))) continue;
		TArray<PlanetSites::FPiece> Pieces;
		PlanetSites::Build(Shape, Site, Pieces);
		int32 Open = 0, OnPiece = 0;
		for (double X = -1400.0; X <= 1400.0; X += 100.0)
		{
			for (double Y = -1400.0; Y <= 1400.0; Y += 100.0) Open += PlanetSites::OpenGround(Shape, Site, Pieces, X, Y) > 0.0;
		}
		for (const PlanetSites::FPiece& P : Pieces)
		{
			const FVector2D At = Site.Where(Shape.Radius, P.Place.GetLocation().GetSafeNormal());
			const double Low = FMath::Abs(P.Place.GetLocation().Size() - Shape.Surface(P.Place.GetLocation().GetSafeNormal()).Size());
			if (Low < 30.0 && PlanetSites::OpenGround(Shape, Site, Pieces, At.X, At.Y) > 0.0) ++OnPiece;
		}
		TestTrue(FString::Printf(TEXT("room around %s: %d places"), PlanetSites::KindName(Kind), Open), Open > 150);
		TestEqual(TEXT("none on a piece"), OnPiece, 0);
		TestEqual(TEXT("none far away"), PlanetSites::OpenGround(Shape, Site, Pieces, 2500.0, 0.0), 0.0);
	}
	return true;
}

// The same place gives the same sites, whichever order they are asked in, and Near agrees with its range.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSitesSameTest, "UnrealMCPTest.Sites.Deterministic", PlanetSitesTests::Flags)
bool FPlanetSitesSameTest::RunTest(const FString&)
{
	const FPlanetShape& Shape = PlanetSitesTests::Planet();
	const FVector Spawn = Shape.FindSpawnDirection();
	TArray<PlanetSites::FSite> Wide, Narrow, Again;
	PlanetSitesTests::Atlas().Near(Spawn, 800000.0, Wide);
	PlanetSites::FAtlas Fresh(Shape);
	Fresh.Near(Spawn, 300000.0, Narrow);
	Fresh.Near(Spawn, 800000.0, Again);
	TestTrue(FString::Printf(TEXT("sites within 8 km: %d"), Wide.Num()), Wide.Num() >= 5);
	if (!TestEqual(TEXT("same number"), Again.Num(), Wide.Num())) return false;
	for (const PlanetSites::FSite& A : Wide)
	{
		const PlanetSites::FSite* B = Again.FindByPredicate([&A](const PlanetSites::FSite& S) { return S.Dir.Equals(A.Dir, 1e-12); });
		if (!TestNotNull(TEXT("same site"), B)) return false;
		TestTrue(TEXT("same kind, seed and bearing"), B->Kind == A.Kind && B->Seed == A.Seed && B->Forward.Equals(A.Forward, 1e-12));
		const double D = FVector::Dist(A.Dir, Spawn) * Shape.Radius;
		TestTrue(TEXT("within the range"), D <= 800000.0);
		const bool bInNarrow = Narrow.ContainsByPredicate([&A](const PlanetSites::FSite& S) { return S.Dir.Equals(A.Dir, 1e-12); });
		TestEqual(TEXT("the narrow search keeps the near ones only"), bInNarrow, D <= 300000.0);
	}
	return true;
}

// Camps, ruins and strips lie on dry ground, gentle enough for each; a dock leads from the shore to deep water.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSitesGroundTest, "UnrealMCPTest.Sites.Ground", PlanetSitesTests::Flags)
bool FPlanetSitesGroundTest::RunTest(const FString&)
{
	const FPlanetShape& Shape = PlanetSitesTests::Planet();
	const double R = Shape.Radius;
	PlanetSites::FSite Site;
	for (const PlanetSites::EKind Kind : { PlanetSites::EKind::Camp, PlanetSites::EKind::Ruins, PlanetSites::EKind::Strip })
	{
		if (!TestTrue(TEXT("found"), PlanetSitesTests::Find(Kind, Site))) return false;
		const double HalfX = Kind == PlanetSites::EKind::Strip ? PlanetSites::StripLength * 0.5 : 600.0;
		const double HalfY = Kind == PlanetSites::EKind::Strip ? PlanetSites::StripWidth * 0.5 : 600.0;
		double Last = Shape.Height(Site.At(R, -HalfX, 0.0));
		for (double X = -HalfX; X <= HalfX; X += 300.0)
		{
			for (double Y = -HalfY; Y <= HalfY; Y += HalfY)
			{
				const FVector D = Site.At(R, X, Y);
				const double H = Shape.Height(D);
				if (!TestTrue(FString::Printf(TEXT("%s dry at %.0f, %.0f"), PlanetSites::KindName(Kind), X, Y), H > Shape.WaterLevel(D) + 50.0)) return false;
			}
			const double H = Shape.Height(Site.At(R, X, 0.0));
			if (!TestTrue(FString::Printf(TEXT("%s: step of %.0f cm over 3 m"), PlanetSites::KindName(Kind), H - Last), FMath::Abs(H - Last) < 60.0)) return false;
			Last = H;
		}
	}
	if (!TestTrue(TEXT("dock found"), PlanetSitesTests::Find(PlanetSites::EKind::Dock, Site))) return false;
	const FVector End = Site.At(R, PlanetSites::DockLength, 0.0), Land = Site.At(R, -Site.Back, 0.0);
	TestTrue(TEXT("a boat floats at the end of the dock"), Shape.WaterLevel(End) - Shape.Height(End) >= 150.0);
	TestTrue(TEXT("the deck is above the water"), Site.Level >= Shape.WaterLevel(End) + PlanetSites::DockHeight - 1.0);
	TestTrue(FString::Printf(TEXT("one steps onto the deck from the land (%.0f cm)"), Site.Level - Shape.Height(Land)), FMath::Abs(Site.Level - Shape.Height(Land)) <= 45.0);
	return true;
}

// Every kind is built of enough pieces, none floating, none out of the site, and the dock's deck has no hole.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSitesBuildTest, "UnrealMCPTest.Sites.Build", PlanetSitesTests::Flags)
bool FPlanetSitesBuildTest::RunTest(const FString&)
{
	const FPlanetShape& Shape = PlanetSitesTests::Planet();
	const double R = Shape.Radius;
	for (int32 k = 0; k < int32(PlanetSites::EKind::Count); ++k)
	{
		const PlanetSites::EKind Kind = PlanetSites::EKind(k);
		PlanetSites::FSite Site;
		if (!TestTrue(TEXT("found"), PlanetSitesTests::Find(Kind, Site))) return false;
		TArray<PlanetSites::FPiece> Pieces;
		PlanetSites::Build(Shape, Site, Pieces);
		TestTrue(FString::Printf(TEXT("%s: %d pieces"), PlanetSites::KindName(Kind), Pieces.Num()), Pieces.Num() >= 15);
		int32 Grounded = 0;
		TArray<FVector2D> Deck;   // front and back edge of each deck plank
		for (const PlanetSites::FPiece& P : Pieces)
		{
			const FVector C = P.Place.GetLocation();
			const FVector Up = C.GetSafeNormal();
			TestTrue(TEXT("inside the site"), FVector::Dist(C, Shape.Surface(Site.Dir)) <= PlanetSites::Reach(Kind));
			// Half of the box along the vertical.
			const FVector Half = P.Size * 0.5;
			const FVector L = P.Place.GetRotation().UnrotateVector(Up).GetAbs();
			const double Drop = FVector::DotProduct(L, Half);
			const double Bottom = C.Size() - R - Drop - Shape.Height(Up);
			if (Bottom <= 5.0) ++Grounded;
			TestTrue(FString::Printf(TEXT("%s: not buried (top %.0f cm)"), PlanetSites::KindName(Kind), Bottom + 2.0 * Drop), Bottom + 2.0 * Drop > 5.0);
			if (Kind == PlanetSites::EKind::Dock && P.Part == PlanetSites::EPart::Plank)
			{
				const double X = Site.Where(R, Up).X;
				Deck.Add(FVector2D(X - P.Size.Y * 0.5, X + P.Size.Y * 0.5));
			}
		}
		TestTrue(FString::Printf(TEXT("%s: %d pieces rest on the ground"), PlanetSites::KindName(Kind), Grounded), Grounded >= 4);
		if (Kind == PlanetSites::EKind::Dock)
		{
			Deck.Sort([](const FVector2D& A, const FVector2D& B) { return A.X < B.X; });
			double Edge = -Site.Back;
			for (const FVector2D& E : Deck)
			{
				if (!TestTrue(FString::Printf(TEXT("gap of %.0f cm in the deck"), E.X - Edge), E.X - Edge <= 6.0)) return false;
				Edge = FMath::Max(Edge, E.Y);
			}
			TestTrue(TEXT("the deck reaches the end"), Edge >= PlanetSites::DockLength - 40.0);
		}
	}
	return true;
}

// The plants leave the strip and the middle of the camp, and come back outside.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSitesClearsTest, "UnrealMCPTest.Sites.Clears", PlanetSitesTests::Flags)
bool FPlanetSitesClearsTest::RunTest(const FString&)
{
	const double R = 1.0e7;
	PlanetSites::FSite S;
	S.Dir = FVector::UpVector;
	S.Forward = FVector::ForwardVector;
	S.Kind = PlanetSites::EKind::Strip;
	TestTrue(TEXT("no grass on the strip"), PlanetSites::Clears(S, R, S.At(R, 8000.0, 900.0), true));
	TestFalse(TEXT("grass beside the strip"), PlanetSites::Clears(S, R, S.At(R, 8000.0, 2000.0), true));
	TestTrue(TEXT("no tree just beside it"), PlanetSites::Clears(S, R, S.At(R, 8000.0, 1700.0), false));
	TestFalse(TEXT("trees far from it"), PlanetSites::Clears(S, R, S.At(R, 0.0, 6000.0), false));
	S.Kind = PlanetSites::EKind::Camp;
	TestTrue(TEXT("no grass around the fire"), PlanetSites::Clears(S, R, S.At(R, 100.0, 100.0), true));
	TestFalse(TEXT("grass at the edge of the camp"), PlanetSites::Clears(S, R, S.At(R, 800.0, 0.0), true));
	TestTrue(TEXT("no tree in the camp"), PlanetSites::Clears(S, R, S.At(R, 700.0, 0.0), false));
	S.Kind = PlanetSites::EKind::Ruins;
	TestFalse(TEXT("grass grows in the ruins"), PlanetSites::Clears(S, R, S.At(R, 0.0, 0.0), true));
	TestTrue(TEXT("no tree through the stones"), PlanetSites::Clears(S, R, S.At(R, 700.0, 0.0), false));
	return true;
}

#endif
