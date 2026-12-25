#pragma once

#include "CoreMinimal.h"

class ACharacter;
class UAnimMontage;
class UPrimitiveComponent;

/**
 * Getting over what stands in the way (docs/specs/deplacements.md, C6): hurdle, vault, mantle, pull up. Any rock, wall or trunk will do:
 * its shape is felt with rays, then a motion-captured move is bent to it by the motion warping of the engine.
 */
struct FPlanetPass
{
	enum class EKind : uint8 { None, Hurdle, Vault, Mantle, PullUp };

	struct FObstacle
	{
		/** Edge met first, far edge, and the ground beyond a thin one. */
		FVector Front = FVector::ZeroVector, Back = FVector::ZeroVector, Floor = FVector::ZeroVector;
		FVector Normal = FVector::ForwardVector;
		/** Of the edge above the feet, and from the body to it, cm. */
		double Height = 0.0, Gap = 0.0;
		bool bThin = false, bFloor = false, bRoom = false;
		TWeakObjectPtr<UPrimitiveComponent> Body;
	};

	static constexpr double LowestEdge = 50.0, HurdleTop = 130.0, MantleTop = 150.0, PullUpTop = 270.0;

	/** What suits an obstacle: None leaves it to the jump or to climbing. */
	static EKind Choose(double Height, bool bThin, bool bFloor, bool bRoom);
	/** How far ahead a runner sees it coming, cm. */
	static double Reach(double Speed);

	static bool Find(const ACharacter& Who, const FVector& Ahead, double Reach, FObstacle& Out);

	void Load();
	bool Begin(ACharacter& Who, const FObstacle& Over);
	/** Already hanging from the edge, or caught in flight: the end of the pull up only. */
	bool BeginHanging(ACharacter& Who, const FObstacle& Over);
	/** False once it is over: the body stands, runs on or falls, as it should. */
	bool Update(ACharacter& Who, bool bWantsOn, float Dt);
	void End(ACharacter& Who);
	bool IsOn() const { return Playing != nullptr; }
	EKind GetKind() const { return Kind; }

private:
	bool Play(ACharacter& Who, const FObstacle& Over, UAnimMontage* Montage, double At);

	/** By kind, by gait (standing, walking, running), by leading foot (left, right). */
	UAnimMontage* Moves[4][3][2] = {};
	UAnimMontage* Playing = nullptr;
	EKind Kind = EKind::None;
	double Speed = 0.0, Clear = 0.0;
	FVector Heading = FVector::ForwardVector;
	TWeakObjectPtr<UPrimitiveComponent> Ignored;
};
