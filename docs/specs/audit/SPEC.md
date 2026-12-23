# Spécification d'exécution de l'audit

> Document issu de l'audit du 13/12 sous UE 5.8 ; confronter ses tâches au suivi et au code actuels avant exécution.

Document de travail des agents. Il transforme les écarts, corrections et ajouts de `EVALUATION.md` en livrables. Une déclaration statique n'est jamais une preuve runtime : seule la vérification indiquée sous chaque tâche permet de la déclarer terminée.

## Standard du projet

### Architecture et conventions

- Carte cible unique : `/Game/ProceduralPlanet/PlanetExplorer`. `Planet_3km` est supprimée (R107).
- La planète tourne sous le joueur (`Recenter`) afin que l'axe vertical reste Z. Ne jamais ajouter de gravité radiale.
- Mouvement joueur unique : `CharacterMovementComponent` et `SandboxCharacter_CMC`. `Mover`, `ChaosMover`, `MoverExamples` et toute CVar associée sont retirés sauf dérogation écrite et test d'absence de second contrôleur.
- Le domaine pur est dans `PlanetShape` (graine, relief, eau, biomes) ; le Monde dans `ProceduralPlanet` (tuiles, collision, végétation, recentrage) ; les Actions dans `PlanetCharacterComponent` ; les véhicules dans `PlanetCraft`/Chaos. Aucun appel UE dans les règles pures.
- Toute règle modifiée reçoit d'abord un test Automation déterministe. Les données réglables (biomes, espèces, météo, véhicules, mouvements, assets) sont versionnées dans des DataAssets/DataTables avec version de générateur, unités et identifiants stables.
- Pas de chemin absolu, nom d'asset ou événement Blueprint implicite dans la logique. Préférer références souples, interfaces typées, sockets et tags/bitmasks aux chaînes de caractères.
- Les builders ne créent ou ne remplacent que sous `/Game/ProceduralPlanet`, ont un dry-run/manifest et ne suppriment rien hors de ce périmètre.

### Définition de terminé

Une tâche est terminée seulement si : code et données sont relus ; tests unitaires/intégration ciblés passent ; build et tests adaptés passent éditeur fermé ; scénario reproductible, capture et métriques sont archivés ; critères numériques ci-dessous passent sans charge concurrente ; provenance/licence des assets est complète ; l'intégrateur met à jour le suivi via `tasks.py` et le journal. Les fonctionnalités marquées « aucune action » dans la matrice n'ont pas de travail produit, mais conservent leur preuve de couverture existante.

### Budgets et mesures

- Machine et protocole : Windows 11, Arc Pro B60, 1920×1080, standalone, même profil qualité, warm-up documenté. Mesurer sol, forêt dense, mer, vol et orbite.
- Budget global : moyenne et P95 <= 16,7 ms ; P99 rapporté ; aucun hitch > 50 ms pendant 15 min. Rapporter GPU/Game/Render, mémoire, tuiles, instances, backlog et temps d'upload.
- Plafonds initiaux : <= 700 tuiles, <= 60 000 instances, <= 12 Go processus, <= 2 ms/frame d'upload ; collision churn < 10 cellules/s. Cheveux <= 1,0 ms cible (2,2 ms maximum transitoire justifié), végétation réactive <= 0,8 ms, vagues/sillage local <= 0,5 ms, végétation sous-marine <= 1,0 ms.
- Chaque run a un `run-id`, seed, commit, carte, résolution, RHI, profil, CSV, résumé, captures et trace Insights. Ne jamais profiler avec compilation, éditeur, builder, téléchargement, autre benchmark ou agent qui charge la machine.

### Sécurité, assets et licences

- Aucun secret, jeton, donnée personnelle ni valeur de configuration sensible dans code, docs, logs ou captures. Ne jamais recopier un secret existant.
- MCP et Python distant : boucle locale uniquement, développement seulement, adresse non-loopback refusée, désactivés en Shipping, timeout et journal horodaté. Pas de code arbitraire distant sans liste blanche.
- Un asset référencé par `PlanetExplorer` possède source, licence, version, auteur/fournisseur, chemin, hash ou identifiant, capture, verdict, responsable et tâche de remplacement s'il est provisoire. Aucun placeholder sans tâche. Les licences Epic/Marketplace/Fab/Cargo/KitBash3D sont vérifiées avant import ou publication.
- Les plugins ont rôle, version, licence, propriétaire, référence ou justification et test de démarrage. Les plugins editor/dev sont exclus de Shipping.

### Tests, suivi et délégation

- Écrire test rouge, implémenter, simplifier. Un bogue corrigé reçoit un test. `scenario.sh`/scénario standalone est l'oracle fonctionnel ; `playtest.py` sert aux validations visuelles.
- Un seul éditeur et une seule compilation à la fois : réserver `editor` via `coord.py`; libérer immédiatement après. Réserver aussi tâche et asset binaire ; un seul agent modifie `.uasset`/`.umap`.
- Un sous-agent reçoit une tâche, un périmètre de fichiers, une commande de validation et un livrable lisible par machine. Il ne modifie ni suivi ni journal. L'intégrateur fait `coord.py status`, handoff/claim, puis consigne la preuve.
- Chaque agent travaille sur son worktree/branche. Pas de build avec l'éditeur ouvert ; pas de mesure sous charge ; pas de commit, rebase ou fusion sans autorisation de l'intégrateur.

## Lots ordonnés

| Lot | Objectif | Tâches |
|---|---|---|
| L0 — preuves et garde-fous | Baseline, sécurité, suivi, dépendances et assets | S-001 → S-002/S-003 → S-004 → S-005 |
| L1 — socle planète performant | Quadtree, LOD, relief, biomes, eau, végétation et météo | S-006 → S-007 → S-008/S-009 → S-010 |
| L2 — monde riche et vivant | Sous-marin, traces, destruction et faune | S-011 → S-012 |
| L3 — avatar et exploration | CMC, actions, HUD, animation, véhicules et EVA | S-013 → S-014/S-015 → S-016 → S-017 |
| L4 — validation de sortie | Régression, packaging, bilan de qualité et performance | S-018 |

## Tâches

Corrections précises de chaque fonctionnalité, tâche par tâche : [SPEC_DETAIL.md](SPEC_DETAIL.md).

### S-001 — Baseline de preuve, mesures et outillage de replay

**Fonctionnalités :** F-015, F-036, F-047, F-124, F-125, F-126, F-127, F-128, F-129, F-130, F-131, F-132, F-133.  
**Priorité :** P0.  
**Dépendances :** aucune.  
**Fichiers :** `Scripts/agent/perf.py`, `perf_scenes.py`, `insights.ps1`, `scenario.sh`, `playtest.py`, `Source/CodexMCPTest/PlanetScript*`, `Tests/*`, `docs/PERF.md`.  
**Étapes :**

1. Définir cinq scènes, seed, caméra, warm-up et profil de qualité immuables ; produire un run-id et manifest par exécution.
2. Étendre le rapport aux moyenne/P50/P95/P99, 1 % low, pire hitch, CPU/GPU/Render, mémoire, tuiles, instances et backlog ; archiver CSV, Insights et captures.
3. Versionner le schéma de scénario, rejeter métrique/clé inconnue, ajouter unités, seed/carte/version et sorties non écrasables.
4. Remplacer la cadence ralentie par pas fixe/rattrapage borné ; ajouter assertions d'altitude, action, possession, collision, frametime et recentrage.
5. Créer 12 scénarios standalone (allures, pente, nage, recentrage, véhicule, EVA, QWERTY/AZERTY), trois répétitions chacun ; unifier leur rapport et code de sortie.
**Critères d'acceptation chiffrés :** cinq scènes et 12 scénarios rapportent toutes les métriques ; 3 répétitions donnent distance ±1 % et événements ±1 frame ; 10 exécutions conservent 10 paires CSV/résumé ; un scénario faux donne un diagnostic unique complet.  
**Vérification :** `sh Scripts/agent/test.sh`, puis `sh Scripts/agent/scenario.sh <scenario>` et rapport Insights des cinq scènes, éditeur fermé sauf validation visuelle réservée.  
**Parallélisable :** oui, avec S-002/S-003 ; fichiers et mesures exclusifs, aucune autre charge pendant les benchmarks.  
**Effort :** L.

### S-002 — Sécuriser les accès de développement et les builders

**Fonctionnalités :** F-002, F-017, F-135, F-136, F-137.  
**Priorité :** P0.  
**Dépendances :** aucune.  
**Fichiers :** `.mcp.json`, `Config/DefaultEngine.ini`, `Scripts/agent/ue*.py`, `Scripts/agent/ue.sh`, `Scripts/ProceduralPlanet/**`.  
**Étapes :**

1. Ajouter contrôles loopback, profil Development, timeout, audit horodaté et refus Shipping à MCP/Python distant ; supprimer chemin de projet codé en dur.
2. Ajouter smoke test `initialize` puis lecture inoffensive <2 s, test de refus non-local et vérification Shipping sans service distant.
3. Rendre les builders non destructifs : dry-run, manifest des sorties, racine paramétrable, sauvegarde/confirmation et barrière `/Game/ProceduralPlanet`.
4. Isoler le prototype TerrainDesigner, éliminer ses chemins absolus et documenter qu'il ne modifie pas la carte cible tant qu'il n'est pas validé.
**Critères d'acceptation chiffrés :** 100 % des adresses hors boucle locale refusées ; smoke local <2 s ; 0 asset hors périmètre créé/écrasé ; trois OBJ de test sans discontinuité >1 cm.  
**Vérification :** tests de scripts, scan de configuration Development/Shipping, dry-run sur copie propre.  
**Parallélisable :** oui, sans lancer l'éditeur en même temps qu'un autre agent.  
**Effort :** M.

### S-003 — Assainir plugins, dépendances et workflow multi-agent

**Fonctionnalités :** F-001, F-010, F-011, F-038, F-039, F-040, F-134, F-140.  
**Priorité :** P1.  
**Dépendances :** S-001 pour les preuves de run.  
**Fichiers :** `CodexMCPTest.uproject`, `Config/DefaultEngine.ini`, `Scripts/agent/coord.py`, `tasks.py`, `sbom.py`, `docs/DEPENDANCES.md`, procédures.  
**Étapes :**

1. Scanner les références C++/assets et établir matrice plugin : rôle, version, licence, propriétaire, build de démarrage, runtime/editor ; supprimer Mover concurrent et CVar associée.
2. Ajouter garde automatisée : `PlanetExplorer` contient exactement un CMC autoritaire et zéro composant Mover ; vérifier Shipping sans plugin editor/dev non justifié.
3. Rendre la coordination atomique et auditable (PID/hôte, branche, TTL, handoff append-only) ; ajouter essai à deux worktrees et gabarit de livraison sous-agent.
4. Documenter bootstrap Python/Git, interfaces externes et exemples d'E/S afin qu'un opérateur sans mémoire ni fournisseur particulier puisse reprendre.
5. Régénérer inventaire/SBOM avec taille cuite, références carte et écarts ; ne pas introduire de licence inconnue.
**Critères d'acceptation chiffrés :** 100 % des plugins actifs justifiés/testés ; 0 Mover ; deux worktrees ne partagent jamais `editor`/asset dans 100 essais ; handoff après TTL <5 min ; inventaire stable à <1 % sur deux exécutions.  
**Vérification :** tests `coord.py`, scan plugins/Asset Registry, démarrage propre et package Shipping, `tasks.py check`.  
**Parallélisable :** oui avec S-002, sauf modifications de `.uproject` réservées à un seul agent.  
**Effort :** L.

### S-004 — Registre d'admission et sourcing des assets

**Fonctionnalités :** F-025, F-030, F-037, F-046, F-139.  
**Priorité :** P0.  
**Dépendances :** S-003.  
**Fichiers :** `docs/ASSETS.md`, registre machine-lisible nouveau, scripts Asset Registry, `docs/veille/**`.  
**Étapes :**

1. Créer le registre canonique par asset référencé : source, licence, version, hash, capture, verdict, responsable, tâche et remplacement.
2. Scanner `PlanetExplorer` et échouer si entrée incomplète ou placeholder sans tâche ; définir budgets texture/triangles/LOD/Nanite/collision/intérieur.
3. Établir scorecards et trois candidats sourcés pour véhicule, vêtement, grotte et destruction ; demander droits/téléchargements avant import.
4. Produire fiche de la démo Unity et de deux tutoriels : source/date, trois techniques transférables, limites/licences et essai UE mesuré.
**Critères d'acceptation chiffrés :** 100 % des références de carte recensées ; 0 placeholder sans tâche ; 15 assets game-ready approuvés remplacent 3 prototypes et 5 rochers ; 3 candidats par manque R22/R24/R28/R29.  
**Vérification :** scan Asset Registry, revue captures et audit du registre ; aucune acquisition sans licence confirmée.  
**Parallélisable :** oui ; sourcing documentaire seulement, import réservé après décision du titulaire.  
**Effort :** L.

### S-005 — Référence visuelle et profils de rendu modernes

**Fonctionnalités :** F-004, F-012, F-138.  
**Priorité :** P0.  
**Dépendances :** S-001, S-004.  
**Fichiers :** `Config/DefaultEngine.ini`, profils de scalabilité, scènes/captures de référence, scripts de profilage.  
**Étapes :**

1. Décomposer les références Unrecord/Forest/GTA/Genesis en grille de 12 critères et trois scènes licenciables (sous-bois, pluie, nuit).
2. Établir matrice système/asset/mesure pour DX12 SM6, Lumen, VSM, Niagara, PCG, MetaHuman et HairStrands ; distinguer activé de réellement utilisé.
3. Mesurer les permutations et créer profils B60 qualité/repli ; désactiver le ray tracing s'il n'améliore pas la scène dans le budget.
4. Capturer baseline et comparaisons côté-à-côté ; n'augmenter aucun contenu avant coût par passe connu.
**Critères d'acceptation chiffrés :** 3 captures 1080p avec >=10/12 critères humains ; chaque technologie a asset actif + capture de profil ; GPU <=16 ms ou repli documenté.  
**Vérification :** cinq rapports S-001, log de détection runtime et revue humaine des captures.  
**Parallélisable :** non pendant mesures ; préparation de grille parallèle possible.  
**Effort :** L.

### S-006 — Stabiliser le streaming cube-sphère, LOD et recentrage

**Fonctionnalités :** F-003, F-018, F-048, F-049, F-050, F-051, F-052, F-053, F-054, F-055, F-056, F-057, F-099.  
**Priorité :** P0.  
**Dépendances :** S-001.  
**Fichiers :** `PlanetShape*`, `PlanetDetail*`, `ProceduralPlanet*`, tests associés.  
**Étapes :**

1. Versionner graine/générateur et paramètres ; ajouter parent/voisins inter-faces, limites de niveau, tests de 12 coutures et spawn/téléportation avec sweep capsule.
2. Passer le LOD à l'erreur écran, équilibrer voisins, frustum+horizon, prélecture directionnelle et statistiques de faux culling.
3. Ajouter annulation/version de génération, priorités caméra/vitesse, budgets par ms, pool HISM et eviction sans attente game thread.
4. Scinder collision/rendu, pré-activer devant mouvement, enregistrer riders dynamiques et vérifier conservation position/orientation/vitesse sur 100 recentrages.
5. Gouverner CPU+GPU par ordre LOD lointain/ombres/groom, sans réduire l'herbe proche sous 80 %.
**Critères d'acceptation chiffrés :** <=700 tuiles, <=60 000 instances, upload <=2 ms ; 0 fissure dans 100 captures ; 0 patch sous horizon ; déplacement 20 m/s 15 min sans frame upload >50 ms, mémoire <=12 Go ; 100 recentrages <1 cm/<0,1°/<1 cm/s.  
**Vérification :** Automation de clés/coutures/graine/recentrage, scénarios sol-vol-orbite-téléportation, cinq mesures S-001.  
**Parallélisable :** non : même système de streaming et mesure exclusive.  
**Effort :** XL.

### S-007 — Relief, sol, biomes et hydrographie déterministes

**Fonctionnalités :** F-024, F-042, F-043, F-058, F-059, F-060, F-061, F-062, F-063, F-064, F-065, F-066, F-067, F-068, F-069, F-070, F-071, F-072, F-073, F-074, F-075, F-076, F-077, F-078.  
**Priorité :** P1.  
**Dépendances :** S-006.  
**Fichiers :** `PlanetShape*`, données biome/espèces, matériaux terrain, tests.  
**Étapes :**

1. Externaliser seuils, noms et palettes dans données versionnées ; normaliser poids sol, séparer plage/désert/marais/volcan et ajouter attributs humidité/granulométrie/fertilité.
2. Ajouter macrorelief/érosion déterministe, normales selon LOD, joints/morphing et cartes de fracture/pente ; préserver les seeds par version.
3. Générer drainage/bassins, cours connectés, largeur/débit/vitesse, lacs et cascades ; relier courant, audio, matériau et navigation.
4. Définir contrat de contenu minimal pour les 15 biomes (sol, teinte, végétation/faune), écotones, densités et règles spécifiques forêt/prairie/côte/altitude/fosse.
5. Concevoir volumes SDF locaux pour trois grottes traversables sans étendre une heightfield ; valider collision/culling/streaming.
**Critères d'acceptation chiffrés :** 15 biomes >0,1 % sur 3 graines ; poids normalisés 1±0,01 ; 5 rivières sur 2 km sans remontée, 1 cascade vers mer, 2 lacs ; 3 grottes de 50 m ; aucune discontinuité normale >15° hors falaise.  
**Vérification :** tests de propriétés sur 5–20 graines, carte de couverture, parcours et captures collision ; scénario hydrologique reproductible.  
**Parallélisable :** partiel : données de biome et tests peuvent précéder intégration relief/eau.  
**Effort :** XL.

### S-008 — Contrat unique eau, houle, rivage et turbidité

**Fonctionnalités :** F-023, F-034, F-035, F-084, F-085, F-087.  
**Priorité :** P0.  
**Dépendances :** S-006, S-007.  
**Fichiers :** `PlanetWaves*`, `ProceduralPlanet*`, matériaux eau, Niagara, tests.  
**Étapes :**

1. Créer `FWaterSample` unique (hauteur, normale, vitesse, profondeur, turbidité) partagé CPU/shader ; générer paramètres plutôt que dupliquer constantes.
2. Coupler vent, bathymétrie, courants, rivières et shoaling ; produire crête/shore mask et écume.
3. Injecter positions/vitesses/rayons nageur/bateau dans une grille locale 64×64 m de stamps ; ajouter wake, ripple, spray et éviction bornée.
4. Corriger surfaces/jointures sous-marines, absorption/scattering/turbidité par profondeur et rendre caméra/collision cohérentes.
**Critères d'acceptation chiffrés :** écart CPU/rendu <=2 cm sur 1 000 points/60 s ; bateau/nageur courant ±5 cm/s ; sillage <0,2 s, visible >=3 s, <=0,5 ms GPU ; mire visible à 1/5/20 m sans damier 30 s ; P95 mer <=16,7 ms.  
**Vérification :** tests formules, scénario bateau+nageur+plongée, captures rivage/sous-eau et rapport de mer.  
**Parallélisable :** non : contrat partagé CPU/matériau/FX.  
**Effort :** XL.

### S-009 — Végétation, HISM et vent partagé

**Fonctionnalités :** F-013, F-027, F-033, F-041, F-079, F-080, F-081, F-082, F-083.  
**Priorité :** P0.  
**Dépendances :** S-006, S-007, S-008.  
**Fichiers :** `ProceduralPlanet*`, `PlanetMotes*`, `PlanetAmbience*`, matériaux WPO, Niagara, données espèces.  
**Étapes :**

1. Transmettre `GrassGrowth` à la construction de cellule : densité, hauteur, espèces, sol et biomes ; remplacer recherche textuelle par tags.
2. Mettre en pool/dédupliquer HISM ; budgets par ms, imposteurs/couverture lointaine, canopée/sous-bois/sol et prélecture de vol.
3. Formaliser `WindField` spatial unique (rafales, abri relief/forêt) consommé par matériaux, groom, cloth, Niagara et audio ; limiter WPO à distance.
4. Passer les motes CPU à Niagara GPU, ajouter volumes et météo ; compléter ambiance par couches/balance sonore.
5. Mesurer prairie, forêt et cinq biomes avec densité/variété/absence de pop-in.
**Critères d'acceptation chiffrés :** herbe <=11 cm sur 10–40 % des points, visible 150 m ; prairie >=85 % couverture, forêt 40–75 % canopée et 3 strates ; 20 variantes/500 m dans 5 biomes ; pliage 1 m >=0,5 s <=0,8 ms ; 2 000 motes <=0,3 ms GPU ; vent écart <=5°/10 %.  
**Vérification :** tests génération/transforms, parcours 15 min et captures sol/vol ; profiler sans autre charge.  
**Parallélisable :** partiel : data/audio peuvent être isolés, intégration et mesure exclusives.  
**Effort :** XL.

### S-010 — Météo, climat temporel et neige

**Fonctionnalités :** F-043, F-062, F-068, F-088.  
**Priorité :** P1.  
**Dépendances :** S-007, S-009.  
**Fichiers :** nouveau `PlanetWeatherSubsystem`, données climat, MPC, Niagara, audio, tests.  
**Étapes :**

1. Introduire horloge/graines/saisons et automate météo par cellule, dérivé du climat statique.
2. Publier un MPC unique vers ciel, nuages, fog, eau, matériaux, Niagara, audio et gameplay.
3. Ajouter soleil, pluie, brouillard, neige, accumulation/fonte et leurs transitions lissées.
4. Ajouter scénarios météo, conservation sous déchargement et budgets.
**Critères d'acceptation chiffrés :** scénario 10 min couvre soleil/pluie/brouillard/neige ; transition <=30 s et variation lumière/fog <=10 %/s ; cellules froides >=30 jours neige/an, désert <20 pluie/an ; P95 <=16,7 ms.  
**Vérification :** test annuel déterministe, scénario standalone et captures des quatre états.  
**Parallélisable :** non avec S-009 lors de l'intégration MPC ; données/test parallèles possibles.  
**Effort :** L.

### S-011 — Monde sous-marin, traces et destruction locale

**Fonctionnalités :** F-026, F-028, F-044, F-076, F-086, F-089, F-090.  
**Priorité :** P2.  
**Dépendances :** S-004, S-008, S-009, S-010.  
**Fichiers :** scatter sous-marin, `PlanetTrails*`, états dégâts, Geometry Collections/FX, tests.  
**Étapes :**

1. Ajouter trois strates sous-marines par profondeur/lumière/courant avec HISM/Nanite et culling dédié.
2. Remplacer anneau global de marques par caches cellulaires bornés, orientation/type/intensité et render target locale ; relier roues/pieds et météo.
3. Livrer tranche destruction : herbe couchée/fauchée, arbre à trois états, un rocher Geometry Collection ; limiter fragments/persistance et déchargement.
4. Valider végétation, traces et dégâts sous eau/sol sans confondre destruction de cellule et interaction.
**Critères d'acceptation chiffrés :** 3 types sous-marins à 10–30 m <=1 ms ; 1 000 marques/5 cellules sans allocation et piste 200 m visible 120 s ; 20 impacts/60 s sans frame >50 ms ; 50 plantes et 5 arbres persistants, 0 débris après 10 s.  
**Vérification :** scénarios plongée, véhicule et retour cellule ; captures/rapport perf.  
**Parallélisable :** partiel : traces et règles dégâts séparables ; assets binaires/PIE exclusifs.  
**Effort :** XL.

### S-012 — Faune rendue, streamée et animée

**Fonctionnalités :** F-045, F-091, F-092, F-093, F-094, F-095, F-096, F-097, F-098.  
**Priorité :** P2.  
**Dépendances :** S-004, S-007, S-009, S-011.  
**Fichiers :** `PlanetFauna*`, DataAssets espèces, spawn/LOD/AI, tests/scènes.  
**Étapes :**

1. Migrer table C++ vers DataAssets validés (représentation/LOD, habitat, profondeur, activité, tags végétation).
2. Créer vertical slice : animal terrestre, oiseau, banc marin ; proxy Niagara/AnimToTexture lointain, acteurs IA limités près du joueur.
3. Ajouter trajectoire de groupe, projection terrain/courant, steering/évitemement, nettoyage/respawn cellulaire et budgets.
4. Étendre diversité et tests de distribution/scènes par biome.
**Critères d'acceptation chiffrés :** 45 fiches valides ; 0 espèce hors habitat sur 100×1 000 cellules ; 3 classes actives/cellule, transition acteur/proxy sans pop à 50 m, <1 ms CPU pour 50 entités ; 6 biomes montrent terre/air/mer appropriés 15 min.  
**Vérification :** Automation population/habitat, scénario streaming de cellule et captures de six biomes.  
**Parallélisable :** oui pour DataAssets/tests ; spawn/runtime et mesures exclusifs.  
**Effort :** XL.

### S-013 — Autorité CMC, entrées et locomotion Apex

**Fonctionnalités :** F-006, F-009, F-014, F-019, F-100, F-101, F-102, F-103, F-104, F-105, F-112, F-113.  
**Priorité :** P0.  
**Dépendances :** S-001, S-003, S-006.  
**Fichiers :** `PlanetCharacterComponent*`, `PlanetMoves*`, `PlanetInput*`, `PlanetKeys*`, DataAssets actions, tests/scénarios.  
**Étapes :**

1. Découper le gros Tick en états/actions CMC typés, paramètres DataAsset et trace de transition ; supprimer les chemins Mover.
2. Définir contrats des cinq allures, glissade, hop, paroi et escalade dans le repère `UpAt`, avec sweeps capsule, plafond et destination libre.
3. Ajouter vault/mantle par cibles, Motion Warping et montage ; interdire le passage via simple `MOVE_Flying`.
4. Injecter entrées au niveau joueur/Enhanced Input avec press/release ; localiser QWERTY/AZERTY, HUD d'actions et persistance remapping.
5. Ajouter coyote/buffer seulement après baseline et si scénarios prouvent un besoin.
**Critères d'acceptation chiffrés :** 20 enchaînements complets sans état bloqué ; vitesse ±5 % ; 20 hops gardent 80–95 % sans dépasser 2 200 cm/s ; 100 rebonds 60–90° ; 50 escalades 2–4 m sans pénétration ; 100 bascules clavier correctes.  
**Vérification :** 60 Hz QWERTY/AZERTY, tests purs, 12 scénarios S-001 et captures montée/franchissement.  
**Parallélisable :** non : même autorité et mêmes mappings.  
**Effort :** XL.

### S-014 — Nage, respiration, EVA et HUD contextuel

**Fonctionnalités :** F-008, F-106, F-107, F-108, F-122, F-123.  
**Priorité :** P0.  
**Dépendances :** S-008, S-013.  
**Fichiers :** composant personnage/HUD, contrat eau, ressources EVA, localisation, scénarios.  
**Étapes :**

1. Remplacer nage `MOVE_Flying` par mode CMC contraint avec immersion, drag, poussée, courant/normale/profondeur et sortie sûre.
2. Définir respiration tête immergée, alertes 50/20/0, remontée/conséquence à zéro et équipement futur.
3. Séparer EVA et caméra orbitale ; ajouter propulsion/fuel/oxygène, stabilisation, landing et streaming sans build bloquant.
4. Remplacer textes codés par widgets localisés/accessibles, safe zone, glyphes Enhanced Input et jauges contextuelles.
**Critères d'acceptation chiffrés :** 5 min nage entrée-surface-6m-sortie écart surface <5 cm ; air zéro 30±1 s, recharge 6±0,5 s ; 10 sol→900m→sol sans trou ; HUD <8 % écran, invite <100 ms, jauges 180 s alertent à 20 %.  
**Vérification :** scénarios plongée/EVA, captures 1080p/4K/ultrawide, tests eau/HUD.  
**Parallélisable :** partiel : widgets/localisation séparables du CMC.  
**Effort :** L.

### S-015 — Animation, ragdoll, cheveux et tenues

**Fonctionnalités :** F-007, F-029, F-031, F-032, F-109, F-110, F-111.  
**Priorité :** P1.  
**Dépendances :** S-004, S-005, S-009, S-013, S-014.  
**Fichiers :** AnimBP/montages, interface ragdoll, groom/cloth DataAssets, MetaHuman assets.  
**Étapes :**

1. Construire machine d'animations, IK/motion warping, transitions sol/eau/escalade/véhicule et interface ragdoll typée avec relevé sûr.
2. Précharger groom, supprimer chemins/chargements Tick, configurer LOD strands/cards/collisions et profiler séparément.
3. Importer une tenue autorisée puis trois tenues/deux accessoires, collision/LOD, cloth et mêmes échantillons `WindField`.
4. Tester chutes, nage, course, véhicule et collisions tissu/cheveux.
**Critères d'acceptation chiffrés :** 30 chutes capsule/bassin <20 cm ; relevé <4 s ; cheveux <=1 ms cible sans pénétration 20 s ; 3 tenues+2 accessoires à 1/30 m, clipping absent 60 s ; cloth <=1,5 ms ; vent cheveux/herbe/manteau ±15° (objectif S-009 ±5°).  
**Vérification :** scénarios chute/nage/course, captures comparatives et GPU profiler.  
**Parallélisable :** non pour même MetaHuman/AnimBP ; recherche assets parallèle possible.  
**Effort :** L.

### S-016 — Contrat véhicule, conduite et possession

**Fonctionnalités :** F-005, F-020, F-021, F-114, F-115, F-116, F-117.  
**Priorité :** P0.  
**Dépendances :** S-004, S-006, S-013.  
**Fichiers :** PlanetCraft, ProceduralPlanet, composant personnage, fiches véhicules, tests.  
**Étapes :**

1. Créer fiches data-driven véhicule/spawn/siège/sockets/état ; poser par requête support, conserver état et pooler.
2. Ajouter interaction distance/ligne de vue, sorties sûres, états concurrents et possession robuste ; sockets DriverSeat/Exit et caméra intérieure.
3. Exposer frein à main Enhanced Input, profils pneu/surface, télémétrie dérive/patinage et traces/FX.
4. Remplacer téléportation par montage entrée/sortie, IK mains/pieds et conducteur visible pour chaque cockpit.
**Critères d'acceptation chiffrés :** 100 entrées/sorties sans pawn/collision/possession invalide ; 20 cycles voiture sans pénétration, mains/pieds <10 cm ; drift 25–40° à 40 km/h puis <8° en 1,5 s ; conducteur visible 10 s, entrée 0,8–2,5 s.  
**Vérification :** scénarios véhicules et captures intérieur/extérieur, télémétrie de sol.  
**Parallélisable :** non : possession, carte et assets binaires communs.  
**Effort :** L.

### S-017 — Bateau, avion, hybride et parc manquant

**Fonctionnalités :** F-022, F-118, F-119, F-120, F-121.  
**Priorité :** P1.  
**Dépendances :** S-004, S-008, S-016.  
**Fichiers :** fiches/classes véhicules, assets approuvés, spawners, scènes et scénarios.  
**Étapes :**

1. Remplacer maillages provisoires par assets licenciés avec intérieur/LOD/collision ; valider une tranche par catégorie.
2. Ajouter flottabilité multipoint/sillage bateau, portance/traînée/train avion et machine VTOL/PID hybride.
3. Ajouter vélo, moto, hélicoptère, vaisseau et sous-marin par profils spécialisés ; réutiliser contrat siège/entrée/sortie.
4. Ajouter missions 1 km/5 min et scénarios de décollage, navigation, immersion et EVA.
**Critères d'acceptation chiffrés :** 10 catégories asset final/intérieur/mission 1 km ; bateau 300 s ±35 cm surface ; avion 10 décollage-tour-atterrissage ; 20 VTOL 90±20 cm, roulis non commandé <20° ; 5 nouvelles catégories 5 min chacune.  
**Vérification :** scénarios par véhicule, capture cockpit et rapport perf ; licence vérifiée avant import.  
**Parallélisable :** partiel par catégorie sur worktrees ; intégration map/editor strictement séquentielle.  
**Effort :** XL.

### S-018 — Validation finale de performance, qualité et packaging

**Fonctionnalités :** F-016, F-040, F-131, F-132, F-133, F-138.  
**Priorité :** P0.  
**Dépendances :** S-001 à S-017 applicables.  
**Fichiers :** wrappers, CI, docs de preuve, profils, package.  
**Étapes :**

1. Mettre en place validation Windows reproductible : formatage, build, tests, secrets, suivi, scénarios, package smoke et artefacts.
2. Exécuter les cinq scènes sans charge, comparer baseline/commit et corriger les dépassements par budget de sous-système.
3. Auditer documentation : exigence vers spec vers code vers test vers capture, propriétaire/date ; réconcilier absence justifiée.
4. Produire package Shipping sans services dev/plugins editor, smoke test et bilan visuel/performance.
**Critères d'acceptation chiffrés :** verify.sh <30 min sur machine configurée ; 0 échec ; 5 scènes P95 <=16,7 ms, hitch <=50 ms/15 min ; 47 demandes et 140 F traçables ; Shipping sans MCP/Python distant.  
**Vérification :** CI locale, package standalone, rapport S-001, revue de dossier de preuve.  
**Parallélisable :** non pour compilation/package/mesure ; audit documentaire parallèle.  
**Effort :** L.

## Matrice de couverture F-001 à F-140

Chaque ligne rattache les corrections et ajouts de l'évaluation à un livrable.

| F | Tâche(s) |
|---|---|
| F-001 | S-003 |
| F-002 | S-002 |
| F-003 | S-006 |
| F-004 | S-005 |
| F-005 | S-016, S-017 |
| F-006 | S-013 |
| F-007 | S-015 |
| F-008 | S-014 |
| F-009 | S-003, S-013 |
| F-010 | S-003 |
| F-011 | S-003 |
| F-012 | S-005 |
| F-013 | S-009 |
| F-014 | S-013, S-014 |
| F-015 | S-001 |
| F-016 | S-018 |
| F-017 | S-002, S-018 |
| F-018 | S-006 |
| F-019 | S-013 |
| F-020 | S-016 |
| F-021 | S-016 |
| F-022 | S-017 |
| F-023 | S-008 |
| F-024 | S-007 |
| F-025 | S-004 |
| F-026 | S-011 |
| F-027 | S-009 |
| F-028 | S-011 |
| F-029 | S-015 |
| F-030 | S-004 |
| F-031 | S-015 |
| F-032 | S-009, S-015 |
| F-033 | S-009 |
| F-034 | S-008 |
| F-035 | S-008 |
| F-036 | S-001 |
| F-037 | S-004 |
| F-038 | S-003 |
| F-039 | S-003 |
| F-040 | S-003, S-018 |
| F-041 | S-009 |
| F-042 | S-007 |
| F-043 | S-010 |
| F-044 | S-011 |
| F-045 | S-012 |
| F-046 | S-004 |
| F-047 | S-001 |
| F-048 | S-006 |
| F-049 | S-006 |
| F-050 | S-006 |
| F-051 | S-006 |
| F-052 | S-006 |
| F-053 | S-006 |
| F-054 | S-006 |
| F-055 | S-006 |
| F-056 | S-006 |
| F-057 | S-006 |
| F-058 | S-007 |
| F-059 | S-007 |
| F-060 | S-007 |
| F-061 | S-007 |
| F-062 | S-010 |
| F-063 | S-007 |
| F-064 | S-007 |
| F-065 | S-007, S-009 |
| F-066 | S-007, S-009 |
| F-067 | S-007 |
| F-068 | S-007, S-010 |
| F-069 | S-007 |
| F-070 | S-007 |
| F-071 | S-007 |
| F-072 | S-007, S-009 |
| F-073 | S-007 |
| F-074 | S-007 |
| F-075 | S-007 |
| F-076 | S-007, S-011 |
| F-077 | S-007 |
| F-078 | S-007 |
| F-079 | S-009 |
| F-080 | S-009 |
| F-081 | S-009 |
| F-082 | S-009 |
| F-083 | S-009 |
| F-084 | S-008 |
| F-085 | S-008 |
| F-086 | S-011 |
| F-087 | S-008 |
| F-088 | S-010 |
| F-089 | S-011 |
| F-090 | S-011 |
| F-091 | S-012 |
| F-092 | S-012 |
| F-093 | S-012 |
| F-094 | S-012 |
| F-095 | S-012 |
| F-096 | S-012 |
| F-097 | S-012 |
| F-098 | S-012 |
| F-099 | S-006 |
| F-100 | S-013 |
| F-101 | S-013 |
| F-102 | S-013 |
| F-103 | S-013 |
| F-104 | S-013 |
| F-105 | S-013 |
| F-106 | S-014 |
| F-107 | S-014 |
| F-108 | S-014 |
| F-109 | S-015 |
| F-110 | S-015 |
| F-111 | S-015 |
| F-112 | S-013 |
| F-113 | S-013 |
| F-114 | S-016 |
| F-115 | S-016 |
| F-116 | S-016 |
| F-117 | S-016 |
| F-118 | S-017 |
| F-119 | S-017 |
| F-120 | S-017 |
| F-121 | S-017 |
| F-122 | S-014 |
| F-123 | S-014 |
| F-124 | S-001 |
| F-125 | S-001 |
| F-126 | S-001 |
| F-127 | S-001 |
| F-128 | S-001 |
| F-129 | S-001 |
| F-130 | S-001 |
| F-131 | S-001, S-018 |
| F-132 | S-001, S-018 |
| F-133 | S-001, S-018 |
| F-134 | S-003 |
| F-135 | S-002 |
| F-136 | S-002 |
| F-137 | S-002 |
| F-138 | S-005, S-018 |
| F-139 | S-004 |
| F-140 | S-003 |

## Précisions et questions ouvertes pour le titulaire

1. **Priorité qualité/performance.** Recommandation : verrouiller 1080p/60, herbe proche et contrôlabilité avant cheveux strands, ray tracing et densité lointaine.
2. **Assets et droits.** Recommandation : fournir avant S-004 les licences et téléchargements autorisés pour flotte, vêtements, faune, grottes et KitBash3D.
3. **Niveau de simulation véhicule.** Recommandation : voitures Chaos et avion/bateau/VTOL semi-arcade mesurables pour le prototype ; simulation exhaustive dans une phase ultérieure.
4. **Références visuelles.** Recommandation : sélectionner trois images/vidéos licenciables qui font foi et accepter grille 10/12 plutôt qu'une parité AAA non mesurable.
5. **Portée produit.** Recommandation : confirmer prototype solo Windows sans réseau ; sinon chiffrer séparément réplication, sécurité, persistance et tests.
6. **PCG ou C++.** Recommandation : garder quadtree/recentrage/streaming déterministe C++ ; employer PCG uniquement pour POI/contenu contrôlé après mesure.
7. **Échelle et EVA.** Recommandation : valider 600–900 m comme prototype et renommer haute altitude/EVA ; une orbite crédible exige une échelle et un streaming distincts.

