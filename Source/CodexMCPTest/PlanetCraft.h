#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "PlanetCraft.generated.h"

class AProceduralPlanet;
class UCameraComponent;
class USpringArmComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UNiagaraComponent;
class UNiagaraSystem;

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
	void Setup(AProceduralPlanet* InPlanet, EPlanetCraftKind InKind, UStaticMesh* Mesh, float Scale, UNiagaraSystem* Trail);

	/** Puts the craft at rest on the ground or the water, level with the local surface. */
	UFUNCTION(BlueprintCallable, Category = "Planet")
	void Park();

	UFUNCTION(BlueprintCallable, Category = "Planet")
	void SetDriven(bool bDriven);

	UFUNCTION(BlueprintPure, Category = "Planet")
	bool IsAirborne() const { return bFlying; }

	UPROPERTY(BlueprintReadOnly, Category = "Planet")
	EPlanetCraftKind Kind = EPlanetCraftKind::Boat;

	virtual void Tick(float DeltaSeconds) override;
	virtual FVector GetVelocity() const override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Planet")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category = "Planet")
	TObjectPtr<USpringArmComponent> Boom;

	UPROPERTY(VisibleAnywhere, Category = "Planet")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY()
	TObjectPtr<UNiagaraComponent> Exhaust;

	UPROPERTY()
	TObjectPtr<AProceduralPlanet> Planet;

	bool bDriven = false;
	bool bFlying = false;
	double Speed = 0.0;
	double Bank = 0.0;
	double Climb = 0.0;
	/** Distance from the pivot down to the lowest point of the mesh. */
	double Keel = 50.0;
};
