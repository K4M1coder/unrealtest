#include "PlanetHud.h"
#include "PlanetKeys.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr float BarWidth = 150.f;

	TSharedRef<STextBlock> HudLine(const char* Style, int32 Size, float Opacity = 0.92f)
	{
		// Readable on snow and on sunlit grass: a dark edge on the large figure, a firm shadow on small text, whose dots an edge would fill.
		FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle(Style, Size);
		if (Size >= 20) Font.OutlineSettings = FFontOutlineSettings(1, FLinearColor(0.f, 0.f, 0.f, 0.45f));
		return SNew(STextBlock).Font(Font).ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, Opacity))
			.ShadowOffset(FVector2D(1.0, 1.0)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.9f));
	}

	/** Room kept around the ring and its label, so that both slots start at its middle. */
	const FSlateBrush* RingBrush()
	{
		static const FSlateRoundedBoxBrush Brush = []()
		{
			FSlateRoundedBoxBrush Ring(FLinearColor(0.f, 0.f, 0.f, 0.f), FLinearColor(0.55f, 0.88f, 1.f, 0.95f), 1.6f);
			Ring.OutlineSettings.RoundingType = ESlateBrushRoundingType::HalfHeightRadius;
			return Ring;
		}();
		return &Brush;
	}

	const FSlateBrush* KeyBrush()
	{
		static const FSlateRoundedBoxBrush Brush(FLinearColor(0.f, 0.f, 0.f, 0.45f), 5.f, FLinearColor(1.f, 1.f, 1.f, 0.75f), 1.f);
		return &Brush;
	}
}

FPlanetHud::FBar FPlanetHud::MakeBar(const TCHAR* Name)
{
	FBar Bar;
	const TSharedRef<STextBlock> Label = HudLine("Bold", 11);
	Label->SetText(FText::FromString(Name));
	Bar.Whole = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(BarWidth).HeightOverride(4.f)
			[
				SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.45f)).Padding(0.f).HAlign(HAlign_Left)
				[
					SAssignNew(Bar.Fill, SBox).WidthOverride(BarWidth).HeightOverride(4.f)
					[
						SAssignNew(Bar.Paint, SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor::White)
					]
				]
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10.f, 0.f, 0.f, 0.f)[Label];
	Bar.Whole->SetVisibility(EVisibility::Collapsed);
	return Bar;
}

void FPlanetHud::Set(const FBar& Bar, const PlanetHudModel::FGauge& Gauge)
{
	if (!Bar.Whole.IsValid()) return;
	Bar.Whole->SetVisibility(Gauge.Opacity > 0.f ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
	if (Gauge.Opacity <= 0.f) return;
	Bar.Whole->SetRenderOpacity(Gauge.Opacity);
	Bar.Fill->SetWidthOverride(FMath::Max(BarWidth * Gauge.Share, 0.5f));
	Bar.Paint->SetBorderBackgroundColor(Gauge.bLow ? FLinearColor(1.f, 0.16f, 0.05f, 1.f) : FLinearColor(1.f, 1.f, 1.f, 0.92f));
}

void FPlanetHud::Create(UWorld* World)
{
	if (!World || !World->GetGameViewport()) return;
	NumberText = HudLine("Regular", 30);
	UnitText = HudLine("Bold", 12, 0.9f);
	DetailText = HudLine("Bold", 13, 0.95f);
	LeadText = HudLine("Bold", 14);
	KeyText = HudLine("Bold", 12);
	PromptText = HudLine("Bold", 14);
	HelpText = HudLine("Regular", 11);
	InfoText = HudLine("Regular", 12);
	RateText = HudLine("Regular", 12);
	RateText->SetJustification(ETextJustify::Center);
	HelpText->SetJustification(ETextJustify::Right);
	Shown.Reset();
	AirBar = MakeBar(TEXT("air"));
	ThrustBar = MakeBar(TEXT("propulsion"));

	KeyCap = SNew(SBorder).BorderImage(KeyBrush()).Padding(FMargin(9.f, 3.f)).HAlign(HAlign_Center)[KeyText.ToSharedRef()];
	KeyCap->SetVisibility(EVisibility::Collapsed);

	MarkName = HudLine("Bold", 13);
	MarkDetail = HudLine("Regular", 11, 0.85f);
	MarkRoot = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SAssignNew(MarkRing, SBox)[SNew(SBorder).BorderImage(RingBrush())]]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10.f, 0.f, 0.f, 0.f)
		[
			SNew(SVerticalBox) + SVerticalBox::Slot().AutoHeight()[MarkName.ToSharedRef()] + SVerticalBox::Slot().AutoHeight()[MarkDetail.ToSharedRef()]
		];
	MarkRoot->SetVisibility(EVisibility::Collapsed);

	Root = SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)[MarkRoot.ToSharedRef()]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(32.f)[InfoText.ToSharedRef()]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(12.f)[RateText.ToSharedRef()]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(36.f, 0.f, 0.f, 30.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)[AirBar.Whole.ToSharedRef()]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)[ThrustBar.Whole.ToSharedRef()]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[NumberText.ToSharedRef()]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(7.f, 0.f, 0.f, 7.f)[UnitText.ToSharedRef()]
			]
			+ SVerticalBox::Slot().AutoHeight()[DetailText.ToSharedRef()]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 90.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[LeadText.ToSharedRef()]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(14.f, 0.f, 10.f, 0.f)[KeyCap.ToSharedRef()]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[PromptText.ToSharedRef()]
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(32.f)[HelpText.ToSharedRef()];
	Root->SetVisibility(EVisibility::HitTestInvisible);
	World->GetGameViewport()->AddViewportWidgetContent(Root.ToSharedRef(), 10);
}

void FPlanetHud::HideWhile(TFunction<bool()> Holds)
{
	if (Root) Root->SetVisibility(TAttribute<EVisibility>::CreateLambda([Holds = MoveTemp(Holds)]() { return Holds() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; }));
}

void FPlanetHud::Destroy(UWorld* World)
{
	if (Root.IsValid() && World && World->GetGameViewport())
	{
		World->GetGameViewport()->RemoveViewportWidgetContent(Root.ToSharedRef());
	}
	Root.Reset();
	KeyCap.Reset();
	MarkRoot.Reset();
	MarkRing.Reset();
	MarkName.Reset();
	MarkDetail.Reset();
	for (TSharedPtr<STextBlock>* Text : { &NumberText, &UnitText, &DetailText, &LeadText, &KeyText, &PromptText, &HelpText, &InfoText, &RateText }) Text->Reset();
	AirBar = FBar();
	ThrustBar = FBar();
}

void FPlanetHud::SetMark(const FVector2D& At, const PlanetHudModel::FMark& Mark, const FString& Name, const FString& Detail)
{
	if (!MarkRoot.IsValid()) return;
	const FVector2D Whole(Root->GetCachedGeometry().GetLocalSize());
	const bool bShown = Mark.Opacity > 0.f && Whole.Y > 1.0;
	MarkRoot->SetVisibility(bShown ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
	if (!bShown) return;
	if (!Name.IsEmpty())
	{
		MarkName->SetText(FText::FromString(Name));
		MarkDetail->SetText(FText::FromString(Detail));
	}
	const double Radius = Mark.Radius * Whole.Y;
	MarkRing->SetWidthOverride(float(Radius * 2.0));
	MarkRing->SetHeightOverride(float(Radius * 2.0));
	MarkRoot->SetRenderOpacity(Mark.Opacity);
	// The label is less high than the smallest ring's row may be: the row is centred on the ring by its own height.
	const double Row = FMath::Max(Radius * 2.0, MarkRoot->GetDesiredSize().Y);
	MarkRoot->SetRenderTransform(FSlateRenderTransform(FVector2D(At.X * Whole.X - Radius, At.Y * Whole.Y - Row * 0.5)));
}

void FPlanetHud::SetInfo(const FString& Info)
{
	if (InfoText.IsValid()) InfoText->SetText(FText::FromString(Info));
}

void FPlanetHud::SetRate(const FString& Rate)
{
	if (RateText.IsValid()) RateText->SetText(FText::FromString(Rate));
}

void FPlanetHud::SetGauges(const PlanetHudModel::FGauge& Air, const PlanetHudModel::FGauge& Thrust)
{
	Set(AirBar, Air);
	Set(ThrustBar, Thrust);
}

void FPlanetHud::Update(const FString& Number, const FString& Unit, const FString& Detail, const FHint& Hint)
{
	if (!NumberText.IsValid()) return;
	NumberText->SetText(FText::FromString(Number));
	UnitText->SetText(FText::FromString(Unit));
	DetailText->SetText(FText::FromString(Detail));
	LeadText->SetText(FText::FromString(Hint.Lead));
	const FString Button = Hint.Act.IsSet() ? PlanetActions::Label(Hint.Act.GetValue()) : FString();
	KeyCap->SetVisibility(Button.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
	KeyText->SetText(FText::FromString(Button));
	PromptText->SetText(FText::FromString(Hint.What));
}

void FPlanetHud::ShowHelp(PlanetActions::EPlace Place, float Dt)
{
	if (!HelpText.IsValid()) return;
	const uint64 Hand = uint64(PlanetActions::InHand());
	Help.Step(uint64(Place) * 4 + Hand, Dt);
	HelpText->SetVisibility(Help.Opacity > 0.f ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
	HelpText->SetRenderOpacity(Help.Opacity);
	// Written again only when the place, the device or the keys change.
	const uint64 Key = PlanetKeys::LayoutId() * 31 + uint64(Place) * 4 + Hand;
	if (Shown.IsSet() && Shown.GetValue() == Key) return;
	Shown = Key;
	HelpText->SetText(FText::FromString(PlanetActions::HelpText(Place)));
}
