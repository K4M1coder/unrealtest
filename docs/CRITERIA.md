<!-- Fichier généré par Scripts/agent/tasks.py depuis docs/tracking.json : ne pas modifier. -->

# Critères de succès

**Note** : 0 absent · 1 écrit ou créé, non testé · 2 vérifié en jeu · 3 atteint la référence visée.
Un critère est acquis à partir de 2, avec une preuve (capture, mesure, essai en jeu).

**50 / 116 critères acquis.**

## A. Rendu (référence : Unrecord)

| ID | Critère vérifiable | Note | Preuve ou état |
|---|---|---|---|
| A1 | Matériaux PBR sans répétition visible à 2 m comme à 200 m (triplanaire multi-échelle, normales) | 1 | matériaux en jeu ; répétition à contrôler de près |
| A2 | Lumen (GI et reflets) et ombres virtuelles actifs, aucune zone noire ou brûlée | 1 | réglés dans la carte |
| A3 | Exposition et étalonnage « caméra réelle » (contraste local, flou de mouvement, vignettage discret) | 1 | post-process posé |
| A4 | Ciel physique, nuages volumétriques, perspective atmosphérique cohérents du sol à l'orbite | 2 | captures sol et orbite 0.1.0 |
| A5 | Eau crédible vue de dessus (vagues, profondeur, écume) | 1 | matériau créé |
| A6 | Rendu sous-marin (teinte, atténuation, lumière, particules) | 2 | Capture PIE : absorption par couleur selon distance et profondeur, surface vue d'en dessous ; ni particules ni caustiques (T154) |
| A7 | Aucun défaut flagrant : fissures de LOD, apparition brutale, flottement d'objets, scintillement | 1 | Chasse aux defauts automatisee, aucun objet flottant (T035) ; docs/preuves/T035.md |
| A8 | Grain de sable et sable mouillé par les vagues crédibles à 1 m (matériau) | 1 | docs/preuves/L2_A8_sable.md : plage au bord de l'eau vue a 1,2 m, grain du sable lisible, sable mouille assombri et brillant, flaques (929433d) |
| A9 | Assets au standard visé (photoréaliste, PBR, LOD ou Nanite) ; aucun placeholder sans remplaçant prévu | 1 | docs/preuves/L2_A9_inventaire.md : chaque asset provisoire (faune, engins, herbe marine) a son remplacant prevu (T124, T020/T057, T196) (929433d) |

## B. Environnements (The Forest, GTA 6, Star Citizen Genesis)

| ID | Critère vérifiable | Note | Preuve ou état |
|---|---|---|---|
| B1 | Relief varié : montagnes, falaises, plaines, plages, fonds marins | 2 | capture orbite 0.1.0 (continents, côtes, montagnes) |
| B2 | Au moins 5 biomes reconnaissables (plage, désert, prairie, forêt, roche, neige) | 1 | `PlanetShape` |
| B3 | Forêt dense à trois strates (herbe, sous-bois, arbres), au moins 30 espèces | 1 | 38 espèces configurées |
| B4 | Détails au sol : rochers, troncs, souches, branches, fleurs | 1 | partiel |
| B5 | Végétation animée par le vent, avec un mouvement aussi crédible que celui des cheveux | 1 | Vegetation animee par le vent commun, mesuree (T025) ; docs/preuves/T025.md |
| B6 | Fonds marins peuplés (rochers, végétation aquatique) | 1 | docs/preuves/L2_fonds_marins.md : rochers et herbe marine sous l'eau ; herbe selon profondeur et temperature (essai Sea.Seagrass), 81 essais verts ; haut-fond 9,7 m 6,5 C rochers+herbe, fond 18 m -4 C rochers seuls |
| B7 | Points d'intérêt générés (PCG) : camp, quai, piste, ruines | 1 | docs/preuves/L2_B7_sites.md : quatre types de sites places par la graine, praticables (ebb556c) |
| B8 | Ambiance vivante : sons par biome, effets Niagara (feuilles, pollen, embruns, poussière) | 1 | Vent, ressac, grondement, oiseaux et insectes par biome synthétisés (testés, non écoutés) ; pas d'effets Niagara d'ambiance |
| B9 | Végétation et terrain lointains visibles (pas de « calvitie » au-delà de 700 m) | 1 | Arbres lointains a 4 km et vegetation proche sans calvitie (T026) ; docs/preuves/L1_B9_E14_E8.md |
| B10 | Continuité de l’orbite au brin d’herbe courbé par le vent, sans saut visible entre paliers | 1 | Orbite -> sol continu (T022), arbres lointains (T026), transition douce entre niveaux de detail (R99) ; docs/preuves/T022.md, L1_B9_E14_E8.md, R99.md |
| B11 | Rivières et cascades | 2 | docs/preuves/T067.md : cours des sources a la mer, lacs et cascades en jeu ; commande planet.Visit water:fall-view ; sans embruns ni son |
| B12 | Grottes explorables | 1 | docs/preuves/L2_B12_grottes.md : grotte de 64 m a deux salles, parcourue a pied (8c38b6e) |
| B13 | Déserts et falaises marqués, identifiables comme des lieux distincts | 1 | Desert et falaises distincts en jeu ; docs/preuves/L2_biomes.md |
| B14 | Tapis d’herbe dense autour du joueur, dans le budget d’image | 2 | Prairie dense jusqu'à 150 m puis couleur du sol (captures PIE) ; 19,5 ms pour 16,7 visés ; non mesuré en déplacement |
| B15 | Forêt dense et structures rocheuses au niveau des démos de référence | 1 | Foret dense et structures rocheuses presentes ; docs/preuves/L2_biomes.md |

## C. Déplacements (Apex, The Forest, Star Citizen)

| ID | Critère vérifiable | Note | Preuve ou état |
|---|---|---|---|
| C1 | Un seul système de déplacement (CharacterMovement + `SandboxCharacter_CMC`) | 2 | 2026-12-13 : le jeu n'utilise que CharacterMovement ; les extensions Mover, ChaosMover et MoverExamples restent activées (9 assets les référencent, voir audit S-003) |
| C2 | Marcher, courir, sprinter, s'accroupir, sauter avec animations fluides (motion matching) | 2 | PIE scripté : course, sprint, accroupi, saut (captures) ; fluidité non jugée en mouvement |
| C3 | Glissade Apex : élan conservé, accélération en descente, direction contrôlable | 2 | rejeu du 13/12 (docs/preuves/rejeu-20261213.md) : glissade 801 puis 641 cm/s ; regle testee (Moves.Slide) |
| C4 | Saut glissé et enchaînements conservant l'élan (slide-hop), contrôle aérien | 2 | rejeu du 13/12 (docs/preuves/rejeu-20261213.md) : saut glisse a 736 cm/s |
| C5 | Rebond mural (wall bounce) | 2 | rejeu du 13/12 (docs/preuves/rejeu-20261213.md) : rebond mural 650 cm/s a l'oppose, vz 426 |
| C6 | Franchissement et rétablissement automatiques (mantle, vault) | 2 | PIE : rebord de 2 m gravi ; mur de 1 m passé, animation de saut d'obstacle non vérifiée |
| C7 | Escalade de parois avec animation dédiée | 2 | rejeu du 13/12 (docs/preuves/rejeu-20261213.md) : 5,6 m gagnes jusqu'en haut du mur, animation vue sur capture |
| C8 | Nage en surface avec animation | 2 | rejeu du 13/12 (docs/preuves/rejeu-20261213.md) : nage en surface 251 cm/s |
| C9 | Nage sous-marine : plonger, remonter, direction 3D, animation, souffle | 2 | rejeu du 13/12 (docs/preuves/rejeu-20261213.md) : plongee a -7,2 m, souffle 0,92, remontee ; rendu sous l'eau defectueux (A6) |
| C10 | EVA en orbite : apesanteur, propulsion 6 axes, combinaison, rentrée et atterrissage | 1 | playtest PIE 2026-12-12 : apesanteur, poussée, rentrée et atterrissage ; pas de combinaison |
| C11 | Ragdoll et relevé | 1 | PIE : ragdoll puis relevé changent d'état ; visuel non contrôlé |
| C12 | Transitions sans à-coups entre tous les états | 1 | Scenario des transitions avec mesure camjump, vehicules en fondu (T018) ; docs/preuves/T018.md |
| C13 | Tenues et accessoires visibles sur le personnage (plusieurs au choix) | 1 | docs/preuves/L2_C13_C15_tenues.md : 5 tenues, 5 accessoires, touche T |
| C14 | Cheveux longs simulés : inertie, collisions, vent | 2 | PIE : coupe longue simulée (captures repos, course, arrêt), vent commun, collisions avec le corps ; 75 000 mèches |
| C15 | Vêtements qui réagissent au vent et au mouvement | 1 | docs/preuves/L2_C13_C15_tenues.md : cape et echarpe simulees, 5,7 deg debout, 61,5 deg en course |
| C16 | Nage procédurale au standard des déplacements à terre : posture, battements et bras liés à la vitesse et à la direction, transitions continues, réponse à la houle et au courant | 1 | docs/preuves/L2_C16_nage.md : sur-place au repos, nage horizontale a 2,5 m/s, crawl alterne avec roulis a 4 m/s ; couche procedurale PlanetSwim + CR_PlanetSwim, 7 essais Swim verts (ba14629) |

## D. Véhicules et échelle planétaire

| ID | Critère vérifiable | Note | Preuve ou état |
|---|---|---|---|
| D1 | Véhicule terrestre pilotable (Chaos) | 2 | rejeu du 13/12 (docs/preuves/rejeu-20261213.md) : tout-terrain 1879 cm/s |
| D2 | Véhicule marin | 2 | rejeu du 13/12 (docs/preuves/rejeu-20261213.md) : bateau 2568 cm/s cap au large (modele provisoire) |
| D3 | Véhicule volant | 2 | rejeu du 13/12 (docs/preuves/rejeu-20261213.md) : avion en vol a 245 m (modele provisoire) |
| D4 | Véhicule hybride (sustentation et vol) | 2 | rejeu du 13/12 (docs/preuves/rejeu-20261213.md) : hybride 3222 cm/s puis vol (modele provisoire) |
| D5 | Monter et descendre de chaque véhicule sans blocage | 2 | playtest PIE 2026-12-12 : montée et descente des cinq véhicules |
| D6 | Tour complet de la planète sans perte de gravité ni chute sous le sol | 2 | 8cce3ef docs/preuves/T184.md : vol jeu autonome 100 km, 169 km a 520 m/s, hauteur sol min 884 m, aucune perte de gravite ni chute, 178 recentrages, trame max 53,7 ms |
| D7 | Passage continu sol → orbite → sol, sans chargement | 1 | Aller-retour sol-orbite-sol en hybride sans chargement (T022) ; docs/preuves/T022.md |
| D8 | Dérapage contrôlable au frein à main sur les véhicules terrestres | 2 | playtest PIE 2026-12-12 : même virage, dérive 6 degrés sans frein à main, 35 avec |
| D9 | Personnage assis et visible dans chaque véhicule, entrée et sortie animées | 1 | PIE 2026-12-12 : conducteur assis visible dans le buggy (capture), voiture de sport vitres opaques ; un pied dépasse ; bateau, avion, hybride sans cockpit ; entrée/sortie non animées |
| D10 | Vélo, moto, voiture, course, buggy, hélicoptère, avion, vaisseau, bateau, sous-marin, avec intérieur | 1 | L3_D10_vehicules.md : velo, moto, voiture, helicoptere, sous-marin conduits en jeu ; formes simples, avion/bateau/hybride sans interieur |
| D11 | Corps à 1 % de leur taille réelle et distances réduites, valeurs vérifiées par des tests et vues en jeu | 1 | L3_espace.md : rayons et distances a 1 % verifies par System.Bodies et lus en jeu |
| D12 | Niveaux de détail en puissances de dix : chaque échelle calculée vite, identique d’un lancement à l’autre (mesuré) | 1 | L3_D12_echelles.md : 8 echelles, moins de 5 ms chacune, empreintes identiques entre deux lancements |
| D13 | Origine flottante : aucun tremblement ni dérive mesurable loin de l’origine, physique stable après un saut | 2 | 8cce3ef : position a 1 m de l'origine au depart, quart de tour et antipode, ecart-type 0 cm ; marche p99 31-42 ms, max 62 ms ; a-coup de teleport 420 ms non isole |
| D14 | Chaque véhicule a sa conduite propre, ses modes de fonctionnement et ses pièces mobiles ; maniabilité, déplacement et comportement mesurés engin par engin | 1 |  |

## E. Interface, performance, qualité

| ID | Critère vérifiable | Note | Preuve ou état |
|---|---|---|---|
| E1 | HUD minimaliste : vitesse, altitude, action contextuelle, oxygène/propulsion si utile | 1 | HUD Slate codé |
| E2 | Au moins 60 images/s en 1080p au sol en forêt sur la machine cible (Arc Pro B60) | 1 | T037-01.json, AgentMode 1080p demande, foret 26,82 ms GPU 25,50 ms, objectif 60 i/s non atteint. |
| E3 | Au moins 60 images/s en vol et en orbite | 1 | T037-02.json AgentMode avion controle 519 m/s 12,23 ms, camera orbitale 150 km 12,44 ms, sans EVA. |
| E4 | Aucun à-coup de plus de 50 ms en se déplaçant (streaming du terrain et de la végétation) | 1 | 432c9bd : jeu autonome 100 km, marche p99 37 ms (2 images > 50 ms, max 52 ms), foret max 61 ms, avion 520 m/s aucune > 50 ms ; aucune > 100 ms |
| E5 | 15 minutes de jeu sans crash ni erreur répétée dans le journal | 1 | docs/preuves/L1.md : perf_soak.sh 900 s a 100 km, -AgentMode, sortie 0 reason ok, 0 erreur ; trame de 1,2-1,5 s a chaque teleportation notee pour plus tard |
| E6 | Aide des touches en jeu, clavier/souris et manette | 1 | touche H |
| E7 | Nanite pour les maillages denses, Niagara et PCG utilisés ; MetaHuman en personnage | 1 | Nanite (végétation) seul |
| E8 | Budgets de tuiles, d’instances, de mémoire et de temps respectés par délestage automatique | 1 | Regulateur a quatre budgets (temps, plantes, tuiles, memoire), essai GovernorBudgets (T048) ; docs/preuves/L1_B9_E14_E8.md |
| E9 | Commandes adaptées automatiquement aux claviers QWERTY et AZERTY (pied et véhicules) | 1 | règle testée (Keys.Layout) ; pas encore essayé sur clavier AZERTY réel |
| E10 | Coûts identifiés par Unreal Insights, fonction par fonction | 2 | Trace Insights exportée et triée par Scripts/agent/insights.ps1 |
| E11 | Menu de lancement : graine réglable, rappel et réglage des contrôles, départ du jeu | 2 | menu vu en jeu, graine appliquée ; clic à la souris et réouverture F10 non essayés, réglage limité à la disposition du clavier |
| E12 | Une même graine redonne le même monde (relief, végétation, météo, placements), aussi depuis la ligne de commande des essais | 2 | test et scenario a graine imposee ; faune et placements futurs a brancher ; la meteo depend du temps ecoule |
| E13 | Panneau d’informations affichable : humidité (air et surfaces), température, déplacement (direction, vitesse), vent, pluie, neige et courant (direction, force), luminosité ; valeurs exactes et testées | 2 | vu à pied ; courant et véhicules non vus ; lux et humidité de l'air sont des estimations de jeu |
| E14 | Touches, sensibilité de la souris et manette réglables depuis le menu, réglages conservés | 1 | Touches et sensibilites reglables dans le menu et conservees (T119) ; docs/preuves/L1_B9_E14_E8.md |
| E15 | Version empaquetée qui démarre hors de l’éditeur et passe les scénarios | 1 | Version empaquetee qui demarre hors editeur et passe deux scenarios (T131) ; docs/preuves/T131.md |

## F. Ingénierie

| ID | Critère vérifiable | Note | Preuve ou état |
|---|---|---|---|
| F1 | Chaque fonctionnalité a une spec avec critères d’acceptation avant son code | 1 | modèle et spec planète |
| F2 | Tests automatisés du domaine qui passent (`test.sh`) | 2 | 2026-12-13 : test.sh 29/29 |
| F3 | Une branche par agent, rebasée puis fusionnée ; `master` compile | 2 | 2026-12-13 : branches agent/claude avancées dans master et main ; build et tests 29/29 |
| F4 | README, changelog et version sémantique tenus et cohérents | 2 | tasks.py check |
| F5 | Sécurité : accès éditeur local seulement, aucun secret dans le dépôt | 2 | liaison 127.0.0.1 et TTL 0 (source UE) ; contrôle des secrets avant commit |
| F6 | Budget de performance défini et mesuré à chaque version | 1 | budget écrit, rien de mesuré |
| F7 | Chaque asset intégré est consigné : source, licence, contrôle visuel | 0 |  |
| F8 | Veille outillée : transcriptions et documentation, compétence réutilisable | 2 | yt.py : 6 transcriptions extraites ; docs/veille/herbe.md |
| F9 | Extensions utiles installées | 2 | claude plugin list : 14 extensions installées et activées |
| F10 | Travail parallèle et reprise sans conflit | 2 | test_coord.py 8/8 ; second agent refusé sur l'éditeur par ue.sh |
| F11 | Cadre utilisable par tout fournisseur et outil d’agent | 1 | 2026-12-13 : essai à froid par Codex, 4/10 : reprise lisible mais bootstrap, suivi des réservations et verify.sh à renforcer |
| F12 | Scénarios rejouables : entrées clavier et souris minutées à pas de temps fixe, métriques vérifiées | 2 | vraies touches AZERTY/QWERTY a pas fixe 60, releves identiques |
| F13 | Une preuve vaut pour une révision précise : clôture refusée si le code a changé (testé) | 2 | test_tasks.py 5/5 ; refus constaté en ligne de commande ; non relu par un autre agent, Content non couvert |
| F14 | Le framework, copié hors du projet, démarre un projet neuf et adopte un projet existant sans écraser de fichier (testé) | 2 | copie hors depot : projet neuf et projet existant d'essai, rien ecrase, desinstallation complete (factory/README.md) |
| F15 | Rétro-ingénierie : tout fichier source couvert ou signalé, chaque exigence sourcée, aucune tâche cochée sans preuve (mesuré contre un projet à réponse connue) | 1 | docs/preuves/T118.md : mesure sur une fonctionnalite ; reste a mesurer sur tout le projet et un second |
| F16 | Toute demande du titulaire est au registre (docs/DEMANDES.md), liée à une exigence, une tâche ou un critère (contrôlé) | 2 | docs/DEMANDES.md controle par tasks.py check |
| F17 | Un changement important n’est clos qu’après la relecture d’un autre agent, et la preuve brute est conservée (contrôlé) | 0 |  |
| F18 | Arrêt forcé en cours de tâche, relais par un autre fournisseur et travail simultané : provoqués et réussis | 0 |  |
| F19 | Sur un projet d’essai, le framework termine une implémentation inachevée puis livre une nouveauté ; build et tests verts | 0 |  |
| F20 | Sur un projet d’essai, l’usine enchaîne seule spécification, réalisation, relecture par un autre fournisseur et correction jusqu’au vert, et s’arrête aux limites fixées (dépense, boucles, chemins) | 0 |  |
| F21 | L’usine installe dans le projet traité les règles DDD, SDD, TDD, SOLID, KISS, DRY, SMART et PDCA, et fait échouer ce qui peut se vérifier (essai avant code, spec avant code, tâche mesurable, preuve et correction notées) | 0 |  |
| F22 | Chaque agent travaille sur sa branche dans son git worktree ; l’usine rebase, fusionne, tient le changelog (Keep a Changelog) et la version sémantique, le tout contrôlé sur un projet d’essai | 0 |  |

## G. Monde vivant : eau, traces, destruction

| ID | Critère vérifiable | Note | Preuve ou état |
|---|---|---|---|
| G1 | Océan à vagues et écume, reflets et lumière changeante | 2 | PIE 2026-12-12 : houle géométrique, écume, reflets (captures sea_*) ; lumière du jour fixe |
| G2 | Eau réactive au personnage, aux objets et au vent | 1 | PIE : bateau -67 à +51 cm et nageur suivent la houle ; pas d'ondes autour des corps |
| G3 | Traces persistantes dans la neige (personnage et véhicules) | 2 | PIE 2026-12-12 : empreintes posées par les pieds animés et ornières du buggy visibles sur neige (captures) ; 192 marques, les plus anciennes s'effacent |
| G4 | Végétation qui s’écarte au passage du joueur et des véhicules | 2 | PIE : touffe couchée sous le joueur et champ entier plié par vent forcé ; arbres non observés séparément |
| G5 | Plantes fauchées par les véhicules, arbres abîmés ou abattus | 1 | docs/preuves/L2_G5_degats.md : plantes couchees sous les vehicules, arbre abattu au choc (0fadd7e) |
| G6 | Certains rochers et falaises destructibles (Chaos) | 1 | docs/preuves/L2_G6_rochers.md : rocher de 3,7 m brise en 6 eclats physiques par une voiture ; sans Geometry Collections ni falaises, T066 reste ouverte (ba20cc9) |
| G7 | Courants marins : houle, vagues de rivage et écume cohérentes | 1 | Courants, écume et rivières en jeu ; vagues de rivage inchangées |
| G8 | Eau transparente à turbidité variable | 2 | PIE après redémarrage : fond visible en rivière et sous l'eau ; matériau réparé |
| G9 | Quatorze biomes distincts et plausiblement répartis (désert, marécage, savane, plaines, hauts plateaux, forêts tropicale, continentale et de montagne, glaciers, pics rocheux, océan, fosses, volcanique, plages) | 2 | test des 15 biomes sur 3 graines ; vus en jeu ; vegetation locale, sans cactus ni palmiers |
| G10 | Climat local : température, soleil, pluie, brouillard et neige selon le biome et le temps | 2 | Vu en jeu avec temps forcé ; pluie sans son, température sans effet sur le personnage |
| G11 | Végétation sous-marine selon la profondeur et la température | 1 | docs/preuves/L2_fonds_marins.md : rochers et herbe marine sous l'eau ; herbe selon profondeur et temperature (essai Sea.Seagrass), 81 essais verts ; haut-fond 9,7 m 6,5 C rochers+herbe, fond 18 m -4 C rochers seuls |
| G12 | Faune marine vivante, des petits bancs aux grands animaux, répartie par biome | 1 | docs/preuves/L2_faune.md : faune dessinee par biome (prairie 382 animaux, savane, desert, marais, foret, plage, mer), quadrupedes qui marchent, oiseaux qui battent des ailes, poissons ; essais Fauna.* verts, 85 essais, gait PASS |
| G13 | Faune terrestre, des insectes aux mastodontes, répartie par biome | 1 | docs/preuves/L2_faune.md : faune dessinee par biome (prairie 382 animaux, savane, desert, marais, foret, plage, mer), quadrupedes qui marchent, oiseaux qui battent des ailes, poissons ; essais Fauna.* verts, 85 essais, gait PASS |
| G14 | Faune volante (insectes, oiseaux, grands planeurs) répartie par biome | 1 | docs/preuves/L2_faune.md : faune dessinee par biome (prairie 382 animaux, savane, desert, marais, foret, plage, mer), quadrupedes qui marchent, oiseaux qui battent des ailes, poissons ; essais Fauna.* verts, 85 essais, gait PASS |
| G15 | Huit états d’eau, de desséché à noyé, et couche de neige : règles par matière, mouillage, séchage, fonte (testés) | 2 | test : huit états, pluie, séchage état par état, neige et fonte, fond par biome ; pas encore visible en jeu |
| G16 | Le sol montre son état : pâli, assombri, brillant, flaques, neige déposée ; fond propre au lieu (désert, marais, berges) | 2 | vu en jeu, états forcés ; sous l'herbe haute le sol se voit peu ; coût non mesuré |
| G17 | La végétation et les roches montrent pluie, neige et sécheresse | 2 | vu en jeu, états forcés ; reflets bleutés sur le tapis bas en trempé ; coût non mesuré |
| G18 | Personnes, animaux, véhicules et objets se mouillent (jusqu’à la ligne d’eau), s’enneigent et sèchent | 1 | personnages : mouillé et enneigé vus en jeu, ligne d'eau testée (pas vue en jeu) ; véhicules : effet faible, rien sur les maillages Nanite (sportive, hybride) ; pas encore d'animaux |
| G19 | Couleur et transparence de l’eau selon la profondeur et le lieu : limpide au large, trouble, verte ou brune en marais, rivière et lac | 2 | vu en jeu ; visibilite mesuree par la regle, pas a l'ecran ; lacs au niveau de la mer |
| G20 | Taille de la planète adaptée : chaque biome et chaque type de relief occupe une étendue praticable, sans perte de fluidité | 2 | T184.md : rayon 100 km, 15 biomes x 3 graines avec segment classe de 400 m, 13 sites terrestres testes en jeu, plage contournable, p99 par site 23,9-42,1 ms. Cinq ecarts statistiques et pics a 112,9 ms conserves pour la suite. |
| G21 | Système solaire explorable : étoile, planètes en orbite, au moins une lune, voyage de l’une à l’autre et atterrissage | 1 | L3_espace.md : lune aller 65 s et retour 46 s, atterrissage, marche, remontee a bord ; mediane 16,7 ms |
| G22 | Types de planètes connus (tellurique, désertique, océanique, glacée, volcanique, à atmosphère dense, géante gazeuse, géante de glace, naine, lune) distincts et tirés de la graine | 1 | L3_espace.md : 8 types vus et parcourus a pied, geantes et etoile vues de loin ; type oceanique teste, pas encore vu en jeu |
| G23 | Orbites et rotations calculées depuis la graine et le temps ; repère du corps le plus influent, changement de repère sans à-coup | 1 | L3_espace.md : orbites et reperes testes ; passage 5,4 ms, image tournee de 0,07 degre au plus |
| G24 | Échauffement à l’entrée atmosphérique selon vitesse et densité de l’air, avec traînée de feu (testé et vu en jeu) | 2 | chute en PIE (captures) ; traits provisoires sans particules ni son, avion non essayé |
| G25 | Plusieurs étoiles et leur galaxie, tirées de la graine, et voyage entre étoiles | 1 | L3_espace.md : 1412 etoiles atteignables, saut de 7 s vers un autre systeme, sortie a pied sur sa planete temperee |

## Historique

| Date | Acquis | Total |
|---|---|---|
| 2026-12-12 | 30 | 78 |
| 2026-12-13 | 47 | 115 |
| 2026-12-14 | 47 | 115 |
| 2026-12-17 | 48 | 115 |
| 2026-12-18 | 48 | 115 |
| 2026-12-19 | 50 | 115 |
| 2026-12-20 | 50 | 115 |
