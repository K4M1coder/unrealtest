<!-- Fichier généré par Scripts/agent/tasks.py depuis docs/tracking.json : ne pas modifier. -->

# Tâches

Statuts : `[ ]` à faire · `[~]` en cours · `[x]` vérifié · `[!]` bloqué

**252 / 331 tâches vérifiées.**

| Jalon | Objectif | Fait |
|---|---|---|
| M0 | Socle technique et suivi | 32 / 40 |
| M1 | Premier jouable : la planète se voit et se parcourt | 12 / 12 |
| M2 | Déplacements (Apex, escalade, plongée) | 38 / 62 |
| M3 | Véhicules, orbite et EVA | 13 / 15 |
| M4 | Richesse des environnements | 77 / 83 |
| M5 | Rendu photoréaliste | 13 / 18 |
| M6 | Performance et finition | 14 / 20 |
| M7 | Monde vivant : eau, traces, végétation réactive, destruction | 50 / 58 |
| M8 | Assets et parc de véhicules (sélection, qualité, intérieurs) | 1 / 6 |
| M9 | Mondes déclinés : biomes des lunes, des autres planètes, systèmes et galaxies (après maturité des composants) | 2 / 17 |

## M0 — Socle technique et suivi

- [x] T001 · Plugins et skills Anthropic pour Unreal et Unity (Unity désactivé ensuite à la demande)
- [x] T002 · Cadre de reprise pour les agents (AGENTS.md, journal, suivi outillé)
- [x] T003 · Module C++ : planète, personnage, véhicules, recentrage
- [x] T004 · Restaurer `SandboxCharacter_CMC` (commit b6839eb) — C1
- [x] T041 · Documents d’ingénierie : README, changelog, SemVer, domaine, specs, sécurité, performance — F1, F4, F5, F6
- [x] T042 · Tests d’automatisation de `PlanetShape` — F2
- [x] T043 · Flux Git : commit sur branche d’agent, rebase, fusion dans `master` — F3 (après T042)
- [ ] T081 · Coordination multi-agents, reprise et neutralité fournisseur — F10, F11
- [x] T082 · Extensions du marketplace Anthropic — F9
- [x] T095 · Audit complet : fonctionnalités, SBOM, évaluation et spec (R48) — F8
- [x] T111 · Usine P1 : preuve et réservation rattachées à une révision Git — F13
- [x] T116 · Usine : dossier factory/ exportable, inventaire déterministe d'un projet (étape 1), testé hors du dépôt — F14
- [x] T117 · Usine : matrice de couverture et vérité des tâches (étapes 5 et 6), testées — F15
- [x] T118 · Usine : rétro-spécifier une fonctionnalité de ce projet sans donner docs/ à l'agent, comparer à la réponse attendue — F15
- [x] T132 · Usine : installer Spec Kit en mode new et adopt, sans écraser, désinstallable ; essai hors du dépôt — F14 (après T116)
- [x] T133 · Usine : examiner speckit-baseline, Brownfield et BrownKit avant d’écrire les étapes 2 à 4 — F15
- [~] T134 · Usine : faits, constitution et rétro-spécifications de chaque fonctionnalité (étapes 2 à 4) — F15 (après T118) **[claude]** — Essai complet le 13/12 : 6 fonctionnalités spécifiées et relues sur 7, 16 écarts bloquants. Reste : faire corriger les specs par le rédacteur à partir des écarts, puis relire.
- [x] T135 · Usine : copie de travail, limites fixées à l’avance et revue par un autre fournisseur (étapes 0 et 7) — F14, F17 (après T132)
- [!] T136 · Usine : achèvement puis nouveautés (converge, implement, nouvelle spec) sur un projet d’essai (étapes 8 et 9) — F19 (après T134, T135) — Attend T134 (T161 close le 13/12 : copie sur liste désignée).
- [ ] T137 · Usine : second projet d’essai, peu documenté et sans Unreal — F15, F19 (après T132)
- [x] T138 · verify.sh : scénarios, matériaux, LFS et journaux bruts conservés ; commits liés à leur tâche — F13, F17
- [x] T139 · Relecture indépendante exigée avant de clore un changement important ; première application — F17
- [ ] T140 · Épreuves de reprise : arrêt forcé, relais entre fournisseurs, accès simultanés, ressources — F18, F10 (après T081)
- [x] T141 · Registre des demandes du titulaire et son contrôle — F16
- [x] T146 · Usine : règles de départ DDD, SDD, TDD, SOLID, KISS, DRY, SMART, PDCA et leurs contrôles dans le projet traité — F21 (après T132)
- [x] T147 · Usine : une branche et un git worktree par agent, rebase et fusion contrôlés — F22 (après T132)
- [x] T148 · Usine : changelog (Keep a Changelog) et version sémantique du projet traité, contrôlés — F22 (après T147)
- [ ] T149 · Usine : boucle autonome multi-fournisseur (spécifier, réaliser, relire, corriger) avec limites fixées à l'avance — F20 (après T136, T146, T147)
- [x] T161 · Usine : copie limitée aux fichiers désignés, et agent qui évalue les cas pour demander des exceptions — F5, F19
- [x] T162 · Secrets des agents dans 1Password : coffre dédié, compte de service, jeton déposé chiffré, jamais transmis aux sous-agents de l'usine — F5, F11
- [x] T165 · Usine : avant tout projet non fiable, ne transmettre aux agents que des variables d'environnement autorisées (limite 2 acceptée pour ce projet) — F5
- [x] T166 · Publier une copie publique du projet sur GitHub (R72) et vérifier le clonage — F5, F7
- [x] T167 · Reconstruire et contrôler l’historique public filtré (R73) — F5, F11
- [x] T168 · Rattacher localement les branches à la racine publique (R74) — F3, F10
- [x] T182 · Usine (securite, haute) : inventory.git laisse la configuration d'un depot non fiable lancer une commande par telechargement a la demande (protocol.ext.allow, promisor) ; poser GIT_ALLOW_PROTOCOL='' et GIT_NO_LAZY_FETCH=1, essai d'abord ; fera tomber l'exception d'inventory.py, a redemander au titulaire — F5
- [x] T185 · Lots et jalons : niveau a atteindre par critere avant de passer a la fonction suivante, docs/LOTS.md, docs/lots.json, Scripts/agent/lots.py (R94) — F1, F6
- [~] T186 · Assistant IA d'Unreal 5.9 : consignes (docs/ASSISTANT_UNREAL.md), modele selon la tache, 61 plugins 5.9 actives (outils IA, MetaHuman, PCG, UAF, Nanite, Niagara, Mass, graphes) (R95) — E7, F9 **[claude]**
- [ ] T187 · Protocoles Unreal 5.9 : scripts agent en -AgentMode avec bornes, result.json et ue_log_digest (test.sh, scenario.sh, perf_*.sh, verify.sh), editeur des agents sur le port MCP 8010, procedures en Skills/<nom>/SKILL.md (R97) — F2, F8, F12
- [x] T229 · R107 : supprimer la planète de 3 km et tout vérifier aux tailles réelles (climat du départ, rivières, chutes, grottes) — G20, B1
- [x] T230 · R108, R109 : documentation dans le même commit que le code, contrôlée ; specs et règles à jour à chaque demande — F1

## M1 — Premier jouable : la planète se voit et se parcourt

- [x] T005 · Matériaux terrain et océan — A1, A5
- [x] T006 · Liste des espèces de végétation Nanite — B3, E7
- [x] T007 · Carte `PlanetExplorer` : ciel, nuages, lumière, Lumen, mode de jeu, carte par défaut — A2, A3, A4
- [x] T009 · Vérifier en jeu relief, océan, biomes, végétation ; captures sol et orbite — A1, A4, A5, B1, B2, B3 (après T005)
- [x] T010 · Vérifier en jeu marcher, courir, sauter, s’accroupir, traversée — C2, C6 (après T005)
- [x] T011 · Vérifier le tour de planète (recentrage, gravité, filet de sécurité) — D6 (après T010)
- [x] T045 · Point de départ tempéré (loin de la limite des neiges) — B2
- [x] T094 · Rejeu de scénarios clavier et souris à pas fixe, avec métriques — F12
- [x] T183 · Passage du jeu sur Unreal Engine 5.9 : projet, compilation, scripts agent, MCP 5.9, connexion Anthropic et plugins IA experimentaux (R92) — F1
- [x] T184 · Lot L0 : planete de 100 km par defaut, rayon reglable et pret pour de grandes planetes (100 a 1000 km), planete de 3 km abandonnee (essai fige, scenarios, valeurs par defaut) (R93) — G20, D6, D13, E4
- [x] T188 · Actualiser la documentation active pour Unreal 5.9 et distinguer les archives (R98) — F1, F6
- [x] T231 · R107 : eaux douces crédibles (lacs de tailles variées, rives sans plaques, teinte, écume des chutes, marais étendus) — A5, G20

## M2 — Déplacements (Apex, escalade, plongée)

- [ ] T012 · Animations de nage, nage sur place, escalade, glissade (squelette UEFN, Python) — C7, C8, C12 — Une partie des critères est acquise par les essais du 12/12 (voir CRITERIA) ; à rejouer à la révision courante avant de clore.
- [x] T013 · Glissade à élan : pente, direction, slide-hop, contrôle aérien — C3, C4 (après T010, T044)
- [x] T014 · Rebond mural — C5 (après T010, T044)
- [x] T015 · Vérifier escalade, rétablissement et nage en surface — C7, C8 (après T012, T010)
- [x] T016 · Nage sous-marine : plongée 3D, souffle, animation — C9 (après T012)
- [x] T017 · Ragdoll et relevé, vérifiés en jeu — C11 (après T010)
- [x] T018 · Passe de transitions entre tous les états — C12 (après T013, T014, T015, T016, T017)
- [ ] T044 · Découper le composant personnage (actions, HUD) avec specs et tests — C1, F1, F2 (après T010) — Veille samples-ue.md T11 : sortir la nage (avec T150) puis l'ambiance et les particules du composant (1157 lignes). Ne pas importer Lyra ni GAS.
- [x] T119 · Menu : réassigner les touches, sensibilité de la souris et manette ; essayer clic et réouverture F10 — E14, E6, E11
- [x] T142 · Crâne : ni film ni neige sur la peau de la tête et les cheveux — G18
- [x] T143 · Flottaison au repos : la mer aux omoplates, bras à la surface — C7
- [ ] T144 · Nage procédurale au standard des déplacements à terre (posture, battements, bras, transitions, houle) — C16 (après T143, T150, T151, T152) — Demande 56. Découpée en T150, T151, T152 ; clips : T153. Veille samples-ue.md T1 à T4.
- [x] T150 · Nage 1/3 : règles pures PlanetSwim testées (allure avec hystérésis, tangage, roulis, inclinaison de houle, phase selon la distance) — C16
- [x] T151 · Nage 2/3 : ABP_PlanetSwim, Blend Space synchronisé sur place, brasse, crawl, à la place des deux montages — C16, C12 (après T150)
- [x] T152 · Nage 3/3 : CR_PlanetSwim, couche procédurale (corps orienté, roulis des bras, houle, tête, jambes) — C16
- [!] T153 · Nage : choisir un pack de clips réalistes (Fab) ou accepter les clips générés ; licence consignée — C16, A9 — Remplacée par R69 : sources gratuites à étudier (T157 à T160, docs/veille/animations-nautiques.md).
- [x] T157 · Animations nautiques 1/4 : étudier les sources proposées (licence, disponibilité, qualité, couverture) — C16, A9, F7
- [!] T158 · Animations nautiques 2/4 : comparer les clips sur le personnage, à côté des actuels, et consigner le choix — C16, A9 (après T157) — Comparaison faite sur images fixes, choix refusé par le titulaire en jeu (2026-12-14) : anciens clips rétablis (7695329). À refaire avec un jugement en mouvement.
- [x] T159 · Animations nautiques 3/4 : récupérer les clips retenus, retargeter sur le squelette UEFN, consigner les licences — C16, A9, F7 (après T158)
- [!] T160 · Animations nautiques 4/4 : intégrer à l'animation du Game Animation Sample (motion matching), avec la couche procédurale — C16, C12, C8, C9 (après T159) — Essai Mixamo refusé par le titulaire et retiré (7695329). Attend des clips meilleurs ou sa décision d'achat.
- [!] T163 · Nage de côté et en arrière : le corps reste tourné vers la vue au lieu de la vitesse (et vérifier le lacet de tête en jeu) — C16, C12 — Corrigé et vu en PIE (5074850, docs/preuves/T163.md). Attend le jugement du titulaire : le nouvel ordre de mise à jour vaut aussi à terre.
- [!] T164 · Escalade et assise : vérifier que l'IK des pieds de l'ABP ne tire pas les pieds au sol (AS_Climb, AS_Sit) — C7, D9 — Corrige (55335fe) : AS_Climb/AS_Sit sans os ik_foot animes (free_feet=True), ecart du pied 35,6 -> 0,4 cm et 76,3 -> 0 cm ; a juger sur une vraie escalade et assis (non filme) ; preuves docs/preuves/T164.md
- [x] T169 · Mer vue de dessous : les jonctions entre tuiles de la surface se voient, les supprimer — A5, A7
- [!] T170 · Océan vu d'avion : jonctions visibles, bandes noires, ombres et reflets parasites à supprimer — A5, A7 (après T169) — Corrige (7dcb776, docs/preuves/T170.md), a juger en jeu par le titulaire ; vue d'avion non refaite apres T171 ; restes en T172
- [x] T172 · Mer, restes apres T170 : rayures et dents de scie d'ecume sur les hauts-fonds, forme pale a bords droits vers 150 m, bande grise horizontale du ciel par temps bouche — A5, A7
- [!] T174 · Eau : rendre du relief aux surfaces (mer, rivieres, lacs) et adoucir les ombres sur l'eau, sans ramener le moire ni les escaliers (R78) — A5, A7 — Corrige (1d0c95e, docs/preuves/T174.md), a juger en jeu par le titulaire : force du relief, douceur des ombres, scintillement en mouvement ; +1,2 a +1,7 ms GPU
- [!] T175 · Nage : animations de la bibliotheque du titulaire (Game Kit Controller) converties et jugees en mouvement avant branchement, dont le crawl (R79) — C8, C16 — Clips rendus, importes et recibles (H:/ue5.8/AnimSources/GKC/videos_ue/00_tous_les_clips.mp4) : a juger par le titulaire ; aucun crawl dans le paquet ; rien n'est branche
- [!] T176 · Rouleaux de bord de mer : taille et forme selon le relief et la taille du plan d'eau (R80) — A5, G7 — Fait (e1606f4), a juger en jeu : rouleaux (fetch, Iribarren) ; reste : SeaHeightAt C++ sans rouleaux (ecart ~0,39 x profondeur sur 10 m), cout GPU, deferlement plongeant non compare ; question : pousser le nageur ou seulement soulever ? preuves docs/preuves/T176.md
- [!] T177 · Houle selon la profondeur et l'etendue : maximale au large et sur les abysses (R81) — A5, G7 — Fait (6c89282), a juger en jeu : houle selon l'exposition (distance a la cote 0,65 + profondeur 0,35), identique en C++ et nuanceur ; preuves docs/preuves/T177.md
- [~] T178 · Planete de 200 km de diametre : relief, niveaux de detail, atmosphere, nuages, deplacements et precision mesures (R83, remplace T101) — D11, G20 **[claude]**
- [ ] T194 · Reassigner les boutons de la manette dans le menu et essai clique de bout en bout (suite de T119) — E14
- [x] T286 · Caméra sans saut ni coupure : orbite et sol, montée et descente de véhicule, ragdoll, chutes, relevé ; relevé image par image de chaque passage — C12, A7
- [x] T288 · Nage : battements de jambes continus, sans saccade, à toutes les allures — C16
- [x] T289 · Tenue d’astronaute dans la liste des tenues que l’on fait défiler — C13
- [x] T295 · Hache : abattre et débiter les arbres à la main, bûches à ramasser — C17
- [x] T296 · Arc : viser, tirer, flèche qui vole et se plante, gibier touché ou en fuite — C17, G12
- [x] T297 · Canne à pêche : lancer, attendre, ferrer, ramener le poisson du lieu — C17, G13
- [x] T298 · Feu de camp : bois ramassé, allumage, flammes, fumée, lumière, chaleur, pluie qui éteint — C18
- [x] T299 · Lampe torche à la main, touche et manette, utile de nuit et en grotte — C18
- [x] T309 · Franchissement animé de tout obstacle, rétablissement au sommet, traces de la couleur du sol — C2, C3, C4, C6, C7
- [x] T310 · Grimper prise après prise, et se retourner après l'appui sur un mur — C5, C7
- [x] T311 · Véhicules et nage revus sur la version courante — C8, C16, D1, D3, D4, D5, D8, D10, D14
- [x] T312 · Sillage dessiné par l'eau elle-même : écume dentelée et vagues en V — D2, G2
- [x] T313 · Nuages : plus aucune nappe plate, tous les étages en volume du sol à l’orbite — A4
- [x] T314 · Rouleaux de plage toujours vers la rive, retrait de l’eau en nappe mince sans rouleau — G7, A5
- [x] T315 · Grandes vagues du large, rouleaux géants, vagues scélérates selon courants, relief et fosses — G29, A5
- [x] T316 · Tsunamis et raz de marée rares, inondation d’une partie des terres — G29 (après T315)
- [x] T317 · Neige et eau stables sur le personnage, les engins, les plantes et les rochers en mouvement — G18, G17
- [x] T318 · Transitions : filmer et chiffrer ce qui apparaît d'un coup (sol, plantes, forêts lointaines, couleurs de biome, eau) à pied, en vol et en descente d'orbite — B10, A7
- [x] T319 · Transitions : finesse du sol en fondu continu selon la distance, sans palier de temps ni couture — B10, A7, E16 (après T318)
- [~] T320 · Transitions : plantes, forêts lointaines et biomes en fondu tramé, bandes larges et seuils d'aller et de retour écartés — B10, B9, A7 (après T318) **[claude]**
- [ ] T321 · Transitions : préparer d'avance selon la vitesse et la direction, détail allégé en mouvement rapide, chargements jamais visibles — B10, E4, E3 (après T318)
- [ ] T322 · Constructions : étudier maisons, villages, villes et mégapoles tirés de la graine, sur le système de transitions sans couture — B7, B10 (après T319, T320, T321)
- [x] T323 · Menus : principal, pause et options, avec des pages séparées pour les commandes, le monde et les graphismes (message 154) — E22, E11, E14
- [x] T324 · Le projet et son module s'appellent UnrealMCPTest, avec redirection des ressources enregistrees sous l'ancien nom — F4
- [x] T325 · Mise a jour de la branche publique par la copie filtree, script et procedure — F5, F7 (après T324)
- [~] T326 · Menus dans un cadre commun : bandeau d'onglets, aide, tous les reglages, redemarrage annonce et relance du jeu si accepte — E23, E22 **[claude]**
- [ ] T327 · XeSS dans Unreal 5.9 : agrandissement, generation d'images, latence reduite, mesures et image comparees a TSR (telechargement a accorder) — E24 (après T326)
- [ ] T328 · Choix de la carte graphique au redemarrage et suivi dans le jeu : temps carte et processeur, memoire video — E24 (après T326)
- [ ] T329 · DLSS et FSR quand leurs extensions couvrent Unreal 5.9 ; proposes seulement sur les cartes capables — E24 (après T327)
- [ ] T330 · Image etendue sur plusieurs ecrans : fenetre sans bord sur le bureau, champ de vision, menus et HUD au centre — E25 (après T326)
- [ ] T331 · README refait : images recentes, contenu, etat, lancement, commandes — F4

## M3 — Véhicules, orbite et EVA

- [x] T019 · Voitures Chaos : textures, collisions, montée et descente, conduite — D1, D5 (après T010)
- [x] T020 · Maillages bateau, avion et hybride (collisions simples) — D2, D3, D4
- [x] T021 · Vérifier bateau, avion, hybride en jeu — D2, D3, D4, D5 (après T020, T010)
- [x] T022 · Sortie d’atmosphère et retour au sol sans chargement — D7, A4 (après T021)
- [x] T023 · EVA : apesanteur, propulsion 6 axes, combinaison, rentrée et atterrissage — C10 (après T022)
- [x] T058 · Disposition clavier détectée (QWERTY/AZERTY) à pied et en véhicule — E9
- [x] T059 · Dérapage au frein à main (pneus arrière, couple, aide au contre-braquage) — D8
- [x] T060 · Personnage au volant : sièges, pose assise, entrée et sortie — D9
- [!] T179 · Vehicules : effets de particules et comportement propres a chacun (R89) — D1, D2, D3, D4 — Corrige (027533c, docs/preuves/T179.md), a juger en jeu par le titulaire
- [x] T180 · Voiture de sport : comportement anormal au demarrage (R90) — D1
- [!] T181 · Entree atmospherique : calcul juste, effet epousant la forme de l'objet dans le sens du deplacement (R91) — D7 — Corrige (eda5b4a, docs/preuves/T181.md), a juger en jeu par le titulaire
- [x] T195 · Sol-orbite plus fluide : montee plus rapide sous le debut de l'espace, images longues (984 ms) a supprimer, rentree de l'hybride (suite de T022) — D7, C12
- [x] T199 · Véhicules : conduite propre, modes et pièces mobiles de chaque engin, banc d'essai en jeu — D14, D9, D10
- [x] T290 · Vue du pilote pour chaque véhicule : vélo, moto, voitures, buggy, bateau, avion, hélicoptère, sous-marin — D17
- [x] T291 · Vaisseau amphibie : entrer dans l’eau, naviguer dessous, ressortir ; poussée d’Archimède, traînée, éclaboussures, limite de profondeur — D18, D16

## M4 — Richesse des environnements

- [x] T024 · Sol détaillé : cailloux, branches, troncs, souches, fleurs — B4 (après T009)
- [x] T025 · Vent sur la végétation — B5 (après T009)
- [x] T026 · Végétation et relief lointains (imposteurs ou HLOD maison) — B9 (après T009)
- [x] T027 · Fonds marins peuplés — B6 (après T016)
- [x] T028 · Points d’intérêt PCG : camp, quai, piste, ruines — B7, E7 (après T009)
- [ ] T029 · Sons par biome et effets Niagara (pollen, feuilles, embruns, poussière, propulseurs) — B8, E7 (après T009)
- [x] T030 · Personnage MetaHuman (Kellan) — E7 (après T010)
- [x] T047 · `PlanetDetail` : horizon, paliers et délestage (tests d’abord) — E4, E8
- [!] T048 · Brancher horizon, budgets et cache sur le monde ; compteurs à l’écran — E2, E8 (après T047) — Budgets faits (E8 a 1, c7ed707) ; reste le blocage du regulateur et les compteurs, repris dans la tache de suite
- [ ] T049 · Paliers P4-P5 : sol à 30 cm près du joueur, galets, coquillages — B4, B10 (après T047)
- [x] T067 · Rivières, lacs et cascades déterministes (tests d’abord) — B11
- [x] T068 · Grottes : entrées dans les falaises et volumes intérieurs — B12
- [x] T069 · Déserts, dunes et canyons identifiables — B13
- [x] T070 · Tenues et accessoires du personnage — C13
- [x] T076 · Tapis d’herbe dense autour du joueur — B14
- [ ] T079 · Étude de la démo Unity et des tutoriels, compétence de veille — B15, F8
- [x] T083 · Herbe à perte de vue : anneaux lointains — B14
- [x] T086 · Herbe rase par plaques et ombres du feuillage figées (R41) — B14
- [x] T120 · Forêt dense et structures rocheuses au niveau des démos de référence (suite de l’étude Unity) — B15, B3 (après T079)
- [ ] T121 · Essayer l’herbe PCG sur GPU sans Landscape et la comparer à l’actuelle (stat gpu, Insights) — B14, E2 — Veille samples-ue.md T10 : prototype isolé ; vérifier d'abord que la grille PCG survit à la planète qui tourne (Recenter).
- [ ] T122 · Son de la pluie et écoute de contrôle des ambiances de chaque biome — B8
- [x] T145 · Veille des exemples Unreal : techniques retenues, puis plan et tâches du jeu mis à jour (docs/veille/samples-ue.md) — F8
- [x] T192 · Regulateur bloque au plancher (0,4) : la remontee exige 5 s sous 13,4 ms alors que la mediane au sol est de 17 ms ; seuils a revoir, compteurs a l'ecran (suite de T048) — E8, E2
- [x] T193 · Forets lisibles de haut : teinte du sol forestier ou imposteurs au-dela des arbres lointains (suite de T026) — B9
- [x] T197 · Grottes credibles : aucune lumiere du ciel au fond, sources visibles (champignons et lichens bioluminescents), parois accidentees, mousse, concretions, eboulis — B12
- [x] T217 · E8 en Equilibre : au plancher du regulateur l'image prend encore 17,9 ms en 1080p (carte) ; delester aussi la resolution (r.ScreenPercentage par paliers) ou les ombres quand le relief est au plancher — E8 (après T192)
- [x] T232 · Falaises lointaines en dents de scie : aretes en zigzag des tuiles grossieres sur les parois raides (vu sur la rive du lac, releve water 20832) — A7, B1
- [x] T233 · Rivage : berges anguleuses du chenal des rivieres au bord de mer et rochers semes trop regulierement sur la plage (releve water 6252, vue shore) — A5, B4, B11
- [x] T234 · Roche et neige : relief reel de pres (geometrie Nanite deplacee ou vraie carte de hauteur) et derniere zone etiree au bord de la paroi de la chute (releve rock 15668) — A1, B1
- [x] T235 · Animaux qui marchent à reculons ou en crabe : orientation selon le déplacement à la vraie taille — G12
- [x] T236 · Gel de 3 s quand le joueur est envoyé ailleurs sur la planète — E4
- [x] T237 · Animaux terrestres inclinés selon la pente : plus de patte en l'air ni enfoncée — G13
- [x] T238 · Rivières posées dans une vraie vallée : rives en pente douce, plage de galets, végétation de bord, sans tranchée ni dents de scie (R111) — B11
- [x] T239 · Courant des rivières : l'eau coule vers l'aval, à l'image comme pour le nageur, vérifié sur film (R111) — B11
- [x] T240 · Tous les arbres bougent au vent et peuvent être abattus : inventaire espèce par espèce, proches et lointains (R112) — B5, D15
- [x] T241 · Taches sur l'océan vu en altitude : trouver la cause et la supprimer (R113, suite de T170) — A5
- [x] T242 · Plusieurs couches de nuages : bas, moyens et hauts (cirrus), qui varient avec la météo et se traversent en vol (R114) — A4
- [x] T243 · Montée hors de l'atmosphère : le vaisseau reste dans l'image d'un bout à l'autre (R116) — D7
- [x] T244 · Vaisseau : mode VTOL (décollage, stationnaire, translation, atterrissage, transition) et mode vol à six axes, dans l'air et dans l'espace (R117) — D7
- [x] T245 · Vaisseau : traînée à la sortie des propulseurs, jet de plasma selon la poussée, postcombustion, lueur au ralenti (R118) — D10
- [x] T246 · Mares et chenaux vus d'avion : contours anguleux dans les prairies et les marais (R113) — A5
- [x] T247 · Ciel : montée continue du sol à l'espace filmée et corrigée, ombre des nuages moyens et hauts au sol (R114) — A4
- [x] T248 · Planète océan : boules blanches alignées à l'horizon (embruns des rouleaux) et coin d'écume carré — A5
- [x] T249 · Planète désertique : poussière en blocs carrés et plaques bleues luisantes sur le sable sec — B8
- [x] T250 · Arrivée sur un monde : ne jamais apparaître dans un véhicule posé là (bateau sur l'herbe) — A7
- [x] T251 · Rivage filmé : vagues, écume et profondeur crédibles en mouvement, vues de 3, 30 et 150 m — A5, G1
- [x] T252 · Sol sans motif répété, à nu, vu à 2, 20 et 200 m sur cinq terrains — A1, A8
- [x] T253 · Roche de près au soleil et neige façonnée par le vent, sans creux répétés — A1, A8, B13
- [x] T254 · Sous l'eau : ciel vu dans la fenêtre de Snell, débris visibles — A6
- [x] T255 · Pas de pluie ni de neige sous un toit : grottes, ruines, camps — B12, B8
- [x] T256 · Humidité des grottes selon la roche au-dessus, la surface et la météo : roche luisante, gouttes isolées — B12, B8
- [x] T257 · Rivière et cascade souterraines dans certaines grottes — B12, B11
- [x] T258 · Grottes de formes variées : salles, largeurs, pente et tracé selon la graine — B12
- [x] T259 · Cheveux mouillés : la tête ne se voit plus à travers sous la pluie — C14, G18
- [x] T260 · Brume de pluie : les arbres lointains se fondent dans le ciel au lieu de s'y découper en blanc — A3, A7, B9
- [x] T261 · Couleur de l'herbe au sol : verts naturels et variés, sans vert-jaune saturé ; bords de neige crédibles — A5, B2, B13
- [x] T262 · Forêt de montagne enneigée à midi : ni neige brûlée ni ciel blanc ; nuages du désert sans trous noirs — A3, B2, B13
- [x] T263 · Cheveux opaques devant toute surface transparente (poussière, neige soufflée, fumée), pas seulement sous la pluie — C14, G18
- [x] T264 · Revue L5 : sous-bois sans neige assombri par T262, ciel de nuit trop bleu, manche détachée du bras à la nage, banc des véhicules — A2, A3, C16, D14
- [x] T265 · Les grands animaux contournent le joueur et la caméra au lieu de les traverser — G13, A7
- [x] T266 · Sols et roches en photographies de matieres reelles a leur taille (bibliotheques CC0, Megascans locaux), relief compris : prairie, foret, sable, roche, neige — A1, A9
- [x] T267 · Seconde vague de textures : lunes, volcans, ecorces, rochers poses, vehicules et engins — A1, A9
- [x] T268 · Repere autour de l'astre vise, avec son nom — E19
- [x] T269 · Vue cockpit du vaisseau : camera du pilote, interieur modelise, bascule de vue — D16
- [x] T270 · Instruments du cockpit en hologramme 3D — E20
- [x] T271 · Commandes physiques du cockpit : manche, gaz, palonnier et boutons qui bougent et agissent — D16
- [x] T272 · Flocons de neige : derive du vent cumulee, sans trainee — A7, G10
- [x] T273 · Le bois ne fremit pas comme une feuille : troncs couches immobiles, ecorces sans ondulation — A7, B4
- [x] T274 · Faune plus variee : troupeaux, bancs, nuees et insectes selon l'espece, dans tous les biomes — G12, G13, G14
- [x] T275 · Registre des decisions et mesure des impacts entre systemes (impact.py) — F2
- [x] T284 · Manette Xbox : prereglage complet par situation, boutons de la cabine compris — E6, E14
- [x] T285 · Joysticks, manettes des gaz, palonniers et volants : reconnus au branchement, prereglage de vol, axes et boutons reassignables — E14
- [x] T287 · Toutes les couches de nuages en volume, y compris les étages moyen et haut, vues du sol, d’avion et d’orbite — A4
- [x] T292 · Eau contre les objets solides : écume et vagues qui se brisent autour des rochers, coques, pieux et corps ; ruissellement et ligne mouillée — G2, G1
- [x] T293 · Rouleaux de bord de plage en vrai volume : lèvre qui déferle, tube, gerbe, retrait — A5, G7
- [x] T294 · Carte du monde en jeu : relief, position, points d’intérêt découverts, repère vers une destination ; vue de la planète et du système — E21, B7
- [x] T300 · Animaux simulés par Mass : conduites par espèce, voisins, joueur et prédateurs, calcul selon la distance — G27, G13, G14, G12
- [x] T301 · Tailles de groupe de l'individu à plusieurs centaines, jeunes et adultes, allures et poses (paître, se coucher, guetter) — G27, G13 (après T300)
- [x] T302 · Pluie et neige visibles en se déplaçant : traits dans le sens du mouvement, couches lointaines — G28, G10
- [x] T303 · Rafales et tempêtes : vent variable selon la météo, arbres, mer, pluie couchée — G28, B5
- [x] T304 · Orage : éclairs, tonnerre retardé, foudre qui frappe le sol et les arbres, au plus trois éclairs par seconde — G28, G25 (après T303)
- [x] T305 · Feuilles qui tombent et volent dans les rafales — G28, B8 (après T303)
- [x] T306 · Parachute : ouverture et rangement à volonté, même en pleine chute, freinage, pilotage, vent, atterrissage — C19, C12

## M5 — Rendu photoréaliste

- [x] T031 · Référence visuelle : éclairage, exposition, étalonnage type caméra réelle — A2, A3 (après T009)
- [x] T032 · Matériaux haute qualité : relief (displacement Nanite ou POM), mouillé, transitions — A1 (après T031)
- [x] T033 · Eau : réflexions, réfraction, rivage — A5 (après T031)
- [x] T034 · Rendu sous-marin — A6 (après T016)
- [x] T035 · Chasse aux défauts : LOD, apparitions, objets flottants, scintillement — A7 (après T009)
- [x] T046 · Neige trop brûlée et nuages granuleux — A2, A3, A4
- [x] T050 · Vagues partagées mer/sable et sable mouillé, grain dans le matériau — A5, A8 (après T049)
- [ ] T051 · Champ de vent unique : herbe, arbres, rafales sur les pentes — B5, B10 (après T049)
- [x] T071 · Revoir l’ombrage de l’eau (Single Layer Water, profondeur, écume de rivage) — A5
- [x] T072 · Sous l’eau : brouillard, teinte, collision de caméra — A5
- [x] T073 · Orbite : planète lisible et atmosphère en EVA — A5
- [x] T078 · Eau transparente à turbidité variable — G8
- [ ] T123 · Prises de vue rejouables (Sequencer, Movie Render Queue) pour le contrôle visuel — F12, A7
- [x] T154 · Caustiques près de la surface (terme dans le matériau du terrain, mesuré) — A6, A8 (après T034)
- [ ] T155 · Cheveux qui flottent visibles sous l’eau : les mèches ne sont pas dans la profondeur, la passe les efface (cartes rigides en attendant) — A5
- [x] T156 · La pellicule mouillée recouvre les particules de pluie et de neige (matériau gris, erreurs en boucle) — A8
- [~] T198 · Blocage rare de la carte graphique au demarrage du paquet (DXGI_ERROR_DEVICE_HUNG, GPUSkinCache, image 1) : 1 lancement sur 12 le 20/12, pilote Intel 32.0.101.8805 ; a reproduire en serie — E15, E5 **[claude]**
- [!] T200 · Plantage rare a l'arret : AnimationWarping FootPlacement, PelvisTransformCS.ContainsNaN (4 fois du 17 au 20/12, personnage immobile) ; une heure simulee sans le reproduire (idle_soak.sh) — E15, E5 — Cause non etablie, plus revu depuis le 20/12. Cinq causes ecartees ; la trace PlanetPose dans le prochain rapport de plantage doit trancher (docs/preuves/T200.md)

## M6 — Performance et finition

- [ ] T008 · Aperçu éditeur : aucune tuile générée fenêtre en arrière-plan — B1 (après T007) — en jeu : 546 tuiles ; non bloquant
- [x] T036 · HUD minimaliste vérifié (action, oxygène, propulsion) et aide des touches — E1, E6 (après T010)
- [x] T037 · Mesures images/s et à-coups : forêt, vol, orbite ; réglages — E2, E3, E4 (après T009)
- [x] T038 · Retirer les autres systèmes de déplacement après contrôle des références — C1 (après T010)
- [x] T039 · Essai d’endurance de 15 minutes sans erreur — E5 (après T037)
- [ ] T040 · Documentation finale et bilan des critères — E5 (après T039)
- [x] T080 · Profilage Unreal Insights outillé — E10
- [!] T112 · Mesurer le recentrage en jeu (rayon 3 km) : verticale, physique, animations — Abandonnee : planete de 3 km et echelle 64 km remplacees par la grande planete (R93, T184)
- [ ] T128 · Sécurité des outils : constructeurs à blanc avec liste, refus d’adresse non locale, rien en version livrée (audit S-002) — F5 — Fait : plugins de pilotage reserves a l editeur, controle des acces locaux (test_security.py). Reste : constructeurs a blanc ; build_wind.py modifie des materiaux hors de /Game/ProceduralPlanet.
- [!] T129 · Retirer les plugins Mover, ChaosMover et MoverExamples après contrôle des références (audit S-003) — C1 — SandboxCharacter_CMC_ABP, AC_TraversalLogic et AC_SmartObjectAnimation, utilises par le personnage, referencent Mover : retirer les plugins les casserait. Il faudrait d'abord modifier ces Blueprints de l'echantillon.
- [ ] T130 · Mesures de référence : cinq scènes et douze scénarios, images/s, à-coups, mémoire (audit S-001) — E2, E3, E4, F6, F12 — Veille samples-ue.md T7 : essayer une à une r.Water.SingleLayer.RefractionDownsampleFactor, Reflection.DownsampleFactor, Refraction.DistanceCulling, avec captures.
- [x] T131 · Empaqueter une version jouable et la valider (audit S-018) — E15 (après T039)
- [x] T189 · Avion acrobatique : loopings (tangage tenu), tonneaux (double appui), virage par inclinaison, burst de vitesse et postcombustion, camera de poursuite (R99) — D3
- [x] T190 · Terrain sans saut visible en vol : tuiles demandees en avance selon la vitesse, transition douce depuis la forme parente (R99) — B9, C12
- [x] T191 · Nuages de 1,2 a 11 km, comptes depuis le sol enfonce de l'atmosphere, types differents par canal de motif (R99) — A7
- [x] T201 · Vol rapide : nuages qui sautent, avion qui recule, planete qui tremble, carres de terrain qui clignotent (message 103) — E16
- [x] T211 · Compteur d'images par seconde a l'ecran, touche F7 et reglage du menu (message 105) — E17
- [x] T212 · Synchronisation verticale reglable (F6 et menu) ; trouver ce qui bride a 60 images/s meme sans elle (message 106) — E18
- [x] T307 · Forêt : feuilles pleines au loin, seulement au cœur des bois, pour tenir 60 images par seconde en « Équilibré » — E2, B3, A7
- [x] T308 · Feuilles pleines aussi près des lisières quand le joueur est dans le bois — E2, B3

## M7 — Monde vivant : eau, traces, végétation réactive, destruction

- [x] T061 · Océan Gerstner : vagues, écume, reflets, vent ; même fonction pour la flottaison — G1, A5
- [ ] T062 · Sillages, éclaboussures et ondes autour du personnage et des objets — G2, B8
- [x] T063 · Traces dans la neige et le sable (cible de rendu locale) — G3
- [x] T064 · Végétation écartée par le joueur et les véhicules (WPO) — G4, B5
- [x] T065 · Fauchage des plantes et dégâts aux arbres — G5
- [x] T066 · Rochers et falaises destructibles en Geometry Collections — G6
- [x] T074 · Cheveux longs simulés et vent commun sur la végétation — C14, G4
- [~] T075 · Vêtements réagissant au vent (Chaos Cloth) — C15 **[claude]**
- [x] T077 · Courants marins : houle, rivages, écume — G7
- [x] T084 · Ambiance sonore synthétisée : vent, ressac, grondement sous-marin — B8
- [x] T085 · Rivières au niveau de la mer et réparation de l'océan — B11, G7
- [x] T087 · Particules en suspension : pollen, feuilles, neige — B8
- [x] T088 · Climat et quatorze biomes dans la forme de la planète (testés) — G9, G10
- [x] T089 · Sol, relief et végétation propres à chaque biome — G9
- [x] T090 · Météo en jeu : ciel, pluie, brouillard, neige, température — G10
- [x] T091 · Végétation sous-marine — G11
- [x] T092 · Faune : table des espèces et déplacements (mer, terre, air) — G12, G13, G14
- [x] T093 · Veille plugins et contenus : biomes, météo, faune — F8
- [x] T096 · Règles d'humidité et de neige par matière (PlanetWetness, testées) — G15
- [x] T097 · Sol mouillé, desséché et enneigé (matériau du terrain) — G16
- [x] T098 · Végétation et roches mouillées, desséchées et enneigées — G17
- [ ] T099 · Personnes, animaux, véhicules et objets mouillés et enneigés — G18 — Remise à faire le 13/12 : marquée en cours sans réservation active.
- [x] T100 · Eau trouble et teintée selon la profondeur et le lieu — G19
- [!] T101 · Agrandir la planète : mesurer l'étendue de chaque biome, choisir le rayon, ajuster relief, atmosphère et nuages — G20 (après T115) — Abandonnee : planete de 3 km et echelle 64 km remplacees par la grande planete (R93, T184)
- [x] T102 · Graine de la partie : ligne de commande et un seul tirage pour tout le monde procédural — E12
- [x] T103 · Menu de lancement : graine, contrôles, départ — E11
- [x] T104 · Spec du système solaire (corps, échelles, voyage, types de planètes) avant tout code — G21, G22
- [x] T105 · Lune explorable : premier second corps, voyage et atterrissage — G21
- [x] T106 · Types de planètes générés par la graine et système solaire — G22, G21
- [x] T107 · Panneau d'informations du HUD : milieu, déplacement, vent, précipitations, courant, lumière — E13
- [x] T108 · Orbites, rotations et repères de référence (corps purs et testés) — G23
- [x] T109 · Entrée atmosphérique : échauffement et traînée de feu — G24
- [x] T110 · Chute libre : pose en T signalée, non reproduite de face (animation de chute présente)
- [ ] T113 · Essai de bruit multi-échelle : C++ actuel contre FastNoise2 (vitesse, déterminisme) — D12 (après T104)
- [x] T114 · Origine flottante : coordonnées à trois étages, sauts près d'un corps, continue dans l'espace — D13 (après T104)
- [!] T115 · Échelle 1 % : rayons et distances des corps, planète de 64 km — D11 (après T104) — Abandonnee : planete de 3 km et echelle 64 km remplacees par la grande planete (R93, T184)
- [x] T124 · Faune : modèles et animations au standard visé (mer, terre, air, insectes), licences consignées — G12, G13, G14, A9 (après T092)
- [x] T125 · Niveaux de détail en puissances de dix : hiérarchie du corps au sol, chaque échelle calculée vite — D12 (après T113, T115)
- [x] T126 · Étoiles et galaxie déterministes, voyage entre étoiles (spec puis code) — G25, D11 (après T106, T125)
- [ ] T127 · Origine flottante continue dans l’espace entre les corps — D13 (après T105, T114)
- [x] T171 · Humidité et neige : rien sur la partie immergée, séchage jusqu'au niveau entretenu par l'apport d'eau, neige sur tout sauf sous l'eau — G15, G16, G17, G18
- [!] T173 · Neige progressive : references photo par stade (decor, objet, personnage), puis accumulation reproduite en jeu (R77) — G15, G17, G18 — Fait (2584194), a juger en jeu : neige progressive (stades 0,02/0,25/0,55/0,85, orientation, abri, canopee), 5 photos locales Saved/SnowRefs (hors depot), preuves docs/preuves/T173.md ; restes : sol sous toit non protege, pas d'epaisseur geometrique, epaisseur voiture/rochers non vue
- [x] T196 · Algues et herbiers marins : maillages propres au lieu de l'herbe de prairie copiee (suite de B6, G11) — G11, A9
- [x] T213 · Contact vehicule-vegetation commun a tous les vehicules (R105) : lire troncs et cimes des cellules de vegetation autour de la coque, section et densite par arbre, efforts appliques au corps physique (frein, couple de desequilibre) ; specs et tests — D15
- [x] T214 · Arbres abattus : seuil selon section, vitesse et masse du vehicule ; chute physique, souche et debris, arbre retire de la cellule et souvenu ; au-dela du seuil ou bois trop dense, ecrasement (degats, ragdoll du pilote) — D15 (après T213)
- [x] T215 · Decollage et atterrissage : longueur de bande degagee selon le vehicule (avion, hybride ; helicoptere et vaisseau verticaux), vegetation et rochers qui l'empechent, aide discrete au HUD — D15 (après T213)
- [x] T216 · Verification en jeu du contact avec la vegetation pour chaque vehicule (avion, hybride, voitures, bateau en mangrove) : films, scenarios et score D15 — D15 (après T214, T215)
- [x] T218 · L4 : rejouer les dégâts de la voiture sur la grande planète — G5
- [x] T219 · R106 : installer et vérifier PresentMon pour la mesure de présentation Windows — E18
- [x] T220 · L4 : vérifier en jeu l’exposition, le contraste local, la vignette et le flou de la caméra — A3
- [x] T221 · E9 : tester les touches imprimées sans traduction à pied et en voiture dans PlanetExplorer — E9
- [x] T222 · A8 : animer le mouillage du sable par le ressac et vérifier le rendu à hauteur de plage — A8
- [x] T223 · C12 : mesurer les transitions nage, escalade et EVA en complément de T018 — C12
- [x] T224 · B10 : vérifier le retour de l’orbite au sol et le mouvement de la végétation au vent — B10
- [x] T225 · R97 : actualiser l’inventaire 5.9 et vérifier les lanceurs des essais L4 — F2, F8, F12
- [x] T226 · Propager les échecs du contrôle des messages de commit à la vérification générale — F3
- [x] T227 · Contrôler les résultats par PID du paquet et diagnostiquer les erreurs StateTree et compteurs GPU pendant transitions — E15
- [x] T228 · Fiabiliser les démarrages D3D12 et rendre la collecte expérimentale GPU activable sur demande — E15

## M8 — Assets et parc de véhicules (sélection, qualité, intérieurs)

- [x] T052 · Inventaire des assets locaux, Cargo, Fab et moteur (agent explorateur) — A9, F7
- [ ] T053 · Registre des assets (source, licence, note qualité) et règle d’admission — A9, F7
- [ ] T054 · Critique visuelle : captures comparées à des références, garder ou écarter — A9
- [ ] T055 · Importer les kits KitBash3D via Cargo et les convertir (Nanite, matériaux) — A9, B7
- [ ] T056 · Véhicules terrestres finis avec intérieur : vélo, moto, voiture, course, buggy (repartir des véhicules bien finis, avec intérieur, des projets d’essai locaux) — D10
- [ ] T057 · Hélicoptère, avion, vaisseau, bateau, sous-marin finis avec intérieur — D10, D2, D3

## M9 — Mondes déclinés : biomes des lunes, des autres planètes, systèmes et galaxies (après maturité des composants)

- [ ] T202 · Porte de maturite avant les mondes declines (message 104) : verifier que generation procedurale, vehicules, environnements, MetaHumans, deplacements, animations, etoiles, asteroides, anneaux, ceintures, nuages, interactions, faune, flore, simulation et rendu sont au niveau 3 (lot L5 atteint) ; sinon lister ce qui manque — G26
- [ ] T203 · Cadre des biomes par type de monde : table des biomes selon gravite, air, temperature, eau, roche, age et etoile ; le modele terrestre devient un cas parmi d'autres, tire de la graine et teste — G26 (après T202)
- [ ] T204 · Lunes : regolithe, mers de lave figee, crateres et ejectas, glace fissuree, geysers, ombre permanente ; traces et poussiere en faible gravite, ciel noir — G26 (après T203)
- [ ] T205 · Autres planetes du systeme local : desertique, oceanique, glacee, volcanique, air dense, naine ; relief, sol, roches, meteo et lumiere propres a chacune — G26 (après T203)
- [ ] T206 · Autres systemes et galaxies : mondes selon le type de l'etoile et l'age du systeme, biomes exotiques sans equivalent terrestre, varietes rares — G26 (après T203)
- [ ] T207 · Ciel et espace des mondes declines : nuages de chaque air, anneaux vus du sol et de pres, ceintures et asteroides explorables, etoiles multiples — G26 (après T203)
- [ ] T208 · Faune et flore xenotypes : formes, couleurs, comportements et chaines alimentaires selon le monde ; aucune vie la ou elle n'est pas credible — G26 (après T203)
- [ ] T209 · Joueur, vehicules et interactions dans les mondes declines : gravite, air, tenue, conduite, nage dans d'autres liquides, destruction, sons — G26 (après T203)
- [ ] T210 · Verification des mondes declines : chaque type vu en jeu a pied, en vehicule et depuis l'orbite, images par seconde mesurees, variete entre graines — G26 (après T204, T205, T206, T207, T208, T209)
- [~] T276 · Étude Échelle cosmique : confronter au jeu, décider des tailles et des distances, reprendre les lois utiles — G21, G25 **[claude]**
- [~] T277 · Étude Échelle cosmique : essais qui valident ou réfutent ses lois, et calculs plus rapides ou plus précis, sous Unreal 5.9 — G21, G25 **[claude]**
- [~] T278 · Étoiles : masses de Kroupa et éclat par morceaux — G21 **[claude]**
- [ ] T279 · Exposition selon la distance à l'étoile de chaque monde — G21
- [~] T280 · Empreinte du générateur : essai qui signale tout changement du relief ou du ciel — G25 **[claude]**
- [x] T281 · Limiteur d'éclairs : foudre, explosions, plasma — G25
- [~] T282 · Relief et cratères mesurés contre les lois publiées — G21 **[claude]**
- [x] T283 · Cargo by KitBash : lire la licence, choisir les modèles utiles (cockpit, épaves, abris), essayer un import dans Unreal 5.9 et mesurer son coût — G21, D16
