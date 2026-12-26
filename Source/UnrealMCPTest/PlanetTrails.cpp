#include "PlanetTrails.h"

void FPlanetTrails::Clear()
{
	Marks.Init(FVector4f(0.f, 0.f, 0.f, 0.f), Count);
	Last.Reset();
	Next = 0;
}

int32 FPlanetTrails::Add(int32 Source, const FVector& Local, double Radius, double Spacing)
{
	if (const FVector* Previous = Last.Find(Source))
	{
		if (FVector::DistSquared(*Previous, Local) < Spacing * Spacing) return INDEX_NONE;
	}
	Last.Add(Source, Local);
	const int32 Slot = Next;
	Marks[Slot] = FVector4f(FVector3f(Local), float(Radius));
	Next = (Next + 1) % Count;
	return Slot;
}
