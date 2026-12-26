#include "PlanetGiants.h"
#include "NiagaraComponent.h"
#include "PlanetCurl.h"
#include "PlanetDrift.h"
#include "PlanetHydrology.h"
#include "PlanetShape.h"
#include "PlanetWaves.h"
#include "ProceduralMeshComponent.h"
#include "ProceduralPlanet.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"

static TAutoConsoleVariable<float> CVarGiant(TEXT("planet.Giant"), 0.f, TEXT("Height in metres, crest to hollow, of a rogue wave called now near the eye; it goes back to 0 by itself."));

namespace
{
	/** The outline is the second derivative of a bell: its hollows are the square root of 3 of these widths from the crest. */
	double Bell(const PlanetGiants::FWave& Wave) { return PlanetGiants::HalfShare * Wave.Length / UE_DOUBLE_SQRT_3; }
}

double PlanetGiants::Outline(const FWave& Wave, double X)
{
	const double U = X * (X > 0.0 ? Wave.Front : 1.0) / Bell(Wave);
	return (1.0 - U * U) * FMath::Exp(-0.5 * U * U);
}

double PlanetGiants::Lift(const FWave& Wave, const FVector& Local)
{
	if (Wave.Amp <= 0.0) return 0.0;
	const FVector Off = Local - Wave.At;
	const double E = (Off | FVector::CrossProduct(Wave.At.GetSafeNormal(), Wave.Way)) / Wave.Half;
	// The ends of the crest lag behind its middle.
	const double X = (Off | Wave.Way) + 0.12 * Wave.Half * E * E;
	if (FMath::Abs(E) > 3.0 || FMath::Abs(X) > 5.0 * Bell(Wave)) return 0.0;
	return Wave.Amp * FMath::Exp(-E * E) * Outline(Wave, X);
}

FVector PlanetGiants::WayAt(const FVector& Dir)
{
	// The long swell runs against its direction in the table: its phase grows with time.
	const FVector Along = -PlanetWaves::LongWay();
	return (Along - Dir * (Along | Dir)).GetSafeNormal(1.0e-6, FVector::CrossProduct(Dir, FVector::ForwardVector).GetSafeNormal(1.0e-6, FVector::RightVector));
}

PlanetGiants::FDanger PlanetGiants::DangerAt(const FPlanetShape& Shape, const FVector& Dir)
{
	FDanger Out;
	const double Ground = Shape.Height(Dir);
	Out.Open = PlanetWaves::LongShare(Shape.Exposure(Dir, Ground));
	if (Out.Open <= 0.0) return Out;
	const FVector Way = WayAt(Dir), Side = FVector::CrossProduct(Dir, Way);
	// A current that comes to meet the swell shortens it and makes it stand up.
	Out.Against = FMath::Clamp(-(PlanetWaves::Current(Dir * Shape.Radius) | Way) / (0.6 * PlanetWaves::MaxCurrent), 0.0, 1.0);
	// Over a shoal or along the edge of a trench the waves turn towards one another.
	double Low = Ground, High = Ground;
	for (const FVector& To : { Way, -Way, Side, -Side })
	{
		const double H = Shape.Height((Dir + To * (30000.0 / Shape.Radius)).GetSafeNormal());
		Low = FMath::Min(Low, H), High = FMath::Max(High, H);
	}
	Out.Relief = FMath::SmoothStep(0.05, 0.30, (High - Low) / FMath::Max(Shape.OceanDepth, 1.0));
	return Out;
}

double PlanetGiants::Chance(double Danger, double SeaState)
{
	return FMath::Clamp(0.6 * FMath::Pow(FMath::Clamp(Danger, 0.0, 1.0), 1.8) * (1.0 + 2.0 * FMath::Max(0.0, SeaState - 1.0)), 0.0, 1.0);
}

double PlanetGiants::HeightOver(double SignificantCm, double Luck)
{
	return FMath::Clamp(SignificantCm * (2.0 + 0.8 * Luck), 600.0, 2600.0);
}

double PlanetGiants::Speed(double LengthCm)
{
	return FMath::Sqrt(981.0 * LengthCm / UE_DOUBLE_TWO_PI);
}

PlanetGiants::FPlan PlanetGiants::PlanFor(const FPlanetShape& Shape, const FVector& Around, int64 SlotNumber, double SeaState)
{
	FPlan Out;
	FRandomStream Luck(int32(HashCombineFast(uint32(Shape.Seed), uint32(SlotNumber))));
	Luck.FRand();
	const double Turn = Luck.FRandRange(0.f, UE_TWO_PI), Far = Luck.FRandRange(25000.f, 80000.f);
	const double Draw = Luck.FRand(), Size = Luck.FRand(), Lip = Luck.FRand(), When = Luck.FRandRange(0.35f, 0.65f);
	FVector East, North;
	Around.FindBestAxisVectors(East, North);
	const FVector Dir = (Around + (East * FMath::Cos(Turn) + North * FMath::Sin(Turn)) * (Far / Shape.Radius)).GetSafeNormal();
	const double Danger = DangerAt(Shape, Dir).Sum();
	if (Danger <= 0.0 || Draw >= Chance(Danger, SeaState)) return Out;
	Out.Dir = Dir;
	Out.Way = WayAt(Dir);
	Out.Peak = (double(SlotNumber) + When) * Slot;
	Out.Height = HeightOver(PlanetWaves::Significant(Shape.Exposure(Dir, Shape.Height(Dir)), SeaState), Size);
	Out.Length = FMath::Clamp(11.0 * Out.Height, 11000.0, 26000.0);
	Out.Half = Out.Length * FMath::Lerp(0.8, 1.3, Size);
	// The dangerous seas are those whose waves are too steep to stand.
	Out.bRolls = Lip < 0.35 + 0.6 * Danger;
	return Out;
}

PlanetGiants::FWave PlanetGiants::At(const FPlan& Plan, double Radius, double Time)
{
	FWave Out;
	const double T = Time - Plan.Peak;
	if (!Plan.IsSet() || FMath::Abs(T) >= Reach) return Out;
	const double Run = Speed(Plan.Length) * T / Radius;
	const FVector Dir = Plan.Dir * FMath::Cos(Run) + Plan.Way * FMath::Sin(Run);
	Out.At = Dir * Radius;
	Out.Way = Plan.Way * FMath::Cos(Run) - Plan.Dir * FMath::Sin(Run);
	// Nothing left at the ends of its reach.
	const double Edge = FMath::Exp(-FMath::Square(Reach / Rise));
	Out.Amp = Plan.Height / (1.0 + Hollow) * FMath::Max(0.0, FMath::Exp(-FMath::Square(T / Rise)) - Edge) / (1.0 - Edge);
	Out.Length = Plan.Length;
	Out.Half = Plan.Half;
	Out.Front = 1.0 + (Plan.bRolls ? 0.9 : 0.45) * FMath::SmoothStep(-14.0, -3.0, T);
	Out.Foam = (Plan.bRolls ? 1.0 : 0.45) * FMath::SmoothStep(Plan.bRolls ? -2.0 : -5.0, 2.0, T);
	if (Plan.bRolls)
	{
		// The lip falls as a stone would, stretched as in PlanetCurl::Age; the froth runs on for a while.
		const double Fall = 1.5 * FMath::Sqrt(2.0 * Plan.Height / 981.0), Since = T + 3.0;
		Out.Age = Since < Fall ? Since / Fall : 1.0 + (Since - Fall) / 9.0;
		Out.Whole = FMath::SmoothStep(-10.0, -5.0, T) * (1.0 - FMath::SmoothStep(9.0, 15.0, T));
	}
	return Out;
}

void UPlanetGiants::Tell(const PlanetGiants::FWave& Wave)
{
	PlanetWaves::SetGiant(Wave);
	if (Wave.Amp <= 0.0 && !bTold) return;
	bTold = Wave.Amp > 0.0;
	UMaterialParameterCollection* Set = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/MPC_PlanetWind.MPC_PlanetWind"));
	if (!Set) return;
	auto Give = [&](const TCHAR* Name, const FVector& V, double W) { UKismetMaterialLibrary::SetVectorParameterValue(this, Set, Name, FLinearColor(float(V.X), float(V.Y), float(V.Z), float(W))); };
	Give(TEXT("GiantAt"), Wave.At, Wave.Amp);
	Give(TEXT("GiantWay"), Wave.Way, Wave.Length);
	Give(TEXT("GiantLook"), FVector(Wave.Half, Wave.Front, Wave.Foam), PlanetCurl::Handed(Wave.Whole));
}

void UPlanetGiants::Hide()
{
	if (Mesh) Mesh->SetVisibility(false);
	for (UNiagaraComponent* Spray : Sprays) UPlanetDrift::Set(Spray, PlanetDrift::FLook(), FVector::ZeroVector);
}

void UPlanetGiants::Build(AProceduralPlanet& Planet, const PlanetGiants::FWave& Wave, double Time)
{
	using namespace PlanetCurl;
	const FPlanetShape& Shape = Planet.GetShape();
	if (Mesh && Mesh->GetOwner() != &Planet) Mesh = nullptr;
	if (!Mesh)
	{
		Mesh = NewObject<UProceduralMeshComponent>(&Planet);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCastShadow(false);
		Mesh->SetVisibleInRayTracing(false);
		Mesh->bAffectDistanceFieldLighting = false;
		Mesh->SetupAttachment(Planet.GetRootComponent());
		Mesh->RegisterComponent();
	}
	const FVector Up = Wave.At.GetSafeNormal(), Sea = -Wave.Way, Along = FVector::CrossProduct(Up, Sea);
	Mesh->SetRelativeLocation(Wave.At);
	Mesh->SetCustomPrimitiveDataVector3(0, Wave.At);
	Mesh->SetCustomPrimitiveDataFloat(3, float(Shape.Radius));
	Mesh->SetVisibility(true);
	const double Whole = Handed(Wave.Whole);
	TArray<FVector> Places, Normals;
	TArray<FVector2D> UV0, UV1, UV2, UV3;
	TArray<FColor> Colors;
	Places.SetNum(Rows * Points), Normals.SetNum(Rows * Points), Colors.Init(FColor(255, 0, 0, 255), Rows * Points);
	UV0.SetNumZeroed(Rows * Points), UV1.SetNumZeroed(Rows * Points), UV2.SetNumZeroed(Rows * Points), UV3.Init(FVector2D(1.0, -1500.0), Rows * Points);
	const uint8 Open = uint8(255.0 * Shape.Exposure(Up));
	for (FColor& C : Colors) C.A = Open;
	const double Wide = 1.35 * Wave.Half;
	auto Noise = [](const FVector& P, double Cell) { return FMath::Clamp(1.6 * FMath::PerlinNoise3D(P / Cell), -1.0, 1.0); };
	double Falls = 0.0;
	FVector Landing[3] = { FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector };
	int32 Landed[3] = { 0, 0, 0 };
	for (int32 r = 0; r < Rows; ++r)
	{
		const double E = (2.0 * r / (Rows - 1) - 1.0) * Wide / Wave.Half, Bow = 0.12 * Wave.Half * E * E;
		const double Amp = Wave.Amp * FMath::Exp(-E * E);
		const FVector Side = Along * (E * Wave.Half);
		auto Place = [&](double Behind, double High)
		{
			const FVector Flat = Side + Sea * (Behind + Bow);
			return Flat + Up * (High - Flat.SizeSquared() / (2.0 * Shape.Radius));
		};
		// The swell under it goes on; read it at the crest only, or the lip would be cut by the small waves.
		auto Swell = [&](double Behind) { return PlanetWaves::Swell(Wave.At + Side + Sea * (Behind + Bow), Time, 5000.0, Open / 255.0); };
		const double Base = Swell(0.0);
		const FVector Fixed = Along * (E * Wave.Half);
		FWave Cut;
		Cut.Crest = Amp * (1.0 + 0.06 * Whole);
		Cut.Trough = -PlanetGiants::Hollow * Amp;
		Cut.Front = PlanetGiants::HalfShare * Wave.Length / Wave.Front;
		Cut.Rough = 0.45 * Noise(Fixed + Up * Time * 90.0, 900.0) + 0.35 * Noise(Fixed + Up * Time * 60.0, 2300.0) + 0.2 * Noise(Fixed, 400.0);
		// The middle falls first, the sides after it.
		Cut.Age = Wave.Age - 0.9 * E * E + 0.45 * Noise(Fixed, 6000.0) + 0.12 * Cut.Rough;
		Cut.Throw = 0.85;
		Cut.Whole = Whole;
		FVector2D Front[Lip + Face];
		float Foam[Lip + Face];
		Section(Cut, Front, Foam);
		// The ends of the skin go under the sea, whole again there.
		const double End = FMath::SmoothStep(0.80, 1.0, FMath::Abs(E) * Wave.Half / Wide), Sunk = 0.7 * Amp * End + FMath::Max(12.0, 0.1 * Amp) * (1.0 - FMath::SmoothStep(0.0, 0.5, Wave.Whole));
		const double Froth = Whole * FMath::SmoothStep(0.8, 1.9, Cut.Age);
		for (int32 i = 0; i < Back; ++i)
		{
			const double S = 1.0 - double(i) / (Back - 1), Behind = 1.12 * RoomEnd * Wave.Length * S * S;
			Places[r * Points + i] = Place(Behind, Swell(Behind) + Amp * PlanetGiants::Outline(Wave, -Behind)
				+ 0.06 * Whole * Amp * FMath::Exp(-FMath::Square(Behind / (0.35 * Amp + 1.0))) + (i == 0 ? -25.0 : 4.0) - Sunk);
			UV1[r * Points + i] = FVector2D(0.0, Froth * 0.7 * FMath::Square(1.0 - S));
		}
		for (int32 i = 0; i < Lip + Face; ++i)
		{
			Places[r * Points + Back + i] = Place(-Front[i].X, Base + Front[i].Y - Sunk);
			UV1[r * Points + Back + i] = FVector2D(0.0, Foam[i]);
		}
		if (Whole > 0.5 && End < 0.2)
		{
			Falls = FMath::Max(Falls, FMath::Clamp(Cut.Age, 0.0, 2.0));
			if (Cut.Age > 0.15 && Cut.Age < 1.7)
			{
				const int32 Third = FMath::Clamp(3 * r / Rows, 0, 2);
				// In the air the wind tears the edge of the lip; landed, the water is thrown up from its foot.
				Landing[Third] += Places[r * Points + Back + (Cut.Age < 0.9 ? Lip - 1 : Lip + 2)];
				++Landed[Third];
			}
		}
	}
	for (int32 r = 0; r < Rows; ++r)
		for (int32 i = 0; i < Points; ++i)
		{
			const FVector Down = Places[r * Points + FMath::Min(i + 1, Points - 1)] - Places[r * Points + FMath::Max(i - 1, 0)];
			const FVector Over = Places[FMath::Min(r + 1, Rows - 1) * Points + i] - Places[FMath::Max(r - 1, 0) * Points + i];
			Normals[r * Points + i] = Facing(Over, Down, Up);
		}
	const TArray<FProcMeshTangent> None;
	if (Mesh->GetNumSections() == 0)
	{
		TArray<int32> Triangles;
		Triangles.Reserve((Rows - 1) * (Points - 1) * 6);
		for (int32 r = 0; r + 1 < Rows; ++r)
			for (int32 i = 0; i + 1 < Points; ++i)
			{
				const int32 A = r * Points + i, B = A + Points;
				Triangles.Append({ A, A + 1, B, B, A + 1, B + 1 });
			}
		Mesh->CreateMeshSection(0, Places, Triangles, Normals, UV0, UV1, UV2, UV3, Colors, None, false);
		Mesh->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_PlanetCurl.M_PlanetCurl")));
	}
	else Mesh->UpdateMeshSection(0, Places, Normals, UV0, UV1, UV2, UV3, Colors, None);
	State.Y = Falls;

	while (Sprays.Num() < 3) Sprays.Add(UPlanetDrift::MakeCloud(*GetOwner()));
	for (int32 k = 0; k < 3; ++k)
	{
		if (!Sprays[k]) continue;
		PlanetDrift::FLook Look;
		if (Landed[k] > 1)
		{
			const double High = 1.446 * Wave.Amp;
			Look = PlanetDrift::Burst(1.0, 150.0);
			Look.Rate *= 3.f;
			Look.Box = FVector(0.25 * High, 2.0 * Wide * Landed[k] / Rows, 0.12 * High);
			Look.Small *= 2.5f, Look.Large *= 4.f, Look.Life *= 1.8f;
			Look.Rise *= FMath::Clamp(High / 600.0, 1.0, 2.6);
			Sprays[k]->SetWorldLocationAndRotation(Mesh->GetComponentTransform().TransformPosition(Landing[k] / Landed[k]),
				FRotator(0.0, Planet.GetActorQuat().RotateVector(Sea).Rotation().Yaw, 0.0));
		}
		UPlanetDrift::Set(Sprays[k], Look, PlanetWaves::Wind(Time) + Planet.GetActorQuat().RotateVector(Wave.Way) * 0.6 * PlanetGiants::Speed(Wave.Length));
	}
}

void UPlanetGiants::Show(AProceduralPlanet& Planet, const FVector& Eye)
{
	const double Began = FPlatformTime::Seconds(), Time = GetWorld()->GetTimeSeconds();
	const FPlanetShape& Shape = Planet.GetShape();
	const FVector Local = Planet.GetActorTransform().InverseTransformPositionNoScale(Eye), Dir = Local.GetSafeNormal();
	if (!Mesh && Shape.HasAir())
	{
		// The first skin loads its material and builds its triangles: 80 ms that must not fall on the day the wave comes.
		PlanetGiants::FWave None;
		None.At = Dir * Shape.Radius, None.Way = PlanetGiants::WayAt(Dir);
		Build(Planet, None, Time);
		Hide();
	}
	const double Called = CVarGiant.GetValueOnGameThread();
	const double High = Local.Size() - Shape.Radius;
	if (Called > 0.0)
	{
		CVarGiant->Set(0.f, ECVF_SetByConsole);
		Plan = PlanetGiants::FPlan();
		Plan.Way = PlanetGiants::WayAt(Dir);
		Plan.Height = 100.0 * Called;
		Plan.Length = FMath::Clamp(11.0 * Plan.Height, 11000.0, 26000.0);
		Plan.Half = 1.1 * Plan.Length;
		Plan.Peak = Time + 14.0;
		Plan.bRolls = true;
		// It peaks a hundred metres short of the eye.
		Plan.Dir = (Dir - Plan.Way * (10000.0 / Shape.Radius)).GetSafeNormal();
		Plan.Way = (Plan.Way - Plan.Dir * (Plan.Way | Plan.Dir)).GetSafeNormal();
	}
	else if (!Plan.IsSet() || Time > Plan.Peak + PlanetGiants::Reach)
	{
		Plan = PlanetGiants::FPlan();
		const int64 Now = FMath::FloorToInt64(Time / PlanetGiants::Slot);
		if (Now != Seen && High < 300000.0 && Shape.HasAir())
		{
			// The first moments of a slot only: a wave does not start halfway through.
			Seen = Now;
			Plan = PlanetGiants::PlanFor(Shape, Dir, Now, PlanetWaves::SeaState());
			if (Plan.IsSet() && Time > Plan.Peak - PlanetGiants::Reach + 2.0) Plan = PlanetGiants::FPlan();
		}
	}
	const PlanetGiants::FWave Wave = PlanetGiants::At(Plan, Shape.Radius, Time);
	Tell(Wave);
	State = FVector4(Wave.Amp, 0.0, 0.0, 0.0);
	if (Wave.Amp > 0.0)
	{
		CrestAt = Planet.GetActorTransform().TransformPositionNoScale(Wave.At + Wave.At.GetSafeNormal() * Wave.Amp);
		WayTo = Planet.GetActorQuat().RotateVector(Wave.Way);
		State.Z = FVector::Dist(CrestAt, Eye) / 100.0;
	}
	if (Wave.Whole > 0.0) Build(Planet, Wave, Time);
	else Hide();
	State.W = (FPlatformTime::Seconds() - Began) * 1000.0;
}
