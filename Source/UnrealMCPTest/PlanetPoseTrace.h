#pragma once

#include "CoreMinimal.h"

class ACharacter;

/**
 * What the character was doing over the last frames, written into every crash report (T200).
 * The engine empties the stacks of its reports: without this, an invalid pose leaves no value behind.
 */
namespace PlanetPoseTrace
{
	/** Frames kept. */
	inline constexpr int32 Kept = 8;

	struct FSample
	{
		uint64 Frame = 0;
		float DeltaTime = 0.f;
		int32 Mode = 0;
		int32 Turns = 0;             // times the planet was turned under the player
		bool bFloor = false;
		FTransform Mesh;             // world
		FVector Velocity = FVector::ZeroVector, FloorPoint = FVector::ZeroVector, FloorNormal = FVector::ZeroVector;
		TArray<FTransform, TInlineAllocator<8>> Bones;   // of the pose just shown, relative to the mesh; order of BoneNames
	};

	UNREALMCPTEST_API TConstArrayView<FName> BoneNames();
	/** Keeps a frame; the oldest goes. */
	UNREALMCPTEST_API void Keep(FSample&& Sample);
	/** Reads the character and keeps it. */
	void Record(const ACharacter& Character, float DeltaTime, int32 Turns);
	/** The frames kept, oldest first; what is not a number is marked INVALID. */
	UNREALMCPTEST_API FString Text();
	UNREALMCPTEST_API void Clear();
}
