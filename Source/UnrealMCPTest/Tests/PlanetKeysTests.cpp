#include "Misc/AutomationTest.h"
#include "PlanetKeys.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetKeysLayoutTest, "UnrealMCPTest.Keys.Layout",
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetKeysRebindTest, "UnrealMCPTest.Keys.Rebind",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPlanetKeysRebindTest::RunTest(const FString&)
{
	const FString Before = PlanetKeys::SaveBindings();
	PlanetKeys::ClearBindings();
	PlanetKeys::Force(2);
	const uint64 Id = PlanetKeys::LayoutId();

	// The player's choice wins over the layout, and only for the key it was made for.
	PlanetKeys::Rebind(EKeys::SpaceBar, EKeys::J);
	PlanetKeys::Rebind(EKeys::W, EKeys::I);
	TestTrue(TEXT("jump moved to J"), PlanetKeys::Localize(EKeys::SpaceBar) == EKeys::J);
	TestTrue(TEXT("forward moved to I"), PlanetKeys::Localize(EKeys::W) == EKeys::I);
	TestTrue(TEXT("others unchanged"), PlanetKeys::Localize(EKeys::C) == EKeys::C);
	TestNotEqual(TEXT("a change is seen by the input copies"), PlanetKeys::LayoutId(), Id);

	// Kept as text in the settings file and read back the same.
	const FString Saved = PlanetKeys::SaveBindings();
	PlanetKeys::ClearBindings();
	TestTrue(TEXT("cleared"), PlanetKeys::Localize(EKeys::SpaceBar) == EKeys::SpaceBar);
	PlanetKeys::LoadBindings(Saved);
	TestTrue(TEXT("read back"), PlanetKeys::Localize(EKeys::SpaceBar) == EKeys::J && PlanetKeys::Localize(EKeys::W) == EKeys::I);
	PlanetKeys::LoadBindings(TEXT("SpaceBar=NotAKey;=;garbage"));
	TestTrue(TEXT("bad text binds nothing"), PlanetKeys::Localize(EKeys::SpaceBar) == EKeys::SpaceBar);

	// Binding a key back to itself removes the choice.
	PlanetKeys::Rebind(EKeys::C, EKeys::K);
	PlanetKeys::Rebind(EKeys::C, EKeys::C);
	TestTrue(TEXT("back to default"), PlanetKeys::SaveBindings().IsEmpty());

	// Look sensitivity, mouse and pad, kept in a sane range.
	PlanetKeys::SetLookScale(false, 2.5f);
	PlanetKeys::SetLookScale(true, 99.f);
	TestEqual(TEXT("mouse"), PlanetKeys::LookScale(false), 2.5f);
	TestEqual(TEXT("pad clamped"), PlanetKeys::LookScale(true), PlanetKeys::MaxLookScale);

	PlanetKeys::SetLookScale(false, 1.f);
	PlanetKeys::SetLookScale(true, 1.f);
	PlanetKeys::Force(0);
	PlanetKeys::LoadBindings(Before);
	return true;
}

#endif
