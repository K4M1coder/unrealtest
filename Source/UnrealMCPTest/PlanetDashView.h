#pragma once

#include "Components/SceneComponent.h"
#include "CoreMinimal.h"
#include "PlanetDash.h"
#include "PlanetDashView.generated.h"

class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class UStaticMeshComponent;
class UTextureRenderTarget2D;

/** The instruments in front of a driver, drawn as they read, and the frame of the cabin (docs/specs/tableaux-de-bord.md).
 *  Hangs on the machine; there and at work only while it is seen from inside. */
UCLASS()
class UNREALMCPTEST_API UPlanetDashView : public USceneComponent
{
	GENERATED_BODY()

public:
	/** Parts: those of the machine, for the panels that turn with the fork; Places: where each stands from the pivot. */
	void Build(const PlanetDash::FCabin& What, USceneComponent* Body, const TArray<TObjectPtr<UStaticMeshComponent>>& Parts, const TArray<FVector>& Places);
	void Show(bool bShow);
	void Step(const PlanetDash::FReading& Now, float Dt);
	/** Milliseconds spent drawing the last time. */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	float GetSpent() const { return float(Spent); }

private:
	void Draw(int32 Panel);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextureRenderTarget2D>> Pictures;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UProceduralMeshComponent>> Made;
	TOptional<PlanetDash::FCabin> Cabin;
	/** What is shown: needles have weight and get there in a moment. */
	PlanetDash::FReading Shown;
	double Wait = 0.0, Spent = 0.0;
	bool bShown = false;
};
