#include "Misc/AutomationTest.h"
#include "PlanetAir.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetAirTest, "UnrealMCPTest.Air.GroundUnderTheSeaBed",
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetAirFitTest, "UnrealMCPTest.Air.FollowsTheRadius",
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetAirThickTest, "UnrealMCPTest.Air.ThickenedKeepsItsAir",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FPlanetAirThickTest::RunTest(const FString&)
{
	const PlanetAir::FAir Map{ 99.99, 0.8, 1.1, 0.12, 0.06, 0.06 };
	const PlanetAir::FAir Thick = PlanetAir::Thickened(Map, 0.6);
	TestTrue(TEXT("the air fades over the new height"), FMath::IsNearlyEqual(Thick.RayleighScaleKm, 0.6, 1.e-9));
	TestTrue(TEXT("as much air overall (Rayleigh)"), FMath::IsNearlyEqual(Thick.Rayleigh * Thick.RayleighScaleKm, Map.Rayleigh * Map.RayleighScaleKm, 1.e-9));
	TestTrue(TEXT("as much haze overall (Mie)"), FMath::IsNearlyEqual(Thick.Mie * Thick.MieScaleKm, Map.Mie * Map.MieScaleKm, 1.e-9));
	TestTrue(TEXT("the haze stretches as much"), FMath::IsNearlyEqual(Thick.MieScaleKm, 0.06 * 5.0, 1.e-9));
	TestTrue(TEXT("the sky goes high enough not to cut the air off"), Thick.HeightKm >= 8.0 * 0.6 - 1.e-9);
	TestTrue(TEXT("same ground"), FMath::IsNearlyEqual(Thick.BottomKm, Map.BottomKm, 1.e-12));
	const PlanetAir::FAir Full = PlanetAir::Earthly(Thick, 1.0);
	TestTrue(TEXT("as deep a blue as the Earth's"), FMath::IsNearlyEqual(Full.Rayleigh * Full.RayleighScaleKm, PlanetAir::EarthBlueDepth, 1.e-9));
	TestTrue(TEXT("spread over the same height, with the same haze"), Full.RayleighScaleKm == Thick.RayleighScaleKm && Full.Mie == Thick.Mie);
	const PlanetAir::FAir Same = PlanetAir::Thickened(Map, 0.05);
	TestTrue(TEXT("never thinner than the map's"), FMath::IsNearlyEqual(Same.RayleighScaleKm, 0.12, 1.e-9));
	return true;
}

#endif
