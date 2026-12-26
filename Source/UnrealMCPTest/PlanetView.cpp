#include "PlanetView.h"
#include "PlanetSettings.h"

#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"

static TAutoConsoleVariable<int32> CVarSmoothView(TEXT("planet.SmoothView"), 1, TEXT("Changes of view are carried over. 0: plain cuts, for scripts that place the camera."));

namespace
{
	constexpr double ViewLength = 0.5;      // s, a passage nobody set the time of
	constexpr double ViewPull = 0.2;
	constexpr double ViewBeat = 1.0 / 40.0;
	constexpr double ViewJump = 150.0;      // cm in a frame, told from the body
	constexpr double ViewJourney = 1.0e5;   // cm: further than any view of the ground, someone was taken elsewhere
}

double PlanetView::Share(double Time, double Length)
{
	if (Length <= 0.0) return 1.0;
	const double T = FMath::Clamp(Time / Length, 0.0, 1.0);
	return T * T * T * (T * (T * 6.0 - 15.0) + 10.0);
}

PlanetView::FEye PlanetView::Between(const FEye& A, const FEye& B, double Share)
{
	if (Share <= 0.0) return A;
	if (Share >= 1.0) return B;
	FEye Out;
	const double FarA = FMath::Max(A.From.Size(), 30.0), FarB = FMath::Max(B.From.Size(), 30.0);
	const FVector WayA = A.From / FarA, WayB = B.From / FarB;
	const double Far = FMath::Exp(FMath::Lerp(FMath::Loge(FarA), FMath::Loge(FarB), Share));
	// An eye at the very middle of the body has no side: the straight line then.
	if (WayA.Size() < 0.5 || WayB.Size() < 0.5) Out.From = FMath::Lerp(A.From, B.From, Share);
	else Out.From = FQuat::Slerp(FQuat::Identity, FQuat::FindBetweenVectors(WayA, WayB), Share).RotateVector(WayA) * Far;
	Out.Turn = FQuat::Slerp(A.Turn, B.Turn, Share);
	Out.Fov = float(FMath::Lerp(double(A.Fov), double(B.Fov), Share));
	return Out;
}

bool PlanetView::IsJump(const FEye& Before, const FEye& Now)
{
	const double Step = FVector::Dist(Before.From, Now.From);
	return Step > FMath::Max(ViewJump, 0.25 * Before.From.Size());
}

UPlanetSmoothView::UPlanetSmoothView()
{
	Priority = 255;   // after all others
}

UPlanetSmoothView* UPlanetSmoothView::Of(APlayerController* PC)
{
	APlayerCameraManager* Manager = PC ? PC->PlayerCameraManager.Get() : nullptr;
	if (!Manager) return nullptr;
	UCameraModifier* Found = Manager->FindCameraModifierByClass(StaticClass());
	return CastChecked<UPlanetSmoothView>(Found ? Found : Manager->AddNewCameraModifier(StaticClass()), ECastCheckedType::NullAllowed);
}

void UPlanetSmoothView::Ease(double Seconds)
{
	Asked = Seconds;
}

void UPlanetSmoothView::Carry(TFunctionRef<FVector(const FVector&)> Place, const FQuat& Turn)
{
	// The eyes are told from the body: only a turn of the world changes them.
	LastMiddle = Place(LastMiddle);
	for (PlanetView::FEye* Eye : { &Wanted, &Shown, &Start })
	{
		Eye->From = Turn.RotateVector(Eye->From);
		Eye->Turn = Turn * Eye->Turn;
	}
}

bool UPlanetSmoothView::ModifyCamera(float Dt, FMinimalViewInfo& View)
{
	Super::ModifyCamera(Dt, View);
	const APlayerController* PC = CameraOwner ? CameraOwner->GetOwningPlayerController() : nullptr;
	APawn* Now = PC ? PC->GetPawn() : nullptr;
	if (!Now) return false;
	const FVector Middle = Now->GetActorLocation();
	OffNow = FMath::FInterpTo(OffNow, Off, Dt, 1.8f);
	if (OffNow > 1.f) View.Location -= View.Rotation.Vector() * OffNow;
	Off = 0.f;
	const PlanetView::FEye Wish{ View.Location - Middle, View.Rotation.Quaternion(), View.FOV };
	if (Now != Body && !Asked) Asked = ViewLength;
	const bool bBroken = Dt > 0.f && PlanetView::IsJump(Wanted, Wish);
	if (bKnown && CVarSmoothView.GetValueOnGameThread() && (Asked || bBroken))
	{
		// What was on screen, told from the body to follow, which may have been put elsewhere: it stood there a frame ago.
		Start = Shown;
		Start.From += LastMiddle - (Middle - Now->GetVelocity() * Dt);
		// Drawn in by a wall, the eye does not linger in it.
		Length = Asked.Get(Wish.From.Size() < Wanted.From.Size() ? ViewPull : ViewLength);
		Time = 0.0;
		if (Length <= 0.0 || (!Asked && FVector::Dist(Start.From, Wish.From) > ViewJourney)) Length = 0.0;
		else ++Passages;
	}
	Asked.Reset();
	Time += FMath::Min(double(Dt), ViewBeat);   // boarding costs a long frame: it must not eat the passage
	Body = Now;
	LastMiddle = Middle;
	Wanted = Shown = Wish;
	bKnown = true;
	if (Time >= Length)
	{
		View.FOV = PlanetSettings::WidenView(View.FOV);
		return false;
	}
	Shown = PlanetView::Between(Start, Wish, PlanetView::Share(Time, Length));
	View.Location = Middle + Shown.From;
	View.Rotation = Shown.Turn.Rotator();
	View.FOV = PlanetSettings::WidenView(Shown.Fov);
	return false;
}
