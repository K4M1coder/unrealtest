#include "PlanetPass.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MotionWarpingComponent.h"

namespace
{
	const FName FrontLedge(TEXT("FrontLedge")), BackLedge(TEXT("BackLedge")), BackFloor(TEXT("BackFloor"));
	/** The edge the pull up was captured on, cm. */
	constexpr double CapturedEdge = 250.0;

	FTransform RootAt(const UAnimMontage* Montage, double Time) { return UMotionWarpingUtilities::ExtractRootTransformFromAnimation(Montage, float(Time)); }
}

FPlanetPass::EKind FPlanetPass::Choose(double Height, bool bThin, bool bFloor, bool bRoom)
{
	if (Height < LowestEdge) return EKind::None;
	if (bThin) return Height > HurdleTop ? EKind::None : bFloor ? EKind::Hurdle : EKind::Vault;
	if (!bRoom || Height > PullUpTop) return EKind::None;
	return Height > MantleTop ? EKind::PullUp : EKind::Mantle;
}

double FPlanetPass::Reach(double Speed) { return 95.0 + 0.35 * FMath::Clamp(Speed, 0.0, 800.0); }

bool FPlanetPass::Find(const ACharacter& Who, const FVector& Ahead, double Reach, FObstacle& Out)
{
	const UWorld* World = Who.GetWorld();
	const FVector Up = FVector::UpVector;
	const FVector Way = Ahead.GetSafeNormal2D();
	if (Way.IsNearlyZero()) return false;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(PlanetPass), false, &Who);
	const FVector At = Who.GetActorLocation();
	const double Feet = At.Z - Who.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

	// The face: the nearest steep thing at the shin, the thigh or the belly.
	FHitResult Face;
	for (const double H : { 38.0, 70.0, 110.0 })
	{
		FHitResult Hit;
		const FVector From(At.X, At.Y, Feet + H);
		if (!World->SweepSingleByChannel(Hit, From, From + Way * Reach, FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeSphere(12.f), Query)) continue;
		if (Hit.bStartPenetrating || FMath::Abs(Hit.ImpactNormal.Z) > 0.6 || (Face.bBlockingHit && Hit.Distance >= Face.Distance)) continue;
		Face = Hit;
	}
	if (!Face.bBlockingHit) return false;
	Out.Normal = Face.ImpactNormal.GetSafeNormal2D();
	if (FVector::DotProduct(Way, -Out.Normal) < 0.6) return false;
	Out.Body = Face.GetComponent();

	auto Below = [World, &Query](const FVector& P, double Top, double Low, FHitResult& Hit)
	{
		return World->LineTraceSingleByChannel(Hit, FVector(P.X, P.Y, Top), FVector(P.X, P.Y, Low), ECC_WorldStatic, Query) && !Hit.bStartPenetrating;
	};
	// The edge: where it becomes flat enough to put a hand on.
	FHitResult Top;
	bool bEdge = false;
	for (const double In : { 4.0, 12.0, 22.0, 35.0, 50.0 })
	{
		if (!Below(Face.ImpactPoint - Out.Normal * In, Feet + PullUpTop + 20.0, Feet + LowestEdge * 0.8, Top) || Top.ImpactNormal.Z < 0.75) continue;
		Out.Front = Top.ImpactPoint + Out.Normal * 4.0;
		bEdge = true;
		break;
	}
	if (!bEdge) return false;
	Out.Height = Out.Front.Z - Feet;
	Out.Gap = FVector::DotProduct(Out.Front - At, -Out.Normal);

	// How thick, and what is behind.
	FVector Last = Out.Front;
	Out.bThin = false;
	for (double In = 15.0; In <= 75.0; In += 15.0)
	{
		if (Below(Out.Front - Out.Normal * In, Out.Front.Z + 50.0, Out.Front.Z - 45.0, Top)) Last = Top.ImpactPoint;
		else { Out.bThin = true; break; }
	}
	Out.Back = Last - Out.Normal * 5.0;
	FHitResult Hit;
	// Nothing overhead, neither here nor above the edge.
	const FVector Over(At.X, At.Y, FMath::Max(At.Z, Out.Front.Z + 60.0));
	if (World->SweepSingleByChannel(Hit, At, Over, FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeSphere(20.f), Query)) return false;
	if (Out.bThin)
	{
		const FVector Beyond = Out.Back - Out.Normal * 75.0;
		const FVector High = FVector(Beyond.X, Beyond.Y, Out.Front.Z + 60.0);
		if (World->SweepSingleByChannel(Hit, Over, High, FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeSphere(20.f), Query)) return false;
		Out.bFloor = Below(Beyond, High.Z, Feet - 60.0, Top) && Top.ImpactNormal.Z > 0.6;
		if (Out.bFloor) Out.Floor = Top.ImpactPoint;
		if (Out.bFloor && Out.Floor.Z > Out.Front.Z - 40.0) return false;
	}
	else
	{
		const float Half = Who.GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), Radius = 24.f;
		Out.bRoom = !World->OverlapBlockingTestByChannel(Last + Up * (Half + 14.0), FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeCapsule(Radius, Half), Query);
	}
	return true;
}

void FPlanetPass::Load()
{
	// The montages of the sandbox character of Epic: they are cooked with it.
	static const TCHAR* Names[4][3][2] = {
		{ { TEXT("Hurdle/AM_M_Neutral_Traversal_Hurdle_1_0_stand_F_V2_Lfoot"), TEXT("Hurdle/AM_M_Neutral_Traversal_Hurdle_1_0_stand_F_V2_Rfoot") },
		  { TEXT("Hurdle/AM_M_Neutral_Traversal_Hurdle_1_0_walk_F_Lfoot"), TEXT("Hurdle/AM_M_Neutral_Traversal_Hurdle_1_0_walk_F_Rfoot") },
		  { TEXT("Hurdle/AM_M_Neutral_Traversal_Hurdle_1_0_run_F_Lfoot"), TEXT("Hurdle/AM_M_Neutral_Traversal_Hurdle_1_0_run_F_Rfoot") } },
		{ { TEXT("Vault/AM_M_Neutral_Traversal_Vault_1_0_stand_F_Lfoot"), TEXT("Vault/AM_M_Neutral_Traversal_Vault_1_0_stand_F_Lfoot") },
		  { TEXT("Vault/AM_M_Neutral_Traversal_Vault_1_0_walk_F_Rfoot"), TEXT("Vault/AM_M_Neutral_Traversal_Vault_1_0_walk_F_Rfoot") },
		  { TEXT("Vault/AM_M_Neutral_Traversal_Vault_1_0_run_F_Lfoot"), TEXT("Vault/AM_M_Neutral_Traversal_Vault_1_0_run_F_Lfoot") } },
		{ { TEXT("Mantle/AM_M_Neutral_Traversal_Mantle_1_0_stand_F_Lfoot"), TEXT("Mantle/AM_M_Neutral_Traversal_Mantle_1_0_stand_F_Rfoot") },
		  { TEXT("Mantle/AM_M_Neutral_Traversal_Mantle_1_0_walk_F_Lfoot"), TEXT("Mantle/AM_M_Neutral_Traversal_Mantle_1_0_walk_F_Rfoot") },
		  { TEXT("Mantle/AM_M_Neutral_Traversal_Mantle_1_0_run_F_Lfoot"), TEXT("Mantle/AM_M_Neutral_Traversal_Mantle_1_0_run_F_Rfoot") } },
		{ { TEXT("Climb/AM_M_Neutral_Traversal_Climb_Start_2_5_stand_F_Lfoot"), TEXT("Climb/AM_M_Neutral_Traversal_Climb_Start_2_5_stand_F_Rfoot") },
		  { TEXT("Climb/AM_M_Neutral_Traversal_Climb_Start_2_5_walk_F_Lfoot"), TEXT("Climb/AM_M_Neutral_Traversal_Climb_Start_2_5_walk_F_Rfoot") },
		  { TEXT("Climb/AM_M_Neutral_Traversal_Climb_Start_2_5_run_F_Lfoot"), TEXT("Climb/AM_M_Neutral_Traversal_Climb_Start_2_5_run_F_Rfoot") } } };
	for (int32 K = 0; K < 4; ++K) for (int32 G = 0; G < 3; ++G) for (int32 F = 0; F < 2; ++F)
	{
		const FString Path = TEXT("/Game/Characters/UEFN_Mannequin/Animations/Traversal/") + FString(Names[K][G][F]);
		Moves[K][G][F] = LoadObject<UAnimMontage>(nullptr, *(Path + TEXT(".") + FPaths::GetCleanFilename(Path)));
		if (Moves[K][G][F]) Moves[K][G][F]->AddToRoot();   // this struct is not seen by the collector
	}
}

bool FPlanetPass::Begin(ACharacter& Who, const FObstacle& Over)
{
	const EKind Wanted = Choose(Over.Height, Over.bThin, Over.bFloor, Over.bRoom);
	if (Wanted == EKind::None || IsOn()) return false;
	const double Fast = Who.GetVelocity().Size2D();
	const int32 Gait = Fast > 280.0 && Over.Gap > 60.0 ? 2 : Fast > 100.0 && Over.Gap > 60.0 ? 1 : 0;
	const USkeletalMeshComponent* Mesh = Who.GetMesh();
	const FVector Feet = Mesh->GetSocketLocation(TEXT("foot_l")) - Mesh->GetSocketLocation(TEXT("foot_r"));
	UAnimMontage* Montage = Moves[int32(Wanted) - 1][Gait][FVector::DotProduct(Feet, Over.Normal) < 0.0 ? 0 : 1];
	if (!Montage) return false;
	TArray<FMotionWarpingWindowData> Windows;
	UMotionWarpingUtilities::GetMotionWarpingWindowsForWarpTargetFromAnimation(Montage, FrontLedge, Windows);
	double First = 0.0;
	for (int32 i = 0; i < Windows.Num(); ++i) First = i ? FMath::Min(First, double(Windows[i].StartTime)) : Windows[i].StartTime;
	// Enter the run-up where the edge is as far as it is now.
	const double Touch = RootAt(Montage, First).GetTranslation().Y;
	double At = First;
	for (double T = First; T > 0.0; T -= 1.0 / 60.0)
	{
		if (-RootAt(Montage, T).GetTranslation().Y > FMath::Max(Over.Gap, -Touch)) break;
		At = T;
	}
	Kind = Wanted;
	return Play(Who, Over, Montage, At);
}

bool FPlanetPass::BeginHanging(ACharacter& Who, const FObstacle& Over)
{
	UAnimMontage* Montage = Moves[3][0][0];
	if (!Montage || IsOn() || Over.bThin || !Over.bRoom || Over.Height < LowestEdge || Over.Height > CapturedEdge - 20.0) return false;
	double At = 0.0;
	while (At < 2.0 && RootAt(Montage, At).GetTranslation().Z < CapturedEdge - Over.Height) At += 1.0 / 120.0;
	Kind = EKind::PullUp;
	return Play(Who, Over, Montage, At);
}

bool FPlanetPass::Play(ACharacter& Who, const FObstacle& Over, UAnimMontage* Montage, double At)
{
	UAnimInstance* Anim = Who.GetMesh()->GetAnimInstance();
	UMotionWarpingComponent* Warp = Who.FindComponentByClass<UMotionWarpingComponent>();
	if (!Warp)
	{
		Warp = NewObject<UMotionWarpingComponent>(&Who);
		Warp->RegisterComponent();
	}
	if (!Anim) return false;
	UCharacterMovementComponent* Move = Who.GetCharacterMovement();
	const FRotator Facing = (-Over.Normal).Rotation();
	Heading = -Over.Normal;
	Speed = Move->Velocity.Size2D();
	Warp->AddOrUpdateWarpTargetFromLocationAndRotation(FrontLedge, Over.Front, Facing);
	if (Over.bThin) Warp->AddOrUpdateWarpTargetFromLocationAndRotation(BackLedge, Over.Back, Facing); else Warp->RemoveWarpTarget(BackLedge);
	if (Over.bFloor) Warp->AddOrUpdateWarpTargetFromLocationAndRotation(BackFloor, Over.Floor, Facing); else Warp->RemoveWarpTarget(BackFloor);

	// The moment it has done its work: the last grip is over and the body no longer rises or falls.
	TArray<FMotionWarpingWindowData> Windows;
	UMotionWarpingUtilities::GetMotionWarpingWindowsFromAnimation(Montage, Windows);
	Clear = At;
	for (const FMotionWarpingWindowData& Window : Windows) Clear = FMath::Max(Clear, double(Window.EndTime));
	if (Kind != EKind::Vault)
	{
		const double Level = RootAt(Montage, Montage->GetPlayLength()).GetTranslation().Z;
		while (Clear < Montage->GetPlayLength() && FMath::Abs(RootAt(Montage, Clear).GetTranslation().Z - Level) > 1.0) Clear += 1.0 / 60.0;
		Clear += Kind == EKind::PullUp ? 0.45 : Kind == EKind::Mantle && Speed < 350.0 ? 0.3 : 0.05;
	}

	Who.StopJumping();
	Who.UnCrouch();
	Move->StopMovementImmediately();
	Move->SetMovementMode(MOVE_Flying);
	Ignored = Over.Body;
	if (Ignored.IsValid()) Who.GetCapsuleComponent()->IgnoreComponentWhenMoving(Ignored.Get(), true);
	if (Anim->Montage_Play(Montage, 1.f, EMontagePlayReturnType::MontageLength, float(At)) <= 0.f)
	{
		End(Who);
		return false;
	}
	Playing = Montage;
	return true;
}

bool FPlanetPass::Update(ACharacter& Who, bool bWantsOn, float Dt)
{
	UAnimInstance* Anim = Who.GetMesh()->GetAnimInstance();
	FAnimMontageInstance* Now = Anim && Playing ? Anim->GetActiveInstanceForMontage(Playing) : nullptr;
	const double Time = Now ? Now->GetPosition() : 0.0;
	Who.ConsumeMovementInputVector();
	const bool bLeaves = Kind == EKind::Vault || bWantsOn;
	if (Now && (Time < Clear || !bLeaves))
	{
		UCharacterMovementComponent* Move = Who.GetCharacterMovement();
		if (Move->MovementMode != MOVE_Flying) Move->SetMovementMode(MOVE_Flying);   // a jump asked for in the same frame
		return true;
	}
	End(Who);
	return false;
}

void FPlanetPass::End(ACharacter& Who)
{
	UCharacterMovementComponent* Move = Who.GetCharacterMovement();
	if (Ignored.IsValid()) Who.GetCapsuleComponent()->IgnoreComponentWhenMoving(Ignored.Get(), false);
	Ignored.Reset();
	if (UAnimInstance* Anim = Who.GetMesh()->GetAnimInstance(); Anim && Playing) Anim->Montage_Stop(0.25f, Playing);
	Playing = nullptr;
	if (Move->MovementMode != MOVE_Flying) return;   // something else took over
	Move->SetMovementMode(Kind == EKind::Vault ? MOVE_Falling : MOVE_Walking);
	Move->Velocity = Kind == EKind::Vault ? Heading * FMath::Max(Speed, 300.0) : Heading * (Speed > 350.0 ? Speed : 0.0);
}
