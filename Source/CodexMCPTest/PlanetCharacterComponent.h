#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlanetCharacterComponent.generated.h"

class AProceduralPlanet;
class ACharacter;
class APawn;
class APlayerController;
class UAnimMontage;
class UAnimSequenceBase;
class UCameraComponent;
class UInputMappingContext;
class STextBlock;
class SWidget;

UENUM(BlueprintType)
enum class EPlanetAction : uint8
{
	None,
	Slide,
	Swim,
	Climb,
	Ragdoll,
	Driving
};

/**
 * Adds to the single player character everything a planet needs: slide, swim, climb,
 * ragdoll, boarding vehicles, orbit view and the HUD. Walking, running, crouching,
 * jumping and traversal stay in the character itself.
 */
UCLASS()
class CODEXMCPTEST_API UPlanetCharacterComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPlanetCharacterComponent();

	UPROPERTY(BlueprintReadOnly, Category = "Planet")
	TObjectPtr<AProceduralPlanet> Planet;

	UPROPERTY(BlueprintReadOnly, Category = "Planet")
	EPlanetAction Action = EPlanetAction::None;

	UFUNCTION(BlueprintCallable, Category = "Planet")
	void Respawn();

	UFUNCTION(BlueprintCallable, Category = "Planet")
	void TeleportToDirection(FVector Direction);

	UFUNCTION(BlueprintCallable, Category = "Planet")
	bool EnterVehicle(APawn* Vehicle);

	UFUNCTION(BlueprintCallable, Category = "Planet")
	void ExitVehicle();

	UFUNCTION(BlueprintCallable, Category = "Planet")
	void ToggleRagdoll();

	UFUNCTION(BlueprintCallable, Category = "Planet")
	bool StartSlide();

	UFUNCTION(BlueprintCallable, Category = "Planet")
	void SetOrbitView(bool bOrbit);

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UPROPERTY()
	TObjectPtr<APawn> Vehicle;

	UPROPERTY()
	TObjectPtr<UCameraComponent> OrbitCamera;

	UPROPERTY()
	TObjectPtr<UAnimMontage> ActionMontage;

	bool bOrbit = false;
	bool bPlaced = false;
	double ActionTime = 0.0;
	FVector OrbitDir = FVector(0.0, -0.9, 0.35);
	double OrbitDistance = 0.0;
	double FallSpeed = 0.0;
	float DefaultFriction = 8.f;
	float DefaultBraking = 2000.f;
	FVector WallNormal = FVector::ZeroVector;

	TSharedPtr<SWidget> Hud;
	TSharedPtr<STextBlock> Status;
	TSharedPtr<STextBlock> Prompt;
	TSharedPtr<STextBlock> Help;

	ACharacter* GetCharacter() const;
	APlayerController* GetPlayer() const;
	APawn* NearestVehicle() const;
	void PlayAction(UAnimSequenceBase* Animation, float Rate, float BlendIn = 0.2f);
	void StopAction(float BlendOut = 0.25f);
	void CallEvent(FName Name) const;
	void EndSlide();
	void UpdateSlide(APlayerController* PC, float Dt);
	void UpdateSwim(APlayerController* PC, float Dt);
	bool FindWall(FHitResult& Hit, double HeightOffset) const;
	void UpdateClimb(APlayerController* PC, float Dt);
	void UpdateOrbit(APlayerController* PC, float Dt);
	void CreateHud();
	void UpdateHud(APlayerController* PC);
};
