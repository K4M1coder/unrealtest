#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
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
	PlanetSwim::FState State;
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

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FPlanetSwimPoseProxy(this); }
};
