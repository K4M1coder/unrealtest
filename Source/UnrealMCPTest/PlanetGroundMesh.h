#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "PlanetGroundMesh.generated.h"

/** What a vertex of the ground is in the coarser square: the shape, the light and the colours come from there as the square appears (T319). */
struct FPlanetGroundBefore
{
	/** Height over its own place, cm, along the vertical. */
	float Rise = 0.f;
	FVector3f Normal = FVector3f::ZeroVector;
	FLinearColor Weights = FLinearColor::Black;
	FLinearColor Tint = FLinearColor::White;
};

/** The same for a vertex of the sea: the bed under it and what it does to the water (T319). */
struct FPlanetSeaBefore
{
	/** Way up the bed, cm per cm. */
	FVector3f Uphill = FVector3f::ZeroVector;
	/** Height of the ground, cm, the depth being read from it. */
	float Bed = 0.f;
	/** Turbidity, brown share, openness and room between the crests, 0 to 1. */
	float Turbid = 0.f, Mud = 0.f, Open = 0.f, Apart = 0.f;
	/** Height of the rollers (cm) and mean slope of the bed. */
	float Hs = 0.f, Slope = 0.f;
};

/**
 * A square of the ground. The engine's procedural mesh leaves four texture coordinates to a vertex and sends its triangles anew at each frame. This one
 * carries both looks of the ground, its own and that of the coarser square, blended on the graphics card by one number (custom primitive data
 * BlendSlot, read by build_terrain.py), and its land is drawn from cached commands. Section 0 is the land, the others the sea.
 */
UCLASS()
class UPlanetGroundMesh : public UProceduralMeshComponent
{
	GENERATED_BODY()

public:
	static constexpr int32 BlendSlot = 9;

	/** One for each vertex of section 0, or empty: the square then only has its own look. Set before the section is made. */
	TArray<FPlanetGroundBefore> Before;
	/** The same for the sea and for its skirt, sections 1 and 2. */
	TArray<FPlanetSeaBefore> SeaBefore[2];

	/** 0: its own look; 1: that of the coarser square. */
	void SetBlend(float Share);

	/** Takes the place of the engine's, which expects its own kind of proxy. */
	void SetMeshSectionVisible(int32 Section, bool bShow);

	virtual FPrimitiveSceneProxy* CreateSceneProxy() override;
	/** The blend lasts for hundreds of metres of the way: no motion worth telling the temporal filter. */
	virtual bool SupportsWorldPositionOffsetVelocity() const override { return false; }

private:
	float Blend = 0.f;
};
