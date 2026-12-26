#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "Components/ActorComponent.h"
#include "PlanetReentry.generated.h"

/**
 * The heat of an atmospheric entry, shown on the body itself: a person as well as a vehicle. Copies of its own
 * meshes carry M_Entry, one glowing on the faces into the wind, one drawn out downwind from the silhouette.
 */
UCLASS()
class UNREALMCPTEST_API UPlanetReentry : public UActorComponent
{
	GENERATED_BODY()

public:
	UPlanetReentry();

	/** Friction heating shown, 0 none to 1 ablaze, from the speed (cm/s) and the altitude above the sea (cm). */
	static float Glow(double Speed, double Altitude);

	/** An atmospheric entry: it starts above the air and lasts while the body keeps coming down. */
	struct FEntry
	{
		bool bActive = false;
		float Level = 0.f;   // seconds spent without going down
	};

	/** Advances the entry; DownSpeed is towards the planet, cm/s. True while entering. */
	static bool StepEntry(FEntry& Entry, double Altitude, double DownSpeed, bool bGrounded, double Dt);

	/** Adds the component to Actor if it does not carry it yet. */
	static void Watch(AActor* Actor, class AProceduralPlanet* Planet);

	virtual void TickComponent(float Dt, ELevelTick TickType, FActorComponentTickFunction* Tick) override;

	/** Heat shown now, 0 to 1 (for tests in the running game). */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	float GetHeat() const { return Heat; }

private:
	/** Copies the visible meshes of the owner and of what hangs on it. */
	void Build();
	void Clear();
	/** True when this mesh, of the owner or hung on it, is seen and is not a passenger's. */
	bool Shows(const class UMeshComponent* Mesh) const;

	UPROPERTY()
	TObjectPtr<class AProceduralPlanet> Planet;

	/** The copies, and the mesh each follows. */
	UPROPERTY()
	TArray<TObjectPtr<class UMeshComponent>> Shells;

	UPROPERTY()
	TArray<TObjectPtr<class UMeshComponent>> Followed;

	UPROPERTY()
	TObjectPtr<class UMaterialInstanceDynamic> Sheath;

	UPROPERTY()
	TObjectPtr<class UMaterialInstanceDynamic> Tail;

	FEntry Entry;
	float Heat = 0.f;
};

/** Keeps a falling person in the picture: the camera's lag, fine on foot, loses them in a dive. */
UCLASS()
class UNREALMCPTEST_API UPlanetDiveCamera : public UCameraModifier
{
	GENERATED_BODY()

public:
	virtual bool ModifyCamera(float Dt, struct FMinimalViewInfo& View) override;
};
