#include "Misc/AutomationTest.h"
#include "PlanetKeys.h"
#include "PlanetMenu.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetMenuTest, "UnrealMCPTest.Menu.ShowsForAPlayerAndReadsTheSeed",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetMenuTest::RunTest(const FString&)
{
	TestTrue(TEXT("a plain launch shows it"), FPlanetMenu::ShouldShow(TEXT("-windowed"), nullptr, false));
	TestFalse(TEXT("an automated run does not"), FPlanetMenu::ShouldShow(TEXT(""), nullptr, true));
	TestFalse(TEXT("nor a seed on the command line"), FPlanetMenu::ShouldShow(TEXT("-PlanetSeed=4"), nullptr, false));
	TestFalse(TEXT("nor a seed on the level"), FPlanetMenu::ShouldShow(TEXT(""), TEXT("4"), false));
	TestTrue(TEXT("unless asked"), FPlanetMenu::ShouldShow(TEXT("-PlanetMenu -PlanetSeed=4"), nullptr, true));

	TestEqual(TEXT("a number is read"), FPlanetMenu::ReadSeed(TEXT(" 42 "), 7), 42);
	TestEqual(TEXT("a radius in km is read"), FPlanetMenu::ReadRadiusKm(TEXT(" 300 "), 100), 300);
	TestEqual(TEXT("a radius under 100 km is 100"), FPlanetMenu::ReadRadiusKm(TEXT("5"), 250), 100);
	TestEqual(TEXT("a radius over 10 000 km is 10 000"), FPlanetMenu::ReadRadiusKm(TEXT("123456"), 250), 10000);
	TestEqual(TEXT("not a number keeps the radius"), FPlanetMenu::ReadRadiusKm(TEXT("abc"), 250), 250);
	for (const TCHAR* Bad : { TEXT(""), TEXT("abc"), TEXT("4x"), TEXT("-3"), TEXT("0"), TEXT("9999999999") })
	{
		TestEqual(FString::Printf(TEXT("\"%s\" keeps the seed"), Bad), FPlanetMenu::ReadSeed(Bad, 7), 7);
	}
	return true;
}

// R160: going back leads where one came from, and never out of the first page.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetMenuWayTest, "UnrealMCPTest.Menu.GoesBackThroughItsPages",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetMenuWayTest::RunTest(const FString&)
{
	FPlanetMenuWay Way;
	Way.Begin(EPlanetPage::Pause);
	TestFalse(TEXT("nothing behind the pause"), Way.Back());
	Way.Go(EPlanetPage::Picture);
	Way.Go(EPlanetPage::World);
	Way.Go(EPlanetPage::World);
	TestTrue(TEXT("from any tab, out of the options"), Way.Back() && Way.Now() == EPlanetPage::Pause);
	Way.Go(EPlanetPage::Main);
	Way.Go(EPlanetPage::Sound);
	TestTrue(TEXT("to the page the options were opened from"), Way.Back() && Way.Now() == EPlanetPage::Main);
	TestTrue(TEXT("the band of tabs comes round"), FPlanetMenuWay::Beside(EPlanetPage::Keys, 1) == EPlanetPage::World && FPlanetMenuWay::Beside(EPlanetPage::World, -1) == EPlanetPage::Keys);
	TestTrue(TEXT("the pause has no tab beside"), FPlanetMenuWay::Beside(EPlanetPage::Pause, 1) == EPlanetPage::Pause);
	Way.Begin(EPlanetPage::Main);
	Way.Go(EPlanetPage::World);
	TestTrue(TEXT("a new world is left for the main menu"), Way.Back() && Way.Now() == EPlanetPage::Main && Way.Home() == EPlanetPage::Main);
	TestTrue(TEXT("a page is found by its name"), FPlanetMenu::PageNamed(TEXT("Keys")) == EPlanetPage::Keys && FPlanetMenu::PageNamed(TEXT("options")) == EPlanetPage::Picture && FPlanetMenu::PageNamed(TEXT("x")) == EPlanetPage::Count);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetForcedLayoutTest, "UnrealMCPTest.Menu.ForcesTheKeyboardLayout",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetForcedLayoutTest::RunTest(const FString&)
{
	const uint64 System = PlanetKeys::LayoutId();
	PlanetKeys::Force(1);
	TestTrue(TEXT("AZERTY forward"), PlanetKeys::Localize(EKeys::W) == EKeys::Z);
	TestTrue(TEXT("AZERTY left"), PlanetKeys::Localize(EKeys::A) == EKeys::Q);
	TestTrue(TEXT("a switch is noticed"), PlanetKeys::LayoutId() != System);
	PlanetKeys::Force(2);
	TestTrue(TEXT("QWERTY forward"), PlanetKeys::Localize(EKeys::W) == EKeys::W);
	TestTrue(TEXT("QWERTY left"), PlanetKeys::Localize(EKeys::A) == EKeys::A);
	PlanetKeys::Force(0);
	TestEqual(TEXT("back to the system"), PlanetKeys::LayoutId(), System);
	return true;
}

#endif
