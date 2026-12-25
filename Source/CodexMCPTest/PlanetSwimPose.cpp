#include "PlanetSwimPose.h"

#include "Animation/AnimNodeBase.h"
#include "BonePose.h"

void FPlanetSwimPoseProxy::PreUpdate(UAnimInstance* Instance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(Instance, DeltaSeconds);
	State = CastChecked<UPlanetSwimPose>(Instance)->State;
	Rider = CastChecked<UPlanetSwimPose>(Instance)->Rider;
	Gear = CastChecked<UPlanetSwimPose>(Instance)->Gear;
	Upright = CastChecked<UPlanetSwimPose>(Instance)->Upright;
}

void FPlanetSwimPoseProxy::Ride(FPoseContext& Output) const
{
	const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
	auto Find = [&Bones](const TCHAR* Name)
	{
		const int32 Index = Bones.GetPoseBoneIndexForBoneName(FName(Name));
		return Index == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Index));
	};
	// The pelvis rests on the seat even when another clip (a landing, a step up) plays below.
	const FCompactPoseBoneIndex Hips = Find(TEXT("pelvis"));
	if (Hips.IsValid() && Bones.GetParentBoneIndex(Hips).IsValid())
	{
		FCSPose<FCompactPose> Before;
		Before.InitPose(Output.Pose);
		const FVector Was = Before.GetComponentSpaceTransform(Hips).GetLocation();
		const FTransform Above = Before.GetComponentSpaceTransform(Bones.GetParentBoneIndex(Hips));
		Output.Pose[Hips].SetLocation(Above.InverseTransformPosition(FMath::Lerp(Was, Rider.Seat, Rider.Weight)));
	}
	// The chest leans first: the arms reach from where the shoulders end up.
	const FQuat Share(Rider.Right, FMath::DegreesToRadians(Rider.Lean * Rider.Weight / 5.0));
	{
		FCSPose<FCompactPose> Before;
		Before.InitPose(Output.Pose);
		for (const TCHAR* Name : { TEXT("spine_01"), TEXT("spine_02"), TEXT("spine_03"), TEXT("spine_04"), TEXT("spine_05") })
		{
			const FCompactPoseBoneIndex Bone = Find(Name);
			if (!Bone.IsValid()) return;
			const FQuat Above = Before.GetComponentSpaceTransform(Bones.GetParentBoneIndex(Bone)).GetRotation();
			Output.Pose[Bone].SetRotation(PlanetSwim::Turned(Output.Pose[Bone].GetRotation(), Above, Share).GetNormalized());
		}
		// The eyes stay on the road.
		const FCompactPoseBoneIndex Neck = Find(TEXT("neck_01"));
		if (Neck.IsValid())
		{
			const FQuat Above = Before.GetComponentSpaceTransform(Bones.GetParentBoneIndex(Neck)).GetRotation();
			Output.Pose[Neck].SetRotation(PlanetSwim::Turned(Output.Pose[Neck].GetRotation(), Above,
				FQuat(Rider.Right, FMath::DegreesToRadians(-Rider.Lean * Rider.Weight * 0.85))).GetNormalized());
		}
	}

	FCSPose<FCompactPose> Posed;
	Posed.InitPose(Output.Pose);
	auto Reach = [&](const TCHAR* Upper, const TCHAR* Lower, const TCHAR* End, const TCHAR* Follower, const FVector& Goal, const FVector& Pole)
	{
		const FCompactPoseBoneIndex A = Find(Upper), B = Find(Lower), C = Find(End), Ik = Find(Follower);
		if (!A.IsValid() || !B.IsValid() || !C.IsValid()) return;
		FTransform TA = Posed.GetComponentSpaceTransform(A), TB = Posed.GetComponentSpaceTransform(B), TC = Posed.GetComponentSpaceTransform(C);
		const FVector OldA = TA.GetLocation(), OldB = TB.GetLocation(), OldC = TC.GetLocation();
		FVector To = FMath::Lerp(OldC, Goal, Rider.Weight);
		const FVector Joint = PlanetRider::Bend(OldA, FVector::Dist(OldA, OldB), FVector::Dist(OldB, OldC), To, FMath::Lerp(OldB, Pole, Rider.Weight));
		const FQuat TurnA = FQuat::FindBetweenVectors(OldB - OldA, Joint - OldA);
		const FQuat TurnB = FQuat::FindBetweenVectors(TurnA.RotateVector(OldC - OldB), To - Joint) * TurnA;
		TA.SetRotation((TurnA * TA.GetRotation()).GetNormalized());
		TB.SetRotation((TurnB * TB.GetRotation()).GetNormalized());
		TB.SetLocation(Joint);
		// The hand follows the forearm; the sole keeps the slant the clip gave it.
		const bool bArm = End[0] == TEXT('h');
		if (bArm)
		{
			const int32 Side = FCString::Strstr(End, TEXT("_l")) ? 0 : 1;
			const double Firm = Rider.Grip[Side] * Rider.Weight;
			const FCompactPoseBoneIndex Mid = Find(Side ? TEXT("middle_01_r") : TEXT("middle_01_l")), Index = Find(Side ? TEXT("index_01_r") : TEXT("index_01_l")), Little = Find(Side ? TEXT("pinky_01_r") : TEXT("pinky_01_l"));
			FQuat TurnC = TurnB;
			if (Firm > 0.01 && Mid.IsValid() && Index.IsValid() && Little.IsValid())
			{
				const FVector Thumb = Posed.GetComponentSpaceTransform(Index).GetLocation() - Posed.GetComponentSpaceTransform(Little).GetLocation();
				TurnC = FQuat::Slerp(FQuat::Identity, Grasp(TurnB.RotateVector(Thumb), TurnB.RotateVector(Posed.GetComponentSpaceTransform(Mid).GetLocation() - OldC), Rider.Shaft[Side], Rider.Fingers[Side]), Firm) * TurnB;
			}
			TC.SetRotation((TurnC * TC.GetRotation()).GetNormalized());
		}
		TC.SetLocation(To);
		TArray<FBoneTransform> Out = { FBoneTransform(A, TA), FBoneTransform(B, TB), FBoneTransform(C, TC) };
		Out.Sort(FCompareBoneTransformIndex());
		Posed.SafeSetCSBoneTransforms(Out);
		// The retargeting to the visible body reads these.
		if (Ik.IsValid()) Posed.SafeSetCSBoneTransforms({ FBoneTransform(Ik, TC) });
	};
	Reach(TEXT("upperarm_l"), TEXT("lowerarm_l"), TEXT("hand_l"), TEXT("ik_hand_l"), Rider.Hands[0], Rider.Elbows[0]);
	Reach(TEXT("upperarm_r"), TEXT("lowerarm_r"), TEXT("hand_r"), TEXT("ik_hand_r"), Rider.Hands[1], Rider.Elbows[1]);
	Reach(TEXT("thigh_l"), TEXT("calf_l"), TEXT("foot_l"), TEXT("ik_foot_l"), Rider.Feet[0], Rider.Knees[0]);
	Reach(TEXT("thigh_r"), TEXT("calf_r"), TEXT("foot_r"), TEXT("ik_foot_r"), Rider.Feet[1], Rider.Knees[1]);
	FCSPose<FCompactPose>::ConvertComponentPosesToLocalPosesSafe(Posed, Output.Pose);
	Close(Output, { Rider.Grip[0] * Rider.Weight, Rider.Grip[1] * Rider.Weight });
}

FQuat FPlanetSwimPoseProxy::Grasp(const FVector& Thumb, const FVector& Fingers, const FVector& Shaft, const FVector& Along)
{
	return FRotationMatrix::MakeFromXZ(Shaft, Along).ToQuat() * FRotationMatrix::MakeFromXZ(Thumb, Fingers).ToQuat().Inverse();
}

void FPlanetSwimPoseProxy::Close(FPoseContext& Output, const double (&Grip)[2])
{
	const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
	auto Find = [&Bones](const FString& Name)
	{
		const int32 Index = Bones.GetPoseBoneIndexForBoneName(FName(Name));
		return Index == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Index));
	};
	// By is given in the space of the mesh; the parents' rotations read are those of before any turn, so turns down a chain add up.
	auto Turn = [&](FCSPose<FCompactPose>& Before, const FString& Name, const FQuat& By)
	{
		const FCompactPoseBoneIndex Bone = Find(Name);
		if (!Bone.IsValid() || !Bones.GetParentBoneIndex(Bone).IsValid()) return;
		const FQuat Parent = Before.GetComponentSpaceTransform(Bones.GetParentBoneIndex(Bone)).GetRotation();
		Output.Pose[Bone].SetRotation(PlanetSwim::Turned(Output.Pose[Bone].GetRotation(), Parent, By).GetNormalized());
	};
	FCSPose<FCompactPose> Before;
	Before.InitPose(Output.Pose);
	for (int32 Side = 0; Side < 2; ++Side)
	{
		if (Grip[Side] <= 0.01) continue;
		const FString End = Side == 0 ? TEXT("_l") : TEXT("_r");
		const FCompactPoseBoneIndex C = Find(TEXT("hand") + End), Mid = Find(TEXT("middle_01") + End), Index = Find(TEXT("index_01") + End), Little = Find(TEXT("pinky_01") + End);
		if (!C.IsValid() || !Mid.IsValid() || !Index.IsValid() || !Little.IsValid()) continue;
		const FVector Fingers = (Before.GetComponentSpaceTransform(Mid).GetLocation() - Before.GetComponentSpaceTransform(C).GetLocation()).GetSafeNormal();
		const FVector Thumb = FVector::VectorPlaneProject(Before.GetComponentSpaceTransform(Index).GetLocation() - Before.GetComponentSpaceTransform(Little).GetLocation(), Fingers).GetSafeNormal();
		const FVector Inside = FVector::CrossProduct(Thumb, Fingers) * (Side == 1 ? -1.0 : 1.0), Hinge = FVector::CrossProduct(Fingers, Inside);
		static const double Curl[3] = { 58.0, 74.0, 42.0 };
		for (const TCHAR* Finger : { TEXT("index"), TEXT("middle"), TEXT("ring"), TEXT("pinky") })
		{
			for (int32 k = 0; k < 3; ++k) Turn(Before, FString::Printf(TEXT("%s_0%d"), Finger, k + 1) + End, FQuat(Hinge, FMath::DegreesToRadians(Curl[k] * Grip[Side])));
		}
		// The thumb comes across them.
		for (int32 k = 0; k < 3; ++k) Turn(Before, FString::Printf(TEXT("thumb_0%d"), k + 1) + End, FQuat(Fingers, FMath::DegreesToRadians((Side == 1 ? 1.0 : -1.0) * (k ? 24.0 : 10.0) * Grip[Side])));
	}
}

void FPlanetSwimPoseProxy::Hold(FPoseContext& Output) const
{
	const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
	auto Find = [&Bones](const FString& Name)
	{
		const int32 Index = Bones.GetPoseBoneIndexForBoneName(FName(Name));
		return Index == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Index));
	};
	const PlanetGear::FArms& Arms = Gear.Arms;
	// By is given in the space of the mesh; the parents' rotations read are those of before any turn, so turns down a chain add up.
	auto Turn = [&](FCSPose<FCompactPose>& Before, const FString& Name, const FQuat& By)
	{
		const FCompactPoseBoneIndex Bone = Find(Name);
		if (!Bone.IsValid() || !Bones.GetParentBoneIndex(Bone).IsValid()) return;
		const FQuat Parent = Before.GetComponentSpaceTransform(Bones.GetParentBoneIndex(Bone)).GetRotation();
		Output.Pose[Bone].SetRotation(PlanetSwim::Turned(Output.Pose[Bone].GetRotation(), Parent, By).GetNormalized());
	};
	const double Most = FMath::Max(Arms.Hold[0], Arms.Hold[1]);
	FVector Ahead = Gear.Ahead, Aside = Gear.Right, Above = Gear.Up;
	if (Most > 0.01)
	{
		// The feet turn after the capsule does: until they have, neither chest nor arms go round farther than a body can.
		double Twist = 0.0;
		{
			FCSPose<FCompactPose> Stands;
			Stands.InitPose(Output.Pose);
			const FCompactPoseBoneIndex HipL = Find(TEXT("thigh_l")), HipR = Find(TEXT("thigh_r"));
			if (HipL.IsValid() && HipR.IsValid())
			{
				const FVector Across = (Stands.GetComponentSpaceTransform(HipR).GetLocation() - Stands.GetComponentSpaceTransform(HipL).GetLocation()).GetSafeNormal2D();
				const FVector Front = FVector::CrossProduct(Across, FVector::UpVector);
				const double Off = FMath::RadiansToDegrees(FMath::Atan2(FVector::DotProduct(Ahead, Across), FVector::DotProduct(Ahead, Front)));
				const double Kept = FMath::Clamp(Off, -80.0, 80.0);
				const FQuat Back(FVector::UpVector, FMath::DegreesToRadians(Kept - Off));
				Ahead = Back.RotateVector(Ahead);
				Aside = Back.RotateVector(Aside);
				Above = Back.RotateVector(Above);
				Twist = FMath::Lerp(Kept - FMath::Clamp(Kept, -30.0, 30.0), Kept, Gear.Twist);
			}
		}
		// The chest first: the arms reach from where the shoulders end up. The head stays on the view.
		FCSPose<FCompactPose> Before;
		Before.InitPose(Output.Pose);
		const FQuat Share = FQuat(FVector::UpVector, FMath::DegreesToRadians((Arms.Turn + Twist) * Most / 5.0)) * FQuat(Aside, FMath::DegreesToRadians(Arms.Lean * Most / 5.0));
		for (const TCHAR* Name : { TEXT("spine_01"), TEXT("spine_02"), TEXT("spine_03"), TEXT("spine_04"), TEXT("spine_05") }) Turn(Before, Name, Share);
		const FQuat Back(FVector::UpVector, FMath::DegreesToRadians(-Arms.Turn * Most * 0.5));
		Turn(Before, TEXT("neck_01"), Back);
		Turn(Before, TEXT("head"), Back);
	}

	FCSPose<FCompactPose> Posed;
	Posed.InitPose(Output.Pose);
	const FCompactPoseBoneIndex Left = Find(TEXT("upperarm_l")), Right = Find(TEXT("upperarm_r"));
	if (!Left.IsValid() || !Right.IsValid()) return;
	const FVector Middle = (Posed.GetComponentSpaceTransform(Left).GetLocation() + Posed.GetComponentSpaceTransform(Right).GetLocation()) * 0.5;
	auto Way = [&](const FVector& V) { return Ahead * V.X + Aside * V.Y + Above * V.Z; };
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double Hold = Arms.Hold[Side];
		if (Hold <= 0.01) continue;
		const FString End = Side == 0 ? TEXT("_l") : TEXT("_r");
		const FCompactPoseBoneIndex A = Find(TEXT("upperarm") + End), B = Find(TEXT("lowerarm") + End), C = Find(TEXT("hand") + End), Ik = Find(TEXT("ik_hand") + End);
		const FCompactPoseBoneIndex Mid = Find(TEXT("middle_01") + End), Index = Find(TEXT("index_01") + End), Little = Find(TEXT("pinky_01") + End);
		if (!A.IsValid() || !B.IsValid() || !C.IsValid() || !Mid.IsValid() || !Index.IsValid() || !Little.IsValid()) continue;
		FTransform TA = Posed.GetComponentSpaceTransform(A), TB = Posed.GetComponentSpaceTransform(B), TC = Posed.GetComponentSpaceTransform(C);
		const FVector OldA = TA.GetLocation(), OldB = TB.GetLocation(), OldC = TC.GetLocation();
		FVector To = FMath::Lerp(OldC, Middle + Way(Arms.Hands[Side]), Hold);
		const FVector Joint = PlanetRider::Bend(OldA, FVector::Dist(OldA, OldB), FVector::Dist(OldB, OldC), To, FMath::Lerp(OldB, Middle + Way(Arms.Elbows[Side]), Hold));
		const FQuat TurnA = FQuat::FindBetweenVectors(OldB - OldA, Joint - OldA);
		const FQuat TurnB = FQuat::FindBetweenVectors(TurnA.RotateVector(OldC - OldB), To - Joint) * TurnA;
		// The hand as the shaft wants it, read from its own bones: whatever their axes are.
		const FVector Fingers = Posed.GetComponentSpaceTransform(Mid).GetLocation() - OldC;
		const FVector Thumb = Posed.GetComponentSpaceTransform(Index).GetLocation() - Posed.GetComponentSpaceTransform(Little).GetLocation();
		const FQuat TurnC = FQuat::Slerp(FQuat::Identity, Grasp(TurnB.RotateVector(Thumb), TurnB.RotateVector(Fingers), Way(Arms.Shaft[Side]), Way(Arms.Fingers[Side])), Hold) * TurnB;
		TA.SetRotation((TurnA * TA.GetRotation()).GetNormalized());
		TB.SetRotation((TurnB * TB.GetRotation()).GetNormalized());
		TB.SetLocation(Joint);
		TC.SetRotation((TurnC * TC.GetRotation()).GetNormalized());
		TC.SetLocation(To);
		TArray<FBoneTransform> Out = { FBoneTransform(A, TA), FBoneTransform(B, TB), FBoneTransform(C, TC) };
		Out.Sort(FCompareBoneTransformIndex());
		Posed.SafeSetCSBoneTransforms(Out);
		if (Ik.IsValid()) Posed.SafeSetCSBoneTransforms({ FBoneTransform(Ik, TC) });
	}
	FCSPose<FCompactPose>::ConvertComponentPosesToLocalPosesSafe(Posed, Output.Pose);

	Close(Output, { Arms.Grip[0], Arms.Grip[1] });
}

bool FPlanetSwimPoseProxy::Evaluate(FPoseContext& Output)
{
	// The blueprint graph first: it only hands over the pose of the character's own blueprint.
	EvaluateAnimationNode(Output);
	if (Upright > 0.01)
	{
		FTransform& Root = Output.Pose[FCompactPoseBoneIndex(0)];
		Root.BlendWith(Output.Pose.GetRefPose(FCompactPoseBoneIndex(0)), float(Upright));
	}
	if (Rider.Weight > 0.01)
	{
		Ride(Output);
		return true;
	}
	if (Gear.IsSet()) Hold(Output);
	if (State.Wet < 0.01 && State.Gait < 0.01 && FMath::Abs(State.LookYaw) + FMath::Abs(State.LookPitch) + FMath::Abs(State.LegSwing) < 0.1)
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
	double Rise = 0.0;
	if (State.Wet >= 0.01)
	{
		// The limbs are computed each frame, at the point of the stroke where the swimmer is; the clip below only lays the body.
		const PlanetSwim::FLimbs Limbs = PlanetSwim::Limbs(State);
		const FVector Right = FVector::VectorPlaneProject(Body.Right, Body.Axis).GetSafeNormal(), Belly = FVector::CrossProduct(Right, Body.Axis);
		Rise = Limbs.Rise * State.Wet;
		auto Aim = [&](const FString& Upper, const FString& Lower, const FString& End, const FString& Follower, int32 Side, const FVector& First, const FVector& Second, double Toes)
		{
			const TCHAR* Suffix = Side == 0 ? TEXT("_l") : TEXT("_r");
			const FCompactPoseBoneIndex A = Find(*(Upper + Suffix)), B = Find(*(Lower + Suffix)), C = Find(*(End + Suffix)), Ik = Find(*(Follower + Suffix));
			if (!A.IsValid() || !B.IsValid() || !C.IsValid()) return;
			FTransform TA = Posed.GetComponentSpaceTransform(A), TB = Posed.GetComponentSpaceTransform(B), TC = Posed.GetComponentSpaceTransform(C);
			const FVector Outwards = Side == 0 ? -Right : Right;
			auto Way = [&](const FVector& D) { return Outwards * D.X + Body.Axis * D.Y + Belly * D.Z; };
			const FVector OldA = TB.GetLocation() - TA.GetLocation(), OldB = TC.GetLocation() - TB.GetLocation();
			const FQuat TurnA = FQuat::Slerp(FQuat::Identity, FQuat::FindBetweenVectors(OldA, Way(First)), State.Wet);
			const FQuat TurnB = FQuat::Slerp(FQuat::Identity, FQuat::FindBetweenVectors(TurnA.RotateVector(OldB), Way(Second)), State.Wet) * TurnA;
			TA.SetRotation((TurnA * TA.GetRotation()).GetNormalized());
			TB.SetRotation((TurnB * TB.GetRotation()).GetNormalized());
			TB.SetLocation(TA.GetLocation() + TurnA.RotateVector(OldA));
			TC.SetRotation((FQuat(Right, FMath::DegreesToRadians(Toes * State.Wet)) * TurnB * TC.GetRotation()).GetNormalized());
			TC.SetLocation(TB.GetLocation() + TurnB.RotateVector(OldB));
			TArray<FBoneTransform> Out = { FBoneTransform(A, TA), FBoneTransform(B, TB), FBoneTransform(C, TC) };
			Out.Sort(FCompareBoneTransformIndex());
			Posed.SafeSetCSBoneTransforms(Out);
			if (Ik.IsValid()) Posed.SafeSetCSBoneTransforms({ FBoneTransform(Ik, TC) });
		};
		for (int32 Side = 0; Side < 2; ++Side)
		{
			Aim(TEXT("upperarm"), TEXT("lowerarm"), TEXT("hand"), TEXT("ik_hand"), Side, Limbs.Upper[Side], Limbs.Fore[Side], 0.0);
			Aim(TEXT("thigh"), TEXT("calf"), TEXT("foot"), TEXT("ik_foot"), Side, Limbs.Thigh[Side], Limbs.Shin[Side], Limbs.Toes[Side]);
		}
		FCSPose<FCompactPose>::ConvertComponentPosesToLocalPosesSafe(Posed, Output.Pose);
		Posed.InitPose(Output.Pose);
	}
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
		Turn(Spine, FQuat(FVector::VectorPlaneProject(Body.Right, Body.Axis).GetSafeNormal(), FMath::DegreesToRadians(-Rise / PlanetSwim::SpineBones)) * Layer.Spine);
	}
	Turn(TEXT("neck_01"), Layer.Head);
	Turn(TEXT("head"), Layer.Head);
	Turn(TEXT("thigh_l"), Layer.Legs);
	Turn(TEXT("thigh_r"), Layer.Legs);
	return true;
}
