#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PlanetInput.generated.h"

class APlayerController;
namespace PlanetSticks { struct FHands; }

/** What is being steered: the same stick does not ask the same of a car and of a plane. */
enum class EPlanetWay : uint8
{
	Foot, Road, Boat, Plane,
	/** Helicopter and submarine: held in place, turned by the side stick. */
	Hover,
	/** The ship on its downward engines, then on six axes. */
	Vtol, Ship
};

/** What the player asks for this frame, whatever the device. */
struct FPlanetIntent
{
	/** X forward, Y right, -1..1. */
	FVector2D Move = FVector2D::ZeroVector;
	/** Up (jump) minus down (crouch). */
	double Lift = 0.0;
	/** Attitude asked of a ship, -1..1: X yaw to the right, Y nose up, Z roll to the right (pad and keys; the mouse is read by the ship). */
	FVector Turn = FVector::ZeroVector;
	/** A throttle lever, 0..1, for what holds the speed it is set to (plane). */
	TOptional<double> Lever;
	/** Pedals of a plane on the ground. */
	double Rudder = 0.0;
	bool bJump = false;
	bool bJumpPressed = false;
	bool bCrouch = false;
	bool bCrouchPressed = false;
	bool bBoost = false;
	bool bInteractPressed = false;
	bool bModePressed = false;
};

/** The axes of a gamepad, without its buttons. */
struct FPlanetPad
{
	FVector2D Left = FVector2D::ZeroVector, Right = FVector2D::ZeroVector;   // X right, Y up
	double Gas = 0.0, Brake = 0.0;   // right and left triggers
};

/** The presets: what each device asks of each way of moving, added to what is already asked. */
namespace PlanetPiloting
{
	UNREALMCPTEST_API void AddPad(FPlanetIntent& Out, const FPlanetPad& Pad, EPlanetWay Way, double Look = 1.0);
	UNREALMCPTEST_API void AddHands(FPlanetIntent& Out, const PlanetSticks::FHands& Hands, EPlanetWay Way);
	/** Aboard all but the ship the right shoulder is full power: the thumb is on the stick, it cannot press it. */
	UNREALMCPTEST_API bool ShoulderBoosts(EPlanetWay Way);
	/** The joystick, at rest while the menu has the screen. */
	PlanetSticks::FHands HandsOf(const APlayerController* PC);
}

/** Reads keyboard and gamepad, or a simulated intent so play can be tested by script. */
UCLASS()
class UNREALMCPTEST_API UPlanetInput : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	static FPlanetIntent Read(const APlayerController* PC, EPlanetWay Way = EPlanetWay::Foot);

	/** A gamepad's axes and a joystick that are not there, for scripts. An empty name unplugs the joystick; Shares: X Y Z R U V, 0..1. */
	UFUNCTION(BlueprintCallable, Category = "Planet|Test")
	static void PretendPad(FVector2D Left, FVector2D Right, float RightTrigger, float LeftTrigger);
	UFUNCTION(BlueprintCallable, Category = "Planet|Test")
	static void PretendStick(const FString& Name, const TArray<float>& Shares, int32 ButtonBits, int32 Hat);

	/** Replaces the devices until ClearSimulation. Edges (pressed) fire on the next frame only. */
	UFUNCTION(BlueprintCallable, Category = "Planet|Test")
	static void Simulate(FVector2D Move, bool bJump, bool bCrouch, bool bBoost, bool bInteract, bool bMode);

	/** Attitude of a ship under simulation, -1..1; kept through Simulate, until ClearSimulation. */
	UFUNCTION(BlueprintCallable, Category = "Planet|Test")
	static void SimulateTurn(float Yaw, float NoseUp, float Roll);

	UFUNCTION(BlueprintCallable, Category = "Planet|Test")
	static void ClearSimulation();

	/** A solid block to test climbing and wall bounces in isolation. Size in metres. */
	UFUNCTION(BlueprintCallable, Category = "Planet|Test", meta = (WorldContext = "Context"))
	static AActor* SpawnTestWall(const UObject* Context, FVector Location, FRotator Rotation, FVector Size);
};
