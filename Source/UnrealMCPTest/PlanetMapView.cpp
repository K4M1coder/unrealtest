#include "PlanetMapView.h"
#include "PlanetActions.h"
#include "PlanetSites.h"
#include "ProceduralPlanet.h"

#include "Async/Async.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SLeafWidget.h"

using namespace PlanetMap;

namespace
{
	/** One picture being worked out away from the game. */
	struct FMapJob
	{
		FView View;
		int32 Side = 0;
		std::atomic<bool> bStop = false, bDone = false;
		TArray<FColor> Picture;
		TArray<FPoint> Sites;
	};

	struct FMapSheet
	{
		FView View;
		int32 Side = 0;
		TStrongObjectPtr<UTexture2D> Texture;
		FSlateBrush Brush;
	};

	FLinearColor MapColour(EPoint Kind)
	{
		switch (Kind)
		{
		case EPoint::Start: return FLinearColor(1.f, 0.85f, 0.2f);
		case EPoint::Vehicle: return FLinearColor(0.35f, 0.8f, 1.f);
		case EPoint::Fire: case EPoint::Volcano: return FLinearColor(1.f, 0.35f, 0.08f);
		case EPoint::Fall: return FLinearColor(0.55f, 0.9f, 1.f);
		case EPoint::Cave: return FLinearColor(0.75f, 0.6f, 1.f);
		default: return FLinearColor(1.f, 1.f, 1.f);
		}
	}
}

class SPlanetMap : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SPlanetMap) {}
	SLATE_END_ARGS()

	void Construct(const FArguments&) { SetCanTick(true); SetClipping(EWidgetClipping::ClipToBounds); }
	virtual ~SPlanetMap() override { if (Job) Job->bStop = true; }

	TWeakObjectPtr<AProceduralPlanet> Planet;
	TSharedPtr<const FPlanetShape> Shape;
	TSharedPtr<PlanetSites::FAtlas> Atlas;
	FView View;
	FVector Here = FVector::ForwardVector, Way = FVector::UpVector;
	TArray<FPoint> Points, Sites;
	TOptional<FPoint> Mark;
	TFunction<void(const TOptional<FPoint>&)> OnMark;
	TFunction<void()> OnClose;

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(100.0, 100.0); }
	virtual bool SupportsKeyboardFocus() const override { return true; }

	virtual void Tick(const FGeometry& Space, const double, const float Dt) override
	{
		if (Stick.Size() > 0.15) View.Pan(Stick * (0.55 * Dt));
		if (FMath::Abs(Lens) > 0.1) View.Zoom(FMath::Exp(-1.6 * Lens * Dt), FVector2D::ZeroVector);
		if (Job && Job->bDone)
		{
			if (!Job->bStop) Take(*Job);
			Job.Reset();
		}
		// A rough picture at once, the fine one when the view has come to rest.
		const bool bMoved = !Asked.IsSet() || Asked->Centre != View.Centre || Asked->Width != View.Width;
		Rest = bMoved ? 0.0 : Rest + Dt;
		const int32 Wanted = bMoved ? 144 : Rest > 0.15 && Fine < 720 ? 720 : 0;
		if (Wanted && (!Job || (bMoved && Job->Side > 144)))
		{
			if (Job) Job->bStop = true;
			Start(Wanted);
		}
	}

	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Space, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
	{
		const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
		const FVector2D Whole(Space.GetLocalSize());
		FSlateDrawElement::MakeBox(Out, Layer, Space.ToPaintGeometry(), White, ESlateDrawEffect::None, FLinearColor(0.004f, 0.007f, 0.011f, 1.f));
		const FVector2D Middle = Whole * 0.5;
		const double Side = Span(Whole);
		for (const TSharedPtr<FMapSheet>& Sheet : Sheets)
		{
			const FVector2D At = Middle + View.Find(Sheet->View.Centre) * Side;
			const double Wide = Side * Sheet->View.Width / View.Width;
			FSlateDrawElement::MakeBox(Out, Layer + 1, Space.ToPaintGeometry(FVector2f(Wide, Wide), FSlateLayoutTransform(FVector2f(At - FVector2D(Wide * 0.5)))), &Sheet->Brush);
		}

		const FSlateFontInfo Small = FCoreStyle::GetDefaultFontStyle("Regular", 11), Large = FCoreStyle::GetDefaultFontStyle("Bold", 15);
		auto Write = [&](const FVector2D& At, const FString& Text, const FSlateFontInfo& Font, const FLinearColor& Colour)
		{
			FSlateDrawElement::MakeText(Out, Layer + 5, Space.ToPaintGeometry(FVector2f(600.f, 40.f), FSlateLayoutTransform(FVector2f(At + FVector2D(1.0)))), Text, Font, ESlateDrawEffect::None, FLinearColor(0.f, 0.f, 0.f, 0.9f));
			FSlateDrawElement::MakeText(Out, Layer + 6, Space.ToPaintGeometry(FVector2f(600.f, 40.f), FSlateLayoutTransform(FVector2f(At))), Text, Font, ESlateDrawEffect::None, Colour);
		};
		auto Disc = [&](const FVector2D& At, double Radius, const FLinearColor& Fill)
		{
			static const FSlateRoundedBoxBrush Round = []() { FSlateRoundedBoxBrush B(FLinearColor::White, FLinearColor(0.f, 0.f, 0.f, 0.85f), 1.5f); B.OutlineSettings.RoundingType = ESlateBrushRoundingType::HalfHeightRadius; return B; }();
			FSlateDrawElement::MakeBox(Out, Layer + 3, Space.ToPaintGeometry(FVector2f(Radius * 2.0, Radius * 2.0), FSlateLayoutTransform(FVector2f(At - FVector2D(Radius)))), &Round, ESlateDrawEffect::None, Fill);
		};

		// Signs, each with its name where there is room for it.
		TArray<FBox2D> Taken;
		ForPoints([&](const FPoint& P)
		{
			const FVector2D At = Middle + View.Find(P.Dir) * Side;
			if (At.X < 0.0 || At.Y < 0.0 || At.X > Whole.X || At.Y > Whole.Y) return;
			const bool bUnder = FVector2D::Distance(At, Pointer) < 12.0;
			Disc(At, bUnder ? 7.0 : 5.0, MapColour(P.Kind));
			const FBox2D Room(At + FVector2D(9.0, -9.0), At + FVector2D(20.0 + 7.5 * P.Name.Len(), 9.0));
			if (!bUnder && Taken.ContainsByPredicate([&](const FBox2D& B) { return B.Intersect(Room); })) return;
			Taken.Add(Room);
			Write(Room.Min, P.Name, Small, FLinearColor(1.f, 1.f, 1.f, 0.95f));
		});
		if (Mark.IsSet())
		{
			const FVector2D At = Middle + View.Find(Mark->Dir) * Side;
			TArray<FVector2f> Ring;
			for (int32 i = 0; i <= 28; ++i) Ring.Add(FVector2f(At + FVector2D(FMath::Cos(i * UE_DOUBLE_TWO_PI / 28), FMath::Sin(i * UE_DOUBLE_TWO_PI / 28)) * 13.0));
			FSlateDrawElement::MakeLines(Out, Layer + 4, Space.ToPaintGeometry(), Ring, ESlateDrawEffect::None, FLinearColor(0.55f, 0.88f, 1.f), true, 2.5f);
		}
		// The player, looking that way.
		{
			const FVector2D At = Middle + View.Find(Here) * Side;
			const double Turn = FMath::DegreesToRadians(Heading(Here, Way));
			auto Tip = [&](double Ahead, double Aside) { return FVector2f(At + FVector2D(FMath::Sin(Turn) * Ahead + FMath::Cos(Turn) * Aside, -FMath::Cos(Turn) * Ahead + FMath::Sin(Turn) * Aside)); };
			const TArray<FVector2f> Arrow = { Tip(13, 0), Tip(-9, 8), Tip(-4, 0), Tip(-9, -8), Tip(13, 0) };
			FSlateDrawElement::MakeLines(Out, Layer + 6, Space.ToPaintGeometry(), Arrow, ESlateDrawEffect::None, FLinearColor(0.f, 0.f, 0.f, 0.9f), true, 6.f);
			FSlateDrawElement::MakeLines(Out, Layer + 7, Space.ToPaintGeometry(), Arrow, ESlateDrawEffect::None, FLinearColor(1.f, 0.95f, 0.4f), true, 3.f);
		}
		if (bPad)
		{
			for (const FVector2D& D : { FVector2D(12.0, 0.0), FVector2D(0.0, 12.0) })
				FSlateDrawElement::MakeLines(Out, Layer + 6, Space.ToPaintGeometry(), TArray<FVector2f>{ FVector2f(Middle - D), FVector2f(Middle + D) }, ESlateDrawEffect::None, FLinearColor::White, true, 2.f);
		}

		// Scale, and what may be done.
		const double Metres = Bar(View.Width), Long = Metres * 100.0 / View.Width * Side;
		const FVector2D Foot(40.0, Whole.Y - 50.0);
		FSlateDrawElement::MakeBox(Out, Layer + 5, Space.ToPaintGeometry(FVector2f(Long, 4.f), FSlateLayoutTransform(FVector2f(Foot))), White, ESlateDrawEffect::None, FLinearColor(1.f, 1.f, 1.f, 0.95f));
		Write(Foot - FVector2D(0.0, 28.0), Distance(Metres), Large, FLinearColor::White);
		Write(FVector2D(40.0, 30.0), TEXT("Carte"), Large, FLinearColor::White);
		if (Mark.IsSet()) Write(FVector2D(40.0, 60.0), FString::Printf(TEXT("Repère : %s, %s"), *Mark->Name, *Distance(FMath::Acos(FMath::Clamp(FVector::DotProduct(Mark->Dir, Here), -1.0, 1.0)) * View.Radius / 100.0)), Small, FLinearColor(0.55f, 0.88f, 1.f));
		Write(FVector2D(Long + 80.0, Whole.Y - 60.0), bPad ? TEXT("Stick gauche : déplacer    RT / LT : approcher, éloigner    A : poser un repère    X : l’enlever    B : fermer")
			: TEXT("Glisser : déplacer    Molette : approcher, éloigner    Clic : poser un repère    Clic droit : l’enlever    M : fermer"), Small, FLinearColor(1.f, 1.f, 1.f, 0.8f));
		return Layer + 8;
	}

	virtual FReply OnMouseWheel(const FGeometry& Space, const FPointerEvent& Event) override
	{
		View.Zoom(FMath::Pow(0.78, Event.GetWheelDelta()), Under(Space, Event));
		return FReply::Handled();
	}
	virtual FReply OnMouseButtonDown(const FGeometry& Space, const FPointerEvent& Event) override
	{
		if (Event.GetEffectingButton() == EKeys::RightMouseButton) { Put(TOptional<FPoint>()); return FReply::Handled(); }
		Dragged = 0.0;
		return FReply::Handled().CaptureMouse(SharedThis(this));
	}
	virtual FReply OnMouseMove(const FGeometry& Space, const FPointerEvent& Event) override
	{
		bPad = false;
		Pointer = Space.AbsoluteToLocal(Event.GetScreenSpacePosition());
		if (!HasMouseCapture()) return FReply::Unhandled();
		const FVector2D By = FVector2D(Event.GetCursorDelta()) / Space.Scale;
		Dragged += By.Size();
		if (Dragged > 5.0) View.Pan(-By / Span(FVector2D(Space.GetLocalSize())));
		return FReply::Handled();
	}
	virtual FReply OnMouseButtonUp(const FGeometry& Space, const FPointerEvent& Event) override
	{
		if (!HasMouseCapture()) return FReply::Unhandled();
		if (Dragged <= 5.0) PutAt(Under(Space, Event), 14.0 / Span(FVector2D(Space.GetLocalSize())));
		return FReply::Handled().ReleaseMouseCapture();
	}
	virtual FReply OnKeyDown(const FGeometry& Space, const FKeyEvent& Event) override
	{
		const FKey K = Event.GetKey();
		bPad = K.IsGamepadKey();
		if (Event.IsRepeat()) return FReply::Handled();
		if (K == EKeys::Escape || K == EKeys::Gamepad_FaceButton_Right || K == PlanetActions::Key(PlanetActions::EAct::Map, false) || K == PlanetActions::Key(PlanetActions::EAct::Map, true))
		{
			// The owner lets go of this: nothing may follow.
			const TFunction<void()> Then = OnClose;
			if (Then) Then();
		}
		else if (K == EKeys::Gamepad_FaceButton_Bottom) PutAt(FVector2D::ZeroVector, 18.0 / Span(FVector2D(Space.GetLocalSize())));
		else if (K == EKeys::Gamepad_FaceButton_Left) Put(TOptional<FPoint>());
		return FReply::Handled();
	}
	virtual FReply OnAnalogValueChanged(const FGeometry&, const FAnalogInputEvent& Event) override
	{
		const FKey K = Event.GetKey();
		const double V = Event.GetAnalogValue();
		if (K == EKeys::Gamepad_LeftX) Stick.X = V;
		else if (K == EKeys::Gamepad_LeftY) Stick.Y = -V;
		else if (K == EKeys::Gamepad_RightTriggerAxis) Pull[0] = V;
		else if (K == EKeys::Gamepad_LeftTriggerAxis) Pull[1] = V;
		else return FReply::Unhandled();
		Lens = Pull[0] - Pull[1];
		bPad |= Stick.Size() > 0.3 || FMath::Abs(Lens) > 0.3;
		return FReply::Handled();
	}

private:
	/** Points on the screen for the width of the view: it fills the shorter side, and the picture runs on beyond. */
	static double Span(const FVector2D& Whole) { return FMath::Max(Whole.X, Whole.Y); }
	FVector2D Under(const FGeometry& Space, const FPointerEvent& Event) const
	{
		const FVector2D Whole(Space.GetLocalSize());
		return (FVector2D(Space.AbsoluteToLocal(Event.GetScreenSpacePosition())) - Whole * 0.5) / Span(Whole);
	}
	void ForPoints(TFunctionRef<void(const FPoint&)> Visit) const
	{
		for (const TArray<FPoint>* Set : { &Points, &Sites }) for (const FPoint& P : *Set) if (Shows(P.Kind, View.Width)) Visit(P);
	}
	void Put(const TOptional<FPoint>& Where)
	{
		Mark = Where;
		if (OnMark) OnMark(Mark);
	}
	void PutAt(const FVector2D& At, double Near)
	{
		FPoint There;
		if (!View.Place(At, There.Dir)) return;
		There.Name = TEXT("lieu choisi");
		ForPoints([&](const FPoint& P)
		{
			const double Away = FVector2D::Distance(View.Find(P.Dir), At);
			if (Away < Near) Near = Away, There = P;
		});
		Put(There);
	}

	void Start(int32 Side)
	{
		if (!Shape) return;
		if (!Asked.IsSet() || Asked->Centre != View.Centre || Asked->Width != View.Width) Fine = 0;
		Asked = View;
		Job = MakeShared<FMapJob, ESPMode::ThreadSafe>();
		Job->View = View;
		// A little more than the screen, so that a short drag shows no edge.
		Job->View.Width *= 1.25;
		Job->Side = Side;
		Async(EAsyncExecution::ThreadPool, [Mine = Job, World = Shape, Sites = Atlas]()
		{
			Mine->Picture = PlanetMap::Paint(*World, Mine->View, Mine->Side, [&]() { return Mine->bStop.load(); });
			if (!Mine->bStop && Sites && Shows(EPoint::Camp, Mine->View.Width / 1.25))
			{
				TArray<PlanetSites::FSite> Found;
				Sites->Near(Mine->View.Centre, Mine->View.Width * 0.6, Found);
				static const EPoint Kinds[] = { EPoint::Camp, EPoint::Dock, EPoint::Strip, EPoint::Ruins, EPoint::Cave };
				for (const PlanetSites::FSite& S : Found) Mine->Sites.Add({ Kinds[int32(S.Kind)], S.Dir, NameOf(Kinds[int32(S.Kind)]) });
			}
			Mine->bDone = true;
		});
	}

	void Take(FMapJob& Done)
	{
		const TSharedPtr<FMapSheet> Sheet = MakeShared<FMapSheet>();
		UTexture2D* Texture = UTexture2D::CreateTransient(Done.Side, Done.Side, PF_B8G8R8A8);
		if (!Texture) return;
		Texture->SRGB = true;
		Texture->Filter = TF_Bilinear;
		Texture->AddressX = Texture->AddressY = TA_Clamp;
		FTexture2DMipMap& Mip = Texture->GetPlatformData()->Mips[0];
		FMemory::Memcpy(Mip.BulkData.Lock(LOCK_READ_WRITE), Done.Picture.GetData(), Done.Picture.Num() * sizeof(FColor));
		Mip.BulkData.Unlock();
		Texture->UpdateResource();
		Sheet->View = Done.View;
		Sheet->Side = Done.Side;
		Sheet->Texture.Reset(Texture);
		Sheet->Brush.SetResourceObject(Texture);
		Sheet->Brush.ImageSize = FVector2D(Done.Side);
		Sheet->Brush.DrawAs = ESlateBrushDrawType::Image;
		// The one before stays underneath while the view moves.
		if (Sheets.Num() > 1) Sheets.RemoveAt(0);
		Sheets.Add(Sheet);
		Sites = MoveTemp(Done.Sites);
		if (Asked.IsSet() && Asked->Centre == Done.View.Centre) Fine = Done.Side;
		Invalidate(EInvalidateWidgetReason::Paint);
	}

	TArray<TSharedPtr<FMapSheet>> Sheets;
	TSharedPtr<FMapJob, ESPMode::ThreadSafe> Job;
	TOptional<FView> Asked;
	int32 Fine = 0;
	double Rest = 0.0, Dragged = 0.0, Lens = 0.0, Pull[2] = { 0.0, 0.0 };
	FVector2D Stick = FVector2D::ZeroVector, Pointer = FVector2D(-100.0);
	bool bPad = false;
};

void FPlanetMapView::Open(APlayerController* PC, AProceduralPlanet& Planet, const FVector& Here, const FVector& Way, const TArray<FPoint>& Points,
	const TOptional<FPoint>& Mark, TFunction<void(const TOptional<FPoint>&)> OnMark)
{
	UGameViewportClient* Viewport = PC && PC->GetWorld() ? PC->GetWorld()->GetGameViewport() : nullptr;
	if (!Viewport || IsOpen()) return;
	Player = PC;
	Root = SNew(SPlanetMap);
	Root->Planet = &Planet;
	Root->Shape = MakeShared<const FPlanetShape>(Planet.GetShape());
	Root->Atlas = Planet.GetAtlas();
	Root->View.Radius = Planet.GetShape().Radius;
	Root->View.Centre = Here;
	Root->View.Width = FMath::Clamp(Width, FView::Least, Root->View.Most());
	Root->Here = Here;
	Root->Way = Way;
	Root->Points = Points;
	Root->Mark = Mark;
	Root->OnMark = MoveTemp(OnMark);
	Root->OnClose = [this]() { Close(); };
	Viewport->AddViewportWidgetContent(Root.ToSharedRef(), 60);
	PC->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Root));
	PC->SetShowMouseCursor(true);
}

void FPlanetMapView::Show(double WidthKm)
{
	Width = WidthKm * 1.0e5;
	if (Root) Root->View.Width = FMath::Clamp(Width, FView::Least, Root->View.Most());
}

void FPlanetMapView::Close()
{
	if (!Root) return;
	Width = Root->View.Width;
	if (APlayerController* PC = Player.Get())
	{
		if (UGameViewportClient* Viewport = PC->GetWorld()->GetGameViewport()) Viewport->RemoveViewportWidgetContent(Root.ToSharedRef());
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
	}
	Root.Reset();
}
