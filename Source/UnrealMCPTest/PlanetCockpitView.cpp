#include "PlanetCockpitView.h"

#include "Async/Async.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PlanetHydrology.h"
#include "PlanetShape.h"
#include "PlanetSystemView.h"
#include "ProceduralMeshComponent.h"
#include "ProceduralPlanet.h"

namespace
{
	const TCHAR* const HoloFolder = TEXT("/Game/ProceduralPlanet/Explorer/");
	/** Drawn after the canopy, which stands behind it but is sorted by its middle. */
	constexpr int32 OverGlass = 10;
	constexpr int32 HoloCells = 64;
	/** The map is read this much wider than the disc, and read again before its edge shows. */
	constexpr double HoloSpare = 1.35;
	/** The ground never sinks lower under the miniature, cm. */
	constexpr double HoloDeepest = 4.5;
	const FLinearColor HoloCyan(0.25f, 0.9f, 1.f, 0.9f), HoloAmber(1.f, 0.62f, 0.15f, 0.95f), HoloPale(0.55f, 0.75f, 0.85f, 0.6f), HoloWhite(0.9f, 1.f, 1.f, 1.f);

	template <typename T> T* HoloLoad(const TCHAR* Name) { return LoadObject<T>(nullptr, *FString::Printf(TEXT("%s%s.%s"), HoloFolder, Name, Name)); }

	/** Small solids drawn into one mesh. */
	struct FSketch
	{
		TArray<FVector> Places;
		TArray<int32> Triangles;
		TArray<FVector2D> Solid;
		TArray<FLinearColor> Colours;

		void Add(TConstArrayView<FVector> P, TConstArrayView<int32> T, const FLinearColor& C)
		{
			const int32 First = Places.Num();
			Places.Append(P.GetData(), P.Num());
			for (const int32 I : T) Triangles.Add(First + I);
			for (int32 i = 0; i < P.Num(); ++i)
			{
				Solid.Add(FVector2D::ZeroVector);
				Colours.Add(C);
			}
		}
		void Gem(const FVector& At, double R, const FLinearColor& C)
		{
			const FVector P[] = { At + FVector(R, 0, 0), At + FVector(0, R, 0), At - FVector(R, 0, 0), At - FVector(0, R, 0), At + FVector(0, 0, R), At - FVector(0, 0, R) };
			const int32 T[] = { 0, 1, 4, 1, 2, 4, 2, 3, 4, 3, 0, 4, 1, 0, 5, 2, 1, 5, 3, 2, 5, 0, 3, 5 };
			Add(P, T, C);
		}
		void Rod(const FVector& A, const FVector& B, double Thick, const FLinearColor& C)
		{
			const FVector Way = (B - A).GetSafeNormal();
			if (Way.IsZero()) return;
			FVector U, V;
			Way.FindBestAxisVectors(U, V);
			U *= Thick * 0.5;
			V *= Thick * 0.5;
			const FVector P[] = { A - U, A + U, B - U, B + U, A - V, A + V, B - V, B + V };
			const int32 T[] = { 0, 1, 2, 1, 3, 2, 4, 5, 6, 5, 7, 6 };
			Add(P, T, C);
		}
		void Ring(double R, double Thick, double Z, const FLinearColor& C, const FVector& At = FVector::ZeroVector)
		{
			constexpr int32 N = 64;
			TArray<FVector> P;
			TArray<int32> T;
			for (int32 i = 0; i < N; ++i)
			{
				const double A = UE_DOUBLE_TWO_PI * i / N;
				const FVector Out(FMath::Cos(A), FMath::Sin(A), 0.0);
				P.Add(At + Out * (R - Thick * 0.5) + FVector(0, 0, Z));
				P.Add(At + Out * (R + Thick * 0.5) + FVector(0, 0, Z));
				const int32 K = 2 * i, L = 2 * ((i + 1) % N);
				T.Append({ K, K + 1, L, L, K + 1, L + 1 });
			}
			Add(P, T, C);
		}
	};
}

UProceduralMeshComponent* UPlanetCockpitView::MakeSheet(USceneComponent* On)
{
	UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(GetOwner(), NAME_None, RF_Transient);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetupAttachment(On);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->SetCastShadow(false);
	Mesh->bAffectDynamicIndirectLighting = false;
	Mesh->bAffectDistanceFieldLighting = false;
	Mesh->SetVisibleInRayTracing(false);
	Mesh->SetTranslucentSortPriority(OverGlass);
	Mesh->RegisterComponent();
	return Mesh;
}

UTextRenderComponent* UPlanetCockpitView::MakeText(USceneComponent* On, const FVector& Place, const FQuat& Stance, float Size, int32 Align)
{
	UTextRenderComponent* Text = NewObject<UTextRenderComponent>(GetOwner(), NAME_None, RF_Transient);
	Text->SetMobility(EComponentMobility::Movable);
	Text->SetupAttachment(On);
	Text->SetRelativeLocationAndRotation(Place, Stance);
	Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Text->SetCastShadow(false);
	Text->SetWorldSize(Size);
	Text->SetHorizontalAlignment(Align < 0 ? EHTA_Left : Align > 0 ? EHTA_Right : EHTA_Center);
	Text->SetVerticalAlignment(EVRTA_TextCenter);
	if (UMaterialInterface* Look = HoloLoad<UMaterialInterface>(TEXT("M_HologramText"))) Text->SetTextMaterial(Look);
	Text->SetText(FText::GetEmpty());
	Text->SetTranslucentSortPriority(OverGlass + 1);
	Text->RegisterComponent();
	return Text;
}

void UPlanetCockpitView::Write(UTextRenderComponent* Text, const FString& What, const FLinearColor& Colour)
{
	const FColor Paint = Colour.ToFColorSRGB();
	if (Text->TextRenderColor != Paint) Text->SetTextRenderColor(Paint);
	if (!Text->Text.ToString().Equals(What)) Text->SetText(FText::FromString(What));
}

void UPlanetCockpitView::Build()
{
	bBuilt = true;
	Pressed.Init(PlanetCockpit::PressTime, PlanetCockpit::Buttons);
	const FVector Face = PlanetCockpit::Face();
	const FVector UpPanel = FVector::VectorPlaneProject(FVector::UpVector, Face).GetSafeNormal();
	const FQuat Lettering = FRotationMatrix::MakeFromXZ(Face, UpPanel).ToQuat();
	UStaticMesh* Knob = HoloLoad<UStaticMesh>(TEXT("SM_CockpitButton"));
	for (int32 i = 0; i < PlanetCockpit::Buttons; ++i)
	{
		UStaticMeshComponent* One = NewObject<UStaticMeshComponent>(GetOwner(), NAME_None, RF_Transient);
		One->SetMobility(EComponentMobility::Movable);
		One->SetupAttachment(this);
		One->SetStaticMesh(Knob);
		One->SetRelativeLocationAndRotation(PlanetCockpit::Button(i).Place, FRotator(PlanetCockpit::Slope, 0.0, 0.0));
		One->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		One->SetCanEverAffectNavigation(false);
		One->RegisterComponent();
		Knobs.Add(One);
		// Written on the button: it goes in with it.
		// The mesh lies flat, its face up; the text has its own front.
		Labels.Add(MakeText(One, FVector(0.0, 0.0, 0.12), One->GetRelativeRotation().Quaternion().Inverse() * Lettering, 1.9f, 0));
	}

	Table = NewObject<USceneComponent>(GetOwner(), NAME_None, RF_Transient);
	Table->SetMobility(EComponentMobility::Movable);
	Table->SetupAttachment(this);
	Table->SetRelativeLocation(PlanetCockpit::Centre);
	Table->RegisterComponent();
	Ground = MakeSheet(Table);
	Marks = MakeSheet(Table);
	if (UMaterialInterface* Look = HoloLoad<UMaterialInterface>(TEXT("M_Hologram")))
	{
		GroundLook = UMaterialInstanceDynamic::Create(Look, this);
		MarkLook = UMaterialInstanceDynamic::Create(Look, this);
		GroundLook->SetScalarParameterValue(TEXT("Edge"), float(PlanetCockpit::Disc));
		MarkLook->SetScalarParameterValue(TEXT("Edge"), 1.0e6f);
		MarkLook->SetScalarParameterValue(TEXT("Solid"), 1.f);   // no grid on them
	}
	Miniature = NewObject<UStaticMeshComponent>(GetOwner(), NAME_None, RF_Transient);
	Miniature->SetMobility(EComponentMobility::Movable);
	Miniature->SetupAttachment(this);
	Miniature->SetStaticMesh(HoloLoad<UStaticMesh>(TEXT("SM_HoloShip")));
	if (MarkLook) Miniature->SetMaterial(0, MarkLook);
	Miniature->SetRelativeLocation(PlanetCockpit::Centre);
	Miniature->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Miniature->SetCanEverAffectNavigation(false);
	Miniature->SetCastShadow(false);
	Miniature->SetTranslucentSortPriority(OverGlass + 1);
	Miniature->RegisterComponent();

	// Two groups that look at the pilot: what the ship does on the left, where it is on the right; the range under the disc.
	const FVector Eye(16.0, 0.0, 138.0);
	auto At = [&](double Y, double Z, float Size, int32 Align)
	{
		const FVector Place = PlanetCockpit::Centre + FVector(0.0, Y, Z);
		Figures.Add(MakeText(this, Place, FRotationMatrix::MakeFromXZ(Eye - PlanetCockpit::Centre, FVector::UpVector).ToQuat(), Size, Align));
	};
	const double Side = PlanetCockpit::Disc + 3.0;
	At(-Side, 6.0, 5.2f, 1);    // 0 speed
	At(-Side, 1.6, 2.2f, 1);    // 1 its unit
	At(-Side, -2.0, 2.2f, 1);   // 2 way of flying
	At(Side, 6.0, 3.4f, -1);    // 3 height
	At(Side, 2.2, 2.2f, -1);    // 4 climb
	At(Side, -1.2, 2.2f, -1);   // 5 what it aims at
	At(Side, -4.2, 2.2f, -1);   // 6 how far
	At(0.0, -6.5, 1.9f, 0);     // 7 range
}

void UPlanetCockpitView::Show(bool bShow)
{
	if (bShow && !bBuilt) Build();
	if (!bBuilt || bShown == bShow) return;
	bShown = bShow;
	Unfold = 0.0;
	for (UStaticMeshComponent* One : Knobs) One->SetVisibility(bShow, true);
	for (UPrimitiveComponent* Light : { static_cast<UPrimitiveComponent*>(Ground), static_cast<UPrimitiveComponent*>(Marks), static_cast<UPrimitiveComponent*>(Miniature) }) Light->SetVisibility(bShow && bHolo);
	for (UTextRenderComponent* Text : Figures) Text->SetVisibility(bShow && bHolo);
}

void UPlanetCockpitView::Press(int32 Button)
{
	if (Pressed.IsValidIndex(Button)) Pressed[Button] = 0.0;
}

void UPlanetCockpitView::Obey(PlanetCockpit::EButton Button)
{
	if (Button == PlanetCockpit::EButton::Range) Wider = (Wider + 1) % 3;
	if (Button != PlanetCockpit::EButton::Holo) return;
	bHolo = !bHolo;
	Unfold = 0.0;
	for (UPrimitiveComponent* Light : { static_cast<UPrimitiveComponent*>(Ground), static_cast<UPrimitiveComponent*>(Marks), static_cast<UPrimitiveComponent*>(Miniature) }) Light->SetVisibility(bShown && bHolo);
	for (UTextRenderComponent* Text : Figures) Text->SetVisibility(bShown && bHolo);
}

bool UPlanetCockpitView::Reaching(int32 Hand, FVector& Place, double& Share) const
{
	Share = 0.0;
	if (!bShown) return false;
	for (int32 i = 0; i < Pressed.Num(); ++i)
	{
		const double Now = PlanetCockpit::HandFor(i) == Hand ? PlanetCockpit::Reached(Pressed[i]) : 0.0;
		if (Now <= Share) continue;
		Share = Now;
		// The wrist: the finger is what touches.
		Place = PlanetCockpit::Button(i).Place + FVector(-14.0, 0.0, 9.0);
	}
	return Share > 0.0;
}

TSharedPtr<UPlanetCockpitView::FRelief> UPlanetCockpitView::Survey(const FPlanetShape& Shape, const FTransform& Frame, double RangeM)
{
	TSharedPtr<FRelief> Out = MakeShared<FRelief>();
	Out->Frame = Frame;
	Out->RangeM = RangeM;
	constexpr int32 N = HoloCells + 1;
	const double Reach = RangeM * HoloSpare;
	double Low = TNumericLimits<double>::Max(), High = -Low;
	TArray<FVector> Real;
	TArray<double> Wet;
	Real.Reserve(N * N);
	Wet.Reserve(N * N);
	for (int32 j = 0; j < N; ++j)
	{
		for (int32 i = 0; i < N; ++i)
		{
			const FVector Flat((2.0 * i / HoloCells - 1.0) * Reach * 100.0, (2.0 * j / HoloCells - 1.0) * Reach * 100.0, 0.0);
			const FVector Dir = Frame.TransformPositionNoScale(Flat).GetSafeNormal(FPlanetHydrology::Tiny);
			const double Land = Shape.Height(Dir), Water = Shape.WaterLevel(Dir);
			const double Top = FMath::Max(Land, Water);
			// Laid flat as a paper map: the curve of a small world, drawn five times taller, made a dome of it.
			Real.Add(FVector(Flat.X, Flat.Y, Top) / 100.0);
			Wet.Add(Water > Land ? 1.0 : 0.0);
			if (FMath::Square(Flat.X) + FMath::Square(Flat.Y) > FMath::Square(RangeM * 100.0)) continue;
			Low = FMath::Min(Low, Top / 100.0);
			High = FMath::Max(High, Top / 100.0);
		}
	}
	Out->Taller = PlanetCockpit::Relief(RangeM, High - Low);
	const double Scale = PlanetCockpit::Disc / RangeM;
	for (const FVector& P : Real) Out->Places.Add(FVector(P.X, P.Y, P.Z * Out->Taller) * Scale);
	// Lit from the left, as on a paper map.
	const FVector Light = FVector(-0.35, -0.6, 0.72).GetSafeNormal();
	for (int32 j = 0; j < N; ++j)
	{
		for (int32 i = 0; i < N; ++i)
		{
			auto Get = [&](int32 I, int32 J) -> const FVector& { return Out->Places[FMath::Clamp(J, 0, HoloCells) * N + FMath::Clamp(I, 0, HoloCells)]; };
			const FVector Up = FVector::CrossProduct(Get(i + 1, j) - Get(i - 1, j), Get(i, j + 1) - Get(i, j - 1)).GetSafeNormal(FPlanetHydrology::Tiny, FVector::UpVector);
			Out->Normals.Add(Up);
			// Squares of a fifth of the range.
			Out->Grid.Add(FVector2D(Real[j * N + i].X, Real[j * N + i].Y) * (5.0 / RangeM) + 100.0);
			const float Shade = float(FMath::Clamp(0.15 + 0.95 * FVector::DotProduct(Up, Light), 0.1, 1.0));
			Out->Colours.Add(Wet[j * N + i] > 0.5 ? FLinearColor(0.05f, 0.16f, 0.75f, 0.5f) : FLinearColor(0.16f * Shade, 0.75f * Shade, 0.7f * Shade, 0.62f));
		}
	}
	return Out;
}

void UPlanetCockpitView::StepGround(AProceduralPlanet& Planet, const FReading& Now, float Dt)
{
	const FTransform Turn(Planet.GetActorQuat(), Planet.GetActorLocation());
	const FVector Ship = GetComponentLocation(), Up = Planet.UpAt(Ship);
	const FVector UpIn = Turn.InverseTransformVectorNoScale(Up);
	// The nose laid flat; past the vertical the last one is kept.
	const FVector Nose = FVector::VectorPlaneProject(Turn.InverseTransformVectorNoScale(GetForwardVector()), UpIn);
	if (Nose.Size() > 0.25) Heading = FMath::Lerp(Heading, Nose.GetSafeNormal(), FMath::Clamp(8.0 * Dt, 0.0, 1.0));
	Heading = FVector::VectorPlaneProject(Heading, UpIn).GetSafeNormal(FPlanetHydrology::Tiny, FVector::VectorPlaneProject(FVector(0.31, 0.77, 0.56), UpIn).GetSafeNormal());
	const FQuat Level = Turn.GetRotation() * FRotationMatrix::MakeFromZX(UpIn, Heading).ToQuat();
	Table->SetRelativeRotation(GetComponentQuat().Inverse() * Level);

	const FPlanetShape& Shape = Planet.GetShape();
	const FVector Dir = Planet.DirectionAt(Ship);
	const double Surface = FMath::Max(Shape.Height(Dir), Shape.WaterLevel(Dir));
	HeightM = FMath::Max(0.0, (Planet.AltitudeAt(Ship) - Surface) / 100.0);
	RangeM = PlanetCockpit::Range(RangeM, HeightM, Now.Velocity.Size() / 100.0, Wider);

	if (Pending.IsValid() && Pending.IsReady())
	{
		const TSharedPtr<FRelief> Read = Pending.Get();
		Pending = {};
		MapFrame = Read->Frame;
		MapRange = Read->RangeM;
		Taller = Read->Taller;
		static const TArray<int32> Triangles = []()
		{
			TArray<int32> Out;
			constexpr int32 N = HoloCells + 1;
			for (int32 j = 0; j < HoloCells; ++j)
				for (int32 i = 0; i < HoloCells; ++i)
				{
					const int32 A = j * N + i;
					Out.Append({ A, A + N, A + 1, A + 1, A + N, A + N + 1 });
				}
			return Out;
		}();
		if (Ground->GetNumSections() == 0)
		{
			Ground->CreateMeshSection_LinearColor(0, Read->Places, Triangles, Read->Normals, Read->Grid, Read->Colours, TArray<FProcMeshTangent>(), false, false);
			Ground->SetMaterial(0, GroundLook);
		}
		else Ground->UpdateMeshSection_LinearColor(0, Read->Places, Read->Normals, Read->Grid, Read->Colours, TArray<FProcMeshTangent>(), false);
	}
	const FVector ShipIn = Turn.InverseTransformPositionNoScale(Ship);
	const bool bNone = MapRange <= 0.0;
	const FVector Gone = bNone ? FVector::ZeroVector : MapFrame.InverseTransformPositionNoScale(ShipIn) / 100.0;
	if (!Pending.IsValid() && (bNone || MapRange != RangeM || Gone.Size2D() > RangeM * (HoloSpare - 1.0) * 0.7))
	{
		// Read where the ship will be when it shows.
		const FTransform Frame(FRotationMatrix::MakeFromZX(UpIn, Heading).ToQuat(), UpIn * Shape.Radius);
		Pending = Async(EAsyncExecution::ThreadPool, [Copy = Shape, Frame, Range = RangeM]() { return Survey(Copy, Frame, Range); });
	}
	Ground->SetVisibility(bShown && bHolo && !bNone);
	if (bNone) return;

	// The frame of the reading lies at sea level: bring the point under the ship under the miniature.
	const double Scale = PlanetCockpit::Disc / RangeM, Fit = MapRange / RangeM;
	const FQuat Aside = (Turn.GetRotation() * FRotationMatrix::MakeFromZX(UpIn, Heading).ToQuat()).Inverse() * (Turn.GetRotation() * MapFrame.GetRotation());
	const FVector Foot = FVector(Gone.X, Gone.Y, Surface / 100.0);
	Under = FMath::Min(HeightM * Scale * Taller, HoloDeepest);
	const FVector FootDrawn = FVector(Foot.X, Foot.Y, Foot.Z * Taller) * Scale;
	Ground->SetRelativeTransform(FTransform(Aside, FVector(0.0, 0.0, -Under) - Aside.RotateVector(FootDrawn), FVector(Fit)));
	if (GroundLook)
	{
		// Middle of the disc and its radius, in the frame of the sheet.
		GroundLook->SetVectorParameterValue(TEXT("Focus"), FLinearColor(FVector3f(FootDrawn / Fit)));
		GroundLook->SetScalarParameterValue(TEXT("Edge"), float(PlanetCockpit::Disc * Unfold / Fit));
	}
}

void UPlanetCockpitView::DrawMarks(AProceduralPlanet& Planet, const FReading& Now)
{
	FSketch Draw;
	const double Disc = PlanetCockpit::Disc * FMath::Max(Unfold, 0.01);
	const FQuat ToTable = Table->GetComponentQuat().Inverse();
	if (!Now.bSpace)
	{
		Draw.Ring(Disc, 0.22, -Under, HoloCyan);
		// The nose: a notch on the rim.
		Draw.Rod(FVector(Disc, 0.0, -Under), FVector(Disc + 1.4, 0.0, -Under), 0.5, HoloWhite);
		if (Under > 0.4) Draw.Rod(FVector::ZeroVector, FVector(0.0, 0.0, -Under), 0.09, HoloPale);
		if (Under > 0.4) Draw.Ring(0.5, 0.15, -Under + 0.05, HoloAmber);
		// A dot every five seconds of the coming minute.
		const FVector Way = ToTable.RotateVector(Now.Velocity) / 100.0;
		const double Scale = PlanetCockpit::Disc / FMath::Max(RangeM, 1.0);
		if (Way.Size() > 3.0)
		{
			for (int32 i = 1; i <= 12; ++i)
			{
				const FVector At = PlanetCockpit::Ahead(Way, Now.YawRate, 5.0 * i) * FVector(Scale, Scale, Scale * Taller);
				if (At.Size2D() > Disc || At.Z < -HoloDeepest * 1.5 || At.Z > 9.0) break;
				Draw.Gem(At, i % 6 == 0 ? 0.42 : 0.24, i % 6 == 0 ? HoloWhite : HoloAmber);
			}
		}
	}
	else if (const UPlanetSystemComponent* Space = Planet.Systems)
	{
		constexpr double Near = 1.0e7;   // 100 km
		double Far = Near * 100.0;
		const FVector Here = GetComponentLocation();
		for (int32 i = 0; i < Space->GetBodyCount(); ++i) Far = FMath::Max(Far, FVector::Dist(Here, Space->GetBodyCentre(i)) * 1.2);
		// Each press draws the edge a hundred times nearer.
		Far = FMath::Max(Near * 100.0, Far * FMath::Pow(0.1, double(Wider)));
		for (double Mark = Near * 10.0; Mark < Far; Mark *= 10.0) Draw.Ring(Disc * PlanetCockpit::LogDisc(Mark, Near, Far), 0.08, 0.0, HoloPale);
		Draw.Ring(Disc, 0.22, 0.0, HoloCyan);
		Draw.Rod(FVector(Disc, 0.0, 0.0), FVector(Disc + 1.4, 0.0, 0.0), 0.5, HoloWhite);
		RangeM = Far / 100.0;
		int32 Shown = 0;
		for (int32 i = 0; i < Space->GetBodyCount() && Shown < 64; ++i)
		{
			const FVector To = Space->GetBodyCentre(i) - Here;
			const double Away = FMath::Max(0.0, To.Size() - Space->GetBodyRadius(i));
			if (Away > Far) continue;
			++Shown;
			const FVector At = ToTable.RotateVector(To.GetSafeNormal(FPlanetHydrology::Tiny)) * (Disc * PlanetCockpit::LogDisc(Away, Near, Far));
			const double Size = FMath::GetMappedRangeValueClamped(FVector2D(5.0, 11.0), FVector2D(0.3, 1.1), FMath::LogX(10.0, FMath::Max(1.0, Space->GetBodyRadius(i))));
			const bool bAim = i == Now.Aim;
			Draw.Gem(At, Size, bAim ? HoloAmber : HoloCyan);
			Draw.Rod(At, FVector(At.X, At.Y, 0.0), 0.08, HoloPale);
			Draw.Gem(FVector(At.X, At.Y, 0.0), 0.12, HoloPale);
			if (!bAim) continue;
			Draw.Ring(Size + 0.7, 0.16, 0.0, HoloWhite, At);
			Draw.Rod(FVector::ZeroVector, At, 0.12, HoloAmber);
		}
	}
	Marks->CreateMeshSection_LinearColor(0, Draw.Places, Draw.Triangles, TArray<FVector>(), Draw.Solid, Draw.Colours, TArray<FProcMeshTangent>(), false, false);
	Marks->SetMaterial(0, MarkLook);
}

void UPlanetCockpitView::Step(AProceduralPlanet& Planet, const FReading& Now, float Dt)
{
	if (!bShown) return;
	const double Start = FPlatformTime::Seconds();
	const double Time = GetWorld()->GetTimeSeconds();
	const FTransform Here = GetComponentTransform();
	AimedAt = PlanetCockpit::Aimed(Here.InverseTransformPositionNoScale(Now.Eye), Here.InverseTransformVectorNoScale(Now.Look));

	const bool On[PlanetCockpit::Buttons] = { Now.bSixAxis, Now.bCourse, Now.bLights, bHolo, Wider > 0, false };
	const FVector Face = PlanetCockpit::Face();
	for (int32 i = 0; i < Knobs.Num(); ++i)
	{
		Pressed[i] = FMath::Min(Pressed[i] + Dt, PlanetCockpit::PressTime);
		// What is on stays half in: not told by the colour alone.
		const double In = FMath::Max(PlanetCockpit::Pushed(Pressed[i]), On[i] ? 0.5 : 0.0);
		Knobs[i]->SetRelativeLocation(PlanetCockpit::Button(i).Place - Face * In * 0.6);
		Write(Labels[i], PlanetCockpit::Button(i).Label, i == AimedAt ? HoloWhite : On[i] ? HoloAmber : HoloPale);
	}
	if (bHolo)
	{
		Unfold = FMath::FInterpTo(Unfold, 1.0, Dt, 6.f);
		if (Now.bSpace)
		{
			Table->SetRelativeRotation(FQuat::Identity);
			Ground->SetVisibility(false);
			Under = 0.0;
			MapRange = 0.0;   // to be read again when it comes back down
			Taller = 1.0;
		}
		else StepGround(Planet, Now, Dt);
		if (Time >= NextMarks)
		{
			NextMarks = Time + 0.04;
			DrawMarks(Planet, Now);
		}
		if (Time >= NextText)
		{
			NextText = Time + 0.1;
			FString Bar;
			const int32 Lit = FMath::RoundToInt32(FMath::Clamp(FMath::Abs(Now.Power), 0.0, 1.0) * 10.0);
			for (int32 i = 0; i < 10; ++i) Bar += i < Lit ? TEXT("|") : TEXT(".");
			Write(Figures[0], Now.Speed, HoloWhite);
			Write(Figures[1], Now.SpeedUnit + TEXT("  ") + Bar, HoloCyan);
			Write(Figures[2], Now.Mode, HoloPale);
			Write(Figures[3], Now.Height, HoloWhite);
			Write(Figures[4], Now.Climb, HoloCyan);
			Write(Figures[5], Now.Target, HoloAmber);
			Write(Figures[6], Now.TargetAway, HoloAmber);
			FString Range = TEXT("rayon ") + PlanetCockpit::Distance(RangeM);
			if (Taller > 1.0) Range += FString::Printf(TEXT("   relief x%.0f"), Taller);
			Write(Figures[7], Range, HoloPale);
		}
	}
	Spent = (FPlatformTime::Seconds() - Start) * 1000.0;
}
