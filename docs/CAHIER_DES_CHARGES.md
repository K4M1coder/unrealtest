# Planète explorable — cahier des charges

Prototype Unreal Engine 5.9 d'une planète procédurale réaliste, explorable à pied, en véhicule et en apesanteur.
Ce document dit **quoi** construire. Le **suivi** est dans [TASKS.md](TASKS.md) (travail) et
[CRITERIA.md](CRITERIA.md) (succès) ; le journal est dans [PROGRESS.md](PROGRESS.md).

## 1. Demandes

| N° | Demande | Traduite en |
|---|---|---|
| R1 | Plugins et skills Anthropic pour Unreal et Unity (Unity désactivé ensuite) | T001 |
| R2 | Prendre le contrôle d'Unreal (MCP et terminal) et terminer la planète explorable | tout le projet |
| R3 | Planète procédurale réaliste, état de l'art, visuel riche et performant | A, B, E |
| R4 | Nanite, Lumen, Niagara, PCG, MetaHuman et plugins utiles | E7, A2 |
| R5 | Explorer à pied et en véhicules terrestre, marin, volant, hybride | D |
| R6 | Marcher, courir, grimper, sauter, nager, s'accroupir, glisser en courant | C |
| R7 | Animations et transitions procédurales, ragdoll | C7-C12 |
| R8 | HUD simple et minimaliste | E1 |
| R9 | Un seul système de déplacement | C1 |
| R10 | Sous-agents Haiku permis pour les petites tâches répétitives | méthode |
| R11 | Trace écrite des progrès, cadre commun pour reprendre après interruption | T002 |
| R12 | Qualité graphique comme Unrecord | A |
| R13 | Environnements riches comme The Forest, GTA 6, Star Citizen « Genesis » | B |
| R14 | Déplacements à la Apex, plus escalade, nage sous-marine et EVA en orbite | C3-C10 |
| R15 | Critères de succès listés et suivis tout au long du prototype | CRITERIA.md |
| R16 | Document complet, listes de fonctionnalités et de tâches, suivi systématique | ce document |
| R17 | Spec, domain et test-driven, KISS, DRY, SMART, sécurité, performance, changelog, README, SemVer, une branche par agent, rebase et fusion | F, [INGENIERIE.md](INGENIERIE.md) |
| R18 | Niveaux de détail de l’orbite au grain de sable mouillé et au brin d’herbe dans le vent ; calculer le nécessaire, décharger le reste | A8, B10, E8, [spec](specs/niveaux-de-detail.md) |
| R19 | Commandes QWERTY et AZERTY, disposition détectée automatiquement | E9 |
| R20 | Véhicules terrestres qui dérapent au frein à main | D8 |
| R21 | Le personnage s’installe et reste visible à l’intérieur du véhicule qu’il pilote | D9 |
| R22 | Parc de véhicules finis avec intérieur : vélo, moto, voiture, course, buggy, hélicoptère, avion, vaisseau, bateau, sous-marin | D10 |
| R23 | Océan dynamique : vagues, écume, reflets, lumière changeante ; l’eau réagit au personnage, aux objets et au vent | G1, G2 |
| R24 | Rivières, océans, cascades, grottes, falaises, déserts et milieux variés | B11, B12, B13 |
| R25 | Kits KitBash3D (Cargo, abonnement) et kits « game ready » Unreal pour des systèmes efficaces et des véhicules de qualité | A9 |
| R26 | Traces dans la neige | G3 |
| R27 | Végétation qui bouge avec le vent et au passage du joueur | B5, G4 |
| R28 | Dégâts : plantes fauchées par les véhicules, arbres abîmés, rochers et falaises destructibles | G5, G6 |
| R29 | Plus de vêtements et d’accessoires sur le personnage | C13 |
| R30 | Aucun asset sous le standard visé, sauf s’il peut être mis à niveau facilement ; choix validé par agents explorateurs et critiques avec images comparées | A9, F7 |
| R31 | Cheveux longs avec inertie, déformés par les mouvements, les collisions et le vent | C14 |
| R32 | Le même vent agit sur les cheveux, la végétation et les tissus | G4, C15 |
| R33 | Herbe en très grande quantité, réaliste, sans perte de performance | B14 |
| R34 | Les courants marins pilotent la houle au large, les vagues de rivage et l’écume (océans et rivières) | G7 |
| R35 | Eau transparente, plus ou moins trouble selon la profondeur, le courant et les mouvements | G8 |
| R36 | Trouver les coûts avec les données de profilage d’Unreal (images, scripts, Blueprints) | E10 |
| R37 | Étudier la démo de terrain procédural d’Unity (forêt dense, rochers) et les tutoriels (transcriptions, docs) ; se créer des compétences au besoin | B15, F8 |
| R38 | Installer les extensions utiles du marketplace Anthropic (jeu, Unreal, automatisation, agents) | F9 |
| R39 | Plusieurs agents en parallèle sans se gêner ; reprise d’un agent arrêté (panne, crédits épuisés) | F10 |
| R40 | Cadre de travail indépendant du modèle et de l’outil (Anthropic, OpenAI, Google, Qwen) | F11 |
| R41 | Herbe de hauteur variable : par endroits rase, pas plus haute que la chaussure | B14 |
| R42 | Biomes : désert, marécage, savane, plaines, hauts plateaux, forêt tropicale, forêt continentale, forêt de montagne, glaciers, pics rocheux, océan, fosses marines, volcanique | G9 |
| R43 | Gestion du climat : soleil, pluie, brouillard, température et neige | G10 |
| R44 | Végétation sous-marine | G11 |
| R45 | Animaux sous-marins, terrestres et volants, des insectes aux mastodontes, espèces et répartitions vraisemblables selon les biomes | G12, G13, G14 |
| R46 | Chercher les plugins et contenus existants à ajouter au projet ou dont s’inspirer | F8 |
| R47 | Tests de déplacement et d’interaction par clavier et souris simulés selon une ligne de temps, avec métriques, reproductibles ; outils cinématiques d’Unreal pour les prises de vue | F12 |
| R48 | Audit complet : liste intégrale des fonctionnalités et des dépendances, évaluation de chacune face à l’état de l’art, spec des corrections ; délégation à Codex et Claude par ACP | F8, E15 |
| R49 | L’eau et la neige agissent sur le sol, la végétation, les animaux, les personnes et tout objet exposé, avec des états distincts : desséché, sec, légèrement humide, très humide, mouillé, trempé, détrempé, noyé | G15, G16, G17, G18 |
| R50 | L’eau est plus ou moins trouble selon la profondeur et le lieu : verdâtre ou boueuse dans les marais, les cours d’eau et les lacs | G19 |
| R51 | La planète peut être plus grande si nécessaire pour faire tenir tous les biomes et la variété des reliefs | G20 |
| R52 | Une lune et tout un système solaire à explorer, avec tous les types de planètes connus, générés de façon procédurale (PCG) | G21, G22 |
| R53 | Menu de lancement avec graine et contrôles réglables ; la graine pilote la génération procédurale, pour des essais fiables | E11, E12, E14 |
| R54 | Le HUD donne aussi : humidité, température, vecteur de déplacement, direction et force du vent, de la pluie, de la neige et des courants, luminosité | E13 |
| R55 | Planètes en orbite et en rotation, satellites autour des planètes ; joueur et véhicules se déplacent relativement à l’étoile ou au corps dont ils occupent la zone, dans l’atmosphère, au sol et sous terre | G23 |
| R56 | Traînées de feu à l’entrée atmosphérique quand la vitesse et la densité sont assez élevées | G24 |
| R57 | Usine agentique construite par étapes avec le jeu pour banc d’essai : preuves et réservations rattachées à une tâche et une révision, reprise, relais entre agents, revue indépendante, épreuves provoquées (`docs/FABRIQUE.md`) | F13, F17, F18 |
| R58 | Étoiles, planètes et satellites à 1 % de leur taille réelle, distances à l’étoile réduites d’autant ; distances entre étoiles et taille des galaxies très raccourcies | D11, G25 |
| R59 | Cartes 3D simulées rapidement à des échelles en puissances de dix (niveaux de détail de la définition) ; évaluer FastNoise2 et mieux | D12 |
| R60 | Origine flottante, par sauts ou continue, contre les grandes distances, la précision des calculs et les grands objets | D13 |
| R61 | Framework exportable : installe Spec Kit dans un projet existant, le rétro-ingénie en entier, termine son implémentation puis y ajoute des nouveautés par de nouvelles specs ; sert aussi à démarrer un projet (`docs/specs/usine-retro-ingenierie.md`) | F14, F15, F19 |
| R62 | Toutes les demandes du titulaire, ajouts et corrections, restent listées et rattachées à une tâche (`docs/DEMANDES.md`) | F16 |
| R63 | Nage réaliste et procédurale, au même standard que les déplacements à terre : posture, battements, bras, transitions, réponse à la vitesse, à la direction, à la houle et au courant | C16 |
| R64 | Au repos dans l’eau, la mer arrive aux omoplates et les bras sont à la surface | C7 |
| R65 | La pluie, le froid et la neige ne blanchissent pas la peau du crâne sous les cheveux | G18 |
| R66 | L’usine est multi-agent, multi-fournisseur et complètement autonome : elle enchaîne spécification, réalisation, relecture et correction sans intervention, dans des limites fixées à l’avance | F20, F18 |
| R67 | L’usine impose et contrôle dans les projets traités : DDD, SDD, TDD, SOLID, KISS, DRY, objectifs SMART, cycle PDCA | F21 |
| R68 | L’usine tient le flux Git : une branche et un `git worktree` par agent, rebase et fusion, Keep a Changelog, version sémantique | F22, F3, F4 |
| R69 | Animations nautiques : sources étudiées et comparées, clips retenus récupérés puis intégrés à l’animation procédurale du Game Animation Sample (`docs/veille/animations-nautiques.md`) | C16, A9, F7 |
| R70 | L’usine ne copie aux agents que les fichiers désignés ; un agent évalue les cas qui remontent et demande à l’utilisateur les exceptions (`docs/specs/usine-fichiers-designes.md`) | F5, F19 |
| R71 | Les agents gèrent leurs secrets dans un coffre 1Password dédié, par un compte de service (`docs/procedures/secrets-1password.md`) | F5, F11 |
| R72 | Publier le projet sur K4M1coder/unrealtest avec les sources et contenus redistribuables, sans secrets | F5, F7 |
| R73 | Conserver la chronologie des commits dans la publication filtrée, sans exposer de données personnelles | F5, F11 |
| R74 | Rattacher les branches locales à la racine de public/main sans publication et préserver les copies de travail | F3, F10 |
| R75 | Aucune jonction ni artefact visible sur la mer : surface vue de dessous, et océan vu d'avion en traversant la planète (raccords, bandes noires, ombres, reflets) | A5, A7 |
| R76 | La partie immergée ne porte aucun effet d'eau ni de neige. Ce qui est mouillé sèche avec le temps en repassant par les mêmes états, jusqu'au niveau que l'apport d'eau entretient (détrempé sous la seule bruine : redescend à humide). Valable pour sols, végétaux, rochers, objets, relief et personnage, qui finissent tous couverts de neige, jamais sous l'eau | G15, G16, G17, G18 |
| R77 | La neige s'accumule progressivement sur le décor, les objets et le personnage, par stades comparables à des photos de référence (saupoudrage, plaques, couverture, épaisseur), recherchées puis reproduites en jeu | G15, G17, G18 |
| R78 | La surface des océans, rivières et lacs garde du relief visible (pas de miroir lisse) ; les ombres sur l'eau restent discrètes | A5, A7 |
| R79 | La nage emploie de bonnes animations (dont celles de la bibliothèque du titulaire), crawl compris ; aucune animation de nage ne disparaît | C8, C16 |
| R80 | Vagues en rouleaux au bord de mer, dont la taille et la forme dépendent du relief et de la taille du plan d'eau | A5, G7 |
| R81 | Houle la plus forte en haute mer et au-dessus des abysses | A5, G7 |
| R82 | Des cascades existent et se trouvent facilement | B11 |
| R83 | Planète de 200 km de diamètre (remplace les 64 km de rayon de R58 pour la planète de départ) | D11, G20 |
| R84 | La planète est entièrement paramétrique : rayon, hauteur maximale, profondeur maximale et épaisseur de l'atmosphère se choisissent, et le relief, l'eau, la végétation et l'atmosphère en découlent à l'échelle réelle, sans étirement | B1, D11, G20 |
| R85 | Des voyages rapides, le joueur devant à terme pouvoir visiter l'univers | D11, G25 |
| R86 | Les agents travaillent à tour de rôle, un seul à la fois, chacun sur son périmètre | F11 |
| R87 | En cas d’arbitrage, les images par seconde sont sacrifiées avant la distance d’affichage et la qualité visuelle | E3 |
| R88 | Hydrographie procédurale : des rivières partent des sommets vers les océans, avec calcul des pentes et érosion ; lacs et cascades en découlent | B1, B11 |
| R89 | Chaque véhicule a les effets de particules et le comportement qui lui correspondent (pas de bulles de jet-ski hors de l'eau) | D1, D2, D3, D4 |
| R90 | La voiture de sport démarre normalement | D1 |
| R91 | L'effet d'entrée atmosphérique est physiquement juste et épouse la forme de l'objet, dans le sens de la pénétration | D7 |
| R92 | Le jeu passe sur Unreal Engine 5.9 ; le serveur MCP, la connexion à Anthropic et les extensions d'IA expérimentales de 5.9 sont configurés et activés | F1, T183 |
| R93 | La planète de 3 km est abandonnée : tout se fait sur une planète de 100 km de rayon ou plus, réglable et prête pour de grandes planètes | G20, D6, D13 |
| R94 | Avancer par lots : chaque lot fixe le niveau à atteindre par fonction avant de passer à la suivante ; pas de détail au-delà du niveau du lot (`docs/LOTS.md`) | F1, F6 |
| R95 | L'assistant IA d'Unreal reçoit les consignes du projet et utilise les technologies de 5.9 (outils IA, MetaHuman, procédural, animation, Nanite, Lumen, Niagara, graphes), avec le modèle adapté à chaque tâche | E7, F9 |
| R96 | Les agents coopèrent sans intervention du titulaire. Essai du 18/12 : l'assistant d'Unreal ne peut ni compiler depuis l'éditeur ni être relancé sans le titulaire ; il n'est donc plus utilisé ; l'agent principal et ses agents travaillent depuis le terminal et utilisent eux-mêmes les outils MCP de l'éditeur | F10, F22 |
| R97 | Les protocoles suivent les pratiques d'Unreal 5.9 pour agents : `-AgentMode`, bornes de temps, fichier de résultat, résumé de journal, un port MCP par éditeur, outils MCP de test, débogage, profilage et capture, skills ; but : moins de complexité et de jetons (`docs/UE59_PRATIQUES.md`) | F2, F8, F12 |
| R98 | Mettre à jour la documentation active pour Unreal 5.9 et signaler les documents historiques ou les validations restant à refaire | F1, F6 |
| R99 | Vol : le chargement du terrain ne se voit pas, même en avion (pas de trou ni de saut de niveau de détail) ; l'avion fait loopings et tonneaux et a un burst de vitesse ; les nuages sont plus hauts et à plusieurs hauteurs | B9, C12, D3 |
| R100 | Véhicules : vérifier la maniabilité, les déplacements et le comportement de chacun ; chaque véhicule a ses propres caractéristiques, ses modes de fonctionnement et ses parties mobiles | D14, D9, D10 |
| R101 | À haute vitesse, en avion, l'affichage reste stable : pas de carrés de terrain qui clignotent, d'avion qui revient en arrière, de planète qui tremble ni de nuages qui se déplacent d'un coup | E16 |
| R102 | Les biomes actuels sont ceux d'une planète rocheuse de type terrestre : en faire des déclinaisons pour les lunes, les autres planètes du système local et celles des autres systèmes et galaxies, quand tous les composants seront assez mûrs (génération et environnements procéduraux, véhicules, MetaHumans, déplacements, animations, étoiles, astéroïdes, anneaux, ceintures, nuages, interactions, faune, flore, simulation, rendu photoréaliste) | G26 |
| R103 | Les images par seconde s’affichent à l’écran ; une touche et un réglage du menu les masquent ou les réaffichent, et le choix est conservé | E17 |
| R104 | La synchronisation verticale s’active et se désactive ; désactivée, rien ne limite les images par seconde | E18 |
| R105 | Tous les véhicules (avion d’abord) touchent la végétation : frottement des cimes qui ralentit et peut déséquilibrer selon l’épaisseur et le nombre d’arbres, petits arbres abattus, écrasement si le tronc est trop gros ou le bois trop dense ; pour décoller et atterrir, une bande dégagée suffisamment longue, sans excès. Pour un jalon ultérieur (après L4) | D15 |
| R106 | Installer PresentMon et l’intégrer aux outils requis pour diagnostiquer la présentation des images sous Windows | E18 |
| R107 | La planète de 3 km est supprimée et ne sert plus, même en essai ; la cible : des planètes et des lunes crédibles par leur taille et leur environnement, avec un rendu photoréaliste | G20, G26, A1, A2 |
| R108 | La documentation est mise à jour en même temps que le code, dans le même commit | F1 |
| R109 | Les specs et les règles sont mises à jour à chaque demande du titulaire | F1 |
| R110 | Les animaux avancent tête devant, à toutes les tailles de planète | G12, G13, G14 |
| R111 | Une rivière coule au fond d'une vallée à sa mesure, rives en pente douce et naturelles, courant visible et ressenti vers l'aval | B11 |
| R112 | Tout arbre réagit au vent et peut être abattu, quelle que soit son espèce | B5, D15 |
| R113 | L'océan vu en altitude ne montre ni tache, ni motif répété, ni jonction | A5 |
| R114 | Le ciel a plusieurs couches de nuages, bas, moyens et hauts, selon la météo | A4 |
| R130 | Chaque demande a sa tâche. Les décisions sont tenues dans `docs/DECISIONS.md`, les changements dans `CHANGELOG.md`. Avant de déposer, les systèmes touchés et ceux qu'ils alimentent (`impact.py`) sont vérifiés, avant et après, et toute régression est corrigée à sa cause, dans la règle commune et non par une exception locale | F2 |
| R131 | L’étude `docs/Echelle_cosmique_UE5_v23` sert de référence théorique pour les grandes échelles. Une valeur n’entre dans le jeu qu’après mesure ; les écarts sont tenus dans `docs/specs/echelle-cosmique.md`. Avant de fixer une taille, une distance, une épaisseur ou une durée, regarder ce qu'elle en dit. | G21, G25 |
| R132 | Chaque section de l'étude reçoit un verdict écrit (reprise, à tester, réfutée, écartée) avec sa raison. Une théorie calculable a un essai qui la valide ou la réfute, sous Unreal 5.9 ; un calcul repris est comparé à l'actuel en temps, en précision et en rendu | G21, G25 |
| R133 | L’étude « Échelle cosmique » vit dans son propre dépôt Git, privé. Le dépôt du jeu l’ignore : aucun de ses fichiers n’y est ajouté. Elle ne devient publique que sur demande du titulaire | G21, G25 |
| R134 | Cargo by KitBash est une source de modèles et de matières. Avant tout import : licence lue et notée dans `docs/ASSETS.md`, usage local tant que la redistribution n’est pas permise ; un modèle importé suit les règles du projet (échelle réelle, collision, coût mesuré) | G21, D16 |
| R135 | Tout se joue à la manette, préréglée pour la manette Xbox dans chaque situation (à pied, nage, voiture, avion, vaisseau, orbite, menu) ; les joysticks, manettes des gaz, palonniers et volants sont reconnus au branchement, avec un préréglage de vol, et chaque axe et bouton se réassigne dans le menu | E6, E14 |
| R136 | Les sous-tâches vont à des agents Sonnet (5.6 si possible) ; l'agent principal garde les gros morceaux : code, vérifications en jeu, décisions | AGENTS.md |
| R137 | Aucun passage d’un état à l’autre ne fait sauter ni couper la caméra : orbite, sol, véhicules, ragdoll, chutes. Le saut se mesure image par image | C12, A7 |
| R138 | Chaque couche de nuages a un volume, du sol comme en vol ; aucune nappe plate visible | A4 |
| R139 | La nage a un crawl et une brasse, choisis selon l’allure, avec des jambes au mouvement continu | C16 |
| R140 | Toutes les tenues, celle d’astronaute comprise, défilent avec la même touche | C13 |
| R141 | Chaque véhicule a une vue du pilote avec un intérieur modélisé et des commandes qui bougent | D17 |
| R142 | Le vaisseau passe de l’air à l’eau et de l’eau à l’air en pilotage continu | D18 |
| R143 | L’eau répond aux objets solides (écume, vagues brisées, ruissellement) et les rouleaux de plage ont un vrai volume | G2, A5, G7 |
| R144 | Une carte consultable en jeu montre la position et les points d’intérêt | E21, B7 |
| R145 | Monter et descendre d’un véhicule se fait par des pas et des gestes calculés jusqu’à la portière ou au siège, sans glissement | D9 |
| R146 | Hache, arc et canne à pêche se tiennent en main et servent à couper du bois, chasser et pêcher | C17 |
| R147 | On peut allumer un feu et sortir une lampe torche | C18 |
| R148 | Les animaux sont simulés avec l’outil de foule du moteur (Mass) : conduite propre à chaque espèce, réactions aux voisins, au joueur et aux prédateurs, groupes d’un à plusieurs centaines d’individus, calcul réduit avec la distance | G27 |
| R149 | La pluie et la neige restent visibles à toute allure, à pied comme en véhicule | G28 |
| R150 | Le vent a des rafales ; des orages et des tempêtes passent, avec éclairs, tonnerre retardé par la distance et foudre qui frappe le sol ; trois éclairs par seconde au plus | G28 |
| R151 | Des feuilles tombent des arbres et le vent les emporte, plus nombreuses en rafale | G28, B8 |
| R152 | Un parachute se déploie et se range à tout moment, même en pleine chute : freinage progressif, pilotage, effet du vent, atterrissage debout ; il ne sert à rien sans air | C19 |
| R153 | Au bord de l’eau, les rouleaux vont toujours vers la rive ; l’eau qui redescend la plage est une nappe mince, sans rouleau | G7, A5 |
| R154 | Les vagues du large sont beaucoup plus grandes que celles des côtes et peuvent déferler en rouleaux géants ; des vagues scélérates naissent là où les courants, le relief du fond et les fosses abyssales s’y prêtent | G29, A5 |
| R155 | Rarement, des conditions précises déclenchent un raz de marée ou un tsunami ; certains atteignent la côte et inondent une partie des terres | G29 |
| R156 | Toute couche de nuages est un volume, à toute distance et de toute altitude, vol et entrée atmosphérique compris ; aucune nappe plate | A4 |
| R157 | Neige et eau posées sur un corps, un engin, une plante ou un rocher y restent attachées : elles ne glissent, ne clignotent ni ne sautent quand il bouge ou que la caméra bouge | G17, G18 |
| R158 | De l’orbite au sol et à toute vitesse, aucun changement de finesse, imposteur, frontière de biome ni chargement ne se remarque ; chaque passage est un fondu continu, préparé d’avance | B10, A7, E4, E16 |
| R159 | Les transitions sans couture valent aussi pour les constructions, de la maison à la mégapole, tirées de la graine : lueurs et trame depuis l’orbite, quartiers en vol, rues et bâtiments au sol | B7, B10 |
| R160 | Le jeu a un menu principal, un menu de pause qui arrête le jeu, et un menu des options dont les commandes, le monde et les graphismes ont chacun leur page ; tout se parcourt à la souris, au clavier et à la manette | E22, E11, E14 |
| R161 | Le projet, son module et ses exécutables portent le nom `UnrealMCPTest` ; les ressources enregistrées sous l’ancien nom s’ouvrent encore | F4 |
| R162 | La branche publique `main` de K4M1coder/unrealtest est mise à jour à la demande du titulaire, par la copie filtrée : sources, documentation et ressources fabriquées par le projet, sans contenu sous licence ni secret | F5, F7 |
| R163 | Le joueur choisit l’agrandissement d’image, la génération d’images et la latence réduite parmi ce que sa carte sait faire, choisit la carte graphique et peut suivre sa charge ; les objectifs de temps par image se mesurent sans génération d’images | E24, E11 |
| R164 | Menu principal, pause et options ont un même cadre, un bandeau d’onglets et une aide ; aucun réglage du jeu n’en est absent ; un réglage qui demande un redémarrage le dit et relance le jeu si le joueur accepte | E23, E22 |
| R165 | Le jeu gère plusieurs écrans : choix de l’écran, image étendue sur plusieurs, menus et informations sur l’écran central | E25 |
| R166 | Le README présente le jeu tel qu’il est : images récentes, contenu, état, lancement, commandes ; il change avec ce qu’il décrit | F4 |
| R129 | Le vivant est présent et varié dans tous les biomes, sur terre, dans l'eau et dans l'air : chaque espèce vit selon sa nature (troupeau, banc, nuée, couple ou solitaire) et se déplace comme telle ; des insectes partout où le climat le permet | G12, G13, G14 |
| R128 | Le bois ne frémit jamais comme une feuille : troncs, écorces et souches gardent leur forme sous le vent et la pluie ; un arbre debout se balance d'un bloc, un tronc couché ne bouge pas | A7, B4 |
| R127 | Les flocons tombent lentement et suivent le vent sans filer ni laisser de traînée, quelle que soit la durée de la partie | A7, G10 |
| R126 | Le vaisseau se pilote depuis une vue cockpit : intérieur modélisé, instruments de vol, de navigation et de propulsion projetés en hologramme 3D dans la cabine (pas à plat sur l'écran), manche, manette des gaz, palonnier et boutons physiques qui bougent avec les commandes et agissent quand on les actionne | D16, E20 |
| R125 | L'astre visé (étoile, planète, lune, galaxie) est entouré à l'écran, avec son nom à côté du cercle | E19 |
| R124 | Les matières sont photoréalistes et très détaillées : photographies de matières réelles à leur taille réelle, relief compris. Sources : Megascans déjà sur la machine (non diffusables seuls), bibliothèques CC0 d'internet, ou fabrication ; source et licence de chacune dans `docs/ASSETS.md` | A1, A9 |
| R123 | Mouillés, les cheveux restent aussi opaques qu'au sec : le film d'eau ou de neige posé sur la peau et les vêtements ne se voit jamais à travers eux, et rien de transparent derrière la tête (poussière, neige soufflée, fumée) ne les efface | C14, G18 |
| R122 | Une seule description du milieu souterrain (jour, épaisseur de roche, humidité, température, vent), lue par tous les systèmes ; pas de simulation de volumes. Spec : `docs/specs/sous-terre.md` | B12, B8 |
| R121 | L'humidité d'une grotte vient de l'épaisseur de roche au-dessus, de ce que porte la surface (terrain sec ou humide, rivière, lac, neige) et de la météo récente, avec retard : roche luisante, suintements, gouttes isolées. L'eau qui coule ne s'y trouve que par une rivière ou une cascade souterraine | B12, B8 |
| R120 | Ce qui tombe du ciel (pluie, neige) s'arrête au premier obstacle : sol, roche, toit. Une grotte reste sombre : jour seulement près de l'entrée, puis de faibles lueurs vivantes, bleu-vert, qui n'éclairent que leur voisinage | B12, B8 |
| R119 | Sur un PC partagé, chacun son tour : celui qui a fini ne reprend pas la carte graphique, le processeur ou la mémoire pour une charge lourde tant qu'une demande d'un autre agent n'a pas été servie, puis libérée | F11 |
| R118 | Les propulseurs du vaisseau montrent ce qu'ils font : jet de plasma à la sortie des nacelles, dans l'axe de poussée, long selon la poussée, plus long et plus vif en postcombustion, simple lueur au ralenti ; la traînée part de ces sorties | D10 |
| R117 | Le vaisseau a deux modes : VTOL (décollage et atterrissage verticaux, stationnaire tenu, translation dans toutes les directions, transition vers le vol) et vol à six axes (tangage, lacet, roulis, poussée avant-arrière, latérale et verticale), dans l'air comme dans l'espace | D7 |
| R116 | Le véhicule piloté reste entièrement dans l'image à toutes les vitesses et altitudes, transition vers l'espace comprise | D7 |
| R115 | Sur un PC partagé, toute charge lourde s'annonce au forum des agents avant de commencer, et sa fin aussi | F11 |

Toute nouvelle demande reçoit un numéro ici, puis des critères et des tâches.

## 2. Vision

Le joueur arrive sur une planète vivante (100 km de rayon par défaut ou plus, réglable, R93 remplaçant la cible de R58), dans un système solaire (R52). Il la traverse à pied avec des mouvements rapides et fluides,
grimpe les falaises, plonge dans l'océan, prend un véhicule, décolle, sort de l'atmosphère, flotte en EVA
puis redescend, sans écran de chargement.

## 3. Cadre réaliste

- Les références (Unrecord, GTA 6, Star Citizen) sont des productions de grandes équipes. Le prototype vise
  leur direction : le succès se juge sur les critères mesurables, pas sur une parité.
- Unrecord montre des décors compacts et très travaillés (photogrammétrie, caméra « réelle »). Sur une planète
  entière, ce niveau se vise d'abord près du joueur.
- Les contenus viennent de ce que le projet possède (MWBroadleafForest, NordicForest, Meadow, Brushify, GASP,
  modèle Véhicule d'Epic). Bateau, avion, combinaison et animations de nage ou d'escalade sont à produire.
- Machine : Windows 11, Intel Arc Pro B60, 32 Go de RAM. Cible proposée (ajustable) : 60 images/s en 1080p.

## 4. Fonctionnalités

### 4.1 Planète
- Sphère cubique à niveaux de détail, rayon de 100 km par défaut (réglable jusqu’à 10 000 km, R93), générée à partir d'une graine (touche N : nouvelle planète).
- Relief à montagnes, falaises en terrasses, plaines, plages et fonds marins ; océan.
- Biomes : les quatorze du critère G9 (R42), avec climat et météo (R43).
- La planète tourne sous le joueur : la verticale reste l'axe Z, la gravité et les animations sont standards.

### 4.2 Environnements
- Végétation en trois strates, rochers, troncs, fleurs, instanciés et déterministes.
- Vent, sons par biome, particules d'ambiance, points d'intérêt (PCG), fonds marins, horizon lointain.

### 4.3 Rendu
- Nanite, Lumen, ombres virtuelles, ciel physique, nuages volumétriques, exposition et étalonnage réalistes,
  matériaux PBR multi-échelle, eau, rendu sous-marin.

### 4.4 Déplacements (CharacterMovement + `SandboxCharacter_CMC`)

| État | Contenu |
|---|---|
| Au sol | marche, course, sprint, accroupi, saut, franchissement, rétablissement |
| Style Apex | glissade à élan et en pente, slide-hop, contrôle aérien, rebond mural |
| Paroi | escalade, lâcher, rétablissement au sommet |
| Eau | nage en surface, plongée 3D, remontée, souffle |
| Espace | EVA : apesanteur, propulsion 6 axes, rentrée et atterrissage |
| Corps | ragdoll et relevé |

### 4.5 Véhicules
- Aujourd’hui : deux voitures Chaos, un bateau, un avion et un hybride provisoires.
- Visé (R22) : le parc du § 4.7.

### 4.6 Interface
- HUD : vitesse, altitude, action contextuelle, oxygène et propulsion quand utiles. Aide (H), vue orbite (O).

### 4.7 Monde vivant et parc de véhicules (R19 à R30)

| Domaine | Contenu |
|---|---|
| Commandes | QWERTY et AZERTY détectés par la position physique des touches |
| Véhicules | vélo, moto, voiture, voiture de course, buggy, hélicoptère, avion, vaisseau, bateau, sous-marin ; intérieur, conducteur visible, dérapage au frein à main |
| Eau | vagues, écume, reflets ; sillages et éclaboussures ; vent ; rivières, lacs, cascades |
| Relief | grottes, falaises, déserts, canyons |
| Interaction | traces dans la neige, végétation écartée ou fauchée, arbres abîmés, rochers et falaises destructibles |
| Personnage | tenues et accessoires |

**Règle d’admission des assets** : un asset n’entre dans le projet que s’il atteint le standard visé
(PBR, proportions réalistes, LOD ou Nanite, intérieur pour un véhicule piloté) ou s’il est certain qu’on peut
le mettre à niveau facilement. Il est consigné (source, licence, capture de contrôle).

## 5. Hors périmètre (tant qu'il n'est pas demandé)

Multijoueur, combat, ennemis, inventaire, artisanat, missions.

## 6. Risques

| Risque | Effet | Parade |
|---|---|---|
| Parité AAA impossible | attentes déçues | critères mesurables, priorité au proche du joueur |
| Forêt dense sur l'Arc B60 | sous 60 images/s | Nanite, rayons par strate, mesures tôt (T037) |
| 32 Go de RAM | compilation tuée si l'éditeur est ouvert | compiler éditeur fermé |
| Animations générées | mouvements raides | itérer, ou importer des animations dédiées si fournies |
| Rotation de la planète | à-coups physiques ou de lumière | vérifier le recentrage tôt (T011) |

## 7. Ordre de réalisation

M1 voir et parcourir la planète → M2 déplacements → M3 véhicules, orbite, EVA → M4 richesse →
M5 rendu → M6 performance et finition. La performance se mesure dès que M1 est jouable.

## 8. Terminé quand

Tous les critères de [CRITERIA.md](CRITERIA.md) sont à 2 au moins, avec preuve, et `tasks.py check` passe.

## 9. Méthode de suivi

1. Source unique : `docs/tracking.json`. `TASKS.md` et `CRITERIA.md` sont générés.
2. `python Scripts/agent/tasks.py next` pour choisir ; `start` avant de travailler.
3. `done` exige une preuve ; `score` exige une preuve à partir de 2.
4. Après chaque étape : entrée au journal et mise à jour de « Reprendre ici ».
5. Les sous-agents rapportent ; l'agent principal consigne.
