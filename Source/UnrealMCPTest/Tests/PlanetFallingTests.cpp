#include "PlanetFalling.h"
#include "PlanetCharacterComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

// T302: drops belong to the world while one passes, hours into the game too, and what is seen of one slants and grows with speed.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFallingTest, "UnrealMCPTest.Planet.RainStaysInSightOnTheMove", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlanetFallingTest::RunTest(const FString&)
{
	using namespace PlanetFalling;
	FRandomStream Rng(7);
	const FVector Eye(-812345.0, 40321.0, 9120.0);
	int32 Kept = 0, Fell = 0, Inside = 0;
	constexpr int32 Count = 2000;
	const FVector Hours(3.1e6, -1.7e6, -2.4e7);   // the way of the wind and of the fall after hours
	for (int32 i = 0; i < Count; ++i)
	{
		const FVector Start(Rng.FRand(), Rng.FRand(), Rng.FRand());
		const int32 Own = 6 + i % 5;
		auto World = [&](const FVector& E, const FVector& Way) { return E + Place(Start, Own, Fold(Way, FarBox, Eighths), Fold(E, FarBox, 1), FarBox); };
		const FVector A = World(Eye, Hours);
		Inside += FMath::Abs(A.X - Eye.X) <= FarBox.X * 0.5 + 0.1 && FMath::Abs(A.Z - Eye.Z) <= FarBox.Z * 0.5 + 0.1;
		Kept += World(Eye + FVector(60.0, -20.0, 0.0), Hours).Equals(A, 0.5);
		const FVector Later = World(Eye, Hours + FVector(0.0, 0.0, -850.0 / 60.0));
		Fell += FMath::IsNearlyEqual(A.Z - Later.Z, 850.0 / 60.0 * Own / Eighths, 0.5);
	}
	TestEqual(TEXT("all in the box around the eye"), Inside, Count);
	TestTrue(TEXT("they stay in the world as one walks"), Kept > Count * 0.95);
	TestTrue(TEXT("each falls at its own pace, folding the way moves none"), Fell > Count * 0.95);

	const FVector Rain(0.0, 0.0, -850.0);
	const FVector Still = Streak(EKind::Rain, Rain, FVector::ZeroVector), Run = Streak(EKind::Rain, Rain, FVector(700.0, 0.0, 0.0)), Drive = Streak(EKind::Rain, Rain, FVector(3000.0, 0.0, 0.0));
	TestTrue(TEXT("upright when one stands"), FMath::Abs(Still.X) < 0.01 && Still.Z < 0.0);
	TestTrue(TEXT("against one who runs"), Run.X < 0.0 && FMath::RadiansToDegrees(FMath::Atan2(-Run.X, -Run.Z)) > 30.0);
	TestTrue(FString::Printf(TEXT("longer as one goes faster: %.0f, %.0f, %.0f cm"), Still.Size(), Run.Size(), Drive.Size()), Still.Size() < Run.Size() && Run.Size() < Drive.Size());
	TestTrue(TEXT("never longer than a few metres"), Streak(EKind::Rain, Rain, FVector(90000.0, 0.0, 0.0)).Size() <= 260.01);
	TestTrue(TEXT("few leaves in still air, many in a gale"), LeavesIn(EPlanetBiome::Forest, 100.0) < 0.1f && LeavesIn(EPlanetBiome::Forest, 1200.0) > 0.9f);
	TestTrue(TEXT("no leaf in the desert"), LeavesIn(EPlanetBiome::Desert, 1200.0) == 0.f);
	return true;
}

// What the graphics card reads of the open sky: the measured columns under their slot, the others closed.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetFallingSkyTest, "UnrealMCPTest.Planet.OpenSkyForTheCard", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlanetFallingSkyTest::RunTest(const FString&)
{
	using PlanetMotes::FSkyline;
	FSkyline Sky;
	TArray<float> Tops;
	Tops.SetNum(FSkyline::Side * FSkyline::Side);
	auto High = [](const FVector& At) { return At.X * 0.5; };
	FVector Eye(-1300.0, 5000.0, 0.0);
	auto Wrong = [&]
	{
		int32 Out = 0;
		Sky.Tops(Tops);
		// The same reading as the shader: the column of a place, folded.
		for (double X = -1400.0; X <= 1400.0; X += 200.0)
		{
			const FVector At(Eye.X + X, Eye.Y, 0.0);
			const int32 A = ((FMath::FloorToInt32(At.X / FSkyline::Column) % FSkyline::Side) + FSkyline::Side) % FSkyline::Side, B = ((FMath::FloorToInt32(At.Y / FSkyline::Column) % FSkyline::Side) + FSkyline::Side) % FSkyline::Side;
			Out += FMath::Abs(Tops[A * FSkyline::Side + B] - At.X * 0.5) > FSkyline::Column * 0.5;
		}
		return Out;
	};
	Sky.Refresh(Eye, High);
	TestEqual(TEXT("right at once"), Wrong(), 0);
	// At 30 m/s and 60 pictures a second the near columns are always known.
	int32 Bad = 0;
	for (int32 Frame = 0; Frame < 240; ++Frame) { Eye.X += 50.0; Sky.Refresh(Eye, High); Bad += Wrong(); }
	TestEqual(TEXT("right on the road"), Bad, 0);
	Sky.Forget();
	Sky.Tops(Tops);
	TestTrue(TEXT("closed when nothing is known"), Tops[0] > 1.0e8f);
	return true;
}

// The camera drawn into the head hides the body: the rain, which belongs to the same actor, once went with it.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetTightRainTest, "UnrealMCPTest.Planet.RainStaysWhenTheBodyHides", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlanetTightRainTest::RunTest(const FString&)
{
	USceneComponent* Body = NewObject<USceneComponent>();
	UStaticMeshComponent* Hat = NewObject<UStaticMeshComponent>(), *Rain = NewObject<UStaticMeshComponent>(), *Away = NewObject<UStaticMeshComponent>();
	Hat->SetupAttachment(Body);
	Rain->SetupAttachment(Body);
	Rain->SetUsingAbsoluteLocation(true);
	TestTrue(TEXT("the hat goes with the body"), UPlanetCharacterComponent::IsWorn(*Hat, Body));
	TestFalse(TEXT("the rain stays"), UPlanetCharacterComponent::IsWorn(*Rain, Body));
	TestFalse(TEXT("so does what hangs elsewhere"), UPlanetCharacterComponent::IsWorn(*Away, Body));
	return true;
}

#endif
