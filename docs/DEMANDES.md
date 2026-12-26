# Registre des demandes du titulaire (R62)

Chaque ligne est une demande d’un message, reformulée. Numéros des messages : ordre d’envoi dans la conversation
ouverte le 2026-12-12 (le premier est 0). L’état d’avancement n’est pas recopié ici : il est dans
[TASKS.md](TASKS.md) et [CRITERIA.md](CRITERIA.md).

**Type** : `ajout` (nouveau), `correction` (change ou reprend une demande ou un résultat), `méthode` (façon de
travailler), `question` (réponse attendue, pas de travail en soi).

**À chaque nouveau message** : ajouter ses lignes, puis l’exigence, la tâche et le critère qui manquent.
`python Scripts/agent/tasks.py check` refuse un ajout ou une correction sans suivi, une référence inconnue, une
exigence que rien ne demande et un numéro de message sauté. Il ne juge pas si la reformulation est fidèle :
cela demande une relecture (T139).

| N° | Message | Type | Demande | Exigences | Suivi |
|---|---|---|---|---|---|
| D1 | 0, 1 | ajout | Plugins et compétences Anthropic pour Unreal et Unity, puis Unity désactivé | R1 | T001 |
| D2 | 2 | ajout | Piloter Unreal (MCP, terminal) et terminer la planète procédurale explorable | R2, R3, R4 | T003, E7, A2 |
| D3 | 3 | méthode | Sous-agents Haiku permis pour les petites tâches répétitives | R10 | AGENTS.md |
| D4 | 4 | ajout | Trace écrite, cadre commun pour reprendre sans repartir de zéro | R11 | T002, F10 |
| D5 | 5 | ajout | Qualité graphique comme Unrecord ; environnements comme The Forest, GTA 6, Genesis | R12, R13 | A1, A2, A3, B3, B15, T031, T120 |
| D6 | 5 | ajout | Déplacements à la Apex, escalade, nage sous-marine, EVA en orbite | R5, R6, R7, R9, R14 | C1, C3, C7, C9, C10, T013, T016, T023 |
| D7 | 5 | ajout | Critères de succès listés, notés et suivis | R15 | T041 |
| D8 | 6 | ajout | Document complet, listes de fonctionnalités et de tâches, suivi ; interface simple | R16, R8 | T041, E1, T036 |
| D9 | 7 | méthode | Spec, domaine et test d’abord, KISS, DRY, SMART, sécurité, performance, changelog, SemVer, une branche par agent | R17 | F1, F2, F3, F4, F5, F6, T043 |
| D10 | 8 | ajout | Du système entier au grain de sable et au brin d’herbe : niveaux de détail, déchargement selon mémoire et images/s | R18 | A8, B10, E8, T047, T048, T049, T050 |
| D11 | 9 | ajout | Clavier QWERTY ou AZERTY détecté | R19 | E9, T058 |
| D12 | 9 | ajout | Dérapage au frein à main | R20 | D8, T059 |
| D13 | 9 | ajout | Personnage installé et visible dans chaque véhicule | R21 | D9, T060 |
| D14 | 9 | ajout | Vélo, moto, voiture, course, buggy, hélicoptère, avion, vaisseau, bateau, sous-marin, finis avec intérieur, repris des projets d’essai | R22 | D10, T056, T057 |
| D15 | 9 | ajout | Océan dynamique : vagues, écume, reflets, lumière ; l’eau réagit au personnage, aux objets et au vent | R23 | G1, G2, T061, T062 |
| D16 | 9 | ajout | Rivières, océans, cascades, grottes, falaises, déserts | R24 | B11, B12, B13, T067, T068, T069 |
| D17 | 9 | ajout | Kits KitBash3D par Cargo (abonnement) et kits « game ready » | R25 | A9, T055 |
| D18 | 9 | ajout | Traces dans la neige | R26 | G3, T063 |
| D19 | 9 | ajout | Végétation qui bouge avec le vent et au passage du joueur | R27 | B5, G4, T025, T064 |
| D20 | 9 | ajout | Plantes fauchées, arbres abîmés, rochers et falaises destructibles | R28 | G5, G6, T065, T066 |
| D21 | 9 | ajout | Plus de vêtements et d’accessoires | R29 | C13, T070 |
| D22 | 9 | méthode | Aucun asset sous le standard sauf mise à niveau facile ; agents explorateurs et critiques, images comparées | R30 | A9, F7, T052, T053, T054 |
| D23 | 10, 11 | question | Un système d’empreintes existe-t-il déjà (projet, plugins, Fab) ? Regarder avant de construire | R26, R46 | T052, T063 |
| D24 | 12, 13 | correction | Les cheveux ne se voient pas : en mettre, en cartes ou natifs | R31 | C14, T074 |
| D25 | 13, 48 | question | Où en est-on, que reste-t-il (jeu, framework) ? | R16 | PROGRESS.md |
| D26 | 14 | ajout | Cheveux longs avec inertie, déformés par mouvements, collisions et vent | R31 | C14, T074 |
| D27 | 15 | ajout | Le même vent agit sur la végétation et les tissus | R32 | G4, C15, T051, T075 |
| D28 | 16 | correction | Herbe et arbres bougent mal, à côté des cheveux | R32, R27 | B5, T025 |
| D29 | 17 | ajout | Courants marins sur la houle, le rivage et l’écume, océans et rivières | R34 | G7, T077, T085 |
| D30 | 18 | ajout | Eau transparente, trouble selon profondeur, courant et mouvements | R35 | G8, T078 |
| D31 | 19 | méthode | Trouver les coûts avec les mesures détaillées d’Unreal | R36 | E10, T080 |
| D32 | 20 | correction | Trop peu d’herbe au sol : en très grande quantité sans perte de performance | R33 | B14, T076 |
| D33 | 21 | question | Landscape à l’échelle planétaire, plugins possédés, meilleurs outils ? (réponse : `veille/faune_biomes.md`, `veille/herbe.md`) | R46 | T093 |
| D34 | 22 | ajout | Étudier la démo Unity (forêt dense, rochers) et des tutoriels transcrits, en tirer une compétence | R37 | B15, F8, T079, T120 |
| D35 | 23 | ajout | Extensions utiles du marketplace Anthropic | R38 | F9, T082 |
| D36 | 24 | ajout | Plusieurs agents sans se gêner ; reprendre après panne ou crédits épuisés | R39 | F10, F18, T081, T140 |
| D37 | 25 | ajout | Cadre indépendant du fournisseur et de l’outil | R40 | F11, T081 |
| D38 | 26 | correction | Vraiment une « herbe infinie » | R33 | B14, T083 |
| D39 | 27, 28 | ajout | Recherche fournie sur l’herbe à grande distance : en tirer parti, comparer par la mesure avant d’adopter | R33, R46 | B14, T121 |
| D40 | 29 | correction | Herbe parfois rase, pas plus haute que la chaussure | R41 | B14, T086 |
| D41 | 30 | correction | Texture d’herbe au sol beaucoup trop étirée | R3 | A1, T032 |
| D42 | 31 | ajout | Biomes : désert, marécage, savane, plaine, haute plaine, forêts tropicale, continentale et de montagne, glaciers, pics, océan, fosses, volcanique | R42 | G9, T088, T089 |
| D43 | 31 | ajout | Climat : soleil, pluie, brouillard, température, neige | R43 | G10, T090, T122 |
| D44 | 31 | ajout | Végétation sous-marine | R44 | G11, T091 |
| D45 | 31 | ajout | Animaux marins, terrestres et volants, des insectes aux mastodontes, répartis selon les biomes | R45 | G12, G13, G14, T092, T124 |
| D46 | 31 | méthode | Chercher plugins et contenus existants à ajouter ou dont s’inspirer | R46 | F8, T093 |
| D47 | 32 | méthode | Confier des tâches à Codex et Claude par ACP ; paralléliser seulement si pertinent, jamais contre une mesure | R48 | INGENIERIE.md |
| D48 | 33 | ajout | Essais par entrées clavier et souris minutées, avec métriques | R47 | F12, T094, T130 |
| D49 | 33 | ajout | Outils cinématiques d’Unreal pour les essais et les prises de vue | R47 | F12, T123 |
| D50 | 34 | ajout | Audit par Codex : toutes les fonctionnalités et dépendances, évaluation, mesures correctives en tâches ([spec](specs/audit/SPEC.md)) | R48 | T095, T128, T129, T130, T131 |
| D51 | 35 | question | Arrêt involontaire de l’éditeur pendant un essai (information) | R47 | T094 |
| D52 | 36, 37 | correction | Aucune note de co-auteur ni mention d’outil dans les commits | R17 | F3, AGENTS.md |
| D53 | 38 | ajout | Vérifier que n’importe quel agent comprend le cadre et peut reprendre ou renforcer l’équipe | R39, R40 | F11, F18, T140 |
| D54 | 39 | ajout | Eau et neige sur sol, végétation, animaux, personnes et objets, du desséché au noyé | R49 | G15, G16, G17, G18, T096, T097, T098, T099 |
| D55 | 40 | ajout | Turbidité et teinte selon profondeur et lieu (marais, rivières, lacs) | R50 | G19, T100 |
| D56 | 41 | ajout | Planète plus grande pour tous les biomes et reliefs (taille fixée ensuite par D62) | R51 | G20, T101 |
| D57 | 42 | ajout | Lune et système solaire à tous types de planètes, procédural avec PCG | R52 | G21, G22, T104, T105, T106 |
| D58 | 42 | ajout | Menu de lancement : graine et contrôles réglables ; la graine pilote tout, pour des essais fiables | R53 | E11, E12, E14, T102, T103, T119 |
| D59 | 43 | ajout | HUD : humidité, température, déplacement, vent, pluie, neige, courants, luminosité | R54 | E13, T107 |
| D60 | 44 | ajout | Orbites et rotations ; repère du corps dont on occupe la zone, en l’air, au sol et sous terre | R55 | G23, T108 |
| D61 | 44 | ajout | Traînées de feu à l’entrée atmosphérique | R56 | G24, T109 |
| D62 | 47 | correction | Corps à 1 % de leur taille et distances réduites (change D56) | R58 | D11, T115 |
| D63 | 47 | ajout | Distances entre étoiles et galaxies très raccourcies, donc étoiles et galaxie à générer | R58 | G25, T126 |
| D64 | 47 | ajout | Cartes à des échelles en puissances de dix (FastNoise2 ou mieux) comme niveaux de définition | R59 | D12, T113, T125 |
| D65 | 47 | ajout | Origine flottante, par sauts ou continue | R60 | D13, T114, T127 |
| D66 | 45 | méthode | Rapport fourni sur une usine Spec Kit : toute affirmation importante a une source, une preuve ou son incertitude | R57 | F13, T111 |
| D67 | 46 | ajout | Preuves rattachées à tâche et révision, preuves brutes, `verify.sh` complet, clôture refusée sinon | R57 | F13, T111, T138 |
| D68 | 46 | ajout | Relecture indépendante ; épreuves d’interruption, reprise, relais, concurrence et ressources | R57 | F17, F18, T139, T140 |
| D69 | 46 | méthode | Reproduire avant de corriger, instrumenter le jeu réel, séparer hypothèse, observation et conclusion, backlog d’usine à part | R57 | FABRIQUE.md |
| D70 | 46 | ajout | Vérifier le recentrage sur les transformations réelles (rayon 3 000 m) : verticale, physique, animations | R57 | T112 |
| D71 | 49 | ajout | Framework : Spec Kit dans un projet existant et rétro-ingénierie complète de ses documents | R61 | F15, T116, T117, T118, T133, T134 |
| D72 | 49 | ajout | Puis terminer l’implémentation ou ajouter des nouveautés par de nouvelles specs | R61 | F19, T135, T136 |
| D73 | 50 | ajout | Framework exportable : démarrer un projet ou s’intégrer dans un projet existant | R61 | F14, T116, T132, T137 |
| D74 | 51 | correction | Relire toutes les demandes, compléter et corriger la liste des tâches ; sert aussi au framework | R62 | F16, T141 |
| D75 | 52 | question | Quel agent fait le jeu, la liste, le framework ; où en sont-ils ? | R39 | PROGRESS.md |
| D76 | 53 | ajout | Réveiller les agents et leur faire continuer leurs travaux | R32 | F10, F11, T081 |
| D77 | 54 | correction | Sous la pluie et dans le froid, le crâne blanchit et se voit à travers les cheveux | R65 | G18, T142 |
| D78 | 55 | correction | Au repos, le corps flotte trop haut : la mer doit passer vers les omoplates, bras à la surface | R64 | C7, T143 |
| D79 | 56 | ajout | Animations de nage réalistes et procédurales, au standard des déplacements à terre | R63 | C16, T144 |
| D80 | 57 | ajout | Un agent en parallèle étudie les exemples d’Unreal pour en tirer les meilleures techniques | R46 | F8, T145 |
| D81 | 58 | ajout | Le résultat de l’analyse met à jour le plan des agents et les tâches du jeu | R46 | F8, T145 |
| D82 | 58 | ajout | Usine multi-agent autonome : DDD, SDD, TDD, SOLID, KISS, SMART, DRY, PDCA, changelog, SemVer, multi-branches, worktree par agent, et tout le déjà demandé | R66, R67, R68 | F20, F21, F22, T146, T147, T148, T149 |
| D83 | 59 | méthode | Après le redémarrage du PC : analyser le travail des agents interrompus et les relancer sur leurs périmètres | R32 | F10, T134 |
| D84 | 60 | ajout | Nage : étudier, comparer, récupérer puis intégrer des animations nautiques au système du Game Animation Sample | R69 | C16, T157, T158, T159, T160 |
| D85 | 60 | correction | Secrets : copie des seuls fichiers désignés, et un agent qui évalue les cas pour demander des exceptions | R70 | F5, F19, T161 |
| D86 | 61 | ajout | Les agents gèrent leurs secrets avec 1Password, avec un jeton de compte de service généré et déposé avec l’aide de l’agent | R71 | F5, F11, T162 |
| D87 | 62 | ajout | Créer le dépôt public unrealtest | R72 | F5, T166 |
| D88 | 63 | ajout | Publier le projet sur ce dépôt | R72 | F5, F7, T166 |
| D89 | 64 | correction | Expliquer la divergence et le commit unique de la publication | R72 | F5, T166 |
| D90 | 65 | ajout | Reconstruire l’historique public filtré | R73 | F5, F11, T167 |
| D91 | 66 | ajout | Racine commune pour toutes les branches, uniquement en local | R74 | F3, F10, T168 |
| D92 | 67 | correction | Sous l'eau, les jonctions de la surface se voient | R75 | A5, A7, T169 |
| D93 | 67 | correction | En avion, jonctions d'océan visibles, bandes noires, ombres et reflets parasites | R75 | A5, A7, T170 |
| D94 | 68 | correction | Pas d'effets d'eau sur la partie immergée ; séchage progressif selon l'apport d'eau ; tout finit couvert de neige, jamais sous l'eau | R76 | G15, G16, G17, G18, T171 |
| D95 | 69 | ajout | Étudier comment un décor, un objet, un personnage se couvrent de neige, garder des images à différents stades et le reproduire en jeu | R77 | G15, G17, G18, T173 |
| D96 | 70 | correction | Surface des océans, rivières et lacs devenue trop lisse ; ombres de surface trop marquées | R78 | A5, A7, T174 |
| D97 | 70 | correction | Des animations de nage ont disparu, crawl mauvais : prendre celles de ma bibliothèque | R79 | C8, C16, T175 |
| D98 | 70 | ajout | Rouleaux en bord de mer selon le relief et la taille du plan d'eau | R80 | A5, G7, T176 |
| D99 | 70 | ajout | Houle la plus forte en haute mer et sur les abysses | R81 | A5, G7, T177 |
| D100 | 70 | correction | Aucune cascade trouvable | R82 | B11, T067 |
| D101 | 70 | changement | Agrandir la planète à 200 km de diamètre | R83 | D11, G20, T178 |
| D102 | 71 | changement | Relancer les agents chacun leur tour sur leur périmètre, sans travail parallèle | R86 | F11 |
| D103 | 72 | correction | Un relief qui s'étire avec le rayon est un défaut : taille, hauteur et profondeur maximales, atmosphère et relief procéduraux et cohérents | R84 | B1, D11, G20, T178 |
| D104 | 72 | ajout | Voyage rapide (vol suborbital et au-delà), en vue de visiter l'univers | R85 | D11, G25, T178 |
| D105 | 73 | changement | S’il faut arbitrer, sacrifier les images par seconde plutôt que la distance d’affichage ou la qualité | R87 | E3, T178 |
| D106 | 74 | changement | Cascades procédurales : rivières des sommets aux océans, érosion et calcul des pentes | R88 | B1, B11, T067, T178 |
| D107 | 75 | ajout | Se renseigner sur le cycle de l’eau, les sources et l’organisation des lacs, rivières, fleuves, affluents, océans et montagnes | R88 | B11, T067 |
| D108 | 76 | changement | Hydrographie : commencer par une version bien plus simple | R88 | B11, T067 |
| D109 | 77 | correction | Tous les véhicules font des bulles de jet-ski en avançant : revoir effets et comportements de chacun | R89 | D1, D2, D3, D4, T179 |
| D110 | 77 | correction | La voiture de sport a un comportement bizarre au démarrage | R90 | D1, T180 |
| D111 | 77 | correction | Entrée atmosphérique mal calculée ; elle doit suivre la forme de l'objet dans le sens de la pénétration | R91 | D7, T181 |
| D112 | 78 | changement | Passer le jeu sur Unreal 5.9, configurer le MCP pour 5.9, activer la connexion à Anthropic et tous les extensions d'IA expérimentales, poursuivre le projet | R92 | T183 |
| D113 | 79 | validation | Exceptions de l'usine validées ; hauteurs de relief valides et proportionnelles ; vagues et nage acceptées pour l'instant ; voiture de sport à vérifier dans le moteur ; poursuivre | R85, R83 | T178, T182 |
| D114 | 80 | changement | Abandonner la planète de 3 km : tout sur 100 km ou plus, réglable, prêt pour de grandes planètes | R93 | G20, T184 |
| D115 | 80 | ajout | Arrêter les détails ; lots et jalons fixant jusqu'où avancer une fonction avant la suivante, pour aller le plus vite | R94 | T185 |
| D116 | 81 | ajout | Consignes à l'assistant IA d'Unreal ; modèle adapté à la tâche ; activer tous les outils IA de 5.9 et ce qui manque pour MetaHuman, procédural, animation, Nanite, Lumen, Niagara, graphes | R95 | T186 |
| D117 | 82 | question | Liste des outils MCP d'Unreal | R95 | T186 |
| D118 | 83 | changement | Fiche T184 donnée à l'assistant d'Unreal ; but : que les agents travaillent en parallèle (remplace la consigne séquentielle) | R96 | T184, F10 |
| D119 | 84 | changement | Pas d'intervention du titulaire entre agents : sinon travailler avec l'agent du terminal, pas dans l'éditeur | R96 | T184 |
| D121 | 85 | validation | Accord pour fermer l'éditeur du titulaire (PID 23160) et reprendre T184 depuis le terminal | R96 | T184 |
| D122 | 87 | ajout | Se renseigner sur les meilleures pratiques du MCP avec Unreal 5.9, outils de test et de débogage, économies de complexité et de jetons | R97 | T187 |
| D123 | 88 | changement | Réviser complètement les protocoles pour utiliser au mieux Unreal 5.9 | R97 | T187 |
| D120 | 86 | changement | Garder les outils MCP d'Unreal : l'agent principal et ses agents les utilisent eux-mêmes, sans l'assistant IA de l'éditeur | R96 | T186 |
| D124 | 89 | ajout | Inventaire collé des outils IA d'Unreal 5.9 : en faire une page de référence, annotée de ce qui est activé chez nous | R97 | T187 |
| D125 | 90 | validation | Garder les 5 plugins ajoutés par l'éditeur (ActorModifier, ActorModifierCore, AlembicHairImporter, ApexDestruction, AutomationDriverTests) et activer MetaHumanGenerator, GeometryToolset, UnrealConsoleRuntime, MeshTerrainMode, LearningAgents | R95 | T186 |
| D126 | 91 | question | Parcourir les plugins du moteur et lister ceux qui seraient utiles, avec leur usage | R95 | T186 |
| D127 | 92 | validation | Activer tous les plugins de la liste (véhicules modulaires, destruction Chaos, volumétrie, audio procédural, mesure, monde peuplé, GeoReferencing, Water, NeuralRendering) | R95 | T186 |
| D128 | 93 | changement | Mettre à jour la documentation devenue obsolète après le passage à Unreal 5.9 | R98 | T188 |
| D129 | 93 | correction | Tous les composants à jour pour Unreal 5.9 ; TerrainDesigner ne doit plus avertir qu'il est fait pour 5.8 | R92 | T183 |
| D130 | 94 | changement | Reprendre le travail laissé par l'agent lancé par le titulaire pendant la recharge des crédits | R94 | T184, T037, T188 |
| D131 | 95 | changement | Commiter tout ce qui reste dans l'arbre de travail | — | — |
| D132 | 96 | validation | La voiture de sport se comporte bien dans l'éditeur | R90 | T180 |
| D133 | 97 | ajout | Chargement invisible même en avion (clipping, changement de niveau de détail) ; avion maniable avec loopings, tonneaux et burst ; nuages plus hauts et sur plusieurs hauteurs | R99 | T189, T190, T191 |
| D134 | 98 | validation | Éditeur du titulaire fermé : compilation et essais de R99 possibles | R99 | T189, T190, T191 |
| D135 | 99 | changement | Objectif de session : continuer les lots (L1 : B9, E14, puis E8, D7, C12, A7, E15) | — | T026, T119 |
| D136 | 100 | changement | Objectif de session : terminer le projet ; ouvrir et fermer l’éditeur, utiliser le MCP et tout outil nécessaire | — | T027, T091, T092 |
| D137 | 101 | correction | Grottes : pas de lumière sans source ni de soleil là où il n'entre pas ; mousse, lichen, parois rugueuses ; plantes bioluminescentes pour une pénombre légèrement éclairée | R24 | T197 |
| D138 | 102 | nouvelle | Vérifier la maniabilité, les déplacements et le comportement de chaque véhicule : caractéristiques, modes de fonctionnement et parties mobiles propres à chacun | R100 | T199 |
| D139 | 103 | correction | Vol en avion à haute vitesse : carrés de terrain qui clignotent, avion qui revient en arrière, planète qui tremble, nuages qui se déplacent d'un coup | R101 | T201 |
| D140 | 104 | nouvelle | Décliner les biomes pour les lunes, les autres planètes du système et celles des autres systèmes et galaxies, quand tous les composants seront assez mûrs | R102 | T202 |
| D141 | 105 | nouvelle | Afficher les FPS à l’écran, avec une commande pour les masquer ou les réafficher | R103 | T211 |
| D142 | 106 | nouvelle | Option pour activer ou désactiver la synchronisation verticale, afin de lever la limite de l’écran et voir les FPS maximaux du jeu | R104 | T212 |
| D143 | 107 | correction | Le vol est très amélioré mais des portions de planète (carrés de tailles différentes) clignotent encore : faire des mini-films, identifier visuellement et relier dans le temps au journal | R101 | T201 |
| D144 | 108 | nouvelle | Avec les FPS, afficher le mode de qualité graphique actif et le mode de test ou le scénario en cours | R103 | T211 |
| D145 | 111 | nouvelle | L’avion abat les arbres mais s’écrase s’il y en a trop ou si le tronc est trop gros ; frottement des cimes qui ralentit et déséquilibre ; bande dégagée pour décoller et atterrir ; système commun à tous les véhicules, pour un jalon ultérieur | R105 | T213, T214, T215, T216 |
| D146 | 109 | question | Pourquoi autant de changements non commités ? Réponse : travail du vol gardé hors commit pendant sa validation ; commit wip 7bebce1, puis commit dès qu’une étape compile | R101 | T201 |
| D147 | 110 | question | Combien de tâches restent avant la fin du projet, et court résumé : 93 sur 212 (67 à faire, 7 en cours, 19 bloquées) | — | — |
| D148 | 112 | ajout | Télécharger et installer PresentMon, le référencer dans les outils nécessaires au projet | R106 | T219, T212 |
| D149 | 113 | question | Où en sont le projet, les crédits et les agents, et qui avait le dernier travail en cours ? Réponse : Codex, coupé le 22/12 à 23 h 46 pendant T032 | — | — |
| D150 | 114 | question | Accord pour reprendre T032 et libérer les réservations de Codex | — | T032 |
| D151 | 115 | question | Continuer jusqu’à ce que le projet soit complètement terminé : enchaîner les tâches et les lots | R94 | T032 |
| D152 | 116 | changement | Supprimer la planète de 3 km ; la vraie cible est des planètes et lunes crédibles en taille et en environnement avec un rendu photoréaliste | R107 | T229 |
| D153 | 116 | ajout | La documentation se met à jour en même temps que le code ; les specs et les règles à chaque demande | R108, R109 | T230 |
| D154 | 117 | correction | Les mammouths marchent à reculons, pourquoi ? Tout animal avance tête devant | R110 | G12, T235 |
| D155 | 118 | correction | Rivières trop enfoncées dans le sol, rives pas réalistes du tout | R111 | B11, T238 |
| D156 | 118 | correction | Le courant des rivières semble ne pas suivre le sens normal | R111 | B11, T239 |
| D157 | 118 | correction | Certains arbres ne sont ni destructibles ni influencés par le vent | R112 | B5, D15, T240 |
| D158 | 118 | correction | Taches bizarres sur les océans pendant le vol en altitude | R113 | A5, T241 |
| D159 | 118 | ajout | Une seule couche de nuages : il en faut plusieurs | R114 | A4, T242 |
| D160 | 118 | ajout | Partage du PC avec une autre session par un forum commun : lire, écrire OCCUPE puis LIBRE | R115 | F11 |
| D161 | 119 | correction | En montant hors de l'atmosphère, le vaisseau sort de la caméra pendant une partie de l'ascension | R116 | D7, T243 |
| D162 | 120 | ajout | Le vaisseau doit avoir un mode VTOL complet, pas un simple stationnaire, et un mode vol à six axes | R117 | D7, T244 |
| D163 | 121 | correction | La traînée du vaisseau est mal placée ; les propulseurs doivent avoir un jet de plasma de combustion et de postcombustion, ou une lueur indicative | R118 | D10, T245 |
| D164 | 122 | ajout | Forum des agents : une demande en attente passe avant l'agent qui vient de finir ; il ne reprend pas le matériel tant que le demandeur n'a pas eu son tour | R119 | F11 |
| D165 | 123 | correction | Il pleut dans les grottes : la pluie ne doit pas traverser le sol ; et les grottes sont de nouveau trop éclairées, sans naturel | R120 | B12, B8, T255 |
| D166 | 124 | précision | Dans les grottes, un peu d'humidité est bienvenue selon la distance à la surface, ce qu'il y a dessus et la météo ; jamais de pluie directe, sauf rivière ou cascade souterraine | R121 | B12, B8, T256, T257 |
| D167 | 125 | question | Faut-il un système d'environnement souterrain, ou une autre technique ? | R122 | B12, B8, T256 |
| D168 | 126 | correction | Sous la pluie, les cheveux sont trop transparents : on voit la tête à travers | R123 | C14, G18, T259 |
| D169 | 127 | correction | Les textures ne sont pas photoréalistes : il faudra en changer beaucoup | R124 | A1, A9, T266, T267 |
| D170 | 127 | question | Comment est la vue cockpit du vaisseau ? (réponse : elle n'existe pas, seule la caméra extérieure est faite) | R126 | D16, T269 |
| D171 | 127 | ajout | En plus du texte à l'écran, un pointeur ou un rond autour de l'étoile, de la planète ou de la galaxie visée | R125 | E19, T268 |
| D172 | 127 | ajout | En vue cockpit : interface complète projetée en hologramme 3D, commandes complètes, boutons et manettes physiques | R126 | D16, E20, T269, T270, T271 |
| D173 | 128 | précision | Chercher des matières réalistes du côté de Megascans (Quixel) | R124 | A1, A9, T266 |
| D174 | 128 | correction | La traînée de chute des flocons de neige est bizarre | R127 | A7, G10, T272 |
| D175 | 129 | précision | Chercher aussi sur internet, ou fabriquer, des textures et matières ultra réalistes et très détaillées | R124 | A1, A9, T266, T267 |
| D176 | 130 | correction | Sous la pluie, un tronc posé dans la plaine ondule et se déforme comme s'il était sous l'eau | R128 | A7, B4, T273 |
| D177 | 131 | ajout | Plus de variété dans la faune : troupeaux terrestres, bancs marins, nuées aériennes selon les espèces, insectes ; le vivant existe dans tous les biomes | R129 | G12, G13, G14, T274 |
| D178 | 132 | méthode | Toute demande va dans la liste des choses à faire ; documentation à jour avec le code ; registre des décisions et des changements ; tout impact d'un système sur un autre est mesuré et corrigé sans nuire à la cohérence de la génération | R130 | F2, T275, DECISIONS.md |
| D179 | 133 | ajout | Étude « Échelle cosmique » ajoutée au projet : partie théorique pour gérer les grandes échelles ; avis demandé | R131 | G21, G25, T276 |
| D180 | 134 | méthode | Lire et évaluer chaque partie de l'étude ; garder tout ce qui sert sous Unreal 5.9 ; tester, valider ou réfuter ses théories ; optimiser les calculs pour qu'ils soient plus rapides, plus fiables et plus crédibles | R132 | G21, G25, T276, T277 |
| D181 | 135, 136 | méthode | L'étude « Échelle cosmique » a son propre dépôt sur le compte GitHub du titulaire. D'abord demandé public, puis : le laisser privé, y brancher le dossier local et récupérer ce qui y manquait | R133 | T276, K13 |
| D182 | 137, 138 | outils | Brancher Cargo by KitBash (serveur MCP `cargo`, extension dans Unreal 5.9 installée par le titulaire) | R134 | T283, K17 |
| D183 | 139 | ajout | Ajouter les commandes à la manette et au joystick ; préréglage pour la manette Xbox | R135 | E6, E14, T284, T285 |
| D184 | 140, 141 | règle | Confier les sous-tâches à des agents Sonnet 5.6 ; l'agent principal fait lui-même les gros morceaux | R136 | AGENTS.md |
| D185 | 142 | correction | Des sauts de caméra restent entre l’orbite et le sol, avec les véhicules, le ragdoll, les chutes | R137 | C12, A7, T286 |
| D186 | 142 | correction | Certaines couches de nuages ne sont pas en 3D | R138 | A4, T287 |
| D187 | 142 | correction | Nage : les mouvements des jambes sont saccadés | R139 | C16, T288 |
| D188 | 142 | ajout | Nage : ajouter la brasse, en plus du crawl | R139 | C16, T151 |
| D189 | 142 | correction | La tenue d’astronaute doit défiler avec les autres tenues | R140 | C13, T289 |
| D190 | 142 | ajout | Une vue cockpit pour les véhicules qui n’en ont pas | R141 | D17, T290 |
| D191 | 142 | ajout | Le vaisseau spatial doit pouvoir entrer dans l’eau | R142 | D18, T291 |
| D192 | 142 | correction | L’eau interagit trop peu avec les objets solides | R143 | G2, T292 |
| D193 | 142 | correction | Les rouleaux du bord de plage doivent être en 3D | R143 | A5, G7, T293 |
| D194 | 142 | ajout | Ajouter des cartes avec des points d’intérêt | R144 | E21, B7, T294 |
| D195 | 142 | correction | Entrer et sortir d’un véhicule : le personnage marche et s’anime de façon procédurale au lieu de glisser | R145 | D9, T060 |
| D196 | 142 | ajout | Une canne à pêche, un arc et une hache, pour pêcher, chasser et couper du bois | R146 | C17, T295, T296, T297 |
| D197 | 142 | ajout | Pouvoir faire du feu et sortir une lampe torche | R147 | C18, T298, T299 |
| D198 | 143 | méthode | Utiliser l’étude « Échelle cosmique » comme référence quand elle peut servir | R131 | G21, G25, T276, T277, T279 |
| D199 | 144 | correction | Mouvements des troupeaux pas réalistes : chaque espèce se comporte autrement ; outils de foule et de grands groupes d’Unreal ; groupes de l’individu à plusieurs centaines, économes en ressources | R148 | G27, T300, T301 |
| D200 | 145 | correction | En se déplaçant, on ne voit parfois plus la pluie ni la neige | R149 | G28, T302 |
| D201 | 145 | ajout | Plus de rafales de vent, des éclairs et des tempêtes, avec la foudre qui peut tomber au sol | R150 | G28, T303, T304, T281 |
| D202 | 145 | ajout | Des feuilles qui tombent, « etc. » : ce que le vent emporte | R151 | G28, B8, T305 |
| D203 | 146 | ajout | Un parachute que l’on déploie et range à volonté, même en pleine chute | R152 | C19, T306 |
| D204 | 147 | méthode | Chercher sur internet comment se gèrent les groupes, nuées, troupeaux, hordes et bancs d’animaux, et s’en servir | R148 | G27, T300, `docs/specs/faune.md` |
| D205 | 148 | ajout | Mer : rouleaux de plage toujours vers la rive, l’eau qui redescend n’en forme pas ; vagues du large beaucoup plus grandes, rouleaux géants possibles ; vagues scélérates selon courants, relief du fond et fosses abyssales ; plus rares, raz de marée et tsunamis, certains atteignant la côte et pénétrant dans les terres | R153, R154, R155 | G29, G7, A5, T314, T315, T316 |
| D206 | 149 | correction, règle | Toutes les couches de nuages sont volumétriques ; les nuages plats sont interdits, ils cassent le réalisme en vol et en entrée atmosphérique | R156 | A4, T313 |
| D207 | 150 | correction | L’enneigement du personnage et de certains véhicules n’est pas stable quand le personnage ou la caméra bouge ; vérifier partout | R157 | G18, G17, T317 |
| D208 | 151 | correction, pour plus tard | Génération des planètes et des biomes sans couture : ni changement de niveau de détail, ni imposteur, ni chargement visible ; s’appuyer sur l’étude des échelles (vitesse et niveaux de détail), aussi pour gagner en performances et en crédibilité | R158 | B10, A7, T318 à T321 |
| D209 | 152 | ajout, pour plus tard | Ce système de transitions servira aussi de base aux structures artificielles : maisons, villages, villes, mégapoles | R159 | B7, B10, T322 |
| D210 | 154 | ajout | Un menu principal, un menu de pause et un menu des options ; les pages des commandes, du monde et des graphismes sont séparées | R160 | E22, T323 |
| D211 | 153 | question | Ces demandes sont-elles bien dans la liste des tâches ? Réponse : oui, D208 et D209, tâches T318 à T322 | R39 | T318, T322 |
| D212 | 155 | changement | Le projet s’appelle UnrealMCPTest, plus CodexMCPTest | R161 | F4, T324 |
| D213 | 155 | demande | Mettre à jour la branche publique comme la dernière fois | R162 | F5, F7, T325 |
| D214 | 156 | question, ajout | Technologies d’image récentes de NVIDIA, Intel et AMD (agrandissement par IA, génération d’images) ; menu pour choisir la carte graphique, la suivre et régler ces options | R163 | E24, T327, T328, T329 |
| D215 | 157 | ajout | Menus et pages d’options cohérents, avec un cadre et un bandeau qui rendent la navigation claire ; tous les réglages présents et pris en compte ; redémarrage annoncé, proposé et fait si accepté | R164 | E23, T326 |
| D216 | 158 | ajout | Gérer aussi plusieurs écrans | R165 | E25, T326, T330 |
| D217 | 159 | correction | Le README mérite une mise à jour | R166 | F4, T331 |
| D218 | 160 | question | Que répondre à la fenêtre « CodexMCPTestEditor.target does not exist » ? Réponse : non ; un fichier de cache gardait l’ancien nom, il est supprimé | R161 | F4, T324 |
