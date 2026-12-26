#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Async/Future.h"
#include "PlanetShape.h"
#include "PlanetWeather.h"
#include "PlanetAir.h"
#include "PlanetWetness.h"
#include "PlanetTrails.h"
#include "PlanetDetail.h"
#include "PlanetCover.h"
#include "PlanetGroundMesh.h"
#include "PlanetWood.h"
#include "ProceduralPlanet.generated.h"

class UProceduralMeshComponent;
class UHierarchicalInstancedStaticMeshComponent;
class UMaterialInterface;
class UStaticMesh;
class UAnimSequenceBase;
class UInputMappingContext;

class APlanetCraft;

USTRUCT(BlueprintType)
struct FPlanetSpecies
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Species")
	TObjectPtr<UStaticMesh> Mesh;

	/** Worn instead of the mesh's own material, when set (the same stone, black on a volcano). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Species")
	TObjectPtr<UMaterialInterface> Material;

	/** 0 = ground cover, 1 = shrubs and stones, 2 = trees and boulders, 3 = dense grass carpet, 4 = far grass. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Species", meta = (ClampMin = 0, ClampMax = 4))
	int32 Tier = 0;

	/** Comma separated: Beach, Desert, Grassland, Forest, Rock, Snow. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Species")
	FString Biomes = TEXT("Grassland");

	/** Instances per 100 square metres inside a matching biome. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Species")
	float Density = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Species")
	float MinScale = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Species")
	float MaxScale = 1.2f;

	/** How far the pivot is pushed into the ground, cm at scale 1. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Species")
	float Sink = 3.f;

	/** 0 keeps the plant radial (trees), 1 follows the ground normal (rocks, grass). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Species", meta = (ClampMin = 0, ClampMax = 1))
	float NormalAlign = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Species")
	bool bCollision = false;

	uint32 BiomeMask = 0;
	bool bMineral = false;   // stones: all there is on the worlds where nothing grows
	float MeshHeight = 0.f;  // top of the mesh above its pivot, cm
	int32 SeaPlant = INDEX_NONE;  // PlanetSeaFlora: added at start, thinned by depth and temperature
};

namespace PlanetSites { class FAtlas; }

struct FPlanetSection
{
	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FLinearColor> Colors;
	/** Biome tint of the ground, split over two texture coordinates. */
	TArray<FVector2D> TintRG;
	TArray<FVector2D> TintB;
	/** The sea on a shore: height of the rollers (cm) and mean slope of the bed (PlanetRollers). Empty: no roller. */
	TArray<FVector2D> Surf;
	/** X: 1 where the crests stand apart enough to carry foam, 0 where an uneven bed crowds them (PlanetRollers::Apart).
	 *  Y: height of the ground, cm: the foam dies where the water thins out on it. */
	TArray<FVector2D> Crest;
	/** The sea: what each vertex is in the square this one was cut from (T319). Empty on the widest squares. */
	TArray<FPlanetSeaBefore> SeaBefore;
};

struct FPlanetChunkData
{
	FVector Center = FVector::ZeroVector;
	FPlanetSection Land;
	FPlanetSection Water;
	/** The flaps that close the sea between two levels of detail, apart so they can be hidden. */
	FPlanetSection WaterSkirt;
	/** Tallest rollers (cm) on the shores of this square, 0: none, and their period (s). */
	float SurfHs = 0.f;
	float SurfPeriod = 5.f;
	/** Low land above the sea: the water only shows in a flood. */
	bool bLow = false;
	/** What each vertex of the land is in the square it was cut from: where the blend starts. */
	TArray<FPlanetGroundBefore> Before;
};

/** Planet-space direction of a point of a square, S and T from 0 to 1. */
UNREALMCPTEST_API FVector PlanetKeyDirection(const FPlanetKey& Key, double S, double T);

/** The mesh of one square of the planet (what the ground collides with), open over the caves of the atlas. */
UNREALMCPTEST_API TSharedPtr<FPlanetChunkData> BuildPlanetChunk(const FPlanetShape& Shape, const FPlanetKey& Key, PlanetSites::FAtlas* Atlas = nullptr);

namespace PlanetSea
{
	/** Moves the skirt of a sea section (every triangle after its Quads x Quads grid) into a section of its own. */
	UNREALMCPTEST_API FPlanetSection TakeSkirt(FPlanetSection& Sea, int32 Quads);
	/** True when the eye is under the sea. The flaps under the surface then show as seams across it. */
	UNREALMCPTEST_API bool IsEyeUnder(double Altitude, double SeaHeight, double Ground);
}

struct FPlanetScatterData
{
	FVector Center = FVector::ZeroVector;
	/** Water the leaves of this place hold in fair weather: only dry lands are below plain dry. */
	float Water = 0.1f;
	/** One array per species index, relative to Center. */
	TArray<TArray<FTransform>> Instances;
	/** A big cell of the far trees (seen from afar or from a plane). */
	bool bFar = false;
	/** Woods all around: see PlanetQuality::WholeLeaves. */
	bool bDeep = false;
	/** Woods at its middle, but an edge is near. */
	bool bEdge = false;
};

/**
 * Explorable procedural planet: quadtree cube sphere with level of detail, matching
 * collision, ocean, biomes and streamed vegetation. Centred on the actor location.
 */
UCLASS()
class UNREALMCPTEST_API AProceduralPlanet : public AActor
{
	GENERATED_BODY()

public:
	AProceduralPlanet();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet")
	int32 Seed = 1337;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet", meta = (ClampMin = 10000000, ClampMax = 1000000000))
	float Radius = 10000000.f;

	/** Summits and abysses follow the radius (1.5 % and 0.45 %, bounded: PlanetDetail::ReliefFromRadius). Off: the two values below. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet")
	bool bReliefFromRadius = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet", meta = (EditCondition = "!bReliefFromRadius"))
	float MountainHeight = 20000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet", meta = (EditCondition = "!bReliefFromRadius"))
	float OceanDepth = 6000.f;

	/** How far above sea level the sky atmosphere reaches, cm. Its air is that of the map, whatever the radius. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet")
	float AtmosphereHeight = 79000.f;

	/** Cloud layer, km above sea level: the lowest bases and the highest tops, kept under where space begins. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet")
	float CloudBaseKm = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet")
	float CloudTopKm = 1.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Detail", meta = (ClampMin = 2, ClampMax = 4))
	int32 RootLevel = 3;

	/** The finest level follows the radius, so that vertices are never more than 2.4 m apart (11 at 100 km). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Detail")
	bool bLevelFromRadius = true;

	/** The finest level when it is not taken from the radius. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Detail", meta = (ClampMin = 3, ClampMax = 14, EditCondition = "!bLevelFromRadius"))
	int32 MaxLevel = 6;

	/** The finest level in use. */
	UFUNCTION(BlueprintPure, Category = "Planet|Detail")
	int32 GetFinestLevel() const { return FinestLevel; }

	/** A square splits when the viewer is closer than this many times its size. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Detail")
	float SplitDistance = 1.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Materials")
	TObjectPtr<UMaterialInterface> TerrainMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Materials")
	TObjectPtr<UMaterialInterface> OceanMaterial;

	/** Deferred decal for footprints and ruts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Terrain")
	TObjectPtr<UMaterialInterface> MarkMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Vegetation")
	TArray<FPlanetSpecies> Species;

	/** Streaming distance of each vegetation tier, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Vegetation")
	TArray<float> TierRadius = { 6500.f, 17000.f, 70000.f, 3500.f, 15000.f };

	/** Trees stay to this distance on big cells, so forests do not stop where the near trees do, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Vegetation", meta = (ClampMin = "0"))
	float FarTreeRadius = 400000.f;

	/** Share of each tree species carried by the far cells (the near cells leave it to them). 0 turns them off. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Vegetation", meta = (ClampMin = "0", ClampMax = "1"))
	float FarTreeShare = 0.06f;

	/** Rocks and sea grass on the sea floor, sea grass where the water is shallow and warm enough. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Vegetation")
	bool bSeabedLife = true;

	/** Vehicles flatten the plants they drive over and fell the trees they hit fast (G5). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Vegetation")
	bool bVehicleDamage = true;

	/** Herds, flocks, swarms and schools near the viewer, drawn from simple shapes (PlanetFauna). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Vegetation")
	bool bWildlife = true;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Planet|Vegetation")
	TObjectPtr<class UPlanetFaunaComponent> Fauna;

	/** Camps, docks, airstrips and ruins (PlanetSites, B7). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Vegetation")
	bool bPointsOfInterest = true;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Planet|Vegetation")
	TObjectPtr<class UPlanetSitesComponent> Sites;

	/** The other bodies, the sun and the time (PlanetSystemView). Null outside a game. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Planet|System")
	TObjectPtr<class UPlanetSystemComponent> Systems;

	/** Turns this actor into another body of the system, standing at Where; what was parked on the former one is kept for the way back. */
	void Become(const FPlanetShape& World, const FTransform& Where, int32 Number, bool bHome, double Pull);
	/** Every part of the visible ground is there. */
	bool IsCovered() const { return bCovered; }
	/** The planet slides by Offset under a ship that stays where it is (travel at any speed, without leaving the origin). */
	void Slide(const FVector& Offset, const AActor* Ship);
	/** While true the ship holds its own attitude: the planet is not turned back under it. */
	bool bAdrift = false;
	/** Weight on this body, 1 at home. */
	UFUNCTION(BlueprintPure, Category = "Planet|System")
	float GetGravityShare() const { return GravityShare; }
	/** Seed and radius of the planet the game was started on, whatever the body one stands on. */
	int32 GetHomeSeed() const { return bAway ? HomeSeed : Seed; }
	float GetHomeRadius() const { return bAway ? HomeRadius : Radius; }

	/** What carries a body at World, cm above sea level: the ground, or the floor of the cave it is in. */
	double FloorAt(const FVector& World) const;

	/** Middle of the nearest site of a kind ("camp", "dock", "strip", "ruins", "cave") within 40 km of World; X, Y cm along
	 *  and across it. Zero when none. */
	UFUNCTION(BlueprintPure, Category = "Planet|Vegetation")
	FVector SitePoint(FVector World, const FString& Kind, float X, float Y) const;

	/** World position X cm into the nearest cave within 40 km, Height above its floor. Zero when none. */
	UFUNCTION(BlueprintPure, Category = "Planet|Vegetation")
	FVector CavePoint(FVector World, float X, float Height) const;

	/** Middle of the stream of the nearest cave, on the water; zero when it has none. X from the mouth, cm. */
	UFUNCTION(BlueprintPure, Category = "Planet|Vegetation")
	FVector CaveStreamPoint(FVector World, float X) const;

	/** Degrees of drift from the world vertical before the planet is turned back under the player. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|World")
	float RecenterDegrees = 0.6f;

	/** Distance from the world origin beyond which the world is moved back around the player, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|World", meta = (ClampMin = "10000"))
	double RebaseDistance = 200000.0;

	/** Sum of those moves: where the world's starting origin is now. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Planet|World")
	FVector OriginShift = FVector::ZeroVector;

	/** Where the clouds are drawn from: told of every move of the world. */
	TWeakObjectPtr<class UPlanetSky> SkyView;
	/** The middle and high clouds under this weather, seen from Eye (world). */
	void FollowClouds(const PlanetWeather::FState& Weather, const FVector& Eye, float Dt);

	/** Land vehicle (a Chaos wheeled vehicle). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Vehicles")
	TSubclassOf<APawn> CarClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Vehicles")
	TSubclassOf<APawn> SecondCarClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Vehicles")
	TObjectPtr<UStaticMesh> BoatMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Vehicles")
	TObjectPtr<UStaticMesh> PlaneMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Vehicles")
	TObjectPtr<UStaticMesh> HybridMesh;

	/** Mapping contexts added while driving a Chaos vehicle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Vehicles")
	TArray<TObjectPtr<UInputMappingContext>> VehicleInput;

	/** MetaHuman (or any retargeted visual) worn by the player character. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Character")
	TSubclassOf<AActor> CharacterVisual;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Character")
	TObjectPtr<UAnimSequenceBase> SlideAnimation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Character")
	TObjectPtr<UAnimSequenceBase> SwimAnimation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Character")
	TObjectPtr<UAnimSequenceBase> SwimIdleAnimation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Character")
	TObjectPtr<UAnimSequenceBase> ClimbAnimation;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Planet|Animation")
	TObjectPtr<UAnimSequenceBase> SitAnimation;

	/** Driver pelvis in each car, car space. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Vehicles")
	FVector CarSeat = FVector(-5.0, -38.0, 80.0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Planet|Vehicles")
	FVector SecondCarSeat = FVector(-15.0, -38.0, 36.0);

	/** Where the driver sits in this vehicle; false when it has no modelled seat. */
	bool FindSeat(const APawn* Vehicle, FVector& Seat) const;

	/** (Re)creates the vehicles around the spawn point. */
	UFUNCTION(BlueprintCallable, Category = "Planet|Vehicles")
	void SpawnVehicles();

	const TArray<TWeakObjectPtr<APawn>>& GetVehicles() const { return Vehicles; }

	UFUNCTION(BlueprintPure, Category = "Planet|Vehicles")
	TArray<APawn*> GetVehiclePawns() const;

	/** Parks the Chaos cars side by side at this direction of the planet; they appear there once the player is near. */
	UFUNCTION(BlueprintCallable, Category = "Planet")
	void MoveCars(FVector Direction);

	/** Freezes or wakes a parked vehicle; terrain collision only exists near the player. */
	void SetVehicleActive(APawn* Vehicle, bool bDriven);

	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Planet")
	void Regenerate();

	/** Turns the planet around Pivot so that "up" at Pivot becomes the world Z axis. Gravity can then stay default.
	 * A pivot far from the world origin is brought back to it, with everything that lives on the planet. */
	UFUNCTION(BlueprintCallable, Category = "Planet|World")
	void Recenter(const FVector& Pivot);

	/** How many times the planet was turned or the world moved back since the start, and how long the last and the longest took (ms): to measure the hitch. */
	UFUNCTION(BlueprintPure, Category = "Planet|World")
	int32 GetRecenterCount() const { return RecenterCount; }
	UFUNCTION(BlueprintPure, Category = "Planet|World")
	float GetLastRecenterMs() const { return LastRecenterMs; }
	UFUNCTION(BlueprintPure, Category = "Planet|World")
	float GetLongestRecenterMs() const { return LongestRecenterMs; }

	TSharedPtr<PlanetSites::FAtlas> GetAtlas() const { return Atlas; }

	/** One blow of the axe (R146) at what stands or lies within reach ahead: a tree gives way after PlanetGear::Blows, what lies is cut into logs. */
	struct FChop
	{
		bool bHit = false, bFell = false;
		int32 Logs = 0, Left = 0;
		FVector Place = FVector::ZeroVector;
	};
	FChop ChopAt(APawn& Who, const FVector& Ahead, bool bLookOnly = false);
	/** Lightning falls there: the tallest tree within reach takes it and comes down. Its foot and its tip as it stood. */
	bool StruckTree(const FVector& Place, double Within, APawn& Who, FVector& OutFoot, FVector& OutTip);
	/** Height of the bottom of the clouds above the sea, cm. */
	double CloudFloor() const { return LowClouds; }
	double LowClouds = 60000.0;

	/** Actors resting or flying on the planet: they are carried along when it turns. */
	UFUNCTION(BlueprintCallable, Category = "Planet|World")
	void AddRider(AActor* Actor);
	const TArray<TWeakObjectPtr<AActor>>& GetRiders() const { return Riders; }

	/** The weather where the player is, as everything exposed to it feels it; negative forced values are off. */
	PlanetWetness::FExposure Air;
	/** The fires burning now: planet space, and how high in W, 0..1. */
	TArray<FVector4> Hearths;
	/** What they add to the air there, 0..1: all of it at a metre and a half, nothing from four. */
	double WarmthAt(const FVector& World) const;
	float ForcedWater = -1.f;
	float ForcedSnow = -1.f;

	/** Unit direction in planet space of a world position. */
	/** Presses a mark into the snow or sand under World (a footprint, a tyre), long along Heading. */
	UFUNCTION(BlueprintCallable, Category = "Planet|World")
	bool LeaveMark(int32 Source, const FVector& World, const FVector& Heading, float Size, float Spacing);

	UFUNCTION(BlueprintPure, Category = "Planet|World")
	int32 GetMarkCount() const;

	UFUNCTION(BlueprintPure, Category = "Planet|World")
	FVector DirectionAt(const FVector& World) const { return GetActorTransform().InverseTransformPositionNoScale(World).GetSafeNormal(); }

	UFUNCTION(BlueprintPure, Category = "Planet|World")
	FVector UpAt(const FVector& World) const { return (World - GetActorLocation()).GetSafeNormal(); }

	/**
	 * Where the thresholds of the air and of space (PlanetMoves) start: the thresholds were set for 200 m summits, so they rise
	 * with the highest summit of a bigger relief (T178).
	 */
	double SpaceBase() const { return FMath::Max(0.0, Shape.MountainHeight - 20000.0); }

	/** Height of a world position above sea level, cm. */
	UFUNCTION(BlueprintPure, Category = "Planet|World")
	float AltitudeAt(const FVector& World) const { return float((World - GetActorLocation()).Size() - Radius); }

	/** Wave height above sea level over a world position, right now. */
	UFUNCTION(BlueprintPure, Category = "Planet|World")
	float SeaHeightAt(const FVector& World) const;

	/** The rollers near the player, when a strip of shore has its own (PlanetCurl). */
	TWeakObjectPtr<const class UPlanetCurl> NearSurf;

	/** The state of the sea on a shore as its mesh draws it, for a planet direction. False: no roller there. */
	bool SurfAt(const FVector& Dir, struct FPlanetSurfPoint& Out) const;

	/** Sea current at a world position, world space, cm/s. */
	UFUNCTION(BlueprintPure, Category = "Planet|World")
	FVector CurrentAt(const FVector& World) const;

	/** Water surface under World, cm above sea level: that of a course or a lake, else the sea's (0). */
	UFUNCTION(BlueprintPure, Category = "Planet|World")
	float WaterLevelAt(const FVector& World) const { const float Own = float(Shape.WaterLevel(DirectionAt(World))), Sea = SurgeAt(World); return Own > 1.f ? FMath::Max(Own, Sea) : Sea; }

	/** How far a tsunami or a storm lifts the sea there, cm; it draws back before it comes (PlanetSurge). */
	UFUNCTION(BlueprintPure, Category = "Planet|World")
	float SurgeAt(const FVector& World) const;

	/** Roar of a tsunami coming to a place, 0 to 1. */
	UFUNCTION(BlueprintPure, Category = "Planet|World")
	float SurgeRoar(const FVector& World) const;

	/** Air temperature at the water or ground surface under a world position, degrees C. */
	UFUNCTION(BlueprintPure, Category = "Planet|World")
	float TemperatureAt(const FVector& World) const;

	/** Terrain height (cm above sea level) under a world position. */
	UFUNCTION(BlueprintPure, Category = "Planet|World")
	float GroundAt(const FVector& World) const { return float(Shape.Height(DirectionAt(World))); }

	/** World position on the ground (or sea) for a planet space direction. */
	UFUNCTION(BlueprintPure, Category = "Planet|World")
	FVector SurfacePoint(const FVector& Direction, float Above = 0.f) const;

	/** True when this world position is under the sea, waves included. */
	bool IsUnderSea(const FVector& World) const;

	/** Builds, immediately, the finest terrain around a direction (spawn and teleport). */
	void BuildNow(const FVector& Dir);

	const FPlanetShape& GetShape() const { return Shape; }
	/** The world does not move under a body whose hands are on an edge. */
	bool bHoldStill = false;

	UFUNCTION(BlueprintCallable, Category = "Planet")
	FVector GetSpawnLocation(float AboveGround = 120.f) const;

	/** World direction is planet space: feed it to SurfacePoint. Zero if the biome is absent or unknown. */
	UFUNCTION(BlueprintCallable, Category = "Planet")
	FVector FindBiome(const FString& Name) const;

	UFUNCTION(BlueprintCallable, Category = "Planet")
	float GetHeightAt(FVector Direction) const { return float(Shape.Height(Direction.GetSafeNormal())); }

	/** How open the sea is in a direction, 0 (land, shelter) to 1 (above the abysses): sets the swell. */
	UFUNCTION(BlueprintPure, Category = "Planet|World")
	float GetExposureAt(FVector Direction) const { return float(Shape.Exposure(Direction.GetSafeNormal())); }

	/** Water surface in a direction, cm above sea level: a course or a lake, else 0. */
	UFUNCTION(BlueprintPure, Category = "Planet")
	float GetWaterLevelAt(FVector Direction) const { return float(Shape.WaterLevel(Direction.GetSafeNormal())); }

	UFUNCTION(BlueprintPure, Category = "Planet")
	int32 GetInstanceCount() const;

	/** Far trees alive (outside the plant budget). */
	UFUNCTION(BlueprintPure, Category = "Planet")
	int32 GetFarTreeCount() const;

	/** Plants flattened and trees felled by vehicles since the start. */
	UFUNCTION(BlueprintPure, Category = "Planet")
	int32 GetCrushedCount() const { return CrushedCount; }
	UFUNCTION(BlueprintPure, Category = "Planet")
	int32 GetFelledCount() const { return FelledCount; }
	/** Vehicles broken up against trees since the start. */
	UFUNCTION(BlueprintPure, Category = "Planet")
	int32 GetWreckCount() const { return WreckCount; }
	/** What the contact with the trees cost in the last frame, ms. */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	float GetWoodMs() const { return WoodMs; }
	/** Of the vehicle: loss of speed it is taking, over what it stands (1: it breaks up). */
	UFUNCTION(BlueprintPure, Category = "Planet")
	float GetStrain(const APawn* Vehicle) const;
	/** Standing trees around a place: their foot (world); as scale, height, crown radius and height the crown starts at, m. */
	UFUNCTION(BlueprintCallable, Category = "Planet")
	TArray<FTransform> GetTreesNear(FVector World, float Within) const;
	/** Rocks that stand out of the sea around a place: where the mean water meets them (world); as scale, their radius, cm. */
	UFUNCTION(BlueprintCallable, Category = "Planet")
	TArray<FTransform> GetRocksInSea(FVector World, float Within) const;
	/** Ground free ahead of a craft for it to take off or land: X clear length, Y needed, m; X -1: nothing in the way. */
	UFUNCTION(BlueprintCallable, Category = "Planet")
	FVector2D GetStrip(const APlanetCraft* Craft) const;
	/** Casts the foot sweeps of the animation at random within a distance, cm, and counts the invalid hits (T200). For scripts. */
	UFUNCTION(BlueprintCallable, Category = "Planet")
	int32 AuditFootSweeps(FVector World, double Within, int32 Count) const;
	/** World place of the last tree felled (zero if none yet). */
	UFUNCTION(BlueprintPure, Category = "Planet")
	FVector GetLastFelledLocation() const { return Felled.Num() ? GetActorTransform().TransformPositionNoScale(Felled.Last().Stood.GetLocation()) : FVector::ZeroVector; }
	UFUNCTION(BlueprintPure, Category = "Planet")
	int32 GetBrokenCount() const { return BrokenCount; }
	/** World position of the last rock broken (zero if none yet). */
	UFUNCTION(BlueprintPure, Category = "Planet")
	FVector GetLastBreakLocation() const { return BrokenCount > 0 ? GetActorTransform().TransformPositionNoScale(LastBreak) : FVector::ZeroVector; }

	/** Terrain squares alive (built or building), and how many of them are on screen. */
	UFUNCTION(BlueprintPure, Category = "Planet|Detail")
	int32 GetTileCount() const { return Chunks.Num(); }

	UFUNCTION(BlueprintPure, Category = "Planet|Detail")
	int32 GetVisibleTileCount() const;

	/** For measurements: the ground is made as if the eye stood there (world space), the picture staying where it is. A change in it is then a jump
	 *  between two finenesses and nothing else (T318). bOn false: back to the eye. */
	UFUNCTION(BlueprintCallable, Category = "Planet|Detail")
	void SetDetailEye(FVector World, bool bOn);

	/** For measurements: the plants of a tier stop at that share of their distance (T320). Below 0, every tier. */
	UFUNCTION(BlueprintCallable, Category = "Planet|Detail")
	void SetPlantReach(int32 Tier, float Share);

	/** Updates since the start: the frame numbers of planet.Journal. */
	UFUNCTION(BlueprintPure, Category = "Planet|Detail")
	int32 GetUpdateCount() const { return int32(Frame); }

	/** Level of the square shown nearest to a direction (finest is MaxLevel), -1 when none is shown yet. */
	UFUNCTION(BlueprintPure, Category = "Planet|Detail")
	int32 GetTileLevelAt(FVector Direction) const;

	/** 1 = full detail; lower when the frame budget is exceeded. */
	UFUNCTION(BlueprintPure, Category = "Planet|Detail")
	float GetDetailFactor() const { return float(Governor.Factor); }
	/** What the last frame cost, ms: game thread, render thread, graphics card (what the governor weighs). */
	UFUNCTION(BlueprintPure, Category = "Planet|Detail")
	FVector GetFrameWork() const;
	/** Share of the plants' range kept under the plant budget (1: all). */
	UFUNCTION(BlueprintPure, Category = "Planet|Detail")
	float GetPlantShare() const { return float(Governor.Crowd); }

	UFUNCTION(BlueprintPure, Category = "Planet|Detail")
	int32 GetHiddenByHorizon() const { return HorizonCulled; }

	virtual void Tick(float DeltaSeconds) override;
	virtual bool ShouldTickIfViewportsOnly() const override { return true; }
	virtual void BeginPlay() override;
	void SinkAtmosphereGround();
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void PostRegisterAllComponents() override;
#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& Event) override;
#endif

private:
	/** Level: how far the sea itself is lifted there (SurgeAt). */
	double ShoreLift(const FVector& Dir, double Time, double Level) const;
	/** The vertices of the sea around a place: three of them and their shares. */
	bool SeaCorners(const FVector& Dir, const struct FProcMeshVertex* (&Corner)[3], double (&Share)[3], float& Period) const;
	TOptional<FVector> DetailEye;   // planet space
	struct FChunk
	{
		TFuture<TSharedPtr<FPlanetChunkData>> Pending;
		TWeakObjectPtr<class UPlanetGroundMesh> Mesh;
		bool bBuilt = false;
		bool bVisible = false;
		float RollerHs = 0.f;
		float RollerPeriod = 0.f;
		/** Low land: its sheet of sea only shows in a flood. */
		bool bLow = false;
		uint64 LastUsed = 0;
	};
	/** How far the plants of a tier are drawn, cm, and the same told to one lot of them. */
	double PlantEnd(int32 Tier) const;
	void SetPlantDistance(UHierarchicalInstancedStaticMeshComponent& C, int32 Tier) const;
	TArray<float> PlantReach;

	struct FCell
	{
		TFuture<TSharedPtr<FPlanetScatterData>> Pending;
		TArray<TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent>> Components;
		bool bBuilt = false;
		/** Middle of the cell, planet space. */
		FVector Center = FVector::ZeroVector;
		/** Instance collision bodies exist only next to the player. */
		bool bSolid = false;
		bool bPartly = false;   // some of its components are done, not all
		/** Far trees: counted apart from the plant budget. */
		bool bFar = false;
		/** Woods all around, and how its leaves are drawn now (PlanetQuality::WholeLeaves). */
		bool bDeep = false, bEdge = false, bWhole = false;
		/** Per component: 0 plants a vehicle crushes, 1 trees (PlanetWood), 2 dead wood (it bursts; in a far cell, what is left alone), 3 rocks it may break. */
		TArray<uint8> Kinds;
		/** Per component: the tier of its plants, which says how far they are drawn. */
		TArray<uint8> Tiers;
	};

	/** A tree a vehicle brought down (PlanetWood), planet space. Remembered for the whole game: it stays down when its
	 *  cell is made again; the trunk and the stump are shown near the viewer only. */
	struct FFelled
	{
		int32 World = 0;
		/** Blows since it lies there, and cut up: only the stump is left (R146). */
		int32 Chopped = 0;
		bool bCut = false;
		TWeakObjectPtr<UStaticMesh> Mesh;
		TWeakObjectPtr<UMaterialInterface> Material;
		FTransform Stood;
		FVector Axis = FVector::ForwardVector;
		double Height = 0.0;   // m
		double End = 1.5;      // rad
		PlanetWood::FTopple Fall;
		TWeakObjectPtr<UStaticMeshComponent> Lying, Stump;
		/** What still pushes it down, how high it touches it and how far its front is from its pivot, m. */
		TWeakObjectPtr<APawn> Pusher;
		double At = 0.0, Front = 0.0;
		/** The blow, m/s, seconds since, and where the foot has been dragged to, m. */
		double Blow = 0.0, Since = 0.0, Slid = 0.0;
	};
	TArray<FFelled> Felled;
	/** What a vehicle is going through. */
	struct FContact
	{
		PlanetWood::FStrain Strain;
		/** Its speed once the last tick was over, m/s. */
		double Last = 0.0;
		/** And its place, planet space: put elsewhere at once, it hit nothing. */
		FVector Place = FVector::ZeroVector;
		/** Trees bent out of the way, and for how long they no longer count. */
		TArray<TPair<FVector, double>> Bent;
	};
	TMap<TWeakObjectPtr<APawn>, FContact> Contacts;
	/** A trunk that held, planet space, and the energy already spent on it, J. */
	struct FWound
	{
		int32 World = 0;
		FVector Foot = FVector::ZeroVector;
		double Spent = 0.0;
	};
	TArray<FWound> Wounds;
	double SpentOn(const FVector& Foot) const;
	void Hurt(const FVector& Foot, double Energy);
	/** Stumps and lying trunks burst by a vehicle: they do not come back with their cell. */
	TArray<TPair<int32, FVector>> Burst;
	/** Dead wood ahead of a vehicle: what is left of its speed, m/s. */
	double TouchDeadWood(APawn& Vehicle, const FVector& Lowest, const FVector& Heading, double Speed, double Look);
	void BurstWood(UHierarchicalInstancedStaticMeshComponent& C, int32 Index, const FTransform& World, double Thickness, const FVector& Velocity);
	/** Lengths of trunk laid along Way, thrown a little. */
	void ScatterWood(const FVector& Middle, const FVector& Way, double Length, double Wide, const FVector& Velocity, int32 Seed);
	int32 WreckCount = 0;
	float WoodMs = 0.f;
	/** Trunks and crowns against the vehicles (PlanetFelling.cpp). */
	void UpdateWood(float DeltaSeconds);
	struct FStandingTree
	{
		UHierarchicalInstancedStaticMeshComponent* Component = nullptr;
		int32 Index = 0;
		FTransform Local;     // in its component
		FVector Foot = FVector::ZeroVector;   // world
		PlanetWood::FTree Shape;
	};
	/** Standing trees (or the rocks, Kind 3) whose crown comes within Reach (cm, along the ground) of a place. */
	void ForTrees(const FVector& World, double Reach, TFunctionRef<void(const FStandingTree&)> Visit, int32 Kind = 1) const;
	void TouchWood(APawn& Vehicle, float DeltaSeconds);
	void Fell(UHierarchicalInstancedStaticMeshComponent& C, int32 Index, const FTransform& Local, double Height, const FVector& Velocity, APawn& Pusher, double At, double Front);
	void ShowFelled(FFelled& Tree, bool bShow);
	void HideFelled(const FVector& Centre, TArray<FTransform>& Instances) const;
	int32 CrushedCount = 0;
	int32 FelledCount = 0;
	int32 BrokenCount = 0;
	FVector LastBreak = FVector::ZeroVector;  // planet space
	void UpdateDamage(float DeltaSeconds);
	void BreakRock(UHierarchicalInstancedStaticMeshComponent& C, int32 Index, const FTransform& World, const FVector& Velocity);

	TArray<TWeakObjectPtr<AActor>> Riders;
	TArray<TWeakObjectPtr<APawn>> Vehicles;
	/** A car left far behind is unloaded; this remembers where it stood (planet space). */
	struct FParkedCar
	{
		TSubclassOf<APawn> Class;
		FTransform Local;
		TWeakObjectPtr<APawn> Actor;
		int32 World = 0;
		float Soaked = 0.f;   // seconds it has been in the water
	};
	/** A craft parked on a body one has left (planet space of that body). */
	struct FLeftBehind
	{
		TWeakObjectPtr<AActor> Actor;
		int32 World = 0;
		FTransform Local;
	};
	TArray<FLeftBehind> LeftBehind;
	/** The body of the system this actor stands for, and its ground when it is not the planet of the map. */
	int32 WorldNumber = 0;
	TSharedPtr<const FPlanetShape> Given;
	bool bAway = false;
	int32 HomeSeed = 0;
	float HomeRadius = 0.f;
	float GravityShare = 1.f;
	bool bCovered = false;
	void SetGravity(double Share);
	TArray<FParkedCar> Cars;
	TWeakObjectPtr<APawn> DrivenVehicle;

	FPlanetShape Shape;
	TMap<FPlanetKey, FChunk> Chunks;
	TMap<FPlanetKey, FCell> Cells;
	/** Lowest and highest ground sampled over a square, cm above sea level: the level of detail follows the ground, not the sea. */
	TMap<FPlanetKey, FVector2D> TileGround;
	FVector2D GroundOf(const FPlanetKey& Key);
	uint64 Frame = 0;
	int32 FinestLevel = 6;
	/** The sky as the map made it, kept before the first fit. */
	TOptional<PlanetAir::FAir> MapAir;
	FLinearColor MapRayleigh = FLinearColor::White;
	float MapAbsorption = 1.f;
	/** Sheds detail when frames are too slow (game only). */
	PlanetDetail::FGovernor Governor;
	int32 CountedInstances = 0;
	double CountedMemoryMB = 0.0;
	int32 InFlight = 0;
	/** Spent putting squares up since the last BuildNow began. */
	double UploadSeconds = 0.0;
	int32 HorizonCulled = 0;
	bool bInitialised = false;
	/** The sea skirts are hidden while the eye is under water. */
	bool bEyeUnderSea = false;
	/** The tsunamis of this world and the storms on its coasts. */
	void UpdateSurge(const FVector& Local);
	bool bFlood = false, bSurgeTold = false;
	int64 SurgeSlot = -1;
	/** What a tsunami has wetted: up to that height, cm, and how wet still, 0 to 1. */
	FVector2D SeaWet = FVector2D::ZeroVector;

	/** Surfaces of the courses and lakes (R88): laid once for the whole planet, whatever the terrain detail. */
	TArray<TWeakObjectPtr<UProceduralMeshComponent>> WaterSheets;
	bool bWaterLaid = false;
	/** Sheets being worked out on another thread, then those still to set down: a few per frame. */
	TFuture<TArray<FPlanetSheet>> WaterPending;
	TArray<FPlanetSheet> WaterToLay;
	/** Kept loaded: on a dry moon no sheet uses it, and reading it again on the way home held a frame. */
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> RiverMaterial;
	/** The middle and high clouds; none in the editor nor on a world without air. */
	UPROPERTY(Transient) TObjectPtr<class UPlanetHighClouds> HighClouds;
	/** All at once before the first view, spread over the frames when one arrives from another body. */
	void LayWater(bool bNow);
	void LaySheet(const FPlanetSheet& Sheet);

	void Initialise();
	/** Drops the squares and the plants, keeps the planet: its shape, sites and rivers. */
	void Unload();
	/** Drops everything: another planet comes. */
	void Clear();
	bool GetViewLocation(FVector& Out) const;
	void UpdateTerrain(const FVector& LocalView);
	/** How much detail the viewer needs of a square. */
	FPlanetCover::EWant Want(const FPlanetKey& Key, const FVector& LocalView, FPlanetCover::ENow Now);
	/** planet.Journal: what came and went on the ground, frame by frame, to set beside a film (flight_film.sh). */
	void Note(const TCHAR* What, const FPlanetKey& Key);
	void KeepJournal();
	TArray<FString> Journal;
	/** Speed of the viewer in planet space, smoothed: the squares ahead must not change with every uneven frame. */
	FVector Pace = FVector::ZeroVector;
	/** Moves the vertices of the squares that are morphing from their parent's shape. */
	/** Distance to a square, as a share of that at which it splits. */
	double AwayFrom(const FPlanetKey& Key, const FVector& LocalView);
	FPlanetBlend Blend;
	/** The ground is made at once, the game waiting (BuildNow): nothing to blend. */
	bool bStandsStill = false;
	/** Where the viewer will be in a moment, planet space: the squares on the way are made before he gets there. */
	FVector AheadView = FVector::ZeroVector;
	FVector LastView = FVector::ZeroVector;
	bool bHasLastView = false;
	/** Builds allowed at once: more while the viewer moves fast. */
	int32 BuildSlots = 24;
	/** Squares put up per frame. */
	int32 UploadSlots = 12;
	void Request(const FPlanetKey& Key);
	void Upload(const FPlanetKey& Key, FChunk& Chunk, const TSharedPtr<FPlanetChunkData>& Data);
	void UpdateScatter(const FVector& LocalView);
	/** Leaves whole in the depths of the woods while the eye is under the crowns, cut out again as it rises: a few plants a frame. */
	void DressWoods(const FVector& View);
	bool bUnderCrowns = true;
	/** The eye is among the trees: from there the edge of the woods is seen through the trunks, not on the sky. */
	bool bAmongTrees = false;
	double AmongTreesAt = 0.0;
	bool IsDrawnWhole(bool bDeep, bool bEdge) const { return bUnderCrowns && (bDeep || (bEdge && bAmongTrees)); }
	void UploadCell(FCell& Cell, const FPlanetScatterData& Data);
	UPROPERTY(Transient)
	TObjectPtr<class UMaterialInstanceDynamic> BareRock;
	/** The ground of the world one is on: its own pictures where nothing grows (T267). */
	UMaterialInterface* GroundMaterial();
	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<UMaterialInterface>> BareGrounds;
	/** What the stones are made of on the worlds where nothing grows; null elsewhere. */
	UMaterialInterface* BarrenRock();
	TSharedPtr<PlanetSites::FAtlas> Atlas;
	void DestroyCell(FCell& Cell);
	/** False when Deadline (seconds) came first: call again. */
	bool SetCellSolid(FCell& Cell, bool bSolid, double Deadline);
	/** Above this height over the ground, cm, trunks and rocks are not solid: nothing can touch them. */
	static constexpr double SolidHeight = 8000.0;
	void AttachExplorer();
	void RecenterOnPlayer();
	int32 RecenterCount = 0;
	float LastRecenterMs = 0.f;
	float LongestRecenterMs = 0.f;
	/** Brings the camera arms of an actor along: what they trail behind and where they look are part of the world too. */
	static void CarryArms(AActor* Actor, TFunctionRef<FVector(const FVector&)> Carry, const FQuat& Turn);
	double RebaseLimit() const;
	void UpdateVehicles(const FVector& PlayerLocation);
	/** Water deep enough lifts the cars and takes them along: rivers, lakes, the sea, a flood (R155). */
	void FloatCars(float Dt);
	APawn* SpawnCar(FParkedCar& Car);

	FPlanetTrails Trails;
	/** One decal per trail slot, created on demand. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<class UDecalComponent>> MarkDecals;
};
