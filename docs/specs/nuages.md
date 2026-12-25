# Spec : nuages à plusieurs étages

Demandes : R114, R138 · Critère : A4 · Tâches : T242, T247, T287

## But
Un ciel crédible n'a pas une seule couche : des cumulus bas, une nappe moyenne moutonnée, des cirrus en altitude. Chacun change avec la
météo, et l'on traverse les trois en montant vers l'espace.

## Règles
`PlanetClouds::StoreysUnder` place les étages sous l'altitude S où commence l'espace (1 900 m sur la planète de départ) :

| Étage | Hauteur | Planète de départ | Rendu |
|---|---|---|---|
| bas, cumulus | base 0,6 km, sommet au plus 0,7 S | 600 à 1 330 m | nuages volumétriques du moteur (`M_PlanetClouds`) |
| moyen, altocumulus | 0,79 S, au plus 5 km | 1 500 m | en volume jusqu'à 15 km de l'œil, nappe `M_PlanetHighClouds` au-delà |
| haut, cirrus | 0,95 S, au plus 9 km | 1 800 m | de même |

- **En volume** (T287) : `LayerFor` agrandit la couche de nuages du moteur pour qu'elle contienne les trois étages ; `M_PlanetClouds` y découpe l'étage moyen
  et les cirrus (`cloud_volume.hlsl`) avec le même bruit que les nappes (`sheet_noise.hlsl`), pour que le passage de l'un à l'autre ne se voie pas.
  Entre deux étages la densité prudente est nulle : le moteur saute ces échantillons. Vu de très haut (`VolumeShare`), il ne reste que les nappes.

- **Couverture** (`SheetsFor`) : ciel clair, des cirrus (45 %) et quelques nuages moyens (30 %) ; elle monte avec la couverture du temps, et la
  pluie ferme l'étage moyen. Elle suit la météo en une douzaine de secondes. À plus de 25 km du joueur, et vue de l'espace, la couverture
  ordinaire (45 et 50 %) remplace peu à peu celle du lieu.
- **Aspect** : systèmes d'une quarantaine de kilomètres, découpés en champs de quelques kilomètres séparés de ciel libre ; cellules pour l'étage moyen, fibres peignées par le vent pour les
  cirrus. Chaque étage dérive à sa vitesse et dans sa direction. Bruit sans période : aucun motif répété. Une octave plus fine qu'un pixel
  n'est pas dessinée.
- **Lumière** : soleil et lune, ciel. Bords lumineux face à l'astre, dessous gris là où c'est épais. Le soleil les éclaire encore un peu
  après son coucher au sol : ils rosissent, puis s'éteignent quand il passe 11° sous l'horizon.
- **Ciel couvert** : au moins 32 échantillons par rayon dans les nuages bas (`r.VolumetricCloud.SampleMinCount`), sinon des anneaux apparaissent.
- **Traversée** : on entre dans l'étage moyen comme dans une brume ; la nappe s'est effacée bien avant. À l'intérieur, la vue garde un peu de grain.
- Les nuages bas passent devant les nappes vues du sol (brume de nuages du moteur sur les translucides), brume comprise :
  sous la pluie, un arbre lointain n'est jamais plus clair que le ciel derrière lui (`r.VolumetricCloud.ApplyFogLate.CloudOnTranslucent`, T260).
- Aucun nuage sur les mondes sans air, désertiques ou volcaniques (`PlanetAir::HueOf`).

- **Ombre au sol** : les nuages bas ont celle du moteur. Les nappes filtrent la lumière du soleil (`M_PlanetCloudShadow`) en lisant une carte de 40 km
  autour du joueur (`M_PlanetCloudMap` dans `RT_PlanetCloudMap`), dessinée avec le même bruit que le ciel (`sheet_noise.hlsl`) et portée par le
  vent. L'ombre pâlit quand le ciel se ferme, car le soleil est alors déjà affaibli, quand le soleil est rasant, et disparaît de 15 à 30 km de haut.

Réglages d'essai : `planet.CloudsMiddle`, `planet.CloudsHigh` (0 à 1, -1 suit la météo), `planet.CloudsShadow` (0 ou 1), `planet.CloudsVolume` (0 : nappes seules).

## Critères d'acceptation
- Étant donné un ciel clair, quand on lève les yeux, alors on distingue des cumulus et des cirrus à des hauteurs différentes.
- Étant donné une montée vers l'espace, alors on traverse trois étages, avec du ciel libre entre eux.
- Étant donné la pluie, alors l'étage moyen est presque fermé.
- De jour, le bleu du ciel a l'épaisseur de celui de la Terre (`PlanetAir::Earthly`, T262, testé) : pas de trou noir entre les nuages.
- Les nappes ajoutent moins de 1 ms par image au sol en 1080p (mesuré le 2026-12-24 : 0,7 ms, `docs/preuves/T242.md`).

- Les volumes ajoutent moins de 0,5 ms de carte graphique aux nappes (mesuré le 2026-12-25 : 0,12 ms au sol, 1080p, couverture 0,6).
- Étant donné des nuages moyens épars, quand on regarde le sol, alors leur ombre s'y voit et avance avec eux, pour moins de 0,3 ms.

## Essais
`CodexMCPTest.Sky.CloudStoreys` (étages, couche, portée des volumes) ; images et coût : `sh Scripts/agent/clouds_look.sh` ; montée et ombre : `sh Scripts/agent/sky_climb.sh`.

## Hors périmètre
Orages, précipitations sous l'étage moyen.
