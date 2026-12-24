#include "Misc/AutomationTest.h"
#include "PlanetVehicleFx.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Actor.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace PlanetVehicleFx;

namespace
{
	FDrive Driving(EVehicle Vehicle, EGround Ground, double Speed, bool bTouching = true)
	{
		FDrive Drive;
		Drive.Vehicle = Vehicle;
		Drive.Ground = Ground;
		Drive.Speed = Speed;
		Drive.bTouching = bTouching;
		Drive.ClearanceCm = bTouching ? 0.0 : 5000.0;
		Drive.bDriven = true;
		return Drive;
	}

	/** Everything that comes off the ground or the water. */
	float Lifted(const FEmission& E) { return E.Dust + E.Mud + E.Powder + E.Splash + E.Wake + E.Spray + E.Mist; }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetVehicleGroundTest, "CodexMCPTest.VehicleFx.OneGroundAtATime",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetVehicleGroundTest::RunTest(const FString&)
{
	const FLinearColor Rock(1, 0, 0, 0), Grass(0, 1, 0, 0), Sand(0, 0, 1, 0), Snowy(0, 0, 0, 1);
	TestTrue(TEXT("rock is hard"), GroundKind(Rock, 0.1f, 0.f, 0.0) == EGround::Hard);
	TestTrue(TEXT("dry grass is hard"), GroundKind(Grass, 0.1f, 0.f, 0.0) == EGround::Hard);
	TestTrue(TEXT("dry sand"), GroundKind(Sand, 0.1f, 0.f, 0.0) == EGround::Sand);
	TestTrue(TEXT("wet grass is mud"), GroundKind(Grass, 0.8f, 0.f, 0.0) == EGround::Mud);
	TestTrue(TEXT("wet sand raises no dust"), GroundKind(Sand, 0.8f, 0.f, 0.0) == EGround::Mud);
	TestTrue(TEXT("wet rock stays hard"), GroundKind(Rock, 0.8f, 0.f, 0.0) == EGround::Hard);
	TestTrue(TEXT("snow ground"), GroundKind(Snowy, 0.1f, 0.f, 0.0) == EGround::Snow);
	TestTrue(TEXT("settled snow covers the sand"), GroundKind(Sand, 0.1f, 0.6f, 0.0) == EGround::Snow);
	TestTrue(TEXT("a puddle of sea"), GroundKind(Sand, 0.1f, 0.f, 30.0) == EGround::Shallow);
	TestTrue(TEXT("the sea, whatever the bed"), GroundKind(Snowy, 0.1f, 1.f, 500.0) == EGround::Deep);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetVehicleEmissionTest, "CodexMCPTest.VehicleFx.EachVehicleItsOwnEffects",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetVehicleEmissionTest::RunTest(const FString&)
{
	for (EVehicle Vehicle : { EVehicle::Car, EVehicle::Boat, EVehicle::Plane, EVehicle::Hybrid })
	{
		for (EGround Ground : { EGround::Sand, EGround::Snow, EGround::Deep })
		{
			TestEqual(TEXT("in the air nothing is lifted"), Lifted(Emission(Driving(Vehicle, Ground, 3000.0, false))), 0.f);
			FDrive Parked = Driving(Vehicle, Ground, 0.0);
			Parked.bDriven = false;
			const FEmission Off = Emission(Parked);
			TestEqual(TEXT("parked, nothing at all"), Lifted(Off) + Off.Exhaust + Off.Trail, 0.f);
		}
		if (Vehicle != EVehicle::Boat)
		{
			TestEqual(TEXT("only the boat leaves a wake"), Emission(Driving(Vehicle, EGround::Deep, 2000.0)).Wake, 0.f);
		}
	}

	TestTrue(TEXT("boat under way: wake"), Emission(Driving(EVehicle::Boat, EGround::Deep, 600.0)).Wake > 0.1f);
	TestTrue(TEXT("boat fast: bow spray"), Emission(Driving(EVehicle::Boat, EGround::Deep, 2400.0)).Spray > 0.5f);
	TestEqual(TEXT("boat slow: no spray"), Emission(Driving(EVehicle::Boat, EGround::Deep, 400.0)).Spray, 0.f);
	TestEqual(TEXT("boat stopped"), Lifted(Emission(Driving(EVehicle::Boat, EGround::Deep, 0.0))), 0.f);
	TestEqual(TEXT("boat beached"), Lifted(Emission(Driving(EVehicle::Boat, EGround::Sand, 800.0))), 0.f);

	const FEmission Desert = Emission(Driving(EVehicle::Car, EGround::Sand, 1500.0));
	TestTrue(TEXT("car on sand: dust, and dust only"), Desert.Dust > 0.3f && Lifted(Desert) == Desert.Dust);
	const FEmission Bog = Emission(Driving(EVehicle::Car, EGround::Mud, 1500.0));
	TestTrue(TEXT("car in mud: mud only"), Bog.Mud > 0.3f && Lifted(Bog) == Bog.Mud);
	const FEmission Winter = Emission(Driving(EVehicle::Car, EGround::Snow, 1500.0));
	TestTrue(TEXT("car in snow: powder only"), Winter.Powder > 0.3f && Lifted(Winter) == Winter.Powder);
	TestEqual(TEXT("car gripping on rock: nothing"), Lifted(Emission(Driving(EVehicle::Car, EGround::Hard, 1500.0))), 0.f);
	FDrive Skid = Driving(EVehicle::Car, EGround::Hard, 1500.0);
	Skid.bSlipping = true;
	TestTrue(TEXT("sliding tyres on rock: a little dust"), Emission(Skid).Dust > 0.f && Emission(Skid).Dust < 0.5f);
	TestTrue(TEXT("car through a ford: splashes"), Emission(Driving(EVehicle::Car, EGround::Shallow, 800.0)).Splash > 0.2f);
	TestEqual(TEXT("car standing still"), Lifted(Emission(Driving(EVehicle::Car, EGround::Sand, 0.0))), 0.f);

	FDrive Cold = Driving(EVehicle::Car, EGround::Hard, 0.0);
	Cold.TemperatureC = -15.0;
	TestTrue(TEXT("exhaust shows more in the cold"), Emission(Cold).Exhaust > Emission(Driving(EVehicle::Car, EGround::Hard, 0.0)).Exhaust);

	TestTrue(TEXT("propeller on sand, slow: dust behind"), Emission(Driving(EVehicle::Plane, EGround::Sand, 200.0)).Dust > 0.2f);
	TestEqual(TEXT("propeller on grass"), Lifted(Emission(Driving(EVehicle::Plane, EGround::Hard, 2000.0))), 0.f);
	TestEqual(TEXT("an aeroplane has no thruster"), Emission(Driving(EVehicle::Plane, EGround::Hard, 2000.0)).Trail, 0.f);

	FDrive Hover = Driving(EVehicle::Hybrid, EGround::Deep, 500.0, false);
	Hover.ClearanceCm = 90.0;
	const FEmission Over = Emission(Hover);
	TestTrue(TEXT("hovering over water: mist, not a wake"), Over.Mist > 0.3f && Over.Wake == 0.f);
	Hover.Ground = EGround::Snow;
	TestTrue(TEXT("hovering over snow: powder"), Emission(Hover).Powder > 0.3f);
	FDrive Fast = Driving(EVehicle::Hybrid, EGround::Hard, 5000.0, false);
	TestEqual(TEXT("engines idle: no trail"), Emission(Fast).Trail, 0.f);
	Fast.Thrust = 1.0;
	TestTrue(TEXT("fast and pushing: a trail"), Emission(Fast).Trail > 0.9f);
	Fast.Speed = 0.0;
	TestEqual(TEXT("hovering: none"), Emission(Fast).Trail, 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlanetVehicleBodyworkTest, "CodexMCPTest.VehicleFx.BodyworkNeverPushesItsVehicle",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FPlanetVehicleBodyworkTest::RunTest(const FString&)
{
	AActor* Car = NewObject<AActor>(GetTransientPackage());
	UBoxComponent* Chassis = NewObject<UBoxComponent>(Car);
	Car->SetRootComponent(Chassis);
	Car->AddOwnedComponent(Chassis);
	Chassis->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	UStaticMeshComponent* Panel = NewObject<UStaticMeshComponent>(Car);
	Panel->SetupAttachment(Chassis);
	Car->AddOwnedComponent(Panel);
	Panel->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	QuietBodywork(*Car);
	// The wheels carry a vehicle: a hull hung on it that reaches the ground, or its own wheels, throws it in the air.
	TestTrue(TEXT("the bodywork never touches the ground"), Panel->GetCollisionResponseToChannel(ECC_WorldStatic) == ECR_Ignore
		&& Panel->GetCollisionResponseToChannel(ECC_WorldDynamic) == ECR_Ignore);
	TestTrue(TEXT("nor pushes its own vehicle"), Panel->GetCollisionResponseToChannel(ECC_Vehicle) == ECR_Ignore);
	// Whoever walks up to the car still meets it: the offroad's hull is what holds the character off it.
	TestTrue(TEXT("the bodywork still stops a pawn"), Panel->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block
		&& Panel->GetCollisionEnabled() == ECollisionEnabled::QueryAndPhysics);
	TestTrue(TEXT("the chassis keeps its collision"), Chassis->GetCollisionEnabled() == ECollisionEnabled::QueryAndPhysics);
	return true;
}

#endif
