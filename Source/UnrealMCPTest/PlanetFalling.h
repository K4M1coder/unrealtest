#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlanetMotes.h"
#include "PlanetFalling.generated.h"

/**
 * Rain, snow and falling leaves as the graphics card draws them (build_falling.py, same table): thousands of drops that fill two boxes around the eye,
 * each at a place of the world it keeps while the viewer passes by. What is seen of one is the way it goes across the picture during a
 * blink: upright when one stands, slanting and long when one runs, drives or flies (T302).
 */
namespace PlanetFalling
{
	enum class EKind : uint8 { None, Rain, Snow, Leaves };

	/** Drops of the near box, then of the far one. */
	constexpr int32 Near = 8000, Far = 14000, LeavesNear = 700, Leaves = 2600;   // the near ones are those one sees turn
	/** The boxes, cm. */
	inline const FVector NearBox(1500.0, 1500.0, 1000.0), FarBox(6000.0, 6000.0, 3000.0);
	/** Each falls at its own pace, a multiple of an eighth: whole boxes can then be taken off the way without moving any of them. */
	constexpr int32 Eighths = 8;

	/** How long the eye holds a drop, s. */
	constexpr double Blink = 1.0 / 45.0;

	/** The way or the place folded into Times boxes, so that a card's short numbers hold it hours into the game. */
	UNREALMCPTEST_API FVector Fold(const FVector& Way, const FVector& Box, int32 Times);
	/** Where one drop is, from the eye. Start 0..1; Own: its pace in eighths; Drift and Eye as given by Fold. */
	UNREALMCPTEST_API FVector Place(const FVector& Start, int32 Own, const FVector& Drift, const FVector& Eye, const FVector& Box);
	/** What is seen of it: the streak it draws, cm, from its speed and that of the eye. */
	UNREALMCPTEST_API FVector Streak(EKind Kind, const FVector& Going, const FVector& Eye);
	/** Leaves in the air, 0..1: trees of this biome, more in a gust. Wind cm/s. */
	UNREALMCPTEST_API float LeavesIn(EPlanetBiome Biome, double Wind);
}

UCLASS()
class UNREALMCPTEST_API UPlanetFalling : public UActorComponent
{
	GENERATED_BODY()

public:
	struct FAir
	{
		PlanetFalling::EKind Kind = PlanetFalling::EKind::None;
		float Amount = 0.f;                       // 0..1
		float Leaves = 0.f;
		FVector Wind = FVector::ZeroVector;       // cm/s
		FVector Eye = FVector::ZeroVector, EyeSpeed = FVector::ZeroVector;
		/** The machine one sits in keeps the rain out: a ball around its middle, cm. */
		FVector Shelter = FVector::ZeroVector;
		float ShelterSize = 0.f;
		bool bHigh = false;                       // so far above the ground that nothing shelters
	};
	/** Once a frame. Sky: how high the open sky begins, already looked at for this frame. */
	void Show(const FAir& Air, const PlanetMotes::FSkyline& Sky);

	/** Share of the drops asked for now, and the streak one draws, cm (tests in the running game). */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	FVector2D GetShown() const { return FVector2D(Shown, Long); }

private:
	class UProceduralMeshComponent* Make(int32 Few, int32 Many, const TCHAR* Material, TObjectPtr<class UMaterialInstanceDynamic>& Skin);
	void Tell(class UMaterialInstanceDynamic& Skin, PlanetFalling::EKind Kind, const FAir& Air, const FVector& Way);

	UPROPERTY() TObjectPtr<class UProceduralMeshComponent> Drops;
	UPROPERTY() TObjectPtr<class UProceduralMeshComponent> Blown;
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> DropSkin;
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> LeafSkin;
	UPROPERTY() TObjectPtr<class UTexture2D> SkyMap;
	FVector DropWay = FVector::ZeroVector, LeafWay = FVector::ZeroVector;
	float Shown = 0.f, Long = 0.f;
};
