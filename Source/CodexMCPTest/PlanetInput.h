#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PlanetInput.generated.h"

class APlayerController;

/** What the player asks for this frame, whatever the device. */
struct FPlanetIntent
{
	/** X forward, Y right, -1..1. */
	FVector2D Move = FVector2D::ZeroVector;
	/** Up (jump) minus down (crouch). */
	double Lift = 0.0;
	/** Attitude asked of a ship, -1..1: X yaw to the right, Y nose up, Z roll to the right (pad and keys; the mouse is read by the ship). */
	FVector Turn = FVector::ZeroVector;
	bool bJump = false;
	bool bJumpPressed = false;
	bool bCrouch = false;
	bool bCrouchPressed = false;
	bool bBoost = false;
	bool bInteractPressed = false;
	bool bModePressed = false;
};

/** Reads keyboard and gamepad, or a simulated intent so play can be tested by script. */
UCLASS()
class CODEXMCPTEST_API UPlanetInput : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	static FPlanetIntent Read(const APlayerController* PC);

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
