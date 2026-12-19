# Évaluation des fonctionnalités

> Archive d'audit du 13/12 sous UE 5.8 : constats et corrections proposés sont à réévaluer sur le code et UE 5.9 avant application.

Une section par fonctionnalité de [FEATURES.md](FEATURES.md). Audit statique par agents Codex du 2026-12-13 ; les
mentions « de mémoire, à vérifier » n’ont pas été contrôlées à la source.

### F-001 — Plugins et compétences d’agents
- État : partiel — `CodexMCPTest.uproject:Plugins` active MCP, PCG, Niagara, MetaHuman et plusieurs plugins de locomotion ; `TerrainDesigner.uplugin` est seulement référencé par l’inventaire, sans preuve que chaque extension sert au projet.
- Utilité : les extensions accélèrent l’accès aux outils UE et aux briques de rendu ; note 3/5, car elles ne remplacent ni le code ni une validation de jeu.
- Implémentation : le manifeste active un large ensemble de plugins, dont `ModelContextProtocol`, `PCG`, `Niagara`, `HairStrands` et `Mover`. Le module C++ ne dépend directement que d’un sous-ensemble (`CodexMCPTest.Build.cs:9`).
- État de l’art : matrice de dépendances minimale, versions figées et tests de démarrage par plugin (de mémoire, à vérifier).
- Défauts : activation non justifiée de plugins expérimentaux ; `Mover` reste activé malgré la règle CMC unique ; aucune mesure du temps de chargement ni conflit de version.
- Corrections : inventorier chaque plugin actif, désactiver ceux sans appel C++/asset, puis tester un démarrage propre et documenter version, licence et propriétaire.
- Ajouts proposés : tableau de compatibilité UE 5.8 et test automatisé de chargement des plugins indispensables.
- Acceptation : 100 % des plugins activés ont un usage, une licence et un test de démarrage consignés ; aucun plugin de locomotion concurrent n’est actif.
- Effort : M, risque moyen, priorité P2.

### F-002 — Contrôle local de l’éditeur par MCP
- État : partiel — `.mcp.json:4` cible `http://127.0.0.1:8000/mcp` et `Scripts/agent/ue.sh:3-5` relaie un script Python, mais aucun appel MCP réussi n’est établi dans ce relevé statique.
- Utilité : indispensable pour automatiser les opérations répétitives dans l’éditeur sans exposer la machine ; note 4/5.
- Implémentation : le client déclare un serveur HTTP local ; `ue.sh` vérifie d’abord la réservation de l’éditeur puis transmet le fichier à `ue_python.py`. `DefaultEngine.ini` active l’exécution Python distante.
- État de l’art : API locale authentifiée, à permissions minimales, avec journal d’audit et tests de contrat (de mémoire, à vérifier).
- Défauts : l’exécution Python distante donne un contrôle complet ; aucune authentification supplémentaire n’apparaît dans le script ; le transport MCP n’est pas prouvé fonctionnel ici.
- Corrections : garder l’écoute sur boucle locale, ajouter un test `initialize` puis un appel métier inoffensif, et refuser le lancement hors profil de développement.
- Ajouts proposés : test de fumée MCP dans `verify.sh` et journal horodaté des scripts distants.
- Acceptation : un test local exécute `initialize` et une commande de lecture en moins de 2 s ; toute adresse non-loopback est refusée.
- Effort : M, risque élevé, priorité P1.

### F-003 — Planète procédurale réaliste et performante
- État : partiel — `AProceduralPlanet::Initialise` initialise la forme et les tuiles (`ProceduralPlanet.cpp:290`) ; `UpdateTerrain` et `UpdateScatter` alimentent le monde, mais `PERF.md` mesure 19,5 ms au point de départ, au-dessus du budget de 16,7 ms.
- Utilité : c’est le socle de l’exploration et de tous les biomes ; note 5/5.
- Implémentation : cube-sphère découpée en quadtree, génération asynchrone de sections terre/eau, HISM de végétation, collision seulement près du joueur et recentrage pour conserver Z vertical. La hauteur, les poids et les biomes proviennent de fonctions déterministes de `FPlanetShape`.
- État de l’art : terrain planétaire à tuiles quadtree avec LOD à erreur géométrique, cache borné et génération GPU/compute pour le détail (de mémoire, à vérifier).
- Défauts : finesse maximale déclarée de 2,3 m, transitions et coutures non évaluées ici, performance GPU insuffisante avec cheveux/herbe, et réalisme visuel encore signalé faible pour eau, rochers et nuages.
- Corrections : profiler les pics, imposer les budgets de cache/instances, convertir les seuils de LOD en erreur écran, puis traiter eau et matériaux avant d’augmenter le contenu.
- Ajouts proposés : relief géologique multi-échelle, érosion pré-calculée et validation visuelle par biome.
- Acceptation : marche de 10 min, vol de 5 min et vue orbitale sans trou ni crash, 95e centile <= 16,7 ms à 1080p sur la machine cible.
- Effort : XL, risque élevé, priorité P0.

### F-004 — Pile Nanite, Lumen, Niagara, PCG et MetaHuman
- État : partiel — `DefaultEngine.ini:RendererSettings` configure DX12, SM6, Lumen, VSM et lancer de rayons ; `CodexMCPTest.Build.cs:9` lie Niagara et HairStrands, mais PCG et MetaHuman sont surtout déclarés dans le manifeste.
- Utilité : ces briques portent la qualité visuelle demandée sans fabriquer un moteur parallèle ; note 5/5.
- Implémentation : les réglages sélectionnent l’éclairage global dynamique et les réflexions, les acteurs utilisent Niagara pour sillage/propulsion et chargent une apparence MetaHuman. Le terrain procédural reste un `ProceduralMeshComponent`, non une chaîne Nanite/PCG démontrée.
- État de l’art : Nanite pour maillages denses, Lumen pour GI dynamique, Niagara pour effets pilotés par données, PCG pour instanciation contrôlée (de mémoire, à vérifier).
- Défauts : confusion entre plugin installé et intégration réelle ; pas de preuve de Nanite sur le terrain, de PCG à l’exécution ou de budget par système ; le ray tracing augmente le risque GPU.
- Corrections : établir un tableau système/asset/mesure, choisir explicitement Nanite ou maillage procédural par couche, et supprimer les plugins non employés.
- Ajouts proposés : profils GPU séparés pour Lumen, VSM, cheveux, Niagara et végétation.
- Acceptation : chaque technologie demandée possède un asset actif et une capture de profilage ; le total GPU reste <= 16 ms au scénario de référence.
- Effort : L, risque élevé, priorité P0.

### F-005 — Exploration à pied, terrestre, maritime, aérienne et hybride
- État : partiel — `UPlanetCharacterComponent::TickComponent` pilote le personnage (`PlanetCharacterComponent.cpp:748`) ; `APlanetCraft::Tick` implémente bateau, avion et hybride, tandis que les véhicules terrestres viennent de classes Chaos.
- Utilité : les modes de déplacement donnent une raison concrète à l’échelle planétaire ; note 5/5.
- Implémentation : le personnage entre dans un pawn ; deux voitures sont créées autour du départ. Les trois engins `APlanetCraft` imposent une vitesse et une attitude arcade via leur corps physique, avec courant pour le bateau et poussée Niagara optionnelle.
- État de l’art : contrôleurs spécialisés avec modèles de contact/flottabilité/vol, entrées unifiées et transitions de possession robustes (de mémoire, à vérifier).
- Défauts : bateau, avion et hybride sont des prototypes à maillage statique ; pas de vélo, moto, hélicoptère, vaisseau ni sous-marin ; la physique de flottaison et d’aérodynamique est simplifiée.
- Corrections : stabiliser le contrat commun de véhicule, remplacer les assets provisoires, ajouter un véhicule par catégorie manquante avec tests entrée/sortie et caméra.
- Ajouts proposés : navigation marine, hangar/garage et persistance de l’état des véhicules.
- Acceptation : cinq catégories jouables passent chacune un trajet de 2 km avec entrée, sortie, caméra et respawn sans perte de contrôle.
- Effort : XL, risque élevé, priorité P0.

### F-006 — Marche, course, escalade, saut, nage, accroupissement et glissade
- État : partiel — le cycle `TickComponent` appelle `StartSlide`, `UpdateSlide`, `UpdateSwim`, `UpdateClimb` et `TryWallBounce` (`PlanetCharacterComponent.cpp:803-809`), autour du `CharacterMovementComponent`.
- Utilité : c’est la boucle de sensation principale, particulièrement pour la demande de déplacement type Apex ; note 5/5.
- Implémentation : les règles pures `PlanetMoves` fixent glissade, rebond et souffle ; le composant change le mode de mouvement CMC selon l’eau, les parois et l’altitude. Les vitesses de course et sprint restent celles du personnage configuré.
- État de l’art : locomotion contextuelle avec sélection d’animation, prédiction réseau et détection de surface stable (de mémoire, à vérifier).
- Défauts : comportements déclenchés dans un gros `TickComponent`, qualité des transitions non démontrée, pas de preuve d’animation de franchissement, ni de robustesse sur pentes et bords.
- Corrections : découper en états testables, instrumenter les transitions, rejouer les scénarios de pente/paroi/eau et régler les seuils avec captures.
- Ajouts proposés : coyote time, buffering de saut et assistance de caméra configurable.
- Acceptation : 20 enchaînements marche-course-glissade-saut-escalade-nage réussissent sans état bloqué ; vitesse et mode attendus sont enregistrés à chaque transition.
- Effort : L, risque moyen, priorité P0.

### F-007 — Animations procédurales et ragdoll
- État : partiel — `UPlanetCharacterComponent::PlayAction` est appelé pour la position assise et les actions ; `ToggleRagdoll` est déclenché par touche ou chute (`PlanetCharacterComponent.cpp:793,800`), mais le rétablissement complet n’est pas établi.
- Utilité : sans continuité visuelle, les déplacements avancés paraissent mécaniques ; note 4/5.
- Implémentation : des séquences d’animation sont référencées pour glissade, nage, attente de nage, escalade et assise. Le composant bascule le personnage en ragdoll selon les événements et applique quelques forces de contexte.
- État de l’art : motion matching/pose search, warping de mouvement, IK des pieds et transitions ragdoll-récupération synchronisées (de mémoire, à vérifier).
- Défauts : les références d’assets ne prouvent pas les graphes d’animation ; pas de blending documenté entre nage, escalade et locomotion ; risque de divergence capsule/squelette au recentrage.
- Corrections : définir une machine d’états d’animation, ajouter IK et motion warping aux interactions, puis tester chute, entrée d’eau et sortie de ragdoll sur terrain incliné.
- Ajouts proposés : réactions contextuelles aux impacts et animation de rétablissement selon la pente.
- Acceptation : 30 chutes déclenchent puis terminent un ragdoll avec capsule réalignée à moins de 20 cm du bassin et sans pénétration visible.
- Effort : L, risque élevé, priorité P1.

### F-008 — HUD minimaliste
- État : fait — `FPlanetHud::Create`, `Update` et `ToggleHelp` existent dans `PlanetHud.cpp:8,45,52`, et `UpdateHud` les alimente chaque image (`PlanetCharacterComponent.cpp:1019`).
- Utilité : afficher vitesse, altitude, air et action disponible sans masquer le paysage ; note 4/5.
- Implémentation : le HUD Slate crée deux textes, puis reçoit une chaîne d’état et une invite. `UpdateHud` affiche km/h, altitude, pourcentage d’air et messages dépendant de véhicule, ragdoll, escalade ou EVA.
- État de l’art : HUD adaptatif, hiérarchisé, accessible et masqué hors contexte (de mémoire, à vérifier).
- Défauts : texte codé en français dans le C++, pas de mise à l’échelle/accessibilité observée, aucune jauge visuelle ni test de lisibilité en scène lumineuse.
- Corrections : déplacer les chaînes dans une table de localisation, réduire l’état à des widgets dédiés et ajouter contraste automatique/tailles accessibles.
- Ajouts proposés : indicateur discret de propulsion EVA et profondeur sous l’eau.
- Acceptation : à 1080p et 4K, le HUD occupe moins de 8 % de l’écran et les quatre états critiques restent lisibles à 2 m de distance.
- Effort : S, risque faible, priorité P2.

### F-009 — Un seul système de déplacement CMC
- État : partiel — le code s’appuie sur `ACharacter::GetCharacterMovement()` dans `UPlanetCharacterComponent`, mais `CodexMCPTest.uproject:Plugins` active `Mover`, `ChaosMover` et `MoverExamples`, et `DefaultEngine.ini` contient `DDCvar.LocomotionSetupMover`.
- Utilité : une autorité de mouvement évite les conflits de gravité, animation, réplication et collision ; note 5/5.
- Implémentation : les actions complémentaires s’ajoutent au CMC existant ; la planète est recentrée sous le joueur pour conserver une gravité Z. Aucun appel direct à une API Mover n’a été relevé dans le module.
- État de l’art : une seule machine de mouvement autoritaire, avec extensions explicites plutôt que deux contrôleurs concurrents (de mémoire, à vérifier).
- Défauts : la configuration conserve un chemin Mover contradictoire ; aucun garde-fou de compilation ou de démarrage n’empêche son activation ultérieure.
- Corrections : désactiver plugins et CVar Mover non requis, documenter le CMC comme source d’autorité et ajouter une vérification qui échoue si un composant Mover est présent dans la carte cible.
- Ajouts proposés : test d’intégration vérifiant un unique `CharacterMovementComponent` actif sur le pawn joueur.
- Acceptation : au lancement de `PlanetExplorer`, le pawn possède exactement un composant de mouvement autoritaire et zéro composant Mover.
- Effort : S, risque moyen, priorité P0.

### F-010 — Recours possible à de petits sous-agents
- État : fait — `AGENTS.md` autorise explicitement les sous-agents pour les tâches répétitives et `Scripts/agent/coord.py` fournit les réservations (`claim`, `note`, `handoff`).
- Utilité : utile pour les inventaires, recherches et contrôles sans déléguer les décisions d’intégration ; note 3/5.
- Implémentation : la coordination stocke des verrous partagés dans le Git commun, les fait expirer après 45 min et conserve une note de reprise. La politique réserve à l’intégrateur les fichiers de suivi.
- État de l’art : orchestration par tâches isolées, entrées/sorties vérifiables, droits minimaux et relecture humaine des modifications (de mémoire, à vérifier).
- Défauts : l’autorisation n’impose ni périmètre de fichiers ni preuve de qualité ; la donnée de coordination hors versionnement peut être perdue ou rester périmée.
- Corrections : associer chaque délégation à une tâche, un répertoire autorisé et une commande de validation ; intégrer la note de livraison dans le dépôt.
- Ajouts proposés : gabarit de compte rendu machine-readable pour les sous-agents.
- Acceptation : deux agents sur deux worktrees réalisent des tâches non binaires sans conflit ; les verrous expirés sont repris en moins de 5 min avec contexte suffisant.
- Effort : S, risque faible, priorité P3.

### F-011 — Trace écrite et reprise après interruption
- État : fait — `Scripts/agent/tasks.py` gère `next`, `start`, `done`, `score` et `check`; `coord.py` expose `status` et `handoff`.
- Utilité : la continuité est essentielle à un prototype long et multi-outils ; note 4/5.
- Implémentation : `tracking.json` est la source des tâches et critères, les documents générés sont recalculés, et les verrous de coordination rendent visibles travaux actifs/abandonnés. `PROGRESS.md` fournit un point de reprise humain.
- État de l’art : journal append-only lié aux commits, artefacts de test et décisions, plus état de tâche transactionnel (de mémoire, à vérifier).
- Défauts : le journal humain et `tracking.json` peuvent diverger ; une partie des preuves est narrative ; `tasks.py check` ne valide ni build ni captures.
- Corrections : lier chaque tâche terminée à un fichier de preuve et un commit, faire contrôler les références manquantes par `check`, puis archiver les handoffs utiles.
- Ajouts proposés : index des décisions et des captures par fonctionnalité.
- Acceptation : après interruption simulée, un nouvel agent retrouve tâche, fichiers, commande de vérification et dernière preuve en moins de 10 min.
- Effort : M, risque faible, priorité P2.

### F-012 — Cible visuelle de type Unrecord
- État : absent — `docs/CAHIER_DES_CHARGES.md:R12` formule la cible ; aucun symbole C++ ne définit une métrique, un étalon visuel ou une scène de comparaison Unrecord.
- Utilité : donne une direction de réalisme, de caméra et de lumière ; note 4/5, mais ce n’est pas une spécification exécutable en l’état.
- Implémentation : le projet active Lumen, VSM, cheveux et exposition étendue dans `DefaultEngine.ini`, sans chaîne de référence ni test d’image relié à cette demande.
- État de l’art : captures de référence calibrées, objectifs d’éclairage/caméra/matériaux, puis comparaisons d’images contrôlées (de mémoire, à vérifier).
- Défauts : terme marketing non décomposé ; `REVUE_VISUELLE.md` liste eau, ciel, nuages et rochers en défaut ; le budget de performance est déjà dépassé.
- Corrections : convertir le terme en objectifs mesurables pour trois scènes, choisir des références licenciables et fixer une baseline de capture pour chaque révision.
- Ajouts proposés : scène nocturne, scène sous-bois et scène pluie avec comparaison côte à côte.
- Acceptation : trois captures 1080p respectent une grille de 12 critères visuels, avec au moins 10/12 acceptés par revue humaine et 95e centile <= 16,7 ms.
- Effort : XL, risque élevé, priorité P1.

### F-013 — Environnements riches type The Forest, GTA 6 et Genesis
- État : absent — `docs/CAHIER_DES_CHARGES.md:R13` est une ambition ; `AProceduralPlanet::UpdateScatter` offre une distribution de végétation, mais aucun critère de densité, de variété ou de vie du monde ne matérialise ces références.
- Utilité : guide densité, diversité des biomes et lisibilité des lieux explorables ; note 4/5.
- Implémentation : les espèces sont instanciées par cellule et par rayon de niveau (`ProceduralPlanet.h:139-150`, `UpdateScatter`), avec règles de biome dans `FPlanetShape::Biome`. Les acteurs animaux et les éléments interactifs riches manquent.
- État de l’art : streaming hiérarchique, ensembles de végétation biologiquement cohérents, points d’intérêt et simulation d’écosystème à budget fixe (de mémoire, à vérifier).
- Défauts : densité mesurée surtout près du départ, contenu répétitif, assets provisoires, aucune composition de lieux ni validation depuis le sol et le vol.
- Corrections : définir des budgets par biome, créer des ensembles de 20-30 espèces/objets, ajouter POI et mesurer popping, mémoire et temps d’upload.
- Ajouts proposés : traces de vie, micro-faune visible, sous-bois interactif et ruines/contextes narratifs.
- Acceptation : dans cinq biomes, une marche de 500 m montre au moins 20 espèces/variantes distinctes, aucun pop-in à moins de 30 m et 95e centile <= 16,7 ms.
- Effort : XL, risque élevé, priorité P1.

### F-014 — Déplacements Apex, escalade, plongée et EVA
- État : partiel — `PlanetMoves::WallBounce`, `Breathe` et `GravityShare` (`PlanetMoves.cpp:22-43`) donnent les règles ; `UpdateClimb`, `UpdateSwim` et `UpdateSpace` sont appelés depuis le cycle du personnage.
- Utilité : distingue l’exploration par la liberté de mouvement et rend utilisables falaises, mer et orbite ; note 5/5.
- Implémentation : rebond horizontal/vertical, escalade de paroi, nage 3D avec souffle de 30 s, EVA à partir de 600 m et apesanteur à 800 m sont modélisés autour du CMC. Le recentrage évite une gravité radiale.
- État de l’art : locomotion à inertie avec validation prédictive, détection de prise robuste et contrôle caméra/animation spécifique à chaque milieu (de mémoire, à vérifier).
- Défauts : pas de preuve de ressenti Apex ni de transitions visuelles fluides ; EVA sans vraie planète basse définition persistante, plongée et caméra sous-marine encore signalées défaillantes.
- Corrections : rejouer des parcours chronométrés, renforcer les traces de paroi/sol, corriger caméra et brouillard sous-marin, puis mesurer les taux d’échec par transition.
- Ajouts proposés : aide de prise, roulade à l’atterrissage et repères d’orientation en EVA.
- Acceptation : parcours de 3 min combinant glissade, rebond, escalade, plongée de 20 s et EVA réussit 10/10 fois sans téléportation ni perte de caméra.
- Effort : XL, risque élevé, priorité P0.

### F-015 — Critères de succès mesurables et suivis
- État : fait — `Scripts/agent/tasks.py:check` vérifie la couverture tâches/critères, preuves des scores >= 2 et cohérence des documents générés.
- Utilité : sépare clairement code présent, test exécuté et référence réellement atteinte ; note 5/5.
- Implémentation : `tracking.json` contient critères, notes et preuves ; le script génère `CRITERIA.md` et échoue en cas de tâche terminée sans preuve. `PERF.md` fixe aussi un budget 16,7 ms.
- État de l’art : critères Given/When/Then reliés à des tests reproductibles et à un tableau de bord CI (de mémoire, à vérifier).
- Défauts : plusieurs critères dépendent encore de texte libre ; les états de cette audit ne se propagent pas automatiquement vers les scores ; aucune CI observée.
- Corrections : lier les critères à scripts/captures nommés, enregistrer automatiquement les valeurs numériques et faire tourner `tasks.py check` dans la validation avant intégration.
- Ajouts proposés : export JSON des scores et historique de régression de performance.
- Acceptation : 100 % des critères notés 2 ou 3 référencent une commande, un artefact daté et un seuil numérique reproductible.
- Effort : M, risque faible, priorité P1.

### F-016 — Documentation complète des fonctionnalités et tâches
- État : partiel — les documents de demande, suivi, ingénierie, performance et audit existent ; `FEATURES.md` inventorie F-001 à F-047, mais la couverture n’est pas une preuve de spécification complète ou à jour.
- Utilité : rend les décisions vérifiables et évite de confondre maquette, code et capacité validée ; note 4/5.
- Implémentation : `CAHIER_DES_CHARGES.md` relie demandes et tâches ; `tasks.py` génère tâches et critères ; les specs de déplacements et de LOD détaillent certains domaines.
- État de l’art : documentation versionnée, structurée par exigence, avec traçabilité exigence-test-artefact et revue de changement (de mémoire, à vérifier).
- Défauts : documentation fragmentée, références de tâches parfois plus précises que les specs, état réel dépendant du journal ; l’audit lui-même déclare être statique.
- Corrections : maintenir un index exigence -> spec -> code -> test -> capture, fixer un propriétaire/date de revue pour chaque spec et supprimer les informations périmées.
- Ajouts proposés : carte d’architecture runtime et glossaire de tous les états de jeu.
- Acceptation : les 47 demandes ont chacune une spec, un propriétaire, un statut, au moins un lien de code et un test ou une raison explicite d’absence.
- Effort : M, risque faible, priorité P2.

### F-017 — Processus spec, domaine, tests, sécurité et versions
- État : partiel — `docs/INGENIERIE.md` définit la boucle spec/domaine/test/vérification, `tasks.py` contrôle version et suivi, mais l’audit demandé n’exécute ni compilation ni tests.
- Utilité : limite la dette technique et le risque d’un prototype difficile à reprendre ; note 4/5.
- Implémentation : le dépôt impose une spec avant code, des fonctions pures testables, une branche par agent et des commandes `build.sh`, `test.sh`, `verify.sh`. Les règles de sécurité rappellent de garder MCP local.
- État de l’art : CI reproductible, analyses statiques, revue de sécurité, SBOM et gates qualité avant fusion (de mémoire, à vérifier).
- Défauts : règles fortes mais application non démontrée ; `verify.sh` compile sur une machine à mémoire limitée ; secrets Android présents en configuration et ne doivent pas être recopiés ni exposés.
- Corrections : exécuter les contrôles en CI compatible ressources, ajouter analyse de secrets et politique de revue, puis mesurer la couverture de tests des règles pures.
- Ajouts proposés : contrôle de dépendances et rapport de conformité par version.
- Acceptation : chaque merge exécute formatage, build, tests, détection de secrets et `tasks.py check` ; zéro échec toléré.
- Effort : L, risque moyen, priorité P1.

### F-018 — LOD de l’orbite au brin d’herbe et déchargement
- État : partiel — `AProceduralPlanet::Resolve` choisit les tuiles, `Request` les génère de façon asynchrone et `PlanetDetail::FGovernor::Update` est appelé dans `ProceduralPlanet.cpp:480`; la spec prévoit P0-P6 mais le code plafonne `MaxLevel` à 6 (`ProceduralPlanet.h:123`).
- Utilité : conditionne une planète large sans saturation mémoire ni chutes d’images ; note 5/5.
- Implémentation : le quadtree masque l’horizon, limite les requêtes et uploads, détruit des cellules de végétation hors rayon, et réduit un facteur de détail selon le temps image. Collision seulement sur cellules proches.
- État de l’art : LOD à erreur projetée, clipmaps/virtual geometry, occlusion cohérente et cache mémoire à budget strict (de mémoire, à vérifier).
- Défauts : le contrat P4-P6 n’est pas atteint, budgets de 700 tuiles/60 000 instances non prouvés, pas de délestage mémoire visible, et la finesse locale annoncée reste trop grossière.
- Corrections : implémenter les paliers manquants via matériau proche plutôt que géométrie de grains, appliquer les budgets de cache, puis profiler marche/vol/orbite avec statistiques persistantes.
- Ajouts proposés : prélecture directionnelle basée sur vitesse et hystérésis anti-pop-in.
- Acceptation : en vol à 300 m et marche au sol, tuiles <= 700, instances <= 60 000, upload <= 2 ms/image et aucune tuile sous l’horizon affichée.
- Effort : XL, risque élevé, priorité P0.

### F-019 — Commandes QWERTY et AZERTY détectées automatiquement
- État : fait — `PlanetKeys::Localize` et `UPlanetCharacterComponent::AdaptInputToKeyboard` sont appelés à chaque cycle avant lecture des entrées (`PlanetCharacterComponent.cpp:762`).
- Utilité : évite que les commandes de base soient inutilisables selon le clavier ; note 4/5.
- Implémentation : une règle localise les actions selon la disposition, puis adapte le contexte Enhanced Input du personnage et des véhicules. Les scénarios d’entrée peuvent injecter des actions indépendamment des touches.
- État de l’art : actions logiques rebindeables, détection OS non intrusive et affichage dynamique des glyphes/commandes (de mémoire, à vérifier).
- Défauts : les variantes régionales et rebinding utilisateur ne sont pas établis ; le HUD affiche encore des lettres fixes comme « E » et « C ».
- Corrections : représenter les actions, pas les touches, dans le HUD ; tester layouts FR/US réels et sauvegarder les remappages par profil.
- Ajouts proposés : manette, clavier Dvorak et écran de reconfiguration accessible.
- Acceptation : sur AZERTY et QWERTY, les huit actions de déplacement/interaction déclenchent la même intention dans 20 essais consécutifs.
- Effort : M, risque faible, priorité P1.

### F-020 — Dérapage au frein à main
- État : fait — `PlanetMoves::DriftGrip` réduit immédiatement l’adhérence arrière à 40 % puis la rétablit en 0,6 s (`PlanetMoves.h:22-26`, `PlanetMoves.cpp:31-34`); `UpdateDrift` applique cette règle au véhicule.
- Utilité : donne aux véhicules terrestres une conduite expressive et répond directement à R20 ; note 3/5.
- Implémentation : le frein à main fait chuter le partage de grip et la récupération est interpolée selon le temps. Le système repose sur les véhicules Chaos existants, pas sur un modèle de pneus entièrement écrit ici.
- État de l’art : modèle de pneu avec slip angle, transfert de masse, surfaces physiques et aides réglables (de mémoire, à vérifier).
- Défauts : règle scalaire unique, pas de matériau de sol ni de transfert de charge ; aucun test documenté de contrôle, fumée, traces ou reprise de traction.
- Corrections : paramétrer l’adhérence par surface, instrumenter angle de dérive/vitesse, régler avec tests de slalom et conserver les traces de pneus cohérentes avec F-026.
- Ajouts proposés : ABS/contrôle de traction optionnels et retour haptique.
- Acceptation : à 50 km/h sur sol sec, frein à main produit 20-35° de dérive pendant >= 1 s puis récupération contrôlée en <= 1 s.
- Effort : M, risque moyen, priorité P2.

### F-021 — Conducteur visible et assis dans le véhicule
- État : partiel — `AProceduralPlanet::FindSeat` choisit une position (`ProceduralPlanet.cpp:568`) et `EnterVehicle` place, joue `SitAnimation`, attache le personnage (`PlanetCharacterComponent.cpp:529-533`).
- Utilité : préserve l’incarnation et la cohérence visuelle quand le joueur pilote ; note 4/5.
- Implémentation : une position de bassin configurée est définie pour les deux classes de voiture. À l’entrée, le personnage est téléporté près du siège, une séquence assise est jouée puis il est attaché au pawn ; sortie inverse la possession/attache.
- État de l’art : interactions synchronisées à la portière, sockets de siège, IK mains/pieds et animations de conduite liées au volant/pédales (de mémoire, à vérifier).
- Défauts : téléportation plutôt qu’animation d’entrée ; seulement deux sièges codés ; pas de validation d’occlusion, de caméra intérieure ni d’IK.
- Corrections : remplacer vecteurs statiques par sockets, ajouter montage d’entrée/sortie et points de blocage, puis tester avec chaque véhicule et caméra intérieure.
- Ajouts proposés : copilotes, portes animées et dégâts de sortie d’urgence.
- Acceptation : 20 cycles entrée-sortie par voiture ne produisent aucune pénétration ; mains/pieds restent à moins de 10 cm des commandes en vue intérieure.
- Effort : L, risque moyen, priorité P1.

### F-022 — Parc complet de véhicules avec intérieur
- État : absent — `docs/ASSETS.md` indique explicitement l’absence locale de vélo, moto, hélicoptère, vaisseau et sous-marin ; `EPlanetCraftKind` ne contient que `Boat`, `Plane`, `Hybrid` (`PlanetCraft.h:12-18`).
- Utilité : couvre les milieux demandés et renouvelle l’exploration ; note 4/5.
- Implémentation : deux voitures Chaos et trois crafts prototypes sont les seuls véhicules prévus par les propriétés `CarClass`, `BoatMesh`, `PlaneMesh` et `HybridMesh` de `AProceduralPlanet`.
- État de l’art : véhicules à cockpit fonctionnel, LOD, audio, dégâts et modèle de conduite adapté à chaque catégorie (de mémoire, à vérifier).
- Défauts : parc incomplet, maillages bateau/avion/hybride déclarés sous le standard, intérieurs seulement sommaires pour les voitures, aucun sous-marin.
- Corrections : obtenir légalement les assets manquants, définir un vertical slice par catégorie, vérifier collision/LOD/intérieur, puis intégrer progressivement sous budgets de performance.
- Ajouts proposés : vélo, moto, hélicoptère, vaisseau et sous-marin avec garage de sélection.
- Acceptation : les 10 catégories de R22 possèdent chacune un asset final, un intérieur pilotable, entrée/sortie et une mission de 1 km jouable.
- Effort : XL, risque élevé, priorité P1.

### F-023 — Océan dynamique et réactif
- État : partiel — `PlanetWaves::Wind`, `Current` et `Height` fournissent les champs (`PlanetWaves.cpp:18,26,36`), et `APlanetCraft::Tick` applique houle et courant au bateau.
- Utilité : l’océan est une grande surface du monde et conditionne nage, bateau et crédibilité visuelle ; note 5/5.
- Implémentation : le vent sinusoïdal pilote la houle ; le courant forme des gyres ; la hauteur additionne des vagues réduites en eau peu profonde. Le bateau interpole sa vitesse verticale vers la hauteur de mer et ajoute le courant.
- État de l’art : simulation spectrale/Gerstner multi-échelle couplée à mousse, profondeur, interaction locale et matériau Single Layer Water (de mémoire, à vérifier).
- Défauts : pas de sillage/ripple local (F-087 absent), pas de réaction aux objets hors bateau, rivage et écume non démontrés ; `PERF.md` relève 19,5 ms en mer et une barre sombre sous l’eau.
- Corrections : unifier la formule C++/shader, ajouter texture d’interaction bornée autour des acteurs, corriger les jointures de mer et profiler les pires images.
- Ajouts proposés : sillage Niagara, embruns, mousse de contact et réponse aux précipitations.
- Acceptation : bateau et nageur créent un sillage visible dans 0,2 s ; eau profonde à 1080p reste à 95e centile <= 16,7 ms sans couture sombre.
- Effort : XL, risque élevé, priorité P0.

### F-024 — Rivières, océans, cascades, grottes, falaises et déserts
- État : partiel — `FPlanetShape::River` creuse des canaux dans `Height` (`PlanetShape.cpp:161-188`), `Biome` produit notamment désert, plage, roche et eau (`PlanetShape.cpp:236`), mais aucun générateur de grotte ou cascade n’est relevé.
- Utilité : ces formes créent repères, itinéraires et variété de gameplay ; note 5/5.
- Implémentation : les rivières suivent une ligne zéro de bruit déformée et ne s’appliquent qu’aux basses terres ; les falaises résultent de hauteur/normales/poids, les déserts d’un poids de biome. L’océan est une section d’eau de la planète.
- État de l’art : réseau hydrographique dirigé par flux sur heightfield, SDF/voxel pour grottes, splines pour cascades et validation hydrologique (de mémoire, à vérifier).
- Défauts : rivières de bruit sans bassin versant ni raccord océan garanti ; cascades, grottes et lacs absents ; pas de test de navigabilité ou de collision des falaises.
- Corrections : calculer drainage/bassins hors ligne à partir de la graine, choisir SDF local pour grottes, puis intégrer cascades aux ruptures de pente avec effet et audio.
- Ajouts proposés : lacs, sources, grottes marines et points de plongée.
- Acceptation : cinq rivières visibles s’écoulent sans remontée sur 2 km, dont une cascade et une sortie océan ; trois grottes sont explorables sans trou de collision.
- Effort : XL, risque élevé, priorité P1.

### F-025 — Kits KitBash3D et contenus game-ready
- État : absent — `docs/ASSETS.md` constate Cargo installé mais aucun kit téléchargé ; les maillages bateau, avion et hybride générés restent explicitement provisoires.
- Utilité : des assets finalisés sont nécessaires pour approcher le standard visuel sans produire tout le contenu à la main ; note 4/5.
- Implémentation : le registre d’assets définit une règle d’admission (PBR, LOD/Nanite, licence, capture) mais aucun contenu KitBash3D n’est intégré dans les propriétés C++ ou les builders observés.
- État de l’art : pipeline d’ingestion avec provenance, licence, budgets triangles/textures, LOD, collision et test dans la scène cible (de mémoire, à vérifier).
- Défauts : dépend d’un téléchargement effectué par le titulaire ; absence de kit ne permet ni remplacement des prototypes ni validation de cohérence de style.
- Corrections : demander les droits/téléchargements nécessaires, sélectionner un kit par besoin prioritaire, enregistrer licence/source, puis convertir matériaux/LOD avant import définitif.
- Ajouts proposés : bibliothèque d’assets approuvés avec captures avant/après intégration.
- Acceptation : au moins 15 assets game-ready approuvés, avec licence et capture, remplacent les trois maillages provisoires et cinq rochers visibles.
- Effort : L, risque moyen, priorité P2.

### F-026 — Traces dans la neige
- État : fait — `FPlanetTrails::Add` espace les marques et écrit dans un tampon circulaire (`PlanetTrails.cpp:10-19`), exposé par `AProceduralPlanet::LeaveMark` (`ProceduralPlanet.h:235-237`).
- Utilité : ancre le personnage et les véhicules dans les surfaces neigeuses/sableuses ; note 3/5.
- Implémentation : une source conserve sa dernière position, ignore les marques trop proches, puis écrit rayon et position locale dans un tableau de taille bornée. La planète crée un decal/mark sous le monde si un matériau est défini.
- État de l’art : rendu de traces persistantes par clipmap/virtual texture, empreintes orientées, accumulation de neige et déformation physique locale (de mémoire, à vérifier).
- Défauts : capacité bornée implique disparition des anciennes traces ; pas de persistance sauvegardée, pas de profondeur réelle ni de lien démontré avec le dérapage et les roues.
- Corrections : utiliser une virtual texture locale autour du joueur, distinguer pied/pneu/chenille, ajouter orientation/intensité et éviction contrôlée par distance/âge.
- Ajouts proposés : neige tassée, boue et effacement progressif par météo.
- Acceptation : 500 empreintes pendant 5 min restent continues dans un rayon de 100 m, sans dépassement de 1 ms GPU ni allocation par image.
- Effort : M, risque moyen, priorité P2.

### F-027 — Végétation au vent et au passage du joueur
- État : partiel — `UPlanetCharacterComponent::UpdateWind` met à jour `MPC_PlanetWind` avec direction, force et position du marcheur (`PlanetCharacterComponent.cpp:983`); `UpdateScatter` peuple les cellules de végétation (`ProceduralPlanet.cpp:908`).
- Utilité : relie les systèmes visuels, donne l’échelle du vent et rend le déplacement tangible ; note 4/5.
- Implémentation : le champ `PlanetWaves::Wind` alimente des paramètres de matériau `Strength`, `Travel`, `Direction`, `Radius` et `Walker`; les instances HISM sont distribuées selon espèces, biomes et rayons. Les matériaux construits par script sont censés consommer ces paramètres.
- État de l’art : champ de vent partagé, déformation hiérarchique par type de plante et interaction locale rasterisée/vertex animation à coût borné (de mémoire, à vérifier).
- Défauts : comportement au passage dépend du matériau et n’est pas prouvé dans C++ ; ombres du feuillage ont été figées pour gagner du temps ; aucune réaction physique durable ni destruction.
- Corrections : vérifier chaque matériau maître, visualiser le rayon d’interaction, ajouter tests de déplacement et séparer vent lointain/interactions proches pour préserver les ombres.
- Ajouts proposés : pliage transitoire, repousse et réaction aux véhicules.
- Acceptation : dans trois biomes, un joueur courant et un véhicule font plier la végétation dans un rayon de 1 m pendant >= 0,5 s, à coût GPU <= 0,8 ms.
- Effort : L, risque moyen, priorité P1.

### F-028 — Destruction de plantes, arbres, rochers et falaises
- État : absent — aucune utilisation de `GeometryCollection`, de dégâts de végétation ou de fracture n’est relevée dans `Source/CodexMCPTest`; `docs/ASSETS.md` signale aussi l’absence d’objets destructibles locaux.
- Utilité : ajoute conséquences aux véhicules et interactions, mais vient après stabilité des déplacements et performances ; note 3/5.
- Implémentation : les cellules de végétation sont des instances statiques ; `DestroyCell` libère une cellule entière de streaming (`ProceduralPlanet.cpp:885`), ce qui n’est pas une destruction gameplay ciblée.
- État de l’art : destruction à niveaux de détail, Geometry Collections/Chaos pour événements locaux et remplacement d’instances par états endommagés persistants (de mémoire, à vérifier).
- Défauts : aucune détection d’impact, aucun état endommagé, aucun débris, aucune persistance ni budget pour la fracture ; détruire une cellule ne doit jamais simuler un arbre abattu.
- Corrections : commencer par plantes fauchables avec état d’instance, puis arbres remplaçables par acteur physique limité ; réserver Chaos fracture aux rochers/falaises rares et instrumenter le budget.
- Ajouts proposés : traces de coupe, ramassage de matériaux et réparation/régénération des zones.
- Acceptation : 50 plantes et 5 arbres frappés changent d’état de façon persistante ; la scène maintient 95e centile <= 16,7 ms et aucun débris actif après 10 s.
- Effort : XL, risque élevé, priorité P2.

### F-029 — Tenues et accessoires du personnage
- État : absent — `CodexMCPTest.uproject:35-38` active des plugins de tenue/tissu, mais aucune source ne charge, équipe ou pilote un vêtement.
- Utilité : personnalisation, crédibilité du MetaHuman et cohérence avec R29 ; note 4/5.
- Implémentation : aucune logique gameplay ; seuls les plugins rendent une future intégration possible.
- État de l'art : outfits MetaHuman/Chaos Cloth avec assets, LOD, collision et paramètres de tissu (de mémoire, à vérifier).
- Défauts : aucune tenue visible, aucun accessoire, aucune provenance ni contrat de compatibilité squelette.
- Corrections : inventorier les tenues locales autorisées ; migrer un outfit compatible Kellan ; créer un composant d’équipement data-driven ; tester LOD, collision et baignade.
- Ajouts proposés : casque EVA, tenue de plongée et tenue terrestre distincte.
- Acceptation : trois tenues et deux accessoires commutables, chacun visible sur Kellan à 1 m et 30 m sans clipping majeur pendant 60 s.
- Effort : L ; risque : élevé (assets et collision) ; priorité : P1.

### F-030 — Admission et qualité des assets
- État : partiel — `docs/ASSETS.md:3-11` fixe une règle et `docs/REVUE_VISUELLE.md:5-20` liste des défauts, mais l’admission n’est pas appliquée par code.
- Utilité : évite que des maquettes dégradent le rendu demandé ; note 5/5.
- Implémentation : registre manuel ; il conserve source et verdict, et marque bateau, avion, hybride et rochers comme provisoires ou à remplacer.
- État de l'art : registre de contenu avec métadonnées licence, budget triangles/textures, LOD et captures de revue automatisées (de mémoire, à vérifier).
- Défauts : licence, version, capture par asset et seuils mesurables ne sont pas systématiques ; des assets sous le standard restent intégrés.
- Corrections : créer une table/manifest versionné par asset ; définir seuils Nanite/LOD/collision/intérieur ; ajouter une capture et une décision signée avant référence dans la carte.
- Ajouts proposés : contrôle automatique de provenance et de taille de texture.
- Acceptation : 100 % des assets référencés par `PlanetExplorer` ont source, licence, capture, verdict et plan de correction si refusés.
- Effort : M ; risque : moyen ; priorité : P0.

### F-031 — Cheveux longs simulés
- État : fait — `UPlanetCharacterComponent::UpdateHair` (`PlanetCharacterComponent.cpp:837`) charge `Hair_Long`, active le solveur et ajoute les collisions (`:852-884`).
- Utilité : répond au personnage réaliste et à R31 ; note 4/5.
- Implémentation : recherche un groom nommé `Hair`, remplace son asset/binding, copie les contraintes, ajoute les meshes de collision, puis injecte gravité, traînée et vitesse d’air à chaque tick (`:890-897`).
- État de l'art : groom HairStrands avec simulation de guides, collisions de squelette et LOD de strands/cards (de mémoire, à vérifier).
- Défauts : nom de composant et chemins hard-coded ; aucune politique LOD ; coût documenté à environ 2,2–2,7 ms, au-delà du budget global.
- Corrections : référencer les assets par données ; ajouter LOD/culling par distance ; profiler strands, guides et collisions séparément ; garder le CVar comme repli qualité.
- Ajouts proposés : validation visuelle de collision épaules/dos et coiffure de repli en cartes.
- Acceptation : 95e centile de simulation cheveux <= 1,0 ms à 1080p et aucune pénétration persistante du torse sur 20 s de course, nage et chute.
- Effort : M ; risque : élevé (GPU) ; priorité : P1.

### F-032 — Vent commun cheveux, végétation et tissus
- État : partiel — `UpdateWind` écrit la collection `MPC_PlanetWind` (`PlanetCharacterComponent.cpp:983-1007`) et `UpdateHair` utilise `PlanetWaves::Wind` (`:893`), mais F-029 est absent.
- Utilité : un monde cohérent, où le même temps atmosphérique relie personnage et décor ; note 4/5.
- Implémentation : vent analytique global, force, direction, front de rafale et position/rayon du marcheur sont publiés aux matériaux ; les cheveux reçoivent séparément un flux air/corps.
- État de l'art : champ de vent partagé, échantillonné par matériaux, Niagara et Chaos Cloth, avec rafales spatialisées (de mémoire, à vérifier).
- Défauts : aucun tissu ne consomme la collection ; cheveux et matériaux ne consomment pas exactement le même calcul ; le rayon d’interaction est arbitraire.
- Corrections : exposer le même champ vectoriel aux grooms, matériaux et Chaos Cloth ; ajouter un test de phase ; borner l’interaction végétale aux instances proches.
- Ajouts proposés : pluie et vent vertical, paramètres par biome et abri derrière relief.
- Acceptation : une rafale datée produit, sur 10 m, une orientation cohérente à ±15° sur cheveux, herbe et manteau.
- Effort : M ; risque : moyen ; priorité : P1.

### F-033 — Herbe abondante et performante
- État : partiel — `FPlanetShape::GrassGrowth` (`PlanetShape.cpp:190-195`) donne des plaques ; `AProceduralPlanet::UploadCell` commence l’upload HISM (`ProceduralPlanet.cpp:991`).
- Utilité : indispensable à la densité visuelle type forêt/prairie ; note 5/5.
- Implémentation : bruit à deux fréquences pour la croissance, puis semis déterministe et instances par cellule ; la documentation mesure 36 000 touffes, mais 19,5 ms au point fixe (`PERF.md`).
- État de l'art : touffes instanciées avec représentation lointaine, culling GPU et cache d’ombres réglé par distance (de mémoire, à vérifier).
- Défauts : cible 16,7 ms manquée ; comportement en déplacement, forêt dense et vol non établi ; pas de rendu lointain autre que les instances.
- Corrections : mesurer parcours et forêt ; séparer densité proche/lointaine ; ajouter imposteurs ou matériau de couverture ; tester un prototype PCG GPU seulement après baseline.
- Ajouts proposés : variation saisonnière et écrasement local persistant.
- Acceptation : 60 000 instances maximum, moyenne et P95 <= 16,7 ms sur un parcours de 15 min en prairie dense à 1080p.
- Effort : XL ; risque : élevé ; priorité : P0.

### F-034 — Courants, houle, rivage et écume
- État : partiel — `PlanetWaves::Current` (`PlanetWaves.cpp:26`) et `Height` (`:36`) existent ; nageur et bateau appellent `CurrentAt` (`PlanetCharacterComponent.cpp:278`, `PlanetCraft.cpp:155-156`).
- Utilité : rend l’océan navigable et crédible ; note 5/5.
- Implémentation : deux gyres cosinus tangents à la sphère ; quatre ondes sinusoïdales dispersives, amplifiées par vent et annulées linéairement dans les 4 m de profondeur.
- État de l'art : spectre d’ondes directionnel/Gerstner ou FFT, shoaling, foam par crête et interaction locale (de mémoire, à vérifier).
- Défauts : rivières n’ont pas de débit propre ; aucune vague de rivage, écume, sillage ni interaction objet ; le shader doit rester synchronisé à la table C++ manuellement.
- Corrections : factoriser les paramètres des ondes ; introduire vitesse de rivière et profondeur ; calculer crête/shore mask ; ajouter une simulation locale bornée pour sillages.
- Ajouts proposés : cascades et écume riveraine.
- Acceptation : bateau et nageur suivent le même courant à ±5 cm/s ; écume visible sur 90 % des crêtes au rivage dans une capture reproductible.
- Effort : XL ; risque : élevé ; priorité : P0.

### F-035 — Eau transparente et turbidité variable
- État : partiel — `SeaHeightAt` partage la hauteur CPU (`ProceduralPlanet.cpp:556-560`) ; `build_materials.py:194` décrit douze vagues analytiques, mais l’audit ne valide pas le graphe runtime.
- Utilité : condition de lisibilité sous-marine et de qualité de l’océan ; note 5/5.
- Implémentation : le code gameplay teste la surface ondulée ; le matériau construit est censé traiter l’océan, sans preuve statique de profondeur, courant et mouvement réellement branchés à l’opacité/turbidité.
- État de l'art : Single Layer Water avec absorption/scattering dépendants de profondeur, particules et sédiments (de mémoire, à vérifier).
- Défauts : incohérence possible shader/CPU ; la revue signale taches, rayures, rivage net et noir sous l’eau (`REVUE_VISUELLE.md:5-10`).
- Corrections : exposer profondeur, courant et vitesse dans une interface unique ; vérifier les pins du matériau ; ajouter fog sous-marin et cartes de turbidité par biome.
- Ajouts proposés : caustiques sobres et sédiments remués près des acteurs.
- Acceptation : à 3 profondeurs (1, 5, 20 m), une mire à 5 m reste visible avec transmission décroissante mesurée et sans damier sur 30 s.
- Effort : L ; risque : élevé ; priorité : P0.

### F-036 — Profilage Unreal des coûts
- État : fait — `Scripts/agent/perf.py:3-14`, `perf_scenes.py:1-67` et `insights.ps1:1-4` automatisent CSV, scènes et lecture de trace.
- Utilité : seul moyen de tenir 60 Hz sur la machine cible ; note 5/5.
- Implémentation : extraction du dernier CSV, scénario mer/vol, commande Insights documentée ; `PERF.md` consigne moyennes, GPU et quelques essais.
- État de l'art : captures Unreal Insights reproductibles avec moyenne, P95/P99, 1 % low, hitches et budgets par système (de mémoire, à vérifier).
- Défauts : les cinq scènes prescrites, P99, mémoire, nombre de tuiles/instances et analyse des à-coups restent incomplets.
- Corrections : figer une baseline ; archiver CSV/utrace ; étendre `perf.py` aux percentiles/hitches ; enregistrer sol, forêt, mer, vol et orbite.
- Ajouts proposés : budget CI qui échoue au-delà des seuils convenus.
- Acceptation : rapport automatique des 5 scènes contenant moyenne, P95, P99, pire hitch, GPU/Game/Render, mémoire, tuiles et instances.
- Effort : M ; risque : moyen ; priorité : P0.

### F-037 — Étude Unity et tutoriels
- État : partiel — `Scripts/agent/yt.py:1-75` récupère description/transcription et `docs/veille/herbe.md:1-41` synthétise des sources ; la démo Unity n’est pas identifiée (`:43-44`).
- Utilité : évite de réinventer des solutions de densité et d’optimisation ; note 3/5.
- Implémentation : outil de recherche YouTube, veille sur touffes, PCG GPU et ombres ; aucune reproduction contrôlée dans le projet.
- État de l'art : benchmark avec scène, version moteur, carte GPU, métriques et contraintes de licence documentés (de mémoire, à vérifier).
- Défauts : source Unity absente, liens non vérifiés, aucune transcription de la démo demandée ni expérience comparative.
- Corrections : obtenir le lien du titulaire ; archiver source et date ; isoler les techniques transférables à une cube-sphère sans Landscape ; consigner un essai UE 5.8.
- Ajouts proposés : matrice décisionnelle PCG C++/PCG GPU/HISM.
- Acceptation : une fiche sourcée de la démo Unity et deux tutoriels, avec trois techniques, limites et un essai mesuré par technique.
- Effort : S ; risque : faible ; priorité : P2.

### F-038 — Extensions utiles du marketplace
- État : partiel — `CodexMCPTest.uproject:10-62` active de nombreux plugins, mais ne prouve ni leur provenance marketplace ni leur utilité effective.
- Utilité : accélère les fonctions difficiles si la dépendance reste maîtrisée ; note 3/5.
- Implémentation : manifeste active PCG, Niagara, MetaHuman, HairStrands, Cloth et plusieurs plugins de locomotion ; le module ne dépend explicitement que d’un sous-ensemble (`CodexMCPTest.Build.cs:10`).
- État de l'art : inventaire de dépendances minimal, versionné, licence contrôlée et excluant les plugins inutilisés en Shipping (de mémoire, à vérifier).
- Défauts : Mover/ChaosMover/MoverExamples sont actifs malgré la règle CMC ; pas de justification, version ou test par extension.
- Corrections : scanner les références ; désactiver les plugins inutilisés ; inscrire version, licence, rôle et impact package ; tester Shipping.
- Ajouts proposés : liste blanche de plugins runtime et editor.
- Acceptation : zéro plugin activé sans référence ou justification ; package Shipping sans plugin editor/dev non requis.
- Effort : M ; risque : moyen ; priorité : P1.

### F-039 — Travail parallèle et reprise d’agents
- État : fait — `Scripts/agent/coord.py:3-11,65-124` fournit claims, expiration, notes et handoff ; `test_coord.py:15-55` couvre les règles principales.
- Utilité : protège éditeur, build et assets binaires quand plusieurs intervenants travaillent ; note 4/5.
- Implémentation : verrous stockés dans le Git partagé, TTL, heartbeat, réservation de tâche/asset et synthèse de reprise ; les scripts `build.sh` et `ue.sh` appellent `guard`.
- État de l'art : verrouillage distribué avec identité, audit immuable, détection de conflit et intégration CI (de mémoire, à vérifier).
- Défauts : dépend d’un répertoire Git accessible ; identité libre ; pas de test inter-outils réel ni réservation automatique de cette rédaction.
- Corrections : ajouter journal append-only, PID/hôte, validation de branche et test à deux worktrees ; documenter la résolution d’un lock abandonné.
- Ajouts proposés : tableau de bord des claims et alertes d’expiration.
- Acceptation : deux worktrees concurrents : le second est bloqué sur editor/asset, puis reprend la tâche avec note après expiration contrôlée.
- Effort : M ; risque : moyen ; priorité : P1.

### F-040 — Cadre indépendant du fournisseur
- État : partiel — `AGENTS.md` impose fichiers/scripts partagés et `tasks.py:4-13` est CLI ; toutefois les outils de recherche et l’éditeur restent dépendants de services/outils précis.
- Utilité : garantit la reprise par un autre modèle ou opérateur ; note 4/5.
- Implémentation : suivi dans `tracking.json`, scripts Python/sh et procédures documentées ; les commandes peuvent fonctionner sans mémoire d’agent.
- État de l'art : protocole reproductible sans interface propriétaire, formats ouverts, bootstrap testé sur machine vierge (de mémoire, à vérifier).
- Défauts : scripts UE/YouTube et configuration MCP restent spécifiques ; aucun test d’onboarding par un fournisseur différent.
- Corrections : écrire un bootstrap Windows minimal ; isoler interfaces externes ; versionner entrées/sorties exemples ; tester une reprise avec un second agent/outillage.
- Ajouts proposés : matrice de compatibilité OpenAI/Anthropic/Google/Qwen.
- Acceptation : un opérateur sans mémoire préalable reproduit `tasks.py check`, les tests de coordination et la lecture d’un handoff avec Python/Git seulement.
- Effort : M ; risque : moyen ; priorité : P1.

### F-041 — Herbe localement rase
- État : fait — `FPlanetShape::ShortGrass=11` (`PlanetShape.h:62`) et `GrassGrowth` (`PlanetShape.cpp:190-195`) déterminent les plaques.
- Utilité : évite une prairie uniforme et respecte la contrainte de chaussure ; note 4/5.
- Implémentation : un bruit large plus détail produit une valeur lissée ; le code de forme ne définit que la croissance, l’application exacte à la hauteur d’instance est ailleurs dans le semis.
- État de l'art : densité/hauteur pilotées par masque écologique, pente, sol et perturbations locales (de mémoire, à vérifier).
- Défauts : ne dépend ni du biome, ni de la saison, ni du passage ; la valeur 11 cm est déclarée mais pas prouvée dans les instances.
- Corrections : transmettre croissance au scatter comme échelle ; contraindre les biomes ; ajouter contrôle visuel et test de distribution de hauteur.
- Ajouts proposés : zones fauchées, sentiers et bords d’eau rases.
- Acceptation : sur 1 ha de prairie, 20–40 % des points ont une hauteur <= 11 cm, vérifiée dans les transforms générés.
- Effort : S ; risque : faible ; priorité : P2.

### F-042 — Quinze biomes procéduraux
- État : fait — `EPlanetBiome` définit 15 valeurs (`PlanetShape.h:6-23`) et `FPlanetShape::Biome` les sélectionne (`PlanetShape.cpp:236-259`).
- Utilité : structure relief, végétation, faune et rendu de toute la planète ; note 5/5.
- Implémentation : seuils d’altitude, pente, neige, humidité, température, marais et volcan choisissent plage, désert, forêts, glaces, océan/fosse, etc.
- État de l'art : classification par cartes climatiques/écorégions, transitions continues et données de contenu par biome (de mémoire, à vérifier).
- Défauts : seuils hard-coded ; “océan” est renommé Underwater ; contenu et transitions ne sont pas complets pour chaque biome.
- Corrections : déplacer seuils et noms vers données ; définir contrat de contenu minimal ; générer carte de couverture et vérifier les frontières.
- Ajouts proposés : biome océan de surface et micro-biomes riverains.
- Acceptation : les 15 biomes couvrent chacun >0,1 % sur trois graines et possèdent terrain, teinte et règle de contenu définis.
- Effort : M ; risque : moyen ; priorité : P1.

### F-043 — Climat et météo
- État : partiel — `FPlanetShape::Climate` calcule température et humidité (`PlanetShape.cpp:210-215`), sans système de soleil, pluie, brouillard ou neige dynamique.
- Utilité : indispensable à la variété demandée et au vent partagé ; note 4/5.
- Implémentation : température issue latitude/altitude/bruit, humidité issue de FBM ; ces valeurs guident biomes mais ne créent aucun état météorologique temporel.
- État de l'art : simulation météo à états avec fronts, transitions, précipitations, fog, accumulation et paramètres matériaux/Niagara (de mémoire, à vérifier).
- Défauts : absence d’horloge météo, précipitation, visibilité, neige accumulée et validation de budget.
- Corrections : ajouter module météo data-driven ; relier climat aux probabilités ; propager états au ciel, eau, matériaux, Niagara et audio ; scénariser les transitions.
- Ajouts proposés : cycle jour/nuit et prévision HUD minimale.
- Acceptation : scénario de 10 min traverse soleil, pluie, brouillard et neige avec transitions <= 30 s et P95 <= 16,7 ms.
- Effort : XL ; risque : élevé ; priorité : P1.

### F-044 — Végétation sous-marine
- État : absent — aucune espèce de scatter ou composant sous-marin n’est déclaré ; `EPlanetBiome::Underwater` (`PlanetShape.h:7`) est seulement catégoriel.
- Utilité : donne une échelle et une raison d’explorer sous l’eau ; note 4/5.
- Implémentation : les fonds peuvent être classés et teintés, mais aucun kelp, corail, herbiers ou LOD de plante ne dérive de cette classe.
- État de l'art : instancing de kelp/coraux par profondeur, courant, lumière et distance avec animation vertex (de mémoire, à vérifier).
- Défauts : fond marin visuellement vide ; aucune compatibilité avec turbidité, courants et faune.
- Corrections : définir espèces par profondeur/biome ; semer HISM/Nanite ; animer dans le même champ de courant ; limiter ombres et collision.
- Ajouts proposés : herbiers, coraux et algues de fosses bioluminescentes.
- Acceptation : trois strates végétales visibles entre 2 et 20 m de profondeur, <= 1,0 ms GPU additionnelle dans la scène mer.
- Effort : L ; risque : moyen ; priorité : P2.

### F-045 — Faune terrestre, aérienne et marine
- État : partiel — `PlanetFauna::GSpecies` contient les fiches (`PlanetFauna.cpp:13-58`) ; le header précise « No rendering, no actor » (`PlanetFauna.h:6-10`).
- Utilité : monde vivant et variété biotique demandée ; note 4/5.
- Implémentation : 45 espèces, habitat/biomes/température/profondeur, sélection hashée par cellule (`:79-118`) et offset orbital déterministe de groupe (`:121-131`).
- État de l'art : streaming d’agents avec LOD comportemental, animation, navigation, évitement et populations écologiques (de mémoire, à vérifier).
- Défauts : aucune apparition, mesh, animation, IA, comportement activité ou interaction ; les vitesses/fuite ne sont que données.
- Corrections : convertir le résultat en spawns streamés ; choisir Niagara pour insectes/bancs et skeletal pour animaux proches ; ajouter nav/vol/nage et LOD.
- Ajouts proposés : prédateurs/proies, sons et traces liées aux espèces.
- Acceptation : dans 6 biomes, au moins une espèce terrestre/aérienne/marine appropriée est visible, animée et sans doublon sur 15 min.
- Effort : XL ; risque : élevé ; priorité : P2.

### F-046 — Recherche de contenus et plugins
- État : partiel — `ASSETS.md:20-31` inventorie les sources locales et absences ; `yt.py` aide la veille, sans recherche Fab/Marketplace exécutable ni décision d’intégration.
- Utilité : comble les manques majeurs (véhicules, grottes, destruction, faune) sans produire des substituts faibles ; note 4/5.
- Implémentation : inventaire manuel de Cargo, projets UE, Vault et moteur ; les absences sont explicitées.
- État de l'art : sourcing traçable, comparatif qualité/coût/licence/performance, sandbox d’essai et registre d’adoption (de mémoire, à vérifier).
- Défauts : aucun catalogue actualisé, captures comparatives ou validation de licence ; dépend de l’accès du titulaire à Cargo/Fab.
- Corrections : définir requêtes par manque ; demander autorisation/téléchargement ; tester dans une map isolée ; consigner verdict et licence avant migration.
- Ajouts proposés : scorecard véhicules, vêtements, grottes et destructibles.
- Acceptation : chaque manque R22/R24/R28/R29 possède trois candidats sourcés, une licence, un coût et une décision documentée.
- Effort : M ; risque : moyen ; priorité : P2.

### F-047 — Rejeu clavier/souris à 60 Hz
- État : fait — `UPlanetScriptSubsystem::Tick` cadence à `FramesPerSecond` (`PlanetScript.cpp:231-238`) et `RunFrame` injecte touches/souris simulées (`:240-271`).
- Utilité : rend les essais de mouvement reproductibles ; note 5/5.
- Implémentation : JSON validé, événements par frame, localisation clavier, mesures vitesse/hauteur/distance/mode, CSV et résumé PASS/FAIL (`:61-190,274-291`).
- État de l'art : harness déterministe avec pas fixe, captures, assertions temporelles et comparaison de régression (de mémoire, à vérifier).
- Défauts : un seul frame est consommé par tick, donc les frames sont ralenties si le jeu tombe sous 60 Hz ; caméra/captures et métriques physiques riches manquent.
- Corrections : décider strict temps réel ou simulation rattrapée ; logguer delta/hitches ; ajouter captures repérables et assertions d’action/position.
- Ajouts proposés : scénarios manette, AZERTY physique et véhicules.
- Acceptation : le même scénario produit 10 fois les mêmes verdicts et des distances finales à ±2 % sur machine de référence.
- Effort : M ; risque : moyen ; priorité : P1.

### F-048 — Initialisation par graine et rayon
- État : fait — `FPlanetShape::Init` (`PlanetShape.cpp:66-90`) enregistre graine/rayon/relief/profondeur et génère offsets et volcans.
- Utilité : fondation d’une planète reproductible ; note 5/5.
- Implémentation : `FRandomStream` initialisé par seed remplit 11 offsets et place au plus 4 volcans terrestres écartés de quatre rayons volcaniques.
- État de l'art : seed stable avec version de générateur, sérialisation de paramètres et migrations de monde (de mémoire, à vérifier).
- Défauts : version du générateur absente ; distribution des volcans bornée par 2 000 essais ; changement de constantes casse une même seed.
- Corrections : introduire `GeneratorVersion` ; sérialiser paramètres ; tester stabilité et échec explicite de placement.
- Ajouts proposés : code de partage de planète incluant seed et version.
- Acceptation : trois relances avec seed/version identiques donnent mêmes 11 offsets et mêmes volcans, hashés à l’identique.
- Effort : S ; risque : faible ; priorité : P1.

### F-049 — Identité de patch cube-sphère
- État : fait — `FPlanetKey` (`ProceduralPlanet.h:61-73`) contient face, niveau, X/Y, hash et génération de quatre enfants.
- Utilité : indexe le quadtree sans ambiguïté pour streaming et cache ; note 5/5.
- Implémentation : clé value-type avec égalité exacte et `GetTypeHash`; `Child(i)` double les coordonnées et ajoute les bits de quadrant.
- État de l'art : cube-sphère avec voisinage inter-face, géomorphing et prévention de T-junction (de mémoire, à vérifier).
- Défauts : pas de voisin/parent explicite, pas de traitement de couture visible dans ce type, niveau non borné ici.
- Corrections : ajouter fonctions voisinage/parent avec tests aux six coutures ; imposer `MaxLevel`; documenter convention des faces.
- Ajouts proposés : identifiant compact sérialisable pour cache disque.
- Acceptation : 10 000 clés/enfants/voisins uniques et continus aux 12 arêtes de cube, test automatisé.
- Effort : M ; risque : moyen ; priorité : P1.

### F-050 — Résolution du quadtree visible
- État : fait — `AProceduralPlanet::Resolve` (`ProceduralPlanet.cpp:743`) calcule taille/distance, cull horizon puis résout les patchs visibles.
- Utilité : conditionne le passage orbite-sol sans charger la planète entière ; note 5/5.
- Implémentation : distance corrigée du rayon de patch ; culling avant génération (`:745-756`), puis subdivision/requests selon détails et disponibilité asynchrone.
- État de l'art : sélection écran-espace avec erreur géométrique, LOD équilibré et geomorphing (de mémoire, à vérifier).
- Défauts : critère de distance, seuils et continuité de bord sont peu explicites ; pas de preuve de transition sans pop ni de budget tuiles.
- Corrections : baser la subdivision sur erreur en pixels ; équilibrer niveaux voisins ; mesurer tuiles, trous, pops et upload par altitude.
- Ajouts proposés : préchargement directionnel selon vitesse/caméra.
- Acceptation : du sol à 3 km, aucune fissure visible, <700 tuiles et aucun hitch >50 ms sur une montée/descente de 5 min.
- Effort : L ; risque : élevé ; priorité : P0.

### F-051 — Culling par horizon
- État : fait — `PlanetDetail::IsBelowHorizon` (`PlanetDetail.cpp:3-10`) calcule deux angles de visibilité ; `Resolve` l’appelle avant build (`ProceduralPlanet.cpp:749-755`).
- Utilité : empêche génération et rendu de l’hémisphère caché ; note 5/5.
- Implémentation : horizon de l’œil plus horizon de relief maximal ; le patch est exclu quand son angle moins demi-étendue dépasse la somme.
- État de l'art : frustum + horizon spherical/conservative occlusion, validé à toutes altitudes (de mémoire, à vérifier).
- Défauts : relief maximal global est conservateur ; pas de frustum dans cette fonction ni mesure des faux positifs/négatifs.
- Corrections : combiner avec frustum ; échantillonner enveloppe de relief par patch ; ajouter tests autour de l’horizon et captures en orbite.
- Ajouts proposés : occlusion Hi-Z pour la géométrie locale.
- Acceptation : 0 patch sous l’horizon visible dans 100 captures et au moins 45 % des patchs candidats écartés depuis le sol.
- Effort : M ; risque : moyen ; priorité : P1.

### F-052 — Construction asynchrone et upload de patchs
- État : fait — `Request` lance `BuildChunk` sur thread pool (`ProceduralPlanet.cpp:731-740`) et `Upload` crée le mesh movable/cuisine async (`:832-838`).
- Utilité : préserve la réactivité pendant le streaming ; note 5/5.
- Implémentation : limite `MaxInFlight`, copie `Shape` vers le worker, garde future dans le chunk, puis fabrique un `UProceduralMeshComponent` sur le fil jeu.
- État de l'art : génération CPU/GPU priorisée, cancellation coopérative, budgets d’upload et double buffering (de mémoire, à vérifier).
- Défauts : futures en cours semblent attendues au nettoyage (`DestroyCell` attend : `:885-892`) ; pas de priorité par trajectoire ni métrique de backlog.
- Corrections : cancellation token/version de génération ; file prioritaire près de caméra ; budgeter uploads par frame ; instrumenter attente et mémoire.
- Ajouts proposés : cache disque des données de patch déterministes.
- Acceptation : déplacement à 20 m/s pendant 15 min : backlog <= `MaxInFlight`, aucun frame >50 ms attribué à upload et mémoire <=12 Go.
- Effort : L ; risque : élevé ; priorité : P0.

### F-053 — Collision proche et destruction lointaine
- État : fait — `SetCellSolid` bascule les composants taggés `Solid` (`ProceduralPlanet.cpp:895-901`) ; les cellules lointaines sont détruites dans `DestroyCell` (`:885-893`).
- Utilité : conserve collision utile sans faire exploser mémoire/physique ; note 5/5.
- Implémentation : une cellule construite devient solide dans un rayon `6000 + KeySize` autour d’une ancre (`:985-988`), et ses composants/futures sont nettoyés hors zone.
- État de l'art : collision hiérarchique, activation anticipée, cache physique et eviction sans attente sur game thread (de mémoire, à vérifier).
- Défauts : seuil fixe ; destruction attend une future ; pas de preuve contre chute, trou de collision ou oscillation d’activation.
- Corrections : pré-activer devant vitesse ; séparer mesh/rendu/collision ; rendre l’annulation non bloquante ; mesurer churn de composants.
- Ajouts proposés : collision simplifiée de secours pour LOD intermédiaire.
- Acceptation : à 30 m/s, le joueur/véhicule ne traverse jamais le sol et le churn de collision reste <10 cellules/s pendant 5 min.
- Effort : L ; risque : élevé ; priorité : P0.

### F-054 — Gouverneur de LOD selon temps de frame
- État : fait — `FGovernor::Update` (`PlanetDetail.cpp:13-28`) baisse après 1 s au-dessus budget et remonte après 5 s sous 80 % ; il est appelé en jeu après 20 s (`ProceduralPlanet.cpp:477-480`).
- Utilité : garde le prototype utilisable face aux scènes coûteuses ; note 4/5.
- Implémentation : hystérésis temporelle, facteur borné par `MinFactor` et 1, avec pas discret ; exclut les hitches de démarrage.
- État de l'art : contrôle de qualité adaptatif à plusieurs budgets CPU/GPU, percentile/hitch et priorité visuelle (de mémoire, à vérifier).
- Défauts : pilote seulement le temps CPU `DeltaSeconds`, pas GPU ; le résultat documenté 0,40 coupe trop l’herbe proche ; pas de contrôle par sous-système.
- Corrections : combiner GPU et frame pacing ; protéger densité minimale proche ; agir d’abord sur LOD lointain, ombres puis groom ; journaliser chaque changement.
- Ajouts proposés : profil qualité sélectionnable par le titulaire.
- Acceptation : sous surcharge contrôlée 20 ms, retour <=16,7 ms en 3 s sans réduire l’herbe dans un rayon de 35 m sous 80 % de sa densité.
- Effort : M ; risque : moyen ; priorité : P0.

### F-055 — Régénération et point de spawn sûr
- État : fait — `Regenerate` efface puis initialise (`ProceduralPlanet.cpp:331-335`) ; `FindSpawnDirection` échantillonne 6 000 directions (`PlanetShape.cpp:326-342`).
- Utilité : permet nouvelle planète sans soft-lock et soutient le raccourci N ; note 4/5.
- Implémentation : l’initialisation vide chunks/cellules puis reconstruit ; le spawn cherche une zone côtière, sèche et assez plane, et `GetSpawnLocation` l’élève au-dessus du sol (`ProceduralPlanet.cpp:363-365`).
- État de l'art : génération atomique avec écran/état de transition, recherche de spawn validée collision/nav et rollback (de mémoire, à vérifier).
- Défauts : pas de résultat d’échec ; recherche coûteuse synchronisée ; aucun contrôle collision finale, véhicule voisin ou eau ondulée.
- Corrections : retourner statut/diagnostic ; pré-calculer candidats par seed ; sweep capsule après build ; réserver zones véhicules distinctes.
- Ajouts proposés : choix de biome de départ et seed reproductible dans HUD.
- Acceptation : sur 100 graines, spawn à moins de 5° de pente, à >=2 m au-dessus eau/terrain et sans collision capsule lors de l’apparition.
- Effort : M ; risque : moyen ; priorité : P1.

### F-056 — Recherche d’un biome nommé
- État : fait — `AProceduralPlanet::FindBiome` mappe le nom vers `Shape.FindBiomeDirection` (`ProceduralPlanet.cpp:305-312`), dont la recherche est dans `PlanetShape.cpp:290-323`.
- Utilité : téléportation de test, placement de contenu et scénarios ciblant un biome ; note 3/5.
- Implémentation : comparaison exacte au nom anglais de `BiomeName`; la forme échantillonne des directions et retourne la meilleure zone du biome ou zéro.
- État de l'art : index spatial de biomes, requête normalisée/localisée et résultat avec score/étendue (de mémoire, à vérifier).
- Défauts : sensible à la casse et à la langue ; vecteur zéro ambigu ; coût de recherche/succès non exposé ; aucune validation de zone réellement sûre.
- Corrections : normaliser aliases français/anglais ; retourner `TOptional` ou statut ; cacher résultats par seed ; vérifier rayon, pente et disponibilité du patch.
- Ajouts proposés : commande de scénario `teleportBiome` et carte de debug.
- Acceptation : les 15 noms canoniques et alias français résolvent une position dont le biome calculé correspond, sur trois graines, en moins de 50 ms par requête.
- Effort : S ; risque : faible ; priorité : P2.

### F-057 — recentrage de la planète sous le joueur
- État : fait — `AProceduralPlanet::RecenterOnPlayer` compare la verticale locale à Z et appelle `Recenter` au seuil de 0,6° (`Source/CodexMCPTest/ProceduralPlanet.cpp:428-439`), lui-même appelé chaque tick de monde de jeu (`:471-493`).
- Utilité : indispensable (5/5) : c’est le principe qui conserve `CharacterMovementComponent`, animations et Chaos avec une gravité Z sur une sphère.
- Implémentation : une quaternion aligne la normale au pivot sur Z ; la planète, les riders, vitesses physiques, soleil et atmosphère sont tournés rigidement. Un angle supérieur à 5° vide puis reconstruit les cellules (`ProceduralPlanet.cpp:375-425`).
- État de l’art : origin/rebase ou frame locale tournante, avec transformation atomique des acteurs dépendants et précision flottante contrôlée (de mémoire, à vérifier).
- Défauts : la rotation de tous les `ADirectionalLight` et de chaque `ASkyAtmosphere` du monde est globale ; les acteurs non enregistrés comme riders ne suivent pas ; pas de test de conservation des contacts ni de caméra à haute vitesse.
- Corrections : introduire un sous-niveau/repère planétaire explicite ; enregistrer les acteurs dynamiques pertinents automatiquement ; ajouter des tests PIE de position, orientation et vitesse après 100 recentrages.
- Ajouts proposés : continuité réseau et réplication du repère, si le multijoueur sort du hors périmètre ; aucun autre système de gravité radiale.
- Acceptation : sur 100 recentrages à 0,61°, personnage, véhicule et caméra gardent une erreur relative < 1 cm, < 0,1° et < 1 cm/s.
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : M, risque élevé de désynchronisation physique, P0.

### F-058 — masques de continent, marécage et volcan
- État : fait — `Continent`, `MarshMask` et `VolcanoDistance` sont définis dans `PlanetShape.cpp:92-114`; les volcans sont placés lors de l’initialisation sur terre (`:80-89`).
- Utilité : très utile (4/5) : ces macro-structures évitent une planète uniformément bruitée et alimentent relief, biomes et exploration.
- Implémentation : continent par fBm déformé, marais par bruit régional filtré puis humidité/température, et jusqu’à quatre cônes issus de directions pseudo-aléatoires séparées par 160 km (`PlanetShape.h:47-55`).
- État de l’art : champs de densité hiérarchiques, bruit domain-warped et contraintes géologiques/tectoniques multi-échelles (de mémoire, à vérifier).
- Défauts : les volcans sont des cônes isolés sans plaques, coulées ni érosion ; le marais dépend d’un seuil fixe et aucune carte hydrologique ne relie ces masques.
- Corrections : générer une carte de plaques et de bassins à basse fréquence ; drainer les dépressions vers les mers ; exposer nombre, rayon et seuils de volcan au profil de graine.
- Ajouts proposés : caldeiras, champs de lave, deltas et zones humides saisonnières.
- Acceptation : pour 20 graines, exactement 4 volcans terrestres espacés de 160 km minimum et au moins 0,1 % de chaque biome requis, mesurés sur 60 000 directions.
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : L, risque moyen de changer les graines existantes, P2.

### F-059 — relief, normales et falaises
- État : fait — `FPlanetShape::Height` combine abysses, plaines, collines, crêtes, terrasses et microrelief (`PlanetShape.cpp:116-180`) ; `Normal` est évaluée par différences finies (`:197-208`).
- Utilité : indispensable (5/5) : le relief conditionne navigation, silhouettes, collisions, matériaux et éligibilité des biomes.
- Implémentation : le relief est borné entre -6 000 et +20 000 cm ; les falaises quantifient la hauteur par marches de 1 100 cm, tandis que les normales échantillonnent la surface autour de la direction demandée.
- État de l’art : clipmaps/quadtree avec érosion hydraulique ou thermique pré-calculée, normals analytiques/derivées et correction des joints de tuiles (de mémoire, à vérifier).
- Défauts : `Height` est purement procédural sans érosion ni réseau de drainage ; les terrasses artificielles peuvent produire des marches répétitives ; la normale à pas configurable n’est pas adaptée au LOD affiché.
- Corrections : pré-calculer une érosion déterministe par graine dans des tuiles de macrorelief ; choisir le pas de normale selon la résolution ; ajouter morphing ou skirts validés aux transitions de LOD.
- Ajouts proposés : grottes, surplombs et falaises destructibles, aujourd’hui impossibles avec une seule fonction de hauteur.
- Acceptation : 5 000 directions sur 5 graines restent dans [-6 000, 20 000] cm, et un parcours de 2 km ne présente aucune discontinuité de normale > 15° hors falaise.
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : XL, risque élevé pour collision et performance, P1.

### F-060 — chenal de rivière
- État : fait — `River` fabrique un ruban par ligne zéro de bruit déformée (`PlanetShape.cpp:182-188`) et `Height` l’abaisse sous le niveau marin seulement en basses terres (`:159-164`).
- Utilité : très utile (4/5) : les rivières relient les biomes, diversifient les trajets et répondent explicitement à R24.
- Implémentation : un poids 0..1 découpe le terrain vers `-RiverDepth`; le test déclare 2 à 15 % de terres inondées pour trois graines (`Tests/PlanetShapeTests.cpp:132-157`).
- État de l’art : flow map dérivée d’un DEM, accumulation de flux, bassins versants et simulation/érosion hydraulique hors ligne (de mémoire, à vérifier).
- Défauts : le chenal ne connaît ni source, ni aval, ni pente ; il peut se terminer ou se croiser arbitrairement ; eau, courant et cascade ne sont pas calculés à partir de ce graphe.
- Corrections : dériver un réseau de drainage des hauteurs macro ; suivre les cours jusqu’à la mer ; produire largeur, débit, vitesse et chutes pour le matériau, la nage et l’audio.
- Ajouts proposés : lacs, cascades, berges, végétation riparienne et ponts/gués.
- Acceptation : sur 10 graines, 95 % des points de chenal suivis sur 500 m possèdent une direction d’écoulement continue vers une mer ou un lac, sans remontée > 20 cm.
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : L, risque moyen de cohérence terrain-eau, P1.

### F-061 — poids de sol et teinte des biomes
- État : fait — `Weights` renvoie roche, luxuriance, sable et neige (`PlanetShape.cpp:217-234`) et `GroundTint` fournit les teintes propres aux biomes étendus (`:272-287`).
- Utilité : indispensable (5/5) : les transitions de matière et la lisibilité des milieux dépendent de ces signaux déterministes.
- Implémentation : température, humidité, pente et altitude sont filtrées en quatre canaux bornés ; le maillage porte les poids en couleur de sommet et la teinte dans deux UV (`ProceduralPlanet.cpp:65-74`, `:173`).
- État de l’art : splat maps multi-couches avec masques procéduraux, macro-variation, distance blending et données physiques de sol (de mémoire, à vérifier).
- Défauts : les quatre poids ne sont pas normalisés entre eux ; désert et plage partagent le canal bleu ; la teinte est une multiplication, pas un matériau dédié.
- Corrections : établir une palette de couches normalisée, séparer plage/désert/marais/volcan, et conserver des attributs de sol (humidité, granulométrie, fertilité) utilisables par tous les systèmes.
- Ajouts proposés : mouillage durable, neige accumulée, boue et empreintes dépendant du matériau.
- Acceptation : sur 5 000 échantillons, chaque poids reste dans [0,1], la somme de la palette normalisée vaut 1 ± 0,01, et aucune transition visible ne dépasse 10 cm sans masque de rupture.
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : M, risque moyen de régression visuelle, P1.

### F-062 — température et humidité climatiques
- État : fait — `Climate` convertit le résultat d’`Air` en degrés Celsius et humidité bornée (`PlanetShape.cpp:210-215`), puis `Biome` l’emploie pour les forêts, savanes et déserts (`:250-259`).
- Utilité : très utile (4/5) : un climat commun est le bon pivot pour biomes, faune, végétation et météo demandée.
- Implémentation : la sortie est statique par direction/altitude, entre humidité 0..1 et température `Temperature*40-8`; elle n’a ni date ni état météorologique.
- État de l’art : simulation climatique à faible résolution couplée à latitude, altitude, océan, saisons et circulation atmosphérique (de mémoire, à vérifier).
- Défauts : aucune saison, aucun front, aucune ombre pluviométrique réelle ; l’interface de commentaire annonce une météo quotidienne mais aucun code n’en fournit.
- Corrections : ajouter un `FPlanetWeather` déterministe par temps et cellule, alimenté par climat, saison et vent ; publier ses sorties au matériau, Niagara, audio et gameplay.
- Ajouts proposés : pluie, brouillard, neige, orages et température ressentie.
- Acceptation : sur 365 jours simulés, chaque cellule conserve une humidité [0,1], les biomes froids reçoivent ≥ 30 jours de neige et les déserts < 20 jours de pluie.
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : L, risque moyen de multiplication des consommateurs, P1.

### F-063 — biome de plage
- État : fait — l’énumération contient `Beach` (`PlanetShape.h:8-23`) et `Biome` le choisit lorsque le poids sable domine sous 300 cm (`PlanetShape.cpp:247-249`).
- Utilité : utile (4/5) : c’est l’interface jouable entre terre, océan, vagues et véhicules marins.
- Implémentation : la plage est une classe dominante, déterminée par un seuil d’altitude et le canal bleu ; elle peut recevoir des espèces via la chaîne textuelle `Biomes` (`ProceduralPlanet.h:31-37`).
- État de l’art : classification littorale issue de pente, exposition aux vagues, sédiment, marée et distance géodésique à la côte (de mémoire, à vérifier).
- Défauts : pas de marée, de largeur minimale ni de contrôle d’exposition ; un sol sableux bas devient plage même loin d’un rivage topologiquement continu.
- Corrections : calculer la distance au trait de côte et une énergie de houle ; réserver le biome aux bandes connectées à l’océan ; générer pente de berge et sédiment.
- Ajouts proposés : dunes, laisse de mer, rochers côtiers, écume et traces humides.
- Acceptation : dans 100 transects mer-terre, 95 % des plages sont connectées à l’océan et ont une largeur de 5 à 80 m sans rupture de collision.
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : M, risque faible, P2.

### F-064 — biome désertique
- État : fait — `Desert` est classé par sol chaud/sec ou sable hors plage (`PlanetShape.cpp:248`, `:254-257`) et possède une teinte ocre (`:278`).
- Utilité : utile (3/5) : il étend la variété visuelle et les écosystèmes demandés, sans être critique au premier parcours.
- Implémentation : l’aridité découle du champ climatique ; le même canal sable sert aux zones chaudes et à certaines hauteurs.
- État de l’art : aridité fondée sur bilan précipitation/évapotranspiration, érosion éolienne et champs de dunes directionnels (de mémoire, à vérifier).
- Défauts : aucun dépôt éolien, oasis, rocher désertique ou végétation xérophyte spécifique ; le désert dépend de seuils globaux peu paramétrables.
- Corrections : stocker aridité et direction dominante ; instancier dunes/regs/oasis selon écoulement ; définir une palette végétale et faune dédiée.
- Ajouts proposés : tempêtes de sable et traces persistantes sur sol meuble.
- Acceptation : pour 10 graines, les cellules désertiques ont humidité < 0,30, température moyenne > 21 °C et au moins trois variantes de sol visibles sur 1 km².
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : M, risque faible, P3.

### F-065 — biome de prairie
- État : fait — `Grassland` est le repli sec hors forêt dans `Biome` (`PlanetShape.cpp:259`), et les particules le mappent au pollen (`PlanetMotes.cpp:9-12`).
- Utilité : indispensable (5/5) : c’est le milieu de départ et le support principal de l’herbe dense demandée.
- Implémentation : la prairie dépend de `bWet` ; les espèces sont filtrées par masque de biome lors de l’initialisation (`ProceduralPlanet.cpp:290-303`) puis instanciées par cellules.
- État de l’art : écotones continus pilotés par sol, perturbation, pâturage et succession, avec couverture par espèces plutôt qu’une étiquette unique (de mémoire, à vérifier).
- Défauts : pas de distinction prairie sèche/humide, fauche ou passage joueur ; le statut dominant masque les transitions écologiques.
- Corrections : rendre la couverture d’herbe continue depuis les poids de sol ; faire dépendre hauteur/densité de l’humidité et de la perturbation ; réserver des bandes de transition aux lisières.
- Ajouts proposés : fleurs saisonnières, herbe aplatie et comportement de troupeaux quand la faune sera rendue.
- Acceptation : sur une zone de prairie de 1 km², la couverture végétale atteint ≥ 85 %, avec 10 à 40 % de patches d’herbe rase et aucune absence brusque dans les 15 m autour du joueur.
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : M, risque performance élevé, P0.

### F-066 — biome de forêt continentale
- État : fait — `Forest` est retourné pour les zones humides tempérées (`PlanetShape.cpp:250-259`) et l’ambiance lui attribue des oiseaux (`PlanetAmbience.cpp:31`).
- Utilité : indispensable (5/5) : une forêt crédible est centrale à la référence The Forest/GTA et au contraste d’échelle.
- Implémentation : la forêt n’est qu’une étiquette dominée par humidité ; le scatter ne traite que les espèces dont la chaîne contient son nom et instancie des HISM (`ProceduralPlanet.cpp:991-1024`).
- État de l’art : canopée multi-âge, succession, trouées, sous-bois, clustering spatial et LOD d’imposteurs (de mémoire, à vérifier).
- Défauts : ni âge des arbres ni lisière, sol forestier ou trouée ; les plantes sont sélectionnées par recherche textuelle de noms ; aucune mesure de densité forestière en déplacement.
- Corrections : remplacer les chaînes par tags/bitmasks éditables ; générer des peuplements clusterisés et des trouées ; profiler forêt dense avec la cible 16,7 ms.
- Ajouts proposés : bois mort, champignons, sous-bois réactif et destruction sélective.
- Acceptation : dans 1 km² de forêt, densité de canopée 40–75 %, au moins trois strates visibles et 95e centile de frame time ≤ 16,7 ms à 1080p sur la machine cible.
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : L, risque performance élevé, P0.

### F-067 — biome rocheux
- État : fait — la roche est classée quand le poids rouge excède 0,5 (`PlanetShape.cpp:246`) ; ce poids vient de pente et altitude (`:223-233`).
- Utilité : utile (4/5) : elle rend les crêtes lisibles et fournit les surfaces d’escalade demandées.
- Implémentation : le matériau force une part rocheuse selon pente/strates (`build_materials.py:115-120`), mais le biome reste un choix binaire.
- État de l’art : géologie par lithologie, couches orientées, éboulis, fracturation et scan/meshes de falaise intégrés à la distance (de mémoire, à vérifier).
- Défauts : pas de surplomb, de blocs détachés ni de règles de prises ; le même seuil sert aux pics et aux petites pentes accidentées.
- Corrections : produire une carte de rugosité/fracture et des falaises meshées localement ; exposer des prises d’escalade ; placer éboulis sous les pentes raides.
- Ajouts proposés : cavernes et rochers destructibles selon R24/R28.
- Acceptation : 99 % des zones rocheuses ont une pente > 30° ou une altitude > 55 % du maximum ; au moins 1 % des terres est franchissable seulement par escalade.
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : L, risque collision élevé, P1.

### F-068 — biome neigeux
- État : fait — `Snow` est sélectionné par poids neige hors glace (`PlanetShape.cpp:240-245`) ; le test limite sa couverture à 2–20 % des terres pour trois graines (`Tests/PlanetShapeTests.cpp:71-91`).
- Utilité : utile (4/5) : il donne relief climatique, traces et diversité d’exploration.
- Implémentation : le poids découle de la température, le matériau mélange une texture neige et réduit la roche sur pente (`build_materials.py:122-153`).
- État de l’art : accumulation/déneigement saisonniers, masques d’exposition au vent, humidité et traces déformant une hauteur de neige (de mémoire, à vérifier).
- Défauts : neige permanente, sans précipitation ni fonte ; aucune épaisseur physique ni cohérence avec les traces demandées.
- Corrections : ajouter un champ d’accumulation actualisé par météo/température ; écrire les traces dans un clipmap de hauteur ; connecter glissance et particules au même champ.
- Ajouts proposés : congères, avalanches localisées et givre.
- Acceptation : pour trois graines, 2–20 % des terres ont un poids neige > 0,5 ; après une trace de 10 m, la déformation reste visible ≥ 60 s et affecte le matériau.
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : L, risque mémoire/streaming moyen, P2.

### F-069 — biome marécageux
- État : fait — `MarshMask` combine région, humidité et chaleur (`PlanetShape.cpp:97-104`), puis la classe est choisie sous 600 cm (`:247`).
- Utilité : utile (3/5) : il répond à R42 et ajoute une zone de navigation/eau lente distincte.
- Implémentation : le terrain bas est aplati et troué de petites mares (`:152-157`); l’ambiance augmente insectes et oiseaux (`PlanetAmbience.cpp:36`).
- État de l’art : hydrologie de surface, hauteur de nappe, végétation hygrophile et eaux peu profondes connectées (de mémoire, à vérifier).
- Défauts : les mares sont seulement des hauteurs ; il n’existe ni volume d’eau, ni boue, ni roseaux, ni comportement de nage distinct.
- Corrections : transformer les dépressions marécageuses en surfaces d’eau peu profonde ; ajouter sol meuble, végétation et paramètres de déplacement ; relier le biotope à la faune future.
- Ajouts proposés : brume au sol, nénuphars, joncs et voies navigables lentes.
- Acceptation : sur 20 échantillons de marais, 90 % présentent eau ou sol saturé dans un rayon de 10 m, vitesse à pied réduite de 15–30 % et végétation hygrophile visible.
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : L, risque moyen de collision/eau, P3.

### F-070 — biome de savane
- État : fait — la savane est choisie au chaud, humidité entre 0,30 et 0,58 (`PlanetShape.cpp:254-257`) ; sa teinte est définie (`:279`).
- Utilité : utile (3/5) : elle fait le lien écologique entre prairie et désert, et sert à la variété R42.
- Implémentation : c’est un label climatique ; `PlanetMotes::KindFor` lui associe du pollen (`PlanetMotes.cpp:9-12`) et l’ambiance des insectes/oiseaux (`PlanetAmbience.cpp:37`).
- État de l’art : mosaïque herbe-arbres conditionnée par feu, pluies saisonnières, sol et herbivorie (de mémoire, à vérifier).
- Défauts : aucune règle d’espacement d’arbres acacias, saison sèche ou feu ; la savane peut donc partager le même scatter qu’une prairie.
- Corrections : créer une table d’espèces et densités spécifique, avec arbres clairsemés ; moduler herbe et poussière par saison ; ajouter un masque de sol rouge/jaune.
- Ajouts proposés : grands herbivores et routes de migration une fois les acteurs de faune implémentés.
- Acceptation : dans une cellule de savane de 1 km², couverture herbe > 60 %, couverture canopée 5–25 % et aucune espèce de forêt dense ne dépasse 5 % des instances.
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : M, risque faible, P3.

### F-071 — biome de hauts plateaux
- État : fait — `HighPlains` exige 2 600–6 000 cm, pente douce et terrain non humide (`PlanetShape.cpp:252-253`).
- Utilité : utile (3/5) : il évite que les hauteurs soient toutes neigeuses ou rocheuses et favorise les vues lointaines.
- Implémentation : `Height` fabrique des tablelands vers 3 400 cm hors ceintures montagneuses (`PlanetShape.cpp:148-150`) ; la teinte claire est définie (`:281`).
- État de l’art : plateaux issus de couches résistantes, érosion de bord, climat d’altitude et végétation rase (de mémoire, à vérifier).
- Défauts : seuils rigides et plateaux sans bord géologique ; aucune baisse de densité d’air, de température ou de vent local n’en découle.
- Corrections : produire une carte de bord de plateau et des ravins ; diminuer température/biomasse avec altitude ; adapter vent, audio et LOD végétal.
- Ajouts proposés : lacs d’altitude, éboulis et sentiers naturels.
- Acceptation : 90 % des échantillons `HighPlains` sont entre 2 600 et 6 000 cm, avec pente cosinus > 0,93 et humidité de sol sous le seuil forêt.
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : M, risque faible, P3.

### F-072 — biome de forêt tropicale
- État : fait — `TropicalForest` requiert température > 21 °C et humidité > 0,58 (`PlanetShape.cpp:254-257`) ; il reçoit oiseaux/insectes élevés (`PlanetAmbience.cpp:34`).
- Utilité : utile (4/5) : il est nécessaire à la richesse de biomes R42 et à un environnement dense contrasté.
- Implémentation : le code classe le biome et la teinte le verdit (`PlanetShape.cpp:282`), mais ne crée pas de canopée ni espèces propres par lui-même.
- État de l’art : canopée stratifiée, épiphytes, humidité volumétrique, sous-bois occlus et streaming de végétation très dense (de mémoire, à vérifier).
- Défauts : le système d’espèces est générique et aucune preuve ne montre des assets tropicaux, de lianes ou de brouillard humide ; coût non mesuré.
- Corrections : définir des espèces/trois strates tropicales, une densité par hectare et des imposteurs lointains ; profiler avec pluie/brouillard et collision proche.
- Ajouts proposés : rivières ombragées, lianes d’escalade et cycles d’insectes nocturnes.
- Acceptation : dans 1 km² tropical, couverture canopée ≥ 70 %, au moins trois strates et 95e centile ≤ 16,7 ms lors d’une marche de 60 s.
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : XL, risque performance élevé, P2.

### F-073 — biome de forêt de montagne
- État : fait — `MountainForest` est retourné au-dessus de 3 500 cm sur terrain humide (`PlanetShape.cpp:250-253`) et possède teinte et ambiance d’oiseaux (`:283`, `PlanetAmbience.cpp:35`).
- Utilité : utile (3/5) : elle assure une transition crédible entre forêt continentale, roche et neige.
- Implémentation : la classification est une condition altitude/humidité ; aucun algorithme de conifères, limite d’arbres ou pente spécifique n’est ajouté au scatter.
- État de l’art : étagement altitudinal, limite forestière, exposition, neige et peuplements de conifères adaptés à la pente (de mémoire, à vérifier).
- Défauts : une pente très forte peut être forestière si humide ; absence de lisière haute et d’arbres inclinés/clairsemés.
- Corrections : limiter par pente, température et vent ; fournir des espèces de montagne, densité décroissante et un mélange roche-neige ; conserver les corridors de déplacement.
- Ajouts proposés : pins rabougris, falaises enneigées et sentiers d’escalade.
- Acceptation : 95 % des instances d’arbres de forêt de montagne sont entre 3 500 cm et la limite neige, sur pentes ≤ 35°, avec densité décroissante sur les 500 derniers cm d’altitude.
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : M, risque moyen de densité, P3.

### F-074 — biome glaciaire
- État : fait — `Glacier` est distingué de `Snow` sur surfaces plates, hautes ou polaires (`PlanetShape.cpp:240-245`) et reçoit une teinte bleutée (`:284`).
- Utilité : utile (3/5) : il complète les régions polaires et répond au biome demandé, mais ne simule pas encore un glacier.
- Implémentation : la décision est une étiquette de sol statique, sans masse, épaisseur ni déplacement de glace.
- État de l’art : bilan de masse, écoulement glaciaire lent, crevasses, moraines et accumulation/fonte saisonnières (de mémoire, à vérifier).
- Défauts : glacier et neige partagent le même poids ; aucune géométrie de langue glaciaire, glissance ou eau de fonte.
- Corrections : ajouter un champ d’épaisseur/flux pré-calculé par graine ; générer crevasses et moraines ; connecter friction, audio et rivières de fonte.
- Ajouts proposés : lacs proglaciaires, avalanches et effet de vent katabatique.
- Acceptation : 90 % des cellules glaciaires ont pente ≤ 25° et température moyenne < 2 °C ; les matériaux affichent une variation de glace distincte de la neige sur ≥ 80 % de leur surface.
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : L, risque visuel moyen, P3.

### F-075 — biome volcanique
- État : fait — le biome est retourné si `VolcanoDistance < 0,85` (`PlanetShape.cpp:239`) et sa teinte noire est fournie (`:285`).
- Utilité : utile (3/5) : il donne des repères forts à l’exploration et exploite les cônes déjà générés.
- Implémentation : le relief ajoute un cône de 8 000 cm avec cratère de rayon relatif 0,2 (`PlanetShape.cpp:167-174`), puis l’étiquette colore le terrain.
- État de l’art : champs volcaniques avec coulées suivant le relief, matériaux de lave refroidie, émissions Niagara et activité pilotée par état (de mémoire, à vérifier).
- Défauts : pas de lave, fumée, chaleur, danger ou minéraux ; le seuil 0,85 ne suit pas les coulées ni la géologie locale.
- Corrections : générer un réseau de coulées depuis chaque cratère, matérialiser scories/basalte, ajouter Niagara/audio et zones de chaleur sans rendre la planète entière dynamique.
- Ajouts proposés : geysers, tunnels de lave et roches destructibles.
- Acceptation : pour chaque volcan, le sommet/cratère est visible dans un rayon de 40 km, la surface volcanique couvre 1–10 km² et une coulée suit une pente descendante sur ≥ 200 m.
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : L, risque performance/artistique moyen, P3.

### F-076 — biome sous-marin
- État : fait — sous 30 cm, `Biome` retourne `Underwater` sauf profondeur de fosse (`PlanetShape.cpp:238`) ; le type est déclaré dans l’énumération (`PlanetShape.h:8`).
- Utilité : indispensable (5/5) : nage, plongée, bateau, sous-marin et écosystèmes marins en dépendent.
- Implémentation : c’est une catégorie de hauteur ; `GroundTint` la colore (`PlanetShape.cpp:276`) et les données de faune peuvent la cibler, mais aucun rendu d’algues/acteurs n’est produit par ce code.
- État de l’art : bathymétrie, lumière absorbée selon profondeur/turbidité, volumes de végétation/poissons et LOD marin dédié (de mémoire, à vérifier).
- Défauts : aucun asset ou scatter sous-marin ; pas de variation de fond autre que la fonction de hauteur ; la demande R44 reste absente dans l’inventaire.
- Corrections : définir profondeurs photiques, palettes de substrat et espèces de plantes ; instancier végétation/animaux avec culling sous-marin ; mesurer la visibilité et les coûts.
- Ajouts proposés : herbiers, coraux, kelp, bulles et vie marine rendue.
- Acceptation : dans trois profondeurs (2 m, 20 m, 50 m), le fond possède un matériau et une densité de végétation appropriés ; ≥ 90 % des instances sous-marines sont hors mémoire au-delà de 150 m.
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : XL, risque performance élevé, P1.

### F-077 — biome de fosse océanique
- État : fait — `Trench` est choisi sous 75 % de la profondeur océanique (`PlanetShape.cpp:238`) et teinte le sol (`:277`).
- Utilité : utile (3/5) : nécessaire à la variété marine et à la demande de fosses, mais peu accessible sans sous-marin.
- Implémentation : les furrows océaniques de `Height` augmentent la profondeur (`PlanetShape.cpp:123-130`) ; le biome reste uniquement un seuil vertical.
- État de l’art : bathymétrie tectonique, profils en V, sédimentation, pression/obscurité et population abyssale spécialisée (de mémoire, à vérifier).
- Défauts : impossible de distinguer une fosse large d’un fond profond ; pas de pression, visibilité, matériel ou véhicule requis.
- Corrections : calculer distance à l’axe de fosse et pente latérale ; ajouter niveaux de lumière/pression et rendu abyssal ; relier cela à un sous-marin quand il existera.
- Ajouts proposés : sources hydrothermales, poissons abyssaux et objectif d’exploration profond.
- Acceptation : chaque fosse présente une profondeur ≤ -4 500 cm, une largeur 50–500 m et une baisse mesurable de luminosité de 80 % entre surface et fond.
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : L, risque moyen, P3.

### F-078 — grottes, cascades et lacs
- État : absent — `FEATURES.md:84` le déclare absent ; la spec planète exclut explicitement grottes et rivières de son périmètre initial (`docs/specs/planete.md:26-27`), malgré le simple chenal F-060 ajouté ensuite.
- Utilité : très utile (4/5) : R24 les demande pour l’exploration verticale, les parcours et la variété visuelle.
- Implémentation : aucune structure, aucun volume d’eau, Niagara ou composant de grotte n’a été trouvé dans les sources lues ; les rivières actuelles abaissent seulement une heightfield.
- État de l’art : volumes SDF/voxel avec dual contouring ou meshes de grotte, graphes de drainage et cascades Niagara/spline avec collision (de mémoire, à vérifier).
- Défauts : une fonction hauteur ne peut ni former surplomb ni cavité ; pas de bassin fermé ni de débit pour une cascade.
- Corrections : ajouter un sous-système de volumes de densité local aux falaises ; placer grottes par graphe déterministe ; générer lacs depuis bassins et cascades aux ruptures de pente, avec budgets de streaming.
- Ajouts proposés : entrées explorables, stalactites, échos, poissons cavernicoles et points d’intérêt.
- Acceptation : une graine de référence contient ≥ 3 grottes traversables de 50 m, ≥ 2 lacs et ≥ 2 cascades avec eau, collision et culling validés à 60 images/s.
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : XL, risque très élevé de topologie/streaming, P1.

### F-079 — sélection de diffusion et téléversement HISM
- État : fait — `UpdateScatter` parcourt le quadtree par palier, lance jusqu’à huit tâches et charge trois cellules par tick (`ProceduralPlanet.cpp:908-980`) ; `UploadCell` crée les `UHierarchicalInstancedStaticMeshComponent` (`:991-1025`).
- Utilité : indispensable (5/5) : c’est le mécanisme qui rend possible une végétation étendue sans un acteur par plante.
- Implémentation : les cellules voulues sont triées par distance, construites dans le thread pool, détruites hors rayon, et leur collision n’est activée qu’à proximité (`:982-988`).
- État de l’art : streaming spatial priorisé par visibilité/vitesse, HISM/foliage GPU-driven, pools de composants et budget d’upload par temps (de mémoire, à vérifier).
- Défauts : limite d’upload par nombre, non par ms ; le dédoublement de cellules entre tiers n’est pas documenté ; `NewObject`/destruction fréquents risquent des pics et fragmentation.
- Corrections : instrumenter durée de génération/upload, mettre en pool les HISM, dédupliquer explicitement les clés entre tiers et ajouter une priorité de direction de mouvement.
- Ajouts proposés : imposteurs lointains, occlusion GPU et statistiques de mémoire par tier.
- Acceptation : pendant 60 s de vol à 300 m/s, aucun upload ne dépasse 2 ms, aucune frame ne dépasse 33 ms, et le total reste ≤ 60 000 instances vivantes.
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : L, risque performance élevé, P0.

### F-080 — herbe variable, rase et lointaine
- État : partiel — `GrassGrowth` crée des patches (`PlanetShape.cpp:190-195`) et cinq tiers existent (`ProceduralPlanet.cpp:27-34`), mais `UpdateScatter` n’applique pas `GrassGrowth` dans le code lu (`:908-988`).
- Utilité : indispensable (5/5) : R33 et R41 exigent une herbe abondante mais variée, lisible au sol et au loin.
- Implémentation : les tiers tapis et lointain limitent le délestage à 0,8 et leurs HISM retirent ombres/ray tracing (`ProceduralPlanet.cpp:917-921`, `:1007-1019`); la fonction fixe `ShortGrass=11 cm` dans l’API (`PlanetShape.h:65-69`).
- État de l’art : couverture GPU/instance clusters, cartes de densité multi-échelles, cartes de réaction persistantes et imposteurs/mesh shaders lointains (de mémoire, à vérifier).
- Défauts : aucun lien démontré entre la valeur de croissance et l’échelle des instances ; le budget observé est déjà 19,5 ms, au-dessus de 16,7 ms (`docs/PERF.md`).
- Corrections : passer `GrassGrowth` à `BuildCell`, moduler densité/échelle/espèces ; imposer un budget d’instances ; basculer l’herbe lointaine vers imposteurs ou représentation GPU moins coûteuse.
- Ajouts proposés : aplatissement au passage, fauche par véhicule et humidité/saison dans la hauteur.
- Acceptation : sur 1 km² de prairie, 10–40 % des points ont herbe ≤ 11 cm, l’herbe est visible jusqu’à 150 m, et le 95e centile reste ≤ 16,7 ms à 1080p.
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : L, risque performance très élevé, P0.

### F-081 — vent partagé végétation et cheveux
- État : partiel — `UpdateWind` publie direction, force, rafales et position joueur dans `MPC_PlanetWind` depuis `PlanetWaves::Wind` (`PlanetCharacterComponent.cpp:983-1007`) ; les cheveux reçoivent aussi ce vent dans `PlanetHair::Forces` (`PlanetHair.cpp:3-16`).
- Utilité : indispensable (5/5) : R32 demande explicitement une seule source cohérente pour cheveux, végétation et tissus.
- Implémentation : le script éditeur insère un nœud WPO dans six matériaux maîtres (`Scripts/ProceduralPlanet/explorer/build_wind.py:165-189`) ; les HISM coupent le WPO à 25/50 m et figent leurs ombres (`ProceduralPlanet.cpp:1016-1019`).
- État de l’art : champ de vent vectoriel partagé, volumes de rafales, hiérarchie de fréquences et couplage physique léger pour tissus/cheveux (de mémoire, à vérifier).
- Défauts : le vent est temporel global, sans topographie ni abri ; les vêtements ne sont pas raccordés ; les cheveux utilisent force/soldeur distinct et aucune synchronisation perceptuelle n’est mesurée.
- Corrections : formaliser un `WindField` unique avec échantillonnage spatial ; publier vitesse et turbulence aux matériaux, groom et cloth ; valider que tous lisent la même phase à une position donnée.
- Ajouts proposés : vent bloqué par falaises/forêts, sillage de véhicule et tissus physiques.
- Acceptation : à trois positions et 10 instants, écart angulaire entre végétation, groom et tissu ≤ 5° et écart de gain ≤ 10 %, avec zéro WPO hors distance configurée.
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : L, risque performance/artistique élevé, P1.

### F-082 — particules d’ambiance
- État : fait — `KindFor` sélectionne pollen, feuilles ou neige par biome (`PlanetMotes.cpp:5-20`) ; `UpdateMotes` crée une ISM sans collision/ombres et met à jour les instances (`PlanetCharacterComponent.cpp:933-981`).
- Utilité : utile (3/5) : elles renforcent profondeur et météo locale, mais ne remplacent pas les systèmes de gameplay.
- Implémentation : positions déterministes réenroulées autour de l’œil, chute/oscillation et vent sont calculés en C++ (`PlanetMotes.cpp:22-42`), avec un matériau masked à disque (`build_motes.py:14-35`).
- État de l’art : Niagara GPU avec LOD, spawn par volumes, vecteurs de vent et budgets adaptatifs par vue (de mémoire, à vérifier).
- Défauts : mise à jour CPU de toutes les transforms chaque tick ; pas de Niagara malgré la demande ; aucune occlusion, précipitation dense ni réaction à la météo.
- Corrections : migrer les essaims vers Niagara GPU, conserver le même `WindField`, régler le nombre selon frame time et remplacer les feuilles planes par sprites/meshes orientés.
- Ajouts proposés : poussière, embruns, pluie, brouillard et cendres volcaniques.
- Acceptation : 2 000 particules à l’écran ajoutent ≤ 0,3 ms GPU et ≤ 0,2 ms jeu ; aucune particule n’est visible sous l’eau ou à plus de 30 m du volume météo actif.
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : M, risque performance moyen, P2.

### F-083 — ambiance sonore synthétique par biome
- État : fait — `PlanetAmbience::Levels` règle vent, ressac, profondeur, oiseaux et insectes selon milieu/biome (`PlanetAmbience.cpp:5-50`), puis `FDsp::Generate` synthétise bruit filtré, chants et grillons (`:107-130`).
- Utilité : utile (4/5) : l’audio transforme les biomes en lieux reconnaissables et soutient immersion/cues de navigation.
- Implémentation : un `USynthComponent` mono lisse les cibles sur 0,2 s et borne le mixage par `tanh` (`PlanetAmbience.cpp:107-148`); des tests de niveau et RMS existent (`Tests/PlanetAmbienceTests.cpp:13-82`).
- État de l’art : paysages sonores multi-couches avec enregistrements/MetaSounds, spatialisation, propagation, heure/météo et mix adaptatif (de mémoire, à vérifier).
- Défauts : sons synthétiques non localisés, pas de réverbération de grotte ni sources animales ; plusieurs biomes restent silencieux ; l’audition humaine n’a pas été validée dans cet audit.
- Corrections : passer à MetaSounds/cues par biome, ajouter boucles et événements spatialisés, alimenter le mixage par météo/heure et tester au casque avec mesures de loudness.
- Ajouts proposés : eau de rivière, cascades, faune positionnelle, cabine véhicule et occlusion par relief.
- Acceptation : 10 transitions de biome en 5 s ne produisent aucun clic, le niveau intégré reste entre -24 et -14 LUFS, et chaque biome terrestre requis possède ≥ 2 couches audibles distinctes.
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : M, risque faible, P2.

### F-084 — fonctions de vent, courant et vagues
- État : fait — `Wind`, `Current` et `Height` sont centralisés dans `PlanetWaves.cpp:13-45`; les tests vérifient hauteur bornée, vagues mobiles, vent et courant tangent (`Tests/PlanetWavesTests.cpp:11-38`).
- Utilité : indispensable (5/5) : elles sont le socle commun de l’océan dynamique, de la nage, du vent visuel et de R34/R35.
- Implémentation : le vent est une brise sinusoïdale, le courant somme deux gyres tangentiels, et quatre ondes de gravité sont amorties près du rivage selon profondeur. Le shader recopie tables de houle/courant (`build_materials.py:211-231`).
- État de l’art : spectre océanique FFT (Phillips/JONSWAP) ou Gerstner multi-échelle, courant advection-diffusion et bathymétrie/vent locaux (de mémoire, à vérifier).
- Défauts : valeurs globales sans météo ni bathymétrie réelle ; CPU et shader dupliquent les constantes à la main ; aucune vague de rivière/cascade et aucun sillage local F-087.
- Corrections : définir une unique ressource de paramètres générée depuis C++/MPC, coupler amplitude/direction au champ de vent et profondeur, puis ajouter flow maps pour rivières et interaction locale bornée.
- Ajouts proposés : marées, zones de ressac, écume déclenchée par objets et sillages de bateau/personnage.
- Acceptation : CPU et shader concordent à ± 1 cm sur 1 000 positions/temps ; courant ≤ 150 cm/s, vague ≤ `MaxHeight`, et le 95e centile en mer atteint ≤ 16,7 ms à 1080p.
- Effort (S, M, L, XL), risque, priorité (P0 à P3) : L, risque cohérence/performance élevé, P0.

### F-085 — Requêtes de hauteur de mer et de courant pour le gameplay
- État : fait — `Source/CodexMCPTest/ProceduralPlanet.cpp:556` (`SeaHeightAt`) appelle `PlanetWaves::Height`; `:562` (`CurrentAt`) transforme `PlanetWaves::Current` dans l’espace monde.
- Utilité : la nage, les bateaux et les effets doivent partager la même surface que l’océan; note 5.
- Implémentation : la hauteur inverse la transformation de l’acteur, prend la profondeur de `Shape.Height`, puis évalue quatre sinusoïdes; le courant est la somme de deux gyres tangentiels. Les deux fonctions dépendent de l’horloge monde.
- État de l’art : contrat unique CPU/GPU de surface et champ de vitesse, idéalement dérivé du même spectre d’ondes et échantillonné par les systèmes physiques (de mémoire, à vérifier).
- Défauts : le courant ignore profondeur, côte, rivière et vent instantané; `SeaHeightAt` ne peut pas suivre les 12 petites vagues visuelles du matériau.
- Corrections : exposer un `FWaterSample` commun (hauteur, normale, vitesse, turbidité), porter la formule GPU utile au CPU, puis tester l’écart CPU/shader sur 1 000 positions.
- Ajouts proposés : échantillonnage de normale et de vitesse verticale pour flottabilité et caméra.
- Acceptation : sur 1 000 points et 60 secondes, l’écart hauteur gameplay/rendu reste inférieur à 2 cm et le courant reste inférieur ou égal à 150 cm/s.
- Effort : M, risque moyen, priorité P1.

### F-086 — Traces bornées dans la neige et le sable
- État : fait — `Source/CodexMCPTest/PlanetTrails.h:10` fixe un anneau de 192 marques; `PlanetTrails.cpp:13` (`Add`) applique l’espacement par source et réemploie le plus ancien emplacement.
- Utilité : les empreintes et ornières rendent le passage du joueur et des véhicules lisible sans mémoire non bornée; note 4.
- Implémentation : chaque marque conserve position locale XYZ et rayon W; une table `Last` évite les doublons trop rapprochés. Quand `Next` atteint 192, le slot est écrasé.
- État de l’art : cache circulaire de decals ou render targets localisés, avec persistance spatiale et LOD de distance (de mémoire, à vérifier).
- Défauts : aucune durée de vie, type de sol, profondeur, orientation ni sérialisation; 192 marques mondiales font disparaître vite une piste longue.
- Corrections : séparer les anneaux par cellule active, encoder type/intensité/orientation, faire décroître les marques et purger lors du déchargement de cellule.
- Ajouts proposés : accumulation dans une render target locale pour la neige, avec ornières différentes des pas.
- Acceptation : 1 000 marques sur 5 cellules sans allocation par image; une piste de 200 m demeure visible 120 s à moins de 50 m.
- Effort : M, risque moyen, priorité P2.

### F-087 — Ondes et sillages locaux
- État : partiel — `Scripts/ProceduralPlanet/explorer/build_materials.py:261` calcule seulement une zone de turbidité `wake` autour de `Walker`; aucune onde locale ni producteur d’événements n’est trouvé.
- Utilité : sans réaction locale, la nage et les bateaux paraissent découplés de l’eau; note 4.
- Implémentation : le matériau réduit visuellement la clarté dans un rayon de 160 cm autour d’un unique vecteur `Walker`; il ne déforme ni la surface, ni ne mémorise un passage.
- État de l’art : simulation de heightfield locale ou atlas de displacement/normal stamps, bornée autour des acteurs, avec Niagara pour éclaboussures (de mémoire, à vérifier).
- Défauts : un seul acteur est représenté; aucun sillage de véhicule, aucune propagation, et le shader ne connaît ni vitesse ni direction.
- Corrections : publier positions, vitesse et rayon des nageurs/bateaux; injecter des stamps dans une grille caméra de 32–64 m; émettre mousse et spray selon vitesse.
- Ajouts proposés : sillages persistants courts pour bateau et hybride, plus cercles d’entrée dans l’eau.
- Acceptation : un bateau à 1 600 cm/s laisse un sillage directionnel visible pendant au moins 3 s, limité à une zone de 64 × 64 m et inférieur à 0,5 ms GPU.
- Effort : L, risque élevé, priorité P1.

### F-088 — Pluie, neige, brouillard et cycle jour-nuit
- État : absent — `Source/CodexMCPTest/PlanetShape.h:26` ne décrit qu’un climat long terme; la recherche de contrôleur météo, précipitation, brouillard ou horloge solaire ne retourne aucune implémentation.
- Utilité : ces états font varier les biomes et soutiennent la cible réaliste, mais viennent après la stabilité du sol, de l’eau et des performances; note 3.
- Implémentation : aucun système météo; les motes peuvent choisir `Snow` par biome, mais ce n’est ni une chute de neige climatique ni un cycle de temps.
- État de l’art : automate météo déterministe par cellule, pilotant soleil, SkyAtmosphere, VolumetricCloud, fog, Niagara, audio et matériaux (de mémoire, à vérifier).
- Défauts : absence de source de temps, de réplication d’état, de transition, et de lien vers température ou faune.
- Corrections : créer un `PlanetWeatherSubsystem` à graine/horloge; commencer par quatre états et des transitions; alimenter un MPC unique avant d’ajouter Niagara.
- Ajouts proposés : météo locale par biome, humidité du sol et visibilité aérienne.
- Acceptation : scénario de 10 min couvrant soleil, brouillard, pluie et neige, sans variation abrupte supérieure à 10 % par seconde des paramètres de lumière/fog.
- Effort : L, risque élevé, priorité P2.

### F-089 — Végétation sous-marine
- État : absent — `docs/CRITERIA.md:33` donne B6 à 0 et aucune sélection ou instanciation de plantes aquatiques n’est présente dans `Source/`.
- Utilité : nécessaire à l’exploration sous-marine et à la différenciation des fonds; note 4.
- Implémentation : les biomes `Underwater` et `Trench` existent, mais aucun scatter de kelp, corail, herbiers ou rochers biologiques n’en découle.
- État de l’art : génération par profondeur, pente, lumière et courant, rendue par HISM/Nanite avec animation vertex et culling hiérarchique (de mémoire, à vérifier).
- Défauts : le fond ne possède ni couverture, ni palette, ni LOD; le matériau d’eau ne fournit pas un contrat de lumière exploitable.
- Corrections : ajouter des règles de densité dans `PlanetShape`/scatter, trois strates sous-marines, et une exclusion dans les fosses profondes; profiler séparément la caméra sous l’eau.
- Ajouts proposés : algues mobiles, coraux statiques et particules de sédiment pilotées par courant.
- Acceptation : à 10–30 m de profondeur, au moins trois types d’instances apparaissent selon le biome, sans dépasser 1 ms GPU additionnelle à 1080p.
- Effort : L, risque moyen, priorité P2.

### F-090 — Fauche, dégâts d’arbres et destruction de rochers
- État : absent — aucune utilisation de `GeometryCollection` ou de logique de dégâts n’est trouvée; `docs/ASSETS.md:32` indique les objets destructibles absents localement.
- Utilité : répond directement à R28 et rend les véhicules cohérents avec le monde; note 3.
- Implémentation : les véhicules roulent et le vent déplace visuellement la végétation, mais aucun impact ne modifie une instance, un arbre ou un maillage.
- État de l’art : réponse graduée instanciée pour l’herbe, états d’arbre pré-fracturés et Geometry Collections activées uniquement près des impacts (de mémoire, à vérifier).
- Défauts : ni couche de dégâts persistants, ni budget de fragments, ni collision/événement unifié véhicule-terrain.
- Corrections : livrer une tranche verticale : herbe couchée par instance, arbre à trois états, un rocher Geometry Collection; plafonner fragments et persistance par cellule.
- Ajouts proposés : traces de collision, sons, repousse/déchargement déterministe.
- Acceptation : 20 impacts de véhicule en 60 s sans plus de 50 ms d’image, avec dégâts visibles après sortie/retour dans la cellule.
- Effort : XL, risque élevé, priorité P2.

### F-091 — Enregistrements d’espèces de faune
- État : fait — `Source/CodexMCPTest/PlanetFauna.h:22` définit `FSpecies`; `PlanetFauna.cpp:12` contient la table `GSpecies` et `NumSpecies` la rend accessible.
- Utilité : une table stable sépare l’équilibrage écologique du rendu et permet une génération reproductible; note 4.
- Implémentation : chaque entrée porte nom, milieu, masque de biome/profondeur, taille, groupe, vitesses, activité, plage thermique et abondance.
- État de l’art : DataAssets ou tables de données validées, avec variantes visuelles et comportements par espèce plutôt qu’une table C++ figée (de mémoire, à vérifier).
- Défauts : noms et valeurs sont compilés; aucune référence aux meshes, animations, sons, prédateurs ou saisons.
- Corrections : migrer la table vers DataAssets validés au chargement; conserver les identifiants stables et ajouter des pointeurs souples vers représentation/behavior.
- Ajouts proposés : statut de conservation, alimentation, taille de territoire et règles de reproduction.
- Acceptation : 45 fiches chargées sans référence d’asset invalide, et chaque fiche possède milieu, biomes, température, groupe et représentation LOD.
- Effort : M, risque moyen, priorité P1.

### F-092 — Éligibilité de faune par habitat et profondeur
- État : fait — `PlanetFauna.cpp:82` (`DepthAt`) et `:89` (`CanInhabit`) filtrent biomasse, température et profondeur; les tests couvrent les cas de milieu à `Tests/PlanetFaunaTests.cpp:42`.
- Utilité : évite qu’un poisson apparaisse sur une plage ou qu’un animal terrestre soit tiré en pleine mer; note 4.
- Implémentation : une fosse est toujours `Trench`; sinon 60 % de la profondeur océanique sépare surface et fond. `CanInhabit` teste masque de biome, intervalle thermique puis masque de profondeur seulement pour la mer.
- État de l’art : requête d’habitat multicritère incluant profondeur, courant, substrat, lumière, heure et proximité du joueur (de mémoire, à vérifier).
- Défauts : seuil 60 % arbitraire; l’activité journalière n’est jamais évaluée; aucun courant, pente ou alimentation.
- Corrections : passer contexte et règles dans une structure extensible, appliquer `EActivity`, et fournir lumière/profondeur réelles issues de la cellule.
- Ajouts proposés : exclusion autour des routes/véhicules et zones de frai saisonnières.
- Acceptation : 10 000 contextes générés ne retournent aucune espèce hors de son biome, profondeur, température ou fenêtre d’activité.
- Effort : S, risque faible, priorité P1.

### F-093 — Population de faune déterministe
- État : fait — `Source/CodexMCPTest/PlanetFauna.cpp:107` (`SpeciesInCell`) combine filtre d’habitat et `Hash01` de graine, cellule et index; `Tests/PlanetFaunaTests.cpp:114` vérifie le déterminisme.
- Utilité : garantit que le streaming et le recentrage ne font pas varier arbitrairement l’écosystème; note 5.
- Implémentation : chaque espèce admissible est retenue si un hash stable est inférieur à son abondance; aucune mémoire de population n’est maintenue.
- État de l’art : échantillonnage déterministe stratifié par cellules, puis simulation locale éphémère avec graines stables et budgets de densité (de mémoire, à vérifier).
- Défauts : toutes les espèces sont indépendantes; pas de capacité de charge, de distance minimale, de saison ni de persistance des individus vus.
- Corrections : générer d’abord des groupes candidats par sous-cellule, imposer les plafonds par milieu et conserver un état court pour interactions près du joueur.
- Ajouts proposés : densité dépendante de la distance au joueur et de l’heure.
- Acceptation : pour 100 graines × 1 000 cellules, deux évaluations donnent exactement les mêmes indices et aucune cellule ne dépasse un plafond configuré de 12 groupes visibles.
- Effort : M, risque moyen, priorité P1.

### F-094 — Déplacement déterministe des groupes
- État : fait — `Source/CodexMCPTest/PlanetFauna.cpp:121` (`MemberOffset`) produit une orbite par individu; `Tests/PlanetFaunaTests.cpp:143` contrôle stabilité et mouvement.
- Utilité : fournit une animation de foule reproductible même lorsque les cellules sont rechargées; note 3.
- Implémentation : un `FRandomStream` issu de graine et membre choisit rayon, phase et vitesse; les individus tournent en cercle, avec oscillation verticale pour l’air et la mer.
- État de l’art : steering de banc/volée, évitement, leader pathfinding et animation GPU, tout en conservant une graine stable de groupe (de mémoire, à vérifier).
- Défauts : orbites circulaires artificielles, pas de déplacement du centre, pas d’orientation, évitement, terrain ou obstacle.
- Corrections : produire une trajectoire de centre déterministe par cellule, puis un steering local borné; projeter les animaux terrestres sur le terrain et intégrer courant pour les nageurs.
- Ajouts proposés : comportements fuite, repos, alimentation et migration.
- Acceptation : 100 groupes restent dans un rayon de formation configuré, évitent le terrain solide et montrent moins de 1 % de collisions inter-individus sur 5 min.
- Effort : L, risque élevé, priorité P2.

### F-095 — Données de faune des plages aux neiges
- État : fait — `Source/CodexMCPTest/PlanetFauna.cpp:12-59` déclare animaux terrestres et volants pour plage, désert, prairie, forêt, roche et neige.
- Utilité : les premiers biomes parcourus doivent avoir une identité sonore et visuelle distincte; note 4.
- Implémentation : la table associe par exemple crabe/mouette, chameau/faucon, cheval/alouette, cerf/hibou, bouquetin/aigle et lièvre/harfang à leurs masques de biomes.
- État de l’art : densités et espèces placées par données écologiques locales, complétées par des variantes de sexe, âge et comportement (de mémoire, à vérifier).
- Défauts : une ou deux espèces nominales par biome ne constituent pas un écosystème; aucune ressource de rendu ne leur est associée.
- Corrections : définir des quotas de diversité par biome, une représentation proche/moyenne/lointaine et des tests de densité; garder la table actuelle comme noyau de design.
- Ajouts proposés : insectes au sol, petits prédateurs et charognards pour chaque biome émergé.
- Acceptation : chacun des six biomes affiche au moins trois taxons rendus (sol, air, petit animal) à moins de 150 m dans un parcours de 10 min.
- Effort : L, risque moyen, priorité P2.

### F-096 — Données de faune des marais aux forêts de montagne
- État : fait — `Source/CodexMCPTest/PlanetFauna.cpp:20-61` couvre marais, savane, hauts plateaux, forêt tropicale et forêt de montagne dans `GSpecies`.
- Utilité : ces biomes intermédiaires empêchent la planète de se limiter aux cartes postales les plus évidentes; note 3.
- Implémentation : capybara/héron/libellule, éléphant/vautour, yak/condor, tapir/macao et sanglier/faucon utilisent les mêmes champs de table que les autres espèces.
- État de l’art : assemblages écologiques avec rareté, cycles horaires et corrélations proie-prédateur plutôt qu’une simple liste indépendante (de mémoire, à vérifier).
- Défauts : les ensembles ne sont ni associés à une végétation/abri, ni distingués en densité, ni exécutés par un système de jeu.
- Corrections : relier chaque taxon à des tags de végétation, altitude et activité; ajouter tests de couverture et scènes de contrôle par biome.
- Ajouts proposés : migration de savane, oiseaux de canopée et amphibiens de marais.
- Acceptation : cinq biomes donnent chacun au moins deux groupes compatibles dans 95 % des cellules admissibles échantillonnées sur trois graines.
- Effort : M, risque moyen, priorité P2.

### F-097 — Données de faune des glaciers, volcans, fonds et fosses
- État : fait — `Source/CodexMCPTest/PlanetFauna.cpp:25-78` contient mammouth/lézard/volatiles et neuf espèces marines de surface, fond et fosse.
- Utilité : donne un socle de diversité aux zones extrêmes et à l’exploration sous-marine; note 4.
- Implémentation : les espèces marines portent un masque `DepthMask`; `Deep Squid`, baudroie et isopode sont filtrés par biome/profondeur dans `CanInhabit`.
- État de l’art : biomes abyssaux rendus par classes de profondeur/lumière et espèces adaptées, avec LOD extrêmement agressif hors caméra (de mémoire, à vérifier).
- Défauts : les températures de mer ne sont pas dérivées du vrai milieu; mammouth et lézard restent des données sans assets ni comportement.
- Corrections : calculer température et lumière sous-marines par cellule; créer un proxy Niagara pour bancs et des acteurs limités pour mégafaune; vérifier les coûts de fosse.
- Ajouts proposés : bioluminescence, coraux profonds et poissons de récif.
- Acceptation : les espèces de fosse ne sont jamais sélectionnées hors `Trench`, et une scène abyssale maintient au moins 55 images/s à 1080p avec 200 proxies.
- Effort : L, risque élevé, priorité P2.

### F-098 — Acteurs, animation et IA de faune
- État : absent — le commentaire de `Source/CodexMCPTest/PlanetFauna.h:7-11` indique explicitement « No rendering, no actor »; aucune intégration de `SpeciesInCell` dans le monde n’est trouvée.
- Utilité : c’est le passage indispensable de la taxonomie à un monde vivant; note 5.
- Implémentation : seules règles pures et données existent; les acteurs, meshes, Animation Blueprints, StateTree, navigation et évitement sont absents.
- État de l’art : représentation hybride : Niagara/AnimToTexture pour masse lointaine, acteurs IA limités près du joueur, streaming et culling par cellule (de mémoire, à vérifier).
- Défauts : aucune faune ne peut être vue, entendue, fuir, nager, voler ou respecter le terrain.
- Corrections : créer d’abord une espèce terrestre, un banc et un oiseau avec spawn cellulaire; ajouter LOD de représentation, navmesh local/steering et désactivation hors rayon.
- Ajouts proposés : chaîne alimentaire légère, interactions véhicule et empreintes.
- Acceptation : 3 classes de faune actives dans une cellule, transition acteur/proxy sans pop visible à 50 m, et moins de 1 ms CPU moyen pour 50 entités proches.
- Effort : XL, risque élevé, priorité P1.

### F-099 — Réapparition et téléportation
- État : fait — `Source/CodexMCPTest/PlanetCharacterComponent.cpp:103` (`Respawn`) délègue à `TeleportToDirection`; `:110` recentre, construit la destination et téléporte le personnage.
- Utilité : sécurise l’exploration planétaire et les essais reproductibles, sans réintroduire de gravité radiale; note 5.
- Implémentation : la direction de spawn vient de `FindSpawnDirection`; la planète est recentrée sous la verticale Z, `BuildNow` prépare le terrain, puis le personnage est posé à demi-capsule + 40 cm et placé en chute.
- État de l’art : téléportation avec préchargement asynchrone, validation capsule/navmesh et fondu caméra pour masquer l’arrivée de streaming (de mémoire, à vérifier).
- Défauts : `BuildNow` est synchrone; aucune vérification de collision finale ou de volume d’eau; la chute peut être visible.
- Corrections : précharger la cellule de destination, faire un sweep de capsule et choisir un secours déterministe; signaler progression au HUD puis appliquer un fondu court.
- Ajouts proposés : points de voyage découverts et reprise après mort/véhicule détruit.
- Acceptation : 100 téléportations sur trois graines posent la capsule hors collision et au-dessus du sol/eau en moins de 2 s, sans pic supérieur à 50 ms.
- Effort : M, risque moyen, priorité P1.

### F-100 — Entrées marche, course, sprint, accroupissement et saut
- État : partiel — `UPlanetInput::Read` est la source d’intention, appelée à `PlanetCharacterComponent.cpp:797`; les actions de locomotion restent majoritairement portées par le CharacterMovement et les mappings d’assets.
- Utilité : c’est le socle de tous les déplacements demandés et du système unique CMC; note 5.
- Implémentation : le composant lit mouvement, actions et modificateurs, puis les systèmes spéciaux consomment l’intention; le code audité ne définit pas la machine d’états complète marche/course/sprint/accroupi/saut ni ses animations.
- État de l’art : Enhanced Input séparé des intentions de gameplay, locomotion CMC avec AnimBP/motion matching et tests de transitions (de mémoire, à vérifier).
- Défauts : dépendance implicite aux Blueprints et mappings non inspectables dans cette passe; pas de contrat chiffré des vitesses ou transitions dans C++.
- Corrections : documenter les actions et vitesses dans un DataAsset; exposer les états CMC au composant; ajouter un scénario automatique pour chacune des cinq allures.
- Ajouts proposés : remappage manette et accessibilité (maintien/bascule, sensibilité).
- Acceptation : scénario 60 Hz vérifie marche, course, sprint, accroupi et saut avec des vitesses dans ±5 % des valeurs configurées, sur QWERTY et AZERTY.
- Effort : M, risque moyen, priorité P0.

### F-101 — Démarrage, mise à jour et fin de glissade
- État : fait — `PlanetCharacterComponent.cpp:177` (`StartSlide`), `:193` (`EndSlide`) et `:203` (`UpdateSlide`); la règle de pente est `PlanetMoves::SlideStep`.
- Utilité : donne l’élan Apex demandé tout en conservant CharacterMovementComponent; note 5.
- Implémentation : entrée à 420 cm/s au sol, friction 0,15, freinage 220, impulsion de 180 cm/s et accroupissement; l’étape applique gravité projetée, rotation limitée et plafond 2 200 cm/s, puis sort sous 250 cm/s, en l’air ou après 6 s.
- État de l’art : mode CMC custom ou capacité de déplacement avec courbe de friction, pente, caméra et animation synchronisées (de mémoire, à vérifier).
- Défauts : constantes éparpillées, pas de contrôle de plafond bas, pas de caméra ni d’effet audio/particules; `Action` concurrence les animations Blueprint.
- Corrections : regrouper les paramètres dans un DataAsset, tester les obstacles bas et appliquer une courbe de caméra/FOV; conserver la règle pure pour les tests.
- Ajouts proposés : friction par matériau, poussière/neige et glissade sous pente.
- Acceptation : sur pentes 0°, 10° et 25°, la vitesse ne dépasse jamais 2 200 cm/s, la sortie survient sous 250 cm/s et aucune capsule ne traverse un plafond de 120 cm.
- Effort : M, risque moyen, priorité P0.

### F-102 — Saut glissé (slide-hop)
- État : partiel — `Source/CodexMCPTest/PlanetCharacterComponent.cpp:219-228` conserve la vitesse XY au saut; aucune animation, fenêtre d’entrée ou contrôle spécifique n’est implémenté.
- Utilité : l’enchaînement est attendu par la demande Apex et rend la glissade expressive; note 4.
- Implémentation : après 0,1 s de glissade, un saut appelle `EndSlide`, désaccroupit, remet XY identique, fixe Z à `JumpZVelocity` et passe CMC à `MOVE_Falling`.
- État de l’art : conservation d’élan encadrée par fenêtre/courbe, contrôle aérien et animation additive, afin d’éviter une vitesse infinie (de mémoire, à vérifier).
- Défauts : aucune perte d’énergie horizontale ni cooldown; le résultat dépend directement de `JumpZVelocity` et ne distingue pas un hop d’un saut normal.
- Corrections : ajouter fenêtre 0,1–0,35 s, coefficient de conservation configurable et cooldown; instrumenter vitesse avant/après dans le replay.
- Ajouts proposés : animation hop, son de contact et bonus seulement sur pente favorable.
- Acceptation : 20 slide-hops à plat maintiennent 80–95 % de la vitesse horizontale initiale et ne permettent pas de dépasser 2 200 cm/s.
- Effort : S, risque moyen, priorité P1.

### F-103 — Recherche de paroi et rebond mural
- État : fait — `PlanetCharacterComponent.cpp:376` (`TryWallBounce`) balaie 90 cm; `:393` (`FindWall`) sert l’escalade; `PlanetMoves.cpp` fournit `WallBounce` testé à `Tests/PlanetMovesTests.cpp:29`.
- Utilité : apporte une lecture Apex sans créer un second système de mouvement; note 4.
- Implémentation : en chute, saut et délai de 0,4 s, une sphère de 22 cm vérifie une paroi statique inclinée de moins de 0,62 sur Z; la vitesse est réfléchie par la règle pure et la rotation suit le nouvel élan.
- État de l’art : détection capsule/multi-trace, fenêtre de grâce, direction caméra et retour d’animation/FX selon surface (de mémoire, à vérifier).
- Défauts : seulement `ECC_WorldStatic`, distance fixe, aucun matériau ni animation; la norme Z suppose l’axe monde plutôt que le `UpAt` planétaire.
- Corrections : projeter le test dans le repère `UpAt`, ajouter une trace capsule et les canaux d’escalade; paramétrer cooldown, angle et force.
- Ajouts proposés : rebond sur murs mobiles et signal d’accessibilité à la caméra.
- Acceptation : 100 essais sur parois de 60°–90° donnent un départ opposé à la paroi et une vitesse verticale supérieure à 520 cm/s, sans déclenchement sur sol/pente.
- Effort : M, risque moyen, priorité P1.

### F-104 — Escalade
- État : fait — `Source/CodexMCPTest/PlanetCharacterComponent.cpp:415` (`UpdateClimb`) passe en vol contrôlé après deux sweeps; la sortie de rebord est calculée dans le même symbole.
- Utilité : répond au besoin explicite d’escalade et rend les falaises explorables; note 5.
- Implémentation : maintenir saut 0,18 s en chute devant une paroi abrupte démarre le mode; les entrées déplacent à 190 cm/s le long de la paroi, les sweeps poitrine/tête détectent le sommet, accroupi lâche et saut arrière éjecte.
- État de l’art : détection de prises/ledge, IK mains-pieds, root motion ou warping et validation de surface/capsule au sommet (de mémoire, à vérifier).
- Défauts : `MOVE_Flying` contourne collision et gravité, aucune prise ni stamina; la sortie est une impulsion sans placement garanti sur le rebord.
- Corrections : valider une capsule au sommet, conserver l’état CMC custom mais contraindre distance/paroi, et piloter IK/montage par tags de surface.
- Ajouts proposés : escalade latérale, fatigue, surfaces interdites mouillées/glacées.
- Acceptation : 50 montées de parois 60°–90° sur 2–4 m atteignent un emplacement capsule libre sur le rebord, sans traversée ni chute sous le terrain.
- Effort : L, risque élevé, priorité P1.

### F-105 — Animation de franchissement et rétablissement
- État : partiel — `UpdateClimb` traite le rebord par impulsion (`PlanetCharacterComponent.cpp:450-454`); `CallEvent` à `:135` n’est qu’un contrat dynamique Blueprint et aucun montage dédié de mantle/vault n’est appelé.
- Utilité : la traversée doit paraître physique et lisible, pas seulement corriger la position; note 4.
- Implémentation : lorsque la tête ne touche plus la paroi pendant une progression, le personnage quitte l’escalade avec vitesse vers le haut/avant; le code ne détecte ni hauteur de muret ni cible de pose.
- État de l’art : traces basse/haute, sélection vault/mantle, Motion Warping vers une cible et montage animé avec correction capsule (de mémoire, à vérifier).
- Défauts : animation absente du chemin C++; le saut peut finir avant/après le rebord et ne distingue pas obstacle bas d’une falaise.
- Corrections : créer les tests de deux hauteurs d’obstacle, calculer un transform cible libre, déclencher un montage de vault ou mantle et verrouiller le déplacement jusqu’à la pose.
- Ajouts proposés : variantes lente/rapide, caméra et sons de mains/pieds selon matériau.
- Acceptation : sur obstacles de 0,8 m et 2 m, 30 franchissements atteignent une pose finale stable avec animation visible et erreur de position finale inférieure à 15 cm.
- Effort : L, risque élevé, priorité P1.

### F-106 — Nage de surface et sous-marine
- État : fait — `Source/CodexMCPTest/PlanetCharacterComponent.cpp:235` (`UpdateSwim`) bascule en `MOVE_Flying`, suit `SeaHeightAt`, ajoute `CurrentAt` et distingue plongée/surface.
- Utilité : indispensable au véhicule marin, à l’océan transparent et aux fonds explorables; note 5.
- Implémentation : l’entrée en eau compare pieds, fond et surface; la surface flotte autour d’un tirant d’eau de 100 cm, la plongée suit le regard en 3D à 260/420 cm/s, le courant déplace le corps et les montages idle/nage changent selon vitesse.
- État de l’art : composant de nage avec volume d’eau, flottabilité capsule, courant, collision, animation/IK et réponse caméra/postprocess cohérentes (de mémoire, à vérifier).
- Défauts : `MOVE_Flying` ne modélise ni traînée directionnelle ni volumes multiples; détection surface par hauteur locale, pas par volume/collision; les petites vagues shader diffèrent de la physique.
- Corrections : faire retourner normale/profondeur au contrat d’eau, ajouter drag et poussée selon immersion, et tester la sortie sur rive/rocher/courant fort.
- Ajouts proposés : roulis de caméra, sprint de nage, plongée depuis saut et interactions avec faune.
- Acceptation : un scénario de 5 min couvre entrée, surface, plongée à 6 m, remontée et sortie sans traversée du fond; l’écart vertical à la surface CPU reste inférieur à 5 cm.
- Effort : L, risque élevé, priorité P0.

### F-107 — Respiration
- État : fait — `Source/CodexMCPTest/PlanetMoves.cpp` (`Breathe`) est testé à `Tests/PlanetMovesTests.cpp:42-50`; `UpdateSwim` l’appelle à `PlanetCharacterComponent.cpp:244` et `:281`.
- Utilité : donne une contrainte claire à l’exploration sous-marine et soutient le HUD minimal; note 3.
- Implémentation : la jauge décroît de façon bornée sous l’eau, remonte hors de l’eau; la constante de domaine est `BreathSeconds = 30`, et à zéro le nageur reçoit une poussée vers le haut.
- État de l’art : ressource respiratoire déclenchée par l’immersion de la tête, avec sons, vignette, secours et intégration équipement/pression (de mémoire, à vérifier).
- Défauts : aucun dégât, avertissement, persistance ni équipement; le test est une règle pure et ne valide pas la détection de tête en jeu.
- Corrections : centraliser les seuils (50/20/0 %), publier les événements HUD/audio, définir la conséquence à zéro et tester caméra sous eau contre corps sous eau.
- Ajouts proposés : bouteille/combinaison pour plongée longue et pression en profondeur.
- Acceptation : après 30 ± 1 s de tête immergée, air = 0 %, trois avertissements sont émis et la remontée forcée commence; hors eau, retour à 100 % en 6 ± 0,5 s.
- Effort : S, risque faible, priorité P1.

### F-108 — EVA, gravité et vue orbitale
- État : fait — `PlanetCharacterComponent.cpp:324` (`UpdateSpace`) applique propulsion six axes et `PlanetMoves::GravityShare`; `:619` (`UpdateOrbit`) pilote la caméra orbitale.
- Utilité : satisfait la continuité sol-espace demandée et démontre l’échelle planétaire sans gravité radiale; note 4.
- Implémentation : au-dessus de 600 m, le personnage passe en vol; la gravité diminue de 500 à 900 m, la poussée est réduite par cette part, vitesse plafonnée à 6 000 cm/s et l’atterrissage rétablit la chute/ragdoll éventuel. La vue orbitale est une caméra distante 1,4–4 rayons.
- État de l’art : locomotion EVA inertielle avec combinaison, gestion atmosphère/pression, collision à grande échelle et streaming orbit-to-ground progressif (de mémoire, à vérifier).
- Défauts : seuils très bas et linéaires, pas de combinaison ni carburant, pas d’orbite physique; la vue orbitale est une caméra, pas une transition de gameplay continue.
- Corrections : définir une échelle d’altitude cohérente, séparer EVA et caméra orbitale, ajouter propulseur/fuel HUD et vérifier le streaming sans `BuildNow` bloquant.
- Ajouts proposés : rentrée thermique visuelle, stabilisation automatique et véhicule spatial.
- Acceptation : un parcours sol → 900 m → sol conserve une verticale Z stable, n’excède pas 6 000 cm/s et ne produit aucune chute sous terrain sur 10 répétitions.
- Effort : L, risque élevé, priorité P2.

### F-109 — Ragdoll et relevé
- État : partiel — `Source/CodexMCPTest/PlanetCharacterComponent.cpp:159` (`ToggleRagdoll`) appelle dynamiquement `Ragdoll_Start` et `Ragdoll_End`; ni résultat de ces événements ni pose de relevé ne sont vérifiés par le code C++.
- Utilité : les chutes, atterrissages durs et accidents de véhicule doivent avoir une conséquence corporelle crédible; note 3.
- Implémentation : R déclenche les événements Blueprint; une chute au-dessus de 1 700 cm/s et un atterrissage EVA dur appellent la même bascule. L’état `Ragdoll` bloque les autres actions mais `ActionTime` n’est pas exploité pour un relevé automatique.
- État de l’art : physique contrôlée avec récupération choisie face/ventre, vérification d’espace capsule et blend vers animation locomotion (de mémoire, à vérifier).
- Défauts : contrat Blueprint opaque, pas de timeout, pas de validation de collision/sol ni d’animation de récupération définie.
- Corrections : remplacer l’appel par une interface typée, mesurer orientation/sol, sélectionner montage face/ventre et refuser le relevé sans capsule libre.
- Ajouts proposés : dégâts légers, réaction aux collisions de véhicule et protection caméra.
- Acceptation : 20 chutes à trois orientations donnent un ragdoll puis un relevé animé en moins de 4 s, sans capsule coincée ni téléportation visible.
- Effort : M, risque moyen, priorité P2.

### F-110 — Bascule et mise à jour des cheveux
- État : fait — `Source/CodexMCPTest/PlanetCharacterComponent.cpp:48` déclare `planet.HairSimulation`; `:837` (`UpdateHair`) charge le groom, active solveur/collisions et transmet les forces de `PlanetHair`.
- Utilité : les cheveux longs avec inertie et vent commun sont une demande explicite de qualité du personnage; note 3.
- Implémentation : le composant cherche `Hair`, charge assets/binding, copie contraintes, active simulation, ajoute collisions des meshes et applique gravité, traînée et vitesse d’air issues du vent et de la vitesse personnage; la console peut figer la simulation.
- État de l’art : groom simulé avec LOD par densité/distance, collisions contrôlées, budget dynamique et wind field unique partagé (de mémoire, à vérifier).
- Défauts : chargements synchrones dans Tick jusqu’à succès, nom/chemins d’assets figés, pas de garde de coût; `PERF.md` indique 19,5 ms globalement contre budget 16,7 ms avec cheveux/graminées.
- Corrections : précharger à BeginPlay, déplacer les références dans propriétés souples, appliquer LOD/qualité selon budget et profiler simulation/visibilité séparément.
- Ajouts proposés : coiffures sélectionnables, réaction eau et coupe qualité pour GPU cible.
- Acceptation : à 1080p, cheveux simulés restent sous 2,2 ms GPU et le budget d’image 16,7 ms est tenu dans la scène de référence; la bascule ne crée pas de hitch supérieur à 16,7 ms.
- Effort : M, risque élevé, priorité P1.

### F-111 — Tenues et tissu
- État : absent — `docs/CRITERIA.md:73` donne C13 à 0 et `:75` C15 à 0; `docs/ASSETS.md:30` ne liste que des plugins expérimentaux, sans comportement ou asset de tenue intégré.
- Utilité : plusieurs tenues/accessoires et leur réaction au vent complètent le personnage MetaHuman et la cible de réalisme; note 3.
- Implémentation : aucune tenue sélectionnable, composant Chaos Cloth, collision, simulation ou lien au vent n’est trouvé. La présence de plugins n’est pas une implémentation.
- État de l’art : vêtements vêtus/LODés avec Chaos Cloth, collisions simplifiées, cache de simulation et paramètres de vent cohérents avec cheveux/végétation (de mémoire, à vérifier).
- Défauts : pas de contenu, de pipeline d’import, de budget ni de compatibilité annoncée avec le groom et le véhicule.
- Corrections : intégrer une seule tenue autorisée et traçable, créer collision simplifiée, lier le MPC de vent, définir LOD et désactiver la simulation dans véhicule/EVA si nécessaire.
- Ajouts proposés : trois silhouettes, accessoires rigides et presets météo.
- Acceptation : une tenue Chaos Cloth visible réagit au vent et à la course sans pénétration majeure pendant 60 s, avec coût GPU/CPU additionnel inférieur à 1,5 ms.
- Effort : L, risque élevé, priorité P2.

### F-112 — Localisation QWERTY/AZERTY
- État : fait — `Source/CodexMCPTest/PlanetKeys.cpp:21` traduit les lettres selon scancodes Windows; `PlanetCharacterComponent.cpp:648` (`AdaptInputToKeyboard`) duplique et remplace les mappings; tests à `Tests/PlanetKeysTests.cpp:25-30`.
- Utilité : évite que les commandes de déplacement soient inaccessibles à une part importante des joueurs francophones; note 4.
- Implémentation : `MapVirtualKeyW` lit le caractère de la touche physique QWERTY; seules lettres A–Z sont remappées, la ponctuation reste inchangée. Le composant détecte le changement de layout, restaure les contextes originaux, puis ajoute une copie localisée des contextes à pied et véhicule.
- État de l’art : Enhanced Input avec remappage par périphérique/localisation, interface de rebinding et tests matériels sur layouts pris en charge (de mémoire, à vérifier).
- Défauts : Windows seulement; lecture de layout potentiellement liée au thread/processus plutôt qu’à l’utilisateur ciblé; mappings non alphabétiques et manette hors périmètre.
- Corrections : couvrir layouts cibles dans tests intégrés, exposer rebinding joueur, vérifier le layout de la fenêtre active et persister le choix explicite en cas de détection ambiguë.
- Ajouts proposés : disposition Bépo et affichage dynamique des touches dans le HUD/aide.
- Acceptation : sur layouts Windows QWERTY et AZERTY, les actions avant/gauche correspondent respectivement à W/A et Z/Q pour marche et véhicule, y compris après changement à chaud, sur 100 bascules.
- Effort : M, risque moyen, priorité P1.

### F-113 — entrées simulées
- État : fait — `UPlanetInput::Simulate` mémorise une intention et ses fronts montants (`Source/CodexMCPTest/PlanetInput.cpp:16`), et `ClearSimulation` la retire (`:46`).
- Utilité : permet de rejouer les gestes de déplacement sans périphérique humain ; note 5/5.
- Implémentation : état global optionnel, remplacé à chaque appel ; les fronts saut/accroupi ne vivent qu’à `GFrameCounter + 1`, puis `Read` efface les fronts (`PlanetInput.cpp:51`). Cela contourne les appareils mais pas nécessairement Enhanced Input.
- État de l’art : injection au niveau Enhanced Input ou Automation Driver avec horodatage déterministe et capture de périphérique (de mémoire, à vérifier).
- Défauts : global au processus, sans identifiant de joueur ni horloge fixe ; interaction/mode sont considérés pressés à chaque appel ; le commentaire confirme que les actions GASP peuvent ne pas les recevoir.
- Corrections : injecter dans le sous-système Enhanced Input du joueur ; représenter press/release ; associer l’état au contrôleur ; journaliser frame et source.
- Ajouts proposés : une API de simulation manette et un test de coexistence avec les entrées réelles.
- Acceptation : sur 600 frames à 60 Hz, 100 % des fronts press/release attendus sont vus une seule fois par le mapping du personnage.
- Effort (M), risque moyen, priorité P1.

### F-114 — apparition et activation des véhicules
- État : fait — `AProceduralPlanet::SpawnVehicles` détruit puis reconstruit la liste (`Source/CodexMCPTest/ProceduralPlanet.cpp:613`) ; `SetVehicleActive` pilote l’activité Chaos (`:687`).
- Utilité : rend les véhicules disponibles après génération ou régénération de planète ; note 5/5.
- Implémentation : les pawns précédents sont détruits, voitures et crafts sont créés à des positions préparées, les acteurs sont ajoutés aux riders ; l’activation désactive/active simulation et composants pour les voitures, tandis que les crafts traitent leur propre état.
- État de l’art : spawners déclaratifs par type, pooling et streaming World Partition, avec état sérialisable (de mémoire, à vérifier).
- Défauts : destruction/recréation perd carburant, dégâts et position ; liste de parc figée ; aucune validation d’un point libre, d’un intérieur ou d’une disponibilité d’asset.
- Corrections : définir des fiches véhicule data-driven ; choisir les points par requête de sol/eau ; conserver l’état par identifiant ; pooler les acteurs éloignés.
- Ajouts proposés : gestion du sous-marin, vélo, moto, hélicoptère et vaisseau demandés.
- Acceptation : une régénération crée exactement 10 catégories demandées, chacune à moins de 2 cm de son support et sans collision initiale pendant 30 s.
- Effort (L), risque moyen, priorité P1.

### F-115 — dérapage au frein à main
- État : fait — `UpdateDrift` applique `PlanetMoves::DriftGrip` et modifie les roues Chaos (`Source/CodexMCPTest/PlanetCharacterComponent.cpp:690`).
- Utilité : répond directement au comportement véhicule R20 et différencie conduite/arcade ; note 4/5.
- Implémentation : pendant la conduite, le saut devient frein à main (`PlanetCharacterComponent.cpp:781-784`) ; une valeur `RearGrip` est interpolée et appliquée aux roues arrière, puis réinitialisée à la sortie.
- État de l’art : modèle pneu/surface calibré, courbes de friction par essieu et contrôle de stabilité configurable (de mémoire, à vérifier).
- Défauts : action liée à saut, sans remappage affiché ; pas de grip par matériau, vitesse, charge, ABS ou télémétrie ; applicable seulement aux véhicules à `UChaosWheeledVehicleMovementComponent`.
- Corrections : exposer frein à main dans une action Enhanced Input ; ajouter profils pneus/surfaces ; enregistrer angle de lacet, vitesse et patinage ; régler par véhicule.
- Ajouts proposés : fumée, son, traces et retour manette corrélés au patinage.
- Acceptation : à 40 km/h sur sol défini, le frein à main produit un angle de dérive moyen de 25–40° sur 3 essais et revient sous 8° en moins de 1,5 s après relâchement.
- Effort (M), risque moyen, priorité P2.

### F-116 — entrée, sortie et siège de véhicule
- État : fait — `EnterVehicle` attache le personnage, possède le pawn et active le véhicule (`Source/CodexMCPTest/PlanetCharacterComponent.cpp:507-549`) ; `ExitVehicle` restaure personnage et collision (`:552-600`).
- Utilité : indispensable à l’exploration multimodale sans changement de personnage ; note 5/5.
- Implémentation : proximité via `NearestVehicle`, désactivation de mouvement/collision, siège si `FindSeat` le connaît, attache à l’acteur puis `Possess`; sortie détache, pose près du véhicule, remet les contextes de touches et possède le Character.
- État de l’art : interaction contextuelle avec réservations de siège, montage d’entrée/sortie et points de sortie validés par navigation/collision (de mémoire, à vérifier).
- Défauts : aucun contrôle de distance/ligne de vue visible ici ; sortie peut être dans un obstacle ; aucun siège passager, verrouillage, animation ou conservation de caméra.
- Corrections : ajouter trace d’interaction et rayon maximal ; choisir un socket de sortie sûr ; modéliser sièges/occupants dans des data assets ; bloquer les transitions concurrentes.
- Ajouts proposés : passagers, portes, ceinture/helmet et reprise après destruction du véhicule.
- Acceptation : 100 entrées/sorties alternées sur les cinq véhicules actuels ne laissent ni pawn caché, ni collision coupée, ni possession invalide.
- Effort (M), risque élevé, priorité P1.

### F-117 — entrée animée et conducteur intérieur visible
- État : partiel — la pose assise est jouée si un siège est trouvé (`PlanetCharacterComponent.cpp:524-533`), mais `FindSeat` ne reconnaît que les deux classes de voiture (`ProceduralPlanet.cpp:568-574`).
- Utilité : nécessaire au réalisme et au critère D9 ; note 4/5.
- Implémentation : position codée en dur, décalage bassin de 42 cm, montage `SitAnimation`, puis attache. Les crafts sans cockpit cachent explicitement le Character.
- État de l’art : sockets par skeletal mesh, IK mains/pieds/volant, montage synchronisé à porte et caméra intérieure (de mémoire, à vérifier).
- Défauts : aucune séquence d’entrée/sortie ; sièges fixes fragiles ; un pied peut traverser ; bateau, avion et hybride n’ont ni cockpit ni conducteur visible.
- Corrections : importer/modéliser intérieurs ; créer sockets DriverSeat/Exit ; monter/descendre par animation avec fenêtres de collision ; ajouter IK et tests caméra extérieure.
- Ajouts proposés : vue intérieure et animation de commandes selon direction/accélérateur.
- Acceptation : pour chaque véhicule pilotable, une capture extérieure montre le conducteur entier dans l’habitacle pendant 10 s et entrée/sortie durent 0,8–2,5 s sans traversée visible.
- Effort (L), risque élevé, priorité P1.

### F-118 — bateau
- État : partiel — `APlanetCraft` possède un cas `Boat` utilisant hauteur de mer et courant (`Source/CodexMCPTest/PlanetCraft.cpp:147-165`) ; le mesh généré est déclaré provisoire (`docs/ASSETS.md:15-17`).
- Utilité : couvre le véhicule marin et permet de tester courant/houle ; note 4/5.
- Implémentation : vitesse cible 1 500/2 600 cm/s, interpolation verticale vers la houle, dérive par courant, pitch/roulis analytiques ; collisions seulement via physique, aucune flottabilité volumique.
- État de l’art : flottabilité par points/pontons, hydrodynamique, moteur/hélice et sillages Niagara/Gerstner couplés (de mémoire, à vérifier).
- Défauts : pas de coque ni intérieur crédibles, pas de réaction aux vagues locales, pas de wake réellement lié au déplacement ; échoue fonctionnellement hors de l’eau peu profonde.
- Corrections : remplacer l’asset ; ajouter 4–8 sondes de flottabilité ; brancher wake/écume à vitesse et hélice ; limiter par profondeur et collisions.
- Ajouts proposés : ancre, marche arrière, cockpit et passager.
- Acceptation : sur 300 s de navigation à 10–25 m/s, le bateau reste à ±35 cm de la surface, suit le courant et ne traverse ni eau ni terrain.
- Effort (L), risque élevé, priorité P1.

### F-119 — avion
- État : partiel — le cas `Plane` calcule accélération, portance simplifiée, montée et bank (`Source/CodexMCPTest/PlanetCraft.cpp:167-189`).
- Utilité : relie exploration continentale, altitude et orbite ; note 4/5.
- Implémentation : vitesse maintenue par levier, décollage au-dessus de 1 800 cm/s, vitesse max 6 000/9 000 cm/s, vitesse verticale fondée sur sinus du pitch ; aucun modèle aérodynamique de surfaces.
- État de l’art : forces par ailes/empennages avec angle d’attaque, décrochage, traînée et commandes calibrées (de mémoire, à vérifier).
- Défauts : modèle provisoire sans cockpit ; pas de roulage, freinage, décrochage, carburant, vent, instruments ni dommages ; plafond arbitraire à 120 000 cm.
- Corrections : définir portance/traînée par surface ; connecter vent ; ajouter train, frein et états décollage/atterrissage ; remplacer asset et cabine.
- Ajouts proposés : instruments HUD/planche de bord et autopilote de test.
- Acceptation : décollage, palier à 250 m, virage 360°, atterrissage et arrêt sont rejouables 10 fois sans contact de sol hors piste ni vitesse négative.
- Effort (XL), risque élevé, priorité P2.

### F-120 — véhicule hybride
- État : partiel — le mode bascule par `bModePressed` (`PlanetCraft.cpp:140-143`) et le cas `Hybrid` distingue sustentation/vol (`:191-208`).
- Utilité : satisfait le véhicule sol-vol de la vision ; note 3/5.
- Implémentation : vitesse, accélération, hauteur de sustentation de 90 cm et poussée verticale sont interpolées ; l’attitude dépend du stick et l’asset est une voiture sportive dupliquée avec collision boîte (`build_assets.py:346-354`).
- État de l’art : VTOL à poussée vectorielle, contrôle d’assiette et transition avec lois de commande stabilisées (de mémoire, à vérifier).
- Défauts : bascule instantanée ; caméra signalée problématique dans le journal ; pas d’intérieur, effets crédibles, énergie ni garde-fous proche du sol.
- Corrections : machine d’états transitionnelle ; PID d’altitude/assiette ; détection obstacle/sol ; véritables propulseurs, VFX/SFX et cockpit.
- Ajouts proposés : mode stationnaire, frein atmosphérique et tableau de puissance.
- Acceptation : 20 transitions sol→vol→sol gardent l’altitude à 90±20 cm en hover et ne dépassent pas 20° de roulis non commandé.
- Effort (L), risque élevé, priorité P2.

### F-121 — vélo, moto, hélicoptère, vaisseau et sous-marin
- État : absent — l’énumération ne contient que `Boat`, `Plane`, `Hybrid` (`Source/CodexMCPTest/PlanetCraft.h:15-22`) et l’inventaire constate l’absence locale des cinq assets (`docs/ASSETS.md:32`).
- Utilité : exigence explicite du parc D10 ; note 4/5.
- Implémentation : aucune classe, asset, spawner ni règle de pilotage ne couvre ces catégories.
- État de l’art : classes spécialisées ou composants communs avec profils de locomotion et habitacles propres (de mémoire, à vérifier).
- Défauts : parc contractuel largement incomplet ; sous-marin et vaisseau ne peuvent ni valider profondeur/EVA ni transitions d’échelle.
- Corrections : acquérir/autoriser les assets ; créer une fiche par véhicule ; implémenter deux-roues Chaos, rotor, six-axes spatial et flottabilité/pression sous-marine ; ajouter sièges et tests.
- Ajouts proposés : véhicule de course distinct de la voiture et configurations accessibilité.
- Acceptation : 5 nouvelles catégories apparaissent, sont pilotables 5 min chacune et possèdent intérieur, entrée/sortie et contrôle adapté.
- Effort (XL), risque élevé, priorité P1.

### F-122 — HUD état, invite et aide
- État : fait — Slate crée trois lignes et l’aide (`Source/CodexMCPTest/PlanetHud.cpp:8-30`), `Update` et `ToggleHelp` les rafraîchissent (`:45-57`).
- Utilité : offre les informations minimales sans casser l’immersion ; note 4/5.
- Implémentation : texte vitesse/altitude et air construit dans le composant personnage (`PlanetCharacterComponent.cpp:1023-1035`) ; invite contextuelle conduite, ragdoll, escalade, véhicule ou EVA.
- État de l’art : HUD réactif lié à un modèle d’état, localisé, sûr-zone et accessible (de mémoire, à vérifier).
- Défauts : chaînes françaises codées ; pas de mise à l’échelle, manette, localisation, icônes ni test de viewport ; l’aide masque seulement un texte.
- Corrections : créer données localisées/actions ; obtenir glyphes depuis Enhanced Input ; tester 16:9, ultrawide et DPI ; limiter l’affichage selon contexte.
- Ajouts proposés : indicateur objectif/interaction de distance et option d’accessibilité contraste/taille.
- Acceptation : à 1080p et 4K, tous textes restent dans la safe zone, lisibles à 1 m ; l’invite correcte change en moins de 100 ms après changement d’état.
- Effort (M), risque faible, priorité P2.

### F-123 — HUD oxygène et propulsion
- État : partiel — l’air est affiché seulement si `Breath < 1.0` (`PlanetCharacterComponent.cpp:1025-1027`) et le hint EVA nomme les commandes (`:1033-1034`).
- Utilité : donne le retour de risque sous l’eau et en EVA ; note 4/5.
- Implémentation : `Breath` est une réserve de nage ; aucune jauge de propulsion, carburant, oxygène EVA ni temps restant n’est calculée ou affichée.
- État de l’art : jauges normalisées, alertes seuils, réserve et consommation synchronisées avec simulation de combinaison (de mémoire, à vérifier).
- Défauts : affichage textuel sans unité, pas d’alerte, valeur invisible à 100 % ; EVA n’a pas de ressource malgré l’exigence HUD.
- Corrections : introduire composant ressources pour air/propulseur ; afficher barres/valeurs et seuils 50/20/5 % ; connecter consommation aux actions.
- Ajouts proposés : autonomie véhicule et avertissement de retour obligatoire.
- Acceptation : dans un test sous-marin et EVA de 180 s, les deux jauges diminuent de façon monotone, alertent à 20 %, puis empêchent/altèrent l’action à 0 %.
- Effort (M), risque moyen, priorité P1.

### F-124 — analyse de scénario JSON
- État : fait — `PlanetScript::Load` valide événements, touches/souris et attentes (`Source/CodexMCPTest/PlanetScript.cpp:61-156`).
- Utilité : format portable de scénarios reproductibles requis par R47 ; note 5/5.
- Implémentation : JSON avec `events` et `expectations`; frame entière positive, press/release ou souris étalée, métriques limitées à speed/height/distance/mode, bornes obligatoires.
- État de l’art : schéma JSON versionné, validation structurale, unités explicites et diagnostics source-ligne (de mémoire, à vérifier).
- Défauts : pas de version, de durée globale, de commentaire, d’action manette ni de validation de clé au chargement ; le nom de métrique inconnu est ramené implicitement à mode dans `Metric`.
- Corrections : ajouter JSON Schema/version ; rejeter toute métrique inconnue ; déclarer unités ; supporter actions Enhanced Input et métadonnées seed/carte.
- Ajouts proposés : checkpoints visuels et attentes de performance.
- Acceptation : 20 fichiers valides/invalides couvrant chaque règle retournent le résultat attendu et aucun scénario invalide ne crée CSV.
- Effort (S), risque faible, priorité P1.

### F-125 — planification clavier/souris à 60 Hz
- État : fait — constante `FramesPerSecond = 60` (`Source/CodexMCPTest/PlanetScript.h:42`), `DueEvents` étend la souris (`PlanetScript.cpp:159-170`) et le subsystem cadence (`:231-258`).
- Utilité : rend les essais de mouvement comparables et rejouables ; note 5/5.
- Implémentation : accumulateur de temps réel déclenche au plus une frame scriptée par tick ; événements passent par `CreateSimulated` au contrôleur et localisation QWERTY/AZERTY.
- État de l’art : simulation à pas fixe découplée du rendu, rattrapage borné et seeds/état initial contrôlés (de mémoire, à vérifier).
- Défauts : si le rendu tombe sous 60 Hz, le scénario ralentit au lieu de rattraper ; accumulation float et une seule frame/tick introduisent dérive ; pas de manette ni de capture d’état initial.
- Corrections : piloter un fixed timestep ou boucle de rattrapage plafonnée ; mesurer drift ; enregistrer seed, carte, FPS réel et latence d’entrée.
- Ajouts proposés : replay de stick analogique et injection d’actions plutôt que touches seulement.
- Acceptation : sous 30, 60 et 120 FPS de rendu, un scénario de 3 600 frames produit les mêmes événements et métriques à ±1 frame et ±1 %.
- Effort (M), risque moyen, priorité P1.

### F-126 — assertions de métriques
- État : fait — `PlanetScript::Check` compare chaque métrique dans son intervalle et accumule les échecs (`Source/CodexMCPTest/PlanetScript.cpp:172-183`).
- Utilité : transforme un rejeu en verdict objectif ; note 5/5.
- Implémentation : à chaque frame, speed, hauteur Z monde, distance intégrée et MovementMode sont testés contre min/max ; les messages contiennent frame, valeur et bornes.
- État de l’art : assertions temporelles, agrégats (p95, max), tolérances déterministes et captures de diagnostic à l’échec (de mémoire, à vérifier).
- Défauts : hauteur Z n’est pas altitude planétaire ; distance dérive par intégration vitesse ; pas de métrique de collision, animation, état véhicule, mémoire ou frametime ; duplicats d’échec par intervalle.
- Corrections : exposer altitude, action, vitesse sol, pose, possession et frametime ; ajouter prédicats eventuellement/toujours et agrégats ; joindre log/capture à l’échec.
- Ajouts proposés : assertion de continuité de verticalité lors du recentrage.
- Acceptation : un scénario volontairement faux produit un unique diagnostic complet par assertion et un scénario nominal vérifie au moins 8 métriques dont frametime p95.
- Effort (M), risque moyen, priorité P1.

### F-127 — CSV et résumé de scénario
- État : fait — écriture en-tête et lignes CSV (`PlanetScript.cpp:211-220`, `:274-280`), puis verdict et chemin dans le résumé (`:282-291`).
- Utilité : fournit une trace exportable des essais R47 ; note 5/5.
- Implémentation : fichiers `Saved/Scenarios/<nom>.csv/.txt`, colonnes frame/speed/height/distance/mode ; sortie demandée dès fin ou erreur de chargement.
- État de l’art : artefacts horodatés non écrasables, métadonnées de build et résultats JUnit/JSON lisibles par CI (de mémoire, à vérifier).
- Défauts : un même nom écrase l’exécution précédente ; pas de seed, commit, version, temps réel, FPS ou checksum du scénario ; CSV non flushé explicitement avant sortie rapide.
- Corrections : répertoire run-id ; manifest JSON avec métadonnées ; flush/fermeture contrôlés ; retourner code d’échec et conserver log.
- Ajouts proposés : graphique automatique vitesse/altitude et comparaison à une baseline.
- Acceptation : 10 exécutions du même scénario conservent 10 paires CSV/résumé distinctes et chacune contient seed, version, résultat et 3 600 lignes pour 60 s.
- Effort (S), risque faible, priorité P2.

### F-128 — tests shape, mouvements, vagues, traces, détail et touches
- État : fait — des suites séparées existent dans `Source/CodexMCPTest/Tests/PlanetShapeTests.cpp`, `PlanetMovesTests.cpp`, `PlanetWavesTests.cpp`, `PlanetTrailsTests.cpp`, `PlanetDetailTests.cpp` et `PlanetKeysTests.cpp`.
- Utilité : sécurise les règles pures critiques de planète et gameplay ; note 5/5.
- Implémentation : tests Automation C++ compilés dans le module ; le lanceur cible les tests `CodexMCPTest` via `Scripts/agent/test.sh:5-8`.
- État de l’art : tests déterministes par propriété/fuzz, tests d’intégration de monde et couverture publiée (de mémoire, à vérifier).
- Défauts : l’audit ne donne ni exécution courante ni couverture ; les tests purs ne prouvent pas mesh, collision, shader ou interaction en carte ; le journal mentionne des comptages historiques contradictoires.
- Corrections : isoler chaque test avec seed ; publier compte, durée et couverture ; ajouter tests d’intégration headless et scénarios standalone.
- Ajouts proposés : oracle de captures de régression pour terrain/eau/LOD.
- Acceptation : `test.sh` rapporte 100 % de succès sur au moins 40 assertions couvrant les six domaines, en moins de 5 min et sans dépendance éditeur GUI.
- Effort (M), risque faible, priorité P1.

### F-129 — tests de faune
- État : fait — la suite dédiée `PlanetFaunaTests.cpp` est présente et le catalogue/règles sont séparés dans `PlanetFauna.cpp`.
- Utilité : protège répartition déterministe et cohérence biome/profondeur avant de créer des acteurs ; note 3/5.
- Implémentation : la fonctionnalité inventoriée teste données d’espèces, habitat/profondeur, population de cellule et offsets ; elle ne crée pas d’animal rendu ou IA.
- État de l’art : tests de distribution statistique avec seeds, budget de spawn et tests comportementaux de navigation (de mémoire, à vérifier).
- Défauts : l’existence de tests ne prouve pas leur passage ; aucune vérification de densité visible, animation, évitement, reproduction ou streaming.
- Corrections : ajouter distributions attendues sur milliers de cellules ; faire échouer les espèces impossibles ; intégrer un test de spawn/cleanup actor avec budget.
- Ajouts proposés : test de migration et banc/vol déterministe à la frontière de cellule.
- Acceptation : pour 100 seeds et 1 000 cellules, 0 espèce est hors biome/profondeur et les mêmes entrées donnent exactement la même population.
- Effort (M), risque faible, priorité P2.

### F-130 — tests de scénario et scénario d’allures
- État : fait — test de règles JSON (`Source/CodexMCPTest/Tests/PlanetScriptTests.cpp:6-34`) et `Scripts/scenarios/gait.json` sont présents.
- Utilité : relie les règles de replay aux mouvements marche/course/sprint/accroupi ; note 4/5.
- Implémentation : le test couvre parsing, expansion souris, dernière frame, bornes et action invalide ; le scénario est consommable par le subsystem, mais son résultat courant n’a pas été produit durant cet audit.
- État de l’art : batterie de parcours versionnés avec mise en scène, screenshots et critères de ressenti/animation (de mémoire, à vérifier).
- Défauts : une seule suite de règles ne teste pas la carte ; pas de baseline, pas de cas véhicules/nage/EVA ni de capture automatique.
- Corrections : créer scénarios par état, seed fixe, préconditions et attentes de transition ; les lancer en standalone dans CI ; archiver résultats.
- Ajouts proposés : scénario tour de planète, entrée/sortie de chaque véhicule et test AZERTY réel.
- Acceptation : au moins 12 scénarios, dont gait, passent trois fois de suite avec mêmes verdicts et distance ±1 %.
- Effort (M), risque moyen, priorité P1.

### F-131 — wrappers build, test et vérification
- État : fait — `build.sh` appelle Build.bat et journalise (`Scripts/agent/build.sh:5-11`), `test.sh` lance l’automatisation UE (`Scripts/agent/test.sh:3-8`) et `verify.sh` orchestre les contrôles.
- Utilité : procédure reproductible avant intégration ; note 5/5.
- Implémentation : garde de réservation éditeur, chemins UE 5.8 codés, logs `Intermediate`, tests `-nullrhi`; les scripts Shell font l’interface de vérification.
- État de l’art : CI hermétique avec dépendances épinglées, artefacts, cache et codes de sortie stricts (de mémoire, à vérifier).
- Défauts : chemins Windows/UE figés ; la compilation est incompatible avec éditeur ouvert mais seulement gardée par coordination ; aucune CI observée ; l’échec LFS de cet audit montre une dépendance environnementale.
- Corrections : variables documentées/validation de prérequis ; code de sortie et résumé machine lisibles ; workflow CI Windows ; séparer tests rapides/longs.
- Ajouts proposés : vérification de matériaux et package smoke-test.
- Acceptation : sur une machine propre configurée, `verify.sh` finit avec code 0 et artefacts build/test en moins de 30 min ; un échec de test donne code non nul.
- Effort (M), risque moyen, priorité P1.

### F-132 — outils éditeur, capture, performance et Insights
- État : fait — exécution distante via `ue.sh`/`ue_python.py`, capture HTTP dans `shot.py:14-20`, profilage CSV dans `perf.py:1-8` et export Insights dans `insights.ps1:1-18`.
- Utilité : rend mesurables rendu et coût, notamment budget 16,7 ms ; note 5/5.
- Implémentation : scripts lancent Python UE, capturent viewport, lisent le CSV le plus récent, mesurent mer/vol (`perf_scenes.py:36-60`) et exportent les timers Insights.
- État de l’art : harness de benchmark avec scènes/paramètres verrouillés, warm-up, percentiles et archivage de traces (de mémoire, à vérifier).
- Défauts : capture dépend du MCP et d’un serveur ouvert ; `perf.py` choisit le dernier CSV global ; pas d’isolation run-id ; docs signalent que plusieurs scènes/stutters restent non mesurés.
- Corrections : associer chaque mesure à un dossier/manifest ; vérifier résolution/RHI/commande ; ajouter p95, p99, frame pacing et scènes forêt/orbite/déplacement.
- Ajouts proposés : comparaison automatique au budget et régression par commit.
- Acceptation : chaque benchmark génère capture, CSV, résumé p50/p95/p99 GPU/jeu et trace Insights identifiés par run-id ; aucun fichier externe n’est sélectionné par erreur.
- Effort (M), risque moyen, priorité P0.

### F-133 — lanceurs replay et playtest
- État : fait — `scenario.sh` est le lanceur dédié et `playtest.py` orchestre des actions UE ; le subsystem reconnaît `-PlanetScenario` (`Source/CodexMCPTest/PlanetScript.cpp:193-222`).
- Utilité : automatise les essais d’interaction exigés par R47 ; note 5/5.
- Implémentation : le chemin de scénario est donné à une exécution standalone qui écrit CSV/résumé ; le playtest Python pilote les API exposées et observe des résultats.
- État de l’art : runner sans éditeur, contrôle de seed, timeout, artefacts de vidéo/capture et rapport machine lisible en CI (de mémoire, à vérifier).
- Défauts : deux chemins de test (injection UE Python et touches simulées) peuvent diverger ; `playtest.py` reste dépendant d’une session éditeur ; pas de rapport unifié.
- Corrections : faire du scénario standalone l’oracle principal ; réserver playtest aux validations visuelles ; normaliser format de sortie et timeout.
- Ajouts proposés : enregistrement caméra cinématique déclenché lors d’un échec.
- Acceptation : un unique appel lance 12 scénarios headless, retourne code non nul si un échoue et archive CSV, résumé et capture par scénario.
- Effort (M), risque moyen, priorité P1.

### F-134 — outils tâches, coordination et veille
- État : fait — `tasks.py` gère suivi généré (`Scripts/agent/tasks.py:123-127`), `coord.py` a réservation/hand-off, et `yt.py` récupère métadonnées/transcriptions (`Scripts/agent/yt.py:43-66`).
- Utilité : permet travail parallèle, reprise et recherche traçable conformément R37–R40 ; note 4/5.
- Implémentation : coordination par fichiers de claims à TTL, garde d’éditeur, notes et reprise ; tests de coordination couvrent conflit, expiration, heartbeat et reprise (`test_coord.py:15-56`).
- État de l’art : orchestrateur transactionnel/serveur, audit trail immuable et intégration CI/gestionnaire de tâches (de mémoire, à vérifier).
- Défauts : état local partagé sensible aux horloges/plantages ; pas d’essai multi-fournisseur prouvé ; veille dépend de services externes et n’est pas une analyse automatique.
- Corrections : ajouter verrou atomique, PID/host et nettoyage ; tester deux worktrees simultanés ; séparer données téléchargées et conclusions ; rendre les commandes idempotentes.
- Ajouts proposés : tableau de bord statique des réservations et liens vers preuves.
- Acceptation : deux agents sur deux worktrees ne peuvent jamais obtenir le même `editor` ou asset ; après TTL, handoff est possible et la note précédente est conservée dans 100 % des essais.
- Effort (M), risque moyen, priorité P2.

### F-135 — constructeurs carte, assets, matériaux, motes et vent
- État : fait — les builders existent sous `Scripts/ProceduralPlanet/explorer/`; `build_assets.py` crée assets/animations (`:151-195`, `:313-362`), `build_wind.py` branche WPO (`:92-188`) et `build_motes.py` crée le matériau (`:8-37`).
- Utilité : rend la création d’assets répétable plutôt que manuelle ; note 4/5.
- Implémentation : scripts Python Unreal créent/écrasent meshes et matériaux, branchent MPC de vent, génèrent des motes et construisent la carte/matériaux via API éditeur.
- État de l’art : pipelines de contenu non destructifs, validation d’assets, manifests de dépendances et cuisson automatisée (de mémoire, à vérifier).
- Défauts : exécution nécessite éditeur et plusieurs scripts suppriment/remplacent des assets (`delete_asset` dans `build_assets.py:275-291`) ; pas de dry-run/backup ni vérification visuelle obligatoire ; assets bateau/avion restent provisoires.
- Corrections : rendre les sorties versionnées ; protéger les assets existants par confirmation/backup ; ajouter validation compile matériaux, Nanite, collision, LOD et captures.
- Ajouts proposés : builder d’intérieurs véhicules et de Niagara ambiance.
- Acceptation : sur copie propre, tous builders produisent les assets attendus sans écraser un asset hors dossier `/Game/ProceduralPlanet`, et une validation liste 0 matériau invalide.
- Effort (L), risque élevé, priorité P1.

### F-136 — constructeurs de relief global et TerrainDesigner
- État : partiel — scripts de relief global et de sphère existent, mais la sphère TerrainDesigner se décrit comme prototype isolé qui ne change ni niveau ni collision (`Scripts/ProceduralPlanet/planet_terrain_designer_sphere.py:1-6`).
- Utilité : utile pour comparer sources de relief, pas nécessaire au runtime déterministe actuel ; note 2/5.
- Implémentation : génération OBJ à partir d’une heightmap, projection azimutale, fondu de bord et résolution icosphère ; les variantes écrivent des OBJ séparés.
- État de l’art : génération de données source hors ligne puis tuilage/runtime streaming avec normalisation et tests de couture (de mémoire, à vérifier).
- Défauts : chemins absolus vers l’ancien projet (`planet_terrain_designer_sphere.py:12-14`) ; sortie non intégrée à `PlanetExplorer`; pas de collision, matériaux, LOD ou contrôle de licence/tailles.
- Corrections : paramétrer racine et sortie ; intégrer uniquement après import contrôlé ; comparer valeurs/continuité aux règles `PlanetShape`; conserver outil expérimental séparé.
- Ajouts proposés : test de jointure longitude/pôles et rapport d’écart relief source/runtime.
- Acceptation : sur trois heightmaps, chaque OBJ se génère sans chemin absolu, présente 0 discontinuité de bord >1 cm et reste explicitement absent de la carte cible tant qu’il n’est pas validé.
- Effort (M), risque moyen, priorité P3.

### F-137 — exécution Python distante
- État : partiel — `bRemoteExecution=True` est configuré (`Config/DefaultEngine.ini:160-161`) et `ue_python.py` utilise `remote_execution` (`Scripts/agent/ue_python.py:1-10`).
- Utilité : accélère construction/capture locale et automatisation de l’éditeur ; note 3/5.
- Implémentation : client découvre un nœud dont `project_root` correspond à un chemin codé en dur, puis transmet code lu sur stdin ; l’accès est destiné au développement local.
- État de l’art : RPC local authentifié, liste blanche d’opérations et exécution isolée, désactivée hors développement (de mémoire, à vérifier).
- Défauts : chemin absolu vers `H:/ue5.8/CodexMCPTest` incompatible avec le worktree ; aucune authentification/autorisation visible dans le script ; exécution arbitraire par stdin ; pas de vérification explicite du bind local dans ce fichier.
- Corrections : désactiver par défaut hors dev ; lire racine dynamiquement ; imposer boucle locale/firewall, timeout et journal ; exposer commandes limitées plutôt que code arbitraire.
- Ajouts proposés : test de refus de connexion non locale et mode dry-run.
- Acceptation : l’exécution fonctionne depuis chaque worktree autorisé, refuse une requête distante et est automatiquement désactivée dans une configuration Shipping.
- Effort (M), risque élevé, priorité P0.

### F-138 — DX12 SM6, Lumen, reflets et VSM
- État : partiel — DX12 et SM6 sont configurés (`Config/DefaultEngine.ini:38-44`), Lumen GI/reflets (`:18-20`) et VSM (`:13-14`).
- Utilité : socle de rendu moderne demandé par R4 et qualité proche caméra ; note 5/5.
- Implémentation : valeurs de RendererSettings activent distance fields, ray tracing, Substrate et exposition ; elles demandent les fonctions mais ne prouvent ni compatibilité effective ni qualité d’une carte.
- État de l’art : profils de scalabilité par GPU, PSO précuits, diagnostics de fallback et budgets par passe (de mémoire, à vérifier).
- Défauts : ray tracing est activé malgré mesures montrant gain faible à sa coupure ; réglages statiques non adaptés au budget 16,7 ms ; absence de preuve de Niagara/PCG actifs dans la carte.
- Corrections : mesurer permutations DX12/SM6/Lumen/VSM par scène ; définir profils B60 qualité/performance ; détecter fallback au démarrage ; documenter les CVars appliqués.
- Ajouts proposés : test GPU de validation avec captures Lumen/VSM et rapport de shader compilation.
- Acceptation : sur B60 en 1080p, les quatre systèmes sont détectés actifs dans le log et la scène de référence atteint p95 ≤16,7 ms ou déclenche le profil de repli documenté.
- Effort (M), risque élevé, priorité P0.

### F-139 — registre source et licence des assets
- État : partiel — `docs/ASSETS.md` définit règle d’admission et liste les principaux assets/source/verdict (`docs/ASSETS.md:1-32`).
- Utilité : protège publication, qualité et remplacements de placeholders ; note 5/5.
- Implémentation : tableau manuel avec provenance générale, constat Cargo/ressources locales et absences ; il signale les assets générés provisoires et standards à compléter.
- État de l’art : registre machine-lisible par asset avec licence, auteur, version, chemin, hash, preuve visuelle et décision de revue (de mémoire, à vérifier).
- Défauts : licence non renseignée ligne par ligne ; ni capture, version, hash, date, responsable ni lien de tâche ; l’inventaire ne garantit pas que tout `Content/` est recensé.
- Corrections : CSV/JSON canonique ; scanner Asset Registry ; imposer champs licence/source/revue/capture/tâche ; bloquer l’admission CI sans dossier complet.
- Ajouts proposés : audit des dépendances indirectes Marketplace et attribution exportable.
- Acceptation : 100 % des assets référencés par `PlanetExplorer` ont une entrée avec source, licence, version, capture et verdict ; 0 placeholder sans tâche de remplacement.
- Effort (M), risque moyen, priorité P1.

### F-140 — inventaire de taille des packs de contenu
- État : fait — `docs/specs/audit_entrees/inventaire.md` donne inventaire machine/plugins et comptes/taille par dossier Content (`:1-48`).
- Utilité : identifie les packs disponibles et le coût disque avant intégration ; note 3/5.
- Implémentation : photographie manuelle datée : 5,6 Go de contenu notamment, tailles et nombres de fichiers suivis, VaultCache et worktrees connus.
- État de l’art : inventaire généré depuis Asset Registry avec taille cuite, dépendances, usage par map et budget mémoire/VRAM (de mémoire, à vérifier).
- Défauts : instantané, non automatisé ; taille sur disque ≠ taille cuite/chargée ; ne liste pas licences, doublons, assets réellement référencés ou coût runtime.
- Corrections : script de génération reproductible ; exporter références de `PlanetExplorer`, tailles cooked et dépendances ; comparer seuils de budget à chaque version.
- Ajouts proposés : tableau des assets orphelins et recommandations de suppression après validation utilisateur.
- Acceptation : une commande régénère l’inventaire et signale tout pack ajouté/modifié, sa taille cuite et son nombre de références dans la carte, avec écart <1 % sur deux exécutions.
- Effort (S), risque faible, priorité P2.
