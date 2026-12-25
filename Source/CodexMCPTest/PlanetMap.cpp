#include "PlanetMap.h"
#include "Async/ParallelFor.h"

void PlanetMap::FView::Axes(FVector& East, FVector& South) const
{
	// The planet turns about Z: north is where Z rises. At a pole any way is as good.
	const FVector Pole = FMath::Abs(Centre.Z) > 0.99999 ? FVector::ForwardVector : FVector::UpVector;
	const FVector North = (Pole - Centre * FVector::DotProduct(Pole, Centre)).GetSafeNormal();
	South = -North;
	East = FVector::CrossProduct(Centre, North).GetSafeNormal();   // the right hand of who faces north
}

bool PlanetMap::FView::Place(const FVector2D& At, FVector& Dir) const
{
	FVector East, South;
	Axes(East, South);
	const FVector2D Off = At * (Width / Radius);
	const double Angle = Off.Size();
	if (Angle > UE_DOUBLE_PI) return false;
	const FVector Way = Angle > 1.0e-15 ? (East * Off.X + South * Off.Y) / Angle : FVector::ZeroVector;
	Dir = (Centre * FMath::Cos(Angle) + Way * FMath::Sin(Angle)).GetSafeNormal();
	return true;
}

FVector2D PlanetMap::FView::Find(const FVector& Dir) const
{
	FVector East, South;
	Axes(East, South);
	const FVector2D Flat(FVector::DotProduct(Dir, East), FVector::DotProduct(Dir, South));
	const double Across = Flat.Size();
	if (Across < 1.0e-15) return FVector2D::ZeroVector;
	return Flat / Across * (FMath::Atan2(Across, FVector::DotProduct(Dir, Centre)) * Radius / Width);
}

void PlanetMap::FView::Pan(const FVector2D& By)
{
	FVector Next;
	const double Far = 0.45 * Radius * UE_DOUBLE_PI / Width;
	if (Place(By.Size() > Far ? By.GetSafeNormal() * Far : By, Next)) Centre = Next;
}

void PlanetMap::FView::Zoom(double By, const FVector2D& At)
{
	FVector Held;
	const bool bHeld = Place(At, Held);
	Width = FMath::Clamp(Width * By, Least, Most());
	// The ground is curved: once is not enough from afar.
	for (int32 i = 0; bHeld && i < 6; ++i) Pan(Find(Held) - At);
}

double PlanetMap::Contour(double Width)
{
	const double Metres = Width / 100.0;
	return Metres < 1500.0 ? 5.0 : Metres < 6000.0 ? 20.0 : Metres < 25000.0 ? 50.0 : 0.0;
}

double PlanetMap::Bar(double Width)
{
	const double Most = Width / 400.0, Ten = FMath::Pow(10.0, FMath::FloorToDouble(FMath::LogX(10.0, Most) + 1.0e-9));
	return Most >= 5.0 * Ten ? 5.0 * Ten : Most >= 2.0 * Ten ? 2.0 * Ten : Ten;
}

FString PlanetMap::Distance(double Metres)
{
	return Metres < 1000.0 ? FString::Printf(TEXT("%.0f\u00a0m"), Metres) : Metres < 20000.0 ? FString::Printf(TEXT("%.1f\u00a0km"), Metres / 1000.0).Replace(TEXT("."), TEXT(","))
		: FString::Printf(TEXT("%.0f\u00a0km"), Metres / 1000.0);
}

double PlanetMap::Heading(const FVector& Dir, const FVector& Way)
{
	const FVector North = (FVector::UpVector - Dir * Dir.Z).GetSafeNormal(), East = FVector::CrossProduct(Dir, North);
	return FMath::RadiansToDegrees(FMath::Atan2(FVector::DotProduct(Way, East), FVector::DotProduct(Way, North)));
}

const TCHAR* PlanetMap::NameOf(EPoint Kind)
{
	static const TCHAR* Names[] = { TEXT("Point de départ"), TEXT("Véhicule"), TEXT("Feu de camp"), TEXT("Camp"), TEXT("Ponton"), TEXT("Piste"), TEXT("Ruines"), TEXT("Grotte"), TEXT("Cascade"), TEXT("Volcan") };
	static_assert(UE_ARRAY_COUNT(Names) == int32(EPoint::Count), "one name per kind");
	return Names[int32(Kind)];
}

bool PlanetMap::Shows(EPoint Kind, double Width)
{
	const double Km = Width / 1.0e5;
	switch (Kind)
	{
	case EPoint::Start: return true;
	case EPoint::Volcano: case EPoint::Fall: return Km < 160.0;
	case EPoint::Vehicle: case EPoint::Fire: return Km < 40.0;
	default: return Km < 24.0;
	}
}

TArray<FColor> PlanetMap::Paint(const FPlanetShape& Shape, const FView& View, int32 Side, const TFunctionRef<bool()>& Stopped)
{
	// One point more all round: the slopes are read from the neighbours.
	const int32 Wide = Side + 2;
	TArray<float> Heights;
	Heights.SetNumZeroed(Wide * Wide);
	TArray<FColor> Out;
	Out.SetNumZeroed(Side * Side);
	const auto At = [&](int32 I, int32 J, FVector& Dir) { return View.Place(FVector2D((I + 0.5) / Side - 0.5, (J + 0.5) / Side - 0.5), Dir); };
	ParallelFor(Wide, [&](int32 J)
	{
		if (Stopped()) return;
		for (int32 I = 0; I < Wide; ++I)
		{
			FVector Dir;
			if (At(I - 1, J - 1, Dir)) Heights[J * Wide + I] = float(Shape.Height(Dir));
		}
	}, EParallelForFlags::BackgroundPriority);
	if (Stopped()) return Out;
	const double Step = View.Width / Side, Lines = Contour(View.Width) * 100.0;
	ParallelFor(Side, [&](int32 J)
	{
		if (Stopped()) return;
		for (int32 I = 0; I < Side; ++I)
		{
			FVector Dir;
			if (!At(I, J, Dir)) continue;
			const float* H = &Heights[(J + 1) * Wide + I + 1];
			const double Up = *H, East = (H[1] - H[-1]) / (2.0 * Step), South = (H[Wide] - H[-Wide]) / (2.0 * Step);
			const double Water = Shape.WaterLevel(Dir);
			FLinearColor C;
			if (Up < Water && !Shape.IsDry())
			{
				const double Deep = FMath::Clamp((Water - Up) / (Water > 1.0 ? 600.0 : 6000.0), 0.0, 1.0);
				C = FMath::Lerp(FLinearColor(0.16f, 0.42f, 0.47f), FLinearColor(0.012f, 0.055f, 0.13f), float(FMath::Sqrt(Deep)));
			}
			else
			{
				const double Slope = 1.0 / FMath::Sqrt(1.0 + East * East + South * South);
				const FLinearColor W = Shape.Weights(Dir, Up, Slope);
				const EPlanetBiome Biome = Shape.Biome(Dir, Up, W, Slope);
				switch (Biome)
				{
				case EPlanetBiome::Forest: C = FLinearColor(0.055f, 0.13f, 0.045f); break;
				case EPlanetBiome::Grassland: C = FLinearColor(0.17f, 0.26f, 0.08f); break;
				case EPlanetBiome::Savanna: C = FLinearColor(0.36f, 0.30f, 0.12f); break;
				case EPlanetBiome::Desert: case EPlanetBiome::Beach: C = FLinearColor(0.58f, 0.45f, 0.26f); break;
				case EPlanetBiome::Snow: case EPlanetBiome::Glacier: C = FLinearColor(0.78f, 0.82f, 0.86f); break;
				case EPlanetBiome::Volcanic: C = FLinearColor(0.09f, 0.075f, 0.07f); break;
				case EPlanetBiome::Marsh: C = FLinearColor(0.10f, 0.15f, 0.08f); break;
				case EPlanetBiome::HighPlains: C = FLinearColor(0.24f, 0.27f, 0.13f); break;
				default: C = FMath::Lerp(FLinearColor(0.24f, 0.24f, 0.17f), FLinearColor(0.30f, 0.29f, 0.27f), W.R); break;
				}
				if (Shape.IsDry()) C = FLinearColor(0.32f, 0.31f, 0.30f) * Shape.Tint(Biome, Dir);
				// The light of old maps: from the upper left, relief shown more than it is when seen from afar.
				const double Raise = FMath::Clamp(Step / 1500.0, 1.0, 14.0);
				const FVector N = FVector(-East * Raise, -South * Raise, 1.0).GetSafeNormal();
				C *= float(FMath::Clamp(0.35 + 0.92 * FVector::DotProduct(N, FVector(-0.5, -0.5, 0.707)), 0.12, 1.5));
				if (Lines > 0.0)
				{
					const int32 Here = FMath::FloorToInt32(Up / Lines);
					if (Here != FMath::FloorToInt32(H[1] / Lines) || Here != FMath::FloorToInt32(H[Wide] / Lines)) C = C * (Here % 5 == 0 ? 0.55f : 0.76f);
				}
			}
			C.A = 1.f;
			Out[J * Side + I] = C.ToFColorSRGB();
		}
	}, EParallelForFlags::BackgroundPriority);
	return Out;
}
