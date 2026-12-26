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

double PlanetDrift::Force(double Climb)
{
	return FMath::SmoothStep(18.0, 80.0, Climb);
}

PlanetDrift::FLook PlanetDrift::Burst(double Force, double Size)
{
	FLook L;
	if (Force <= 0.0) return L;
	const double Broad = FMath::Clamp(Size, 40.0, 400.0);
	L.Rate = float((90.0 + 260.0 * Force) * FMath::Sqrt(Broad / 100.0));
	L.Color = FLinearColor(0.95f, 0.98f, 1.0f, 0.30f);
	// Thrown to 40 cm by a weak one, 2 m by a strong one.
	L.Rise = FVector(0.0, 0.0, FMath::Sqrt(2.0 * 900.0 * (40.0 + 170.0 * Force)));
	L.Fall = FVector(0.0, 0.0, -900.0);
	L.Box = FVector(Broad * 0.5, Broad * 1.5, 12.0);
	L.Small = 10.f;
	L.Large = float(35.0 + 45.0 * Force);
	L.Life = 1.f;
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

UNiagaraComponent* UPlanetDrift::Make() { return MakeCloud(*GetOwner()); }

UNiagaraComponent* UPlanetDrift::MakeCloud(AActor& Owner)
{
	UNiagaraSystem* System = GetDefault<UPlanetDrift>()->System;
	if (!System) return nullptr;
	UNiagaraComponent* Cloud = NewObject<UNiagaraComponent>(&Owner);
	Cloud->SetAsset(System);
	Cloud->SetUsingAbsoluteLocation(true);
	Cloud->SetUsingAbsoluteRotation(true);
	Cloud->SetCastShadow(false);
	Cloud->SetVisibleInRayTracing(false);
	Cloud->RegisterComponent();
	Cloud->SetSystemFixedBounds(FBox(FVector(-9000.0, -9000.0, -1500.0), FVector(9000.0, 9000.0, 2500.0)));
	Cloud->Activate(true);
	Cloud->SetVariableFloat(TEXT("User.Rate"), 0.f);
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
	const bool bSearch = Now - Looked > 1.0;
	Break(Planet, Eye, Wind, bNear, bSearch, float(Last < 0.0 ? 0.0 : Now - Last));
	Last = Now;
	if (bSearch)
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

void UPlanetDrift::Break(AProceduralPlanet& Planet, const FVector& Eye, const FVector& Wind, bool bNear, bool bSearch, float Dt)
{
	const FTransform& Home = Planet.GetActorTransform();
	const double Now = GetWorld()->GetTimeSeconds();
	if (bSearch)
	{
		TArray<FBreaker> Found;
		if (bNear)
		{
			for (const FTransform& Rock : Planet.GetRocksInSea(Eye, 5500.0))
			{
				FBreaker& B = Found.AddDefaulted_GetRef();
				B.Place = Home.InverseTransformPositionNoScale(Rock.GetLocation());
				B.Size = Rock.GetScale3D().X;
				if (const FBreaker* Was = Breakers.FindByPredicate([&B](const FBreaker& O) { return FVector::DistSquared(O.Place, B.Place) < 400.0; })) B = *Was;
			}
		}
		const FVector Here = Home.InverseTransformPositionNoScale(Eye);
		// The big ones and the near ones.
		Found.Sort([&Here](const FBreaker& A, const FBreaker& B) { return FVector::Dist(A.Place, Here) / FMath::Sqrt(A.Size) < FVector::Dist(B.Place, Here) / FMath::Sqrt(B.Size); });
		if (Found.Num() > MostBreakers) Found.SetNum(MostBreakers);
		Breakers = MoveTemp(Found);
	}
	for (int32 i = 0; i < MostBreakers; ++i)
	{
		FBreaker* B = Breakers.IsValidIndex(i) ? &Breakers[i] : nullptr;
		if (B && Dt > 0.f)
		{
			const double Level = Planet.SeaHeightAt(Home.TransformPositionNoScale(B->Place));
			const double Force = B->bKnown ? PlanetDrift::Force((Level - B->Level) / Dt) : 0.0;
			B->Level = Level;
			B->bKnown = true;
			// One burst a wave.
			if (Force > 0.05 && Now - B->Struck > 1.4)
			{
				B->Struck = Now;
				B->Force = Force;
			}
			else if (Now - B->Struck < 0.2) B->Force = FMath::Max(B->Force, Force);
		}
		const bool bUp = B && Now - B->Struck < 0.22;
		if (!bUp && !Bursts.IsValidIndex(i)) continue;
		while (!Bursts.IsValidIndex(i)) Bursts.Add(Make());
		PlanetDrift::FLook Look = bUp ? PlanetDrift::Burst(B->Force, B->Size) : PlanetDrift::FLook();
		Look.Rate *= CVarDrift.GetValueOnGameThread();
		if (bUp)
		{
			const FVector Out = bShore ? Planet.GetActorQuat().RotateVector(Sea) : -Wind.GetSafeNormal();
			const FVector At = Home.TransformPositionNoScale(B->Place) + Planet.UpAt(Eye) * B->Level + Out * (B->Size * 0.6);
			Bursts[i]->SetWorldLocationAndRotation(At, FRotator(0.0, Out.Rotation().Yaw, 0.0));
			++Struck;
		}
		Set(Bursts[i], Look, Wind);
	}
}
