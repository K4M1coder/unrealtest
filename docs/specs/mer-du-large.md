# Spec : mer du large, vagues géantes, tsunamis

Demandes : R153, R154, R155 · Critères : G29, G7, A5 · Tâches : T314, T315, T316

## But
Près des côtes, la mer reste celle des specs `houle` et `rouleaux`. Au large elle est beaucoup plus grosse, parfois monstrueuse. Très rarement, la mer
elle-même se soulève et entre dans les terres.

## Bord de plage (T314)
- Les crêtes vont toujours vers la rive. L'eau qui redescend est une nappe mince qui glisse sur le sable, sans crête ni rouleau.
- Hauteur de la montée (Hunt) : pente × √(hauteur × longueur d'onde), au plus 0,7 fois la hauteur des vagues. Un tiers de la période pour monter, le reste pour redescendre.
- L'écume est blanche au front de la nappe qui monte, un filet troué quand elle redescend ; elle se déplace avec l'eau. Le sable quitté brille.

## Houle du large (T315)
- Trois houles longues (97, 150 et 230 m) s'ajoutent à la table. Leur part suit l'exposition : nulle jusqu'à 500 m de la côte, entière à 6 km, plus forte sur les abysses.
- Hauteur significative visée, formules de fetch (JONSWAP, comme `rouleaux`) pour 300 km d'eau : environ 3 m par vent établi (10 m/s), 7 à 9 m en tempête (25 m/s).
- Les houles longues suivent le carré de l'état de la mer, et peu les rafales. Crêtes plus pointues que les creux (second ordre de Stokes).
- Une houle que le maillage ne peut plus porter s'efface avec la distance, sinon elle devient un bruit de facettes. Même table en C++ et dans le shader.

## Vagues scélérates et rouleaux géants (T315)
- Une vague scélérate a au moins deux fois la hauteur significative du lieu (définition usuelle).
- **Danger** d'un lieu, de 0 à 1, fonction de la graine : part du large × (courant contraire à la houle + relief du fond + bord d'une fosse). Le courant contraire raccourcit et
  dresse les vagues ; un haut-fond ou le bord d'une fosse les fait converger.
- Une seule à la fois autour du joueur, à quelques centaines de mètres de lui. Elle se lève en une vingtaine de secondes, court avec la houle, puis retombe ; son heure et sa place viennent de la graine et du temps.
- La plus raide déferle : la lèvre se jette en avant et tombe (même section que `PlanetCurl`), avec écume et embruns.
- Ce qu'on voit porte ce qui flotte : nage, bateau, vaisseau posé et sous-marin suivent la même fonction, et prennent la vitesse de montée de l'eau.
- Hauteurs : au moins deux fois la hauteur significative du lieu ; `planet.Giant 18` en appelle une. Chaque tranche de 75 s en tire une au sort selon le danger.

## Tsunami et raz de marée (T316)
- **Tsunami** : un séisme sous une fosse. Au large, moins d'un mètre ; il avance à √(g·d). Sur la côte l'eau se retire d'abord, puis monte de plusieurs mètres et entre dans les terres
  jusqu'à l'altitude atteinte. Plusieurs vagues, la première rarement la plus haute.
- Un engin sans pilote flotte aussi : il monte, tangue et roule avec l'eau. À l'ancre dans les courants ordinaires, emporté par un tsunami, reposé quand l'eau part.
- Une voiture se soulève dans 50 cm d'eau, suit le courant (rivière, mer ou crue), se remplit en deux minutes et coule (`PlanetSurge::Lift`).
- Une seule fonction pour l'image, la nage et les bateaux (`PlanetSurge::Level`) : temps écoulé depuis le passage du premier anneau, parti de la fosse à 12 à 25 m/s.
  Retrait jusqu'à 45 % de la hauteur en 40 s ; grande vague à 70 s, dressée en 3 s ; deux autres à 200 et 330 s (70 % et 35 %) ; fin à 460 s.
- Elle perd 4 m par kilomètre dans les terres, et arrive d'autant plus tard que le sol est haut. Au large, 10 à 20 % de sa hauteur.
- Tirage par tranche de 40 min : une chance sur cinq environ ; 6 sur 10 font moins de 1,5 m, 3 sur 10 jusqu'à 4,5 m, 1 sur 10 jusqu'à 10 m. `planet.Tsunami 6` en appelle un.
- On l'entend gronder une vingtaine de secondes avant. Le sol découvert ou inondé reste mouillé, puis sèche en quelques minutes.
- **Raz de marée** (surcote) : une tempête forte soulève l'eau jusqu'à 1,2 m le long de la côte, lentement ; rien au large.
- Rares : en moyenne un tsunami pour plusieurs heures de jeu ; beaucoup n'atteignent pas la côte où l'on se trouve.
- L'eau qui envahit est brune, chargée d'écume ; elle porte le joueur et ce qui flotte, puis se retire.

## Critères d'acceptation
- Étant donné le large par temps ordinaire, alors les vagues sont au moins deux fois plus hautes que près de la côte, et bien davantage en tempête.
- Étant donné un courant contraire ou le bord d'une fosse, alors les vagues géantes y sont plus fréquentes qu'ailleurs.
- Étant donné une plage, alors aucune crête ne s'éloigne de la rive.
- Étant donné un tsunami qui touche la côte, alors la mer se retire avant de monter, inonde les terres basses, puis revient à son niveau.
- Étant donné un bateau, un nageur ou un sous-marin, alors il suit la surface vue à 20 cm près.

## Hors périmètre
Dégâts aux arbres et aux sites, véhicules à roues emportés, crêtes de terrain qui protègent une cuvette (l'eau y entre selon la distance à la mer), houle qui tourne autour des îles.
