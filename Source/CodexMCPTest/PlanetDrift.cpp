#include "PlanetDrift.h"
#include "ProceduralPlanet.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "UObject/ConstructorHelpers.h"

static TAutoConsoleVariable<float> CVarDrift(TEXT("planet.Drift"), 1.f, TEXT("Dust, blown snow and spray carried by the wind: share of the puffs, 0 none."));

PlanetDrift::FLook PlanetDrift::Ground(EPlanetBiome Biome, double Wind, double Wet)
{
	FLook L;
	// Grains leave the ground above a certain wind only, then quickly more of them. The breeze of PlanetWaves goes from 30 to 290 cm/s.
	const double Blow = FMath::SmoothStep(90.0, 270.0, Wind);
	const double Dry = 1.0 - FMath::Clamp(Wet * 6.0, 0.0, 1.0);
	switch (Biome)
	{
	case EPlanetBiome::Desert:
		L.Rate = float(300.0 * Blow * Dry);
		L.Color = FLinearColor(0.72f, 0.55f, 0.36f, 0.50f);
		break;
	case EPlanetBiome::Savanna:
		L.Rate = float(110.0 * Blow * Dry);
		L.Color = FLinearColor(0.60f, 0.49f, 0.35f, 0.35f);
		break;
	case EPlanetBiome::Volcanic:
		L.Rate = float(220.0 * Blow * Dry);
		L.Color = FLinearColor(0.20f, 0.19f, 0.18f, 0.45f);
		break;
	case EPlanetBiome::Snow:
	case EPlanetBiome::Glacier:
		L.Rate = float(340.0 * Blow);
		L.Color = FLinearColor(0.95f, 0.97f, 1.0f, 0.50f);
		break;
	default:
		break;
	}
	// Creeps along the ground.
	L.Rise = FVector(0.0, 0.0, 25.0);
	L.Fall = FVector(0.0, 0.0, -25.0);
	L.Box = FVector(3600.0, 3600.0, 40.0);
	L.Small = 90.f;
	L.Large = 380.f;
	L.Life = 3.5f;
	return L;
}

PlanetDrift::FLook PlanetDrift::Surf(double Wind)
{
	FLook L;
	L.Rate = float(260.0 * FMath::SmoothStep(50.0, 250.0, Wind));
	// A veil torn off the crests, not balls of cotton (T248).
	L.Color = FLinearColor(0.95f, 0.98f, 1.0f, 0.22f);
	L.Rise = FVector(0.0, 0.0, 170.0);
	L.Fall = FVector(0.0, 0.0, -240.0);
	L.Box = FVector(1400.0, 9000.0, 30.0);
	L.Small = 35.f;
	L.Large = 220.f;
	L.Life = 1.9f;
	return L;
}

bool PlanetDrift::FindSurf(const FPlanetShape& Shape, const FVector& Dir, double Reach, FVector& OutDir, FVector& OutSea)
{
	if (Shape.IsDry()) return false;
	FVector T, B;
	Dir.FindBestAxisVectors(T, B);
	constexpr int32 Ways = 16, Steps = 10;
	double Nearest = UE_BIG_NUMBER;
	for (int32 w = 0; w < Ways; ++w)
	{
		const double Turn = 2.0 * PI * w / Ways;
		const FVector Way = T * FMath::Cos(Turn) + B * FMath::Sin(Turn);
		auto At = [&](double Far) { return (Dir + Way * (Far / Shape.Radius)).GetSafeNormal(); };
		double Last = Shape.Height(Dir);
		for (int32 s = 1; s <= Steps; ++s)
		{
			const double Far = Reach * s / Steps;
			const double Now = Shape.Height(At(Far));
			// The sand goes under between two steps, in a sea that goes on (not a river).
			constexpr double Break = -60.0;
			if ((Last - Break) * (Now - Break) <= 0.0 && Last != Now)
			{
				const double Where = Far - Reach / Steps * (1.0 - (Last - Break) / (Last - Now));
				const double Out = Now < Last ? 1.0 : -1.0;
				if (Where < Nearest && FMath::Abs(Shape.Height(At(Where)) - Break) < 120.0 && Shape.Continent(At(Where + Out * 6000.0)) < 0.0)
				{
					Nearest = Where;
					OutDir = At(Where);
					OutSea = Way * Out;
				}
				break;
			}
			Last = Now;
		}
	}
	return Nearest < UE_BIG_NUMBER;
}

UPlanetDrift::UPlanetDrift()
{
	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> Find(TEXT("/Game/ProceduralPlanet/Explorer/NS_Drift"));
	System = Find.Object;
}

UNiagaraComponent* UPlanetDrift::Make()
{
	UNiagaraComponent* Cloud = NewObject<UNiagaraComponent>(GetOwner());
	Cloud->SetAsset(System);
	Cloud->SetUsingAbsoluteLocation(true);
	Cloud->SetUsingAbsoluteRotation(true);
	Cloud->SetCastShadow(false);
	Cloud->SetVisibleInRayTracing(false);
	Cloud->RegisterComponent();
	Cloud->SetSystemFixedBounds(FBox(FVector(-9000.0, -9000.0, -1500.0), FVector(9000.0, 9000.0, 2500.0)));
	Cloud->Activate(true);
	return Cloud;
}

void UPlanetDrift::Set(UNiagaraComponent* Cloud, const PlanetDrift::FLook& Look, const FVector& Wind)
{
	Cloud->SetVariableFloat(TEXT("User.Rate"), Look.Rate);
	if (Look.Rate <= 0.f) return;   // those in the air finish their life
	Cloud->SetVariableLinearColor(TEXT("User.Color"), Look.Color);
	Cloud->SetVariableVec3(TEXT("User.Wind"), Wind);
	Cloud->SetVariableVec3(TEXT("User.Rise"), Look.Rise);
	Cloud->SetVariableVec3(TEXT("User.Fall"), Look.Fall);
	Cloud->SetVariableVec3(TEXT("User.Box"), Look.Box);
	Cloud->SetVariableFloat(TEXT("User.Small"), Look.Small);
	Cloud->SetVariableFloat(TEXT("User.Large"), Look.Large);
	Cloud->SetVariableFloat(TEXT("User.Life"), Look.Life);
}

void UPlanetDrift::Show(AProceduralPlanet& Planet, const FVector& Eye, EPlanetBiome Biome, bool bInAir, const FVector& Wind, float Wet)
{
	if (!System) return;
	const double Now = GetWorld()->GetTimeSeconds();
	const FPlanetShape& Shape = Planet.GetShape();
	const FVector Dir = Planet.DirectionAt(Eye);
	const double Over = Planet.AltitudeAt(Eye) - FMath::Max(0.f, Planet.GroundAt(Eye));
	const bool bNear = bInAir && Over < 4000.0 && CVarDrift.GetValueOnGameThread() > 0.f;
	if (Now - Looked > 1.0)
	{
		Looked = Now;
		bShore = bNear && PlanetDrift::FindSurf(Shape, Dir, 13000.0, Shore, Sea);
	}
	PlanetDrift::FLook Low = bNear ? PlanetDrift::Ground(Biome, Wind.Size(), Wet) : PlanetDrift::FLook();
	PlanetDrift::FLook High = bNear && bShore ? PlanetDrift::Surf(Wind.Size()) : PlanetDrift::FLook();
	Low.Rate *= CVarDrift.GetValueOnGameThread();
	High.Rate *= CVarDrift.GetValueOnGameThread();
	GroundRate = Low.Rate;
	SurfRate = High.Rate;
	if (Low.Rate > 0.f && !GroundCloud) GroundCloud = Make();
	if (High.Rate > 0.f && !SurfCloud) SurfCloud = Make();
	if (GroundCloud)
	{
		// Born upwind of the eye, blown across the view.
		const FVector From = Eye - Wind.GetSafeNormal() * 700.0;
		const FVector Way = Planet.DirectionAt(From);
		// The sheet lies along the slope, else it would pass over the hollows and under the hillside.
		constexpr double Span = 1500.0;
		auto Rise = [&](const FVector& Along) { return Planet.GroundAt(From + Along * Span) - Planet.GroundAt(From - Along * Span); };
		const FVector Up = FVector(-Rise(FVector::ForwardVector), -Rise(FVector::RightVector), 2.0 * Span).GetSafeNormal();
		GroundCloud->SetWorldLocationAndRotation(Planet.SurfacePoint(Way, 15.f), FRotationMatrix::MakeFromZX(Up, FVector::ForwardVector).ToQuat());
		Set(GroundCloud, Low, Wind);
	}
	if (SurfCloud && bShore)
	{
		const FVector Out = Planet.GetActorQuat().RotateVector(Sea);
		const FVector Place = Planet.GetActorLocation() + Planet.GetActorQuat().RotateVector(Shore) * (Shape.Radius + 40.0);
		SurfCloud->SetWorldLocationAndRotation(Place, FRotator(0.0, Out.Rotation().Yaw, 0.0));
		Set(SurfCloud, High, Wind);
	}
	else if (SurfCloud) Set(SurfCloud, High, Wind);
}
