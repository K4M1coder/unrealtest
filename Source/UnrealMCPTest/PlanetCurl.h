#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlanetCurl.generated.h"

/** What the sea is at one place of a shore, as its mesh draws it. */
struct FPlanetSurfPoint
{
	double Depth = 0.0;      // cm
	double Slope = 0.05;     // of the bed, bounded as in the ocean shader
	double Hs = 0.0;         // offshore height, cm
	double Period = 5.0;     // s
	double Apart = 0.0;      // PlanetRollers::Apart
	double Exposure = 0.0, Turbid = 0.0, Mud = 0.0;
	/** Slope of the bed as a vector, planet space, and its mean around there (PlanetRollers). */
	FVector Fall = FVector::ZeroVector;
	double Mean = 0.05;
};

/**
 * The breaking wave itself (docs/specs/rouleaux.md, R143): a height over the bed can stand up but never fold over. Near the eye each
 * crest gets a skin of its own, a section that steepens, throws its lip forward over a hollow, lands and turns into a roll of froth.
 * The body of that skin is exactly the surface of PlanetSurf: only what hangs in front of the crest is new.
 */
namespace PlanetCurl
{
	/** Points of a section: the back, the top of the lip, then under it and down the face. */
	constexpr int32 Back = 10, Lip = 8, Face = 12;
	constexpr int32 Points = Back + Lip + Face;
	/** Around the anchor on the shore, cm: beyond, the ocean draws its waves alone. */
	constexpr double Reach = 6000.0;
	/** Smaller seas (offshore height, cm) keep their plain rollers. */
	constexpr double Small = 25.0, Full = 40.0;
	/** Behind the crest the ocean makes room over these shares of the wavelength. */
	constexpr double RoomFull = 0.12, RoomEnd = 0.24;

	/** Phase of the crest of PlanetSurf::Profile for its skew; the trough is at minus that. */
	UNREALMCPTEST_API double CrestPhase(double Skew);
	/** Skew of PlanetSurf::Profile. */
	UNREALMCPTEST_API double Skew(double Xi);
	/** Depth (cm) where a wave of this offshore height (cm) starts to break. */
	UNREALMCPTEST_API double BreakDepth(double HsCm);
	/** 0 to 1: crests that have a skin at this depth. */
	UNREALMCPTEST_API double Share(double DepthCm, double HsCm, double Xi);
	/** How far the wave is in its fall: under 0 it steepens, 0 the lip leaves the crest, 1 it lands, then froth. The lip falls in the time
	 *  a stone would, while the wave runs on over the bed. */
	UNREALMCPTEST_API double Age(double DepthCm, double Slope, double HsCm, double HeightCm);
	/** How far the lip is thrown, in wave heights: little on a flat beach, over a hollow on a steeper one. */
	UNREALMCPTEST_API double Throw(double Xi);

	struct FWave
	{
		double Crest = 50.0, Trough = -50.0;   // cm from the still sea
		double Front = 500.0;                  // from the crest to the trough on the plain roller, cm
		double Age = 0.0, Throw = 1.0;
		double Rough = 0.0;                    // -1 to 1: no two stretches alike
		double Whole = 1.0;                    // 0: a plain wave, as the ocean draws it
	};
	/** The front of the section: X to the shore from the crest, Y up, cm; how white each point is. */
	UNREALMCPTEST_API void Section(const FWave& Wave, TArrayView<FVector2D> Out, TArrayView<float> White);
	/** When the waves reach each place of a strip of shore (rows from the land, StepCm apart, going out to sea), as a phase: 0 at the edge of the
	 *  water, more further out. Worked out from the time the wave takes over the depth, evened from row to row: the crests follow the coast, however
	 *  uneven its bed. Keep: 1 where rollers run, 0 on land and behind it. Depth in cm, 0 on land. */
	UNREALMCPTEST_API void Travel(TConstArrayView<float> Depth, int32 Rows, int32 Steps, double StepCm, double Period, TArrayView<float> Phase, TArrayView<float> Keep);
	/** How much the ocean lowers itself towards the trough under a skin, at a phase past the crest (radians, more is further out). */
	UNREALMCPTEST_API double Room(double Past, double Crest);
	/** From the ocean to the skin and back: below a half the skin only rises through the sea, a plain wave like it; then the sea lowers itself
	 *  as the lip and the roll take shape. */
	UNREALMCPTEST_API double Handed(double Skin);
	/** Normal of a point of the skin. Thin water lets the light through: under the lip it is not the black of a ceiling. */
	UNREALMCPTEST_API FVector Facing(const FVector& Over, const FVector& Down, const FVector& Up);
	/** Which of the skins draws the crest of this number, below zero in the first seconds of a game. */
	UNREALMCPTEST_API int32 Slot(double Number, int32 Slots);
}

/** Skins of the crests on the nearest shore. */
UCLASS()
class UNREALMCPTEST_API UPlanetCurl : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Shore: planet direction of a place near the edge of the water; bOn false folds everything. */
	void Show(class AProceduralPlanet& Planet, const FVector& Shore, const FVector& Sea, bool bOn);

	/** The rollers of the strip near the eye: they replace those of PlanetSurf by Share. Cm over the sea; Dir and Time as for the planet. */
	bool LiftAt(const FVector& Dir, double Radius, double Time, double& Lift, double& Share) const;

	/** Crests with a skin now, rows whose lip is in the air, rows of froth, and milliseconds spent last frame (tests in the running game). */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	FVector4 GetState() const { return State; }

	/** The sea in front of the shore: offshore height, cm, slope of the bed, depth where it breaks, cm, and period, s. */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	FVector4 GetSea() const;

	/** Where the lip hangs highest, world space; zero: nowhere. */
	UFUNCTION(BlueprintPure, Category = "Planet|Test")
	FVector GetLip() const { return LipAt; }

private:
	static constexpr int32 Rows = 81;
	static constexpr int32 Steps = 84;
	static constexpr int32 Slots = 6;
	static constexpr double RowGap = 160.0;
	static constexpr double StepGap = 100.0;
	static constexpr double Landward = 2000.0;

	struct FSample
	{
		float Phase = 0.f, Rise = 0.f, Skew = 0.f, K = 0.f, Crest = 0.f;   // Rise: half the height, cm
		float Skin = 0.f, Keep = 0.f, Broken = 0.f, Slope = 0.05f;       // Skin: PlanetCurl::Share; Keep: how much of the sea here is the strip's
		FPlanetSurfPoint At;
		bool bSea = false;
	};
	struct FStrip
	{
		FVector Dir = FVector::UpVector, Sea = FVector::ForwardVector, Along = FVector::RightVector;   // planet space
		TArray<FSample> Samples;
		double Made = -100.0;
		float Period = 5.f;
		bool bReady = false;
	};
	FStrip Now, Next;
	int32 NextRow = -1;

	UPROPERTY(Transient)
	TObjectPtr<class UProceduralMeshComponent> Mesh;
	bool bUsed[Slots] = {};
	FVector4 State = FVector4(0.0, 0.0, 0.0, 0.0);
	FVector LipAt = FVector::ZeroVector;
	/** How far a storm lifts the sea there, cm. */
	double Tide = 0.0;
	/** The drops thrown where a lip lands: one cloud, on the crest that breaks over the longest stretch. */
	UPROPERTY(Transient)
	TObjectPtr<class UNiagaraComponent> Spray;
	struct FLanding { FVector Sum = FVector::ZeroVector; int32 Count = 0, First = 0, Last = 0; double High = 0.0; };
	FLanding Landing;
	void Splash(class AProceduralPlanet& Planet, double Time);

	void Survey(class AProceduralPlanet& Planet, const FVector& Shore, const FVector& Sea, double Time);
	void Build(class AProceduralPlanet& Planet, double Time);
	void Finish(double Radius);
	void Fold();
	/** Tells the ocean where to make room. */
	void Tell(double Size);
};
