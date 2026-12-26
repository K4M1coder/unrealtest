#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "PlanetHandling.h"
#include "PlanetWaves.h"
#include "PlanetCraft.generated.h"

class AProceduralPlanet;
class UCameraComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USpotLightComponent;
class USpringArmComponent;
class UStaticMesh;
class UStaticMeshComponent;
enum class EPlanetWay : uint8;

UENUM(BlueprintType)
enum class EPlanetCraftKind : uint8
{
	Boat,
	Plane,
	/** Hovers over land and water, and takes off vertically. */
	Hybrid,
	Bicycle,
	Motorbike,
	/** The ordinary one; the buggy and the sports car are Chaos vehicles. */
	Car,
	Helicopter,
	Submarine
};

/**
 * Sea, air and hybrid vehicles. Arcade handling: the craft steers its own velocity,
 * the physics engine only resolves collisions. Parked craft do not simulate.
 */
UCLASS()
class UNREALMCPTEST_API APlanetCraft : public APawn
{
	GENERATED_BODY()

public:
	APlanetCraft();

	/** Must be called right after spawning. */
	void Setup(AProceduralPlanet* InPlanet, EPlanetCraftKind InKind, UStaticMesh* Mesh, float Scale);

	/** Puts the craft at rest on the ground or the water, level with the local surface. */
	UFUNCTION(BlueprintCallable, Category = "Planet")
	void Park();

	UFUNCTION(BlueprintCallable, Category = "Planet")
	void SetDriven(bool bDriven);

	UFUNCTION(BlueprintPure, Category = "Planet")
	bool IsAirborne() const { return bFlying || bAloft; }
	/** The ship on six axes; false: on its downward engines (VTOL). */
	UFUNCTION(BlueprintPure, Category = "Planet")
	bool IsSixAxis() const { return Kind == EPlanetCraftKind::Hybrid && (bFlying || bCosmic); }

	/** An outlet of the ship: where the jet leaves it and which way (world), how strong, 0..1, and how much of it is afterburner. */
	struct FJet { FVector Place, Way; double Power = 0.0, After = 0.0; };
	void GetJets(TArray<FJet>& Out) const;
	/** Power of each jet: two engines, tail nozzle, four under the belly; then the afterburner. */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	TArray<float> GetBurn() const;

	/** Branches and trunks (AProceduralPlanet::TouchWood): it keeps this share of its speed and is thrown off its line, rad/s. */
	void Hinder(double Kept, double Yaw, double Roll);
	/** Speed something solid took from it since last asked, m/s: what it asked for against what physics left it. Its own brakes do not count. */
	double TakeBlow() { const double Was = Blow; Blow = 0.0; return Was; }
	/** Broken up: falls under its weight, smokes, comes to rest. Climbing back in once it lies still puts it right. */
	void Wreck();
	UFUNCTION(BlueprintPure, Category = "Planet")
	bool IsWrecked() const { return bWrecked; }
	/** Still tumbling: nobody gets in. */
	bool IsTumbling() const { return bWrecked && !bAtRest; }
	/** Under way at once, this fast along its nose, cm/s (tests in the running game). */
	UFUNCTION(BlueprintCallable, Category = "Planet|Test")
	void Launch(FVector Place, FRotator Stance, float Along, bool bInAir);
	/** Seconds since it broke up. */
	double GetWreckAge() const { return WreckAge; }

	/** Where the pelvis of the driver rests, from the pivot; false: nobody is seen in it. */
	bool FindSeat(FVector& Seat) const;
	/** From outside, or from the eyes of the driver. */
	UFUNCTION(BlueprintCallable, Category = "Planet")
	void SetInside(bool bNewInside);

	/** How far the camera trails the craft (world, cm): from its speed, so that frames of uneven length do not shake the picture. */
	static FVector Trail(const FVector& Offset, const FVector& Velocity, double Dt);
	/** That lag as the picture can bear it, in the frame of the view (X into the picture) and against the length of the arm: up to twice
	 *  as far behind, hardly closer, and hardly to the side, so that a climb at 160 m/s keeps the craft in the picture (R116). */
	static FVector Framed(const FVector& Lag, const FQuat& View, double Arm);
	/** Angle of one of the turning parts, rad (the cranks of the bicycle). */
	double GetPartAngle(int32 Part) const { return PartAngles.IsValidIndex(Part) ? PartAngles[Part] : 0.0; }
	/** Where a point of the machine at rest is now, carried by what the left (0) or right (1) hand holds. */
	FVector Held(int32 Hand, const FVector& Place) const;
	/** 1: stopped on two wheels, a foot on the ground. */
	double GetFootDown() const { return FootDown; }

	/** The controls as they really act, for the moving parts: steer, pitch, roll, yaw, throttle, lift, flaps, gear, tilt, stand, door. */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	TArray<float> GetControls() const;
	/** How far each part stands from its rest, degrees (measurements). */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	TArray<float> GetPartTurns() const;
	/** Along the nose, to the right, up, cm/s; then yaw, deg/s, and pitch and roll, deg (measurements). */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	TArray<float> GetMotion() const;
	UFUNCTION(BlueprintCallable, Category = "Planet")
	void SetLights(bool bOn);
	UFUNCTION(BlueprintPure, Category = "Planet")
	bool HasLights() const { return bLights; }
	/** Opens for someone who gets in or out, closes by itself. */
	void OpenDoor() { DoorTime = 1.1; }
	bool IsInside() const { return bInside; }
	/** Its instruments, there once it has been seen from inside; null for the ship. */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	class UPlanetDashView* GetDash() const { return Dash; }
	/** Buttons and hologram of the ship, there once it has been seen from inside; null for the others. */
	UFUNCTION(BlueprintPure, Category = "Planet")
	class UPlanetCockpitView* GetCockpit() const { return Cockpit; }
	/** As the key that changes the way it flies. */
	void AskMode() { bModeAsked = true; }
	/** Turn about the vertical, rad/s, positive to the right. */
	double GetYawRate() const;

	/** Distance from the pivot down to the lowest point of the mesh, cm. */
	double GetKeel() const { return Keel; }
	/** Share of the ship under water, 0..1. */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	float GetWet() const { return float(Wet); }

	UPROPERTY(BlueprintReadOnly, Category = "Planet")
	EPlanetCraftKind Kind = EPlanetCraftKind::Boat;

	virtual void Tick(float DeltaSeconds) override;
	virtual FVector GetVelocity() const override;

	/** Travelling between worlds: the ship stays where it is in the engine's world and the planets slide past it. */
	UFUNCTION(BlueprintPure, Category = "Planet")
	bool IsCosmic() const { return bCosmic; }
	/** How it is steered now: which preset the devices follow. */
	EPlanetWay GetWay() const;
	bool IsRoadCraft() const { return Kind == EPlanetCraftKind::Bicycle || Kind == EPlanetCraftKind::Motorbike || Kind == EPlanetCraftKind::Car; }
	void SetCosmicVelocity(const FVector& World);
	/** Back to the hover flight where it is: the vertical of the body of reference becomes that of the world again. */
	void LeaveCosmic();

	/** Flies by itself to a body of the system (its number), takes off if need be, stops above its ground. -1 hands it back. */
	UFUNCTION(BlueprintCallable, Category = "Planet")
	void SetCourse(int32 Body);
	UFUNCTION(BlueprintPure, Category = "Planet")
	int32 GetCourse() const { return Course; }

	/** Seconds before the plane's next burst of speed is ready. */
	UFUNCTION(BlueprintPure, Category = "Planet")
	float GetBurstCooldown() const { return float(BurstCooldown); }

private:
	/** Aerobatic flight of the plane: pitch and roll turn the plane about its own axes (loops, rolls), the
	 *  banked wings turn it, a burst of speed on demand; on the ground it taxis level. */
	void TickPlane(const struct FPlanetIntent& In, class APlayerController* PC, float Dt);
	/** Bicycle, motorbike, car: rolls on the ground, leans in the turns, falls when there is none. */
	void TickRoad(const struct FPlanetIntent& In, class APlayerController* PC, float Dt);
	/** The ship on six axes, in the air: every way and every turn by itself, no levelling. */
	void TickSix(const struct FPlanetIntent& In, class APlayerController* PC, float Dt);
	/** Attitude asked of the ship: pad and keys, plus the mouse. */
	FVector ShipTurn(const struct FPlanetIntent& In, class APlayerController* PC, float Dt);
	void BuildJets();
	void TickJets(float Dt);
	/** Wheels and propellers. */
	void TurnParts(float Dt);
	/** The ship between worlds: turns freely, as fast as the room around allows (PlanetNav). */
	void TickCosmic(const struct FPlanetIntent& In, class APlayerController* PC, float Dt);
	/** Camera: orbits with the mouse; otherwise follows the craft, behind it (Chase: all its rotations, for loops).
	 *  Held: mouse and right stick fly the ship, the camera stays behind it, unless the right mouse button is down. */
	void TickCamera(APlayerController* PC, const FVector& Heading, float Dt, bool bChase, bool bHeld = false);

	UPROPERTY(VisibleAnywhere, Category = "Planet")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category = "Planet")
	TObjectPtr<USpringArmComponent> Boom;

	UPROPERTY(VisibleAnywhere, Category = "Planet")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY()
	TObjectPtr<AProceduralPlanet> Planet;

	/** The parts of the fleet's machine that turn, as PlanetFleet lists them. */
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;
	TArray<double> PartAngles;
	/** How far each wheel is pushed up by the ground, cm. */
	TArray<double> PartLifts;
	UPROPERTY()
	TObjectPtr<USpotLightComponent> Lamp;
	bool bLights = false;
	PlanetHandling::FControls Controls;
	/** Way of the boat, the helicopter, the submarine and the hybrid, in their own frame. */
	PlanetHandling::FMotion Motion;
	/** Turn rates of the ship about its own axes, rad/s (PlanetHandling::Spin), and the stick its mouse pushes. */
	FVector Rates = FVector::ZeroVector;
	FVector2D MouseStick = FVector2D::ZeroVector;
	PlanetHandling::FBurn Burning;
	bool bBoosting = false, bAloft = false;
	/** The ship in the water (R142): share of the hull under it, and what it stirs up. */
	void Bubble(float Dt);
	/** The swell under the hull. */
	PlanetWaves::FRide Ride;
	double Wet = 0.0, WetBefore = 0.0, SplashFor = 0.0, SplashHard = 0.0;
	bool bLitBelow = false;
	UPROPERTY(Transient)
	TObjectPtr<class UNiagaraComponent> Foam;
	UPROPERTY(Transient)
	TObjectPtr<class UNiagaraComponent> Splash;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Jets;
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> JetSkins;
	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> JetLights;
	double Tank = 0.0, DoorTime = 0.0, FootDown = 0.0, Slide = 0.0, Nose = 0.0;
	bool bPedals = false;
	double Yawing = 0.0, Steering = 0.0, Engine = 0.0;
	bool bInside = false, bModeAsked = false;
	/** Where the head is turned, in the frame of the cabin: nothing in it slides when the machine turns. */
	FRotator Head = FRotator(-16.0, 0.0, 0.0);
	UPROPERTY(Transient)
	TObjectPtr<class UPlanetCockpitView> Cockpit;
	UPROPERTY(Transient)
	TObjectPtr<class UPlanetDashView> Dash;
	/** What the instruments read. */
	void TickDash(float Dt);
	double DashHeight = 0.0, DashClimb = 0.0;
	float Arm = 600.f;
	/** How far the camera would trail if the picture had no edges. */
	FVector Lag = FVector::ZeroVector;
	/** What the camera looks at, over the pivot. */
	double Middle = 0.0;

	bool bWrecked = false, bAtRest = false;
	double WreckAge = 0.0;
	/** Speed it left the last tick with, cm/s. */
	double Ordered = 0.0, Blow = 0.0;
	/** Thrown off its line by branches: yaw to the right and roll to the right, rad/s, fading. */
	double UpsetYaw = 0.0, UpsetRoll = 0.0;
	FVector Upset(const FVector& Up) const { return Up * UpsetYaw - GetActorForwardVector() * UpsetRoll; }
	void TickWreck(float Dt);
	/** Nobody aboard: on the water it goes with the swell; a flood lifts and carries off whatever stands on the shore. */
	void TickMoored(float Dt);
	/** Left at the surface or on the ground, not under water. */
	bool bMoored = false;
	double MooredUp = 0.0;
	/** Where the water left it, planet space: moved from there by anything else, it stays as it was put. */
	FVector MooredAt = FVector::ZeroVector;

	bool bDriven = false;
	bool bFlying = false;
	double Speed = 0.0;
	double Bank = 0.0;
	double Climb = 0.0;
	double BurstCooldown = 0.0;
	bool bCosmic = false;
	int32 Course = INDEX_NONE;
	/** Where it goes between worlds, world space, seen from the body of reference. */
	FVector Drift = FVector::ZeroVector;
	/** 1 just after a burst, fades to 0: widens the view. */
	double Burst = 0.0;
	bool bBoostHeld = false;
	/** A full roll under way, degrees still to turn (sign: side). */
	double RollLeft = 0.0;
	int32 SteerSide = 0;
	int32 LastTapSide = 0;
	double LastTapTime = -10.0;
	/** Seconds since the mouse last moved the camera: the chase camera waits before taking over again. */
	double FreeLook = 10.0;
	/** Distance from the pivot down to the lowest point of the mesh. */
	double Keel = 50.0;
};
