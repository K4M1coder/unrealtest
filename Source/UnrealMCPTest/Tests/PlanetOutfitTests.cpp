#include "PlanetCloth.h"
#include "PlanetOutfit.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PlanetOutfitTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** A cape 40 cm wide behind somebody at Feet who looks along +Y. */
	TArray<FVector> Shoulders(const FVector& Feet)
	{
		TArray<FVector> Out;
		for (int32 i = 0; i < 9; ++i) Out.Add(Feet + FVector(-20.0 + 5.0 * i, -14.0, 145.0));
		return Out;
	}

	FVector Hem(const PlanetCloth::FSheet& S)
	{
		FVector Sum = FVector::ZeroVector;
		for (int32 c = 0; c < S.Columns; ++c) Sum += S.Points[(S.Rows - 1) * S.Columns + c];
		return Sum / S.Columns;
	}
}

// A sheet hangs, gives way to the wind and to the run, rests on the body, and survives jumps and slow frames.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetClothTest, "UnrealMCPTest.Outfit.Cloth", PlanetOutfitTests::Flags)
bool FPlanetClothTest::RunTest(const FString&)
{
	using namespace PlanetCloth;
	using namespace PlanetOutfitTests;
	const FVector Far(3.0e6, -2.0e6, 1.0e5);   // far from the origin, as on the planet
	const TArray<FVector> Top = Shoulders(Far);
	const FVector Middle = Top[4];
	auto Run = [&](FSheet& S, const FAir& Air, TConstArrayView<FCapsule> Body, double Seconds, double Dt = 1.0 / 60.0)
	{
		for (double T = 0.0; T < Seconds; T += Dt) S.Step(Dt, Top, Air, Body);
	};

	FSheet Calm;
	Calm.Cut(Top, 80.0, 14, 1.3);
	TestEqual(TEXT("one point per place"), Calm.Points.Num(), 9 * 14);
	Run(Calm, FAir(), {}, 4.0);
	TestTrue(FString::Printf(TEXT("it hangs down 80 cm (%.1f)"), Middle.Z - Hem(Calm).Z), FMath::Abs(Middle.Z - Hem(Calm).Z - 80.0) < 5.0);
	TestTrue(FString::Printf(TEXT("without stretching (%.3f)"), Calm.Stretch()), Calm.Stretch() < 1.06);

	FAir Breeze, Gale;
	Breeze.Flow = FVector(0.0, -200.0, 0.0);
	Gale.Flow = FVector(0.0, -900.0, 0.0);
	FSheet Light, Strong;
	Light.Cut(Top, 80.0, 14, 1.3);
	Strong.Cut(Top, 80.0, 14, 1.3);
	Run(Light, Breeze, {}, 4.0);
	Run(Strong, Gale, {}, 4.0);
	const double A = Middle.Y - Hem(Light).Y, B = Middle.Y - Hem(Strong).Y;
	TestTrue(FString::Printf(TEXT("a breeze lifts it a little (%.1f cm)"), A), A > 3.0 && A < 45.0);
	TestTrue(FString::Printf(TEXT("a gale streams it out (%.1f cm)"), B), B > 50.0 && B > A + 20.0);
	TestTrue(FString::Printf(TEXT("the gale does not tear it (%.3f)"), Strong.Stretch()), Strong.Stretch() < 1.1);
	const FVector Was = Hem(Strong);
	double Flutter = 0.0;
	for (int32 i = 0; i < 60; ++i) { Strong.Step(1.0 / 60.0, Top, Gale, {}); Flutter = FMath::Max(Flutter, FVector::Dist(Was, Hem(Strong))); }
	TestTrue(FString::Printf(TEXT("it flutters (%.1f cm)"), Flutter), Flutter > 1.0);

	// Running through still air is the same as the wind.
	FSheet Runner;
	Runner.Cut(Top, 80.0, 14, 1.3);
	TArray<FVector> Moving = Top;
	for (int32 i = 0; i < 180; ++i)
	{
		for (FVector& P : Moving) P.Y += 650.0 / 60.0;
		Runner.Step(1.0 / 60.0, Moving, FAir(), {});
	}
	TestTrue(FString::Printf(TEXT("a run streams it back (%.1f cm)"), Moving[4].Y - Hem(Runner).Y), Moving[4].Y - Hem(Runner).Y > 30.0);

	// Blown against the body, it wraps it.
	const FCapsule Trunk[] = { { Far + FVector(0, 0, 60), Far + FVector(0, 0, 140), 13.0 } };
	FAir Behind;
	Behind.Flow = FVector(0.0, 700.0, 0.0);
	FSheet Wrapped;
	Wrapped.Cut(Top, 80.0, 14, 1.3);
	Run(Wrapped, Behind, Trunk, 3.0);
	double Deepest = 0.0;
	for (const FVector& P : Wrapped.Points) Deepest = FMath::Max(Deepest, 13.0 - FMath::PointDistToSegment(P, Trunk[0].A, Trunk[0].B));
	TestTrue(FString::Printf(TEXT("no point inside the body (%.2f cm)"), Deepest), Deepest < 0.5);

	// A jump of 100 m keeps its shape; the next frame does not whip.
	const FVector Shape = Hem(Calm) - Middle;
	TArray<FVector> Away = Top;
	for (FVector& P : Away) P += FVector(10000.0, 0.0, 300.0);
	Calm.Step(1.0 / 60.0, Away, FAir(), {});
	TestTrue(TEXT("a jump carries it along"), FVector::Dist(Hem(Calm) - Away[4], Shape) < 5.0);

	FSheet Slow;
	Slow.Cut(Top, 80.0, 14, 1.3);
	Run(Slow, Gale, {}, 4.0, 0.12);
	TestTrue(FString::Printf(TEXT("8 images/s do not break it (%.3f)"), Slow.Stretch()), Slow.Stretch() < 1.15);

	FAir Space;
	Space.Gravity = FVector::ZeroVector;
	Space.Density = 0.0;
	Space.Flow = FVector(0.0, 5000.0, 0.0);
	FSheet Adrift;
	Adrift.Cut(Top, 80.0, 14, 1.3);
	const FVector Start = Hem(Adrift);
	Run(Adrift, Space, {}, 2.0);
	TestTrue(TEXT("no wind in space"), FVector::Dist(Start, Hem(Adrift)) < 3.0);
	return true;
}

// Several outfits to choose from, each with its own look, and accessories that sit where they belong.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetOutfitTest, "UnrealMCPTest.Outfit.Wardrobe", PlanetOutfitTests::Flags)
bool FPlanetOutfitTest::RunTest(const FString&)
{
	using namespace PlanetOutfit;
	TestTrue(FString::Printf(TEXT("%d outfits"), All().Num()), All().Num() >= 4);
	TSet<FString> Names, Looks;
	TSet<uint8> Worn;
	for (const FOutfit& O : All())
	{
		Names.Add(O.Name);
		FString Look = O.bDyed ? O.Vest.ToString() + O.Trousers.ToString() : FString(TEXT("plain"));
		for (const EAccessory Kind : O.Wears) { Worn.Add(uint8(Kind)); Look += FString::FromInt(int32(Kind)); }
		Looks.Add(Look);
		TestFalse(TEXT("no pack under a cape"), O.Wears.Contains(EAccessory::Pack) && O.Wears.Contains(EAccessory::Cape));
		TestFalse(TEXT("one thing on the head"), O.Wears.Contains(EAccessory::Hat) && O.Wears.Contains(EAccessory::Beanie));
	}
	TestEqual(TEXT("each has its name"), Names.Num(), All().Num());
	TestEqual(TEXT("each has its look"), Looks.Num(), All().Num());
	TestEqual(TEXT("every accessory is worn by one of them"), Worn.Num(), int32(EAccessory::Count));

	for (int32 k = 0; k < int32(EAccessory::Count); ++k)
	{
		const EAccessory Kind = EAccessory(k);
		FPlanetSection M;
		Build(Kind, FLinearColor::Red, FLinearColor::Blue, M);
		const FString What = FString::Printf(TEXT("accessory %d: "), k);
		if (!TestTrue(What + TEXT("has a shape"), M.Triangles.Num() >= 300)) continue;
		TestTrue(What + TEXT("has a bone"), !Bone(Kind).IsNone());
		TestTrue(What + TEXT("complete vertices"), M.Normals.Num() == M.Vertices.Num() && M.Colors.Num() == M.Vertices.Num() && M.TintRG.Num() == M.Vertices.Num());
		const FBox Box(M.Vertices);
		if (Kind == EAccessory::Hat || Kind == EAccessory::Beanie) TestTrue(What + TEXT("on the head, over the eyes"), Box.Min.Z > 163.0 && Box.Max.Z > 178.0 && Box.Max.Z < 200.0);
		if (Kind == EAccessory::Helmet) TestTrue(What + TEXT("holds the whole head"), Box.Min.Z < 153.0 && Box.Max.Z > 185.0 && Box.GetSize().X > 34.0);
		if (Kind == EAccessory::Visor) TestTrue(What + TEXT("in front of the face"), Box.Min.Y > 4.0 && Box.Max.Y > 21.0);
		if (Kind == EAccessory::Pack) TestTrue(What + TEXT("reaches behind the back"), Box.Min.Y < -25.0);
		if (Kind == EAccessory::Scarf) TestTrue(What + TEXT("around the neck"), Box.Min.Z > 138.0 && Box.Max.Z < 162.0);
		// Solid: wound so that the sheet encloses a volume seen from outside (Unreal: clockwise).
		double Volume = 0.0;
		int32 Inward = 0;
		for (int32 t = 0; t + 2 < M.Triangles.Num(); t += 3)
		{
			const FVector A = M.Vertices[M.Triangles[t]], B = M.Vertices[M.Triangles[t + 1]], C = M.Vertices[M.Triangles[t + 2]];
			const FVector Face = FVector::CrossProduct(C - A, B - A);
			Volume += FVector::DotProduct(A - Box.GetCenter(), Face) / 6.0;
			Inward += FVector::DotProduct(Face, M.Normals[M.Triangles[t]] + M.Normals[M.Triangles[t + 1]] + M.Normals[M.Triangles[t + 2]]) < -1.e-6;
		}
		TestTrue(FString::Printf(TEXT("%sencloses %.0f cm3"), *What, Volume), Volume > 100.0);
		TestTrue(FString::Printf(TEXT("%s%d of %d faces against their normals"), *What, Inward, M.Triangles.Num() / 3), Inward * 50 <= M.Triangles.Num() / 3);

		const FHanging Cloth = Hanging(Kind);
		const bool bHangs = Kind == EAccessory::Scarf || Kind == EAccessory::Cape;
		TestEqual(What + TEXT("hangs"), Cloth.Top.Num() > 1, bHangs);
		// The cape hangs down the back, the loose end of the scarf down the chest.
		for (const FVector& P : Cloth.Top) TestTrue(What + FString::Printf(TEXT("sewn at the shoulders (%s)"), *P.ToCompactString()), (Kind == EAccessory::Cape ? P.Y < 8.0 : P.Y > 8.0) && P.Z > 130.0 && P.Z < 160.0);
	}
	return true;
}

#endif
