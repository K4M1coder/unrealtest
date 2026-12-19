#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "PlanetCraft.generated.h"

class AProceduralPlanet;
class UCameraComponent;
class USpringArmComponent;
class UStaticMesh;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EPlanetCraftKind : uint8
{
	Boat,
	Plane,
	/** Hovers over land and water, and takes off vertically. */
	Hybrid
};

/**
 * Sea, air and hybrid vehicles. Arcade handling: the craft steers its own velocity,
 * the physics engine only resolves collisions. Parked craft do not simulate.
 */
UCLASS()
class CODEXMCPTEST_API APlanetCraft : public APawn
{
	GENERATED_BODY()

public:
	APlanetCraft();

	/** Must be called right after spawning. */
	void Setup(AProceduralPlanet* InPlanet, EPlanetCraftKind InKind, UStaticMesh* Mesh, float Scale);

	/** Puts the craft at rest on the ground or the water, level with the local surface. */
	UFUNCTION(BlueprintCallable, Category = "Planet")
	void Park();

	UFUNCTION(BlueprintCallable, Category = "Planet")
	void SetDriven(bool bDriven);

	UFUNCTION(BlueprintPure, Category = "Planet")
	bool IsAirborne() const { return bFlying; }

	/** Distance from the pivot down to the lowest point of the mesh, cm. */
	double GetKeel() const { return Keel; }

	UPROPERTY(BlueprintReadOnly, Category = "Planet")
	EPlanetCraftKind Kind = EPlanetCraftKind::Boat;

	virtual void Tick(float DeltaSeconds) override;
	virtual FVector GetVelocity() const override;

	/** Seconds before the plane's next burst of speed is ready. */
	UFUNCTION(BlueprintPure, Category = "Planet")
	float GetBurstCooldown() const { return float(BurstCooldown); }

private:
	/** Aerobatic flight of the plane: pitch and roll turn the plane about its own axes (loops, rolls), the
	 *  banked wings turn it, a burst of speed on demand; on the ground it taxis level. */
	void TickPlane(const struct FPlanetIntent& In, class APlayerController* PC, float Dt);
	/** Camera: orbits with the mouse; otherwise follows the craft, behind it (Chase: all its rotations, for loops). */
	void TickCamera(APlayerController* PC, const FVector& Heading, float Dt, bool bChase);

	UPROPERTY(VisibleAnywhere, Category = "Planet")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category = "Planet")
	TObjectPtr<USpringArmComponent> Boom;

	UPROPERTY(VisibleAnywhere, Category = "Planet")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY()
	TObjectPtr<AProceduralPlanet> Planet;

	bool bDriven = false;
	bool bFlying = false;
	double Speed = 0.0;
	double Bank = 0.0;
	double Climb = 0.0;
	double BurstCooldown = 0.0;
	/** 1 just after a burst, fades to 0: widens the view. */
	double Burst = 0.0;
	bool bBoostHeld = false;
	/** A full roll under way, degrees still to turn (sign: side). */
	double RollLeft = 0.0;
	int32 SteerSide = 0;
	int32 LastTapSide = 0;
	double LastTapTime = -10.0;
	/** Seconds since the mouse last moved the camera: the chase camera waits before taking over again. */
	double FreeLook = 10.0;
	/** Distance from the pivot down to the lowest point of the mesh. */
	double Keel = 50.0;
};
