#include "../PlanetWaterCamera.h"
#include "Misc/AutomationTest.h"
#include "ProceduralPlanet.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSeaSkirtTest, "CodexMCPTest.Sea.SkirtsHideFromBelow",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetSeaSkirtTest::RunTest(const FString&)
{
	// One square: its grid of four corners, then one skirt edge hanging from the first two.
	FPlanetSection Sea;
	for (int32 i = 0; i < 6; ++i)
	{
		Sea.Vertices.Add(FVector(i, 0.0, 0.0));
		Sea.Normals.Add(FVector::UpVector);
		Sea.Colors.Add(FLinearColor(float(i), 0.f, 0.f));
	}
	Sea.Triangles = { 0, 1, 2, 1, 3, 2, 0, 1, 4, 1, 5, 4 };

	const FPlanetSection Skirt = PlanetSea::TakeSkirt(Sea, 1);

	TestEqual(TEXT("the sea keeps its grid only"), Sea.Triangles.Num(), 6);
	TestEqual(TEXT("and its four corners"), Sea.Vertices.Num(), 4);
	TestEqual(TEXT("normals follow"), Sea.Normals.Num(), 4);
	TestEqual(TEXT("colours follow"), Sea.Colors.Num(), 4);
	TestEqual(TEXT("the skirt takes the rest"), Skirt.Triangles.Num(), 6);
	TestEqual(TEXT("with the vertices it uses, once"), Skirt.Vertices.Num(), 4);
	for (const int32 Index : Skirt.Triangles) TestTrue(TEXT("skirt indices are its own"), Skirt.Vertices.IsValidIndex(Index));
	if (Skirt.Triangles.Num() == 6 && Skirt.Vertices.Num() == 4)
	{
		TestEqual(TEXT("first corner"), Skirt.Vertices[Skirt.Triangles[0]].X, 0.0);
		TestEqual(TEXT("first hanging point"), Skirt.Vertices[Skirt.Triangles[2]].X, 4.0);
		TestEqual(TEXT("its colour came along"), Skirt.Colors[Skirt.Triangles[2]].R, 4.f);
	}

	TestTrue(TEXT("an eye under a wave is under the sea"), PlanetSea::IsEyeUnder(20.0, 60.0, -2000.0));
	TestFalse(TEXT("above the trough it is not"), PlanetSea::IsEyeUnder(20.0, -40.0, -2000.0));
	TestFalse(TEXT("low ground inland holds no sea"), PlanetSea::IsEyeUnder(-20.0, 0.0, 50.0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSeagrassTest, "CodexMCPTest.Sea.Seagrass",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetSeagrassTest::RunTest(const FString&)
{
	// Sea grass needs light and warmth: shallow, temperate or warm water.
	TestEqual(TEXT("shallow and mild"), PlanetSea::SeagrassShare(500.0, 18.0), 1.0);
	TestEqual(TEXT("too deep for light"), PlanetSea::SeagrassShare(3000.0, 18.0), 0.0);
	TestTrue(TEXT("thinner as it deepens"), PlanetSea::SeagrassShare(1800.0, 18.0) > 0.0 && PlanetSea::SeagrassShare(1800.0, 18.0) < 1.0);
	TestEqual(TEXT("frozen sea"), PlanetSea::SeagrassShare(500.0, 0.0), 0.0);
	TestTrue(TEXT("cold sea is sparse"), PlanetSea::SeagrassShare(500.0, 5.0) < 1.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetWaterCameraTest, "CodexMCPTest.Sea.Camera",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetWaterCameraTest::RunTest(const FString&)
{
	bool bUnder = false;
	TestEqual(TEXT("well above, nothing moves"), PlanetWaterCamera::Hold(200.0, bUnder), 200.0);
	TestEqual(TEXT("a wave that comes up lifts the eye"), PlanetWaterCamera::Hold(5.0, bUnder), PlanetWaterCamera::Clear);
	TestEqual(TEXT("even a little under"), PlanetWaterCamera::Hold(-30.0, bUnder), PlanetWaterCamera::Clear);
	TestEqual(TEXT("further down it dives"), PlanetWaterCamera::Hold(-80.0, bUnder), -80.0);
	TestEqual(TEXT("and stays under near the surface"), PlanetWaterCamera::Hold(20.0, bUnder), -PlanetWaterCamera::Clear);
	TestEqual(TEXT("until it comes out"), PlanetWaterCamera::Hold(60.0, bUnder), 60.0);
	return true;
}
#endif
