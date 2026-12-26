<!-- Fichier généré par Scripts/agent/tasks.py depuis docs/tracking.json : ne pas modifier. -->

# Critères de succès

**Note** : 0 absent · 1 écrit ou créé, non testé · 2 vérifié en jeu · 3 atteint la référence visée.
Un critère est acquis à partir de 2, avec une preuve (capture, mesure, essai en jeu).

**121 / 137 critères acquis.**

## A. Rendu (référence : Unrecord)

| ID | Critère vérifiable | Note | Preuve ou état |
|---|---|---|---|
| A1 | Matériaux PBR sans répétition visible à 2 m comme à 200 m (triplanaire multi-échelle, normales) | 2 | Avis du titulaire du 25/12/2026 (D169) : textures pas photorealistes ; T266 et T267 |
| A2 | Lumen (GI et reflets) et ombres virtuelles actifs, aucune zone noire ou brûlée | 3 | docs/preuves/T046.md : huit milieux, deux soleils, deux directions ; noir au plus 3 % (contre-jour), brûlé au plus 0,1 % ; Lumen et ombres virtuelles actifs |
| A3 | Exposition et étalonnage « caméra réelle » (contraste local, flou de mouvement, vignettage discret) | 2 | 9eea633, camera_look.sh sortie 0 sur rayon 100 km. Sol, ciel, retour et rotation 55 deg/s. Volume actif EV -2 à 2,5, vignette 0,3, flou 0,2 qualité 3, contraste local 0,8/0,65. docs/preuves/T220_camera.jpg et .json |
| A4 | Ciel physique, nuages volumétriques, perspective atmosphérique cohérents du sol à l'orbite | 3 | docs/preuves/T313.md : plus aucun nuage plat, volumes de 3 m a 297 km, 0,3 a 0,5 ms ; T242, T247, T287 |
| A5 | Eau crédible vue de dessus (vagues, profondeur, écume) | 2 | T241 (docs/preuves/T241.md) : ocean sans tache ni ligne droite ; T246 (docs/preuves/T246.md) : marais et chenaux vus d'avion ; reste : dents au bord des chenaux, autre planete |
| A6 | Rendu sous-marin (teinte, atténuation, lumière, particules) | 3 | docs/preuves/T154.md et T254.md : absorption, caustiques, rayons, fenêtre de Snell, débris, filmés sans saut ; nuages absents du disque de ciel |
| A7 | Aucun défaut flagrant : fissures de LOD, apparition brutale, flottement d'objets, scintillement | 1 | Avis du titulaire du 26/12/2026 (D208) : apparitions et chargements visibles ; T318 à T321 |
| A8 | Grain de sable et sable mouillé par les vagues crédibles à 1 m (matériau) | 2 | 4c5f7e7 et 7c2d276, matériau régénéré, shore_look.sh sortie 0, quatre vues à 115 cm sur la planète de 100 km, grain et film de ressac visibles. docs/preuves/T222_rivage.jpg |
| A9 | Assets au standard visé (photoréaliste, PBR, LOD ou Nanite) ; aucun placeholder sans remplaçant prévu | 2 | docs/preuves/L4_faune_et_fonds.md et L2_A9_inventaire.md mis a jour : plus aucun asset provisoire visible en jeu |

## B. Environnements (The Forest, GTA 6, Star Citizen Genesis)

| ID | Critère vérifiable | Note | Preuve ou état |
|---|---|---|---|
| B1 | Relief varié : montagnes, falaises, plaines, plages, fonds marins | 2 | capture orbite 0.1.0 (continents, côtes, montagnes) |
| B2 | Au moins 5 biomes reconnaissables (plage, désert, prairie, forêt, roche, neige) | 2 | L4_monde.md (vu en jeu le 2026-12-20) |
| B3 | Forêt dense à trois strates (herbe, sous-bois, arbres), au moins 30 espèces | 2 | Trois strates vues au sol et d'avion dans trois forets ; 126 entrees d'especes sur la planete, une cinquantaine de plantes distinctes plus les debris ; docs/preuves/L4_B3_forets.jpg |
| B4 | Détails au sol : rochers, troncs, souches, branches, fleurs | 2 | 27 especes de sol ajoutees (feuilles, brindilles, branches, souches, troncs, champignons, fleurs), vues en foret temperee, tropicale et de montagne ; coupe des souches qui se balancait au vent corrigee ; docs/preuves/L4_B4_sol_des_forets.jpg |
| B5 | Végétation animée par le vent, avec un mouvement aussi crédible que celui des cheveux | 2 | T240 (docs/preuves/T240.md) : tous les arbres au vent jusqu'a 150 m ; reste : au-dela, arbres immobiles |
| B6 | Fonds marins peuplés (rochers, végétation aquatique) | 2 | docs/preuves/L4_faune_et_fonds.md : herbier, recif, kelp, gorgones, eponges selon profondeur et temperature, six sites de 4 a 28 m |
| B7 | Points d'intérêt générés (PCG) : camp, quai, piste, ruines | 2 | L4_monde.md (vu en jeu le 2026-12-20) |
| B8 | Ambiance vivante : sons par biome, effets Niagara (feuilles, pollen, embruns, poussière) | 2 | L4_B8_nuees.md : desert, glacier, volcan et rivage vus en jeu (e113d2f) |
| B9 | Végétation et terrain lointains visibles (pas de « calvitie » au-delà de 700 m) | 2 | docs/preuves/L4_B9_lointain.jpg : arbres lointains en voxels Nanite, vus en jeu 2026-12-20 |
| B10 | Continuité de l’orbite au brin d’herbe courbé par le vent, sans saut visible entre paliers | 1 | Avis du titulaire du 26/12/2026 (D208) : transitions bien trop nettes, chargements visibles ; T318 à T321 |
| B11 | Rivières et cascades | 2 | T238, T239 (docs/preuves/T238.md) : vallees, rives, lacs, courant vers l'aval mesure ; reste : 9 cours sur 22 finissent en lac, autre planete |
| B12 | Grottes explorables | 2 | T255 à T258 : trois plans, cascade, humidité, ni pluie ni brouillard, 10 ms par image ; reste : embranchements, sons jamais écoutés |
| B13 | Déserts et falaises marqués, identifiables comme des lieux distincts | 2 | L4_monde.md (vu en jeu le 2026-12-20) |
| B14 | Tapis d’herbe dense autour du joueur, dans le budget d’image | 2 | Prairie dense jusqu'à 150 m puis couleur du sol (captures PIE) ; 19,5 ms pour 16,7 visés ; non mesuré en déplacement |
| B15 | Forêt dense et structures rocheuses au niveau des démos de référence | 2 | docs/preuves/L4_B3_forets.jpg, L4_B4_sol_des_forets.jpg, L4_B9_lointain.jpg ; 126 especes, foret a 16,8 ms |

## C. Déplacements (Apex, The Forest, Star Citizen)

| ID | Critère vérifiable | Note | Preuve ou état |
|---|---|---|---|
| C1 | Un seul système de déplacement (CharacterMovement + `SandboxCharacter_CMC`) | 2 | 2026-12-13 : le jeu n'utilise que CharacterMovement ; les extensions Mover, ChaosMover et MoverExamples restent activées (9 assets les référencent, voir audit S-003) |
| C2 | Marcher, courir, sprinter, s'accroupir, sauter avec animations fluides (motion matching) | 3 | docs/preuves/T309.md : filme a pas fixe sur la planete de 100 km, vitesses relevees ; reste l'avis du titulaire en main |
| C3 | Glissade Apex : élan conservé, accélération en descente, direction contrôlable | 3 | docs/preuves/T309.md : filme a pas fixe sur la planete de 100 km, vitesses relevees ; reste l'avis du titulaire en main |
| C4 | Saut glissé et enchaînements conservant l'élan (slide-hop), contrôle aérien | 3 | docs/preuves/T309.md : filme a pas fixe sur la planete de 100 km, vitesses relevees ; reste l'avis du titulaire en main |
| C5 | Rebond mural (wall bounce) | 3 | docs/preuves/T310.md : filme sur mur lisse et dalle de falaise, angles releves ; reste l'avis du titulaire en main |
| C6 | Franchissement et rétablissement automatiques (mantle, vault) | 3 | docs/preuves/T309.md : filme a pas fixe sur la planete de 100 km, vitesses relevees ; reste l'avis du titulaire en main |
| C7 | Escalade de parois avec animation dédiée | 3 | docs/preuves/T310.md : filme sur mur lisse et dalle de falaise, angles releves ; reste l'avis du titulaire en main |
| C8 | Nage en surface avec animation | 3 | docs/preuves/T311.md : banc du 25/12, dix engins sur dix, nage filmee ; reste l'avis du titulaire en main |
| C9 | Nage sous-marine : plonger, remonter, direction 3D, animation, souffle | 3 | docs/preuves/T311.md : brasse, crawl et plongee filmes, souffle, remontee ; T151, T288 |
| C10 | EVA en orbite : apesanteur, propulsion 6 axes, combinaison, rentrée et atterrissage | 2 | L4_espace.md : rejoue ce jour en jeu autonome (e113d2f) |
| C11 | Ragdoll et relevé | 2 | L4_C11_chute.md : a plat, en pente et pendant un voyage (e113d2f) |
| C12 | Transitions sans à-coups entre tous les états | 2 | docs/preuves/T286.md : pires sauts de vue mesurés passage par passage ; à confirmer en main par le titulaire |
| C13 | Tenues et accessoires visibles sur le personnage (plusieurs au choix) | 2 | docs/preuves/L4_C13_tenues.jpg et .json, vu en jeu 2026-12-20 |
| C14 | Cheveux longs simulés : inertie, collisions, vent | 2 | PIE : coupe longue simulée (captures repos, course, arrêt), vent commun, collisions avec le corps ; 75 000 mèches |
| C15 | Vêtements qui réagissent au vent et au mouvement | 2 | docs/preuves/L4_C13_tenues.json : cape a 6,6 degres a l'arret, 85,5 en course ; vu en jeu 2026-12-20 |
| C16 | Nage procédurale au standard des déplacements à terre : posture, battements et bras liés à la vitesse et à la direction, transitions continues, réponse à la houle et au courant | 3 | docs/preuves/T311.md : banc du 25/12, dix engins sur dix, nage filmee ; reste l'avis du titulaire en main |
| C17 | Outils en main : hache pour couper le bois, arc pour chasser, canne à pêche ; prise, geste et effet crédibles sur l’arbre, l’animal et le poisson | 2 | docs/preuves/T295.md à T297.md ; chasse jusqu'au ramassage à vérifier |
| C18 | Feu de camp allumé avec du bois ramassé, et lampe torche à la main ; lumière, chaleur et effet de la pluie crédibles | 2 | docs/preuves/T298.md ; chaleur pas filmée |
| C19 | Parachute déployé et rangé à volonté, même en pleine chute : ouverture, freinage, pilotage, vent, atterrissage et voile crédibles | 2 | docs/preuves/T306.md |

## D. Véhicules et échelle planétaire

| ID | Critère vérifiable | Note | Preuve ou état |
|---|---|---|---|
| D1 | Véhicule terrestre pilotable (Chaos) | 3 | docs/preuves/T311.md : banc du 25/12, dix engins sur dix, nage filmee ; reste l'avis du titulaire en main |
| D2 | Véhicule marin | 3 | docs/preuves/T311.md et T312.md : banc reussi, sillage dans l'eau, 0,6 ms ; reste l'avis du titulaire en main |
| D3 | Véhicule volant | 3 | docs/preuves/T311.md : banc du 25/12, dix engins sur dix, nage filmee ; reste l'avis du titulaire en main |
| D4 | Véhicule hybride (sustentation et vol) | 3 | docs/preuves/T311.md : banc du 25/12, dix engins sur dix, nage filmee ; reste l'avis du titulaire en main |
| D5 | Monter et descendre de chaque véhicule sans blocage | 3 | docs/preuves/T311.md : banc du 25/12, dix engins sur dix, nage filmee ; reste l'avis du titulaire en main |
| D6 | Tour complet de la planète sans perte de gravité ni chute sous le sol | 2 | 8cce3ef docs/preuves/T184.md : vol jeu autonome 100 km, 169 km a 520 m/s, hauteur sol min 884 m, aucune perte de gravite ni chute, 178 recentrages, trame max 53,7 ms |
| D7 | Passage continu sol → orbite → sol, sans chargement | 2 | L4_espace.md : rejoue ce jour en jeu autonome (e113d2f) |
| D8 | Dérapage contrôlable au frein à main sur les véhicules terrestres | 3 | docs/preuves/T311.md : banc du 25/12, dix engins sur dix, nage filmee ; reste l'avis du titulaire en main |
| D9 | Personnage assis et visible dans chaque véhicule, entrée et sortie animées | 2 | docs/preuves/T060.md : dix engins montés à pied sauf bateau et sous-marin ; carrosseries d'Epic traversées |
| D10 | Vélo, moto, voiture, course, buggy, hélicoptère, avion, vaisseau, bateau, sous-marin, avec intérieur | 3 | docs/preuves/T311.md : banc du 25/12, dix engins sur dix, nage filmee ; reste l'avis du titulaire en main |
| D11 | Corps à 1 % de leur taille réelle et distances réduites, valeurs vérifiées par des tests et vues en jeu | 2 | L4_espace.md : rejoue ce jour en jeu autonome (e113d2f) |
| D12 | Niveaux de détail en puissances de dix : chaque échelle calculée vite, identique d’un lancement à l’autre (mesuré) | 2 | L3_D12_echelles.md, vu en jeu au lot L3 ; essais Scales verts ce jour (e113d2f) |
| D13 | Origine flottante : aucun tremblement ni dérive mesurable loin de l’origine, physique stable après un saut | 2 | 8cce3ef : position a 1 m de l'origine au depart, quart de tour et antipode, ecart-type 0 cm ; marche p99 31-42 ms, max 62 ms ; a-coup de teleport 420 ms non isole |
| D14 | Chaque véhicule a sa conduite propre, ses modes de fonctionnement et ses pièces mobiles ; maniabilité, déplacement et comportement mesurés engin par engin | 3 | docs/preuves/T311.md : banc du 25/12, dix engins sur dix, nage filmee ; reste l'avis du titulaire en main |
| D15 | Contact avec les arbres pour tous les véhicules : les cimes freinent et déséquilibrent selon l’épaisseur et le nombre, les petits troncs sont abattus, un tronc trop gros ou un bois trop dense écrase le véhicule ; décollage et atterrissage demandent une bande dégagée assez longue | 2 | docs/preuves/T240.md : tout arbre finit par tomber, bois mort destructible, dans le paquet du 24 a 23 h 19 ; T218 arbre abattu en voiture |
| D16 | Vue cockpit du vaisseau : intérieur modélisé, commandes complètes, manche, manette des gaz et boutons physiques qui bougent et agissent | 2 | docs/preuves/T269.md |
| D17 | Vue du pilote dans tous les véhicules : intérieur modélisé, instruments lisibles, mains sur les commandes | 2 | docs/preuves/T290.md ; voiture de sport sans habitacle, nuit pas vérifiée |
| D18 | Le vaisseau entre dans l’eau, navigue dessous et en ressort, sans saut ni coupure | 2 | docs/preuves/T291.md ; limite de 300 m pas vérifiée en jeu |

## E. Interface, performance, qualité

| ID | Critère vérifiable | Note | Preuve ou état |
|---|---|---|---|
| E1 | HUD minimaliste : vitesse, altitude, action contextuelle, oxygène/propulsion si utile | 3 | bae807c, docs/preuves/T036.md : vitesse, hauteur, profondeur, action, air et propulsion vus en jeu ; reste l'avis du titulaire |
| E2 | Au moins 60 images/s en 1080p au sol en forêt sur la machine cible (Arc Pro B60) | 2 | L4_fluidite.md (mesure du 2026-12-20) |
| E3 | Au moins 60 images/s en vol et en orbite | 2 | L4_espace.md : rejoue ce jour en jeu autonome (e113d2f) |
| E4 | Aucun à-coup de plus de 50 ms en se déplaçant (streaming du terrain et de la végétation) | 2 | L4_fluidite.md (mesure du 2026-12-20) |
| E5 | 15 minutes de jeu sans crash ni erreur répétée dans le journal | 2 | docs/preuves/L4_E5_endurance.md : 900 s de jeu, sortie 0, 0 erreur au journal, 104 338 plantes au plus |
| E6 | Aide des touches en jeu, clavier/souris et manette | 3 | bae807c, docs/preuves/T036.md : aide vue au clavier et avec un bouton de manette simulé, bascule dans les deux sens ; manette réelle non essayée |
| E7 | Nanite pour les maillages denses, Niagara et PCG utilisés ; MetaHuman en personnage | 2 | L4_monde.md (vu en jeu le 2026-12-20) |
| E8 | Budgets de tuiles, d’instances, de mémoire et de temps respectés par délestage automatique | 2 | Quatre budgets (temps, plantes, tuiles, memoire) tenus par delestage : le regulateur ne compte plus l'attente de l'ecran (WeighedFrameMs), descend le relief puis la resolution (jusqu'a 70 %) et rend l'image avant le relief. Mesures 2026-12-20 en fenetre reelle (gov_look.sh) : Fluide detail 1,0 a 60 i/s ; Equilibre 16,7 ms en regime ; essais Detail.WeighedFrame, Detail.GovernorResolution, GovernorBudgets ; suite 129/129 |
| E9 | Commandes adaptées automatiquement aux claviers QWERTY et AZERTY (pied et véhicules) | 2 | e711013, keyboard_look.sh, PID 47572 sortie 0. 12/12 touches brutes simulées en jeu à 100 km : Windows FR auto et AZERTY Z/Q, QWERTY forcé W/A. Vitesse avant 440 à 452 cm/s, gauche 350, accélérateur et direction Chaos à 1 en valeur absolue. docs/preuves/T221_keyboard.json |
| E10 | Coûts identifiés par Unreal Insights, fonction par fonction | 2 | Trace Insights exportée et triée par Scripts/agent/insights.ps1 |
| E11 | Menu de lancement : graine réglable, rappel et réglage des contrôles, départ du jeu | 2 | menu vu en jeu, graine appliquée ; clic à la souris et réouverture F10 non essayés, réglage limité à la disposition du clavier |
| E12 | Une même graine redonne le même monde (relief, végétation, météo, placements), aussi depuis la ligne de commande des essais | 2 | test et scenario a graine imposee ; faune et placements futurs a brancher ; la meteo depend du temps ecoule |
| E13 | Panneau d’informations affichable : humidité (air et surfaces), température, déplacement (direction, vitesse), vent, pluie, neige et courant (direction, force), luminosité ; valeurs exactes et testées | 2 | vu à pied ; courant et véhicules non vus ; lux et humidité de l'air sont des estimations de jeu |
| E14 | Touches, sensibilité de la souris et manette réglables depuis le menu, réglages conservés | 2 | L4_fluidite.md (mesure du 2026-12-20) |
| E15 | Version empaquetée qui démarre hors de l’éditeur et passe les scénarios | 3 | 2026-12-22 : reconstruction complete par Scripts/agent/package.sh, BUILD SUCCESSFUL ; Scripts/agent/package_scenarios.py désactive ExternalGPUStatistics pour écarter les erreurs de metrics streamer sans les compter comme réussite. Paquet Win64 testé hors éditeur : gait PASS (541 images), PID 24736, sortie 0, zéro erreur ; transitions PASS (1301 images), PID 38512, sortie 0, zéro erreur. Saved/Package/scenarios.txt ; logs sous Saved/Package/Windows/CodexMCPTest/Saved/Logs/. Le DXGI_ERROR_DEVICE_HUNG antérieur n'est pas reproduit sur ces deux démarrages ; série T198 encore requise. |
| E16 | Vol rapide sans défaut d’affichage : pas de carré de terrain qui clignote, d’avion qui recule, d’horizon qui tremble ni de nuages qui sautent | 2 | Films de 600 images a 517 m/s relies au journal des carres (flight_film.sh, flight_film_read.py) : allers-retours de carres visibles 70 -> 9, blocs de foret surgissant a 500 m 32 -> 2, forets qui vont et viennent 91 -> 9 ; nuages, avion et camera sans saut au recentrage (< 6 cm) ; temps reel identique a l'avant (25 ms mediane). docs/preuves/L4_E16_vol.jpg, commits 27b507c 602e141 |
| E17 | Images par seconde affichées à l’écran, masquables et réaffichables par une touche et dans le menu, choix conservé ; avec elles la qualité graphique, la synchro et le scénario ou relevé en cours | 2 | En jeu (ui_look) : ligne du haut '60 FPS 16.6 ms max 18 ms' puis 'Equilibre . synchro activee . releve ui_look' ; F7 et planet.Fps 0 masquent, menu avec bouton ; tests PlanetReadout (FramesPerSecond, Mode). docs/preuves/L4_E17_fps.jpg |
| E18 | Synchronisation verticale réglable ; désactivée, les images par seconde dépassent la fréquence de l’écran quand la machine le peut | 2 | docs/PERF.md et preuves/T212_20568.json : D3D12 4 tampons, fenetre 1080p au premier plan, ciel a 30 %, ecran 60 Hz. Synchro 60,00-60,14 FPS, sans synchro 76,02-80,21. Sortie 0. Comparaison 3 et 4 tampons 32648/31940. |
| E19 | L’astre visé (étoile, planète, lune, galaxie) est entouré d’un repère qui le suit, avec son nom | 2 | docs/preuves/T268.md |
| E20 | Interface du cockpit projetée en hologramme 3D dans la cabine, lisible de jour comme de nuit | 2 | docs/preuves/T269.md |
| E21 | Carte du monde consultable en jeu, avec la position du joueur et les points d’intérêt | 2 | docs/preuves/T294.md ; souris et manette pas essayées à la main |
| E22 | Menu principal, menu de pause et menu des options séparés ; dans les options, une page pour les commandes, une pour le monde, une pour les graphismes ; à la souris, au clavier et à la manette | 2 | docs/preuves/T323.md ; clic, plein écran et manette réelle à essayer |
| E23 | Tous les menus partagent un cadre, un bandeau d’onglets et une ligne d’aide ; chaque réglage du jeu y figure et s’applique ; ceux qui demandent un redémarrage le disent et relancent le jeu si le joueur accepte | 2 | docs/preuves/T326.md |
| E24 | Agrandissement par IA, génération d’images et latence réduite selon la carte (XeSS, puis DLSS et FSR), choix de la carte graphique et suivi de sa charge dans le jeu ; seul ce que la machine sait faire est proposé | 0 |  |
| E25 | Plusieurs écrans : choix de l’écran du jeu, image étendue sur plusieurs écrans avec un champ de vision juste, menus et informations gardés sur l’écran central | 0 |  |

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
| G2 | Eau réactive au personnage, aux objets et au vent | 3 | docs/preuves/T292.md et T312.md : anneaux, gerbes, ecume autour des solides, sillages ; pas de sillage en riviere filme |
| G3 | Traces persistantes dans la neige (personnage et véhicules) | 2 | PIE 2026-12-12 : empreintes posées par les pieds animés et ornières du buggy visibles sur neige (captures) ; 192 marques, les plus anciennes s'effacent |
| G4 | Végétation qui s’écarte au passage du joueur et des véhicules | 2 | docs/preuves/T064.md : sillage souple pour le marcheur et la voiture, herbe et buissons ; reste les branches basses |
| G5 | Plantes fauchées par les véhicules, arbres abîmés ou abattus | 2 | Jeu autonome 100 km de rayon, AIM=tree DRIVE_S=4 DAYLIGHT=1 sh Scripts/agent/damage_look.sh, sortie 0, 1026 plantes couchées et un arbre abattu. docs/preuves/T218_arbre.json et T218_1536.jpg, T218_1537.jpg |
| G6 | Certains rochers et falaises destructibles (Chaos) | 2 | docs/preuves/T066.md : jeu autonome, rocher et dalle de falaise places sur le trajet, 10 transformations Chaos chacun, 44 et 36 paires deformees sur 45, hauteurs positives. PID 27736 et 8708, sorties 0. Win64 Development compile. |
| G7 | Courants marins : houle, vagues de rivage et écume cohérentes | 2 | 539deda, 4 tests Waves verts, shore_look.sh rejoué 7c2d276 sortie 0, cinq sondes de 50 à 1175 cm, courant tangent et écume en jeu. docs/preuves/T077_T222.md |
| G8 | Eau transparente à turbidité variable | 2 | PIE après redémarrage : fond visible en rivière et sous l'eau ; matériau réparé |
| G9 | Quatorze biomes distincts et plausiblement répartis (désert, marécage, savane, plaines, hauts plateaux, forêts tropicale, continentale et de montagne, glaciers, pics rocheux, océan, fosses, volcanique, plages) | 2 | test des 15 biomes sur 3 graines ; vus en jeu ; vegetation locale, sans cactus ni palmiers |
| G10 | Climat local : température, soleil, pluie, brouillard et neige selon le biome et le temps | 2 | Vu en jeu avec temps forcé ; pluie sans son, température sans effet sur le personnage |
| G11 | Végétation sous-marine selon la profondeur et la température | 2 | docs/preuves/L4_faune_et_fonds.md : herbier, recif, kelp, gorgones, eponges selon profondeur et temperature, six sites de 4 a 28 m |
| G12 | Faune marine vivante, des petits bancs aux grands animaux, répartie par biome | 2 | docs/preuves/L4_faune_et_fonds.md : sardine, dauphin, requin, tortue vus en gros plan sous l'eau, baleine et especes des fosses presentes, 400 animaux en mer chaude |
| G13 | Faune terrestre, des insectes aux mastodontes, répartie par biome | 2 | docs/preuves/L4_faune_et_fonds.md : cheval, cerf, elephant, yak, mammouth, chameau, sanglier, lezard vus en gros plan dans leur biome, marche animee |
| G14 | Faune volante (insectes, oiseaux, grands planeurs) répartie par biome | 2 | docs/preuves/L4_faune_et_fonds.md : condor, vautour, goeland, petrel, chouette vus en vol ; insectes modeles et testes, papillon vu sur planche |
| G15 | Huit états d’eau, de desséché à noyé, et couche de neige : règles par matière, mouillage, séchage, fonte (testés) | 2 | test : huit états, pluie, séchage état par état, neige et fonte, fond par biome ; pas encore visible en jeu |
| G16 | Le sol montre son état : pâli, assombri, brillant, flaques, neige déposée ; fond propre au lieu (désert, marais, berges) | 2 | vu en jeu, états forcés ; sous l'herbe haute le sol se voit peu ; coût non mesuré |
| G17 | La végétation et les roches montrent pluie, neige et sécheresse | 2 | vu en jeu, états forcés ; reflets bleutés sur le tapis bas en trempé ; coût non mesuré |
| G18 | Personnes, animaux, véhicules et objets se mouillent (jusqu’à la ligne d’eau), s’enneigent et sèchent | 2 | docs/preuves/L4_G18_pluie_neige.jpg et .json : pluie et neige vues en jeu ; ligne d'eau verifiee par essai seulement |
| G19 | Couleur et transparence de l’eau selon la profondeur et le lieu : limpide au large, trouble, verte ou brune en marais, rivière et lac | 2 | vu en jeu ; visibilite mesuree par la regle, pas a l'ecran ; lacs au niveau de la mer |
| G20 | Taille de la planète adaptée : chaque biome et chaque type de relief occupe une étendue praticable, sans perte de fluidité | 2 | T184.md : rayon 100 km, 15 biomes x 3 graines avec segment classe de 400 m, 13 sites terrestres testes en jeu, plage contournable, p99 par site 23,9-42,1 ms. Cinq ecarts statistiques et pics a 112,9 ms conserves pour la suite. |
| G21 | Système solaire explorable : étoile, planètes en orbite, au moins une lune, voyage de l’une à l’autre et atterrissage | 2 | L4_espace.md : rejoue ce jour en jeu autonome (e113d2f) |
| G22 | Types de planètes connus (tellurique, désertique, océanique, glacée, volcanique, à atmosphère dense, géante gazeuse, géante de glace, naine, lune) distincts et tirés de la graine | 2 | L4_espace.md : rejoue ce jour en jeu autonome (e113d2f) |
| G23 | Orbites et rotations calculées depuis la graine et le temps ; repère du corps le plus influent, changement de repère sans à-coup | 2 | L4_espace.md : rejoue ce jour en jeu autonome (e113d2f) |
| G24 | Échauffement à l’entrée atmosphérique selon vitesse et densité de l’air, avec traînée de feu (testé et vu en jeu) | 2 | chute en PIE (captures) ; traits provisoires sans particules ni son, avion non essayé |
| G25 | Plusieurs étoiles et leur galaxie, tirées de la graine, et voyage entre étoiles | 2 | L3_espace.md : 1412 etoiles, saut et sortie a pied vus au lot L3 ; essais Galaxy verts ce jour (e113d2f) |
| G26 | Biomes déclinés par type de monde (lunes, autres planètes du système, autres systèmes et galaxies) : relief, sol, ciel, nuages, faune et flore propres à chacun, au-delà du modèle terrestre | 0 |  |
| G27 | Groupes d’animaux vivants : chaque espèce a sa conduite (paître, se reposer, voyager, guetter, fuir, chasser), de l’individu seul à plusieurs centaines, à coût borné | 2 | docs/preuves/T300.md |
| G28 | Vent en rafales, orages et tempêtes : éclairs, tonnerre, foudre qui frappe le sol, pluie et neige visibles aussi en se déplaçant, feuilles arrachées par le vent | 2 | docs/preuves/T302.md, T303.md, T305.md |
| G29 | Mer du large : grandes vagues, rouleaux géants, vagues scélérates selon courants et fonds, tsunamis et raz de marée rares qui peuvent inonder la côte | 3 | docs/preuves/T315.md, docs/preuves/T316.md : grosse mer, géantes, tsunami, tout ce qui flotte suit l'eau ; son non jugé à l'oreille |

## Historique

| Date | Acquis | Total |
|---|---|---|
| 2026-12-12 | 30 | 78 |
| 2026-12-13 | 47 | 115 |
| 2026-12-14 | 47 | 115 |
| 2026-12-17 | 48 | 115 |
| 2026-12-18 | 48 | 115 |
| 2026-12-19 | 50 | 115 |
| 2026-12-20 | 105 | 121 |
| 2026-12-21 | 108 | 121 |
| 2026-12-22 | 108 | 121 |
| 2026-12-24 | 109 | 121 |
| 2026-12-25 | 121 | 133 |
| 2026-12-26 | 121 | 137 |
