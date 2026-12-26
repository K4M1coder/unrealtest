// Checks of the world that only the scripts of Scripts/agent call.
#include "ProceduralPlanet.h"

#include "Engine/World.h"

int32 AProceduralPlanet::AuditFootSweeps(FVector World, double Within, int32 Count) const
{
	// The same sweep as the engine's foot placement node (AnimNode_FootPlacement, default trace settings), which uses the place
	// and the normal of the hit without checking them: 5 cm sphere against the detailed collision, from 75 cm above to 1 m below.
	const FVector Up = UpAt(World);
	const FCollisionShape Foot = FCollisionShape::MakeSphere(5.f);
	const ECollisionChannel Channel = UEngineTypes::ConvertToCollisionChannel(TraceTypeQuery1);
	FCollisionQueryParams Params;
	Params.bTraceComplex = true;
	int32 Bad = 0, Hits = 0, Inside = 0;
	for (int32 i = 0; i < Count; ++i)
	{
		const FVector Beside = World + FVector::VectorPlaneProject(FMath::VRand(), Up).GetSafeNormal() * Within * FMath::Sqrt(FMath::FRand());
		const FVector Ground = Beside + Up * (GroundAt(Beside) - AltitudeAt(Beside) + FMath::FRandRange(-40.0, 150.0));
		FHitResult Hit;
		if (!GetWorld()->SweepSingleByChannel(Hit, Ground + Up * 75.0, Ground - Up * 100.0, FQuat::Identity, Channel, Foot, Params)) continue;
		++Hits;
		Inside += Hit.bStartPenetrating;
		if (!Hit.ImpactPoint.ContainsNaN() && !Hit.ImpactNormal.ContainsNaN() && Hit.ImpactNormal.IsNormalized()) continue;
		if (++Bad <= 5)
		{
			UE_LOG(LogTemp, Warning, TEXT("Foot sweep: invalid hit on %s (%s), inside %d, place %s, normal %s"), *GetNameSafe(Hit.GetComponent()),
				*GetNameSafe(Hit.GetActor()), Hit.bStartPenetrating, *Hit.ImpactPoint.ToString(), *Hit.ImpactNormal.ToString());
		}
	}
	UE_LOG(LogTemp, Display, TEXT("Foot sweeps: %d cast, %d hits, %d started inside, %d invalid"), Count, Hits, Inside, Bad);
	return Bad;
}
