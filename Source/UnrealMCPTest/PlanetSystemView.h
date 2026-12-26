#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlanetGalaxy.h"
#include "PlanetShape.h"
#include "PlanetSystem.h"
#include "Async/Future.h"
#include "PlanetSystemView.generated.h"

class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

/**
 * The solar system around the planet actor (docs/specs/systeme-solaire.md). The actor is always the body of reference, the one
 * whose zone holds the player; this component keeps the time, draws the other bodies as globes, sets the sun, and swaps the
 * actor for another body when the player enters its zone. Nothing the player sees moves at that moment.
 */
UCLASS()
class UNREALMCPTEST_API UPlanetSystemComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** (Re)draws the system from the seed and the radius of the planet, at time zero. */
	void Restart();
	/** Once per frame, after the planet has been turned under the player. */
	void Update(float Dt);
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	const PlanetSystem::FSystem& GetSystem() const { return System; }
	double GetTime() const { return Clock; }

	/** The body the planet actor stands for. */
	UFUNCTION(BlueprintPure, Category = "Planet|System")
	int32 GetReference() const { return Reference; }
	UFUNCTION(BlueprintPure, Category = "Planet|System")
	int32 GetHome() const { return System.Home; }
	UFUNCTION(BlueprintPure, Category = "Planet|System")
	int32 GetBodyCount() const { return System.Bodies.Num(); }
	UFUNCTION(BlueprintPure, Category = "Planet|System")
	FString GetBodyName(int32 Body) const;
	UFUNCTION(BlueprintPure, Category = "Planet|System")
	FString GetBodyKind(int32 Body) const;
	UFUNCTION(BlueprintPure, Category = "Planet|System")
	double GetBodyRadius(int32 Body) const { return System.Bodies.IsValidIndex(Body) ? System.Bodies[Body].Radius : 0.0; }
	/** True centre of a body, world space. */
	UFUNCTION(BlueprintPure, Category = "Planet|System")
	FVector GetBodyCentre(int32 Body) const;
	/** Unit direction to the star, world space. */
	UFUNCTION(BlueprintPure, Category = "Planet|System")
	FVector GetSunDirection() const { return SunWay; }
	/** How many times the body of reference changed, and how long the longest change took, ms. */
	UFUNCTION(BlueprintPure, Category = "Planet|System")
	int32 GetPassages() const { return Passages; }
	UFUNCTION(BlueprintPure, Category = "Planet|System")
	float GetLongestPassageMs() const { return LongestPassageMs; }
	/** True once the ground of the body is known (they are prepared in the background). */
	UFUNCTION(BlueprintPure, Category = "Planet|System")
	bool IsReady(int32 Body) const { return Globes.IsValidIndex(Body) && Globes[Body].World.IsValid(); }

	/** The stars drawn in the sky, brightest first. */
	UFUNCTION(BlueprintPure, Category = "Planet|System")
	int32 GetStarCount() const { return Stars.Num(); }
	UFUNCTION(BlueprintPure, Category = "Planet|System")
	FString GetStarName(int32 Star) const;
	const PlanetGalaxy::FStar& GetStar(int32 Star) const { return Stars[Star]; }
	/** Distance from here, millions of km. */
	UFUNCTION(BlueprintPure, Category = "Planet|System")
	double GetStarDistance(int32 Star) const;
	/** The star nearest to a line of sight, within Degrees of it. -1 when none. */
	UFUNCTION(BlueprintPure, Category = "Planet|System")
	int32 AimedStar(FVector Look, double Degrees) const;
	/** Unit direction to a star of the sky, world space. */
	UFUNCTION(BlueprintPure, Category = "Planet|System")
	FVector GetStarDirection(int32 Star) const;
	/** Leaps to another star with the ship in space: a few seconds, then one comes out near its mildest planet. */
	UFUNCTION(BlueprintCallable, Category = "Planet|System")
	bool Leap(int32 Star);
	UFUNCTION(BlueprintPure, Category = "Planet|System")
	bool IsLeaping() const { return LeapTime >= 0.0; }
	/** The cell of the galaxy one is in, from that of home. */
	UFUNCTION(BlueprintPure, Category = "Planet|System")
	FIntVector GetCell() const { return Here.Cell - PlanetGalaxy::HomeCell(Galaxy); }

	/** Goes straight to the landing site of a body. For visits and tests. */
	UFUNCTION(BlueprintCallable, Category = "Planet|System")
	bool Land(int32 Body);

	/** The body nearest to a line of sight, within Degrees of it (the edge of a big one counts). -1 when none. */
	int32 Aimed(const FVector& Eye, const FVector& Look, double Degrees) const;
	/** Distance to the nearest ground around World, cm, the body of reference left out. */
	double RoomAround(const FVector& World) const;
	/** Share of the light of home's sun received here: the sky multiplies the sun by it. */
	float GetSunShare() const { return SunShare; }

private:
	struct FWorld
	{
		FPlanetShape Shape;
		TArray<FVector> Vertices, Normals;
		TArray<int32> Triangles;
		TArray<FLinearColor> Colors;
	};
	struct FGlobe
	{
		TFuture<TSharedPtr<FWorld>> Pending;
		TSharedPtr<FWorld> World;
		TWeakObjectPtr<UProceduralMeshComponent> Mesh;
		TWeakObjectPtr<UMaterialInstanceDynamic> Look;
	};
	struct FSky
	{
		TArray<PlanetGalaxy::FStar> Stars;
		TArray<FVector> Glow;
		/** The glow behind them: a sphere of directions, its light at each. */
		TArray<FVector> Dome;
		TArray<float> DomeLight;
	};
	void Prepare(const PlanetGalaxy::FStar& Star);
	void Arrive();
	void ShowStars(const FVector& Eye, const FVector& At, float Dt);
	/** Tells apart what is parked on the bodies of all the systems. */
	int32 Number(int32 Body) const;
	bool IsHomeSystem() const { return Here.Cell == PlanetGalaxy::HomeCell(Galaxy); }

	static TSharedPtr<FWorld> Make(const PlanetSystem::FBody& Body, const FPlanetShape* Known);
	class AProceduralPlanet* Planet() const;
	/** Turns the axes of the star to the world. */
	FQuat Sky() const;
	void Enter(int32 To, const FVector& At);
	void Show(int32 Body, const FVector& Eye);
	void SetSun(const FVector& At);
	void Forget();

	PlanetSystem::FSystem System;
	TArray<FGlobe> Globes;

	int32 Galaxy = 0;
	PlanetGalaxy::FStar Here;
	TArray<PlanetGalaxy::FStar> Stars;
	TFuture<TSharedPtr<FSky>> SkyPending;
	TWeakObjectPtr<UProceduralMeshComponent> Field;
	TWeakObjectPtr<UMaterialInstanceDynamic> FieldLook;
	/** The system one is leaping to, made on the way. */
	PlanetSystem::FSystem NextSystem;
	TArray<FGlobe> NextGlobes;
	PlanetGalaxy::FStar Next;
	TFuture<TSharedPtr<FSky>> NextSky;
	double LeapTime = -1.0;
	bool bArrived = false;
	/** The planet of the map, to make it again on the way back. */
	TSharedPtr<FPlanetShape> HomeShape;
	FVector HomeSite = FVector::UpVector;
	double Clock = 0.0;
	int32 Reference = 0;
	int32 Passages = 0;
	float LongestPassageMs = 0.f;
	FVector SunWay = FVector::UpVector;
	float SunShare = 1.f;
	TWeakObjectPtr<class ADirectionalLight> Sun, NightFill;
	float FillIntensity = -1.f;
	FLinearColor SunColour = FLinearColor::White;
	bool bLit = false;
};
