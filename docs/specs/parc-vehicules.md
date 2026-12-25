# Parc de véhicules

Demande : R22 · Critère : D10 · Tâches : T056, T057

- `PlanetFleet` (pur, testé) : fiche de chaque machine (forme, siège, roues, hélices, vitesses) et conduite. `APlanetCraft` l'applique.
- Formes : `Scripts/ProceduralPlanet/explorer/build_fleet.py`. Les places du siège, des roues et des hélices y sont les mêmes que dans `PlanetFleet.cpp`.
- Sol : vitesse selon moteur, pente et eau ; virage limité par l'empattement puis par l'adhérence (0,85 g) ; les deux-roues penchent
  de l'angle qui équilibre le virage. Au-delà de 40° de pente, le terrain est un mur.
- Hélicoptère : le rotor doit être lancé pour porter, et il faut de l'air. Sous-marin : tient sa profondeur, flotte le pont sorti.
- Commandes : avancer et tourner ; Espace et C pour monter et descendre ; Maj pour aller plus vite ; V pour la vue du conducteur.
- Suite (niveau 2) : vrais modèles avec intérieur, mains et pieds posés, sons, suspension.

## Matière des engins (T267)

`M_Paint` est écrite par `build_paint.py`, sans image ni coordonnées de texture. Le métal et la rugosité de chaque peinture décident du grain :
métal au-dessus de 0,9, cuir entre 0,5 et 0,7 de rugosité, plastique au-delà, vernis sinon. Un grain disparaît quand un pixel le couvre. Contrôle :
`sh Scripts/agent/paint_look.sh`. Ne pas vider cette matière par script : l'éditeur s'arrête ; le script garde ses nœuds.
