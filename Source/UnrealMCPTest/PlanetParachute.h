#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlanetGear.h"
#include "PlanetParachute.generated.h"

/** A ram-air parachute (R152): opened and stowed at will. Pure rules; lengths in cm, times in seconds, speeds in cm/s. */
namespace PlanetParachute
{
	/** A sport wing of 23 m2: across and along, and its lines. */
	constexpr double Span = 800.0, Chord = 290.0, Lines = 350.0;
	/** Hands off it goes 9.5 m/s forwards for 4.8 down; front risers pulled it dives, brakes pulled it slows down. */
	constexpr double Glide = 950.0, Sink = 480.0;
	/** The most the harness pulls, cm/s2: some four and a half times the weight, as a real opening does. */
	constexpr double Shock = 4500.0;
	/** Below this height above the ground it has no time to open. */
	constexpr double Lowest = 800.0;

	struct FInput
	{
		FVector2D Move = FVector2D::ZeroVector;   // X front risers or brakes, Y turn, -1..1
		FVector Up = FVector::UpVector;
		FVector Wind = FVector::ZeroVector;
		double Air = 1.0;       // density over that of the ground of home; 0 in space
		double Gravity = 981.0;
	};

	struct FState
	{
		bool bOut = false;          // pulled out, or being stowed
		double Open = 0.0;          // 0 in its bag, 1 full
		FVector Velocity = FVector::ZeroVector;
		double Yaw = 0.0;           // degrees, the way it flies
		double Bank = 0.0;          // degrees, to the right
		double Brake = 0.0;         // 0..1
		double Lift = 1.0;          // what is left of the flare: brakes pulled at once stop the fall for a moment
		double Load = 1.0;          // weights felt in the harness
	};
	/** Out of the bag in this wind; false where there is no air to fill it. */
	UNREALMCPTEST_API bool Fills(double Air);
	UNREALMCPTEST_API FState Step(const FState& Was, const FInput& In, double Dt);
	/** Hands on the toggles, over the shoulders; one comes down to turn, both to brake. */
	UNREALMCPTEST_API PlanetGear::FArms Hold(const FState& State);

	/** The wing as it stands now, from the shoulders: X forwards, Y right, Z along the lines, cm. S -1..1 across, C 0..1 from the nose to the tail. */
	UNREALMCPTEST_API FVector Skin(double S, double C, bool bTop, const FState& State, double Time, double Fallen = 0.0);
}

/** Draws the wing and its lines; once its owner is down it falls beside, then goes back in its bag. */
UCLASS()
class UNREALMCPTEST_API UPlanetParachute : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Shoulders: world. Up: along the lines. */
	void Show(class AProceduralPlanet& Planet, const PlanetParachute::FState& State, const FVector& Shoulders, const FVector& Up, float Dt);
	/** Landed: the wing lies down where the wind takes it. */
	void Drop(const PlanetParachute::FState& State);
	/** At once back in its bag. */
	void Hide();

private:
	void Build(const PlanetParachute::FState& State, double Fallen);

	UPROPERTY()
	TObjectPtr<class UProceduralMeshComponent> Wing;
	PlanetParachute::FState Last;
	double Down = -1.0;
	bool bMade = false;
	TArray<FVector> Points, Normals;
	TArray<FVector2D> Places;
	TArray<FLinearColor> Colours;
	TArray<struct FProcMeshTangent> Tangents;
};
