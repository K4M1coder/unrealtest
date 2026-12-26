#include "../PlanetActions.h"
#include "../PlanetKeys.h"
#include "../PlanetQuality.h"
#include "HAL/IConsoleManager.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetActionsTest, "UnrealMCPTest.Keys.Help",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetActionsTest::RunTest(const FString&)
{
	using namespace PlanetActions;
	const FString Before = PlanetKeys::SaveBindings();
	PlanetKeys::ClearBindings();
	PlanetKeys::Force(1);

	UsePad(false);
	for (const EPlace Place : { EPlace::Foot, EPlace::Water, EPlace::Road, EPlace::Air, EPlace::Space, EPlace::Vtol, EPlace::Ship, EPlace::Boat, EPlace::Plane })
	{
		PlanetKeys::Force(2);
		TestTrue(TEXT("QWERTY movement"), HelpText(Place).StartsWith(TEXT("W A S D")));
		PlanetKeys::Force(0);
#if PLATFORM_WINDOWS
		const uint16 Layout = uint16(PlanetKeys::LayoutId());
		if (Layout == 0x040c || Layout == 0x0409)
		{
			const FString Auto = HelpText(Place).Left(7);
			AddInfo(FString::Printf(TEXT("Windows %04x place %d: %s"), Layout, int32(Place), *Auto));
			TestEqual(TEXT("automatic Windows movement"), Auto, FString(Layout == 0x040c ? TEXT("Z Q S D") : TEXT("W A S D")));
		}
#endif
		PlanetKeys::Force(1);
		TestTrue(TEXT("AZERTY movement"), HelpText(Place).StartsWith(TEXT("Z Q S D")));
	}
	TestEqual(TEXT("the prompt names the key"), Prompt(EAct::Use, TEXT("monter")), FString(TEXT("E  monter")));
	TestTrue(TEXT("the letters of an AZERTY board"), HelpText(EPlace::Foot).StartsWith(TEXT("Z Q S D")));
	PlanetKeys::Rebind(EKeys::E, EKeys::J);
	TestTrue(TEXT("a key the player moved shows at its new place"), HelpText(EPlace::Foot).Contains(TEXT("J  monter")));

	TestTrue(TEXT("the ship's help says how to roll"), HelpText(EPlace::Ship).Contains(Label(EAct::RollLeft) + TEXT("  roulis à gauche")) && !HelpText(EPlace::Vtol).Contains(TEXT("roulis")));
	UsePad(true);
	TestEqual(TEXT("with the pad in hand, its button"), Label(EAct::Use), FString(TEXT("Y")));
	TestNotEqual(TEXT("moving the stick and pressing it are told apart"), Label(EAct::Run), FString(TEXT("Stick gauche")));
	TestFalse(TEXT("nothing is said of what the pad cannot do"), HelpText(EPlace::Foot).Contains(TEXT("nouvelle planète")));
	PlanetKeys::Rebind(EKeys::Gamepad_FaceButton_Top, EKeys::Gamepad_FaceButton_Left);   // the mode button's, on purpose
	TestEqual(TEXT("pad buttons move too"), Label(EAct::Use), FString(TEXT("X")));
	TestTrue(TEXT("and are kept"), PlanetKeys::SaveBindings().Contains(TEXT("Gamepad_FaceButton_Top=Gamepad_FaceButton_Left")));

	PlanetKeys::ClearBindings();
	TestTrue(TEXT("a car: the triggers"), HelpText(EPlace::Road).Contains(TEXT("RT / LT  accélérer")));
	TestTrue(TEXT("a plane: the stick and full power under the index"), HelpText(EPlace::Plane).Contains(TEXT("cabrer")) && HelpText(EPlace::Plane).Contains(TEXT("RB  pleine puissance")));
	TestTrue(TEXT("in the ship that button rolls"), HelpText(EPlace::Ship).Contains(TEXT("RB  roulis à droite")) && !HelpText(EPlace::Ship).Contains(TEXT("RB  postcombustion")));
	TestTrue(TEXT("the cockpit's buttons are told"), HelpText(EPlace::Ship).Contains(TEXT("Croix bas  phares")));
	Use(EHand::Stick);
	TestEqual(TEXT("joystick in hand, its button"), Label(EAct::Use), FString(TEXT("Bouton 7")));
	TestEqual(TEXT("what it has no button for stays on the keyboard"), Label(EAct::Outfit), FString(TEXT("T")));
	TestTrue(TEXT("its help"), HelpText(EPlace::Plane).StartsWith(TEXT("Joystick  virer")));
	TestFalse(TEXT("on foot it does not move the player"), HelpText(EPlace::Foot).Contains(TEXT("Joystick")));

	// No two actions share a button by default, out of the ship or aboard.
	for (const EHand Hand : { EHand::Board, EHand::Pad, EHand::Stick })
	{
		for (const bool bShip : { false, true })
		{
			TSet<FKey> Seen;
			for (int32 i = 0; i < int32(EAct::Count); ++i)
			{
				const EAct Act = EAct(i);
				if (Hand == EHand::Pad && !Applies(Act, bShip)) continue;
				const FKey K = Hand == EHand::Stick ? DefaultStick(Act) : Default(Act, Hand == EHand::Pad);
				if (!K.IsValid()) continue;
				TestFalse(TEXT("one button, one action: ") + K.ToString(), Seen.Contains(K));
				Seen.Add(K);
			}
		}
	}
	UsePad(false);
	PlanetKeys::Force(0);
	PlanetKeys::LoadBindings(Before);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetQualityTest, "UnrealMCPTest.Detail.Quality",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetQualityTest::RunTest(const FString&)
{
	for (const PlanetQuality::FSetting& Setting : PlanetQuality::Settings())
	{
		TestNotNull(*(FString(TEXT("the engine knows ")) + Setting.Name), IConsoleManager::Get().FindConsoleVariable(Setting.Name));
	}
	TestTrue(TEXT("a bad number is brought back"), PlanetQuality::Clamped(7) == PlanetQuality::ELevel::Best);
	TestTrue(TEXT("so is a negative one"), PlanetQuality::Clamped(-1) == PlanetQuality::ELevel::Fluid);
	return true;
}
#endif
