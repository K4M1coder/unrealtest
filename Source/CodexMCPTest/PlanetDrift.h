#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlanetShape.h"
#include "PlanetDrift.generated.h"

/** What the wind carries near the ground: dust of the deserts, ash of the volcanoes, blown snow, spray of the surf. */
namespace PlanetDrift
{
	struct FLook
	{
		/** Puffs born per second; 0 shows nothing. */
		float Rate = 0.f;
		FLinearColor Color = FLinearColor::White;   // A: thickness of a puff
		/** Speed at birth and pull, cm/s and cm/s2. */
		FVector Rise = FVector::ZeroVector, Fall = FVector::ZeroVector;
		FVector Box = FVector(3000.0, 3000.0, 60.0);
		/** Across a puff, cm, and its longest life, s. */
		float Small = 60.f, Large = 200.f, Life = 3.f;
	};

	/** What rises from the ground here. Wind cm/s; Wet 0 to 1: rain or soaked ground holds the dust. */
	CODEXMCPTEST_API FLook Ground(EPlanetBiome Biome, double Wind, double Wet);
	/** What the breaking waves throw up; calm water throws nothing. */
	CODEXMCPTEST_API FLook Surf(double Wind);

	/** The nearest stretch of sea shore around Eye: where it is and the way out to sea. False: none within Reach, cm. */
	CODEXMCPTEST_API bool FindSurf(const FPlanetShape& Shape, const FVector& Dir, double Reach, FVector& OutDir, FVector& OutSea);
}

/** Shows both around the eye with the Niagara system NS_Drift. */
UCLASS()
class CODEXMCPTEST_API UPlanetDrift : public UActorComponent
{
	GENERATED_BODY()

public:
	UPlanetDrift();
	void Show(class AProceduralPlanet& Planet, const FVector& Eye, EPlanetBiome Biome, bool bInAir, const FVector& Wind, float Wet);

	/** Puffs per second asked for now, ground and surf (tests in the running game). */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	FVector2D GetRates() const { return FVector2D(GroundRate, SurfRate); }

private:
	class UNiagaraComponent* Make();
	static void Set(class UNiagaraComponent* Cloud, const PlanetDrift::FLook& Look, const FVector& Wind);

	UPROPERTY()
	TObjectPtr<class UNiagaraSystem> System;
	UPROPERTY()
	TObjectPtr<class UNiagaraComponent> GroundCloud;
	UPROPERTY()
	TObjectPtr<class UNiagaraComponent> SurfCloud;
	float GroundRate = 0.f, SurfRate = 0.f;
	/** The shore found last, planet space, and when. */
	FVector Shore = FVector::ZeroVector, Sea = FVector::ZeroVector;
	bool bShore = false;
	double Looked = -10.0;
};
