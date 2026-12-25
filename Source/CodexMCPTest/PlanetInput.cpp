#include "PlanetInput.h"
#include "PlanetActions.h"
#include "PlanetKeys.h"
#include "PlanetSticks.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

namespace
{
	TOptional<FPlanetIntent> Simulated;
	uint64 PressFrame = 0;
	TOptional<FPlanetPad> PretendedPad;

	double Held(double V) { return FMath::Clamp(V, -1.0, 1.0); }
}

bool PlanetPiloting::ShoulderBoosts(EPlanetWay Way)
{
	return Way == EPlanetWay::Road || Way == EPlanetWay::Boat || Way == EPlanetWay::Plane || Way == EPlanetWay::Hover;
}

PlanetSticks::FHands PlanetPiloting::HandsOf(const APlayerController* PC)
{
	const UWorld* World = PC ? PC->GetWorld() : nullptr;
	UGameViewportClient* Screen = World ? World->GetGameViewport() : nullptr;
	return Screen && Screen->IgnoreInput() ? PlanetSticks::FHands() : PlanetSticks::Hands();
}

void PlanetPiloting::AddPad(FPlanetIntent& Out, const FPlanetPad& Pad, EPlanetWay Way, double Look)
{
	const auto Still = [](double V) { return FMath::Abs(V) < 0.12 ? 0.0 : V; };
	const double Triggers = Pad.Gas - Pad.Brake;
	switch (Way)
	{
	case EPlanetWay::Plane:
		// The nose follows the stick: pulled back, it rises.
		Out.Lift = Held(Out.Lift - Still(Pad.Left.Y));
		[[fallthrough]];
	case EPlanetWay::Road:
	case EPlanetWay::Boat:
		Out.Move.X = Held(Out.Move.X + Triggers);
		Out.Move.Y = Held(Out.Move.Y + Pad.Left.X);
		break;
	default:
		Out.Move.X = Held(Out.Move.X + Pad.Left.Y);
		Out.Move.Y = Held(Out.Move.Y + Pad.Left.X);
		Out.Lift = Held(Out.Lift + Triggers);
		break;
	}
	Out.Turn.X = Held(Out.Turn.X + Still(Pad.Right.X) * Look);
	Out.Turn.Y = Held(Out.Turn.Y + Still(Pad.Right.Y) * Look);
}

void PlanetPiloting::AddHands(FPlanetIntent& Out, const PlanetSticks::FHands& Hands, EPlanetWay Way)
{
	const double Lever = Hands.Lever.Get(0.0);
	switch (Way)
	{
	case EPlanetWay::Foot:
		break;
	case EPlanetWay::Road:
	case EPlanetWay::Boat:
		// Pedals if there are any; a lever, and the stick pulled back to brake; or the stick alone.
		Out.Move.X = Held(Out.Move.X + (Hands.bPedals ? Hands.Gas : Hands.Lever.IsSet() ? Lever - FMath::Max(0.0, Hands.Pitch) : -Hands.Pitch) - Hands.Brake);
		Out.Move.Y = Held(Out.Move.Y + Hands.Roll);
		break;
	case EPlanetWay::Plane:
		Out.Move.Y = Held(Out.Move.Y + Hands.Roll);
		Out.Lift = Held(Out.Lift + Hands.Pitch);
		Out.Rudder = Hands.Yaw;
		if (Hands.Lever.IsSet()) Out.Lever = Lever;
		else Out.Move.X = Held(Out.Move.X + Hands.Hat.Y);
		break;
	case EPlanetWay::Hover:
	case EPlanetWay::Vtol:
	{
		Out.Move.X = Held(Out.Move.X - Hands.Pitch);
		Out.Move.Y = Held(Out.Move.Y + Hands.Roll + (Way == EPlanetWay::Hover ? Hands.Yaw : 0.0));
		if (Way == EPlanetWay::Vtol) Out.Turn.X = Held(Out.Turn.X + Hands.Yaw);
		// The lever half way holds the height.
		Out.Lift = Held(Out.Lift + (Hands.Lever.IsSet() ? PlanetSticks::Centred(Lever, 0.12) : 0.0) + Hands.Hat.Y);
		break;
	}
	case EPlanetWay::Ship:
		Out.Turn = FVector(Held(Out.Turn.X + Hands.Yaw), Held(Out.Turn.Y + Hands.Pitch), Held(Out.Turn.Z + Hands.Roll));
		Out.Move.Y = Held(Out.Move.Y + Hands.Hat.X);
		// Without a lever the hat gives the thrust.
		if (Hands.Lever.IsSet())
		{
			Out.Move.X = Held(Out.Move.X + Lever);
			Out.Lift = Held(Out.Lift + Hands.Hat.Y);
		}
		else Out.Move.X = Held(Out.Move.X + Hands.Hat.Y);
		break;
	}
}

void UPlanetInput::PretendPad(FVector2D Left, FVector2D Right, float RightTrigger, float LeftTrigger)
{
	PretendedPad = FPlanetPad{ Left, Right, RightTrigger, LeftTrigger };
	PlanetActions::UsePad(true);
}

void UPlanetInput::PretendStick(const FString& Name, const TArray<float>& Shares, int32 ButtonBits, int32 Hat)
{
	PlanetSticks::Pretend(Name, Shares, uint32(ButtonBits), Hat < 0 ? 65535u : uint32(Hat));
}

void UPlanetInput::Simulate(FVector2D Move, bool bJump, bool bCrouch, bool bBoost, bool bInteract, bool bMode)
{
	const FPlanetIntent Before = Simulated.Get(FPlanetIntent());
	FPlanetIntent Next;
	Next.Move = Move;
	Next.bJump = bJump;
	Next.bCrouch = bCrouch;
	Next.bBoost = bBoost;
	Next.Lift = (bJump ? 1.0 : 0.0) - (bCrouch ? 1.0 : 0.0);
	Next.bJumpPressed = bJump && !Before.bJump;
	Next.bCrouchPressed = bCrouch && !Before.bCrouch;
	Next.bInteractPressed = bInteract;
	Next.bModePressed = bMode;
	Next.Turn = Before.Turn;
	Simulated = Next;
	PressFrame = GFrameCounter + 1;
}

void UPlanetInput::SimulateTurn(float Yaw, float NoseUp, float Roll)
{
	FPlanetIntent Next = Simulated.Get(FPlanetIntent());
	Next.Turn = FVector(Yaw, NoseUp, Roll);
	Simulated = Next;
}

AActor* UPlanetInput::SpawnTestWall(const UObject* Context, FVector Location, FRotator Rotation, FVector Size)
{
	UWorld* World = Context ? Context->GetWorld() : nullptr;
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!World || !Cube) return nullptr;
	AStaticMeshActor* Wall = World->SpawnActor<AStaticMeshActor>(Location, Rotation);
	if (!Wall) return nullptr;
	Wall->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
	Wall->GetStaticMeshComponent()->SetStaticMesh(Cube);
	Wall->SetActorScale3D(Size);   // the engine cube is 1 m wide
	return Wall;
}

void UPlanetInput::ClearSimulation()
{
	Simulated.Reset();
	PretendedPad.Reset();
	PlanetSticks::Pretend(FString(), {}, 0, 65535);
}

FPlanetIntent UPlanetInput::Read(const APlayerController* PC, EPlanetWay Way)
{
	if (Simulated.IsSet())
	{
		FPlanetIntent Out = Simulated.GetValue();
		if (GFrameCounter != PressFrame)
		{
			Out.bJumpPressed = Out.bCrouchPressed = Out.bInteractPressed = Out.bModePressed = false;
		}
		return Out;
	}

	FPlanetIntent Out;
	if (!PC) return Out;
	auto Down = [PC](const FKey& K) { return PC->IsInputKeyDown(K); };
	auto Pressed = [PC](const FKey& K) { return PC->WasInputKeyJustPressed(K); };

	const FKey Forward = PlanetKeys::Localize(EKeys::W), Back = PlanetKeys::Localize(EKeys::S);
	const FKey Left = PlanetKeys::Localize(EKeys::A), Right = PlanetKeys::Localize(EKeys::D);

	Out.Move.X = (Down(Forward) || Down(EKeys::Up) ? 1.0 : 0.0) - (Down(Back) || Down(EKeys::Down) ? 1.0 : 0.0);
	Out.Move.Y = (Down(Right) || Down(EKeys::Right) ? 1.0 : 0.0) - (Down(Left) || Down(EKeys::Left) ? 1.0 : 0.0);

	// Every keyboard key goes through the player's bindings (menu, F10).
	const FKey Jump = PlanetKeys::Localize(EKeys::SpaceBar), Crouch = PlanetKeys::Localize(EKeys::C);
	const FKey Run = PlanetKeys::Localize(EKeys::LeftShift), Use = PlanetKeys::Localize(EKeys::E), Mode = PlanetKeys::Localize(EKeys::F);
	using PlanetActions::EAct;
	const FKey PadJump = PlanetActions::Key(EAct::Jump, true), PadCrouch = PlanetActions::Key(EAct::Crouch, true);
	const FKey PadRun = PlanetActions::Key(EAct::Run, true);
	const FKey StickJump = PlanetActions::StickKey(EAct::Jump), StickCrouch = PlanetActions::StickKey(EAct::Crouch);
	Out.bJump = Down(Jump) || Down(PadJump) || Down(StickJump);
	Out.bJumpPressed = Pressed(Jump) || Pressed(PadJump) || Pressed(StickJump);
	Out.bCrouch = Down(Crouch) || Down(EKeys::LeftControl) || Down(PadCrouch) || Down(StickCrouch);
	Out.bCrouchPressed = Pressed(Crouch) || Pressed(EKeys::LeftControl) || Pressed(PadCrouch) || Pressed(StickCrouch);
	Out.bBoost = Down(Run) || Down(PadRun) || Down(PlanetActions::StickKey(EAct::Run))
		|| (PlanetPiloting::ShoulderBoosts(Way) && Down(PlanetActions::Key(EAct::RollRight, true)));
	Out.bInteractPressed = Pressed(Use) || Pressed(PlanetActions::Key(EAct::Use, true)) || Pressed(PlanetActions::StickKey(EAct::Use));
	Out.bModePressed = Pressed(Mode) || Pressed(PlanetActions::Key(EAct::Mode, true)) || Pressed(PlanetActions::StickKey(EAct::Mode));
	Out.Lift = (Out.bJump ? 1.0 : 0.0) - (Out.bCrouch ? 1.0 : 0.0);
	const auto Holds = [&Down](EAct Act) { return Down(PlanetActions::Key(Act, false)) || Down(PlanetActions::Key(Act, true)) ? 1.0 : 0.0; };
	Out.Turn.Z = Holds(EAct::RollRight) - Holds(EAct::RollLeft);

	FPlanetPad Pad;
	Pad.Left = FVector2D(PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX), PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY));
	Pad.Right = FVector2D(PC->GetInputAnalogKeyState(EKeys::Gamepad_RightX), PC->GetInputAnalogKeyState(EKeys::Gamepad_RightY));
	Pad.Gas = PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis);
	Pad.Brake = PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis);
	PlanetPiloting::AddPad(Out, PretendedPad.Get(Pad), Way, PlanetKeys::LookScale(true));
	PlanetPiloting::AddHands(Out, PlanetPiloting::HandsOf(PC), Way);
	return Out;
}
