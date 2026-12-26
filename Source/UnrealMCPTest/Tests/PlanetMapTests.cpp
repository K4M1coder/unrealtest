#include "PlanetMap.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
using namespace PlanetMap;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetMapViewTest, "UnrealMCPTest.Map.View",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetMapViewTest::RunTest(const FString&)
{
	FRandomStream Rng(5);
	for (int32 i = 0; i < 60; ++i)
	{
		FView View;
		View.Centre = FVector(Rng.GetUnitVector());
		View.Width = FMath::Pow(10.0, Rng.FRandRange(4.4, 7.4));
		const FVector2D At(Rng.FRandRange(-0.5, 0.5), Rng.FRandRange(-0.5, 0.5));
		FVector Dir;
		TestTrue(TEXT("on the planet"), View.Place(At, Dir));
		TestTrue(TEXT("found again where it was drawn"), FVector2D::Distance(View.Find(Dir), At) < 1.0e-5);
		TestTrue(TEXT("distances from the middle are true"), FMath::Abs(FMath::Acos(FMath::Clamp(FVector::DotProduct(Dir, View.Centre), -1.0, 1.0)) * View.Radius - At.Size() * View.Width) < View.Width * 1.0e-3 + 20.0);
		FView Near = View;
		Near.Zoom(0.5, At);
		TestTrue(TEXT("what is under the pointer stays there"), FVector2D::Distance(Near.Find(Dir), At) < 0.02);
	}
	FView View;
	FVector North, East;
	View.Place(FVector2D(0.0, -0.3), North);
	View.Place(FVector2D(0.3, 0.0), East);
	TestTrue(TEXT("north is up"), North.Z > View.Centre.Z);
	// A walker's right hand, facing north, is on the right of the map.
	const FVector Right = FVector::CrossProduct(View.Centre, FVector::UpVector);
	TestTrue(TEXT("not a mirror image"), FVector::DotProduct(East - View.Centre, Right) > 0.0);
	TestTrue(TEXT("heading"), FMath::Abs(Heading(View.Centre, East - View.Centre) - 90.0) < 1.0);
	View.Zoom(1.0e9, FVector2D::ZeroVector);
	TestTrue(TEXT("no further than the whole planet"), View.Width <= View.Most());
	TestFalse(TEXT("nothing beyond it"), View.Place(FVector2D(0.5, 0.5), North));
	TestEqual(TEXT("round scale"), Bar(400000.0), 1000.0);
	TestTrue(TEXT("the start shows from anywhere, a camp only from near"), Shows(EPoint::Start, 5.0e7) && !Shows(EPoint::Camp, 5.0e7) && Shows(EPoint::Camp, 5.0e5));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetMapPaintTest, "UnrealMCPTest.Map.Paint",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetMapPaintTest::RunTest(const FString&)
{
	FPlanetShape Shape;
	Shape.Init(1, 1.0e7, 20000.0, 6000.0);
	FView View;
	View.Centre = Shape.FindWaterDirection(TEXT("shore")).GetSafeNormal();
	if (View.Centre.IsNearlyZero()) View.Centre = FVector::ForwardVector;
	View.Width = 1.0e6;
	constexpr int32 Side = 64;
	const TArray<FColor> Picture = Paint(Shape, View, Side, []() { return false; });
	int32 Wrong = 0, Sea = 0;
	for (int32 J = 0; J < Side; ++J)
	{
		for (int32 I = 0; I < Side; ++I)
		{
			FVector Dir;
			View.Place(FVector2D((I + 0.5) / Side - 0.5, (J + 0.5) / Side - 0.5), Dir);
			const FColor& C = Picture[J * Side + I];
			const bool bWater = Shape.Height(Dir) < Shape.WaterLevel(Dir);
			Sea += bWater;
			Wrong += bWater != (C.B > C.R + 20) && !(C.R > 150);
		}
	}
	TestTrue(FString::Printf(TEXT("blue where there is water: %d wrong of %d, %d of water"), Wrong, Side * Side, Sea), Wrong < Side * Side / 50);
	TestTrue(TEXT("the same again"), Picture == Paint(Shape, View, Side, []() { return false; }));
	return true;
}
#endif
