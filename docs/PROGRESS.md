# Journal

## Reprendre ici

État au 2026-12-13 (05 h) : compilation et 35 tests sur 35, scénario d’allures réussi. Branche
`agent/claude/T088-climat-biomes` (elle porte tout le travail du jour), `master` et `main` au même point.

Fait le plus récemment : météo (T090), humidité et neige (T096 à T098), personnages (T099, partiel), eau trouble
et lacs (T100), panneau d’informations touche I (T107), graine `-PlanetSeed=N` (T102), traînée
d’entrée atmosphérique et caméra retenue pendant les chutes (T109, `PlanetReentry`).
Essais en jeu : `visit.py weather | water | waters | biomes <noms>`.

Reste, ordre proposé (`tasks.py next` liste d’abord T058 et T060, plus anciennes, à revérifier) :
1. T099 : véhicules (voile presque invisible sur la tout-terrain, rien sur les maillages Nanite) ; G18 à 1.
2. Fait : menu de lancement (T103, `PlanetMenu`, spec `docs/specs/menu-lancement.md`) ; `planet.MenuPlay N` le valide sans souris.
3. Traînée à enrichir (Niagara, son), à essayer en avion (G24 à 2). T110 non reproduite (`docs/preuves/T110.md`).
   Usine agentique : `docs/FABRIQUE.md` (R57), à faire avancer avec les tâches du jeu.
4. R52, R55, R51 : système solaire. Spec d’abord (T104, ébauche `docs/specs/systeme-solaire.md`).
5. Performance (mesurer le coût de la journée : voile, matériaux, brouillard ; 20 à 22 ms avant), végétation
   sous-marine (T091), faune visible (T092), audit S-001.

Univers (R58 à R60, spec `docs/specs/systeme-solaire.md`) : T114 origine flottante, puis T115 échelle 1 % (planète de
64 km), T113 essai de bruit. À confirmer par le titulaire : 64 km et non 6 000 km, écarts entre étoiles.
T114 fait (`docs/preuves/T114.md`) ; nage et escalade rejouées avec recentrage.

Demandes : `docs/DEMANDES.md` (R62), à compléter à chaque message ; `tasks.py check` le contrôle. Tâches
ajoutées T119 à T141.

Pièges appris : le monde descend à chaque saut (limite du moteur désactivée par la planète) ; après un saut,
replacer le soleil une fois le recentrage passé ; `find_biome` renvoie zéro quand rien n’existe.

Cadre de reprise : essai à froid par un Codex noté 4/10 ; restent `verify.sh` incomplet, réservations non liées
à une tâche, amorçage sur une autre machine.

Questions au titulaire, sans réponse : modèles animaux et véhicules (Fab) ou remplacements ; fluidité ou détail ;
cible prototype solo Windows sans réseau.
Non vérifié : sons de biome, pluie sans son, ligne d’eau sur le personnage en jeu.

## Entrées (la plus récente en haut)

### 2026-12-13 — Claude (verify.sh, sécurité, rétro-spécification)
- `verify.sh` complet (commits, LFS, tests, compilation, scénario, journaux dans `Saved/Verify/`), rc=0.
- Il a trouvé une compilation complète cassée (nom masqué), corrigée. Piège : la compilation partielle ne suffit pas.
- Plugins de pilotage de l’éditeur réservés à l’éditeur (ils auraient été livrés avec le jeu).
- `describe` (usine) essayé à l’aveugle avec Claude (`docs/preuves/T118.md`). Codex échoue : modèle
  `gpt-6.3-astra` refusé par le compte, à régler dans `~/.codex/config.toml` par le titulaire.
- Piège : mon environnement pose `NoDefaultCurrentDirectoryInExePath`, ce qui masque des détournements.

### 2026-12-13 — Claude (usine : couverture, vérité des tâches, installation)
- `factory/` : `check` (T117) et `install`/`uninstall` (T132), 29 tests, essayés depuis une copie hors dépôt.
- T129 bloquée : les Blueprints du personnage référencent Mover.
- Suite de l’usine : T133 (outils existants), T118 puis T134 (rétro-spécifications), T135, T136, T137.

### 2026-12-13 — Claude (rejeu des essais en jeu)
- Déplacements et véhicules rejoués (`docs/preuves/rejeu-20261213.md`), aussi avec recentrage permanent.
- T011, T013 à T016, T019, T021 closes. Deux échecs venaient des essais (bateau vers la côte, enchaînement du dérapage).
- Piège : une capture dans la végétation ne prouve rien ; `clear_shot` la masque.

### 2026-12-13 — Claude (origine flottante)
- Défaut : le joueur n’était déplacé que posé sur la planète ; en saut, elle reculait sous lui. Corrigé, commit 5de0783.
- Piège : déplacer l’acteur emporte déjà les corps d’un ragdoll ; les déplacer en plus les décale deux fois.
- T114, T116, T141 closes.

### 2026-12-13 — Claude (registre des demandes)
- Les messages de la conversation relus ; 75 demandes dans `docs/DEMANDES.md`, chacune liée à une exigence, une
  tâche ou un critère. Contrôle ajouté à `tasks.py check` (10 tests sur 10).
- Ajouts : R62, critères E14, E15, F16 à F19, G25, tâches T119 à T141. Corrections : cahier (plusieurs planètes
  n’est plus hors périmètre, biomes, véhicules, rayon), T058, T060, T099 remises à faire, T101 après T115.
- Fidélité des reformulations non relue par un autre agent (T139).

### 2026-12-13 — Claude (météo en jeu ; cadre de reprise)
- `PlanetWeather` (testé) et `PlanetSky` : nuages qui se ferment, soleil et image ternis, brouillard, pluie,
  neige. `planet.Weather` 1, 2, 3 force un temps ; les quatre ont été vus en jeu. Pluie sans son.
  Pièges : le brouillard par défaut est noir, donc invisible sous cette atmosphère ; l’exposition automatique
  annule un soleil assombri.
- Jeton Android retiré et plugin désactivé ; aucun jeton recréé au redémarrage. L’ancien reste dans
  l’historique Git.
- Cadre relu : scripts de jeu et de capture entrés dans le dépôt ; `ue.sh` échoue désormais quand le script
  échoue et accepte un commentaire contenant `.py`.
- Écart de ma part : éditeur et tâche non réservés pendant une partie de la séance.

### 2026-12-13 — Claude, avec Codex et un second Claude par ACP
- Climat et biomes (`FPlanetShape`) : fosses, volcans, marais, hauts plateaux ; 15 valeurs testées sur 3 graines.
- Sol teinté par biome, végétation propre (93 entrées sur la carte). `FindBiome` sert aux visites et aux essais.
  Vu en jeu : 13 biomes. Volcan : le personnage arrive bien ; les vues depuis l’orbite d’une première visite
  venaient sans doute d’une frappe dans la fenêtre de jeu (non prouvé).
- Faune (agent Claude) : table et règles. Renommé `EMedium` en `EHabitat` (conflit avec les cheveux).
- Scénarios (agent Codex) : corrigés pour la distance (recentrage), le clavier AZERTY (touches désignées par
  leur position QWERTY) et le chemin de carte sous Git Bash. Deux passes au relevé identique.
- Particules : 0,7 ms mesuré avant de les retirer de l’éclairage indirect ; à remesurer.
- Délégation : `npx acpx@0.25.0 <codex|claude> exec`, chacun dans sa copie (`git worktree`), sans build ni éditeur.

### 2026-12-13 — Claude (texture du sol, essais de performance)
- Retour du titulaire : texture d’herbe au sol étirée. Corrigé dans `build_materials.py`, vu après redémarrage.
- Essais proposés par Opus sur la performance : aucun gain utile (tableau dans `PERF.md`).

### 2026-12-13 — Claude (sons par biome)
- Oiseaux et insectes synthétisés selon le biome sous la caméra (règles et signal testés). Non écoutés.

### 2026-12-13 — Claude (herbe rase, ombres du feuillage)
- Demande du titulaire : l’herbe n’est pas toujours haute. `FPlanetShape::GrassGrowth` (testée) : plaques rases
  d’au plus 11 cm, touffes triplées dans le tapis pour couvrir le sol. Vu en jeu.
- Ombres du feuillage figées pendant le vent : -0,5 ms.

### 2026-12-13 — Claude (rivières ; océan réparé)
- **Correction.** Depuis c90d75d, `M_PlanetOcean` ne compilait plus au chargement : la mer était dessinée avec le
  matériau par défaut. Les captures « eau transparente » venaient de la session de construction, et la barre
  sombre venait surtout de là. `delete_all_material_expressions` laisse les nœuds de sortie personnalisés.
  Toujours vérifier un matériau après redémarrage.
- Rivières (`FPlanetShape::River`, test `RiversCutTheLowlands`) : vues en jeu, eau transparente, nage.
- Mer : 19,5 ms (et non 17,0). Une trace discrète reste visible sous l’eau près d’une jointure.

### 2026-12-13 — Claude (mesures en mer et en vol)
- `perf_scenes.py` : mer 17,0 ms (95e centile 18,8), vol 16,7 ms (18,6). Pires images 55 et 38 ms : à-coups
  à analyser avec Insights.

### 2026-12-13 — Claude (ambiance sonore, réglage des cheveux)
- `PlanetAmbience` : niveaux (règles testées) et synthèse par bruit filtré dans un `USynthComponent`.
- Vérifié en jeu autonome par enregistrement de la sortie. En PIE, l’enregistrement reste muet (même avec un
  son du projet) : ne pas s’y fier. Personne n’a encore écouté le mixage.
- `planet.HairSimulation 0` : 18,1 ms au lieu de 19,5.

### 2026-12-13 — Claude (barre sombre en mer : diagnostic)
- La barre disparaît quand on masque la section mer : c’est bien l’eau. Caméra à la ligne d’eau (altitude -1 cm),
  matériau à double face ; la barre dépasse l’horizon, donc probablement une crête de houle vue par la tranche.
- Essai rejeté : jupe de mer repliée sous la cellule voisine, sans effet démontré. Ne pas recommencer sans
  une prise à houle figée.

### 2026-12-13 — Claude (allures à pied, T010)
- Scénario `gait` ajouté à `playtest.py` : il injecte les actions Enhanced Input de GASP (les touches simulées
  de `PlanetInput` ne les atteignent pas). Course 500, sprint 700, accroupi 225, saut, rebord de 2 m : vus.
- Non jugé : fluidité des transitions, animation de saut d’obstacle sur un mur bas.
- Performance : leviers mesurés dans `PERF.md` ; 16,7 ms demande un arbitrage visuel du titulaire.

### 2026-12-12 — Claude (herbe au loin, T083)
- Cinquième strate (touffes larges, 150 m, sans ombre) sur les mêmes cellules que la couverture du sol ; le
  gouverneur ne réduit plus les strates d’herbe sous 0,8. L’herbe suit la neige peinte par le sol.
- Vu en PIE : prairie dense au sol et depuis 25 m de haut. 19,5 ms en jeu seul (+0,3 ms). Non mesuré en
  déplacement ni en vol ; pas de vue sur une très grande plaine (le point de départ est surtout enneigé).

### 2026-12-12 — Claude (eau transparente et courants, T077, T078)
- `PlanetWaves::Current` (testée) et même formule dans le shader. En Single Layer Water, l’entrée Opacité
  couvre la surface : la laisser à l’écume, sinon l’eau reste opaque.
- Vu en jeu : bateau, nage, plongée. Défaut restant : sous l’eau, une barre sombre à l’horizon (jointure de
  morceaux de mer). Vagues de rivage non refaites ; pas de rivières. Performance en mer non mesurée.

### 2026-12-12 — Claude (tapis d’herbe, T076)
- Strate 3 : cellules de 18 m dans 35 m, petites touffes Nanite sans ombres ni présence dans le tracé de rayons.
- Capture en jeu : prairie dense ; +0,7 ms. Essai seulement à l’arrêt : pas encore mesuré en déplacement.

### 2026-12-12 — Claude (veille, extensions, travail à plusieurs, R38 à R40)
- `Scripts/agent/coord.py` (réservations, notes, reprise ; 8 tests) et garde dans `ue.sh`, `build.sh`,
  `start_editor.sh`. Procédures communes dans `docs/procedures/` ; `GEMINI.md` et `QWEN.md` renvoient à `AGENTS.md`.
  Essayé avec ce seul agent : aucun essai réel avec un autre fournisseur.
- Veille herbe dans `docs/veille/herbe.md` (`Scripts/agent/yt.py`). Démo Unity non identifiée.
- 14 extensions du marketplace officiel installées (actives à la prochaine session) ; `clangd` manque.

### 2026-12-12 — Claude (cheveux longs, vent commun, profilage, R31 à R37)
- Coupe longue (copie de la coupe MetaHuman) liée au visage, simulée. Piège : surcharger les réglages d’un groom
  désactive la simulation sans `SolverSettings.bEnableSimulation`.
- Vent commun branché dans six matériaux maîtres tiers (inactif hors jeu : `MPC_PlanetWind.Enabled` = 0).
  Piège : en mode Jeu, l’enregistrement d’assets échoue en silence ; `build_wind.py` l’exige arrêté.
- Tests 15/15. Image 18,3 ms (voir `PERF.md`). Nouvelles demandes R31 à R37 inscrites.

### 2026-12-12 — Claude (essai complet, clavier, dérapage, nouvelles demandes)
- Essai scripté : tous les scénarios passent. La voiture « immobile » butait sur le véhicule voisin : sites de
  départ espacés de 12 m. Rebond mural : l'essai appuyait trop tard ou trop tôt.
- QWERTY/AZERTY par position physique (`PlanetKeys`), dérapage (6° sans frein à main, 35° avec). Tests 12/12.
- R19 à R30, critères G, B11-B13, C13, D8-D10, E9, A9, F7 ; inventaire des assets (`ASSETS.md`).

### 2026-12-12 — Claude (déplacements, contenus, crash)
- Règles pures `PlanetMoves`, entrées simulables `PlanetInput`, HUD séparé, plongée, rebond mural, EVA. Tests 7/7.
- Animations nage / surplace / escalade générées, glissade sans root motion, bateau, avion, hybride
  (`build_assets.py`) ; MetaHuman Kellan affiché en jeu.
- **Crash** dès ~80 m de marche : couper la simulation physique d'une voiture Chaos lointaine. Un premier
  diagnostic (corps d'instances au recentrage) était faux. Les voitures lointaines sont maintenant détruites
  puis recréées. La collision des instances reste limitée aux cellules proches (mémoire).
- R18 (niveaux de détail de l'orbite au grain) : spec, critères A8, B10, E8, tâches.

### 2026-12-12 — Claude (ingénierie et premier essai en jeu)
- Règles d'ingénierie, domaine, specs, README, changelog, version 0.1.0, critères F.
- Premier PIE : personnage au sol, 546 tuiles, 9 000 à 19 000 instances, voitures, ~51 images/s (indicatif).
- TDD sur `PlanetShape` : neige à 30 % des terres et relief hors bornes ; corrigés, 4/4 tests.
- La carte doit être reconstruite (`build_map.py`) quand le point de départ change.
- Incident Git : signature 1Password refusée une fois puis changement de branche éditeur ouvert (fichiers
  verrouillés). Aucune perte ; trois `.uasset` non commités d’avant session restaurés depuis leur sauvegarde.

### 2026-12-12 — Claude (cahier des charges et suivi)
- Demandes R12-R16 ajoutées : rendu Unrecord, richesse GTA 6 / Genesis, déplacements Apex, plongée, EVA.
- `docs/CAHIER_DES_CHARGES.md`, `docs/tracking.json`, `Scripts/agent/tasks.py` ; TASKS et CRITERIA générés.
- Carte créée (38 espèces) ; la capture montre ciel et nuages mais pas de terrain (0 tuile).

### 2026-12-12 — Claude (suite)
- Module complet compilé (code de sortie 0). `SandboxCharacter_CMC` restauré (b6839eb) ; il ne contient pas
  `BP_PlanetaryWalkComponent`. Les deux voitures Chaos se chargent.
- Manquent aux voitures : textures de carrosserie de la sportive, quelques assets d'interface non critiques ;
  `SM_SportsCar` n'a aucune collision simple.
- `ProceduralPlanet` transmet le centre de chaque tuile au matériau (CustomPrimitiveData 0-2).
  **À recompiler** (éditeur fermé) avant de juger le texturage.
- Matériaux créés : terrain 613 instructions, océan 319.

### 2026-12-12 — Claude
- Gameplay : `PlanetCharacterComponent`, `PlanetCraft`, recentrage de la planète, falaises.
- Modèle Véhicule d'Epic copié dans `Content/Vehicles` et `Content/VehicleTemplate`.
- Première version du module compilée ; unity build désactivé dans `TerrainDesigner.Build.cs` (conflit de noms).
- `bRemoteExecution=True` ajouté à `DefaultEngine.ini`.
- Décision : garder le personnage CMC (déjà : sprint, accroupi, saut, traversée, `Ragdoll_Start/End`).
- Aucune anim de nage/escalade dans le projet : à générer. Glissade : `Animations/Slide`, montages en `DefaultSlot`.
- Les `.uasset` modifiés au début de session sont sauvegardés (dossier temporaire) et restent non commités.
- Aucun commit fait : l'utilisateur ne l'a pas demandé.
