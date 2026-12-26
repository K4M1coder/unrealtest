#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlanetCloth.h"
#include "PlanetOutfitView.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UProceduralMeshComponent;
class USkeletalMeshComponent;

/**
 * Dresses the visible character (PlanetOutfit): dyes its clothes, hangs the accessories on its bones and moves their
 * loose cloth with the wind (PlanetCloth). Works after the animation of the frame.
 */
UCLASS()
class UNREALMCPTEST_API UPlanetOutfitComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPlanetOutfitComponent();

	/** The next outfit, after the last the first again. */
	UFUNCTION(BlueprintCallable, Category = "Planet|Outfit")
	void Next();
	/** The space suit is worn: asked for, or for want of air. */
	bool IsSuit() const;

	UFUNCTION(BlueprintCallable, Category = "Planet|Outfit")
	void Wear(int32 Outfit);

	UFUNCTION(BlueprintPure, Category = "Planet|Outfit")
	int32 GetOutfit() const { return Worn; }

	UFUNCTION(BlueprintPure, Category = "Planet|Outfit")
	FString GetOutfitName() const;

	/** The visible body, once it is there. */
	const USkeletalMeshComponent* GetBody() const { return Body.Get(); }

	/** From the sewn edge to the free edge of each loose cloth, cm (measurements). */
	UFUNCTION(BlueprintPure, Category = "Planet|Outfit")
	TArray<FVector> GetHangs() const;

	/** What surrounds the character, set by its owner each frame. */
	PlanetCloth::FAir Air;
	/** Nothing to breathe: the space suit, whatever the chosen outfit. */
	bool bSuited = false;
	/** Seen through the eyes of the wearer: what is on the head does not show. */
	bool bEyes = false;
	/** Under a low roof: the hat comes off, the hair stays. */
	bool bBareHead = false;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	struct FLoose
	{
		FName Bone;
		TArray<FVector> Top;          // on the bone
		PlanetCloth::FSheet Sheet;
		TWeakObjectPtr<UProceduralMeshComponent> Look;
		TArray<int32> Triangles;
		TArray<FVector2D> Uv;
		TArray<FLinearColor> Colors;
	};

	bool FindBody();
	void Dye(int32 Outfit);
	void DrawLoose(FLoose& Cloth, bool bNew);
	TArray<PlanetCloth::FCapsule> BodyShape() const;

	TWeakObjectPtr<USkeletalMeshComponent> Body;
	UPROPERTY()
	TArray<TObjectPtr<UProceduralMeshComponent>> Solid;
	/** The clothes as they were made, by component. */
	UPROPERTY()
	TMap<TObjectPtr<USkeletalMeshComponent>, TObjectPtr<UMaterialInterface>> Made;
	/** The skin of the body while the suit covers it. */
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInterface>> Skin;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Garment;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Fabric;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Glass;
	TArray<FLoose> Loose;
	int32 Worn = -1;
};
