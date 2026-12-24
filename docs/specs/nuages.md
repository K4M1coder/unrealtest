# Spec : nuages à plusieurs étages

Demandes : R114 · Critère : A4 · Tâches : T242, T247

## But
Un ciel crédible n'a pas une seule couche : des cumulus bas, une nappe moyenne moutonnée, des cirrus en altitude. Chacun change avec la
météo, et l'on traverse les trois en montant vers l'espace.

## Règles
`PlanetClouds::StoreysUnder` place les étages sous l'altitude S où commence l'espace (1 900 m sur la planète de départ) :

| Étage | Hauteur | Planète de départ | Rendu |
|---|---|---|---|
| bas, cumulus | base 0,6 km, sommet au plus 0,7 S | 600 à 1 330 m | nuages volumétriques du moteur (`M_PlanetClouds`) |
| moyen, altocumulus | 0,79 S, au plus 5 km | 1 500 m | nappe `M_PlanetHighClouds` |
| haut, cirrus | 0,95 S, au plus 9 km | 1 800 m | nappe `M_PlanetHighClouds` |

- **Couverture** (`SheetsFor`) : ciel clair, des cirrus (45 %) et quelques nuages moyens (30 %) ; elle monte avec la couverture du temps, et la
  pluie ferme l'étage moyen. Elle suit la météo en une douzaine de secondes. À plus de 25 km du joueur, et vue de l'espace, la couverture
  ordinaire (45 et 50 %) remplace peu à peu celle du lieu.
- **Aspect** : systèmes d'une quarantaine de kilomètres, découpés en champs de quelques kilomètres séparés de ciel libre ; cellules pour l'étage moyen, fibres peignées par le vent pour les
  cirrus. Chaque étage dérive à sa vitesse et dans sa direction. Bruit sans période : aucun motif répété. Une octave plus fine qu'un pixel
  n'est pas dessinée.
- **Lumière** : soleil et lune, ciel. Bords lumineux face à l'astre, dessous gris là où c'est épais. Le soleil les éclaire encore un peu
  après son coucher au sol : ils rosissent, puis s'éteignent quand il passe 11° sous l'horizon.
- **Ciel couvert** : au moins 32 échantillons par rayon dans les nuages bas (`r.VolumetricCloud.SampleMinCount`), sinon des anneaux apparaissent.
- **Traversée** : la nappe s'efface de 600 à 60 m de l'œil, elle ne coupe pas la vue comme une vitre.
- Les nuages bas passent devant les nappes vues du sol (brume de nuages du moteur sur les translucides), brume comprise :
  sous la pluie, un arbre lointain n'est jamais plus clair que le ciel derrière lui (`r.VolumetricCloud.ApplyFogLate.CloudOnTranslucent`, T260).
- Aucun nuage sur les mondes sans air, désertiques ou volcaniques (`PlanetAir::HueOf`).

- **Ombre au sol** : les nuages bas ont celle du moteur. Les nappes filtrent la lumière du soleil (`M_PlanetCloudShadow`) en lisant une carte de 40 km
  autour du joueur (`M_PlanetCloudMap` dans `RT_PlanetCloudMap`), dessinée avec le même bruit que le ciel (`sheet_noise.hlsl`) et portée par le
  vent. L'ombre pâlit quand le ciel se ferme, car le soleil est alors déjà affaibli, quand le soleil est rasant, et disparaît de 15 à 30 km de haut.

Réglages d'essai : `planet.CloudsMiddle`, `planet.CloudsHigh` (0 à 1, -1 suit la météo), `planet.CloudsShadow` (0 ou 1).

## Critères d'acceptation
- Étant donné un ciel clair, quand on lève les yeux, alors on distingue des cumulus et des cirrus à des hauteurs différentes.
- Étant donné une montée vers l'espace, alors on traverse trois étages, avec du ciel libre entre eux.
- Étant donné la pluie, alors l'étage moyen est presque fermé.
- De jour, le bleu du ciel a l'épaisseur de celui de la Terre (`PlanetAir::Earthly`, T262, testé) : pas de trou noir entre les nuages.
- Les nappes ajoutent moins de 1 ms par image au sol en 1080p (mesuré le 2026-12-24 : 0,7 ms, `docs/preuves/T242.md`).

- Étant donné des nuages moyens épars, quand on regarde le sol, alors leur ombre s'y voit et avance avec eux, pour moins de 0,3 ms.

## Essais
`CodexMCPTest.Sky.CloudStoreys` ; images et coût : `sh Scripts/agent/clouds_look.sh` ; montée et ombre : `sh Scripts/agent/sky_climb.sh`.

## Hors périmètre
Orages, précipitations sous l'étage moyen.
