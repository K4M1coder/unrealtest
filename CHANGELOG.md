# Changelog

Format [Keep a Changelog](https://keepachangelog.com/fr/), versions [SemVer](https://semver.org/lang/fr/).

## [Non publié]

### Ajouté
- Tous les menus ont le même cadre : onglets en haut, explication du réglage à droite, touches utiles en bas. Nouveaux réglages : écran, taille de la fenêtre, limite d’images, luminosité, champ de vision, carte graphique, volume, inversion verticale, et chaque ligne de la qualité.
- Un réglage qui demande un redémarrage le dit et propose de relancer le jeu sur la même planète.
- Un menu principal, un menu de pause (Échap, F10, bouton Menu) qui arrête le jeu, et des options en trois pages : commandes, monde, graphismes. Tout se parcourt à la souris, au clavier et à la manette.
- Au large, la mer est bien plus grosse, surtout en tempête ; près des fosses et des courants contraires, des vagues géantes se lèvent et déferlent.
- Très rarement, un tsunami : la mer se retire, revient en mur, inonde les terres basses, puis repart. Les tempêtes font monter l'eau le long des côtes.
- Sur les plages, l'eau monte en nappe après chaque vague puis glisse en arrière.
- Bateau, sous-marin et nageur montent et descendent avec les vagues, même les engins laissés sans pilote.
- L’eau profonde emporte les voitures : elles flottent un moment, dérivent, puis coulent.
- Le bateau et le sous-marin laissent un vrai sillage : écume qui se troue, eau laiteuse, vagues en V.
- On grimpe prise après prise : chaque main et chaque pied va chercher la roche.
- Franchir murets, blocs et rochers en sautant devant : main sur l’arête, corps hissé ou jeté par-dessus, sans perdre l’élan en course.

### Changé
- Le projet s’appelle `UnrealMCPTest` au lieu de `CodexMCPTest` : fichier de projet, module, exécutable. Les ressources déjà enregistrées s’ouvrent toujours.
- L’édition publique se fabrique par un script (`Scripts/agent/publish.py`) et suit une procédure écrite.

### Corrigé
- En avion, en descente et à pied, le sol et la mer ne changent plus d’aspect par plaques : relief, lumière et couleurs passent d’une finesse à l’autre en fondu.
- La neige posée sur le personnage, les engins, les arbres et les rochers ne glisse plus et ne clignote plus quand ils bougent ; chapeau, sac et cape en portent aussi. Les roues jettent la leur en roulant.
- Au bord du sable, l'écume ne part plus vers le large.
- Plus aucun nuage plat : altocumulus et cirrus ont du volume à toute distance, en vol, à l’entrée dans l’air et vus de l’espace.
- L’écume du large ne disparaît plus dans les creux de la houle.
- Après un appui sur un mur, le personnage se retourne vraiment.
- En haut d’un mur, le personnage se rétablit au lieu de retomber.
- Les traces dans le sable ne brillent plus en bleu, et la traînée de glissade ne se peint plus sur le pantalon.

## [0.3.0] - 2026-12-25

### Ajouté
- Un parachute (E, Y à la manette) que l'on ouvre et range à volonté, même en pleine chute : voile qui se gonfle, plané, virages, arrondi avant le sol.
- Le vent souffle en rafales ; des orages passent, avec éclairs, tonnerre en retard et foudre qui frappe les grands arbres. Trois éclats par seconde au plus ; `planet.Flashes 0` les supprime.
- Des feuilles tombent sous les arbres et s'envolent dans les rafales.
- Les animaux vivent en groupe, chaque espèce à sa façon : ils paissent, se couchent, marchent, guettent et fuient ; de l'individu seul à plusieurs centaines. L'alerte passe de l'un à l'autre comme une onde, les meutes encerclent leur proie.
- Une carte du monde (touche M, RB à pied) : de la planète entière au détail d'une rivière, avec les lieux et les engins ; un clic pose un repère qui se voit dans le paysage.
- Hache, arc et canne à pêche (touche B, croix droite) : couper un arbre et le débiter, chasser, pêcher le poisson du lieu.
- Feu de camp avec le bois coupé (F, X) : il éclaire, fume, sèche ceux qui s'en approchent, et la pluie l'éteint. Lampe torche (L, LB).
- Vue du pilote dans tous les engins construits pour le jeu et dans le buggy (V) : instruments qui disent vrai, mains sur les commandes.
- Les nuages moyens et les cirrus ont du volume ; on les traverse en vol.
- Au bord des plages, les vagues se dressent, jettent leur lèvre en avant et s'écroulent en écume.
- Le vaisseau entre dans la mer, navigue dessous, flotte et en ressort.
- Pour monter dans un engin, le personnage marche jusqu'à la portière, enjambe et s'assoit ; il en redescend de la même façon.
- Deux nages : la brasse, tranquille, et le crawl quand on nage vite. Bras et jambes suivent un geste continu.
- L'eau écume autour des rochers et des coques, y jette des gerbes, leur renvoie des vaguelettes et mouille la pierre jusqu'à la hauteur des vagues.
- La combinaison spatiale se choisit parmi les tenues.
- Lunes au sol gris et criblé, mondes volcaniques couverts de scories, pierres au relief de vraie roche.
- Engins et cabine en cuir grainé, métal brossé, plastique et vernis, avec une fine poussière.
- Manette Xbox réglée selon l'engin : gâchettes pour accélérer et freiner, stick pour virer et cabrer en avion, boutons de la cabine sur la croix.
- Joysticks, manettes des gaz, palonniers et volants, reconnus au branchement ; axes et boutons réglables dans le menu.
- Le menu se parcourt à la manette.
- Vue du pilote dans le vaisseau : tableau de bord, manche, manette des gaz, palonnier et six boutons qui bougent vraiment et que la main va presser.
- Dans la cabine, un hologramme en volume montre le relief autour du vaisseau, sa hauteur et sa route, puis les mondes voisins une fois dans l'espace.
- Vingt-six espèces de plus : troupeaux, bancs, nuées, vols en V et essaims d'insectes, dans tous les biomes.
- Un anneau et un nom entourent l'astre visé.
- Le ciel a des étoiles de masses réalistes : surtout de petites étoiles rouges, quelques géantes bleues.
- Les grottes ne se ressemblent plus : une grande salle, un chapelet de petites ou deux salles, avec leurs propres virages et leur pente.
- Certaines grottes abritent une cascade et un ruisseau où l'on marche ; on les entend avant de les voir.
- Les grottes ont leur propre milieu : roche plus ou moins luisante selon le terrain au-dessus et la pluie des dernières minutes, gouttes isolées
  aux stalactites, ni pluie, ni vent, ni oiseaux au fond.
- Le ciel a trois étages de nuages, bas, moyens et hauts, selon la météo ; ils rosissent au crépuscule et se traversent en montant.
- Les nuages moyens et hauts font glisser leur ombre sur le sol, la mer et les arbres.
- Vus d'avion, les marais se fondent dans le paysage, les chenaux ne se coupent plus et la forêt mouillée ne brille plus comme une mer.
- Affichage redessiné : grand chiffre de vitesse, hauteur ou profondeur, vitesse de montée en vol ; jauges d'air et de propulsion
  présentes seulement quand elles servent ; touche encadrée devant chaque action proposée.
- Tous les véhicules touchent les arbres : les cimes freinent et déséquilibrent, les petits arbres tombent et restent couchés, un gros
  tronc ou un bois trop dense détruit l'engin et jette le pilote dehors. Remonter dans l'épave la remet en état.
- L'herbe et les buissons s'ouvrent devant le joueur et tous les véhicules proches, puis se redressent en souplesse derrière eux.
- Les rapports de plantage contiennent l'état du personnage sur les huit dernières images (`planet.PoseTrace` l'affiche).
- Près du sol, l'avion indique la longueur de piste dégagée devant lui et celle qu'il lui faut.
- Nage : les épaules et les hanches roulent avec les bras, la tête suit le regard et les jambes traînent dans les
  virages ; les jambes ne pendent plus à la verticale sous le corps.
- Nage : plongée tête la première, inclinaison dans les virages et sur la houle, cadence selon la vitesse.
- Menu de lancement : graine de la planète, rappel des touches, disposition du clavier ; F10 le rouvre.
- Traînée de feu à l’entrée dans l’atmosphère, selon la vitesse et la densité de l’air ; la caméra ne perd plus
  le personnage pendant une chute rapide.
- Météo en jeu : ciel couvert, pluie, neige et brouillard selon le climat ; `planet.Weather` pour forcer un temps.
- Quinze biomes avec climat, teinte de sol et végétation ; volcans, fosses marines, marais.
- Scénarios clavier et souris rejouables à pas fixe.
- Particules en suspension : pollen, feuilles, neige.
- Sons par biome : oiseaux en forêt et en prairie (ils se taisent par grand vent), insectes en prairie et au désert.
- Herbe rase par plaques : pas plus haute que la chaussure, avec transition vers les hautes herbes.
- Les ombres du feuillage ne sont plus redessinées à chaque image (ombres : 2,19 à 1,63 ms).
- Rivières : chenaux sinueux creusés dans les basses terres, à 2,5 m sous le niveau de la mer (nage,
  courants et bateau comme en mer).
- Ambiance sonore synthétisée, sans fichier audio : vent (renforcé par la vitesse), ressac près de l’eau,
  grondement sous l’eau, silence dans le vide.
- Variable de console `planet.HairSimulation` : 0 fige les cheveux (1,4 ms de moins par image).
- Mer transparente (Single Layer Water) : fond visible, trouble près du rivage, dans les forts courants et
  autour de ce qui la traverse.
- Courants marins en tourbillons : écume emportée, dérive du bateau et du nageur.
- Herbe au loin : cinquième strate de touffes larges jusqu’à 150 m (120 m quand le gouverneur réduit), puis
  la couleur du terrain. Plus d’herbe sur les sols peints en neige.
- Tapis d’herbe dense autour du joueur (quatrième strate, environ 8 touffes par m², 36 000 au point de départ).
- Cheveux longs simulés (inertie, collisions avec le corps, vent, flottement sous l’eau).
- Un seul vent pour la mer, les cheveux et la végétation : rafales en fronts, flexion selon la hauteur,
  feuilles frémissantes, plantes écartées par le joueur et les véhicules (`build_wind.py`).
- Profilage par Unreal Insights (`Scripts/agent/insights.ps1`) et CSV (`perf.py`).
- Empreintes de pas et traces de pneus dans la neige et le sable (décalques, 192 au plus).
- Conducteur assis et visible dans les voitures (pose générée) ; un pied dépasse sous le buggy.
- Océan à houle géométrique, écume irrégulière et moutons par vent fort ; bateau et nageur suivent les vagues.

### Changé
- Forêts denses plus fluides : jusqu'à 2,7 ms de moins par image sous les arbres.
- La caméra passe sans coupure d'une vue à l'autre : véhicules, chute, orbite, atterrissage.
- Prairie, forêt, sable, roche et neige ont des matières tirées de photographies.
- L'aide des touches s'efface d'elle-même, revient dans chaque situation nouvelle et attend la fermeture du menu ; H la garde ou la retire.
- Les animaux terrestres s'inclinent avec la pente.
- Les animaux avancent tête devant : ils gardaient une orientation fixe et marchaient en crabe ou à reculons.
- Être envoyé ailleurs sur la planète fige le jeu moins d'une seconde environ, contre près de trois.
- Le souffle se recharge aussi en véhicule et en scaphandre : il y restait figé après une plongée.
- La planète de 3 km est supprimée. Le code, les essais et les mesures portent sur les tailles réelles : planètes de
  100 km de rayon et plus, Lune de 17,4 km.
- On arrive sous un climat doux (10 à 25 °C) au lieu de la limite des neiges. Le point de départ a donc changé.
- Les rivières vont jusqu’à la mer (jusqu’à 49 km, contre 4,5 km). Leur tracé prend environ 1 s
  au chargement, et les plus longues atteignent une trentaine de mètres de large.
- Volcans moins nombreux, de tailles variées, la plupart endormis et reverdis.
- Vue d’orbite : plus de confettis de sable à la place des mares, forêts vert sombre au lieu de grises, lisibles dès 700 m.
- Lacs de toutes tailles, groupés en régions, au lieu de mares rondes toutes semblables ; marais plus étendus ; eau douce
  moins turquoise.
- Un commit de code sans documentation est refusé par la vérification.
- Usine : les agents ne reçoivent plus que les fichiers désignés dans `specfactory.files` (sans liste, rien n’est
  copié) ; les fichiers écartés remontent comme des cas, qu’un agent peut évaluer et que l’utilisateur tranche
  (`files`, `cases`, `allow`, `deny`). L’option `--include` de `finish` est remplacée par la liste. L’évaluateur ne
  voit jamais le contenu d’un fichier.
- Usine : `uninstall` relit chaque fichier avant de l’effacer et ne touche pas un autre projet placé au même endroit ;
  les jetons GitLab sont reconnus ; `finish` ne lance la vérification qu’une fois.

### Corrigé
- La pluie et la neige restent visibles en courant, au volant et en vol.
- Le jeu ne se ferme plus parfois en arrivant sur une plage (vague de numéro négatif dans les premières secondes).
- Une manette posée sur son stick ne fait plus basculer le regard ni piquer le vaisseau.
- Les grands troupeaux ne ralentissent plus l'image.
- Les flocons ne laissent plus de traînée.
- Un tronc couché ne tremble plus sous la pluie comme s'il était sous l'eau.
- La nuit sous l'averse, l'herbe mouillée ne paraît plus givrée.
- La nuit est sombre et bleutée, avec des ombres de lune ; le sous-bois reste lisible, les cheveux ne blanchissent plus et les pentes ne rougissent plus.
- Les forêts sans neige ne sont plus assombries à midi.
- Les grands animaux contournent le joueur et la caméra au lieu de les traverser.
- Les cheveux ne disparaissent plus devant la pluie, la poussière, la neige soufflée ou la fumée, et le visage n’a plus de liseré blanc.
- À midi, les forêts enneigées ne sont plus délavées, et le ciel de jour a un bleu plus naturel.
- Sous la pluie, le ciel est clair et couvert et les arbres s’estompent au loin ; ils ne s’y découpent plus en blanc.
- L’herbe a des verts et des blonds naturels, en taches, au lieu d’un vert-jaune uniforme ; les hauts plateaux ressemblent à une toundra.
- L’écume près des chutes ne forme plus un panneau blanc uni, et la rivière n’est plus plus large que la nappe qui tombe.
- Plus de conifères sur les rochers des déserts.
- La roche a un vrai relief de près : blocs et fissures se creusent selon l’angle de vue.
- Les rivières débouchent en mer par un chenal continu, sans mur sur la côte ; les pierres se rassemblent en champs.
- Sable, roche, neige et feuilles se mêlent à l’herbe par touffes et par plaques, au lieu de se fondre en transparence.
- Les falaises lointaines ne se couvrent plus de triangles, et l’eau d’un lac ne change plus de couleur le long d’une ligne.
- Au large, de petites crêtes blanches remplacent les plaques d’écume ; les lacs abrités n’en portent plus.
- Vue d’avion, la brume s’arrête à l’horizon courbe au lieu de couvrir le bas du ciel d’une bande grise.
- L’écume des hauts-fonds ne dessine plus de courbes de niveau ; les rivières s’évasent en arrivant à la mer.
- Le sable reste au bord de la mer : les rives des lacs et des rivières sont herbeuses.
- Textures moins étirées sur les facettes raides des parois.
- Cascades invisibles et rivières pouvant se réduire à une ligne sur les planètes de taille réelle.
- Certaines grottes n’avaient pas d’ouverture : le sol fermait leur entrée.
- À la surface, immobile, le personnage ne bascule plus sans cesse entre flotter et nager (la houle suffisait à
  déclencher la brasse) ; les avant-bras godillent devant la poitrine et les jambes battent en alternance.
- Par temps de pluie ou de neige, les flocons et les gouttes ne sont plus recouverts du matériau gris par défaut.
- Sous l’eau, plus de teinte uniforme ni de flou : la lumière s’éteint couleur par couleur avec la distance et la
  profondeur, selon la turbidité du lieu, et les cheveux restent visibles (en version « cartes », sans flottement).
- Sous l’eau, une grande zone noire à arête franche : le soleil était coupé sous le sol de l’atmosphère, et le fond
  reflétait le ciel comme un miroir.
- Au repos dans l’eau, la mer arrive aux omoplates. La neige et la pluie ne blanchissent plus le crâne.
- Le matériau de l’océan ne compilait plus après redémarrage (nœuds de sortie en double) : la mer était grise
  et opaque. `start_editor.sh` signale désormais tout matériau du projet qui ne compile pas.
- Sous l’eau, les jupes de mer ne forment plus de murs.
- Texture du sol étirée : répétition ramenée à 1,5 m, la grande copie réservée au lointain ; la prairie n’est
  plus délavée par un reste de neige.
- Neige constellée de taches sombres.
- Rochers affichés avec le matériau gris par défaut en jeu.
- Motif d’écume en damier près des rivages.

### Supprimé
- Personnages Mover (et ragdoll Mover), leurs modes de déplacement, les niveaux RagdollLevel et NPCLevel, deux
  notifications d’animation et la zone zéro-G de démonstration, anciennes sauvegardes du prototype.

## [0.2.0] - 2026-12-12

Déplacements et véhicules vérifiés en jeu par un essai scripté ; 12 tests passent.

### Ajouté
- Glissade à élan, slide-hop, rebond mural, plongée avec souffle, escalade animée, EVA et rentrée.
- Animations de nage et d'escalade, bateau, avion, hybride (maillages provisoires), embruns.
- Dérapage au frein à main ; commandes adaptées aux claviers QWERTY et AZERTY (non essayé sur AZERTY réel).
- Horizon et gouverneur de détail (`PlanetDetail`), HUD séparé, essai scripté `playtest.py`.
- Exigences R19 à R30 (monde vivant, parc de véhicules) et registre des assets.

### Corrigé
- Plantage après environ 80 m (physique des voitures lointaines).
- Véhicules garés les uns contre les autres au départ, voitures immobiles.
- Nuit presque noire (exposition).

**Limites connues**
- Bateau, avion et hybride sous le standard visuel ; eau sans vagues ; caméra parfois dans la carrosserie
  de l'hybride ; sous l'eau encore très sombre.

## [0.1.0] - 2026-12-12

Première base. Compile, 4 tests passent ; en jeu seuls le terrain, la végétation, la marche, le saut et la
vue orbitale sont vérifiés.

### Ajouté
- Planète procédurale 3 km : niveaux de détail, collision, océan, biomes, végétation instanciée, recentrage.
- Personnage : glissade, nage en surface, escalade, ragdoll, véhicules, vue orbite, HUD minimal.
- Bateau, avion et hybride (code, maillages à faire) ; voitures du modèle Véhicule d'Epic.
- Matériaux terrain et océan, carte `PlanetExplorer`.
- Cahier des charges, suivi outillé, règles d'ingénierie, tests d'automatisation de la forme de la planète.

### Corrigé
- Calotte neigeuse trop étendue et point de départ enneigé ; relief hors des bornes annoncées.

### Modifié
- `SandboxCharacter_CMC` revient à sa version d'avant la modification des axes de déplacement.
- Carte par défaut : `PlanetExplorer`.
