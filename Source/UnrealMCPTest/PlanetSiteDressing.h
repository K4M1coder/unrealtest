#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PCGElement.h"
#include "PCGSettings.h"
#include "PlanetSites.h"
#include "PlanetSiteDressing.generated.h"

/**
 * What lies around a camp or ruins (B7, E7): stumps, cut wood, rubble, mushrooms, laid by a PCG graph of the project
 * (PCG_SiteCamp, PCG_SiteRuins) that can be changed in the editor. The graph spreads and picks; the planet says where
 * the ground is and what is taken.
 */
UCLASS(NotPlaceable, Transient)
class UNREALMCPTEST_API APlanetSiteDressing : public AActor
{
	GENERATED_BODY()

public:
	APlanetSiteDressing();

	/** Whether a kind of site has a graph. */
	static bool Has(PlanetSites::EKind Kind) { return Kind == PlanetSites::EKind::Camp || Kind == PlanetSites::EKind::Ruins; }
	/** Starts the graph over a site; Under is what turns with the planet, in planet space. */
	void Lay(const TSharedPtr<PlanetSites::FAtlas>& InAtlas, const PlanetSites::FSite& InSite, USceneComponent* Under);

	/** Pieces the graph laid (tests in the running game). */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	int32 GetCount() const;

	/** Lays a point of the site, X and Y cm from its middle: false where something stands already or nothing may lie. */
	bool Project(double X, double Y, int32 Index, FTransform& OutWorld, float& OutDensity) const;

private:
	UPROPERTY()
	TObjectPtr<class UPCGComponent> Graph;

	TSharedPtr<PlanetSites::FAtlas> Atlas;
	PlanetSites::FSite Site;
	TArray<PlanetSites::FPiece> Pieces;
};

/** PCG node: points laid on the ground of the planet around a site, each with its own seed and a density that fades outwards. */
UCLASS(BlueprintType, ClassGroup = (Procedural))
class UNREALMCPTEST_API UPCGPlanetGroundSettings : public UPCGSettings
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	virtual FName GetDefaultNodeName() const override { return FName(TEXT("PlanetGround")); }
	virtual FText GetDefaultNodeTitle() const override { return NSLOCTEXT("PlanetGround", "Title", "Planet Ground"); }
	virtual EPCGSettingsType GetType() const override { return EPCGSettingsType::Spatial; }
#endif

	/** Shuffles the points within this distance, cm. */
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = Settings, meta = (PCG_Overridable))
	double Jitter = 60.0;

protected:
	virtual TArray<FPCGPinProperties> InputPinProperties() const override { return Super::DefaultPointInputPinProperties(); }
	virtual TArray<FPCGPinProperties> OutputPinProperties() const override { return Super::DefaultPointOutputPinProperties(); }
	virtual FPCGElementPtr CreateElement() const override;
};
