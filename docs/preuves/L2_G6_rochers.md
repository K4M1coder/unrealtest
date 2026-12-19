# L2 — rocher brisé par un véhicule (G6), niveau 1

Date : 2026-12-20. Planète de 100 km, jeu autonome, site d'arrivée.

Commande : `AIM=rock DRIVE_S=4 DAYLIGHT=1 sh Scripts/agent/damage_look.sh` : la voiture est tournée vers le rocher le
plus proche, puis roule 4 s à plein gaz (moteur Chaos commandé directement).

Règles (`PlanetDetail`, essai `CodexMCPTest.Detail.RockBreak` vu rouge puis vert, 87 essais verts) :
- au-dessus de 9 m/s, un rocher de moins de 4 m de large se brise ; plus gros, il résiste ;
- il laisse un éclat par 60 cm de largeur, de 3 à 8, qui disparaissent après 40 s.

Mesures (`L2_G6_rochers.json`) : rocher `SM_BF_RockLarge_A` de 3,7 m, pointe de vitesse 69 km/h, 1 rocher brisé,
6 éclats simulés, tous posés au sol. Cinq sont à 4 à 10 m du point de bris, le sixième à 31 m.
Avant l'ajout d'un amortissement, ils roulaient jusqu'à 70 m.

Planche `L2_G6_rochers.jpg` : avant, après, puis le point de bris, où deux éclats sont visibles.

Limites, qui laissent T066 ouverte :
- ce ne sont pas des Geometry Collections : le rocher est remplacé par des copies réduites de lui-même, sans faces de
  cassure, et chaque éclat roule sur une sphère ;
- les falaises font partie du relief et ne se brisent pas ;
- ni poussière ni son ; le rocher revient quand sa cellule est reconstruite.
