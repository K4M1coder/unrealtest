---
name: editeur-et-mesures
description: Ouvrir l'editeur des agents (port MCP 8010), jouer en PIE, capturer des vues et mesurer les images par seconde en jeu autonome sur la grande planete (perf_planet, perf_flight, perf_origin).
---

# Editeur des agents et mesures

- Un seul editeur a la fois : `python Scripts/agent/coord.py claim editor`, puis `sh Scripts/agent/start_editor.sh`
  (port MCP 8010 ; 8000 reste l'editeur du titulaire). Ne jamais fermer ni utiliser un editeur qui n'est pas le sien.
- Python dans l'editeur : `sh Scripts/agent/ue.sh script.py` ; jeu : `pie_start.py` / `pie_stop.py` ; fin : `save_quit.py`.
- Captures : `python Scripts/agent/shot.py sortie.jpg` ou `SceneCaptureToolset` ; visites par biome : `visit.py biomes <noms>`.
- Mesures en jeu autonome (editeur ferme), a 100 km par defaut : `sh Scripts/agent/perf_planet.sh [rayon_cm]` (marche, foret, voiture, avion),
  `perf_flight.sh` (vol de grand arc), `perf_origin.sh` (loin de l'origine) ; resultats `Saved/<nom>_<rayon>.json`.
  Un echec Python en jeu fige le processus : le tuer par son identifiant.
- Fin de travail : fermer son editeur, `coord.py release editor`.
