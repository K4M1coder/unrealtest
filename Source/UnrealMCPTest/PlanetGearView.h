#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlanetGear.h"
#include "PlanetHud.h"
#include "PlanetGearView.generated.h"

class AProceduralPlanet;
class APlayerController;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UNiagaraComponent;
class UPointLightComponent;
class USpotLightComponent;
class UStaticMesh;
class UStaticMeshComponent;

/** Puts what the explorer holds in the hands of the visible character and applies PlanetGear to the world (docs/specs/objets-en-main.md). */
UCLASS()
class UNREALMCPTEST_API UPlanetGearComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPlanetGearComponent();

	/** Once per frame, before the animation. bShown: nothing else fills the hands; bFree: they may be used. */
	void Step(AProceduralPlanet& Planet, const APlayerController* PC, bool bShown, bool bFree, float Rain, float Dt);
	/** For the animation layer, in the space of the mesh. */
	PlanetGear::FPose Pose;

	UFUNCTION(BlueprintCallable, Category = "Planet|Gear")
	void Take(int32 Gear);
	void Next() { Take(int32(PlanetGear::After(Held))); }
	UFUNCTION(BlueprintPure, Category = "Planet|Gear")
	int32 GetGear() const { return int32(Held); }

	UFUNCTION(BlueprintCallable, Category = "Planet|Gear")
	void SetLamp(bool bOn) { bLamp = bOn; }
	UFUNCTION(BlueprintPure, Category = "Planet|Gear")
	bool HasLamp() const { return bLamp; }

	/** Lights a fire ahead, or feeds the one that is there; false: no wood, or no place for it. */
	UFUNCTION(BlueprintCallable, Category = "Planet|Gear")
	bool Kindle();
	/** A fire nobody made (lightning): burns that many seconds, less in the rain. */
	void Ignite(const FVector& Place, double Seconds);
	/** Takes up the game lying at one's feet. */
	bool Gather();

	/** Holds the button of the gear for scripts. */
	UFUNCTION(BlueprintCallable, Category = "Planet|Test")
	void Pretend(bool bHold) { bPretended = bHold; }
	UFUNCTION(BlueprintCallable, Category = "Planet|Test")
	void GiveWood(int32 Logs) { Wood += Logs; }
	/** Wood, fish, game, blows struck, arrows that hit an animal, fires alight. */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	TArray<int32> GetCounts() const;
	/** Phase, tension and pull of the fishing line, metres out. */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	TArray<float> GetFishing() const;
	/** World place of the last fire, of the float, of the head of what is held. */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	TArray<FVector> GetPlaces() const;

	/** Where the fires are, planet space. */
	TArray<FVector> GetFires() const;
	/** What the screen says; unset when there is nothing to say. */
	TOptional<FPlanetHud::FHint> GetHint() const;
	/** What is held and what was gathered, for the line under the speed. */
	FString GetStatus() const;
	/** The sight is on: the bow is drawn. */
	bool IsAiming() const { return Held == PlanetGear::EGear::Bow && DrawShare > 0.05; }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	struct FShaft
	{
		TWeakObjectPtr<UStaticMeshComponent> Look;
		PlanetGear::FArrow Flight;   // planet space
		bool bStuck = false;
		double Age = 0.0;
	};
	struct FFire
	{
		FVector Place = FVector::ZeroVector;   // planet space
		double Fuel = 0.0, Age = 0.0;
		TWeakObjectPtr<UStaticMeshComponent> Hearth, Flame;
		TWeakObjectPtr<UPointLightComponent> Light;
		TWeakObjectPtr<UNiagaraComponent> Smoke;
		TWeakObjectPtr<UMaterialInstanceDynamic> Heat;
	};

	UStaticMeshComponent* Make(const TCHAR* Asset, UObject* Outer = nullptr);
	/** The hand of the visible body: X towards the thumb along what it holds, Z away from the wrist. */
	bool Palm(int32 Side, FTransform& Out) const;
	void UseAxe(AProceduralPlanet& Planet, bool bPressed, double Dt);
	void UseBow(AProceduralPlanet& Planet, const APlayerController* PC, bool bHeld, double Dt);
	void UseRod(AProceduralPlanet& Planet, const APlayerController* PC, bool bHeld, bool bPressed, double Dt);
	void FlyArrows(AProceduralPlanet& Planet, double Dt);
	void TendFires(AProceduralPlanet& Planet, float Rain, double Dt);
	/** Turns the body where one looks while the arms work. */
	void Face(const APlayerController* PC, bool bWanted);
	void Aimed(bool bAim);
	/** What is left of a lamp or a fire under the sun, 0..1. */
	double ByDay() const;
	void PlaceLine(const FVector& From, const FVector& To, double Sag);
	double WaterAt(const FVector& World) const;
	FVector AtHeight(const FVector& World, double Height) const;
	FFire* NearFire(double Within);

	TWeakObjectPtr<AProceduralPlanet> World;
	PlanetGear::EGear Held = PlanetGear::EGear::None;
	bool bLamp = false, bLampInHand = false, bOut = false, bPretended = false, bWasHeld = false, bFacing = false;
	bool bOrientBefore = false, bDesiredBefore = false;
	FRotator RateBefore = FRotator::ZeroRotator;
	/** The gesture shown, and the one it comes from. */
	PlanetGear::FArms Shown, Before;
	int32 Gesture = 0;
	double GestureAge = 1.0;

	double SwingTime = -1.0, DrawShare = 0.0, Loosed = 1.0, CastTime = -1.0, Crank = 0.0, Reeling = 0.0;
	bool bStruck = false;
	PlanetGear::FFishing Line;
	FVector FloatFrom = FVector::ZeroVector, FloatTo = FVector::ZeroVector, Float = FVector::ZeroVector;   // planet space
	double FloatFlight = 1.0;
	bool bFresh = false;
	int32 Catch = INDEX_NONE;
	int32 Wood = 0, Fish = 0, Game = 0, Hits = 0, Shot = 0, Throws = 0;
	FString Told;
	double ToldFor = 0.0;
	void Tell(const FString& What) { Told = What; ToldFor = 3.5; }
	int32 BlowsLeft = 0, Lies = INDEX_NONE;
	bool bWoodAhead = false;
	double Looked = 0.0;

	TArray<FShaft> Flying;
	TArray<FFire> Fires;
	FFire& SetAlight(AProceduralPlanet& Planet, const FVector& Foot, double Fuel);
	UPROPERTY()
	TMap<int32, TObjectPtr<UStaticMeshComponent>> Tools;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Nocked;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Torch;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Bobber;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Caught;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Thread;
	UPROPERTY()
	TObjectPtr<USpotLightComponent> Beam;
	UPROPERTY()
	TObjectPtr<UNiagaraComponent> Chips;
	double ChipsFor = 0.0;
	FVector BeamWay = FVector::ForwardVector;
	/** What the archer looks at, world. */
	FVector AimAt = FVector::ZeroVector;
};
