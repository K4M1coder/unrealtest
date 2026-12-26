#include "PlanetDashView.h"

#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Font.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Fonts/SlateFontInfo.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PlanetReadout.h"
#include "ProceduralMeshComponent.h"

namespace PlanetDashDraw
{
	using namespace PlanetDash;

	/** Points of the picture per centimetre of the panel: about one for one on a 1080 screen from the seat. */
	constexpr double Dots = 24.0;
	/** The pictures are redrawn this often: a needle needs no more. */
	constexpr double Every = 1.0 / 20.0;

	const FLinearColor Plate(0.012f, 0.013f, 0.015f), Rim(0.10f, 0.105f, 0.11f), Well(0.004f, 0.0045f, 0.005f), Ink(0.80f, 0.82f, 0.78f), Dim(0.32f, 0.34f, 0.34f),
		Red(0.75f, 0.035f, 0.02f), Orange(0.95f, 0.30f, 0.03f), Sky(0.045f, 0.20f, 0.46f), Earth(0.17f, 0.085f, 0.03f), Green(0.10f, 0.62f, 0.22f);

	/** Shapes gathered, then sent in one go under the words that follow. */
	struct FPen
	{
		FCanvas& Canvas;
		const UFont* Font;
		FVector2D Middle;
		TArray<FCanvasUVTri> Shapes;

		FVector2D Dot(const FVector2D& Cm) const { return Middle + FVector2D(Cm.X, -Cm.Y) * Dots; }
		static FVector2D Way(double Degrees) { const double A = FMath::DegreesToRadians(Degrees); return FVector2D(FMath::Sin(A), FMath::Cos(A)); }

		void Tri(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FLinearColor& Colour)
		{
			FCanvasUVTri& T = Shapes.AddDefaulted_GetRef();
			T.V0_Pos = Dot(A), T.V1_Pos = Dot(B), T.V2_Pos = Dot(C);
			T.V0_Color = T.V1_Color = T.V2_Color = Colour;
		}
		void Disc(const FVector2D& At, double R, const FLinearColor& Colour)
		{
			constexpr int32 Sides = 56;
			for (int32 i = 0; i < Sides; ++i) Tri(At, At + Way(i * 360.0 / Sides) * R, At + Way((i + 1) * 360.0 / Sides) * R, Colour);
		}
		void Line(const FVector2D& A, const FVector2D& B, double Wide, const FLinearColor& Colour, double WideEnd = -1.0)
		{
			const FVector2D Along = (B - A).GetSafeNormal();
			const FVector2D Side = FVector2D(-Along.Y, Along.X) * 0.5, From = Side * Wide, To = Side * (WideEnd < 0.0 ? Wide : WideEnd);
			Tri(A - From, A + From, B + To, Colour);
			Tri(A - From, B + To, B - To, Colour);
		}
		void Rect(const FVector2D& At, const FVector2D& Half, const FLinearColor& Colour) { Line(At - FVector2D(Half.X, 0.0), At + FVector2D(Half.X, 0.0), Half.Y * 2.0, Colour); }
		void Send()
		{
			if (Shapes.IsEmpty()) return;
			FCanvasTriangleItem Item(Shapes, GWhiteTexture);
			Item.BlendMode = SE_BLEND_Opaque;
			Canvas.DrawItem(Item);
			Shapes.Reset();
		}
		/** High: height of the capitals, cm. */
		void Word(const FVector2D& At, const FString& Text, double High, const FLinearColor& Colour)
		{
			Send();
			// Points at 96 per inch, and capitals are seven tenths of the size.
			const FSlateFontInfo Info(Font, float(High * Dots * 0.75 / 0.71), TEXT("Bold"));
			FCanvasTextItem Item(Dot(At), FText::FromString(Text), Info, Colour);
			Item.bCentreX = Item.bCentreY = true;
			Canvas.DrawItem(Item);
		}
	};

	void Hole(FPen& Pen, const FDial& D)
	{
		Pen.Disc(D.At, D.Radius, Rim);
		Pen.Disc(D.At, D.Radius * 0.955, Well);
	}

	void Hand(FPen& Pen, const FDial& D, double Degrees, double Long, double Wide, const FLinearColor& Colour)
	{
		const FVector2D Way = FPen::Way(Degrees);
		Pen.Line(D.At - Way * D.Radius * 0.16, D.At + Way * D.Radius * Long, D.Radius * Wide, Colour, D.Radius * Wide * 0.3);
	}

	FString Whole(double Value) { return FString::FromInt(FMath::RoundToInt32(Value)); }

	void Needle(FPen& Pen, const FDial& D, double Value)
	{
		Hole(Pen, D);
		const double R = D.Radius;
		const int32 Steps = D.Marks.Num() - 1;
		for (int32 i = 0; i <= Steps; ++i)
		{
			const bool bRed = D.Red > 0.0 && D.Marks[i] >= D.Red;
			const FVector2D Way = FPen::Way(Angle(D, D.Marks[i]));
			Pen.Line(D.At + Way * R * 0.78, D.At + Way * R * 0.92, R * 0.035, bRed ? Red : Ink);
			for (int32 k = 1; i < Steps && k < 5; ++k)
			{
				const double At = FMath::Lerp(D.Marks[i], D.Marks[i + 1], k / 5.0);
				const FVector2D Small = FPen::Way(Angle(D, At));
				Pen.Line(D.At + Small * R * 0.85, D.At + Small * R * 0.92, R * 0.016, D.Red > 0.0 && At >= D.Red ? Red : Dim);
			}
		}
		for (const double Mark : D.Marks) Pen.Word(D.At + FPen::Way(Angle(D, Mark)) * R * 0.62, Whole(FMath::Abs(Mark)), R * 0.105, Ink);
		Pen.Word(D.At + FVector2D(0.0, -R * 0.36), D.Unit, R * 0.075, Dim);
		Hand(Pen, D, Angle(D, Value), 0.84, 0.07, Orange);
		Pen.Disc(D.At, R * 0.09, Rim);
	}

	void Height(FPen& Pen, const FDial& D, double Value)
	{
		Hole(Pen, D);
		const double R = D.Radius;
		for (int32 i = 0; i < 50; ++i)
		{
			const FVector2D Way = FPen::Way(i * 7.2);
			Pen.Line(D.At + Way * R * (i % 5 ? 0.86 : 0.80), D.At + Way * R * 0.92, R * (i % 5 ? 0.016 : 0.035), i % 5 ? Dim : Ink);
		}
		for (int32 i = 0; i < 10; ++i) Pen.Word(D.At + FPen::Way(i * 36.0) * R * 0.66, FString::FromInt(i), R * 0.12, Ink);
		Pen.Rect(D.At + FVector2D(0.0, -R * 0.36), FVector2D(R * 0.34, R * 0.10), Plate);
		Pen.Word(D.At + FVector2D(0.0, -R * 0.36), Whole(Value), R * 0.11, Ink);
		Pen.Word(D.At + FVector2D(0.0, R * 0.36), D.Unit, R * 0.075, Dim);
		const FVector2D Hands = PlanetDash::Hands(Value);
		Hand(Pen, D, Hands.Y, 0.48, 0.11, Ink);
		Hand(Pen, D, Hands.X, 0.84, 0.06, Ink);
		Pen.Disc(D.At, R * 0.08, Rim);
	}

	void Horizon(FPen& Pen, const FDial& D, const FReading& Now)
	{
		Pen.Disc(D.At, D.Radius, Rim);
		const double R = D.Radius * 0.955, PerDegree = R / 32.0;
		Pen.Disc(D.At, R, Sky);
		// Banked to the right, the up of the world leans to the left of the dial.
		const double Lean = -Now.Roll;
		const FVector2D Up = FPen::Way(Lean), Right = FPen::Way(Lean + 90.0);
		const double Line = FMath::Clamp(-Now.Pitch * PerDegree, -R * 0.86, R * 0.86);
		const double Half = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(-Line / R, -1.0, 1.0)));
		// The ground: the part of the disc under that line, a fan from its lowest point.
		constexpr int32 Sides = 40;
		const FVector2D Low = D.At - Up * R;
	Pen.Tri(Low, D.At + FPen::Way(Lean + 180.0 - Half) * R, D.At + FPen::Way(Lean + 180.0 + Half) * R, Earth);
		for (int32 i = 0; i < Sides; ++i)
			Pen.Tri(Low, D.At + FPen::Way(Lean + 180.0 - Half + 2.0 * Half * i / Sides) * R, D.At + FPen::Way(Lean + 180.0 - Half + 2.0 * Half * (i + 1) / Sides) * R, Earth);
		const double Wide = R * FMath::Sin(FMath::DegreesToRadians(Half));
		Pen.Line(D.At + Up * Line - Right * Wide, D.At + Up * Line + Right * Wide, R * 0.022, Ink);
		for (const int32 Step : { -20, -10, 10, 20 })
		{
			const double At = Line + Step * PerDegree;
			if (FMath::Abs(At) > R * 0.7) continue;
			const double Long = R * (Step % 20 ? 0.16 : 0.26);
			Pen.Line(D.At + Up * At - Right * Long, D.At + Up * At + Right * Long, R * 0.016, Ink);
		}
		for (const double Bank : { -60.0, -30.0, 0.0, 30.0, 60.0 })
			Pen.Line(D.At + FPen::Way(Lean + Bank) * R * 0.88, D.At + FPen::Way(Lean + Bank) * R, R * 0.03, Ink);
		// The machine itself does not move.
		Pen.Tri(D.At + FVector2D(0.0, R * 0.86), D.At + FVector2D(-R * 0.06, R * 0.74), D.At + FVector2D(R * 0.06, R * 0.74), Orange);
		Pen.Line(D.At + FVector2D(-R * 0.55, 0.0), D.At + FVector2D(-R * 0.18, 0.0), R * 0.045, Orange);
		Pen.Line(D.At + FVector2D(R * 0.18, 0.0), D.At + FVector2D(R * 0.55, 0.0), R * 0.045, Orange);
		Pen.Disc(D.At, R * 0.045, Orange);
	}

	void Compass(FPen& Pen, const FDial& D, double Value)
	{
		Hole(Pen, D);
		const double R = D.Radius;
		for (int32 i = 0; i < 72; ++i)
		{
			const FVector2D Way = FPen::Way(i * 5.0 - Value);
			Pen.Line(D.At + Way * R * (i % 2 ? 0.86 : 0.80), D.At + Way * R * 0.92, R * 0.018, i % 6 ? Dim : Ink);
		}
		for (int32 i = 0; i < 12; ++i)
		{
			const FString Name = i % 3 ? FString::FromInt(i * 3) : FString(PlanetReadout::Cardinal(i * 30.0));
			Pen.Word(D.At + FPen::Way(i * 30.0 - Value) * R * 0.66, Name, R * (i % 3 ? 0.095 : 0.14), i == 0 ? Orange : Ink);
		}
		Pen.Tri(D.At + FVector2D(0.0, R * 0.76), D.At + FVector2D(-R * 0.06, R * 0.95), D.At + FVector2D(R * 0.06, R * 0.95), Orange);
		// A little machine seen from above.
		Pen.Line(D.At + FVector2D(0.0, -R * 0.26), D.At + FVector2D(0.0, R * 0.30), R * 0.045, Ink, R * 0.02);
		Pen.Line(D.At + FVector2D(-R * 0.24, R * 0.02), D.At + FVector2D(R * 0.24, R * 0.02), R * 0.05, Ink);
		Pen.Line(D.At + FVector2D(-R * 0.10, -R * 0.22), D.At + FVector2D(R * 0.10, -R * 0.22), R * 0.04, Ink);
	}

	void Digits(FPen& Pen, const FDial& D, double Value)
	{
		const double High = D.Radius;
		const FString Text = D.What == ERead::Heading ? FString::Printf(TEXT("%03d"), FMath::RoundToInt32(Value) % 360)
			: FMath::Abs(Value) < 9.95 && D.What != ERead::Speed ? FString::Printf(TEXT("%.1f"), Value).Replace(TEXT("."), TEXT(",")) : Whole(Value);
		Pen.Word(D.At, Text, High, Ink);
		Pen.Word(D.At - FVector2D(0.0, High * 1.15), D.Unit, High * 0.42, Dim);
	}

	void Bar(FPen& Pen, const FDial& D, double Value)
	{
		const double Half = D.Radius, Share = FMath::Clamp(FMath::Abs(Value) / 100.0, 0.0, 1.0);
		Pen.Rect(D.At, FVector2D(Half, 0.42), Rim);
		Pen.Rect(D.At, FVector2D(Half - 0.08, 0.34), Well);
		if (Share > 0.01) Pen.Rect(D.At - FVector2D((Half - 0.12) * (1.0 - Share), 0.0), FVector2D((Half - 0.12) * Share, 0.28), Value < 0.0 ? Orange : Green);
		Pen.Word(D.At + FVector2D(0.0, 0.95), D.Unit, 0.36, Dim);
	}

	UProceduralMeshComponent* Hang(AActor* Owner, USceneComponent* On, const FVector& Place)
	{
		UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(Owner);
		Mesh->SetupAttachment(On);
		Mesh->SetRelativeLocation(Place);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->RegisterComponent();
		return Mesh;
	}

	struct FSkin
	{
		TArray<FVector> Points, Normals;
		TArray<int32> Faces;
		TArray<FVector2D> Uvs;

		void Quad(const FVector& A, const FVector& B, const FVector& C, const FVector& D)
		{
			const int32 At = Points.Num();
			const FVector Out = FVector::CrossProduct(B - A, D - A).GetSafeNormal();
			Points.Append({ A, B, C, D });
			for (int32 i = 0; i < 4; ++i) Normals.Add(Out);
			Uvs.Append({ FVector2D(0, 0), FVector2D(1, 0), FVector2D(1, 1), FVector2D(0, 1) });
			Faces.Append({ At, At + 2, At + 1, At, At + 3, At + 2 });
		}
		void Put(UProceduralMeshComponent* Mesh, int32 Section, UMaterialInterface* Skin) const
		{
			Mesh->CreateMeshSection(Section, Points, Faces, Normals, Uvs, TArray<FColor>(), TArray<FProcMeshTangent>(), false);
			Mesh->SetMaterial(Section, Skin);
		}
	};
}

void UPlanetDashView::Build(const PlanetDash::FCabin& What, USceneComponent* Body, const TArray<TObjectPtr<UStaticMeshComponent>>& Parts, const TArray<FVector>& Places)
{
	using namespace PlanetDashDraw;
	Cabin = What;
	UMaterialInterface* Face = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/M_Dash.M_Dash"));
	UMaterialInterface* Dark = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ProceduralPlanet/Explorer/MI_FleetDark.MI_FleetDark"));
	if (!Body) return;
	for (const FPanel& Panel : Cabin->Panels)
	{
		const bool bPart = Parts.IsValidIndex(Panel.On) && Places.IsValidIndex(Panel.On);
		UProceduralMeshComponent* Mesh = Hang(GetOwner(), bPart ? static_cast<USceneComponent*>(Parts[Panel.On].Get()) : Body, Panel.Place - (bPart ? Places[Panel.On] : FVector::ZeroVector));
		Made.Add(Mesh);

		UTextureRenderTarget2D* Picture = NewObject<UTextureRenderTarget2D>(this);
		Picture->RenderTargetFormat = RTF_RGBA8_SRGB;
		Picture->ClearColor = Plate;
		Picture->InitAutoFormat(FMath::RoundToInt32(Panel.Size.X * Dots), FMath::RoundToInt32(Panel.Size.Y * Dots));
		Picture->UpdateResourceImmediate(true);
		Pictures.Add(Picture);
		UMaterialInstanceDynamic* Skin = Face ? UMaterialInstanceDynamic::Create(Face, this) : nullptr;
		if (Skin) Skin->SetTextureParameterValue(TEXT("Picture"), Picture);

		// Seen by the driver: right is +Y, the top leans away.
		const FVector Right = FVector::RightVector * Panel.Size.X * 0.5, Up = Panel.Up() * Panel.Size.Y * 0.5, Out = Panel.Out();
		FSkin Glass;
		Glass.Quad(-Right + Up, Right + Up, Right - Up, -Right - Up);
		for (FVector& Normal : Glass.Normals) Normal = Out;
		Glass.Put(Mesh, 0, Skin);
		// Its box: a lip around the picture, sides, back.
		const FVector Side = Right + FVector::RightVector * 0.9, Top = Up + Panel.Up() * 0.9, Lip = Out * 0.7, Back = -Out * Panel.Deep;
		const FVector Outer[4] = { -Side + Top, Side + Top, Side - Top, -Side - Top }, Inner[4] = { -Right + Up, Right + Up, Right - Up, -Right - Up };
		FSkin Box;
		for (int32 i = 0; i < 4; ++i)
		{
			const int32 j = (i + 1) % 4;
			Box.Quad(Outer[i] + Lip, Outer[j] + Lip, Inner[j] + Lip, Inner[i] + Lip);
			Box.Quad(Inner[i] + Lip, Inner[j] + Lip, Inner[j], Inner[i]);
			Box.Quad(Outer[i] + Back, Outer[j] + Back, Outer[j] + Lip, Outer[i] + Lip);
		}
		Box.Quad(Outer[1] + Back, Outer[0] + Back, Outer[3] + Back, Outer[2] + Back);
		Box.Put(Mesh, 1, Dark);
	}
	if (!Cabin->Hoops.IsEmpty())
	{
		UProceduralMeshComponent* Frame = Hang(GetOwner(), Body, FVector::ZeroVector);
		Made.Add(Frame);
		int32 Section = 0;
		for (const FHoop& Hoop : Cabin->Hoops)
		{
			constexpr int32 Along = 48, Sides = 10;
			FSkin Tube;
			const FVector Flat = FVector::CrossProduct(Hoop.A, Hoop.B).GetSafeNormal();
			for (int32 i = 0; i <= Along; ++i)
			{
				double Sin, Cos;
				FMath::SinCos(&Sin, &Cos, FMath::DegreesToRadians(FMath::Lerp(Hoop.From, Hoop.To, double(i) / Along)));
				const FVector At = Hoop.Middle + Hoop.A * Cos + Hoop.B * Sin;
				const FVector Off = FVector::CrossProduct((Hoop.B * Cos - Hoop.A * Sin).GetSafeNormal(), Flat).GetSafeNormal();
				for (int32 k = 0; k <= Sides; ++k)
				{
					double S, C;
					FMath::SinCos(&S, &C, k * UE_DOUBLE_TWO_PI / Sides);
					const FVector Normal = Off * C + Flat * S;
					Tube.Points.Add(At + Normal * Hoop.Thick);
					Tube.Normals.Add(Normal);
					Tube.Uvs.Add(FVector2D(double(i) / Along, double(k) / Sides));
					if (i == Along || k == Sides) continue;
					const int32 P = i * (Sides + 1) + k, Q = P + Sides + 1;
					Tube.Faces.Append({ P, P + 1, Q, P + 1, Q + 1, Q });
				}
			}
			Tube.Put(Frame, Section++, Dark);
		}
	}
	Show(false);
}

void UPlanetDashView::Show(bool bShow)
{
	bShown = bShow;
	Wait = 0.0;
	for (UProceduralMeshComponent* Mesh : Made) if (Mesh) Mesh->SetVisibility(bShow);
}

void UPlanetDashView::Step(const PlanetDash::FReading& Now, float Dt)
{
	using namespace PlanetDashDraw;
	if (!Cabin || !bShown) return;
	auto To = [Dt](double& Value, double Goal, float Rate) { Value = FMath::FInterpTo(Value, Goal, Dt, Rate); };
	To(Shown.Speed, Now.Speed, 8.f);
	To(Shown.Revs, Now.Revs, 9.f);
	To(Shown.Rotor, Now.Rotor, 3.f);
	To(Shown.Climb, Now.Climb, 3.f);
	To(Shown.Turn, Now.Turn, 5.f);
	To(Shown.Power, Now.Power, 6.f);
	To(Shown.Altitude, Now.Altitude, 12.f);
	Shown.Depth = Now.Depth;
	Shown.Pitch = Now.Pitch;
	Shown.Roll = Now.Roll;
	Shown.Heading = Now.Heading;
	if ((Wait -= Dt) > 0.0) return;
	Wait = Every;
	const double Start = FPlatformTime::Seconds();
	for (int32 i = 0; i < Pictures.Num(); ++i) Draw(i);
	Spent = (FPlatformTime::Seconds() - Start) * 1000.0;
}

void UPlanetDashView::Draw(int32 Index)
{
	using namespace PlanetDashDraw;
	static const TWeakObjectPtr<UFont> Letters = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto"));
	FTextureRenderTargetResource* Target = Pictures[Index] ? Pictures[Index]->GameThread_GetRenderTargetResource() : nullptr;
	if (!Target || !Letters.IsValid() || !GetWorld()) return;
	FCanvas Canvas(Target, nullptr, GetWorld(), GetWorld()->GetFeatureLevel());
	Canvas.Clear(Plate);
	FPen Pen{ Canvas, Letters.Get(), FVector2D(Pictures[Index]->SizeX, Pictures[Index]->SizeY) * 0.5 };
	for (const FDial& Dial : Cabin->Panels[Index].Dials)
	{
		const double Value = PlanetDash::Value(Shown, Dial.What);
		switch (Dial.Face)
		{
		case EFace::Needle: Needle(Pen, Dial, Value); break;
		case EFace::Height: Height(Pen, Dial, Value); break;
		case EFace::Horizon: Horizon(Pen, Dial, Shown); break;
		case EFace::Compass: Compass(Pen, Dial, Value); break;
		case EFace::Digits: Digits(Pen, Dial, Value); break;
		case EFace::Bar: Bar(Pen, Dial, Value); break;
		}
	}
	Pen.Send();
	Canvas.Flush_GameThread(true);
}
