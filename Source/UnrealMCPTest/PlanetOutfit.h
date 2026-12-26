#pragma once

#include "CoreMinimal.h"
#include "ProceduralPlanet.h"

/** What the character can wear (C13): dyes for the clothes and accessories laid over them. */
namespace PlanetOutfit
{
	enum class EAccessory : uint8 { Hat, Beanie, Pack, Scarf, Cape, Helmet, Visor, LifePack, Count };

	struct FOutfit
	{
		const TCHAR* Name = TEXT("");
		/** False keeps the clothes as they were made. */
		bool bDyed = false;
		FLinearColor Vest, Sleeves, Trousers, Shoes;
		FLinearColor Main, Trim;      // of the accessories
		TArray<EAccessory> Wears;
	};

	UNREALMCPTEST_API const TArray<FOutfit>& All();
	/** The last one is the space suit: worn by itself where there is no air, never picked by hand. */
	UNREALMCPTEST_API int32 Suit();

	/** The bone that carries an accessory. */
	UNREALMCPTEST_API FName Bone(EAccessory Kind);

	/**
	 * The solid part of an accessory, in the space of the body standing in its reference pose: feet at the origin,
	 * Z up, facing +Y, cm. Colours in the vertices.
	 */
	UNREALMCPTEST_API void Build(EAccessory Kind, const FLinearColor& Main, const FLinearColor& Trim, FPlanetSection& Out);

	/** The hanging part: where its top row is sewn, same space. Empty for what does not hang. */
	struct FHanging { TArray<FVector> Top; double Length = 0.0, Flare = 1.0; int32 Rows = 0; };
	UNREALMCPTEST_API FHanging Hanging(EAccessory Kind);
}
