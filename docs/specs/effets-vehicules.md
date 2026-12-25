# Spec : effets des véhicules, démarrage de la voiture de sport, entrée atmosphérique

Demandes : R89, R90, R91 · Critères : D1, D2, D3, D4, D7 · Tâches : T179, T180, T181

## But
Chaque véhicule soulève ce que son milieu et son mode de propulsion soulèveraient, et rien d’autre. La voiture
de sport attend son conducteur là où on l’a posée. Une rentrée se voit sur la forme de ce qui tombe, face au vent.

## Constat avant correction (14/12)
- Les trois véhicules maison jouaient `NS_Spray`, copie du gabarit « fontaine » de Niagara : des billes blanches
  qui montent, sur l’eau comme sur la neige ou en plein ciel. Les voitures n’avaient aucun effet.
- La voiture de sport était projetée dès son apparition (50 à 70 m/s), sortait de la zone chargée et disparaissait.
- L’avion en vol normal (60 à 90 m/s) prenait feu : la règle ne regardait que la vitesse et l’altitude.
  Les 700 « langues » partaient d’un point, sans rapport avec la forme de l’objet.

## Effets (T179)

| Véhicule | Sol dur sec (roche, herbe) | Sable, terre sèche | Terre ou herbe mouillée | Neige | Eau peu profonde | Eau profonde | En l’air | Propulsion |
|---|---|---|---|---|---|---|---|---|
| Voitures (tout-terrain, sport) | poussière légère seulement si les roues patinent | panache aux roues arrière, avec la vitesse et le patinage | boue sombre projetée bas, aucune poussière | poudre blanche | gerbes aux roues | hors usage | rien | échappement discret, plus visible au froid |
| Bateau | rien (échoué) | rien | rien | rien | sillage et embruns | sillage dessiné par l’eau dès 1 m/s (`eau-relief.md`), embruns d’étrave dès 8 m/s | rien | hors-bord : l’écume du sillage |
| Avion à hélice | souffle : rien | souffle de l’hélice : nuage derrière, même lent | souffle : gouttes et boue | souffle : poudre | souffle : embruns | idem | rien | hélice sans trace ; échappement discret au sol |
| Hybride (sustentation) | rien | souffle sous la machine, près du sol | souffle : boue légère | souffle : poudre | souffle : bruine en couronne | idem | rien au-dessus de 6 m | jets de plasma (T245), traînée au-delà de 43 km/h en poussée |

Règles communes : rien n’est émis sans contact ni proximité (roue en l’air, véhicule à plus de 6 m) ; un véhicule
garé n’émet rien ; poussière, boue, neige et eau ne se mélangent pas (un seul sol à la fois) ; une terre humide ne
fait pas de poussière ; la neige déposée l’emporte sur le sol qu’elle couvre.

Le sol se lit dans la planète (poids roche, herbe, sable, neige), l’humidité et la neige dans les mêmes valeurs
que le terrain (`PlanetWetness`, `planet.Water`, `planet.SnowCover`).

## Comportements

| Véhicule | Voulu | État |
|---|---|---|
| Voitures | physique Chaos ; au démarrage, immobiles sur leurs roues ; frein à main tant qu’elles sont garées | T180 : la sport explosait au démarrage |
| Bateau | flotte, tangue avec la houle, suit le courant ; s’arrête vite s’il est échoué | conforme |
| Avion | manette des gaz persistante, décroche sous 18 m/s | conforme |
| Hybride | plane à environ 1 m, décolle à la verticale sur changement de mode | conforme |

## Démarrage (T180)
Une pièce de carrosserie attachée à une voiture ne touche ni le sol ni la voiture elle-même (`WorldStatic`,
`WorldDynamic`, `Vehicle` ignorés) ; elle arrête toujours le personnage. Règle appliquée à l’apparition, quelle que
soit la collision que portent les maillages.

## Entrée atmosphérique (T181)
- Une rentrée ne commence qu’après être sorti de l’air (au-dessus de 600 m, `SpaceAltitude`). Elle dure tant que
  l’objet retombe ; elle s’achève au sol, ou après 2 s sans descendre. Un avion en palier ne chauffe jamais.
- Flux de chaleur, forme de Sutton-Graves : `q = sqrt(rho) * (v / 40 m/s)^3`, `rho = exp(-h / 300 m)`, nul au-delà
  de 1 000 m. Rien sous `q = 0,25`, plein à `q = 1,5`. C’est une échelle de jeu : à ces vitesses, rien ne rougit dans
  la réalité.
- Le vent relatif est la vitesse de l’objet. L’effet se pose sur ses maillages : gaine brillante sur les faces au
  vent, filets étirés vers l’arrière à partir de la silhouette, rien sur les faces abritées au repos.

## Critères d’acceptation
- Étant donné la voiture de sport à l’apparition, quand 5 s passent, alors elle est à moins de 2 m de sa place.
- Étant donné un bateau échoué, un avion en vol ou une roue en l’air, alors aucun effet de sol n’est émis.
- Étant donné un avion à 90 m/s qui n’a pas quitté l’air, alors aucune lueur de rentrée.
- Étant donné un objet revenant de l’espace à 40 m/s à 100 m d’altitude, alors la lueur est visible et tournée
  dans le sens de sa vitesse.

## Tests
Règles pures dans `Tests/PlanetVehicleFxTests.cpp` et `Tests/PlanetReentryTests.cpp`. En jeu : captures de chaque
véhicule sur plusieurs milieux, télémétrie du démarrage, rentrée d’un personnage et d’un véhicule.

## Hors périmètre
Hélice qui tourne, cockpit, sons, traces d’écume persistantes au-delà de quelques secondes, vapeur en altitude.

## Jets du vaisseau (R118, T245)

- Sept sorties, celles du modèle : deux nacelles (le jet pivote avec elles), la tuyère arrière, quatre buses sous le ventre
  (`ShipOutlets` dans `PlanetCraft.cpp`, à tenir d'accord avec `build_craft.py`).
- Force : `PlanetHandling::Burn`, pure et testée (`Handling.Burn`). Éteint à l'arrêt, simple lueur au ralenti, nacelles et ventre en VTOL, tuyère et
  nacelles en vol. Pleine puissance = postcombustion : jet deux fois plus long, nœuds de choc, bout orangé.
- Matériau `M_PlasmaJet` (`build_jet.py`) : petit volume parcouru en 18 pas, lisible aussi de derrière. Trois lumières sans ombre.
- Traînée de vapeur : part de l'extrémité des trois jets principaux, seulement en poussée, au-delà de 43 km/h et dans l'air. Avant, les éclats
  naissaient à la queue, à 40 % de la largeur du fuselage, loin des nacelles.
