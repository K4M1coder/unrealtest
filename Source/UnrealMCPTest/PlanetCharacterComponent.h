#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlanetHud.h"
#include "PlanetReadout.h"
#include "PlanetInput.h"
#include "PlanetMenu.h"
#include "PlanetMapView.h"
#include "PlanetMotes.h"
#include "PlanetRider.h"
#include "PlanetRipples.h"
#include "PlanetParting.h"
#include "PlanetParachute.h"
#include "PlanetHolds.h"
#include "PlanetPass.h"
#include "PlanetSwim.h"
#include "PlanetWaves.h"
#include "PlanetCharacterComponent.generated.h"

class AProceduralPlanet;
namespace PlanetHair { enum class EMedium : uint8; }
class ACharacter;
class APawn;
class APlayerController;
class UAnimMontage;
class UAnimSequenceBase;
class UCameraComponent;
class UInputMappingContext;
class UPostProcessComponent;

UENUM(BlueprintType)
enum class EPlanetAction : uint8
{
	None,
	Slide,
	Swim,
	Climb,
	Ragdoll,
	Driving,
	/** Weightless or falling from space in the suit. */
	Space,
	/** Under the wing, open or opening (R152). */
	Parachute,
	/** Getting over an obstacle (FPlanetPass). */
	Pass
};

/**
 * Adds to the single player character everything a planet needs: slide, swim and dive, climb,
 * wall bounce, space walk, ragdoll, boarding vehicles, orbit view and the HUD. Walking, running, crouching,
 * jumping and traversal stay in the character itself.
 */
UCLASS()
class UNREALMCPTEST_API UPlanetCharacterComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPlanetCharacterComponent();

	UPROPERTY(BlueprintReadOnly, Category = "Planet")
	TObjectPtr<AProceduralPlanet> Planet;

	UPROPERTY(BlueprintReadOnly, Category = "Planet")
	EPlanetAction Action = EPlanetAction::None;

	FString StripText;
	double StripTime = 0.0;

	UFUNCTION(BlueprintCallable, Category = "Planet")
	void Respawn();

	UFUNCTION(BlueprintCallable, Category = "Planet")
	void TeleportToDirection(FVector Direction);

	/** Goes to a named place (AProceduralPlanet::FindBiome), facing the waterfall when it is one. */
	void Visit(const FString& Place);

	/** A button of the cockpit (PlanetCockpit::EButton); true: it asks to get out. */
	UFUNCTION(BlueprintCallable, Category = "Planet|Test")
	bool PushButton(int32 Button);

	UFUNCTION(BlueprintCallable, Category = "Planet")
	bool EnterVehicle(APawn* Vehicle);

	/** Walks to the door first, then gets in (T060); at once when there is no ground to walk on. */
	UFUNCTION(BlueprintCallable, Category = "Planet")
	void Board(APawn* Vehicle);

	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	bool IsBoarding() const { return Boarding.IsValid() || StepTime < StepLength; }

	UFUNCTION(BlueprintCallable, Category = "Planet")
	void ExitVehicle();

	UFUNCTION(BlueprintCallable, Category = "Planet")
	void ToggleRagdoll();

	/** The vehicle broke up: out of it, limp, with this speed. */
	void ThrowOut(const FVector& Velocity);

	/** What the screen says of the ground ahead to take off or land; empty when it does not matter. */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	FString GetStripText() const { return StripText; }

	/** In the air: pulls the parachute out, or stows it. False: on the ground, too low, or no air to fill it. */
	UFUNCTION(BlueprintCallable, Category = "Planet")
	bool ToggleParachute();
	/** How open it is 0..1, how fast one falls in m/s, weights felt in the harness. */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	FVector GetParachute() const { return FVector(Chute.Open, -Chute.Velocity.Z / 100.0, Chute.Load); }

	UFUNCTION(BlueprintCallable, Category = "Planet")
	bool StartSlide();

	UFUNCTION(BlueprintCallable, Category = "Planet")
	void SetOrbitView(bool bOrbit);

	/** Puts the character at an altitude above where it stands (tests and fast travel). */
	UFUNCTION(BlueprintCallable, Category = "Planet")
	void LiftTo(float Altitude);

	UFUNCTION(BlueprintPure, Category = "Planet")
	float GetBreath() const { return float(Breath); }

	UFUNCTION(BlueprintPure, Category = "Planet")
	bool IsUnderwater() const { return bUnderwater; }

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	/** On non QWERTY keyboards, swaps the mapping contexts for copies bound to the same key places. */
	void AdaptInputToKeyboard(APlayerController* PC);

	UPROPERTY()
	TObjectPtr<UInputMappingContext> FootInput;
	UPROPERTY()
	TMap<TObjectPtr<UInputMappingContext>, TObjectPtr<UInputMappingContext>> LocalInput;
	uint64 KeyboardLayout = 0;

	/** Handbrake drift: the handbraked wheels lose grip so the rear steps out. */
	void UpdateDrift(bool bHandbrake, float Dt);
	double RearGrip = 1.0;

	/** Footprints, slide and tyre marks. */
	void LeaveMarks();
	bool bFootDown[2] = { false, false };

	/** Long simulated hair on the visible character, blown by the wind and the run. */
	void UpdateHair();
	/** Air, water, vacuum or cabin around the character. */
	PlanetHair::EMedium Medium() const;
	/** The wind that reaches the player: none in the depths of a cave. */
	FVector WindHere() const;
	void UpdateAmbience(const FVector& Eye, bool bEyeUnder, const APlayerController* PC);
	UPROPERTY()
	TObjectPtr<class UPlanetAmbience> Ambience;
	/** Rings the star, planet or moon one looks at, with its name beside it (R125). */
	void MarkSky(APlayerController* PC, const APlanetCraft* Ship, float Dt);
	PlanetHudModel::FMark Mark;
	FVector2D MarkAt = FVector2D::ZeroVector;
	void UpdateMotes(const FVector& Eye, uint8 Biome, bool bInAir, float HeightAboveGround, float Rain, float Snow, float Depth);
	UPROPERTY()
	TObjectPtr<class UPlanetSky> Sky;
	UPROPERTY()
	TObjectPtr<class UInstancedStaticMeshComponent> Motes;
	UPROPERTY()
	TObjectPtr<class UPlanetDrift> Drift;
	/** The breaking crests near the eye (PlanetCurl). */
	UPROPERTY(Transient)
	TObjectPtr<class UPlanetCurl> Curl;
	/** The rogue waves of the open sea. */
	UPROPERTY(Transient)
	TObjectPtr<class UPlanetGiants> Giants;
	/** Wheel and dials of an open car that came without. */
	UPROPERTY(Transient)
	TObjectPtr<class UPlanetDashView> CarDash;
	void TickCarDash(float Dt);
	UPROPERTY()
	TObjectPtr<class UMaterialInstanceDynamic> MoteMaterial;
	PlanetMotes::FSkyline Skyline;
	FVector SkylineEye = FVector(1.0e30);
	UPROPERTY()
	TObjectPtr<class UPlanetFalling> Precipitation;
	/** How far the wind has carried them so far, cm, and where each was last seen. */
	FVector MotesCarried = FVector::ZeroVector;
	TArray<FVector> MotesWere;
	TWeakObjectPtr<class UGroomComponent> Hair;
	UPROPERTY()
	TObjectPtr<class UPlanetOutfitComponent> Outfit;
	/** Axe, bow, rod, torch and fires (R146, R147). */
	UPROPERTY()
	TObjectPtr<class UPlanetGearComponent> Gear;
	void UseGear(const APlayerController* PC, const FPlanetIntent& In, float Dt);

	/** Feeds the vegetation materials: wind, gust fronts and who is pushing through the plants. */
	void UpdateWind(float Dt);
	/** Rings on the water around every body that crosses its surface near the viewer. */
	void UpdateRipples();
	/** The plants give way to the player and to the vehicles near them. */
	void UpdateParting();
	/** Carried by the body, as opposed to what only belongs to it and hangs in the world: rain, snow, clouds, a parachute (T302). */
public:
	static bool IsWorn(const class UPrimitiveComponent& Part, const class USceneComponent* Body);
private:
	/** A wall at the back can push the camera into the head: the body then leaves its own view, its shadow stays. */
	void ClearView(const class APlayerController* PC);
	TArray<TWeakObjectPtr<UPrimitiveComponent>> OutOfView;
	bool bTightView = false;
	/** Hands and feet on the controls of the machine, and the way in and out of it. */
	void PoseRider(float Dt);
	PlanetRider::FGlide Glide;
	/** On the way to its door, on foot. */
	TWeakObjectPtr<APawn> Boarding;
	double BoardTime = 0.0, BoardStuck = 0.0;
	void UpdateBoarding(const FPlanetIntent& In, float Dt);
	/** Getting in or out: the ground end of the passage, told from the machine. */
	TWeakObjectPtr<APawn> StepAt;
	PlanetRider::FStance StepStand;
	PlanetRider::FWayIn StepWay;
	double StepTime = 0.0, StepLength = 0.0;
	bool bStepOut = false;
	/** Where to stand to get in, in the world; false: no seat, or no ground there. */
	bool Doorstep(const APawn* Target, PlanetRider::FWayIn& Way, FVector& Place) const;
	PlanetRider::FHold HoldOn(const APawn* Machine, const FVector& Seat) const;
	/** What the body collided with before it left a seat: restored once it is clear of the machine. */
	TOptional<ECollisionEnabled::Type> BodyCollision;
	void RestoreBody();
	/** The capsule follows the body that rolls. */
	void UpdateRagdoll();
	/** Puts the body back on the capsule, on the ground where it came to rest. */
	void StandUp();
	/** The view while the body lies there, and where it is from the hips. */
	UPROPERTY()
	TObjectPtr<class ACameraActor> FallView;
	FVector FallEye = FVector::ZeroVector;
	double RiderWeight = 0.0, RiderGrip = 0.0;
	PlanetRider::FPose RiderPose;
	FPlanetRipples Ripples;
	FPlanetWake Wake;
	TWeakObjectPtr<AActor> WakeOf;
	/** The line left on the water by the craft at the controls. */
	void UpdateWake();
	FPlanetParting Parting;
	UPROPERTY()
	TObjectPtr<class UMaterialParameterCollection> WindParameters;
	double GustTravel = 0.0;
	/** The wind of now, gusts and storm included, cm/s. */
	FVector AirWind = FVector::ZeroVector;
	UPROPERTY()
	TObjectPtr<class UPlanetStorm> Storms;

	UPROPERTY()
	TObjectPtr<APawn> Vehicle;

	UPROPERTY()
	TObjectPtr<UCameraComponent> OrbitCamera;

	UPROPERTY()
	TObjectPtr<UAnimMontage> ActionMontage;

	bool bOrbit = false;
	bool bPlaced = false;
	double ActionTime = 0.0;
	FVector OrbitDir = FVector(0.0, -0.9, 0.35);
	double OrbitDistance = 0.0;
	double FallSpeed = 0.0;
	/** The swell under a swimmer. */
	PlanetWaves::FRide Ride;
	FVector LastCarried = FVector::ZeroVector;
	/** Under water because the player wanted it. */
	bool bWentDown = false;
	float DefaultFriction = 8.f;
	float DefaultBraking = 2000.f;
	FVector WallNormal = FVector::ZeroVector;

	UPROPERTY()
	TObjectPtr<UPostProcessComponent> Underwater;

	UPROPERTY()
	TObjectPtr<class UMaterialInstanceDynamic> WaterView;

	FPlanetHud Hud;
	PlanetHudModel::FGauge AirGauge, ThrustGauge;
	/** Share of the suit's thrusters in use this frame. */
	float SuitThrust = 0.f;
	FPlanetMenu Menu;
	bool bMenuConsidered = false;
	FPlanetMapView Map;
	/** The place marked on the map, and the world it is on. */
	TOptional<PlanetMap::FPoint> Goal;
	int32 GoalWorld = 0;

public:
	/** Opens the map this wide, km (0: as it was left), or closes it (R144). */
	UFUNCTION(BlueprintCallable, Category = "Planet")
	void ShowMap(bool bShow, float WidthKm = 0.f);
	/** Marks a planet-space direction, as a click on the map does. */
	UFUNCTION(BlueprintCallable, Category = "Planet|Test")
	void MarkPlace(FVector Direction, const FString& Name);
	void SubmitMenu(const FString& Seed) { Menu.Submit(Seed); }
	/** Opens the menu if need be, on a page (console: planet.MenuPage options). */
	void ShowMenu(EPlanetPage Page);

private:
	bool bUnderwater = false;
	double Breath = 1.0;
	PlanetSwim::FState Stroke;
	FVector StrokeHeading = FVector::ForwardVector;
	bool bTilted = false;
	double LastBounce = -10.0;
	FVector BounceWay = FVector::ForwardVector;
	/** How the character turned before the kick: to the view, to its way. */
	TOptional<TPair<bool, bool>> TurnedBy;
	void TurnFromWall(float Dt);
	/** How much the body is kept on the capsule (UPlanetSwimPose::Upright). */
	double Upright = 0.0;
	double JumpHeld = 0.0;
	FPlanetPass Pass;
	FPlanetHolds Holds;
	double HoldWeight = 0.0;
	/** Starts getting over what is ahead, if it is of a size to be. */
	bool TryPass(const FPlanetIntent& In);
	float DefaultGravity = 1.f;

	ACharacter* GetCharacter() const;
	APlayerController* GetPlayer() const;
	APawn* NearestVehicle() const;
	void PlayAction(UAnimSequenceBase* Animation, float Rate, float BlendIn = 0.2f);
	void StopAction(float BlendOut = 0.25f);
	void CallEvent(FName Name) const;
	void EndSlide();
	void UpdateSlide(const FPlanetIntent& In, float Dt);
	void UpdateSwim(const FPlanetIntent& In, const APlayerController* PC, float Dt);
	/** Turns the body as it swims, and brings it back upright once out of the water. */
	void PoseSwimmer(float Dt);
	void UpdateSpace(const FPlanetIntent& In, const APlayerController* PC, float Dt);
	PlanetParachute::FState Chute;
	UPROPERTY()
	TObjectPtr<class UPlanetParachute> Wing;
	FVector ChuteUp = FVector::UpVector;
	/** Density of the air there over that of the ground of home, 0..1. */
	double AirAt(const FVector& World) const;
	double OverGround(const FVector& World) const;
	void UpdateParachute(const FPlanetIntent& In, float Dt);
	/** Lets go of the wing: bDown, it lies down beside; otherwise it is gone. */
	void LeaveParachute(bool bDown);
	bool TryWallBounce(const FPlanetIntent& In);
	bool FindWall(FHitResult& Hit, double HeightOffset) const;
	void UpdateClimb(const FPlanetIntent& In, float Dt);
	void UpdateOrbit(APlayerController* PC, float Dt);
	/** Sets the ship on the world in front of the view, or takes the controls back. */
	/** To what the eyes are on, or to what the nose of the ship points at. */
	void TakeCourse(APlayerController* PC, bool bAlongNose = false);
	/** Buttons of the ship, seen from inside; true: the pilot asked to get out. */
	bool UseCockpit(APlayerController* PC, const FPlanetIntent& In);
	/** Gives a joystick to a Chaos car, which only knows its own Enhanced Input actions. */
	void SteerCar(APlayerController* PC);
	void UpdateHud(APlayerController* PC);
	PlanetReadout::FRate FrameRate;
	void OpenMenu(APlayerController* PC, EPlanetPage Home);
	/** Rebuilds the planet from Seed and puts the player back at the start. */
	void NewPlanet(int32 Seed, int32 RadiusKm = 0);
};
