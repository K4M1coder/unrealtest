# L4 : conduite, pièces mobiles et conducteurs (D14, D9, D10)

Banc en jeu sur la planète de 100 km : `sh Scripts/agent/drive_bench.sh` (plages attendues dans le script). Le 2026-12-20,
**10 engins sur 10, deux passages de suite**. Chiffres : `L4_D14_vehicules.json` ; images : `L4_D14_vehicules.jpg`, `L4_D9_conducteurs.jpg`.

| Engin | Vitesse | Arrêt | Rayon de virage | Ce qui lui est propre |
|---|---|---|---|---|
| Vélo | 23 km/h | 4 m | 1,8 m | penche à 40°, pédalier arrêté en roue libre, béquille |
| Moto | 94 km/h | 52 m | 29 m | penche à 40°, cabre à 20°, béquille |
| Voiture | 79 km/h | 26 m | 21 m | glisse de 27° au frein à main, volant 48°, portière 62° |
| Buggy | 79 km/h | 23 à 33 m | 9 à 12 m | suspensions Chaos |
| Voiture de sport | 99 à 109 km/h en 8 s | 31 à 57 m | 52 à 156 m | suspensions Chaos |
| Bateau | 48 km/h | 78 m sur son erre | 23 m | se cabre de 10° puis déjauge, dérape de 18°, moteur orienté de 32° |
| Sous-marin | 35 km/h | 14 m | 21 m | pique de 26°, plonge de 33 m, tient sa profondeur à 4 cm près |
| Hélicoptère | 146 km/h | stationnaire | pivote à 75°/s | monte à 50 km/h, s'incline de 32°, dérive 0,3 km/h commandes lâchées |
| Avion | 1244 km/h plein gaz | | | décolle en 116 m, volets, boucle, tonneau, incliné à 70° |
| Hybride | 126 km/h | | 31 m | coussin d'air à 65 km/h, nacelles qui basculent, train qui rentre |

## Défauts trouvés par le banc, corrigés

- **Descendre du buggy ou de la voiture de sport la projetait à plus de 900 km/h** : le corps du conducteur redevenait solide dans l'habitacle.
- La moto se dressait à 61° sur une berge ; assiette limitée à 45°.
- Conducteur assis dans le vide avant d'atteindre le siège ; mains hors du guidon à fond de braquage ; hauban devant la portière ;
  vue intérieure de l'hybride tournée vers le pilote ; tête et chapeau à travers le toit de la voiture de sport.

## Limites

- Rayon et arrêt de la voiture de sport varient d'un passage à l'autre : terrain de dunes, pas un circuit.
- Les rochers sont retirés de la piste du banc ; le choc contre eux n'est pas mesuré ici.
- Le conducteur ne tourne pas la tête et ne manœuvre pas la poignée des portières.
