#include "PlanetPoseTrace.h"

#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GenericPlatform/GenericPlatformCrashContext.h"
#include "HAL/IConsoleManager.h"
#include "Misc/DelayedAutoRegister.h"

namespace PlanetPoseTrace
{
	namespace
	{
		FSample PoseRing[Kept];
		int32 PoseWritten = 0;

		FString Told(const FVector& V)
		{
			return FString::Printf(TEXT("%s%.4f %.4f %.4f"), V.ContainsNaN() ? TEXT("INVALID ") : TEXT(""), V.X, V.Y, V.Z);
		}
		FString Told(const FTransform& T)
		{
			const FQuat Q = T.GetRotation();
			return FString::Printf(TEXT("%sat %.4f %.4f %.4f turned %.5f %.5f %.5f %.5f scale %.4f"), T.ContainsNaN() ? TEXT("INVALID ") : TEXT(""),
				T.GetLocation().X, T.GetLocation().Y, T.GetLocation().Z, Q.X, Q.Y, Q.Z, Q.W, T.GetScale3D().X);
		}

		FAutoConsoleCommand PoseTraceCommand(TEXT("planet.PoseTrace"), TEXT("Logs what a crash report would hold about the character."),
			FConsoleCommandDelegate::CreateLambda([] { UE_LOG(LogTemp, Display, TEXT("Pose trace:\n%s"), *Text()); }));

#if WITH_ADDITIONAL_CRASH_CONTEXTS
		FDelayedAutoRegisterHelper PoseTraceRegister(EDelayedRegisterRunPhase::EndOfEngineInit, []
		{
			FGenericCrashContext::OnAdditionalCrashContextDelegateEx().AddLambda([](FCrashContextExtendedWriter& Writer, const FAdditionalCrashContextParams&)
			{
				if (PoseWritten) Writer.AddString(TEXT("PlanetPose"), *Text());
			});
		});
#endif
	}

	TConstArrayView<FName> BoneNames()
	{
		static const FName Names[] = { TEXT("root"), TEXT("pelvis"), TEXT("ik_foot_root"), TEXT("foot_l"), TEXT("foot_r"), TEXT("ik_foot_l"), TEXT("ik_foot_r") };
		return Names;
	}

	void Keep(FSample&& Sample) { PoseRing[PoseWritten++ % Kept] = MoveTemp(Sample); }

	void Clear() { PoseWritten = 0; }

	void Record(const ACharacter& Character, float DeltaTime, int32 Turns)
	{
		const USkeletalMeshComponent* Mesh = Character.GetMesh();
		const UCharacterMovementComponent* Move = Character.GetCharacterMovement();
		if (!Mesh || !Move) return;
		FSample Sample;
		Sample.Frame = GFrameCounter;
		Sample.DeltaTime = DeltaTime;
		Sample.Mode = Move->MovementMode;
		Sample.Turns = Turns;
		Sample.bFloor = Move->CurrentFloor.bBlockingHit;
		Sample.Mesh = Mesh->GetComponentTransform();
		Sample.Velocity = Move->Velocity;
		Sample.FloorPoint = Move->CurrentFloor.HitResult.ImpactPoint;
		Sample.FloorNormal = Move->CurrentFloor.HitResult.ImpactNormal;
		for (const FName& Bone : BoneNames()) Sample.Bones.Add(Mesh->GetSocketTransform(Bone, RTS_Component));
		Keep(MoveTemp(Sample));
	}

	FString Text()
	{
		FString Out;
		for (int32 i = FMath::Max(0, PoseWritten - Kept); i < PoseWritten; ++i)
		{
			const FSample& S = PoseRing[i % Kept];
			Out += FString::Printf(TEXT("frame %llu, %.5f s, mode %d, planet turned %d times\n  mesh %s\n  velocity %s\n  floor %d at %s, normal %s\n"),
				S.Frame, S.DeltaTime, S.Mode, S.Turns, *Told(S.Mesh), *Told(S.Velocity), S.bFloor, *Told(S.FloorPoint), *Told(S.FloorNormal));
			for (int32 b = 0; b < S.Bones.Num(); ++b) Out += FString::Printf(TEXT("  %s %s\n"), *BoneNames()[b].ToString(), *Told(S.Bones[b]));
		}
		return Out;
	}
}
