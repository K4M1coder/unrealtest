# L3 — parc de véhicules (D10), niveau 1

Date : 2026-12-20. Planète de 100 km, graine 1337, jeu autonome. Commande : `sh Scripts/agent/fleet_look.sh` ; planche `L3_D10_vehicules.jpg`
(chaque machine : à bord, en virage, vue du conducteur, descente). Essais `CodexMCPTest.Fleet.Road` et `.Dive` verts.

| Machine | Vitesse atteinte | Constat |
|---|---|---|
| Vélo | 42 km/h | penche de 31° en virage, suit le sol à 3 cm près |
| Moto | 106 km/h | penche de 34° ; tombe de 10 m en quittant une berge |
| Voiture | 96 km/h | quatre roues, volant, tableau de bord, quatre places |
| Hélicoptère | 288 km/h | monte à 80 m, revient se poser |
| Sous-marin | 60 km/h | plonge à 23 m, remonte, flotte |

Avec le buggy et la voiture de sport (Chaos), l'avion, le bateau et le vaisseau hybride, les dix machines de R22 existent.
Le conducteur reste visible ; **V** passe à ses yeux dans les cinq nouvelles. Image médiane de 16,9 à 19,9 ms.

Défauts corrigés : caméra dans le sol ; moto projetée à 57 m par une berge (une pente de plus de 40° arrête maintenant la machine) ;
sous-marin posé dans une rivière trop peu profonde (il attend en mer, à 13 km de l'arrivée pour cette graine).

Limites :
- formes simples faites par script (`build_fleet.py`), pas des modèles finis : T056 et T057 restent ouvertes ;
- une seule pose assise : les mains ne tiennent ni guidon ni volant, les pieds ne sont pas sur les pédales ;
- avion, bateau et hybride gardent leur forme d'essai, sans intérieur.
