#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlanetVehicleFx.generated.h"

/** What a vehicle throws around, by what it is and what it is on (docs/specs/effets-vehicules.md). */
namespace PlanetVehicleFx
{
	enum class EVehicle : uint8 { Car, Boat, Plane, Hybrid };

	/** One ground at a time under a vehicle. Hard is rock or grass, Shallow water can be driven through. */
	enum class EGround : uint8 { Hard, Sand, Mud, Snow, Shallow, Deep };

	/** Deeper water than this hides the wheels, cm. */
	constexpr double ShallowDepth = 60.0;

	/** Weights as the terrain has them (R rock, G grass, B sand, A snow); DepthCm is the water over the ground. */
	CODEXMCPTEST_API EGround GroundKind(const FLinearColor& Weights, float Water, float Snow, double DepthCm);

	struct FDrive
	{
		EVehicle Vehicle = EVehicle::Car;
		EGround Ground = EGround::Hard;
		double Speed = 0.0;          // cm/s
		double ClearanceCm = 0.0;    // lowest point above the ground or the water
		bool bTouching = false;      // a wheel or the hull on it
		bool bSlipping = false;
		bool bDriven = false;
		double TemperatureC = 15.0;
		double Thrust = 0.0;         // of its jets, 0..1
	};

	/** Strength of each effect, 0 none to 1 full. */
	struct FEmission
	{
		float Dust = 0.f;
		float Mud = 0.f;
		float Powder = 0.f;   // snow
		float Splash = 0.f;   // water thrown up
		float Wake = 0.f;     // foam left on the water
		float Spray = 0.f;    // bow spray
		float Mist = 0.f;     // blown off the water
		float Exhaust = 0.f;
		float Smoke = 0.f;    // of a wreck
		float Trail = 0.f;    // vapour left behind by the jets of the ship (the jets themselves: APlanetCraft)
	};

	CODEXMCPTEST_API FEmission Emission(const FDrive& Drive);

	/** The bodywork hung on a vehicle meets neither the ground nor that vehicle; it still stops whoever walks into it. */
	CODEXMCPTEST_API void QuietBodywork(AActor& Vehicle);
}

/**
 * The dust, water, snow and glow a vehicle gives off: small soft quads, simulated here, one instanced draw per
 * vehicle. They live in planet coordinates, so they stay put when the world turns under the player.
 */
UCLASS()
class CODEXMCPTEST_API UPlanetVehicleFx : public UActorComponent
{
	GENERATED_BODY()

public:
	UPlanetVehicleFx();

	/** Adds the component to a vehicle that does not carry it yet. */
	static void Watch(AActor* Vehicle, class AProceduralPlanet* Planet);

	virtual void TickComponent(float Dt, ELevelTick TickType, FActorComponentTickFunction* Tick) override;

	/** Broken up: smokes for a minute and a half, or until someone drives it again. */
	void Smoulder() { Burning = 90.f; }

	/** Leaves and splinters torn off a tree, at a place (world). */
	void Shed(const FVector& Place, const FVector& Velocity, double Spread, int32 Count);

	/** Specks alive right now (for tests in the running game). */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	int32 GetAlive() const;

	/** What was given off at the last tick (same use). */
	PlanetVehicleFx::FEmission Last;

	/** The same as text, "dust=0.4 wake=0.0 ...". */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	FString Describe() const;

private:
	struct FSpeck
	{
		FVector Place = FVector::ZeroVector;   // planet space
		FVector Speed = FVector::ZeroVector;
		float Age = 0.f, Life = 0.f;
		float Start = 0.f, End = 0.f;          // size, cm
		float Alpha = 0.f, Glow = 0.f;
		float Weight = 0.f;                    // share of gravity
		float Drag = 0.f;                      // 1/s
		float Stretch = 0.f;                   // seconds of travel drawn as a streak
		FLinearColor Colour = FLinearColor::White;
		bool bFlat = false;                    // lies on the water
		FVector Axis = FVector::ForwardVector; // planet space, the long side of what lies flat
	};

	/** Where one source of effects is, and what is under it. */
	struct FSource
	{
		FVector Place;                          // world
		PlanetVehicleFx::FEmission Emission;
		bool bBow = false;
		FVector Way = FVector::ZeroVector;      // of a jet, world
	};

	void Gather(TArray<FSource>& Sources);
	void Throw(const FSource& Source, const FVector& Velocity, float Dt);
	FSpeck* Add();
	void Draw(float Dt);

	UPROPERTY()
	TObjectPtr<class AProceduralPlanet> Planet;

	UPROPERTY()
	TObjectPtr<class UInstancedStaticMeshComponent> Quads;

	TArray<FSpeck> Specks;
	float Burning = 0.f;   // seconds left
	int32 Next = 0;
	/** Fraction of a speck owed by each emitter from the last ticks. */
	float Owed[16] = {};
	FRandomStream Random;
};
