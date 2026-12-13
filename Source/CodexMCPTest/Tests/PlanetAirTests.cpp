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

#endif
