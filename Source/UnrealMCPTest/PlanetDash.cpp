#include "PlanetDash.h"

namespace PlanetDash
{
	double Value(const FReading& Now, ERead What)
	{
		switch (What)
		{
		case ERead::Speed: return Now.Speed;
		case ERead::Knots: return Now.Speed / 1.852;
		case ERead::Revs: return Now.Revs;
		case ERead::Rotor: return Now.Rotor;
		case ERead::Climb: return Now.Climb;
		case ERead::Altitude: return Now.Altitude;
		case ERead::Heading: return Now.Heading;
		case ERead::Attitude: return Now.Pitch;
		case ERead::Turn: return Now.Turn;
		case ERead::Depth: return Now.Depth;
		case ERead::Power: return Now.Power;
		default: return 0.0;
		}
	}

	double Angle(const FDial& Dial, double Value)
	{
		const int32 Steps = Dial.Marks.Num() - 1;
		if (Steps < 1) return Dial.First;
		for (int32 i = 0; i < Steps; ++i)
		{
			if (Value > Dial.Marks[i + 1] && i + 1 < Steps) continue;
			const double Share = FMath::Clamp((Value - Dial.Marks[i]) / (Dial.Marks[i + 1] - Dial.Marks[i]), 0.0, 1.0);
			return FMath::Lerp(Dial.First, Dial.Last, (i + Share) / Steps);
		}
		return Dial.Last;
	}

	FVector2D Hands(double Metres)
	{
		return FVector2D(FMath::Fmod(FMath::Max(Metres, 0.0), 1000.0) * 0.36, FMath::Fmod(FMath::Max(Metres, 0.0), 10000.0) * 0.036);
	}

	double Revs(EPlanetCraftKind Kind, double Speed, double Top, double Throttle)
	{
		const double Push = FMath::Abs(Throttle);
		switch (Kind)
		{
		case EPlanetCraftKind::Boat: return 0.8 + 4.8 * Push;
		case EPlanetCraftKind::Plane: return 0.8 + 1.9 * FMath::Clamp(Throttle, 0.0, 1.0);
		case EPlanetCraftKind::Motorbike:
		case EPlanetCraftKind::Car: break;
		default: return 0.0;
		}
		const bool bBike = Kind == EPlanetCraftKind::Motorbike;
		const int32 Gears = bBike ? 6 : 5;
		const double Idle = bBike ? 1.3 : 0.9, Most = bBike ? 10.5 : 6.2;
		const double Share = FMath::Clamp(FMath::Abs(Speed) / FMath::Max(Top, 1.0), 0.0, 1.0);
		double Reach = 1.0;
		for (int32 Gear = Gears - 1; Gear > 0 && Share < Reach * 0.72 * 0.92; --Gear) Reach *= 0.72;
		return FMath::Max(Idle + 0.6 * Push, Most * Share / Reach);
	}

	namespace
	{
		FDial Needle(ERead What, double X, double Y, double R, const TCHAR* Unit, TArray<double> Marks, double Red = 0.0)
		{
			FDial D;
			D.What = What;
			D.At = FVector2D(X, Y);
			D.Radius = R;
			D.Unit = Unit;
			D.Marks = MoveTemp(Marks);
			D.Red = Red;
			return D;
		}
		FDial Other(EFace Face, ERead What, double X, double Y, double R, const TCHAR* Unit = TEXT(""))
		{
			FDial D = Needle(What, X, Y, R, Unit, {});
			D.Face = Face;
			return D;
		}
		/** The six every pilot knows, in their usual order. */
		void Six(FPanel& P, double Step, double Row, double R, TArray<double> Speeds, double X = 0.0)
		{
			P.Dials.Add(Needle(ERead::Speed, X - Step, Row, R, TEXT("KM/H"), MoveTemp(Speeds)));
			P.Dials.Add(Other(EFace::Horizon, ERead::Attitude, X, Row, R));
			P.Dials.Add(Other(EFace::Height, ERead::Altitude, X + Step, Row, R, TEXT("ALT M")));
			FDial Turn = Needle(ERead::Turn, X - Step, -Row, R, TEXT("VIRAGE °/S"), { -30, -20, -10, 0, 10, 20, 30 });
			Turn.First = -75.0, Turn.Last = 75.0;
			P.Dials.Add(Turn);
			P.Dials.Add(Other(EFace::Compass, ERead::Heading, X, -Row, R));
			// Nothing at the left, up over it: as on every variometer.
			FDial Climb = Needle(ERead::Climb, X + Step, -Row, R, TEXT("VARIO M/S"), { -40, -20, -10, -5, 0, 5, 10, 20, 40 });
			Climb.First = -240.0, Climb.Last = 60.0;
			P.Dials.Add(Climb);
		}

		TMap<EPlanetCraftKind, FCabin> Build()
		{
			TMap<EPlanetCraftKind, FCabin> Out;
			{
				FCabin& C = Out.Add(EPlanetCraftKind::Bicycle);
				C.Look = -30.0, C.View = 100.0, C.Follow = 0.35;
				FPanel& P = C.Panels.AddDefaulted_GetRef();
				P.Place = FVector(45.0, 0.0, 115.0), P.Lean = 55.0, P.Size = FVector2D(9.0, 7.0), P.Deep = 2.2, P.On = 0;
				P.Dials = { Other(EFace::Digits, ERead::Speed, 0.0, 1.2, 1.5, TEXT("km/h")), Other(EFace::Digits, ERead::Altitude, -2.1, -2.2, 0.6, TEXT("m")),
					Other(EFace::Digits, ERead::Heading, 2.2, -2.2, 0.6, TEXT("°")) };
			}
			{
				FCabin& C = Out.Add(EPlanetCraftKind::Motorbike);
				C.Look = -26.0, C.View = 100.0, C.Follow = 0.35;
				FPanel& P = C.Panels.AddDefaulted_GetRef();
				P.Place = FVector(49.0, 0.0, 111.0), P.Lean = 38.0, P.Size = FVector2D(25.0, 12.0), P.Deep = 4.0, P.On = 0;
				P.Dials = { Needle(ERead::Speed, -6.4, 0.0, 5.3, TEXT("KM/H"), { 0, 20, 40, 60, 80, 100, 120, 140, 160, 180, 200 }),
					Needle(ERead::Revs, 6.4, 0.0, 5.3, TEXT("X1000 TR/MIN"), { 0, 2, 4, 6, 8, 10, 12 }, 10.0) };
			}
			{
				FCabin& C = Out.Add(EPlanetCraftKind::Car);
				C.Look = -17.0;
				FPanel& P = C.Panels.AddDefaulted_GetRef();
				P.Place = FVector(45.0, -36.0, 95.0), P.Lean = 20.0, P.Size = FVector2D(34.0, 13.0), P.Deep = 6.0;
				P.Dials = { Needle(ERead::Speed, -10.4, 0.0, 5.7, TEXT("KM/H"), { 0, 20, 40, 60, 80, 100, 120, 140, 160 }),
					Needle(ERead::Revs, 10.4, 0.0, 5.7, TEXT("X1000 TR/MIN"), { 0, 1, 2, 3, 4, 5, 6, 7 }, 6.0),
					Other(EFace::Digits, ERead::Speed, 0.0, 2.0, 1.5, TEXT("km/h")), Other(EFace::Bar, ERead::Power, 0.0, -3.4, 3.4, TEXT("CHARGE")) };
				FPanel& Q = C.Panels.AddDefaulted_GetRef();
				Q.Place = FVector(44.4, 4.0, 86.0), Q.Lean = 8.0, Q.Size = FVector2D(26.0, 13.0), Q.Deep = 2.0;
				Q.Dials = { Other(EFace::Compass, ERead::Heading, -6.4, 0.0, 5.6), Other(EFace::Digits, ERead::Altitude, 6.0, 2.4, 1.3, TEXT("m")),
					Other(EFace::Digits, ERead::Climb, 6.0, -2.8, 1.0, TEXT("m/s")) };
			}
			{
				FCabin& C = Out.Add(EPlanetCraftKind::Boat);
				C.Look = -22.0, C.View = 96.0;
				FPanel& P = C.Panels.AddDefaulted_GetRef();
				P.Place = FVector(33.0, 0.0, 128.0), P.Lean = 42.0, P.Size = FVector2D(54.0, 15.0), P.Deep = 12.0;
				P.Dials = { Needle(ERead::Knots, -19.5, 0.0, 6.6, TEXT("NOEUDS"), { 0, 10, 20, 30, 40, 50, 60 }), Other(EFace::Compass, ERead::Heading, 0.0, 0.0, 6.6),
					Needle(ERead::Revs, 19.5, 0.0, 6.6, TEXT("X1000 TR/MIN"), { 0, 1, 2, 3, 4, 5, 6, 7 }, 6.0),
					Other(EFace::Digits, ERead::Depth, -9.8, -4.6, 0.9, TEXT("m d'eau")), Other(EFace::Digits, ERead::Heading, 9.8, -4.6, 0.9, TEXT("°")) };
			}
			{
				FCabin& C = Out.Add(EPlanetCraftKind::Plane);
				C.Look = -18.0, C.View = 96.0;
				FPanel& P = C.Panels.AddDefaulted_GetRef();
				P.Place = FVector(69.5, -27.0, 143.0), P.Lean = 6.0, P.Size = FVector2D(46.0, 25.0), P.Deep = 12.0;
				Six(P, 11.6, 6.1, 5.5, { 0, 100, 200, 300, 500, 800, 1200, 2000 }, -5.0);
				P.Dials.Add(Needle(ERead::Revs, 18.6, 7.0, 3.6, TEXT("X1000"), { 0, 1, 2, 3 }, 2.8));
				P.Dials.Add(Other(EFace::Bar, ERead::Power, 18.6, -2.0, 3.2, TEXT("GAZ")));
				// The other seat reads the same.
				FPanel Q = P;
				Q.Place.Y = 23.0;
				Q.Dials.SetNum(6);
				Q.Size.X = 40.0;
				for (FDial& Dial : Q.Dials) Dial.At.X += 5.0;
				C.Panels.Add(Q);
			}
			{
				FCabin& C = Out.Add(EPlanetCraftKind::Helicopter);
				C.Look = -25.0, C.View = 100.0;
				FPanel& P = C.Panels.AddDefaulted_GetRef();
				P.Place = FVector(124.0, -10.0, 125.0), P.Lean = 24.0, P.Size = FVector2D(56.0, 25.0), P.Deep = 16.0;
				Six(P, 12.2, 6.1, 5.7, { 0, 50, 100, 150, 200, 250, 300, 350 }, -8.0);
				P.Dials.Add(Needle(ERead::Rotor, 20.0, 5.0, 6.0, TEXT("ROTOR %"), { 0, 20, 40, 60, 80, 100, 120 }, 110.0));
				P.Dials.Add(Other(EFace::Bar, ERead::Power, 20.0, -7.0, 5.4, TEXT("COUPLE")));
				// The bubble: a strut ahead, the bow over the feet, the roof.
				C.Hoops = { { FVector(78.0, 0.0, 132.0), FVector(111.0, 0.0, 0.0), FVector(0.0, 0.0, 87.0), -55.0, 95.0, 1.7 },
					{ FVector(78.0, 0.0, 132.0), FVector(0.0, 85.0, 0.0), FVector(76.0, 0.0, 64.0), 0.0, 180.0, 1.9 },
					{ FVector(78.0, 0.0, 132.0), FVector(0.0, 85.0, 0.0), FVector(100.0, 0.0, -37.0), 0.0, 180.0, 1.9 } };
			}
			{
				FCabin& C = Out.Add(EPlanetCraftKind::Submarine);
				C.Look = -24.0, C.View = 100.0;
				FPanel& P = C.Panels.AddDefaulted_GetRef();
				P.Place = FVector(157.0, 0.0, 1.0), P.Lean = 40.0, P.Size = FVector2D(58.0, 17.0), P.Deep = 26.0;
				P.Dials = { Needle(ERead::Depth, -20.6, 0.0, 7.4, TEXT("PROFONDEUR M"), { 0, 10, 20, 50, 100, 200, 300 }, 300.0),
					Other(EFace::Compass, ERead::Heading, 0.0, 0.0, 7.4), Needle(ERead::Speed, 20.6, 0.0, 7.4, TEXT("KM/H"), { 0, 10, 20, 30, 40, 50, 60, 70 }),
					Other(EFace::Digits, ERead::Climb, -10.3, -5.4, 0.9, TEXT("m/s")), Other(EFace::Digits, ERead::Heading, 10.3, -5.4, 0.9, TEXT("°")) };
				// Two arms carry the panel from the console under it.
				for (const double Side : { -20.0, 20.0 }) C.Hoops.Add({ FVector(166.0, Side, -24.0), FVector(3.0, 0.0, 20.0), FVector(5.0, 0.0, 0.0), 0.0, 180.0, 1.8 });
				// The window: a ring ahead and the ribs that hold the sphere.
				C.Hoops.Add({ FVector(171.0, 0.0, 0.0), FVector(0.0, 76.0, 0.0), FVector(0.0, 0.0, 76.0), 0.0, 360.0, 2.4 });
				for (const double Around : { 45.0, 135.0, 225.0, 315.0 })
				{
					const double A = FMath::DegreesToRadians(Around);
					C.Hoops.Add({ FVector(110.0, 0.0, 0.0), FVector(97.5, 0.0, 0.0), FVector(0.0, 97.5 * FMath::Cos(A), 97.5 * FMath::Sin(A)), 51.0, 132.0, 2.4 });
				}
			}
			return Out;
		}
	}

	FCabin Open(const FVector& Seat)
	{
		FCabin C;
		FPanel& P = C.Panels.AddDefaulted_GetRef();
		P.Place = Seat + FVector(74.0, 0.0, 45.0), P.Lean = 24.0, P.Size = FVector2D(30.0, 12.5), P.Deep = 6.0;
		P.Dials = { Needle(ERead::Speed, -8.2, 0.0, 5.4, TEXT("KM/H"), { 0, 20, 40, 60, 80, 100, 120, 140 }),
			Needle(ERead::Revs, 8.2, 0.0, 5.4, TEXT("TR/MIN x1000"), { 0, 1, 2, 3, 4, 5, 6, 7 }, 6.0) };
		// The wheel where PlanetRider::InCar puts the hands, its spokes and its column.
		const FVector Hub = Seat + FVector(54.0, 0.0, 42.0), Rise(0.35, 0.0, 0.94), Ahead(0.94, 0.0, -0.35);
		C.Hoops.Add({ Hub, FVector(0.0, 18.0, 0.0), Rise * 18.0, 0.0, 360.0, 1.5 });
		C.Hoops.Add({ Hub + Ahead * 3.0, FVector(0.0, 17.5, 0.0), Ahead * -3.0, 0.0, 180.0, 1.0 });
		C.Hoops.Add({ Hub + Ahead * 3.0, Rise * -17.5, Ahead * -3.0, 0.0, 90.0, 1.0 });
		C.Hoops.Add({ Hub + Ahead * 18.0, Ahead * 16.0, Rise * 1.0, 0.0, 180.0, 2.0 });
		return C;
	}

	const FCabin* Find(EPlanetCraftKind Kind)
	{
		static const TMap<EPlanetCraftKind, FCabin> All = Build();
		return All.Find(Kind);
	}
}
