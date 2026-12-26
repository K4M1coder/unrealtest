#include "../PlanetInput.h"
#include "../PlanetKeys.h"
#include "../PlanetSticks.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetPadPresetTest, "UnrealMCPTest.Keys.PadPresets",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetPadPresetTest::RunTest(const FString&)
{
	auto With = [](EPlanetWay Way, FVector2D Left, double Gas, double Brake)
	{
		FPlanetIntent Out;
		PlanetPiloting::AddPad(Out, FPlanetPad{ Left, FVector2D::ZeroVector, Gas, Brake }, Way);
		return Out;
	};
	TestEqual(TEXT("a car goes with the right trigger"), With(EPlanetWay::Road, FVector2D::ZeroVector, 0.8, 0.0).Move.X, 0.8);
	TestEqual(TEXT("and brakes with the left"), With(EPlanetWay::Road, FVector2D::ZeroVector, 0.0, 1.0).Move.X, -1.0);
	TestEqual(TEXT("the stick forward does not push it"), With(EPlanetWay::Road, FVector2D(0.5, 1.0), 0.0, 0.0).Move.X, 0.0);
	TestEqual(TEXT("it steers"), With(EPlanetWay::Road, FVector2D(0.5, 1.0), 0.0, 0.0).Move.Y, 0.5);
	TestTrue(TEXT("a plane climbs with the stick pulled back"), With(EPlanetWay::Plane, FVector2D(0.0, -1.0), 0.0, 0.0).Lift == 1.0);
	TestTrue(TEXT("its throttle is not its lift"), With(EPlanetWay::Plane, FVector2D::ZeroVector, 1.0, 0.0).Lift == 0.0);
	for (const EPlanetWay Way : { EPlanetWay::Foot, EPlanetWay::Hover, EPlanetWay::Vtol, EPlanetWay::Ship })
	{
		const FPlanetIntent Out = With(Way, FVector2D(0.0, 1.0), 1.0, 0.0);
		TestTrue(TEXT("elsewhere the stick goes ahead and the triggers up and down"), Out.Move.X == 1.0 && Out.Lift == 1.0);
	}
	PlanetSticks::FPadRest Lying, Held, Far;
	TestFalse(TEXT("a pad found lying on its stick asks nothing"), Lying.Lets(0.667, 0.0));
	TestFalse(TEXT("nor later"), Lying.Lets(0.667, 60.0));
	TestTrue(TEXT("picked up, it does"), Lying.Lets(0.0, 61.0) && Lying.Lets(0.5, 61.1));
	bool bHeard = Held.Lets(0.0, 0.0);
	for (int32 i = 1; i < 600; ++i) bHeard &= Held.Lets(0.5 + 0.002 * (i % 3), i * 0.05);
	TestTrue(TEXT("a thumb that holds half way is heard, for as long as it holds"), bHeard);
	TestTrue(TEXT("put down on its stick"), Held.Lets(0.6, 30.1) && !Held.Lets(0.6, 36.0));
	TestTrue(TEXT("full ahead for a minute"), Far.Lets(0.0, 0.0) && Far.Lets(1.0, 1.0) && Far.Lets(1.0, 61.0));

	FPlanetIntent Both;
	Both.Move.X = 1.0;
	PlanetPiloting::AddPad(Both, FPlanetPad{ FVector2D::ZeroVector, FVector2D::ZeroVector, 1.0, 0.0 }, EPlanetWay::Road);
	TestEqual(TEXT("two devices do not push twice"), Both.Move.X, 1.0);
	TestTrue(TEXT("the shoulder boosts all but the ship"), PlanetPiloting::ShoulderBoosts(EPlanetWay::Plane) && !PlanetPiloting::ShoulderBoosts(EPlanetWay::Ship) && !PlanetPiloting::ShoulderBoosts(EPlanetWay::Vtol));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetSticksTest, "UnrealMCPTest.Keys.Sticks",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetSticksTest::RunTest(const FString&)
{
	using namespace PlanetSticks;
	const FString Before = SaveBinds();
	ClearBinds();

	TestTrue(TEXT("the middle is nothing"), Centred(0.52, 0.05) == 0.0);
	TestTrue(TEXT("the ends are whole"), Centred(1.0, 0.05) == 1.0 && Centred(0.0, 0.05) == -1.0);
	TestTrue(TEXT("no step at the edge of the middle"), Centred(0.526, 0.05) < 0.01);
	TestTrue(TEXT("hat ahead"), HatOf(0) == FVector2D(0.0, 1.0));
	TestTrue(TEXT("hat right"), HatOf(9000) == FVector2D(1.0, 0.0));
	TestTrue(TEXT("hat let go"), HatOf(65535) == FVector2D::ZeroVector);

	TestTrue(TEXT("pedals"), KindOf(TEXT("T-Rudder"), 63) == EKind::Pedals);
	TestTrue(TEXT("a throttle"), KindOf(TEXT("TWCS Throttle"), 63) == EKind::Throttle);
	TestTrue(TEXT("a wheel"), KindOf(TEXT("Logitech G29 Driving Force Racing Wheel USB"), 63) == EKind::Wheel);
	TestTrue(TEXT("a stick with its throttle is a stick"), KindOf(TEXT("T.Flight Hotas One"), 63) == EKind::Stick);

	TArray<FDevice> Desk;
	for (const TCHAR* Name : { TEXT("T-Rudder"), TEXT("TWCS Throttle"), TEXT("T.16000M") })
	{
		FDevice& D = Desk.AddDefaulted_GetRef();
		D.Name = Name;
		D.Has = 63;
		D.Kind = KindOf(D.Name, D.Has);
	}
	Order(Desk);
	TestEqual(TEXT("the stick comes first: its buttons are the ones that act"), Desk[0].Name, FString(TEXT("T.16000M")));
	FBinds Given = Preset(Desk);
	TestTrue(TEXT("rolls with the stick"), Given[int32(EPart::Roll)] == FBind{ 0, 0, false });
	TestTrue(TEXT("the lever of the throttle, not of the stick"), Given[int32(EPart::Lever)].Slot == 1);
	TestTrue(TEXT("the feet, not the wrist"), Given[int32(EPart::Yaw)].Slot == 2);
	TestFalse(TEXT("no gas pedal here"), Given[int32(EPart::Gas)].IsSet());

	// One plugged in: X Y Z R at rest, the lever pulled back.
	const TArray<float> Rest = { 0.5f, 0.5f, 1.f, 0.5f };
	Pretend(TEXT("Essai stick"), Rest, 1u << 4, 65535);
	Pump();
	Touched();
	TestTrue(TEXT("at rest nothing is asked"), Hands().Roll == 0.0 && !Hands().Lever.IsSet());
	Pretend(TEXT("Essai stick"), { 1.f, 1.f, 1.f, 0.5f }, 1u << 4, 0);
	Pump();
	TestTrue(TEXT("right, and pulled back"), Hands().Roll == 1.0 && Hands().Pitch == 1.0 && Hands().Hat.Y == 1.0);
	TestTrue(TEXT("it is in hand"), Touched() && !Touched());
	Pretend(TEXT("Essai stick"), { 0.5f, 0.5f, 0.f, 0.5f }, 1u << 4, 65535);
	Pump();
	TestTrue(TEXT("the lever moved counts"), Hands().Lever.Get(0.0) == 1.0);
	RestLever();
	Pump();
	TestFalse(TEXT("left where it is it does not, after boarding"), Hands().Lever.IsSet());

	FPlanetIntent Plane, Ship, Bike, Walk;
	FHands H;
	H.Roll = 0.5;
	H.Pitch = 1.0;
	H.Yaw = -0.5;
	H.Lever = 0.75;
	PlanetPiloting::AddHands(Plane, H, EPlanetWay::Plane);
	TestTrue(TEXT("a plane: bank, nose up, speed held"), Plane.Move.Y == 0.5 && Plane.Lift == 1.0 && Plane.Lever.Get(0.0) == 0.75);
	PlanetPiloting::AddHands(Ship, H, EPlanetWay::Ship);
	TestTrue(TEXT("six axes: yaw, pitch, roll and thrust"), Ship.Turn == FVector(-0.5, 1.0, 0.5) && Ship.Move.X == 0.75);
	PlanetPiloting::AddHands(Walk, H, EPlanetWay::Foot);
	TestTrue(TEXT("on foot nothing"), Walk.Move.IsZero() && Walk.Lift == 0.0);
	H.bPedals = true;
	H.Gas = 0.6;
	PlanetPiloting::AddHands(Bike, H, EPlanetWay::Road);
	TestTrue(TEXT("a wheel: its pedals"), Bike.Move.X == 0.6 && Bike.Move.Y == 0.5);

	// The menu: the axis that is moved, the way it is moved.
	Watch();
	TestFalse(TEXT("nothing moved yet"), Moved().IsSet());
	Pretend(TEXT("Essai stick"), { 0.5f, 0.5f, 0.f, 0.f }, 0, 65535);
	Pump();
	TestTrue(TEXT("the axis that moved, and its way"), Moved() == FBind{ 0, 3, true });
	SetBind(EPart::Roll, Moved());
	const FString Kept = SaveBinds();
	ClearBinds();
	TestTrue(TEXT("back to the preset"), BindOf(EPart::Roll) == FBind{ 0, 0, false });
	LoadBinds(Kept);
	TestTrue(TEXT("kept in the settings"), BindOf(EPart::Roll) == FBind{ 0, 3, true });
	LoadBinds(TEXT("rubbish;x=1,2;=;"));
	TestTrue(TEXT("a broken line is skipped"), SaveBinds().IsEmpty());
	Pretend(FString(), {}, 0, 65535);
	Pump();
	TestTrue(TEXT("unplugged, nothing is asked"), Hands().Roll == 0.0);

	// Its buttons are keys the player may move.
	const FString Keys = PlanetKeys::SaveBindings();
	const FKey One = ButtonKey(0, 0), Nine = ButtonKey(0, 8);
	TestTrue(TEXT("a button is a key"), One.IsValid() && IsStickKey(One) && !IsStickKey(EKeys::Gamepad_FaceButton_Top) && !One.IsGamepadKey());
	PlanetKeys::Rebind(One, Nine);
	TestTrue(TEXT("and it moves"), PlanetKeys::Localize(One) == Nine);
	PlanetKeys::LoadBindings(Keys);
	LoadBinds(Before);
	return true;
}
#endif
