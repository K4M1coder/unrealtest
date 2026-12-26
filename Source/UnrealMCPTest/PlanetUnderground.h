#pragma once

#include "CoreMinimal.h"

/**
 * The medium under the ground (T256, docs/specs/sous-terre.md): what a place in the rock keeps of the outside. Worked out
 * once per frame for the viewer (UPlanetSitesComponent) and read by every system. No simulation: water does not flow here.
 */
namespace PlanetUnderground
{
	struct FAround
	{
		/** What is left of the outside, 1 in the open to 0 in the depths: daylight, wind, voices. */
		double Outside = 1.0;
		/** Thickness of the rock overhead, cm. */
		double Roof = 0.0;
		/** Water in the rock and in the air, 0 dry to 1 streaming. */
		double Damp = 0.0;
		/** Loudness of the stream of the cave, 0 none to 1 at the foot of its fall. */
		double Stream = 0.0;
		/** Where the mist of the outside begins, cm from the viewer: past the whole cave once one is in it. */
		double FogStart = 0.0;
	};

	/** Share of the weather that gets through that much rock, 1 at the surface. */
	UNREALMCPTEST_API double Infiltration(double RoofCm);

	/** Water in the rock. Surface: what the ground above holds, 0..1. Soak: the recent rain on it, 0..1 (StepSoak).
	 *  The same sum is written in the rock material (build_cave.py). */
	UNREALMCPTEST_API double Damp(double Surface, double RoofCm, double Soak);

	/** Rain that has sunk into the ground above after Seconds: minutes to soak in, longer to drain; frost lets none in. */
	UNREALMCPTEST_API double StepSoak(double Before, double Rain, double TemperatureC, double Seconds);

	/** How far the drop of one stalactite has fallen at Time, cm; negative when there is none in the air. */
	UNREALMCPTEST_API double Drop(int32 Index, double Time, double Damp, double HeightCm, double Gravity = 980.0);
}
