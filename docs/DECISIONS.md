# Registre des décisions (R130)

Une ligne par choix qui engage la suite : ce qui a été décidé, pourquoi, ce que cela touche. Ce que le joueur voit changer est dans
[CHANGELOG.md](../CHANGELOG.md), le déroulé dans [PROGRESS.md](PROGRESS.md), les demandes dans [DEMANDES.md](DEMANDES.md).

- Une décision ne s'efface pas : une nouvelle ligne la remplace et la cite.
- **Qui** : `titulaire` (demandé ou tranché) ou `agent` (choix technique, le titulaire peut le renverser).
- Les décisions d'avant le 25 décembre sont reprises des documents existants, sans prétendre à l'exhaustivité.

| N° | Date | Qui | Décision | Raison | Touche | Source |
|---|---|---|---|---|---|---|
| K1 | 2026-12-12 | titulaire | Un seul système de déplacement (CharacterMovementComponent) | Pas de personnage qui change de règles selon le lieu | personnage | AGENTS.md |
| K2 | 2026-12-12 | agent | La planète tourne sous le joueur, pas de gravité radiale | Physique, animations et véhicules du moteur marchent sans modification | tout | AGENTS.md |
| K3 | 2026-12-18 | titulaire | Avancer par lots, niveau visé par critère | Aller vite en largeur avant de finir | suivi | R94 |
| K4 | 2026-12-23 | titulaire | Plus de planète de 3 km, tailles crédibles seulement | La cible est réaliste | relief, essais | R107 |
| K5 | 2026-12-24 | titulaire | Chacun son tour sur le PC partagé | Une autre session attend la carte graphique | méthode | R119 |
| K6 | 2026-12-24 | agent | Une seule description du milieu souterrain, pas de simulation de volumes | Moins cher, lu par tous les systèmes | sites, surfaces | R122 |
| K7 | 2026-12-24 | agent | Les cheveux se dessinent après les effets transparents | Une règle générale au lieu d'une correction par effet | personnage, particules | R123 |
| K8 | 2026-12-25 | agent | Le ciel assombri la nuit rend sa lumière à l'ambiance | Sinon le sous-bois devient noir | ciel, vegetation | T264 |
| K9 | 2026-12-25 | agent | Textures du sol : photographies CC0 (Poly Haven, ambientCG) à leur taille réelle | Licence claire, le dépôt distant est public ; relief et taille fournis | relief | R124 |
| K10 | 2026-12-25 | agent | Megascans d'Electric Dreams : usage local, jamais diffusés seuls ni envoyés au dépôt public | Licence d'Epic limitée à Unreal | relief, sites | R124 |
| K11 | 2026-12-25 | agent | La faune reste une fonction de la graine et du temps, y compris en troupeau, en banc et en nuée | Même monde pour tous, aucun état à garder | faune | R129 |
| K12 | 2026-12-25 | titulaire | Tout effet d'un système sur un autre se mesure et se corrige sans casser la cohérence de la génération | Éviter les régressions en chaîne | tout | R130 |
| K13 | 2026-12-25 | titulaire | L'étude « Échelle cosmique » reste dans un dépôt privé, séparé de celui du jeu, et le dossier local y est relié | Le distant du jeu est public ; 270 Mo d'étude n'ont pas à y entrer | documentation | R133 |
| K14 | 2026-12-25 | agent | Les masses des étoiles suivent la loi observée (Kroupa) : trois quarts de naines rouges, une étoile sur vingt-cinq plus lourde que le Soleil | L'ancien tirage donnait un ciel de soleils ; vérifié contre l'étude | ciel, systeme | R132 |
| K15 | 2026-12-25 | agent | Une empreinte du monde (relief, milieux, mondes, étoiles) est comparée à chaque essai | Un changement involontaire de la génération se voit aussitôt ; un changement voulu met à jour l'empreinte et s'écrit ici | tout | R130 |
| K16 | 2026-12-25 | agent | L'affichage du vaisseau est dans la cabine : hologramme et boutons fixés à la coque, plus de texte plat quand il est allumé | Demande du titulaire ; rien ne glisse quand le vaisseau tourne | vehicules, affichage | R126 |
| K17 | 2026-12-25 | agent | L'extension Cargo reste active ; `Scripts/agent/cargo_rules.sh` lui écrit les deux fichiers de règles qui manquent | Livrée sans eux, elle arrêtait la compilation. L'écarter du projet, essayé d'abord, la coupait aussi dans l'éditeur | outils | R134 |
| K18 | 2026-12-25 | agent | Les modèles KitBash3D restent hors du dépôt (`/Content/Cargo/` ignoré) | Licence du 2026-04-06, 3.2.4 : livrés dans un jeu, oui ; sous une forme modifiable, non. Le dépôt distant est public | dépôt, assets | R134 |
| K19 | 2026-12-25 | agent | Les joysticks sont lus par un lecteur du projet (`PlanetSticks`, interface joystick de Windows), sans extension | RawInput d'Epic est expérimental et demande un réglage par modèle, comme GameInput ; ici tout appareil marche au branchement. Limite : six axes et 32 boutons par appareil | commandes, menu | R135 |
| K20 | 2026-12-25 | agent | Le sens des sticks dépend de l'engin ; hors du vaisseau, RB donne la pleine puissance | Demande du titulaire (manette Xbox) : ce que fait une manette dans les jeux de conduite et de vol ; le pouce qui pilote ne peut pas appuyer sur son stick | commandes, vehicules | R135 |
| K21 | 2026-12-25 | agent | Les sols des mondes sans vie sont des variantes de la matière du terrain, choisies par la nature de l'astre ; la matière des engins est calculée, sans image | Une seule matière garde pluie, neige et relief partout, et le coût ne bouge pas ; les engins sont générés sans coordonnées de texture utilisables | relief, espace, vehicules | R124 |
| K22 | 2026-12-25 | agent | Un seul passage de caméra pour tout le jeu (`UPlanetSmoothView`), après toutes les caméras | Chaque système coupait à sa façon ; corrigé une fois, à la source commune. `planet.SmoothView 0` pour les relevés | caméra, vehicules, espace | C12 |
| K23 | 2026-12-25 | agent | Les gestes de nage sont calculés, le clip ne fait que coucher le corps | Les clips générés saccadaient, la brasse manquait, et les clips Mixamo ont été refusés le 2026-12-14 | nage, animation | C16 |
| K24 | 2026-12-25 | agent | On monte à bord à pied, par un geste calculé propre à chaque engin | Demande du titulaire : ne plus glisser. Sans sol où marcher (mer, vide), l'ancien passage reste | vehicules, animation | R145 |
| K25 | 2026-12-25 | agent | L'eau lit la distance aux solides de la scène, plutôt que des écumes posées par objet | Marche pour tout ce que la génération place, sans réglage par objet | eau, relief, vehicules | T292 |
| K26 | 2026-12-25 | agent | Les gestes des objets sont calculés par une seule couche de bras, donnée depuis les épaules | Hache, arc, canne, lampe et engins suivants partagent la même prise ; aucun clip à acheter ni à retoucher | animation, faune, vegetation | R146 |
| K27 | 2026-12-25 | agent | La carte est calculée depuis `PlanetShape`, jamais enregistrée | Une image serait fausse dès qu'on change de graine ou de monde | carte, relief | R144 |
| K28 | 2026-12-25 | agent | Le vaisseau traverse la surface de l'eau ; son plancher de vol est le fond, plus la mer | Demande du titulaire. La traînée est celle d'une coque de 30 t (7,5e-4 v² par cm) : elle ralentit sans saut, dans les deux modes de vol | vehicules, eau | R142 |
| K29 | 2026-12-25 | agent | Feux et lampes sont ramenés à 2 % sous le soleil | Le jour de ce monde est mille fois plus faible que le vrai, ses lampes non : elles l'auraient éteint | lumiere, vehicules | R147 |
| K30 | 2026-12-25 | agent | Les instruments sont une image par panneau, décrite en données (`PlanetDash`) | Un cadran de plus est une ligne, pas un objet ; dessinés seulement vus de l'intérieur | vehicules | T290 |
| K31 | 2026-12-25 | agent | Les nuages moyens et hauts entrent dans la couche volumétrique du moteur, les nappes gardent le lointain | Un seul lancer de rayons pour les trois étages ; 0,12 ms de plus que les nappes | nuages, lumiere | T287 |
| K32 | 2026-12-25 | agent | Près de l'œil, chaque crête qui déferle a sa propre peau ; l'océan lui fait place en s'abaissant à son creux | Une hauteur sur le fond ne peut pas se replier. Position des crêtes par temps de parcours dans une bande de 60 m, la même pour l'image, la nage et les bateaux | eau | T293 |
| K33 | 2026-12-25 | agent | Les animaux en groupe sont des entités de Mass avec un état vécu ; leurs règles viennent de mesures publiées, avec la source dans la spec | Des courbes écrites d’avance ne réagissent à rien. La graine fixe encore lieu, espèce et nombre ; la place de chacun ne se rejoue plus à l’identique | faune | T300 |
| K34 | 2026-12-25 | agent | Au cœur des bois et sous les cimes, les feuilles lointaines se dessinent sans découpe au pixel | La carte graphique limite en forêt et la découpe en est la plus grosse part ; hors des bois ou vu de haut, cela se voit | vegetation, maillage | T307 |
| K35 | 2026-12-25 | agent | Le franchissement sent la forme de l'obstacle par des rayons et recale les animations captées d'Epic | Le système d'origine n'accepte que des blocs préparés ; rien dans un monde généré ne l'est | personnage | T309 |
| K36 | 2026-12-25 | agent | Le sillage est dessiné par le matériau de l’eau à partir de la route de la coque, pas par des particules | Même écume et même lumière que la mer, 0,6 ms ; un seul sillage à la fois | eau, vehicules | T312 |
| K37 | 2026-12-25 | titulaire | Aucun nuage plat : les nappes d’altitude sont supprimées, tout est dans la couche volumétrique du moteur, avec une carte de toute la face visible | Une nappe se trahit en vol et à l’entrée dans l’air ; le volume coûte 0,3 à 0,5 ms | ciel, espace | T313 |
| K38 | 2026-12-25 | agent | La grosse mer est faite de trois houles longues dans la table commune, et d'une seule vague scélérate à la fois, qui a sa propre peau pour déferler | Même fonction pour l'image et pour ce qui flotte ; une simulation d'océan ne donnerait ni l'une ni l'autre à coût connu. Le danger vient du courant, du relief et des fosses de la graine | eau, vehicules, personnage | T315 |
