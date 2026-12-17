#include "Misc/AutomationTest.h"
#include "PlanetAir.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetAirTest, "CodexMCPTest.Air.GroundUnderTheSeaBed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FPlanetAirTest::RunTest(const FString&)
{
	const PlanetAir::FAir Map{ 2.99, 0.8, 1.1, 0.12, 0.06, 0.06 };
	const PlanetAir::FAir Deep = PlanetAir::Sunk(Map, 2.93);
	TestTrue(TEXT("the ground goes under the sea bed"), FMath::IsNearlyEqual(Deep.BottomKm, 2.93, 1.e-9));
	TestTrue(TEXT("the top of the sky stays"),
		FMath::IsNearlyEqual(Deep.BottomKm + Deep.HeightKm, Map.BottomKm + Map.HeightKm, 1.e-9));
	const auto At = [](double Scale, double ScaleKm, double Bottom, double R) { return Scale * FMath::Exp(-(R - Bottom) / ScaleKm); };
	for (const double R : { 3.0, 3.2 })
	{
		TestTrue(TEXT("same blue above the sea"), FMath::IsNearlyEqual(At(Deep.Rayleigh, Deep.RayleighScaleKm, Deep.BottomKm, R),
			At(Map.Rayleigh, Map.RayleighScaleKm, Map.BottomKm, R), 1.e-9));
		TestTrue(TEXT("same haze above the sea"), FMath::IsNearlyEqual(At(Deep.Mie, Deep.MieScaleKm, Deep.BottomKm, R),
			At(Map.Mie, Map.MieScaleKm, Map.BottomKm, R), 1.e-9));
	}
	TestTrue(TEXT("a ground already deep enough is left alone"),
		PlanetAir::Sunk(Deep, 2.95).BottomKm == Deep.BottomKm && PlanetAir::Sunk(Deep, 2.95).Rayleigh == Deep.Rayleigh);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetAirFitTest, "CodexMCPTest.Air.FollowsTheRadius",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FPlanetAirFitTest::RunTest(const FString&)
{
	const PlanetAir::FAir Map{ 2.99, 0.8, 1.1, 0.12, 0.06, 0.06 };
	const PlanetAir::FAir Same = PlanetAir::Fitted(Map, 3.0, 0.79);
	TestTrue(TEXT("at the map's radius, the map's air"),
		FMath::IsNearlyEqual(Same.BottomKm, Map.BottomKm, 1.e-9) && FMath::IsNearlyEqual(Same.HeightKm, Map.HeightKm, 1.e-9));
	const PlanetAir::FAir Big = PlanetAir::Fitted(Map, 100.0, 0.79);
	TestTrue(TEXT("the ground follows the sea"), FMath::IsNearlyEqual(Big.BottomKm, 99.99, 1.e-9));
	TestTrue(TEXT("the sky ends 790 m above the sea"), FMath::IsNearlyEqual(Big.BottomKm + Big.HeightKm, 100.79, 1.e-9));
	TestTrue(TEXT("the same air over the ground"), Big.Rayleigh == Map.Rayleigh && Big.Mie == Map.Mie && Big.RayleighScaleKm == Map.RayleighScaleKm);
	// Then lowered under the deepest bed, as on the small planet: the top stays.
	const PlanetAir::FAir Deep = PlanetAir::Sunk(Big, 100.0 - 0.3 - 0.01);
	TestTrue(TEXT("under a 300 m trench"), Deep.BottomKm < Big.BottomKm && FMath::IsNearlyEqual(Deep.BottomKm + Deep.HeightKm, 100.79, 1.e-9));
	return true;
}

#endif
