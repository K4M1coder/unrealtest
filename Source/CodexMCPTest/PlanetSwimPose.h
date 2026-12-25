#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "PlanetGear.h"
#include "PlanetRider.h"
#include "PlanetSwim.h"
#include "PlanetSwimPose.generated.h"

USTRUCT()
struct FPlanetSwimPoseProxy : public FAnimInstanceProxy
{
	GENERATED_BODY()

	FPlanetSwimPoseProxy() = default;
	explicit FPlanetSwimPoseProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}

protected:
	virtual void PreUpdate(UAnimInstance* Instance, float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;

private:
	/** Hands and feet to the controls of the machine. */
	void Ride(FPoseContext& Output) const;
	/** The arms and the fingers to what is held (PlanetGear). */
	void Hold(FPoseContext& Output) const;
	/** Closes the fingers of each hand that much. */
	static void Close(FPoseContext& Output, const double (&Grip)[2]);
	/** Turn from how a hand stands to how it holds a shaft; Thumb and Fingers read from its own bones, whatever their axes are. */
	static FQuat Grasp(const FVector& Thumb, const FVector& Fingers, const FVector& Shaft, const FVector& Along);

	PlanetSwim::FState State;
	PlanetRider::FPose Rider;
	PlanetGear::FPose Gear;
	double Upright = 0.0;
};

/**
 * Procedural layer of the swim (docs/specs/nage.md): shoulders rolling with the arms, head on the view,
 * trailing legs. Parent of the post process blueprint that only passes its input pose on, so it works on
 * top of whatever the character's own blueprint plays.
 */
UCLASS(Transient)
class UPlanetSwimPose : public UAnimInstance
{
	GENERATED_BODY()

public:
	/** Set by the character component on the game thread. */
	PlanetSwim::FState State;
	PlanetRider::FPose Rider;
	PlanetGear::FPose Gear;
	/** 1: the root back on the capsule. The character's blueprint lets the body trail behind it, a second late on a half turn in the air. */
	double Upright = 0.0;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FPlanetSwimPoseProxy(this); }
};
