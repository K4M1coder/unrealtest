#include "PlanetSwimPose.h"

#include "Animation/AnimNodeBase.h"
#include "BonePose.h"

void FPlanetSwimPoseProxy::PreUpdate(UAnimInstance* Instance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(Instance, DeltaSeconds);
	State = CastChecked<UPlanetSwimPose>(Instance)->State;
}

bool FPlanetSwimPoseProxy::Evaluate(FPoseContext& Output)
{
	// The blueprint graph first: it only hands over the pose of the character's own blueprint.
	EvaluateAnimationNode(Output);
	if (State.Gait < 0.01 && FMath::Abs(State.LookYaw) + FMath::Abs(State.LookPitch) + FMath::Abs(State.LegSwing) < 0.1)
	{
		return true;
	}

	const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
	auto Find = [&Bones](const TCHAR* Name)
	{
		const int32 Index = Bones.GetPoseBoneIndexForBoneName(FName(Name));
		return Index == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Index));
	};
	FCSPose<FCompactPose> Posed;
	Posed.InitPose(Output.Pose);

	const FCompactPoseBoneIndex Pelvis = Find(TEXT("pelvis")), Neck = Find(TEXT("neck_01")), Head = Find(TEXT("head"));
	const FCompactPoseBoneIndex Shoulders[2] = { Find(TEXT("upperarm_l")), Find(TEXT("upperarm_r")) };
	const FCompactPoseBoneIndex Elbows[2] = { Find(TEXT("lowerarm_l")), Find(TEXT("lowerarm_r")) };
	const FCompactPoseBoneIndex Hands[2] = { Find(TEXT("hand_l")), Find(TEXT("hand_r")) };
	for (const FCompactPoseBoneIndex& Needed : { Pelvis, Neck, Shoulders[0], Shoulders[1], Elbows[0], Elbows[1], Hands[0], Hands[1] })
	{
		if (!Needed.IsValid()) return true;   // another skeleton: leave it alone
	}
	auto Where = [&Posed](FCompactPoseBoneIndex Bone) { return Posed.GetComponentSpaceTransform(Bone).GetLocation(); };

	PlanetSwim::FBody Body;
	Body.Axis = (Where(Neck) - Where(Pelvis)).GetSafeNormal();
	Body.Right = Where(Shoulders[1]) - Where(Shoulders[0]);
	// The arms are read from the pose itself, so the roll keeps time with whatever clip plays.
	double Reach[2];
	for (int32 i = 0; i < 2; ++i)
	{
		const double Arm = FVector::Dist(Where(Shoulders[i]), Where(Elbows[i])) + FVector::Dist(Where(Elbows[i]), Where(Hands[i]));
		Reach[i] = FVector::DotProduct(Where(Hands[i]) - Where(Shoulders[i]), Body.Axis) / FMath::Max(Arm, 1.0);
	}
	const PlanetSwim::FLayer Layer = PlanetSwim::Layer(State, Body, PlanetSwim::ArmRoll(Reach[0], Reach[1], State.Gait));

	// Each turn is given in mesh space; the parents' rotations read here are those of before any turn.
	auto Turn = [&](const TCHAR* Name, const FQuat& By)
	{
		const FCompactPoseBoneIndex Bone = Find(Name);
		if (!Bone.IsValid()) return;
		const FCompactPoseBoneIndex Parent = Bones.GetParentBoneIndex(Bone);
		if (!Parent.IsValid()) return;
		const FQuat Above = Posed.GetComponentSpaceTransform(Parent).GetRotation();
		Output.Pose[Bone].SetRotation(PlanetSwim::Turned(Output.Pose[Bone].GetRotation(), Above, By).GetNormalized());
	};
	Turn(TEXT("pelvis"), Layer.Hips);
	for (const TCHAR* Spine : { TEXT("spine_01"), TEXT("spine_02"), TEXT("spine_03"), TEXT("spine_04"), TEXT("spine_05") })
	{
		Turn(Spine, Layer.Spine);
	}
	Turn(TEXT("neck_01"), Layer.Head);
	Turn(TEXT("head"), Layer.Head);
	Turn(TEXT("thigh_l"), Layer.Legs);
	Turn(TEXT("thigh_r"), Layer.Legs);
	return true;
}
