#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "PlanetView.generated.h"

/** From one view to the next without a jump (C12, T286): vehicles, orbit, falls, getting up. */
namespace PlanetView
{
	/** An eye told from the body it follows. */
	struct FEye
	{
		FVector From = FVector::ZeroVector;
		FQuat Turn = FQuat::Identity;
		float Fov = 90.f;
	};

	/** Share of the way done after Time out of Length: starts and ends still. */
	double Share(double Time, double Length);

	/** Between two eyes. It goes round the body, and from metres to thousands of kilometres by equal ratios: never through the body, nor all the way in one frame. */
	FEye Between(const FEye& A, const FEye& B, double Share);

	/** Whether the eye jumped in one frame, told from the body: a cut nobody asked for. */
	bool IsJump(const FEye& Before, const FEye& Now);
}

/** The last word on the camera: carries the view that was on screen over to the new one, along with the body, however fast it goes. */
UCLASS()
class UPlanetSmoothView : public UCameraModifier
{
	GENERATED_BODY()

public:
	UPlanetSmoothView();
	virtual bool ModifyCamera(float Dt, FMinimalViewInfo& View) override;

	/** That of this player, made at need. */
	static UPlanetSmoothView* Of(APlayerController* PC);

	/** The next view is reached in this many seconds; 0: at once (a journey, looking through the pilot's eyes). */
	void Ease(double Seconds);

	/** This much further back than the usual view, cm: a parachute is seen whole. Comes and goes gently; asked at every frame. */
	void StandOff(float Cm) { Off = Cm; }

	/** The world was moved under the camera. */
	void Carry(TFunctionRef<FVector(const FVector&)> Place, const FQuat& Turn);

	/** Passages since the start. */
	int32 GetPassages() const { return Passages; }

private:
	TWeakObjectPtr<APawn> Body;
	FVector LastMiddle = FVector::ZeroVector;
	/** Told from the body: what the game wanted, what was shown. */
	PlanetView::FEye Wanted, Shown, Start;
	double Time = 0.0, Length = 0.0;
	TOptional<double> Asked;
	bool bKnown = false;
	float Off = 0.f, OffNow = 0.f;
	int32 Passages = 0;
};
