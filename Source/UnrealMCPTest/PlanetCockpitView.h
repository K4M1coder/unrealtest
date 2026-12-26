#pragma once

#include "Components/SceneComponent.h"
#include "CoreMinimal.h"
#include "Async/Future.h"
#include "PlanetCockpit.h"
#include "PlanetCockpitView.generated.h"

class AProceduralPlanet;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * What the pilot of the ship has in front of them: six buttons that go in, and a hologram of the world around, level with the
 * planet (docs/specs/cockpit.md). Hangs on the hull, so that nothing slides in the cabin; works only while seen from inside.
 */
UCLASS()
class UNREALMCPTEST_API UPlanetCockpitView : public USceneComponent
{
	GENERATED_BODY()

public:
	/** What the ship tells it each frame; world space, cm and seconds. */
	struct FReading
	{
		FString Speed, SpeedUnit, Height, Climb, Mode, Target, TargetAway;
		double Power = 0.0;
		FVector Velocity = FVector::ZeroVector;
		double YawRate = 0.0;
		/** The heavenly body aimed at, -1 none. */
		int32 Aim = INDEX_NONE;
		bool bSpace = false, bSixAxis = false, bLights = false, bCourse = false;
		/** Eye and look of the player. */
		FVector Eye = FVector::ZeroVector, Look = FVector::ForwardVector;
	};
	void Step(AProceduralPlanet& Planet, const FReading& Now, float Dt);

	/** The button goes in, a hand goes to it. */
	UFUNCTION(BlueprintCallable, Category = "Planet|Test")
	void Press(int32 Button);
	/** What the hologram and its range do by themselves; the other buttons are the caller's. */
	void Obey(PlanetCockpit::EButton Button);
	/** The one looked at, INDEX_NONE: none. */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	int32 GetAimed() const { return AimedAt; }
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	bool HasHologram() const { return bHolo; }
	/** Range of the map, m; then how much taller its relief is; then milliseconds spent on the last frame here. */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	TArray<float> Describe() const { return { float(RangeM), float(Taller), float(Spent) }; }
	/** Shown only from the seat of the pilot. */
	void Show(bool bShow);
	/** Where the hand of that side goes (frame of the ship) and how much; false: it stays on its lever. */
	bool Reaching(int32 Hand, FVector& Place, double& Share) const;

private:
	struct FRelief
	{
		TArray<FVector> Places, Normals;
		TArray<FVector2D> Grid;
		TArray<FLinearColor> Colours;
		double RangeM = 0.0, Taller = 1.0;
		/** Frame it was read in, seen from the planet: origin where the ship was, Z up. */
		FTransform Frame;
	};
	static TSharedPtr<FRelief> Survey(const struct FPlanetShape& Shape, const FTransform& Frame, double RangeM);

	void Build();
	UProceduralMeshComponent* MakeSheet(USceneComponent* On);
	UTextRenderComponent* MakeText(USceneComponent* On, const FVector& Place, const FQuat& Stance, float Size, int32 Align);
	void Write(UTextRenderComponent* Text, const FString& What, const FLinearColor& Colour);
	void StepGround(AProceduralPlanet& Planet, const FReading& Now, float Dt);
	void DrawMarks(AProceduralPlanet& Planet, const FReading& Now);

	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Knobs;
	UPROPERTY(Transient) TArray<TObjectPtr<UTextRenderComponent>> Labels;
	/** Level with the planet near the ground, with the ship between worlds. */
	UPROPERTY(Transient) TObjectPtr<USceneComponent> Table;
	UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Ground;
	UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Marks;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Miniature;
	UPROPERTY(Transient) TArray<TObjectPtr<UTextRenderComponent>> Figures;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> GroundLook;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> MarkLook;

	TArray<double> Pressed;
	int32 AimedAt = INDEX_NONE;
	bool bHolo = true, bShown = false, bBuilt = false;
	int32 Wider = 0;
	double RangeM = 0.0, Taller = 1.0, Spent = 0.0, Unfold = 0.0, NextMarks = 0.0, NextText = 0.0, HeightM = 0.0;
	/** Height of the ground under the miniature, cm on the table. */
	double Under = 0.0;
	/** Nose of the ship laid flat, seen from the planet. */
	FVector Heading = FVector::ForwardVector;
	FTransform MapFrame;
	double MapRange = 0.0;
	TFuture<TSharedPtr<FRelief>> Pending;
};
