<!-- Fichier généré par Scripts/agent/tasks.py depuis docs/tracking.json : ne pas modifier. -->

# Critères de succès

**Note** : 0 absent · 1 écrit ou créé, non testé · 2 vérifié en jeu · 3 atteint la référence visée.
Un critère est acquis à partir de 2, avec une preuve (capture, mesure, essai en jeu).

**6 / 48 critères acquis.**

## A. Rendu (référence : Unrecord)

| ID | Critère vérifiable | Note | Preuve ou état |
|---|---|---|---|
| A1 | Matériaux PBR sans répétition visible à 2 m comme à 200 m (triplanaire multi-échelle, normales) | 1 | matériaux en jeu ; répétition à contrôler de près |
| A2 | Lumen (GI et reflets) et ombres virtuelles actifs, aucune zone noire ou brûlée | 1 | réglés dans la carte |
| A3 | Exposition et étalonnage « caméra réelle » (contraste local, flou de mouvement, vignettage discret) | 1 | post-process posé |
| A4 | Ciel physique, nuages volumétriques, perspective atmosphérique cohérents du sol à l'orbite | 2 | captures sol et orbite 0.1.0 |
| A5 | Eau crédible vue de dessus (vagues, profondeur, écume) | 1 | matériau créé |
| A6 | Rendu sous-marin (teinte, atténuation, lumière, particules) | 0 |  |
| A7 | Aucun défaut flagrant : fissures de LOD, apparition brutale, flottement d'objets, scintillement | 0 |  |

## B. Environnements (The Forest, GTA 6, Star Citizen Genesis)

| ID | Critère vérifiable | Note | Preuve ou état |
|---|---|---|---|
| B1 | Relief varié : montagnes, falaises, plaines, plages, fonds marins | 2 | capture orbite 0.1.0 (continents, côtes, montagnes) |
| B2 | Au moins 5 biomes reconnaissables (plage, désert, prairie, forêt, roche, neige) | 1 | `PlanetShape` |
| B3 | Forêt dense à trois strates (herbe, sous-bois, arbres), au moins 30 espèces | 1 | 38 espèces configurées |
| B4 | Détails au sol : rochers, troncs, souches, branches, fleurs | 1 | partiel |
| B5 | Végétation animée par le vent | 0 |  |
| B6 | Fonds marins peuplés (rochers, végétation aquatique) | 0 |  |
| B7 | Points d'intérêt générés (PCG) : camp, quai, piste, ruines | 0 |  |
| B8 | Ambiance vivante : sons par biome, effets Niagara (feuilles, pollen, embruns, poussière) | 0 |  |
| B9 | Végétation et terrain lointains visibles (pas de « calvitie » au-delà de 700 m) | 0 |  |

## C. Déplacements (Apex, The Forest, Star Citizen)

| ID | Critère vérifiable | Note | Preuve ou état |
|---|---|---|---|
| C1 | Un seul système de déplacement (CharacterMovement + `SandboxCharacter_CMC`) | 1 | autres systèmes pas encore retirés |
| C2 | Marcher, courir, sprinter, s'accroupir, sauter avec animations fluides (motion matching) | 1 | PIE : marche 350 cm/s et saut vérifiés ; sprint et accroupi non testés |
| C3 | Glissade Apex : élan conservé, accélération en descente, direction contrôlable | 1 | glissade simple codée |
| C4 | Saut glissé et enchaînements conservant l'élan (slide-hop), contrôle aérien | 0 |  |
| C5 | Rebond mural (wall bounce) | 0 |  |
| C6 | Franchissement et rétablissement automatiques (mantle, vault) | 1 | traversée GASP |
| C7 | Escalade de parois avec animation dédiée | 1 | code écrit, animation absente |
| C8 | Nage en surface avec animation | 1 | code écrit, animation absente |
| C9 | Nage sous-marine : plonger, remonter, direction 3D, animation, souffle | 0 |  |
| C10 | EVA en orbite : apesanteur, propulsion 6 axes, combinaison, rentrée et atterrissage | 0 |  |
| C11 | Ragdoll et relevé | 1 | PIE : ragdoll puis relevé changent d'état ; visuel non contrôlé |
| C12 | Transitions sans à-coups entre tous les états | 0 |  |

## D. Véhicules et échelle planétaire

| ID | Critère vérifiable | Note | Preuve ou état |
|---|---|---|---|
| D1 | Véhicule terrestre pilotable (Chaos) | 1 | PIE : deux voitures apparaissent ; conduite non testée |
| D2 | Véhicule marin | 1 | code écrit, maillage absent |
| D3 | Véhicule volant | 1 | code écrit, maillage absent |
| D4 | Véhicule hybride (sustentation et vol) | 1 | code écrit |
| D5 | Monter et descendre de chaque véhicule sans blocage | 1 | code écrit |
| D6 | Tour complet de la planète sans perte de gravité ni chute sous le sol | 1 | recentrage codé |
| D7 | Passage continu sol → orbite → sol, sans chargement | 0 |  |

## E. Interface, performance, qualité

| ID | Critère vérifiable | Note | Preuve ou état |
|---|---|---|---|
| E1 | HUD minimaliste : vitesse, altitude, action contextuelle, oxygène/propulsion si utile | 1 | HUD Slate codé |
| E2 | Au moins 60 images/s en 1080p au sol en forêt sur la machine cible (Arc Pro B60) | 0 | indication seulement : ~51 images/s en PIE éditeur, protocole à définir |
| E3 | Au moins 60 images/s en vol et en orbite | 0 | non mesuré |
| E4 | Aucun à-coup de plus de 50 ms en se déplaçant (streaming du terrain et de la végétation) | 0 |  |
| E5 | 15 minutes de jeu sans crash ni erreur répétée dans le journal | 0 |  |
| E6 | Aide des touches en jeu, clavier/souris et manette | 1 | touche H |
| E7 | Nanite pour les maillages denses, Niagara et PCG utilisés ; MetaHuman en personnage | 1 | Nanite (végétation) seul |

## F. Ingénierie

| ID | Critère vérifiable | Note | Preuve ou état |
|---|---|---|---|
| F1 | Chaque fonctionnalité a une spec avec critères d’acceptation avant son code | 1 | modèle et spec planète |
| F2 | Tests automatisés du domaine qui passent (`test.sh`) | 2 | test.sh : 4/4 |
| F3 | Une branche par agent, rebasée puis fusionnée ; `master` compile | 2 | branche agent/claude fusionnée dans master (avance rapide) ; build et tests 4/4 |
| F4 | README, changelog et version sémantique tenus et cohérents | 2 | tasks.py check |
| F5 | Sécurité : accès éditeur local seulement, aucun secret dans le dépôt | 2 | liaison 127.0.0.1 et TTL 0 (source UE) ; contrôle des secrets avant commit |
| F6 | Budget de performance défini et mesuré à chaque version | 1 | budget écrit, rien de mesuré |

## Historique

| Date | Acquis | Total |
|---|---|---|
| 2026-12-12 | 6 | 48 |
