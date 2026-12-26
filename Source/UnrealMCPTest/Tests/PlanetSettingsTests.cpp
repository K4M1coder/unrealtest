#include "Misc/AutomationTest.h"
#include "PlanetBoot.h"
#include "PlanetQuality.h"
#include "PlanetSettings.h"

#if WITH_DEV_AUTOMATION_TESTS

// R164: what the menu shows is this list; a setting without a name, a word of help or a choice in force would be a hole in it.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSettingsTest, "UnrealMCPTest.Menu.EverySettingIsWhole",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetSettingsTest::RunTest(const FString&)
{
	using namespace PlanetSettings;
	TSet<FString> Keys, Labels;
	int32 In[int32(ETab::Count)] = {};
	for (const FSetting& One : All())
	{
		const FString Key = One.Key;
		TestFalse(Key + TEXT(" is there once"), Keys.Contains(Key) || Labels.Contains(One.Label));
		Keys.Add(Key);
		Labels.Add(One.Label);
		++In[int32(One.Tab)];
		TestTrue(Key + TEXT(" says what it does"), FCString::Strlen(One.Help) > 20);
		const TArray<FChoice> Choices = One.Choices();
		// A run without a screen has none to choose from.
		if (Key != TEXT("Screen")) TestTrue(Key + TEXT(" starts on one of its choices"), IndexOf(Choices, One.Default) != INDEX_NONE);
		TSet<FString> Values;
		for (const FChoice& Choice : Choices) Values.Add(Choice.Value);
		TestEqual(Key + TEXT(" has no choice twice"), Values.Num(), Choices.Num());
	}
	for (int32 i = 0; i < int32(ETab::Count); ++i) TestTrue(FString::Printf(TEXT("tab %d is not empty"), i), In[i] > 0);
	TestTrue(TEXT("the graphics card asks for a new start"), Find(TEXT("Adapter")) && Find(TEXT("Adapter"))->bRestart);

	TestEqual(TEXT("a number is told by its size"), IndexOf({ { TEXT("a"), TEXT("0.5") }, { TEXT("b"), TEXT("1") } }, TEXT("1.000000")), 1);
	TestEqual(TEXT("an unplugged screen is none"), IndexOf({ { TEXT("a"), TEXT("x") } }, TEXT("y")), int32(INDEX_NONE));
	TestEqual(TEXT("the arrows stop at the end"), Step(2, 1, 3, false), 2);
	TestEqual(TEXT("Enter comes round"), Step(2, 1, 3, true), 0);
	TestEqual(TEXT("an unknown value goes to the first"), Step(INDEX_NONE, 1, 3, false), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetMixedQualityTest, "UnrealMCPTest.Menu.QualityMayBeMixed",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetMixedQualityTest::RunTest(const FString&)
{
	using namespace PlanetSettings;
	const PlanetQuality::ELevel Before = PlanetQuality::Current();
	const FSetting& Quality = *Find(TEXT("Quality"));
	const FSetting& Shadows = *Find(TEXT("Shadows"));
	Quality.Set(TEXT("1"));
	TestEqual(TEXT("a level is a level"), Quality.Get(), FString(TEXT("1")));
	TestEqual(TEXT("and brings its lines"), Shadows.Get(), FString(TEXT("1")));
	Shadows.Set(TEXT("2"));
	TestEqual(TEXT("one line apart makes it mixed"), Quality.Get(), FString(TEXT("mixed")));
	TestTrue(TEXT("and the mix can be read"), IndexOf(Quality.Choices(), Quality.Get()) != INDEX_NONE);
	Shadows.Set(TEXT("1"));
	TestFalse(TEXT("put back, it is the level again"), PlanetQuality::IsMixed());
	Find(TEXT("Resolution"))->Set(TEXT("85"));
	PlanetQuality::ScaleResolution(0.5);
	TestEqual(TEXT("the governor does not change what was chosen"), Find(TEXT("Resolution"))->Get(), FString(TEXT("85")));
	PlanetQuality::ScaleResolution(1.0);
	PlanetQuality::Apply(Before);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetBootTest, "UnrealMCPTest.Menu.StartsAgainOnTheSameWorld",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetBootTest::RunTest(const FString&)
{
	const TArray<PlanetBoot::FAdapter> Cards = { { TEXT("Big"), 0, 24000 }, { TEXT("Big (2)"), 1, 24000 }, { TEXT("Small"), 3, 2000 } };
	TestEqual(TEXT("a card is found by its name"), PlanetBoot::Find(Cards, TEXT("Small")), 3);
	TestEqual(TEXT("one taken out leaves the choice to the engine"), PlanetBoot::Find(Cards, TEXT("Gone")), int32(INDEX_NONE));
	TestEqual(TEXT("so does none"), PlanetBoot::Find(Cards, FString()), int32(INDEX_NONE));
	TestEqual(TEXT("old switches go, the rest stays"),
		PlanetBoot::NextCommand(TEXT("\"C:/My games/P.uproject\" /Game/Map -game -PlanetSeed=3 -PlanetMenu -PlanetAfter=9 -ExecCmds=\"py a.py, quit\" -Log=\"a b\""), 42, 300, 77),
		FString(TEXT("\"C:/My games/P.uproject\" /Game/Map -game -Log=\"a b\" -PlanetSeed=42 -PlanetRadius=300 -PlanetAfter=77")));
	return true;
}

#endif
