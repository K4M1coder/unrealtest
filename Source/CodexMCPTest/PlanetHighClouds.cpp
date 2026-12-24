#include "PlanetHighClouds.h"

#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace
{
	TAutoConsoleVariable<float> CVarMiddle(TEXT("planet.CloudsMiddle"), -1.f, TEXT("Share of the sky under the middle clouds, 0 to 1; -1 follows the weather."));
	TAutoConsoleVariable<float> CVarHigh(TEXT("planet.CloudsHigh"), -1.f, TEXT("Share of the sky under the cirrus, 0 to 1; -1 follows the weather."));

	/** Radius of the sphere in its own space, cm: the component is scaled to the planet. */
	constexpr double MeshRadius = 1.0e5;
	/** Quads along a side of the cube: 3 km each on a planet of 100 km, 13 m under the true sphere. */
	constexpr int32 Quads = 48;
	/** Seconds the sheets take to follow the weather. */
	constexpr float Slow = 12.f;
}

PlanetClouds::FStoreys PlanetClouds::StoreysUnder(double SpaceStartKm, double BaseKm, double TopKm)
{
	FStoreys Out;
	Out.High = FMath::Min(0.95 * SpaceStartKm, 9.0);
	Out.Middle = FMath::Min(0.79 * SpaceStartKm, 5.0);
	Out.LowTop = FMath::Min(TopKm, 0.7 * SpaceStartKm);
	Out.LowBase = FMath::Min(BaseKm, 0.5 * Out.LowTop);
	return Out;
}

PlanetClouds::FSheets PlanetClouds::SheetsFor(const PlanetWeather::FState& Weather)
{
	FSheets Out;
	const float Cloud = FMath::Clamp(Weather.Cloud, 0.f, 1.f);
	Out.High = 0.45f + 0.3f * FMath::SmoothStep(0.05f, 0.6f, Cloud);
	Out.Middle = FMath::Min(0.95f, 0.3f + 0.5f * FMath::SmoothStep(0.2f, 0.85f, Cloud) + 0.2f * FMath::Clamp(FMath::Max(Weather.Rain, Weather.Snow), 0.f, 1.f));
	return Out;
}

double PlanetClouds::LocalShare(double EyeKm, const FStoreys& Storeys)
{
	return 1.0 - FMath::SmoothStep(1.2 * Storeys.High, 4.0 * Storeys.High, EyeKm);
}

void UPlanetHighClouds::Lay()
{
	UMaterialInterface* Look = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_PlanetHighClouds.M_PlanetHighClouds"));
	if (!Look) return;
	TArray<FVector> Places, Normals;
	TArray<int32> Triangles;
	constexpr int32 N = Quads + 1;
	for (int32 Face = 0; Face < 6; ++Face)
	{
		const int32 First = Places.Num(), Axis = Face / 2;
		for (int32 j = 0; j < N; ++j)
		{
			for (int32 i = 0; i < N; ++i)
			{
				// Equal angles rather than equal lengths: the quads keep about the same size.
				FVector P;
				P[Axis] = Face % 2 ? -1.0 : 1.0;
				P[(Axis + 1) % 3] = FMath::Tan((double(i) / Quads - 0.5) * UE_DOUBLE_HALF_PI);
				P[(Axis + 2) % 3] = FMath::Tan((double(j) / Quads - 0.5) * UE_DOUBLE_HALF_PI);
				P.Normalize();
				Places.Add(P * MeshRadius);
				Normals.Add(P);
			}
		}
		for (int32 j = 0; j < Quads; ++j)
		{
			for (int32 i = 0; i < Quads; ++i)
			{
				const int32 A = First + j * N + i;
				Triangles.Append({ A, A + N, A + 1, A + 1, A + N, A + N + 1 });
			}
		}
	}
	for (int32 k = 0; k < 2; ++k)
	{
		UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(GetOwner(), NAME_None, RF_Transient);
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetupAttachment(this);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCanEverAffectNavigation(false);
		Mesh->SetCastShadow(false);
		Mesh->bAffectDynamicIndirectLighting = false;
		Mesh->bAffectDistanceFieldLighting = false;
		Mesh->SetVisibleInRayTracing(false);
		Mesh->RegisterComponent();
		Mesh->CreateMeshSection_LinearColor(0, Places, Triangles, Normals, TArray<FVector2D>(), TArray<FLinearColor>(), TArray<FProcMeshTangent>(), false, false);
		UMaterialInstanceDynamic* Own = UMaterialInstanceDynamic::Create(Look, this);
		Own->SetScalarParameterValue(TEXT("High"), float(k));
		Mesh->SetMaterial(0, Own);
		Sheets.Add(Mesh);
		Looks.Add(Own);
	}
}

void UPlanetHighClouds::Fit(double Radius, const PlanetClouds::FStoreys& InStoreys, bool bShown)
{
	Storeys = InStoreys;
	SeaRadius = Radius;
	bSettled = false;
	Above = -1;
	if (bShown && Sheets.Num() == 0) Lay();
	for (int32 k = 0; k < Sheets.Num(); ++k)
	{
		const double Own = Radius + 1.0e5 * (k ? Storeys.High : Storeys.Middle);
		Sheets[k]->SetRelativeScale3D(FVector(Own / MeshRadius));
		Sheets[k]->SetVisibility(bShown);
		Looks[k]->SetScalarParameterValue(TEXT("SheetRadius"), float(Own));
	}
}

void UPlanetHighClouds::Follow(const PlanetWeather::FState& Weather, const FVector& Eye, float Dt)
{
	if (Sheets.Num() < 2) return;
	const PlanetClouds::FSheets Target = PlanetClouds::SheetsFor(Weather), Everyday;
	const float Step = bSettled ? 1.f - FMath::Exp(-Dt / Slow) : 1.f;
	bSettled = true;
	Now.Middle = FMath::Lerp(Now.Middle, Target.Middle, Step);
	Now.High = FMath::Lerp(Now.High, Target.High, Step);
	const double EyeKm = (Eye.Size() - SeaRadius) / 1.0e5;
	const float Local = float(PlanetClouds::LocalShare(EyeKm, Storeys));
	const FVector Zenith = Eye.GetSafeNormal();
	const float Forced[2] = { CVarMiddle.GetValueOnGameThread(), CVarHigh.GetValueOnGameThread() };
	const float Here[2] = { Now.Middle, Now.High }, Usual[2] = { Everyday.Middle, Everyday.High };
	for (int32 k = 0; k < 2; ++k)
	{
		// Around the viewer the weather of the place, further away the everyday share.
		Looks[k]->SetScalarParameterValue(TEXT("CoverHere"), Forced[k] >= 0.f ? Forced[k] : FMath::Lerp(Usual[k], Here[k], Local));
		Looks[k]->SetScalarParameterValue(TEXT("CoverUsual"), Forced[k] >= 0.f ? Forced[k] : Usual[k]);
		Looks[k]->SetVectorParameterValue(TEXT("Viewer"), FLinearColor(float(Zenith.X), float(Zenith.Y), float(Zenith.Z), 0.f));
	}
	// Both have the same centre: the engine cannot tell which one is behind. Under all the other see-through things.
	const int32 Over = EyeKm > 0.5 * (Storeys.Middle + Storeys.High);
	if (Over != Above)
	{
		Above = Over;
		Sheets[0]->SetTranslucentSortPriority(Over ? -20 : -19);
		Sheets[1]->SetTranslucentSortPriority(Over ? -19 : -20);
	}
}
