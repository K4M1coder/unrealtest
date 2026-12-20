# L3 — échelles en puissances de dix (D12), niveau 1

Date : 2026-12-20. Commande : `sh Scripts/agent/scales.sh` (deux lancements du moteur, résultat `L3_D12_echelles.txt`).
Huit cartes de 129 × 129 points (`PlanetScales`) : galaxie, système, corps entier, continent (100 km), région (10 km), terrain (1 km),
sol (100 m), détail (10 m). Chacune se calcule seule, depuis la graine et un lieu.

- Moins de 5 ms par carte (limite de l'essai : 100 ms), pour les graines 1337 et 42.
- Empreintes identiques d'un lancement à l'autre, dans l'autre ordre, et depuis une autre copie du monde.
- Même hauteur au centre à toutes les échelles du sol : s'approcher ne déplace rien.

Limites : les cartes ne sont pas encore montrées en jeu ; FastNoise2 n'a pas été essayé (T113 : il faudrait le télécharger, et le
bruit actuel suffit à ces vitesses). Identité vérifiée sur une seule machine.
