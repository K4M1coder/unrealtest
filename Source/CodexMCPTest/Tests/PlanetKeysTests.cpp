#include "Misc/AutomationTest.h"
#include "PlanetKeys.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetKeysLayoutTest, "CodexMCPTest.Keys.Layout",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlanetKeysLayoutTest::RunTest(const FString&)
{
	// French AZERTY: the Q, W, A, Z places print A, Z, Q, W.
	auto Azerty = [](uint32 Scan) -> TCHAR
	{
		switch (Scan)
		{
		case 0x10: return 'A';
		case 0x11: return 'Z';
		case 0x1E: return 'Q';
		case 0x2C: return 'W';
		case 0x32: return 0xBC;   // the comma is where QWERTY has M
		case 0x20: return 'D';
		default: return 0;
		}
	};
	TestTrue(TEXT("forward is Z"), PlanetKeys::Localize(EKeys::W, Azerty) == EKeys::Z);
	TestTrue(TEXT("left is Q"), PlanetKeys::Localize(EKeys::A, Azerty) == EKeys::Q);
	TestTrue(TEXT("Q place is A"), PlanetKeys::Localize(EKeys::Q, Azerty) == EKeys::A);
	TestTrue(TEXT("right stays D"), PlanetKeys::Localize(EKeys::D, Azerty) == EKeys::D);
	TestTrue(TEXT("punctuation keeps the letter"), PlanetKeys::Localize(EKeys::M, Azerty) == EKeys::M);
	TestTrue(TEXT("non letters untouched"), PlanetKeys::Localize(EKeys::SpaceBar, Azerty) == EKeys::SpaceBar);
	return true;
}

#endif
