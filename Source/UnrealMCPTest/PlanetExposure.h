#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlanetWetness.h"
#include "PlanetExposure.generated.h"

/**
 * Whatever stands out in the open gets wet and snowed on: a person, an animal, a vehicle, a crate. Added to
 * an actor, it follows the planet's air and lays a film (M_PlanetWet) over its meshes while there is
 * something to show; a dry actor costs nothing.
 */
UCLASS()
class UNREALMCPTEST_API UPlanetExposure : public UActorComponent
{
	GENERATED_BODY()

public:
	UPlanetExposure();

	/** Adds the component to Actor if it has meshes and does not carry it yet. */
	static void Watch(AActor* Actor, class AProceduralPlanet* Planet, PlanetWetness::EMatter Matter);

	virtual void TickComponent(float Dt, ELevelTick TickType, FActorComponentTickFunction* Tick) override;

	const PlanetWetness::FBody& Body() const { return State; }

private:
	/** Puts the film on every mesh of the actor and of what is attached to it, or takes it off. */
	void Cover(bool bOn);
	/** Tells a mesh, once, where up is for its owner and how high it sits on it: water and snow stay on the part whatever the owner does (D207). */
	void Frame(class UMeshComponent& Mesh, const TArray<AActor*>& Parts);
	TSet<TWeakObjectPtr<class UMeshComponent>> Framed;
	TArray<TWeakObjectPtr<class UMeshComponent>> Sewn;   // hats, packs, capes: the snow is in their material
	/** What turns all the way round: wheels, cranks, propellers. */
	bool Spins(const class UMeshComponent& Mesh) const;
	struct FSpinning
	{
		TWeakObjectPtr<class USceneComponent> Part;
		FQuat Last = FQuat::Identity;
	};
	TArray<FSpinning> Spinning;
	float Spun = 0.f;   // share of their snow the wheels have thrown
	double Lowest = 0.0;   // of the owner, in its own axes, cm
	bool bLowest = false;

	PlanetWetness::FBody State;
	PlanetWetness::EMatter Matter = PlanetWetness::EMatter::Hard;
	bool bCovered = false;
	float SinceCover = 0.f;
	float SinceRoof = 1.f;
	float Roofed = 0.f;

	UPROPERTY()
	TObjectPtr<class AProceduralPlanet> Planet;

	UPROPERTY()
	TObjectPtr<class UMaterialInstanceDynamic> Film;

	UPROPERTY()
	TObjectPtr<class UMaterialInstanceDynamic> SkinFilm;
};
