#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlanetGiants.generated.h"

struct FPlanetShape;

/** Rogue waves and giant rollers of the open sea (docs/specs/mer-du-large.md, R154). One at a time, around the player. Pure. */
namespace PlanetGiants
{
	/** One wave now: a crest between two hollows that runs along Way. Planet space, cm. M_PlanetOcean draws it with the same formula. */
	struct FWave
	{
		FVector At = FVector::ZeroVector, Way = FVector::ForwardVector;
		double Amp = 0.0;      // from the still sea to the crest; 0: no wave
		double Length = 20000.0;
		double Half = 20000.0; // half width along the crest
		double Front = 1.0;    // how much steeper its face is than its back
		double Foam = 0.0, Whole = 0.0; // Whole: the skin of the breaking crest stands in for the sea (PlanetCurl::Handed)
		double Age = -10.0;    // PlanetCurl::FWave
	};
	/** The hollows go this deep, as a share of Amp; crest and hollow lie this share of the length apart. */
	constexpr double Hollow = 0.446, HalfShare = 0.5;

	/** Height it adds to the sea at a place, cm. */
	UNREALMCPTEST_API double Lift(const FWave& Wave, const FVector& Local);
	/** Along the way only, for an amplitude of 1: X ahead of the crest, cm. */
	UNREALMCPTEST_API double Outline(const FWave& Wave, double X);

	/** What makes a sea dangerous, each 0 to 1: how open it is, a current against the swell, a bed that rises or falls away at once. */
	struct FDanger
	{
		double Open = 0.0, Against = 0.0, Relief = 0.0;
		double Sum() const { return Open * FMath::Min(1.0, 0.15 + 0.45 * Against + 0.45 * Relief); }
	};
	UNREALMCPTEST_API FDanger DangerAt(const FPlanetShape& Shape, const FVector& Dir);
	/** Where the long swell goes, along the sea. */
	UNREALMCPTEST_API FVector WayAt(const FVector& Dir);
	/** Chance that one rises within a slot of time, for the danger and the state of the sea (PlanetWaves::SeaState). */
	constexpr double Slot = 75.0;
	UNREALMCPTEST_API double Chance(double Danger, double SeaState);

	/** One that will come. */
	struct FPlan
	{
		FVector Dir = FVector::ZeroVector, Way = FVector::ZeroVector;
		double Peak = 0.0;     // time of its greatest height, s
		double Height = 0.0;   // crest to hollow, cm
		double Length = 0.0, Half = 0.0;
		bool bRolls = false;   // its lip falls over
		bool IsSet() const { return Height > 0.0; }
	};
	/** Seconds it takes to rise and to lie down, and how long it is watched on each side of its peak. */
	constexpr double Rise = 12.0, Reach = 27.0;
	/** Height (cm, crest to hollow) of a rogue wave over a sea of this significant height; Luck 0 to 1. At least twice as high as the sea. */
	UNREALMCPTEST_API double HeightOver(double SignificantCm, double Luck);
	UNREALMCPTEST_API double Speed(double LengthCm);
	/** What this slot of time brings around a place of the sea: the same seed, slot and place give the same wave. */
	UNREALMCPTEST_API FPlan PlanFor(const FPlanetShape& Shape, const FVector& Around, int64 SlotNumber, double SeaState);
	/** The wave of a plan at a time; no height out of its reach. */
	UNREALMCPTEST_API FWave At(const FPlan& Plan, double Radius, double Time);
}

/** Brings them, gives the breaking crest its lip and its spray. */
UCLASS()
class UNREALMCPTEST_API UPlanetGiants : public UActorComponent
{
	GENERATED_BODY()

public:
	void Show(class AProceduralPlanet& Planet, const FVector& Eye);

	/** Height of the crest over the still sea now, cm, how far its lip has fallen, metres from the eye, milliseconds spent (tests in the running game). */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	FVector4 GetState() const { return State; }
	/** The crest, world space. */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	FVector GetCrest() const { return CrestAt; }
	/** The way it runs, world space. */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	FVector GetWay() const { return WayTo; }

private:
	static constexpr int32 Rows = 113;
	void Tell(const PlanetGiants::FWave& Wave);
	void Build(class AProceduralPlanet& Planet, const PlanetGiants::FWave& Wave, double Time);
	void Hide();

	PlanetGiants::FPlan Plan;
	int64 Seen = -1;
	bool bTold = false;
	FVector4 State = FVector4(0.0, 0.0, 0.0, 0.0);
	FVector CrestAt = FVector::ZeroVector, WayTo = FVector::ZeroVector;
	UPROPERTY(Transient)
	TObjectPtr<class UProceduralMeshComponent> Mesh;
	UPROPERTY(Transient)
	TArray<TObjectPtr<class UNiagaraComponent>> Sprays;
};
