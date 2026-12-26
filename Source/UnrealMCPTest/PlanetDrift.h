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
	UNREALMCPTEST_API FLook Ground(EPlanetBiome Biome, double Wind, double Wet);
	/** What the breaking waves throw up; calm water throws nothing. */
	UNREALMCPTEST_API FLook Surf(double Wind);

	/** A wave against a rock (T292). Force 0 to 1: how fast the water climbs there, cm/s; below a slow swell it only wets the stone. */
	UNREALMCPTEST_API double Force(double Climb);
	/** The spray it throws up; Size: radius of the rock, cm. */
	UNREALMCPTEST_API FLook Burst(double Force, double Size);

	/** The nearest stretch of sea shore around Eye: where it is and the way out to sea. False: none within Reach, cm. */
	UNREALMCPTEST_API bool FindSurf(const FPlanetShape& Shape, const FVector& Dir, double Reach, FVector& OutDir, FVector& OutSea);
}

/** Shows both around the eye with the Niagara system NS_Drift. */
UCLASS()
class UNREALMCPTEST_API UPlanetDrift : public UActorComponent
{
	GENERATED_BODY()

public:
	UPlanetDrift();
	void Show(class AProceduralPlanet& Planet, const FVector& Eye, EPlanetBiome Biome, bool bInAir, const FVector& Wind, float Wet);

	/** Puffs per second asked for now, ground and surf (tests in the running game). */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	FVector2D GetRates() const { return FVector2D(GroundRate, SurfRate); }

	/** The shore the surf stands on, planet space, and the way out to sea. False: none near. */
	bool GetShore(FVector& OutDir, FVector& OutSea) const { OutDir = Shore; OutSea = Sea; return bShore; }

	/** Rocks watched, and frames in which spray left one of them (tests in the running game). */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	FIntPoint GetBreakers() const { return FIntPoint(Breakers.Num(), Struck); }

	/** One more cloud of the same kind for whoever owns it: silent until Set gives it a rate. */
	static class UNiagaraComponent* MakeCloud(AActor& Owner);
	static void Set(class UNiagaraComponent* Cloud, const PlanetDrift::FLook& Look, const FVector& Wind);

private:
	class UNiagaraComponent* Make();

	UPROPERTY()
	TObjectPtr<class UNiagaraSystem> System;
	UPROPERTY()
	TObjectPtr<class UNiagaraComponent> GroundCloud;
	UPROPERTY()
	TObjectPtr<class UNiagaraComponent> SurfCloud;
	float GroundRate = 0.f, SurfRate = 0.f;
	int32 Struck = 0;
	/** The shore found last, planet space, and when. */
	FVector Shore = FVector::ZeroVector, Sea = FVector::ZeroVector;
	bool bShore = false;
	double Looked = -10.0;

	/** The rocks the sea breaks on, the nearest ones. */
	struct FBreaker
	{
		FVector Place = FVector::ZeroVector;   // planet space, on the water
		double Size = 0.0, Level = 0.0, Struck = -10.0, Force = 0.0;
		bool bKnown = false;
	};
	static constexpr int32 MostBreakers = 5;
	TArray<FBreaker> Breakers;
	UPROPERTY()
	TArray<TObjectPtr<class UNiagaraComponent>> Bursts;
	void Break(class AProceduralPlanet& Planet, const FVector& Eye, const FVector& Wind, bool bNear, bool bSearch, float Dt);
	double Last = -1.0;
};
