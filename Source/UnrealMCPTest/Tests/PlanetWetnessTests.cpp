#include "Misc/AutomationTest.h"
#include "Materials/Material.h"
#include "PlanetWetness.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace PlanetWetness;

namespace
{
	FSurface Run(FSurface Surface, EMatter Matter, const FExposure& Exposure, double Seconds)
	{
		for (double Time = 0.0; Time < Seconds; Time += 1.0)
		{
			Surface = Step(Surface, Matter, Exposure, 1.0);
		}
		return Surface;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetWetnessTest, "UnrealMCPTest.Wetness.SoaksDriesAndSnows",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetWetnessTest::RunTest(const FString&)
{
	TestTrue(TEXT("parched"), Level(0.f, false) == ELevel::Parched);
	TestTrue(TEXT("dry"), Level(0.1f, false) == ELevel::Dry);
	TestTrue(TEXT("damp"), Level(0.3f, false) == ELevel::Damp);
	TestTrue(TEXT("humid"), Level(0.5f, false) == ELevel::Humid);
	TestTrue(TEXT("wet"), Level(0.7f, false) == ELevel::Wet);
	TestTrue(TEXT("soaked"), Level(0.8f, false) == ELevel::Soaked);
	TestTrue(TEXT("waterlogged"), Level(0.95f, false) == ELevel::Waterlogged);
	TestTrue(TEXT("drowned whatever it held"), Level(0.f, true) == ELevel::Drowned);

	FExposure Downpour;
	Downpour.Rain = 1.f;
	TestTrue(TEXT("three minutes of rain soak the ground"),
		Level(Run(FSurface(), EMatter::Ground, Downpour, 180.0).Water, false) >= ELevel::Soaked);
	const float Cloth = Run(FSurface(), EMatter::Cloth, Downpour, 30.0).Water;
	const float Ground = Run(FSurface(), EMatter::Ground, Downpour, 30.0).Water;
	TestTrue(TEXT("clothes soak faster than the ground"), Cloth > Ground);
	TestTrue(TEXT("paint sheds most of it"), Run(FSurface(), EMatter::Hard, Downpour, 600.0).Water < 0.75f);

	// Clothes drying in the sun go through every state, one after the other.
	FExposure Fair;
	Fair.TemperatureC = 30.0;
	Fair.Sun = 1.f;
	Fair.Baseline = 0.02f;
	FSurface Shirt{ 0.89f, 0.f };
	int32 Seen = 0;
	ELevel Last = Level(Shirt.Water, false);
	for (int32 Second = 0; Second < 900; ++Second)
	{
		Shirt = Step(Shirt, EMatter::Cloth, Fair, 1.0);
		const ELevel Now = Level(Shirt.Water, false);
		if (Now == Last) continue;
		TestEqual(TEXT("one state at a time"), int32(Now), int32(Last) - 1);
		Last = Now;
		++Seen;
	}
	TestEqual(TEXT("down to parched"), Seen, 5);
	FExposure Cold = Fair;
	Cold.TemperatureC = 0.0;
	Cold.Sun = 0.f;
	TestTrue(TEXT("cold air dries slowly"),
		Run({ 0.8f, 0.f }, EMatter::Cloth, Cold, 60.0).Water > Run({ 0.8f, 0.f }, EMatter::Cloth, Fair, 60.0).Water);

	FExposure Blizzard;
	Blizzard.Snow = 1.f;
	Blizzard.TemperatureC = -5.0;
	const FSurface White = Run(FSurface(), EMatter::Ground, Blizzard, 180.0);
	TestTrue(TEXT("snow settles in the cold"), White.Snow > 0.9f);
	FExposure Thaw;
	Thaw.TemperatureC = 8.0;
	const FSurface Melted = Run(White, EMatter::Ground, Thaw, 120.0);
	TestTrue(TEXT("and melts above freezing"), Melted.Snow < 0.05f);
	TestTrue(TEXT("leaving water behind"), Melted.Water > 0.3f);
	Blizzard.TemperatureC = 6.0;
	TestEqual(TEXT("no snow settles on warm ground"), Run(FSurface(), EMatter::Ground, Blizzard, 120.0).Snow, 0.f);

	FExposure Under;
	Under.bSubmerged = true;
	const FSurface Sunk = Step(White, EMatter::Hard, Under, 0.1);
	TestTrue(TEXT("water washes the snow off and fills everything"), Sunk.Snow == 0.f && Sunk.Water == 1.f);

	TestTrue(TEXT("desert ground is parched"),
		Level(GroundBaseline({ 30.0, 0.1 }, EPlanetBiome::Desert), false) == ELevel::Parched);
	TestTrue(TEXT("plains are dry"), Level(GroundBaseline({ 15.0, 0.5 }, EPlanetBiome::Grassland), false) == ELevel::Dry);
	TestTrue(TEXT("jungle ground is damp"),
		Level(GroundBaseline({ 27.0, 0.85 }, EPlanetBiome::TropicalForest), false) == ELevel::Damp);
	TestTrue(TEXT("a marsh is waterlogged"),
		Level(GroundBaseline({ 15.0, 0.8 }, EPlanetBiome::Marsh), false) == ELevel::Waterlogged);
	// Wading to the knees wets the legs only, and they dry afterwards.
	FExposure Mild;
	Mild.TemperatureC = 25.0;
	Mild.Sun = 1.f;
	FBody Walker = StepBody(FBody(), EMatter::Cloth, Mild, 50.f, 180.f, 0.1);
	TestTrue(TEXT("legs wet to the line"), Walker.LineCm == 50.f && Walker.Low.Water == 1.f);
	TestTrue(TEXT("the rest stays dry"), Level(Walker.Top.Water, false) == ELevel::Dry);
	Walker = StepBody(Walker, EMatter::Cloth, Mild, 20.f, 180.f, 0.1);
	TestEqual(TEXT("the line remembers the deepest"), Walker.LineCm, 50.f);
	for (int32 i = 0; i < 600; ++i) Walker = StepBody(Walker, EMatter::Cloth, Mild, 0.f, 180.f, 1.0);
	TestEqual(TEXT("dry again"), Walker.LineCm, 0.f);
	const FBody Diver = StepBody(FBody(), EMatter::Cloth, Mild, 300.f, 180.f, 0.1);
	TestTrue(TEXT("a full dive soaks the whole body"), Diver.Top.Water == 1.f && Diver.LineCm == 180.f);

	const FPlanetClimate Hot{ 30.0, 0.1 };
	TestTrue(TEXT("a desert shore is soaked at the waterline"),
		Level(ShoreBaseline(Hot, EPlanetBiome::Desert, 0.0), false) == ELevel::Soaked);
	TestEqual(TEXT("and parched a few metres up"),
		ShoreBaseline(Hot, EPlanetBiome::Desert, 500.0), GroundBaseline(Hot, EPlanetBiome::Desert));
	TestTrue(TEXT("no film over hair: it would paint the scalp white"),
		FilmOn(EMatter::Cloth, TEXT("Hair"), true, false) == EFilm::None);
	TestTrue(TEXT("rain drops and snow flakes drawn in copies take none"),
		FilmOn(EMatter::Cloth, TEXT("Motes"), false, true) == EFilm::None);
	TestTrue(TEXT("the head is skin"), FilmOn(EMatter::Cloth, TEXT("Face"), false, false) == EFilm::Skin);
	TestTrue(TEXT("clothes take everything"), FilmOn(EMatter::Cloth, TEXT("Torso"), false, false) == EFilm::Full);
	TestTrue(TEXT("a vehicle body is not skin"), FilmOn(EMatter::Hard, TEXT("Body"), false, false) == EFilm::Full);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetWetnessSupplyTest, "UnrealMCPTest.Wetness.SuppliesAndWaterline",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetWetnessSupplyTest::RunTest(const FString&)
{
	// Each supply keeps its own level: drenched ground under a drizzle dries back to it, one state at a time.
	FExposure Drizzle;
	Drizzle.Rain = 0.2f;
	Drizzle.TemperatureC = 15.0;
	FSurface Mud{ 0.97f, 0.f };
	ELevel Last = Level(Mud.Water, false);
	for (int32 Second = 0; Second < 1200; ++Second)
	{
		Mud = Step(Mud, EMatter::Ground, Drizzle, 1.0);
		const ELevel Now = Level(Mud.Water, false);
		if (Now == Last) continue;
		TestEqual(TEXT("one state at a time"), int32(Now), int32(Last) - 1);
		Last = Now;
	}
	TestTrue(TEXT("a drizzle leaves drenched ground humid"), Level(Mud.Water, false) == ELevel::Humid);
	TestTrue(TEXT("and brings dry ground to the same"),
		FMath::IsNearlyEqual(Run(FSurface(), EMatter::Ground, Drizzle, 1200.0).Water, Mud.Water, 0.01f));
	FExposure Downpour;
	Downpour.Rain = 1.f;
	TestTrue(TEXT("a downpour keeps it waterlogged"),
		Level(Run({ 0.97f, 0.f }, EMatter::Ground, Downpour, 600.0).Water, false) == ELevel::Waterlogged);

	// Whatever the matter, what stays out in the snow ends up covered.
	FExposure Blizzard;
	Blizzard.Snow = 1.f;
	Blizzard.TemperatureC = -5.0;
	for (const EMatter Matter : { EMatter::Ground, EMatter::Foliage, EMatter::Cloth, EMatter::Hard })
	{
		TestTrue(TEXT("covered"), Run(FSurface(), Matter, Blizzard, 180.0).Snow > 0.9f);
	}

	// A snowed body wading to the waist: no snow below the line, and none comes back until it snows again.
	FBody Body;
	for (int32 i = 0; i < 180; ++i) Body = StepBody(Body, EMatter::Cloth, Blizzard, 0.f, 180.f, 1.0);
	FExposure Frost;
	Frost.TemperatureC = -5.0;
	Body = StepBody(Body, EMatter::Cloth, Frost, 90.f, 180.f, 0.1);
	TestTrue(TEXT("the water takes the snow off the legs"), Body.Low.Snow == 0.f && Body.Low.Water == 1.f);
	TestTrue(TEXT("not off the shoulders"), Body.Top.Snow > 0.9f);
	for (int32 i = 0; i < 600; ++i) Body = StepBody(Body, EMatter::Cloth, Frost, 0.f, 180.f, 1.0);
	TestTrue(TEXT("out of the water they stay bare of snow"), Body.LineCm == 90.f && Body.Low.Snow == 0.f);
	for (int32 i = 0; i < 300; ++i) Body = StepBody(Body, EMatter::Cloth, Blizzard, 0.f, 180.f, 1.0);
	TestTrue(TEXT("fresh snow covers them again"), Body.Low.Snow > 0.9f);
	return true;
}

// A tyre half white went round and round (D207): what spins throws its snow, and takes some again only at rest under new snow.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetWetnessWheelsTest, "UnrealMCPTest.Wetness.WheelsThrowTheirSnow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetWetnessWheelsTest::RunTest(const FString&)
{
	float Bare = 0.f;
	for (int32 i = 0; i < 600; ++i) Bare = Thrown(Bare, 0.001, 0.f, 0.1);
	TestTrue(TEXT("parked, a wheel keeps its snow"), Bare == 0.f);
	for (int32 i = 0; i < 10; ++i) Bare = Thrown(Bare, 0.7, 1.f, 0.1);
	TestTrue(TEXT("a turn later it is bare, even under falling snow"), Bare == 1.f);
	for (int32 i = 0; i < 600; ++i) Bare = Thrown(Bare, 0.0, 0.f, 0.1);
	TestTrue(TEXT("it stays bare under a clear sky"), Bare == 1.f);
	for (int32 i = 0; i < 1300; ++i) Bare = Thrown(Bare, 0.0, 1.f, 0.1);
	TestTrue(TEXT("two minutes of snow cover it again"), Bare == 0.f);
	return true;
}

// Hair is composed before whatever is drawn after the depth of field: a film left there covers it with the head beneath (T259).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetWetnessFilmUnderHairTest, "UnrealMCPTest.Wetness.FilmStaysUnderHair",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPlanetWetnessFilmUnderHairTest::RunTest(const FString&)
{
	const UMaterial* Film = LoadObject<UMaterial>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_PlanetWet.M_PlanetWet"));
	if (!TestNotNull(TEXT("the film material"), Film)) return false;
	TestEqual(TEXT("the film is drawn before the hair is composed"), int32(Film->TranslucencyPass), int32(MTP_BeforeDOF));
	// Any other see-through surface behind the head: the hair must keep its depth in the picture, and be tested against it.
	for (const TPair<const TCHAR*, int32>& Want : { TPair<const TCHAR*, int32>(TEXT("r.Water.SingleLayer.DepthPrepass"), 0),
		TPair<const TCHAR*, int32>(TEXT("r.Water.SingleLayer.VelocityOutputPass"), 2), TPair<const TCHAR*, int32>(TEXT("r.HairStrands.ComposeAfterTranslucency"), 3) })
	{
		const IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Want.Key);
		TestTrue(FString::Printf(TEXT("%s is %d"), Want.Key, Want.Value), Var && Var->GetInt() == Want.Value);
	}
	return true;
}

#endif
