# Évaluation de l'étude « Échelle cosmique », section par section

Exigences R131 et R132, tâches T276 (lecture) et T277 (essais). Une ligne par idée utile ou contestée du document technique v23.

**Verdicts** : *acquis* (le jeu le fait déjà) · *reprendre* (utile, à coder) · *tester* (à valider ou réfuter par un essai) · *écarter* (raison donnée) · *réfuté* (calcul ou essai contraire).
**Contrôle** : *calcul* (refait à la main), *essai* (code qui tourne), *lu* (seulement lu).

## Avancement de la lecture
- [x] §1 à §7 (2026-12-25)
- [x] §8 à §12 (2026-12-25)
- [x] §13 à §15 (2026-12-25)
- [x] §16 et §17 (2026-12-25)
- [x] §18 et §19 (2026-12-25)
- [x] §20 et §21 (2026-12-25)
- [x] §22 à §23.6 (2026-12-25)
- [x] §23.7 à §24 (2026-12-25)
- [x] §25 à §28.4 (2026-12-25)
- [x] §28.5 à §32, annexes, historique (parcouru) (2026-12-25)
- [ ] historique : la fin est parcourue, pas lue ligne à ligne

## §1 Contraintes du moteur
| Idée | Verdict | Contrôle | Pour le jeu |
|---|---|---|---|
| Pas des nombres : 0,6 mm à 10 km et 64 cm à 10 000 km en simple précision ; 2 cm à 10¹⁴ m en double | acquis | calcul, juste | Le point de vue reste près de l'origine (`Recenter`) |
| Seuils fixes du moteur (10⁻⁴ et 10⁻⁸ unité) qui faussent les petites longueurs | acquis | déjà rencontré | Même piège que nos directions voisines (`FPlanetHydrology::Tiny`) |
| Rester en 5.8 | écarter | fait | Les fichiers enregistrés en 5.9 ne se rouvrent pas en 5.8 |
| Cœur de calcul sans objets du moteur | acquis en partie | lu | `PlanetShape`, `PlanetSystem`, `PlanetGalaxy`, `PlanetFauna` sont des fonctions pures ; elles gardent les types mathématiques d'Unreal |
| Splats gaussiens de la 5.9 pour nébuleuses et galaxies proches | tester | lu | Expérimental : essai à part, coût et rendu |
| Lumen Lite, MegaLights, instances PCG créées par la carte graphique | tester | lu | Le sol est à 23–26 ms en savane pour 16,7 visés (E2) |

## §2 et §3 Échelles et unités
| Idée | Verdict | Contrôle | Pour le jeu |
|---|---|---|---|
| Calculer par puissances de deux, afficher en puissances de dix | reprendre | calcul | `PlanetScales` nomme déjà les échelles ; affichage à unifier (HUD, carte, hologramme) |
| Unités astronomiques seulement à l'affichage | acquis | lu | |

## §4 Strates et coordonnées
| Idée | Verdict | Contrôle | Pour le jeu |
|---|---|---|---|
| Adresse de 128 bits par axe | écarter | calcul | Secteur entier de 64 bits × 10¹³ cm = 9 × 10²⁹ m, au-delà de l'univers observable (8,7 × 10²⁶ m), au pas de 0,002 cm |
| Rapprochement des astres par une fonction logarithmique, taille apparente et ordre conservés | tester | calcul, bornes justes | À comparer à la règle de `PlanetSystemView` : ordre des distances et précision de profondeur |
| Seuils d'aller et de retour écartés d'une demi-décade | reprendre | lu | À vérifier sur nos bascules (corps de référence, air et espace, niveaux de détail) |
| Strates micro (S−1) et champ (S3) | tester plus tard | lu | Demande une décision du titulaire sur les échelles visées |

## §5 Octree et cartes
| Idée | Verdict | Contrôle | Pour le jeu |
|---|---|---|---|
| Critère de raffinement par erreur à l'écran, en pixels | tester | calcul, juste | Notre découpe suit la distance ; comparer nombre de carreaux à qualité égale |
| Volume à 1 pixel irréaliste (3,3 milliards de cellules par niveau) | validé | calcul | Confirme nos nuages à pas réduit |
| Graine directe par mélange de 64 bits (SplitMix64) | **validé, à reprendre** | essai | Voir « Tirages de graines voisines » plus bas |
| Bruit calculé sur la grille entière plus un décalage local | tester | lu | Supprime la perte de précision loin de l'origine et le hachage `frac(sin())` des matériaux |
| Une seule atmosphère complète, les autres par une formule de limbe | acquis en partie | calcul, juste | Hauteur d'échelle et masse d'air au ras du sol : à reprendre pour les autres planètes |
| Cartes résiduelles, arbre à 64 enfants | écarter pour l'instant | lu | Rien n'est stocké chez nous ; utile seulement si la génération passe sur la carte graphique |

## §6 et §7 Table des échelles, zoom continu
| Idée | Verdict | Contrôle | Pour le jeu |
|---|---|---|---|
| Table des 38 puissances de dix avec un objet par échelle | reprendre | lu | Sert d'objet étalon à côté de l'astre visé et sur la carte |
| Vitesse de zoom : une puissance de dix par durée fixe | reprendre | lu | Carte et vol orbital |

## §8 Génération
| Idée | Verdict | Contrôle | Pour le jeu |
|---|---|---|---|
| Compte d'un parent partagé exactement entre ses enfants, en entiers | reprendre si l'on ajoute des amas ou d'autres galaxies | lu | Notre galaxie teste chaque case : suffisant autour du joueur, trop lent à l'échelle d'une galaxie entière |
| Masses d'étoiles selon Kroupa : 76 % sous 0,5 Soleil, 14 % de 0,5 à 1, 9,7 % au-dessus, 0,64 % au-dessus de 8 ; moyenne 0,59 | validé | calcul, juste | `StarMass` tire moitié entre 0,15 et 0,6, moitié entre 0,6 et 1,9 : trop peu de naines rouges, aucune étoile bleue. **Remplacé le 2026-12-25** (T278) |
| Luminosité par morceaux selon la masse | reprendre | lu | Le jeu emploie M^3,5 partout, donc trop sombre sous 0,43 Soleil (3,6 fois à 0,1) |
| Étoiles mortes selon l'âge (naines blanches, étoiles à neutrons, trous noirs) | reprendre plus tard | lu | Aucune dans le jeu |
| Planètes espacées en rayons de Hill, rejet sous 3,5 | validé, déjà respecté | calcul, masses réelles | Rapport de distances de 1,5 à 2,1 : au pire 4,6 entre deux Jupiter, environ 32 entre deux Terre |
| Décisions en entiers, formes en flottant | reprendre pour le neuf | lu | Une seule plateforme aujourd'hui : ne pas réécrire l'existant |
| Version du générateur dans la sauvegarde, identifiant stable | reprendre | lu | Avant toute modification du relief ou des graines |
| Quotas de lieux remarquables par séquence régulière | tester | lu | `PlanetSites` tire au hasard : comparer les écarts entre sites |

## §9 Limiter les objets inutiles
| Idée | Verdict | Contrôle | Pour le jeu |
|---|---|---|---|
| Distances de visibilité par magnitude (Soleil 70 et 350 al, supergéante, galaxie) | validé | calcul, juste | À employer pour choisir les étoiles visibles si les distances deviennent réelles |
| Poussière : une étoile bleue vue à 32 600 al ne l'est plus qu'à 9 100 ou 6 400 | validé | calcul, juste | La bande sombre est déjà peinte dans `Glow` |
| Pixel plus fin au bord : 1,59 fois plus de détails pour un critère exact | validé, écarter | calcul, juste | Coût supérieur au gain ; garder le critère du centre |
| Ciel lointain cuit, refait seulement au-delà d'un déplacement donné | acquis en partie | lu | Le ciel est calculé par étoile visitée |
| Score unique d'importance pour les budgets | tester | lu | La faune, les sites et les étoiles ont chacun leur règle |

## §10 à §12 Déplacement et vitesse
| Idée | Verdict | Contrôle | Pour le jeu |
|---|---|---|---|
| Vitesse proportionnelle à la distance, freinage v = 2 d devant l'obstacle | reprendre | calcul, durées justes | À comparer aux plafonds actuels du vaisseau |
| Freinage sur l'obstacle placé devant, pas sur l'astre qu'on longe | reprendre | lu | |
| Montée de vitesse en puissances de dix par seconde | tester | lu | Confort à juger en vol |
| Onze paliers jusqu'à la traversée de l'univers | attendre | calcul, justes | Dépend de la décision du titulaire sur les distances réelles |
| Détail réduit quand l'image défile vite | tester | lu | Piste pour les images à 100 ms en vol |
| Débits de chargement annoncés | non vérifié | — | L'étude dit elle-même que 300 Mo/s est un choix, pas une mesure |

## §13 Lisibilité et continuité
| Idée | Verdict | Contrôle | Pour le jeu |
|---|---|---|---|
| Un objet n'est montré seul que s'il reste 0,1 s à l'écran ; une étiquette, 1 s | reprendre | calcul, juste | Étiquettes du ciel (T268) et sites en vol rapide |
| Couche de grains qui défile à 20° par seconde quand le vide est trop vide | reprendre | lu | Aucun repère de vitesse entre les planètes ; `PlanetMotes` peut la fournir sans nouvel outil |
| 20 à 40 étiquettes au plus, sans chevauchement, un nom d'ensemble quand il y en a trop | reprendre | lu | Une seule étiquette aujourd'hui ; utile à la carte et à l'hologramme |
| Le flux ne change pas quand un disque devient un point | tester | lu | Passage planète, point lumineux : à filmer |
| Aucune transition plus courte que 0,3 s, aller et retour à des seuils différents | reprendre | lu | Règle commune à appliquer aux bascules (air et espace, corps de référence, musique) |
| Grille de cercles autour du vaisseau, chaîne « planète, système, galaxie » | reprendre | lu | Instruments du poste de pilotage (T270) |

## §14 Ciel selon le lieu
| Idée | Verdict | Contrôle | Pour le jeu |
|---|---|---|---|
| La brillance d'une surface ne dépend pas de la distance, celle d'un point oui | validé | calcul | La bande galactique ne doit pas s'éclaircir en approchant |
| Comptes de galaxies visibles : 0,5 jusqu'à la magnitude 6,5 | validé | calcul, 0,49 | Hors d'une galaxie, le ciel réel est noir |
| Exposition choisie pour montrer un nombre donné d'astres, gain plafonné et affiché | tester | lu | Réponse aux étoiles trop pâles de jour en orbite |
| Tunnel né du vrai défilement des étoiles, et non d'un décor | attendre | calcul, justes | Demande des distances réelles entre étoiles |
| Filtre de 0,3 s contre le papillotement, 3 % de reste à 3 Hz | validé | calcul, 0,030 | À garder pour éclairs et néons : garde de sécurité pour les personnes photosensibles |
| Confort : bords assombris, mouvement réduit, accélérations prévisibles | reprendre | lu | Aucun réglage de confort dans le jeu |
| Toile cosmique, paliers extrêmes | attendre | calcul, justes | Décision du titulaire sur les distances |

## §15 Données réelles pour régler le hasard
| Idée | Verdict | Contrôle | Pour le jeu |
|---|---|---|---|
| Se régler sur des statistiques publiées, ne livrer aucun catalogue | reprendre | lu | Déjà notre principe ; ajoute des essais automatiques |
| Se méfier du ciel visible : 27 des 44 étoiles proches sont des naines rouges, aucune des 40 plus brillantes | validé | lu, tables fournies | Donne la cible de `StarMass` : 60 à 76 % sous 0,5 Soleil |
| Tolérance d'au moins trois écarts-types | reprendre | calcul | Pour tout essai statistique |
| Relief jugé sur la répartition des altitudes, les pentes et les cratères | reprendre | lu | À mesurer sur `PlanetShape` (§25) |
| Catalogues Gaia, HYG | écarter | lu | Licences incompatibles avec un dépôt public et une vente |

## §16 Performances
| Idée | Verdict | Contrôle | Pour le jeu |
|---|---|---|---|
| Le sol coûte le plus cher, pas l'espace | validé | essai (nos relevés) | Savane 23 à 25 ms, dépassement de E2 ; l'espace tient |
| Budget au sol par poste (terrain 3, végétation 3, Lumen 1,5 à 3, ombres 1,5, volumes 1,5, image 1,8 ms) | tester | — | Comparer nos relevés `ProfileGPU` poste par poste : montre où est le dépassement |
| Juger sur les centiles 95 et 99 et sur le nombre d'images à plus de 33 ms | reprendre | lu | `perf_common` à compléter |
| Même trajet enregistré, cinq répétitions | reprendre | lu | Nos relevés varient d'une fois à l'autre |
| Empreinte de toute la sortie du générateur, comparée entre deux lancements | reprendre | lu | Essai simple : garantit qu'aucun changement ne modifie la planète sans le dire (R130) |
| Destruction étalée, réserves d'objets | tester | lu | Piste pour les images à 100 ms en vol |

## §17 Choix comparés
| Idée | Verdict | Contrôle | Pour le jeu |
|---|---|---|---|
| Étoiles rangées par éclat dans l'arbre | reprendre si la galaxie grandit | lu | Aujourd'hui, `Sky` examine toutes les cases autour du joueur |
| Terrain en quadtree de cube-sphère | acquis | lu | Notre base |
| Carreaux du terrain calculés par la carte graphique | attendre | lu | Collision, rivières et végétation dépendent du calcul actuel ; gain à prouver d'abord |
| Ce qui décide de l'existence d'un objet reste sur le processeur | acquis | lu | |
| Orbites par formule, sans intégration | acquis | lu | `PlanetSystem` |
| Imposteurs au loin pour les nébuleuses ; splats entre les deux | tester | lu | Avec T276 |
| Rapprocher les étoiles est rejeté par l'étude, car toutes les distances affichées deviennent fausses | **contradiction** | — | C'est notre choix actuel : question posée au titulaire |
| Bord de l'univers, tore, espace courbe, 2²¹ cellules | écarter | calcul, justes | Notre adresse dépasse déjà l'univers observable ; aucun joueur n'atteint ces limites |

## §18 et §19 Synthèse, fondements mathématiques
| Idée | Verdict | Contrôle | Pour le jeu |
|---|---|---|---|
| Ne jamais enchaîner deux changements de repère en flottant : toujours repartir de l'adresse entière | reprendre comme règle | calcul, juste | À contrôler dans `FUniversePosition` et au changement de corps de référence |
| La règle de raffinement suffit à garantir la précision, à toute échelle | validé | calcul, 1,7 × 10⁻⁴ pixel | Rend inutiles des couches d'échelle intermédiaires : nous n'en avons pas, c'est bien |
| Profondeur inversée en flottant : pas besoin de profondeur logarithmique | validé | calcul | Réglage normal d'Unreal |
| Rapprochement f(D) = Dloc (1 + 0,17 log₁₀(D/Dloc)) | tester | calcul, juste | Voir §4 |
| Position d'un objet en indice de nœud et 16 bits par axe | attendre | calcul | Utile pour des millions d'étoiles gardées en mémoire, pas pour 3 000 |
| Temps en entiers (microsecondes), phase d'orbite par reste entier | tester | calcul, juste | Mesurer l'erreur de nos orbites après de longues parties : en double, 10 ans de jeu gardent encore 6 × 10⁻⁸ s de pas |
| Aller et retour : l'entrée du choix ne doit pas dépendre du choix déjà fait | reprendre comme règle | lu | Cause classique de clignotement des niveaux de détail |
| Une destruction attend la fin du fondu | reprendre | lu | Végétation et faune |
| Partage de Poisson, découpe binaire | attendre | calcul, juste | Avec les amas et les autres galaxies |
| Générateur à compteur pour la carte graphique (Philox) | tester | lu | Remplacer les `frac(sin())` des matériaux, qui varient d'une carte à l'autre |

## §20 et §21 Passé visible, voyage plus rapide que la lumière
| Idée | Verdict | Contrôle | Pour le jeu |
|---|---|---|---|
| Voir chaque astre tel qu'il était quand sa lumière est partie | attendre | lu | Sans effet visible dans une seule galaxie, sauf les explosions d'étoiles |
| Front de lumière d'une explosion : un seul test de distance par image | reprendre plus tard | lu | Peu coûteux, spectaculaire ; suppose des distances réelles |
| Tables de cosmologie de 8 Ko | attendre | lu | Seulement hors de la galaxie |
| Géantes plus fréquentes près du centre, peu de planètes de 1,5 à 2 Terre | reprendre | lu | Change le tirage de `PlanetSystem::Make` : passe par une version du générateur |
| Bulle de distorsion : ni accélération ni déformation du ciel, signature brève à l'entrée et à la sortie | reprendre comme règle de fiction | calcul, juste | Donne une raison au saut du jeu et un effet court, sans tunnel permanent |
| Pas de grande vitesse dans l'air ni face à un astre proche | reprendre | lu | À comparer aux plafonds actuels |
| « Dette » d'énergie qui impose des pauses de 3 à 23 s | écarter | lu | Freine le joueur sans rien apprendre |
| Trous de ver rendus comme des lentilles | attendre | lu | Aucune demande |
| Orbites par formule ; objets libres par saute-mouton à pas fixe | validé | essai hors moteur | Erreur d'énergie bornée après 200 tours : 1,7 × 10⁻³ pour une excentricité de 0,1 à 50 pas par tour ; 4,5 × 10⁻² pour 0,5 à 50 pas ; 2,7 × 10⁻³ pour 0,5 à 200 pas |
| Grandeurs typées (mètre, centimètre, seconde) | écarter pour l'existant | lu | Règle « tout en centimètres » déjà en place |
| Relativité visible sous la lumière, mode pédagogique | attendre | calcul, juste (facteurs 2, 3 et 14,1) | Option, après le poste de pilotage |

## §22 et §23 Optique, exposition, orientation
| Idée | Verdict | Contrôle | Pour le jeu |
|---|---|---|---|
| Aucun flou de profondeur au-delà d'une maison : il fait paraître une planète comme un jouet | reprendre comme règle | lu | À vérifier dans le post-traitement de la carte |
| Exposition : 2 crans de moins à chaque doublement de la distance à l'étoile (15 sur Terre, 10,2 à Jupiter, 4,4 à Pluton) | reprendre | calcul, juste | `PlanetExposure` : mondes lointains trop clairs ou trop sombres |
| Régler sur le sujet, jamais sur la moyenne d'un ciel noir | acquis en partie | lu | Nuit et espace déjà réglés à part (T264) |
| Couleur des étoiles par leur température, aucune verte | acquis | lu | `StarColour` ; les naines à 2 600 K sont orangées, pas rouges |
| Nébuleuses rose magenta (hydrogène) ou bleu-vert (oxygène) | reprendre | lu | Pour les nébuleuses à venir |
| Clarté des roches : basalte 0,06, granite 0,30, calcaire 0,50, neige 0,85 | tester | — | Comparer nos textures de sol (T266) et corriger les teintes hors plage |
| Mélanger en lumière linéaire | acquis | calcul | Unreal le fait ; à surveiller dans nos textures préparées par script |
| Barre d'échelle de 1, 2 ou 5 × 10ᵏ et objet étalon à côté (« Terre × 11 ») | reprendre | lu | Hologramme du cockpit (T270), étiquette du ciel |
| Boussole logarithmique : cinq puissances de dix sur un disque | reprendre | calcul, juste | Bonne forme pour la carte holographique du vaisseau (T270) |
| Quatre repères marqués au plus, dont un lointain et deux proches | reprendre | lu | Sites, vaisseau, lune |
| Annonce d'une seconde au changement d'astre dominant | reprendre | lu | HUD |
| Choisir les lieux remarquables parmi ce qui existe, sans en ajouter | reprendre | lu | Conforme à la génération systémique (R130) |

## §23.7 à §24 Cartes, interface, son
| Idée | Verdict | Contrôle | Pour le jeu |
|---|---|---|---|
| Table de carte en volume : disque gradué à mi-hauteur, objets sur des tiges, 64 symboles et 16 lignes au plus | reprendre | lu | Modèle de l'hologramme du cockpit (T270) |
| Toute carte en volume a sa version plane ; une mesure se lit en vue sans perspective | reprendre | lu | T270 et carte de la planète |
| Carte de route : le chemin des 60 prochaines secondes, arcs toutes les 15 s | reprendre | calcul, juste | Très lisible en vol, peu coûteux (T270) |
| Cercle central de 20° laissé libre, état au bord, contraste d'au moins 4,5 pour 1 | reprendre comme règle | lu | HUD et cockpit ; rejoint le HUD minimaliste demandé |
| Relief en perspective avec exagération affichée | tester | lu | Hologramme d'atterrissage |
| Mot « hologramme » déconseillé, table de carte préférée | écarter | — | Le titulaire a demandé une projection holographique : c'est un objet du monde simulé, le mot convient |
| Trois sons qui disent l'échelle : note qui tourne, registre, timbre du milieu | attendre | lu | Aucune musique générative demandée ; à proposer après le cockpit |
| Aucune hauteur liée à la vitesse dans le vide ; effet Doppler dans l'air seulement | reprendre comme règle | lu | Son du vaisseau dans l'espace |
| Vitesse du son sur Mars 240 à 250 m/s, graves et aigus décalés | reprendre plus tard | lu | Timbre selon l'air de chaque monde |
| Tout son important a son texte et sa direction à l'écran | reprendre | lu | Accessibilité, absente aujourd'hui |
| Fiches sonores : supernova, trou noir, magnétar, séisme lunaire | attendre | lu | Les objets n'existent pas encore |

## §25 à §28.4 Relief, vivant, objets, curiosité
| Idée | Verdict | Contrôle | Pour le jeu |
|---|---|---|---|
| Lois de forme du relief : altitudes en deux groupes, loi de Hack, concavité des rivières, spectre | tester d'abord | lu | Mesurer `PlanetShape` contre ces nombres avant de rien remplacer |
| Chaîne en six étages (plaques, climat, érosion, vallées, processus, ravines) | attendre | lu | Remplacer le relief touche tout le jeu ; seulement si les mesures montrent un défaut |
| Bruit d'érosion aligné sur la pente, sans simulation | tester | lu | Ravines sous la maille ; coût et rives à mesurer |
| Chronologie des cratères : 8,4 × 10⁻⁴, 4,8 × 10⁻³ et 6,3 × 10⁻² par km² à 1, 3,5 et 4 milliards d'années | reprendre | recalculé, juste ; âge médian 3,89 milliards d'années retrouvé | Densité des cratères de la Lune |
| Rempart : prendre la plus petite des deux lois | reprendre | recalculé : écart de 37 % à 10,6 km (58 % dans l'autre sens), croisement à 22,8 km | Profil des cratères |
| Hauteur des montagnes en 1/g | reprendre | lu ; ordre de grandeur, comme le dit l'étude | Plafond de relief par monde |
| Densité d'animaux en M^(−3/4), biomasse égale par classe de masse | tester | cohérent | Effectifs de la faune (T274) ; nos effectifs sont aujourd'hui posés à la main |
| Vitesse de changement d'allure : v² = 0,5 g L | reprendre | recalculé : 2,1 m/s sur Terre, 1,3 sur Mars, 0,85 sur la Lune | Allures des animaux et du personnage selon la gravité |
| Hauteur d'appel : 800 Hz × M^(−0,4) | reprendre | recalculé, juste | Sons des animaux |
| Couleur des plantes selon l'étoile | tester | lu ; pigments supposés par la source | Autres mondes |
| Bactéries, scène microscopique | attendre | Reynolds recalculé, juste | Hors de l'exploration demandée |
| Vies de plasma, de nuage ou de galaxie, notées de 0 à 2 | écarter du monde | la grille est saine | Au plus un texte de fiction |
| Nombre de modèles sources contre la répétition : N² / (2 V ln(1/0,9)) | reprendre | recalculé : 40, 178 et 19 | Dit combien d'arbres et de rochers différents il faut |
| Mélange de tuiles qui garde l'histogramme | tester | lu | Répétition du sol (T266, T267) |
| Texels utiles : 12,7 par cm à 1 m | reprendre | recalculé, juste | Taille des textures du sol et du cockpit |
| Aucun point ni trophée ; des mesures, pas des scores | reprendre | lu | Carnet d'observation |
| Changements coûteux pendant une transition | reprendre | lu | Deux images de 100 ms en vol à lisser |
| Gouverneur de qualité sur 10 s, deux seuils | tester | lu | À comparer à la résolution dynamique du moteur |
| Ombrage réduit en périphérie | écarter | incompatible avec DLSS selon la source | Résolution dynamique déjà en place |

## §28.5 à §32, annexes et historique
| Idée | Verdict | Contrôle | Pour le jeu |
|---|---|---|---|
| Carnet : nommer, mesurer, comparer | reprendre plus tard | lu | Donne un but à l'exploration sans points ni trophées |
| Limiteur d'éclairs, trois par seconde au plus | reprendre | lu | Foudre, explosions, plasma du vaisseau : sécurité, aujourd'hui absente |
| Cœur de calcul séparé du moteur, onze modules | adapter | code livré compilé et essayé | Nos règles pures (`PlanetShape`, `PlanetSystem`…) suivent déjà ce principe ; pas de récriture |
| Extraits C++ de l'étude | valident | g++ 16, C++20 : tous les essais passent, aucun avertissement ; 8,5 ns par graine de nœud | Réutilisables tels quels hors du moteur ; pas encore compilés dans Unreal |
| Empreinte de ce que produit le générateur, comparée à chaque version | reprendre | lu | Un essai qui dit aussitôt si le relief ou le ciel a changé |
| Mesurer 95ᵉ et 99ᵉ centiles, pas seulement la moyenne | reprendre | recalculé : 3 600 images très liées en valent 189 | Déjà en partie dans `PERF.md` ; ajouter le 99ᵉ |
| Taux de réussite jugé sur 40 essais, borne basse | attendre | recalculé, juste (0,520, 0,546, 0,652) | Demande 40 joueurs |
| 60 images par seconde au sol, 15 ms de carte graphique | non confirmé | le jeu mesure 18 à 19 ms | Voir ci-dessous |
| Plan de 48 semaines à dix personnes | écarter | — | Projet à une personne et des agents : on prend les idées une par une |
| Relativité, cône passé, trous de ver, cellules d'univers | attendre | formules déjà recalculées | Après les étoiles à distance réelle |
| Annexe B, formulaire | reprendre | formules contrôlées au fil des sections | Aide-mémoire |
| Annexes C à F, figures, sons, cartes, glossaire | garder | parcourues | La carte à tiges sert de modèle au cockpit |
| Historique et méthode de revue | garder | premières revues lues, la suite parcourue | Leurs erreurs trouvées sont déjà corrigées dans la version 23 |

## Ce que le jeu répond aux questions de l'étude
L'étude dit elle-même que rien n'y est mesuré dans le moteur. Le jeu tourne sous 5.9 et donne déjà quatre réponses, sur une Intel Arc Pro B60 en 1920 × 1080.

| Question de l'étude | Réponse mesurée | Source |
|---|---|---|
| Le sol tient-il en 15 ms de carte graphique ? | Non chez nous : 17,8 à 18,2 ms avec cheveux simulés et herbe | [PERF.md](../PERF.md) |
| Le fil principal tient-il en 1,05 à 1,55 ms ? | Pas à titre de total : 6,6 ms en avion, 9,0 en mer, 9,7 au sol. L'étude ne compte que son propre travail | [PERF.md](../PERF.md) |
| Terrain en maillage non Nanite : est-ce viable ? | Oui, c'est le nôtre, avec ombres et Lumen | code et captures |
| Faut-il un changement d'unité pour un système planétaire ? | Non jusqu'ici : la planète tourne sous le joueur, et la Lune comme les autres mondes se rejoignent | essais du jeu |

## Le relief du jeu contre les lois publiées (T282)
Mesuré par l'essai du relief, sur la planète de 100 km et la Lune de 17,4 km. H mesure la rugosité : près de 1, un sol lisse et ondulé ; près de 0, un relief
aussi haché de près que de loin ; les paysages réels se tiennent le plus souvent vers 0,5 à 0,9.

| Mesure | Jeu | Repère | Verdict |
|---|---|---|---|
| Part de terres émergées | 57,5 % | Terre 29 % | choix du jeu : plus de terres à explorer |
| Rugosité H, 10 à 100 m | 0,88 | 0,5 à 0,9 | plausible, un peu lisse |
| Rugosité H, 100 m à 1 km | 0,61 | 0,5 à 0,9 | plausible |
| Rugosité H, 1 à 10 km | 0,33 | 0,5 à 0,9 | **trop faible** : les montagnes ne grandissent pas assez avec la distance |
| Lune, deux échelles | 0,58 puis 0,28 | idem | même défaut aux grandes distances |

Rien n'est changé pour l'instant : la correction déplacerait les vallées et les biomes, donc toute la planète (K15). À traiter avec les reliefs de L6.
Les cratères de la Lune n'ont pas été comptés.

## Ce qu'on garde, dans l'ordre
1. **Fait dans le code, à essayer** : graines numérotées mélangées (`PlanetRandom`).
2. **Rapide et sûr** : masses et éclats d'étoiles (fait), exposition selon la distance à l'étoile (déjà dans le jeu, `PlanetNav::Sunlight`), empreinte du générateur (fait), limiteur d'éclairs, allures selon la gravité.
3. **Avec le cockpit (T270)** : carte en volume à tiges, boussole logarithmique, barre d'échelle, chemin des 60 prochaines secondes.
4. **Mesurer avant de changer** : relief contre les lois du §25, effectifs des animaux, cratères de la Lune.
5. **Sur décision du titulaire** : distances réelles entre étoiles, donc adresse entière et unités par échelle.

## Tirages de graines voisines : théorie validée
Essai du 2026-12-25, hors moteur, avec la formule de `FRandomStream` recopiée, sur 20 000 graines à pas de 1, 7 919 et 92 821. Une valeur idéale est 0 pour la corrélation et 1 pour la dispersion.

| Tirage | Corrélation entre graines voisines | Dispersion des couples (khi² par degré) |
|---|---|---|
| `FRandomStream` | jusqu'à 0,78 | 150 à 273 |
| SplitMix64 | 0,014 au plus | 0,95 à 1,03 |

- **Touchés** : ce qui prend un simple numéro pour graine. `PlanetMotes` (flocons, pluie, feuilles) : vus de dessus, 2 000 grains occupent 649 cases sur 2 025, contre 1 278 au hasard, donc des rideaux alignés. Aussi les membres d'un groupe d'animaux et les éclats de roche.
- **Non touchés** : les étoiles, dont la graine sort déjà d'un mélange ; les tirages successifs d'un même flux.
- **Correction** : mélanger la graine avant de l'employer (`PlanetRandom`), seulement là où elle est un numéro. Le relief garde ses graines : les changer referait toute la planète (R130).
