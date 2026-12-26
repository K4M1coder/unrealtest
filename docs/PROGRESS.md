# Journal

## Reprendre ici

État au 2026-12-26 : Unreal **5.9**, branche `agent/claude/T183-ue59`, la branche de travail n'est jamais poussée. Le projet s'appelle `UnrealMCPTest` (T324) ; le dossier du disque garde son ancien nom. La branche publique reçoit une copie filtrée, sur demande du titulaire seulement (`docs/procedures/publication.md`).
**En cours : T320** (plantes et forêts qui apparaissent en fondu ; relevé de départ pris), puis T321 et T322. T326 (menus, réglages, écrans, relance) est faite.
L0 à L4 atteints (L4 : 108 sur 108 le 25 au soir). **Lot en cours : L5** (finition, 109 critères à 3), puis L6 (mondes déclinés). T307 (forêts plus fluides) faite. Priorités du titulaire faites : nuages (T313), bord de plage (T314), mer du large et vagues géantes (T315), tsunamis et raz de marée (T316), voir `docs/specs/mer-du-large.md`. Engins vides et voitures portés par l'eau, emportés par la crue (`docs/preuves/T316.md`) ; reste à juger à l'oreille le grondement. Suite : E2 (encore 0,3 à 0,9 ms à gagner), déplacements à pied faits (T309 ; escalade par prises T310), véhicules et nage revus (T311). Sillages faits (T312). T317 (neige stable partout, roues comprises) faite. Transitions sans couture : mesure (T318), sol et mer en fondu continu (T319, un peu plus rapide qu’avant) faites ; menus principal, pause et options (T323) faits. Suite : plantes (T320, film `plants_film.sh`), préparation d’avance (T321), puis C9 et critères F.

### Relais du 24 décembre

Revue du titulaire, à traiter avant le reste de L5. Faites : T235 (animaux à reculons), T236 (gel de téléportation), T237 (animaux dans la pente),
T243 (vaisseau hors cadre pendant la montée), T244 (VTOL et six axes, lecture des commandes dans `docs/specs/conduite-vehicules.md`), T245 (jets
de plasma et traînée), T238 et T239 (vallées et courant des rivières). T240 (vent à 150 m, tout arbre
finit par tomber, bois mort destructible), T241 (océan sans tache ni ligne droite), T242 (trois étages de nuages, `docs/specs/nuages.md`). T246 (marais et chenaux vus
d'avion). La revue est close. Aussi faites, et dans le paquet du 24 à 20 h 34 (167 essais, `gait` et `transitions` réussis, 0 erreur) : T247 (ombre des nuages), T248 (écume et
embruns), T249 (sol sec qui ne luit plus), T250 (véhicules jamais posés sur le point d'arrivée), T251 (écume et sable en
mouvement), T252 (sol sans motif répété ni plaque). T154 et T254 (lumière sous l'eau, ciel vu d'en dessous), T253
(roche et neige). A1 et A6 à 3. T255 à T257 (grottes sans pluie, sombres, humides selon le lieu et la
météo, sans vent ; ruisseau et cascade dans certaines), dans le paquet aussi, comme T046. T258 (formes des grottes, brouillard) aussi.
T259 (cheveux opaques sous la pluie, `docs/preuves/T259.md`) et T260 (brume de pluie sur tout le ciel) : dans le paquet du 24 à 21 h 21 (168 essais, deux scénarios réussis, 0 erreur).
T261 (couleur de l'herbe, `docs/preuves/T261.md`), T262 (sous-bois enneigé, ciel de jour) et T263 (cheveux devant poussière, neige
soufflée, fumée) : dans le paquet du 24 à 23 h 19 (168 essais, deux scénarios réussis, 0 erreur). **Suite** : les autres critères de L5. A2 à 3.
T264 (nuit) et T265 (animaux qui contournent le joueur) faites le 25, pas encore dans un paquet : celui de 23 h 19 a des forêts trop sombres à midi.
**Relais du 25 à 3 h 40** : T266, T268 à T273, T278, T280 et T283 vus en jeu (`docs/preuves/`). T274 corrigée (908 animaux : environ 1,5 ms par image).
T284 et T285 faites : manette Xbox et joysticks (`docs/preuves/T284.md`), à essayer en main par le titulaire. Paquet
Windows du 25 à 8 h 28 avec tout cela (180 essais, deux scénarios réussis). T267 (sols des lunes et des volcans, pierres, matière des engins,
`docs/preuves/T267.md`) vue en jeu, pas encore dans un paquet. La signature refonctionne.
**Revue du titulaire du 25 à 9 h 45** (D185 à D198, T286 à T299, T060, T151) : caméras (T286), tenue spatiale (T289), nage (T288, T151)
et montée à bord (T060) faites ; eau contre les solides (T292) faite. **Relais du 25 à 13 h** : faits et vus en jeu, objets en main (T295 à T299), carte (T294),
vaisseau dans l'eau (T291), cabines (T290), nuages en volume (T287), rouleaux en relief (T293) ; 195 essais réussis, pas encore dans un paquet.
**Demandes du 25 à 14 h** (D199 à D204) faites : pluie et neige qui restent en se déplaçant (T302), animaux simulés par Mass (T300, T301),
rafales, orages et foudre (T303, T304, T281), feuilles (T305), parachute (T306), dans le paquet Windows du 25 à 16 h 12 (207 essais, deux scénarios réussis, 0 erreur au dernier passage). **Suite** : forêt en « Équilibré » (18,5 à 19,4 ms ; « Fluide » tient
16,5 ms). Six réglages d'image essayés, aucun gain net : ombres par champ de distance coupées 19,4 ms (19,4 avec), en demi-définition 19,3 puis 21,0 ms, image à 60 %
23,0 ms. La mesure répétée varie donc de 1,6 ms et la définition ne paie pas : le relevé du 25 à 16 h 25 (20,3 ms : carte 18,9, jeu 10,5)
montre que la carte graphique limite, pas le processeur.
Cargo : l'import marche éditeur ouvert ; collision à ajouter, kits hors du dépôt (`docs/preuves/T283.md`). A1 redescendu à 2.
PC partagé : créneaux annoncés dans `C:/Users/compte-local/agents-forum/FORUM.md`, Unreal fermé et LIBRE à la fin. Une DEMANDE d'un autre agent passe avant
notre créneau suivant (R119) : prendre les créneaux avec `Scripts/agent/slot.py`.

### Relais du 23 décembre

T229 et T230 faites : plus de planète de 3 km, documentation dans le même commit que le code. T017, T023, T039, T045 closes. T198 : défragmentation de la mémoire vidéo coupée par défaut, nouveau paquet et 36 démarrages sur 36 (docs/preuves/T198_blocage_gpu.md) ; cause probable, pas prouvée, la tâche reste ouverte. T231, T193, T195, T172, T232, T032 et T233 closes le 24. T234 aussi ; paquet refait le 24, scénarios réussis. Ensuite : L5. T213 à T215 (véhicules contre arbres, D15) faites le 24 ; T216 aussi, paquet refait (a2b7d73). D15 passe de 0 à 2. T200 (plantage rare) en attente : cinq causes écartées, cause non établie, les rapports de plantage gardent maintenant l'état du personnage (docs/preuves/T200.md). T064 (végétation écartée) faite ; G4 reste à 2, branches basses à prouver ; paquet refait le 24 à 6 h 59, deux scénarios réussis. T036 (affichage : vitesse, air, propulsion, aide clavier et manette) faite, preuve docs/preuves/T036.md ; le paquet est à refaire avec elle. Suite : L5.

Claude a repris T032 de Codex, coupé par un redémarrage le 22 à 23 h 46. Relief en mouvement vérifié sur trois sols (docs/preuves/T032.md). Coût du relief : 0,11 ms (planet.Relief). Suite de T032 : pentes et frontières entre couches.

### Relais du 22 décembre

L4 atteint, 97/97. Priorité au blocage GPU de gait dans le paquet du 22 (T198, T228), après reprise de la signature 1Password. Dernier commit signé 5db01cd. T032 et T228 restent ouvertes. T228 a été reprise le 22/12 : gait passe, transitions passent les assertions mais émettent deux erreurs de metrics streamer. Les critères F suivent leur propre file.
FPS en fenêtre réelle sans AgentMode avec MSYS_NO_PATHCONV=1 et timeout.
PresentMon 2.6.1 installé et testé (T219). Aucun autre téléchargement sans accord. Push du distant public désactivé localement. Choix du stockage privé en attente.

### Ensuite, dans l'ordre

1. T032 en cours, relief des matériaux de terrain après les références T031. Vérification générale du 21 à 10 h 19 en échec uniquement sur les commits. T228, vérifier les résultats du nouveau paquet après réglage des compteurs GPU. T032, relief en mouvement vérifié le 23/12 ; coût GPU 0,11 ms. La commande de contrôle des commits relève des messages historiques sans identifiant de tâche. Ne pas réécrire les signatures.
2. Examiner T224_final.jpg, T066_cliff_final.jpg et les captures L4 avec le titulaire.
3. L5 selon lots.py. E18 à 2, voir docs/PERF.md pour les quatre tampons et la mesure de latence encore à faire.
4. T017, T023, T039, T045 et T192 sont closes. Les autres restent ouvertes car leur preuve ne couvre pas tout l’intitulé : T029 (propulseurs, sons jamais écoutés), T036 (oxygène et propulsion au HUD), T075 (vrai Chaos Cloth), T178, T193, T195.
5. E15 est passé à 3 le 22/12 après reconstruction et réussite des deux scénarios avec zéro erreur. T198 reste ouverte pour la série de démarrages D3D12.
6. `docs/PERF.md` : réglages, ramasse-miettes, voxels Nanite et chiffres du 20/12 (16,9 ms debout, en marche et en course ; 16,6 en vol).

Plus tard : jalon **M9**, lot L6 (R102, T202 à T210) : biomes déclinés pour les lunes, les autres planètes, systèmes et galaxies. Ne pas le commencer avant L5 : le titulaire veut des composants mûrs d'abord (T202 le vérifie).

Défauts connus : T200 (plantage rare du bassin, NaN), une seule coupe de vêtement, côtes crénelées vues d'orbite, nuages en points sur les globes lointains, sol de lune sombre, 1 à 2 s de reconstruction après une téléportation, une image de 1,9 s vue une fois en fin de montée.

### Pièges

- Photos : ne jamais masquer le personnage (`set_actor_hidden_in_game`), l'exposition, la passe sous-marine et les débris y sont attachés. Utiliser `perf_common.hide_body`.
- Photos à soleil figé (`planet.Sun 0`) : une ombre périmée peut rester en rangées de points sur le sol. Vérifier avec le soleil en marche avant d'accuser le matériau.
- Matériau de l'océan : jamais de `VertexInterpolator` sur la hauteur de l'eau. Les passes de profondeur et de couleur divergent et la mer disparaît par plaques.
- `delete_all_material_expressions` arrête le moteur sur `M_Drift` (assertion `!IsRooted`) : mettre le matériau à jour sur place.
- Lancer `start_editor.sh` et `ue.sh` sans `MSYS_NO_PATHCONV`, sinon l'éditeur démarre mais ne répond jamais et reste ouvert.
- Avant d'écrire LIBRE sur le forum, vérifier qu'aucun `UnrealEditor` ne tourne.

- Un seul éditeur ou jeu à la fois (32 Go) ; ne pas compiler s'il y en a un d'ouvert (`tasklist | grep -i unrealeditor`).
- Python sans fenêtre : `UnrealEditor-Cmd.exe <projet> -run=pythonscript -script=... -unattended -nullrhi` ; remplacer `-nullrhi` par `-AllowCommandletRendering` si un matériau est recompilé. Dans ce mode, le registre ignore les dossiers du moteur : charger l'asset puis le copier en tant qu'objet.
- Après `build_map.py` ou `update_species.py`, rétablir `MI_Basalt_0*` (`git checkout --`).
- Scripts de relevé (`Scripts/agent/*_look.sh`, `perf_*.sh`) : ne jamais leur passer `--help`, ils lancent le jeu.
- Modifications exactes : `Scripts/agent/sub.py` ; planche des dernières captures : `Scripts/agent/grid.py N colonnes sortie.jpg`.
- Commits signés par 1Password : si la signature refuse, laisser les fichiers indexés et prévenir le titulaire, ne jamais la désactiver.
- Instances : ne jamais passer `bMarkRenderStateDirty=true` à chaque image.
- `factory/specfactory.decisions.json` : aucune exception sans accord explicite du titulaire.

### Attend le titulaire
- Usine, reste tests/test_inventory.py ligne 98 (valeurs fictives), exception distincte à autoriser.
- (Réglé le 19/12 : voiture de sport validée par le titulaire, T180 close ; TerrainDesigner déclaré 5.9.)
- L'approbation de l'assistant du panneau n'est plus nécessaire au protocole courant (R96).
- Les tâches « à juger » de détail (eau, neige, nage, véhicules) sont différées jusqu'au passage de lot.

### 2026-12-26 — Menus cohérents, tous les réglages, écrans et redémarrage (T326), README (T331)

- Une seule liste de réglages (`PlanetSettings`), un seul cadre pour toutes les pages, choix de l'écran et de la carte graphique, relance du jeu sur le même monde si le joueur accepte (`docs/preuves/T326.md`). 222 essais réussis, compilation complète.
- Défauts trouvés en essayant : menu grossi deux fois en 4K, plein écran posé à moitié hors de l'écran, luminosité trop faible. Corrigés.
- README refait ; la copie publique n'a pas encore ces changements (envoi sur demande). Le paquet Windows est à refaire. **Suite : T320**, puis T321.

### 2026-12-26 — Le projet s'appelle UnrealMCPTest (T324)

- Fichier, module, exécutable et scripts renommés ; redirection dans `DefaultEngine.ini` à garder (`docs/preuves/T324.md`). Compilation complète, 219 essais, menus vus en jeu, paquet Windows et ses deux scénarios réussis.
- Publication outillée (T325) : `Scripts/agent/publish.py` rejoue les commits sans les contenus sous licence et n'envoie rien ; `docs/procedures/publication.md`. **Publié** sur K4M1coder/unrealtest, `main`, de c377c4d à 0f38b47 (349 commits, 503 au total, 55265ed en local), sans réécriture. Clone anonyme, `git fsck` et 4 essais de sécurité réussis ; le clone n'a été ni compilé ni joué. Reste en ligne une branche ancienne non filtrée, `agent/claude/T088-climat-biomes` : fiches LFS de packs sous licence et nom du titulaire ; à supprimer si le titulaire l'accepte.
- Demandes inscrites : menus cohérents avec redémarrage proposé (T326), XeSS puis DLSS et FSR (T327, T329), choix et suivi de la carte graphique (T328), plusieurs écrans (T330). L'extension XeSS attend l'accord du titulaire pour être téléchargée.

### 2026-12-26 — Neige : contrôle partout (T317)

- Buggy en route, arbres et sol pendant un recentrage, rennes et mammouths filmés : la neige tient. Défaut trouvé sur les roues, corrigé : elles la jettent en un tour.
- Les pneus des voitures d'Epic sont des pièces statiques accrochées aux os `VisWheel_*` ou `Phys_Wheel_*`, pas des sommets du corps.

### 2026-12-25 (soir) — L5 commence : forêts plus fluides (T307)

- Forêt tropicale 19,7 → 17,0 ms, montagne 17,6 → 17,1 ms, image inchangée vue d'en haut (`docs/preuves/T307.md`). Lisières comprises (T308) : tempérée 20,0 → 17,6,
  montagne 16,5 ms. 60 images par seconde pas encore tenues en forêt tempérée et tropicale.
- Version 0.3.0 (lot L4 atteint).
- Déplacements à pied refilmés (T309) : franchissement animé de tout obstacle, rétablissement au sommet d'un mur, traces de la couleur du sable.
- Escalade prise après prise et demi-tour après un appui sur un mur (T310) ; banc des dix engins et nage revus (T311), plongée comprise (C9). Sillages dessinés par l'eau (T312).
- Mer du large (T315) : houles de 97 à 230 m, vagues scélérates qui déferlent près des fosses et des courants contraires, corps flottants portés par la montée de l'eau.
- Bord de plage (T314) : nappe qui monte et se retire sur le sable, écume qui n'avance plus vers le large. Tsunamis et surcotes (T316) : retrait, mur, crue brune, trois vagues,
  13,6 ms par image au plus fort. 216 essais.
- Demande 150 (D207) : neige stable sur ce qui bouge (T317, `docs/preuves/T317.md`).
- Demandes 148 et 149 (D205, D206) : mer du large et tsunamis (T314 à T316), nuages plats interdits (T313, faite : `docs/preuves/T313.md`).
- Sillage dessiné dans l'eau (T312) ; écume du large rétablie (profondeur du fond non transmise loin des côtes).
- README remis à jour (état, touches et manette).

### 2026-12-25 — Animaux en groupe, orages, parachute (T300 à T306, T281)

- Chaque espèce a sa conduite, réglée sur des mesures publiées (`docs/specs/faune.md`) : voisins suivis, vagues d'alerte, distances de fuite, meutes qui encerclent. Calcul par Mass, 0,3 à 0,75 ms par pas en jeu.
- Pluie et neige : deux causes de disparition. Dans un engin, elles n'étaient plus demandées ; caméra contre la tête, elles se masquaient avec le corps
  car elles appartiennent au même acteur (`IsWorn`). Placées par la carte graphique.
- Rafales, tempêtes, foudre et tonnerre, feuilles ; trois éclats par seconde au plus. Parachute ouvert et rangé à volonté.
- Preuves `docs/preuves/T300.md`, `T302.md`, `T303.md`, `T306.md`.

### 2026-12-25 — Objets en main, carte, cabines, mer et nuages (T287, T290, T291, T293 à T299)

- Hache, arc, canne, feu de camp et lampe (`PlanetGear`), carte calculée depuis la planète (`PlanetMap`), vaisseau qui plonge et ressort, instruments et
  mains dans chaque engin (`PlanetDash`), nuages moyens et cirrus en volume, rouleaux de plage qui se recourbent (`PlanetCurl`). Preuves : `docs/preuves/`.
- Régressions trouvées et corrigées en route : grille dans les gouttes et la neige soufflée (`M_Drift`), profondeur affichée 0 sous l'eau, flèche partant à
  côté du point visé, crêtes de `PlanetSurf` effacées sur les côtes irrégulières.
- Mesuré : nuages 0,12 ms de carte graphique, rouleaux 0,8 à 0,9 ms de processeur au bord de l'eau. Pas mesuré : outils, carte ouverte, effets du vaisseau dans
  l'eau, tableaux de bord. Pas essayé à la main : souris et manette sur les nouvelles commandes.

### 2026-12-25 — Mondes sans vie, pierres et engins (T267)

- Lunes en régolithe, mondes volcaniques en scories, roche nue ; plus de fausse lave sur les mondes sans air. Pierres posées avec le relief de la roche.
- Engins et cabine : vernis, métal brossé, plastique et cuir calculés. Premier essai de poussière refusé : ses taches passaient pour un reflet de nuages.
- 180 essais réussis. Preuve et limites : `docs/preuves/T267.md`.

### 2026-12-25 — Manette Xbox et joysticks (T284, T285)

- Préréglage par engin, boutons de la cabine compris ; joysticks, manettes des gaz, palonniers et volants lus par `PlanetSticks`, réglables dans le menu.
- Axe de manette resté poussé sans bouger : ignoré (la manette de ce PC le faisait).
- Relevé des tâches anciennes (agent Sonnet) : huit étaient faites et prouvées, closes après examen des images.

### 2026-12-25 — Coût des animaux (T274)

- L'envoi des positions recréait l'objet de rendu à chaque image : 18 à 26 ms dans la savane, 14,7 à 16,3 après correction, 12,7 à 14,3 sans animaux.
- `planet.Fauna 0` fige les animaux, pour mesurer ; `fauna_cost.sh` compare cinq états.

### 2026-12-25 — Cabine du vaisseau, faune en groupe, matières, Cargo (T266, T268 à T274, T278, T280, T282, T283)

- Cabine : vue du pilote, hologramme, six boutons, manche, gaz et palonnier. Le halo bleu au milieu de la vue était le reflet des tuyères sur la verrière.
- Faune : 26 espèces de plus et sept manières de vivre en groupe. Régression mesurée dans la savane : 7 à 11 ms par image, à corriger avant de clore T274.
- Matières du sol tirées de photographies ; flocons sans traînée ; tronc immobile ; nuit d'averse assombrie (`planet.NightCloud`).
- Étoiles selon la loi de Kroupa ; empreinte du monde vérifiée à chaque essai ; relief comparé aux lois publiées, trop lisse entre 1 et 10 km.
- Cargo : `cargo_rules.sh` rend l'extension compilable ; deux modèles importés, sans collision. `shot.py` réparé (outil renommé en 5.9).
- 178 essais réussis, aucun plantage graphique pendant ces passes. Non remesurés : paquet Windows, vol, grottes et sous-bois par nuit de pluie.

### 2026-12-24 — Cheveux, suite, et exposition sous la neige (T263, T262)

- T259 était incomplet : toute surface transparente derrière la tête effaçait encore les cheveux. Le moteur remplaçait la profondeur par celle de l'eau, faite sans
  eux ; trois réglages, eau inchangée. Preuve `docs/preuves/T263.md`.
- Forêt enneigée à midi délavée : l'œil s'ouvre moins dès que la neige tient. Bleu du ciel ramené à celui de la Terre. Preuve `docs/preuves/T262.md`. 168 sur 168.

### 2026-12-24 — Couleur de l'herbe (T261)

- Le sol herbeux était kaki partout : la texture ne donne plus que son grain, deux teintes de référence font la couleur. 168 sur 168.

### 2026-12-24 — Ciel de pluie (T260)

- Les arbres lointains blanchissaient devant un ciel bleu sombre : les nuages bas étaient posés sans brume sur les nappes hautes. Réglage du
  moteur activé, coût nul. Preuve `docs/preuves/T260.md`.

### 2026-12-24 — Cheveux sous la pluie (T259)

- Demande D168, règle R123. Le film d'eau de la tête était dessiné par-dessus les cheveux : il passe avant eux. Liseré blanc ôté aussi.
  Preuve `docs/preuves/T259.md`, 168 sur 168.

### 2026-12-24 — Formes des grottes et brouillard (T258)

- Trois plans de grotte, rochers d'entrée en tas. Le brouillard entrait et se reflétait sur la roche : corrigé. Preuve `docs/preuves/T258.md`, 167 sur 167.

### 2026-12-24 — Rivière souterraine (T257)

- Cascade, lit creusé et bassin de perte dans certaines grottes, avec leur bruit. Preuve `docs/preuves/T257.md`, 166 sur 166.
- Paquet refait à 19 h 39 : 166 essais, `gait` et `transitions` réussis, 0 erreur. Un conflit de nom n'est apparu qu'une fois les fichiers enregistrés.
- La première chute avait l'air d'une plaque de verre : matière propre, `M_CaveFall`.

### 2026-12-24 — Milieu souterrain (T256)

- Une seule description du lieu, lue par la roche, le vent, les sons et l'affichage. Humidité selon la roche au-dessus, le terrain et la pluie récente ;
  gouttes isolées. Preuve `docs/preuves/T256.md`, 165 sur 165.
- Trouvé en agrandissant une photo : une stalactite flottait sous la voûte. Corrigé, avec un essai.

### 2026-12-24 — Grottes sans pluie et sombres (T255)

- Remarque du titulaire. Rien ne tombe plus à travers un sol ou un toit ; lueurs faibles et locales, jour par l'entrée. Preuve `docs/preuves/T255.md`, 162 sur 162.
- Décision : un milieu souterrain unique, lu par tous les systèmes (`docs/specs/sous-terre.md`), pour l'humidité, le vent et les sons (T256).

### 2026-12-24 — Ni noir ni brûlé (T046)

- Mesure dans huit milieux (`light_look.sh`, `light_shares.py`) : le noir en forêt de montagne passe de 17 à 0,2 %. Preuve `docs/preuves/T046.md`.
- Vu en contrôlant les grottes : la pluie y tombait à l'intérieur (T255).

### 2026-12-24 — Roche au soleil et neige (T253)

- Roche tachée, lits fondus, plus de trame au loin ; neige sculptée par le vent, blanche à l'image ; mousse olive. Preuve `docs/preuves/T253.md`, 161 sur 161.

### 2026-12-24 — Le ciel vu d'en dessous (T254)

- Fenêtre de Snell et débris plus serrés ; preuve `docs/preuves/T254.md`. 161 essais sur 161. Filmé sans saut, A6 à 3 ; nuages absents du disque.

### 2026-12-24 — Lumière du soleil sous l'eau (T154)

- Caustiques, rayons et débris dans la passe sous-marine (`M_PlanetUnderwater`) ; preuve `docs/preuves/T154.md`, outil `under_look.sh`.
- 161 essais sur 161, environ 0,2 ms. A6 reste à 2 : débris discrets, pas de fenêtre de Snell, mouvement non filmé.

### 2026-12-24 — Sol de près et de loin (T252)

- Preuve : `docs/preuves/T252.md`, outils `ground_look.sh` et `terrain_cost_look.sh`. Forêt 43 % moins chère, roche 13 % plus chère.
- 161 essais sur 161. A1 reste à 2 : roche au soleil à revoir de près. Le paquet Windows a été refait ensuite, à 16 h 31.

### 2026-12-24 — Écume et sable mouillé en mouvement (T251)

- Preuve : `docs/preuves/T251.md`, nouvel outil `Scripts/agent/surf_film.sh`. Plus de peigne d'écume, de bord coupé net ni de camouflage.
- 160 essais sur 160. Le paquet Windows n'a pas été refait.

### 2026-12-24 — Rivages, sol sec et arrivée sur un monde (T248 à T250)

- Preuve : `docs/preuves/T248.md`. Écume et houle continues, embruns en voile, sols secs mats, bateau sur l'eau ou absent.
- Deux premières hypothèses fausses, corrigées par la photo : l'écume coupée venait des triangles, pas des carrés ; les plaques bleues du
  désert étaient un reflet, pas de l'eau.
- 160 essais sur 160. Le paquet Windows n'a pas été refait.

### 2026-12-22 — E15 à 3, paquet Win64 et deux scénarios verts

Reconstruction complète par `sh Scripts/agent/package.sh`, `BUILD SUCCESSFUL`. Le lanceur désactive `ExternalGPUStatistics` pendant les scénarios : cela évite les erreurs de metrics streamer malgré `r.GPUStatistics=0` dans le paquet. gait PID 24736, 541 images, sortie 0, zéro erreur ; transitions PID 38512, 1301 images, sortie 0, zéro erreur. Voir `Saved/Package/scenarios.txt`. E15 à 3. T198 reste ouverte : deux démarrages propres ne remplacent pas la série de reproduction du DXGI_ERROR_DEVICE_HUNG.

## Entrées (la plus récente en haut)

### 2026-12-24 — T247 : ombre des nuages et montée continue

- Ombre des nappes par une fonction de lumière sur le soleil. Recalculée à chaque pixel : 1,1 ms ; lue dans une carte dessinée de temps en temps : 0,06 ms.
- Montée filmée de 3 m à 40 km : pas de cassure. Preuve : `docs/preuves/T247.md`.
- Bancs : suivre la vue dans l'espace de la planète, et vérifier que la caméra regarde toujours l'objet voulu.

### 2026-12-24 — T246 : marais et chenaux vus d'avion

- Les « mares » anguleuses étaient le sol des marais, peint en tout ou rien à chaque sommet : prouvé en masquant l'eau. Preuve : `docs/preuves/T246.md`.
- Plancher du régulateur de détail relevé de 0,4 à 0,7 ; `planet.Detail` fixe la finesse pour les essais.
- Leçon : masquer un élément avant de l'accuser ; la lecture du code désignait l'eau.

### 2026-12-24 — T242 : trois étages de nuages

- Cumulus, nuages moyens et cirrus, à des hauteurs tirées de l'altitude où commence l'espace ; couverture selon la météo. Preuve : `docs/preuves/T242.md`.
- 0,7 ms de carte graphique, mesurées au profileur : le temps d'image seul ne montrait rien de sûr.
- `csvprofile` écrit dans `Saved/Profiling/CSV` du projet en jeu lancé par l'éditeur.

### 2026-12-24 — T240, T241 : arbres et océan

- Arbres : vent jusqu'à 150 m, peupliers compris ; un tronc qui tient reste entamé et finit par tomber ; souches et troncs couchés éclatent.
- Océan : teinte des marais arrêtée à la côte ; lumière dans l'eau éteinte avec la hauteur du soleil. Le moteur éclaire l'intérieur de l'eau
  même soleil couché : la ligne droite au crépuscule était le bord de l'ombre de la planète.
- Piège : un essai de règle pure ne voit pas un mauvais branchement (énergie du choc lue après remise à zéro). Rejouer en jeu : `deadwood_look.sh`.
- Preuves : `docs/preuves/T240.md`, `docs/preuves/T241.md`. 156 essais réussis.

### 2026-12-24 — Revue du titulaire : eau, arbres, nuages

- Rivières en tranchée, courant à contresens, arbres sans vent ni destruction, taches sur l'océan en altitude, une seule couche de nuages. Rien de cela
  n'était planifié, sauf les taches (T170, bloquée, en attente de son avis). T238 à T242 créées ; **elles passent avant le reste de L5**.
  B11, B5, A5, D15 et A4 redescendent à 1. Leçon : B11 avait été jugée sur des vues de près, sans regarder la vallée entière.

### 2026-12-24 — T237 : animaux dans la pente

- Corps incliné selon le sol entre les pattes avant et arrière, vu sur un mammouth ; 151 essais réussis. Preuve : `docs/preuves/T237.md`.

### 2026-12-24 — T238, T239 : vallées et courant des rivières

- Les tranchées venaient de chenaux au niveau de la mer creusés dans toutes les plaines : limités à la frange côtière, avec leur propre courant.
- Les cuvettes larges deviennent des lacs au lieu d'être tranchées ; la vallée s'élargit avec l'entaille. Versants plus doux que le terrain naturel.
- Départ déplacé : à 150 m d'une chute de 13,6 m. Coraux et algues marines retirés de l'eau douce. Preuve `docs/preuves/T238.md`.
- L'essai `BiomeExtent` passe de 1 200 à 4 800 points (15 points pour les biomes rares, médiane au hasard) ; plages : largeur médiane de 50 m admise.
- Piège : « Failed to compile » sur `M_PlanetOcean` pendant `build_materials.py` est passager, le nœud de sortie n'est pas encore relié.

### 2026-12-24 — T236 : gel à la téléportation ; bancs de mesure

- Huit lieux (`teleport_cost.sh`) : arrêt de 2,4 à 3,2 s avant, 0,5 à 1,1 s après. Causes : rivières de la même planète reposées à chaque saut (1,4 s) et
  construction bridée à 12 carreaux par passe. Images lentes ensuite : 2 à 8 par lieu, comme avant (8 à 17 dans la première forêt).
  **Reste** : essais complets et contrôle visuel des rivières après un saut, à faire quand la carte graphique sera libre.
- `perf_tour.py` mesurait marche et course à l'arrêt : corrigé, chiffres refaits dans `docs/preuves/L4_fluidite.md`. Montée en orbite du même
  banc corrigée, pas encore rejouée.
- Une autre session mesure un modèle local sur ce PC : relire `C:/Users/compte-local/agents-forum/FORUM.md` avant toute compilation, tout essai ou lancement,
  y écrire OCCUPE puis LIBRE.

### 2026-12-24 — T235 : animaux à reculons

- Signalé par le titulaire sur les mammouths ; tous les animaux étaient touchés dès que la planète est grande. Un pas vu du centre passait sous la
  tolérance de `Normalize()` : l'orientation restait fixe. Corrigé, essai `Fauna.WalksNoseFirst` de 17 km à 10 000 km, film dans `docs/preuves/T235.md`.
- Vu au passage : l'animal reste d'aplomb sur une pente, une patte arrière semble en l'air ; robe du cheval trop lisse (A9).

### 2026-12-24 — T064 : végétation écartée avec sillage

Douze trouées en espace planète, ressort amorti, tous les véhicules proches, buissons compris (docs/specs/vegetation-ecartee.md). 0,3 ms de
carte graphique au pire. Piège : supprimer un nœud de matériau par script a arrêté l'éditeur (`!IsRooted`) ; le laisser débranché.

### 2026-12-24 — T200 : plantage rare, enquête et relevé dans les rapports

Cause non établie. Écartés : durée nulle, variable sans valeur du moteur (notre réglage ne la touche pas), impacts au sol invalides (4,5 millions
de balayages, aucun), carreaux dégénérés. `PlanetPoseTrace` écrit l'état du personnage dans chaque rapport de plantage. 144 essais réussis.

### 2026-12-24 — T213, T214, T215, véhicules contre arbres

Un seul système pour tous les engins (`PlanetWood`, `PlanetFelling.cpp`) : cimes qui freinent et déséquilibrent, troncs abattus ou qui tiennent,
épave fumante, pilote en ragdoll, souches et troncs couchés souvenus, aide à la piste au HUD. Preuves : `docs/preuves/T213.md`.

### 2026-12-24 — T234, relief de la roche

Hauteur tirée des normales, 0,12 ms : docs/preuves/T234.md. Refaire la carte : `import_cliff_height.py`. Coût ailleurs qu'en forêt : `COST_SITE=Volcanic python Scripts/agent/survey.py terrain_cost`.

### 2026-12-24 — T233, rivage

Plus de mur le long de la côte (284 cm), pierres en champs : docs/preuves/T233.md.

### 2026-12-24 — T032, frontières entre couches

La matière la plus haute dépasse aux frontières, jusqu'à 200 m : docs/preuves/T032.md. Relevé : `python Scripts/agent/survey.py edge`.

### 2026-12-24 — T232, falaises lointaines et couleur de l'eau

Inclinaison prise à la facette au loin, orientation lissée ; brun des marais sans marche : docs/preuves/T232.md. Les moutons lointains ne se posent plus sur les lacs abrités et la brume suit l'horizon courbe (T172). `WATER_VIEWS=sea:2000:100 WATER_WEATHER=3` relève l'horizon par temps de brume.

### 2026-12-24 — T172, écume des hauts-fonds et embouchures

Plus de rayures d'écume ; embouchures évasées : docs/preuves/T172.md. Reste de T172 : bande grise du ciel par temps bouché. `WATER_ONLY=shore` limite le relevé `water` à un lieu. Après `build_materials.py`, ne garder que le matériau voulu (`git checkout --` pour les autres).

### 2026-12-24 — T193, forêts lisibles de haut ; T195 et T231 closes

Couleur des cimes dans le matériau du terrain dès 450 à 900 m : docs/preuves/T193.md. T195 close : 1,9 km en 20 s, aucune image au-delà de 52 ms sans capture. Piège : le poids « végétation » (canal vert) est aussi élevé sur la neige humide et en savane ; toujours le croiser avec la neige et la teinte du biome.

### 2026-12-24 — T231, vue d'orbite, grands fleuves, chargement

La vue de 20 km d'altitude, ajoutée au relevé `water`, montrait des hexagones de sable, des volcans identiques et des forêts grises : corrigés. Tracé des rivières en parallèle, 0,3 à 1,5 s. 132/132 essais, relevé 8316 accepté (onze vues). Le point de départ a changé. Halos beiges des mares supprimés ensuite. Montée en orbite sans capture : pire image 51,8 ms ; les 984 ms de T195 venaient des captures (`NO_SHOTS=1` pour mesurer). Piège : `test.sh` lancé après une compilation ratée teste l'ancien code ; toujours lire `Result: Succeeded` avant.

### 2026-12-24 — T231 et T032, rives, lèvre des chutes, facettes raides

Sable réservé au littoral, ruban d'eau resserré à la largeur de la nappe, textures projetées selon la facette réelle. 130/130 essais Unreal ; relevés `water` 4164 et `rock` 26600 acceptés. `survey.py` désactive le module de mesure du GPU Intel, qui faisait refuser des relevés sans rapport avec le jeu. Reste : une bande étirée en bas de la paroi de la chute, frontières entre couches (T032) ; voir docs/preuves/T231.md pour T231.

### 2026-12-24 — T198, paquet refusé sur des noms de variables

La compilation du paquet regroupe les fichiers d'essai : `Home` et `Large` de `PlanetScaleTests` heurtaient d'autres essais (C4459). Renommés `SizeHome`, `SizeLarge`. `build.sh` ne le voit pas : seul `package.sh` compile ainsi. La série de 12 démarrages du 24/12 à 00 h 24 (12/12) a porté sur l'ancien paquet : elle ne dit rien du réglage de défragmentation.

### 2026-12-24 — T231, eaux douces crédibles

Lacs variés et groupés, marais élargis, teinte d'eau douce, écume réparée, départ en prairie : docs/preuves/T231.md. T017, T023 et T045 closes. T039 rejouée (925 s, sortie 0) mais 2 erreurs de compteurs GPU Intel au démarrage : `perf_soak.sh` écarte désormais ce module, à rejouer. Piège : dans un matériau, ne jamais projeter une position comptée depuis le centre sur une direction qui varie.

### 2026-12-23 — T229 et T230, planète de 3 km supprimée, règles de documentation

Demandes R107 à R109. Carte prototype retirée ; code, essais, specs et règles ramenés aux tailles réelles. Quatre défauts cachés par les essais à 3 km sont corrigés (cascades invisibles, rivières sans issue, départ glacé, grotte murée) : voir docs/preuves/T229.md. 130/130 essais Unreal, relevé `water` 4324 sans erreur. Le point de départ a changé : les anciennes captures et mesures au départ ne sont plus comparables. `tasks.py commits` refuse désormais un commit de code sans documentation. `fall_look` contrôle les chutes du personnage, pas les cascades (`survey.py water`).

### 2026-12-23 — T032, coût du relief

`planet.Relief` coupe ou règle le relief (paramètre GroundRelief de MPC_PlanetWind). Coût 0,11 ms sur 8,7 ms, six paires alternées. Pour un écart aussi petit, lire GPU/Basepass dans le CSV, pas le temps d’image. 129/129 essais Unreal.

### 2026-12-23 — T032, relief du sol en mouvement

Nouveau relevé `survey.py terrain_motion` : prairie, désert et forêt, sept positions tous les 10 cm. Processus 31000, sortie 0, zéro erreur, 21 positions exactes ; ni saut ni couture visible. Piège : un avion garé servant de caméra près du sol doit avoir ses collisions coupées, sinon il est repoussé, et la vue doit être rendue au personnage avant une téléportation. A1 reste à 2.

### 2026-12-22 — Échec du dernier contrôle du paquet

T228, dernière tentative de commit non signée, erreur 1Password « failed to fill whole buffer ». Conserver les changements et reprendre après déverrouillage. La commande suivante a tout de même construit le paquet avec les fichiers locaux. Gait 10508 avait échoué avec DXGI_ERROR_DEVICE_HUNG (T198). Relance du paquet existant : gait 36728, 541 images, sortie 0 et zéro erreur ; transitions 43820, 1 301 images, sortie 0 et deux erreurs LogRHI « Failed to setup metrics streamers ». Assertions PASS, mais garde-fou strict rouge. Build compilé avec succès ; reproduire après correction T228. Voir Saved/Package/scenarios.txt et Saved/Package/Windows/CodexMCPTest/Saved/Logs/CodexMCPTest-43820.result.json.

### 2026-12-21 — Relief du sol et compteurs GPU

T032. Carte de hauteur lue dans les textures locales de prairie, de forêt et de sable. Séries 33992 et 39780, 12 vues chacune, puis génération du terrain seul sans nouvel avertissement (45940). Voir docs/preuves/T032.md. Le paquet compile, mais son contrôle renforcé relève deux erreurs de compteurs GPU au démarrage de transitions (42940). Les assertions de gait et transitions passent. T228 ouverte pour conserver la collecte expérimentale sur demande. Tester le nouveau paquet après signature, puis mesurer A1 en mouvement.

### 2026-12-21 — Référence T031 et passage aux matériaux

Vérification 20261221-101909-af5bf20 avant la correction nocturne, 129/129 tests Unreal, scénario, compilation, tests Python, suivi et LFS réussis. Seul le contrôle des 22 messages de commit historiques échoue. T031, quatre séries comparées, voir docs/preuves/T031.md. Le réglage de nuit compilé réduit les pixels presque noirs de 33,41 % à 2,83 % sur la même vue. Le jour reste stable. Dernier essai 11000, sortie 0. La référence est prête, la finition A2/A3 en mouvement et sur d’autres sites reste à vérifier. Le paquet testé précède cette correction nocturne.

### 2026-12-21 — Nouveau paquet et commandes vérifiés

T227 close. L’action IA_Interact du modèle ne double plus la commande du véhicule sur la même touche. Le scénario transitions a réussi en autonome (12952) et dans le paquet reconstruit (23372), 1 301 images. Gait 42936, 541 images. Résultats par PID, sortie 0 et zéro erreur. Les échecs intermittents de collecte GPU ne se sont pas reproduits sur ce passage. Le test clavier 34012 utilise E pour monter et descendre. Les douze contrôles de direction et d’accélération réussissent. Preuves T227_package.txt et T227_keyboard.json.

### 2026-12-21 — Début de L5, exposition et diagnostic du paquet

T031. CAMERA_RANGE=1 DAYLIGHT=1 sh Scripts/agent/camera_look.sh. Les captures 33232 montrent un désert sombre après le recentrage. Correction de la mise en scène, lumière principale à −55° sur les quatre sites. PID 28264, sortie 0, aucune erreur. Lumen GI et reflets et ombres virtuelles à 1. Vues stabilisées, part des pixels de luminance 8 bits au plus 4 sur 255 de 0 à 0,91 %, au moins 251 sur 255 de 0,000 % après arrondi. Voir docs/preuves/T031_day.jpg et T031_day.json. Comparer encore le rendu naturel de nuit et en mouvement avant une note de finition.

T227. Paquet Win64 construit. Les scénarios passent (gait 14448, 541 images, transitions 17140, 1 301 images). Trois erreurs sur transitions malgré une sortie 0 dont deux compteurs GPU et une référence StateTree absente. Même erreur StateTree en autonome 27680, ajout du composant sur SandboxCharacter_CMC. Contrôle du paquet par PID renforcé, correction des commandes compilée (a58d5b2), nouveau test requis.

### 2026-12-21 — Vérification de L4 et code de sortie des contrôles

Saved/Verify/20261221-060653-6f59ac3, compilation réussie, 129 essais Unreal verts, scénario autonome et suite Python réussis. Le résumé attribuait à tort un succès aux commits malgré 22 messages non liés. T226, essai en échec avant correction puis 18/18 verts. Le processus relaie maintenant le code 1. La plage 6f59ac3..99729ad passe. Ne pas considérer la branche entière comme prête à fusionner. Nouveau paquet Win64 en cours.

### 2026-12-21 — L4 atteint, E18 à 2

T212 close, quatre tampons D3D12 par défaut (fbadafd). Contrôle 20568, 1080p au premier plan, ciel à 30 %, neuf paliers, sortie 0. Synchro 60,00 à 60,14 FPS, sans synchro 76,02 à 80,21. Comparaison à trois et quatre tampons dans docs/PERF.md. La cause de l'observation ancienne en fin de fenêtre reste incertaine. L4 atteint selon lots.py, 97/97. L5 commence à 0/98.

### 2026-12-21 — B10 à 2, trajet de 22 km jusqu’à l’herbe

T224 close. DAYLIGHT=1 MSYS_NO_PATHCONV=1 timeout 670 sh Scripts/agent/perf_orbit.sh. PID 5156 en fenêtre réelle, sortie 0 et aucune erreur ou alerte supplémentaire par rapport au vol 28644. Pic à 22 044 m, 677 relevés toutes les six images, niveaux 11 à 4 puis 4 à 11 sans palier manquant. Retour à pied à 0,90 m, 58 114 instances. Voir docs/preuves/T224_final.json, T224_final.jpg et T224_wind.jpg (trois vues à 0,6 s d’intervalle), en complément de B5 et R99. Les captures échantillonnées ne garantissent pas toutes les images ni tous les biomes. Les prises haute résolution perturbent les temps de trame.

### 2026-12-21 — Trajet orbital remis à jour et mesure avant fermeture

T224. La commande de montée devient une commande de tangage en vol spatial. Premier trajet interrompu après le palier de 2 km (13052). Retour en marche arrière complet (28644), 769 échantillons, mais caméra vers les étoiles. Retour automatique (18292), 674 échantillons et niveaux 11 à 4 à 11. Les captures T224.jpg montrent la descente. Le script modifié pendant son exécution a fini à 127 après la fermeture. Quatre erreurs de relevé statistique GPU comparées au vol précédent. Répétition requise.

T212. Le balayage des demi-secondes des cinq dernières secondes de la trace 30668 trouve des pics de 62,53 appels du jeu et 61,92 débuts de trame CPU par seconde. Une seule chaîne, jeu en arrière-plan, 70 non reproduit ici. Voir docs/preuves/T212_peak.json et docs/PERF.md.

### 2026-12-21 — G6 à 2, fractures en jeu

T066 close. Sorties 0, reason ok, PID 8708 et 27736. Les centres des fragments restent au-dessus du terrain après correction du départ des dalles. Les distances relatives changent sur 36 et 44 paires sur 45. Cible jeu Win64 Development recompilée avec succès. Voir docs/preuves/T066.md pour les limites et la reproduction. Le relief continu reste intact.

### 2026-12-21 — Fractures et mesure dans le monde

T066. Matériaux dédiés aux deux collections enregistrés par le processus 38188, sortie 0. Plus de nouvel avertissement de matériau pendant les impacts. Le rocher de 3,50 m donne 6,23 m de dispersion entre centres (24904). La dalle de 6 m atteint 239,45 m (41728). Les deux sorties sont à 0, mais ce deuxième résultat est aberrant. La vérification rejette désormais les dispersions de 40 m ou plus pour ce trajet de 40 m. Relecture des deux JSON confirmée. Amortissement spécifique aux dalles compilé (7ee32e8), nouvel essai en cours. Voir docs/preuves/T066_*_world.*.

T224 et T212. Scripts de trajet orbital et de comparaison des attentes de rendu préparés, syntaxe vérifiée. Aucune nouvelle note avant exécution.

### 2026-12-21 — Reprise G6 et pratiques 5.9

- T225, vérification des déclarations du .uproject et correction des guides. Les tests fonctionnels contrôlent le fichier de résultat associé au PID et archivent les données avant validation. Les mesures de présentation restent en fenêtre réelle avec timeout. Ne pas déduire la disponibilité MCP de la seule activation d’un plugin.
- T066, trois trajets sans cible conservés. Le rocher le plus proche faisait 4,23 m, hors seuil. En jeu autonome, cible de 3,50 m placée sur le trajet, GC_PlanetRock chargée, 10 transformations, simulation active et écartement en coordonnées locales de 1 009 unités (mesure remplacée par T066_rock_world.json). PID 44012 sortie 0, reason ok. Essai de dalle et compilation de la cible jeu à vérifier.

### 2026-12-20 — C12, passages mesurés en jeu

- Deux sorties 0, PID 39832 et 44764. Les états CLIMB, SPACE et SWIM sont effectivement observés. Le second essai ajoute la chute dans l’eau. Les séquences d’escalade sur bloc artificiel comportent plusieurs reprises de prise avec saut maintenu. La métrique borne les sauts de caméra, elle ne juge pas la qualité de chaque animation. Voir docs/preuves/T223_entry.json et T223_transitions.json.

### 2026-12-20 — Sable et rouleaux en jeu

- G7 et A8 à 2. Compilation 539deda, quatre essais Waves réussis. M_PlanetTerrain régénéré, deux passages par temps clair dont le dernier avec caméra dégagée. Les sondes, limites et captures sont dans docs/preuves/T077_T222.md et T222_rivage.jpg.
- Les rouleaux soulèvent la surface lue par la nage et les véhicules. Pas de poussée horizontale supplémentaire. Le film humide est une approximation du ressac.

### 2026-12-20 — L4, caméra et commandes, pic avant fermeture

- A3 : camera_look.sh en jeu 100 km, vues sol, ciel, retour et rotation. Volume global actif, EV -2 à 2,5, flou 0,2, vignette 0,3. La vue vers le ciel traverse des brins d’herbe. docs/preuves/T220_camera.*
- E9 : keyboard_look.sh, PID 47572 sortie 0, 12/12. Lettres brutes simulées via PlayerController, sans passer par la traduction du scénario. Windows FR automatique, QWERTY puis AZERTY forcés. Vitesse à pied et entrées Chaos en voiture, pas de frappe physique. docs/preuves/T221_keyboard.json.
- E18 : vsync_look.sh et presentmon.ps1 -Elevate -Seconds 180, PID 30668, sorties 0. vsync_tail.py aligne les compteurs QPC, docs/preuves/T212_tail.json. 300 images affichées en cinq secondes, jeu en arrière-plan sur 5221 échantillons. Le pic signalé avant fermeture reste à reproduire au premier plan.

### 2026-12-20 — T219, PresentMon installé et capture E18

- Console x64 2.6.1, empreinte vérifiée, signature Windows valide. Code 6 sans élévation. Avec presentmon.ps1 -Elevate -Seconds 180, sortie 0. Jeu en fenêtre réelle, vsync_look.sh borné à 300 s, sortie 0.
- Capture partielle du PID 23904 après acceptation UAC. 1188 images en Hardware Composed Independent Flip, 768 à SyncInterval 0 et 420 à 1. Voir docs/preuves/T219_presentmon.json et T219_vsync.json.
- Avant la capture, le scénario rapporte 76/60/78 i/s hors synchro, avec puis sans synchro pendant la demande UAC. En fin de scénario, 60 i/s dans les deux cas. Ne pas conclure sur la cause ni relever E18 sans reproduire au premier plan.

### 2026-12-20 — Vérifications L4 et reprise des essais véhicule

- E15 déjà acquis, gait et transitions en sortie 0. Dans le CSV empaqueté, camjump atteint 20,9 à l’image 662 sur la fenêtre 30–1300 (limite 60). Cela ne couvre pas toutes les transitions C12.
- T058 (818345b) compilation réussie, Keys 3/3 sortie 0, processus 18996. Windows 040c donne Z Q S D pour les cinq aides. E9 reste à 1 en attendant les mouvements en jeu.
- T218, deux sorties 0. AIM vide masquait AIM_TREE (2696 plantes, aucune cible). Essai explicite AIM=tree, 1026 plantes et un arbre abattu, captures et JSON dans docs/preuves/T218*. Correction 993c9da, trois cas de sélection contrôlés en Python.
- Usine (f7ee7dd), exception renouvelée uniquement pour le commentaire Bearer. Aucun transfert Git.

### 2026-12-20 — Vol rapide fini (E16 à 2), FPS et mode à l'écran (E17 à 2), plafond de 60 i/s en D3D12 cerné

- **Carrés qui clignotent** : le point d'anticipation suivait le nez de l'avion vers le haut et vers le bas. Il reste maintenant à la hauteur actuelle. Allers-retours visibles : 70 → 9.
- **Blocs de forêt qui surgissent à 500 m** : au-dessus des vallées, l'avion dépassait la hauteur des arbres préparés. En vol rapide, ils sont préparés jusqu'à 2,5 fois cette hauteur. Blocs : 32 → 2. Forêts qui vont et viennent : 91 → 9.
- **Coût** : nul, 25,1 ms contre 25,5 ms en médiane en temps réel.
- **Mode sous les FPS** : vu en jeu.
- **Synchro** : voir « Reprendre ici ».
- **Demande 111 consignée** (R105, D15, T213 à T216) : arbres abattus, écrasement, frottement des cimes, piste dégagée, pour tous les véhicules.

### 2026-12-20 — L4 : forêts, grottes, pluie et neige, nage, tenues ; vol rapide commencé (T201) ; mondes déclinés planifiés (M9)

- Arbres lointains en voxels Nanite (`build_far_trees.py`, dix arbres), à la place des cartes plates ; sol des forêts : 27 espèces de plus (126).
- Bois mort immobile au vent ; film d'eau et de neige décollé de la surface (plus de rayures d'ombre), objets Nanite dessinés sans Nanite tant qu'ils le portent.
- Caméra serrée (grottes) : la tête et les accessoires se masquent à moins de 60 cm. Cape et écharpe ne traversent plus le corps.
- Régulateur : temps lissé, patience doublée après une hausse ratée, nourri du vrai temps de travail.
- Notés à 2 : B3, B4, B5, B9, B12, B15, C13, C15, C16, G2, G18 (preuves `docs/preuves/L4_*`).
- Un blocage graphique de plus avec les voxels, non reproduit au lancement suivant (T198).
- Demandes 103 (R101) et 104 (R102) inscrites ; jalon M9, lot L6, tâches T201 à T210.

### 2026-12-20 — L3 atteint (7/7) : voyage dans le système et entre étoiles, parc de véhicules, échelles

- Voyage vers la lune et retour, saut vers une autre étoile, huit types de mondes parcourus à pied (L3_espace.md).
- Vélo, moto, voiture, hélicoptère et sous-marin (L3_D10_vehicules.md) ; huit échelles de carte (L3_D12_echelles.md).
- Plantage rare du rendu (`InstanceDataSceneProxy.h`) : `BatchUpdateInstancesTransforms(..., bMarkRenderStateDirty=true)`
  recrée l'objet de rendu, que le moteur lit pendant que sa propre tâche l'écrit. Passer `false` : les changements partent seuls.
- L'atmosphère d'Unreal coupe le soleil sous son sol : la masquer quand le corps de référence est l'étoile.
- Couleurs de sommets en 8 bits : une lumière faible s'y casse en paliers ; la passer par une coordonnée de texture.

### 2026-12-20 — L3 commencé : système solaire et types de mondes (partie pure)

- `PlanetSystem` : étoile, planètes et lunes tirées de la graine (tailles et distances à 1 %), orbites, rotations, zone
  d’influence, changement de repère (position et vitesse). `FPlanetShape::Of(corps)` : sol propre à chaque type (cratères,
  dunes, glace fissurée, lave, îles…). 4 essais neufs, vus en échec puis verts ; suite 103/103. Pas encore en jeu.
- Paquet Windows refait après L2 : `gait` et `transitions` PASS. Lancer ces scénarios avec `-benchmark -fps=60` : sans pas
  de temps fixe ils échouent (chargement), ce n’est pas un défaut du jeu.

### 2026-12-20 — L2 atteint (18/18) : véhicules contre plantes et rochers, sites, grottes, tenues, tissus

- G5, G6 : plantes couchées, arbres abattus, rochers brisés par les véhicules. B7 : camps, quais, pistes, ruines.
- B12 : grottes creusées dans les pentes. Reprises après D137 (T197) : les deux lampes invisibles, la lumière du ciel et
  l'éclairage de nuit éclairaient l'intérieur ; tout vient maintenant de champignons et de lichens visibles.
- C13, C15 : cinq tenues (touche T), cape et écharpe simulées au vent ; preuve L2_C13_C15_tenues.md.
- 99 essais verts, compilation groupée verte (`-DisableAdaptiveUnity`).
- Piège : ajouter à un TArray un élément de lui-même arrête le moteur ; copier d'abord.

### 2026-12-19 — L2 : fonds marins, végétation sous-marine et faune à 1 (T027, T091, T092)

- Rochers sous l'eau et herbe marine selon profondeur et température (`PlanetSea::SeagrassShare`) ; preuve L2_fonds_marins.md.
- Faune dessinée près du joueur selon le biome : troupeaux, volées, bancs en formes simples animées (`UPlanetFaunaComponent`) ; preuve L2_faune.md.
- Plantage du rendu en effaçant et rajoutant des instances chaque seconde : capacité fixe qui ne fait que croître.

### 2026-12-19 — L1 atteint : E15 et A7 à 1 (T131, T035)

- Version empaquetée Win64 (3,6 Go) : démarre hors de l'éditeur, scénarios transitions et gait PASS. Cuisson limitée à la carte, /ToolsetRegistry exclu.
- Chasse aux défauts : 72 534 plantes sur 4 sites, aucune flottante ; véhicules posés.

### 2026-12-19 — L1 : D7 et C12 à 1 (T022, T018)

- Hybride sol → 20,2 km → sol sans chargement (vitesse croissante au-dessus du début de l'espace).
- Mesure `camjump` dans les scénarios ; fondu de caméra en montant et descendant des véhicules (5,4 m de coupe → 7,7 cm par image) ; scénario des transitions vert à 60 cm.
- Premier empaquetage en échec : masquages de noms (`Look`, `Bindings`) visibles seulement en compilation groupée, corrigés.

### 2026-12-19 — L1 : B9, E14, E8 à 1 (T026, T119, T048)

- Arbres lointains jusqu'à 4 km (6 % des arbres, retirés des cellules proches) ; 2 550 en jeu, visibles à 300 m ; végétation réduite au plus de 20 % par le régulateur (la portée des arbres tombait à 280 m).
- Menu F10 : 9 touches réassignables, sensibilité souris et manette, conservées dans GameUserSettings.ini.
- Régulateur à quatre budgets : temps, plantes, tuiles (400), mémoire (12 Go). Constat : facteur bloqué à 0,4 sur ce poste (T192).
- 78 essais verts ; 3 essais neufs vus rouges d'abord. Compilation retardée par l'éditeur du titulaire (Live Coding), reprise après sa fermeture.

### 2026-12-19 — Vol : avion acrobatique, terrain sans saut, nuages étagés (R99, T189-T191)

- Avion : looping (Espace tenu), tonneau (double appui A/D), virage incliné, burst (Maj) et postcombustion, caméra de poursuite. Autopilote des scripts de mesure adapté (`perf_common.autopilot_on`).
- Terrain : tuiles demandées à la position prévue dans 2 s, transition de 0,45 s depuis la forme parente (tuiles sans collision).
- Nuages : la couche et l'air étaient ceux de la planète de 3 km (ciel noir dès 1 km). Couche 0,6-1,75 km sous le plafond (l'espace commence à 1,9 km), air étiré à quantité égale, réglages `planet.Cloud*`.
- Preuves : `docs/preuves/R99.md`. Un plantage GPU au lancement (CreateHeap) non reproduit. Reste B9 (végétation au-delà de 700 m).

### 2026-12-19 — Reprise du travail de codex-reprise, TerrainDesigner en 5.9

- Arbre laissé par codex-reprise (T188, T184, T037) relu (aucun secret), compilé (`build.sh` Succeeded) et essayé (`test.sh` 73 réussis, digest sans erreur nouvelle contre la référence, 36 plugins ajoutés chargés). Commité en trois lots ; T188, T184 et T037 closes.
- TerrainDesigner : recompilé en entier sous 5.9 (44 fichiers, aucun avertissement), `EngineVersion` passé à 5.9.0 : l'avertissement « fait pour 5.8 » du lanceur disparaît.
- E5 à 1 (session de 15 min de l'agent, `docs/preuves/L1.md`). L1 : E2, E3, E5 à 1 ; restent A7, B9, C12, D7, E8, E14, E15.

### 2026-12-19 — T037, contrôle des trois scènes

[Profil 02](preuves/T037-02.json), jeu autonome AgentMode à 100 km de rayon, 1080p demandé. PID 22276, sortie 0 ok, zéro erreur, aucun avertissement nouveau contre t037_01.log. Trois CSV distincts et 20 relevés par scène. Marche en forêt à 5 m/s, 26,78 ms. Avion contrôlé à 519 m/s et plus de 1 234 m du sol, 12,23 ms. Caméra à 150 km avec personnage au sol, 12,44 ms. D7 reste à vérifier par déplacement physique. Le rendu hors écran limite la comparaison aux performances du joueur.

### 2026-12-19 — T037, profils en jeu autonome

Chaque scène exige désormais un nouveau CSV stable. PID 33396, AgentMode, 1920 × 1080 demandé, 100 km, sortie 0 ok, aucune erreur ni avertissement nouveau contre biome_walk_reprise.log. Voir [profils](preuves/T037-01.json). Forêt 26,82 ms dont temps GPU 25,50 ms, phase avion 12,61 ms. E2 à 1. Le nombre de lignes CSV peut inclure des métadonnées. Altitude et possession non contrôlées, orbite non mesurée, performances à l'écran non établies.

### 2026-12-19 — Passage de L0 à L1

Les 45 couples biome et graine présentent un segment échantillonné de 400 m après recherche densifiée. G20 à 2 avec les parcours en jeu. Clôture T184 refusée par le contrôle de révision. Aucun fichier du titulaire enregistré.

### 2026-12-19 — Étendue des biomes, graines 7 et 42 (T184)

- Nouveau test de mesure `PlanetBiomeSeedsTests.cpp`, compilation éditeur réussie ; automation `Success`, code 0, `exit_request_forced`, mêmes 18 erreurs génériques qu'à la référence. Résultats détaillés dans `docs/preuves/T184/biome_seeds_20261219.txt`.
- Le test rapporte les valeurs mais ne teste pas les seuils de l'essai historique. Appliquer ceux-ci aux nouvelles mesures révèle cinq écarts listés dans `docs/preuves/T184.md` ; ils ne prouvent pas à eux seuls une absence de terrain praticable mais empêchent d'extrapoler la preuve de la graine 1337. G20 reste à 1.

### 2026-12-19 — Directions en prairie et forêt tropicale (T184)

- À chacun des deux points recherchés, quatre directions horizontales et 8 s d'entrée par direction : 23,45 à 37,36 m en prairie ; 15,66 à 34,74 m en forêt tropicale. Deux sorties 0, `reason: ok`, aucune erreur, aucun avertissement nouveau par rapport au journal du parcours. Les JSON sont conservés dans `docs/preuves/T184/` ; il s'agit de mesures locales, pas de traversées du biome entier.

### 2026-12-19 — Collision au point de plage (T184)

- `diagnose_beach_collision.py` : après plusieurs tentatives de lecture des résultats Unreal Python conservées dans `docs/preuves/T184/`, balayage `Pawn` bloqué à 7,45 cm par l'instance 9 du maillage `NordicForest/SM_Rock_B`, normale presque horizontale ; aucune collision à 50 ou 100 cm au-dessus de la sonde. Sortie 0, `reason: ok`, aucune erreur ; aucun avertissement nouveau contre le journal du parcours. Les autres directions étant praticables, aucune modification du rocher ; détail et limites dans `docs/preuves/T184.md`.

### 2026-12-19 — Diagnostic de marche à la plage (T184)

- `diagnose_beach_walk.py` : premier lancement interrompu par une méthode Python absente, trace conservée ; second lancement complet (`reason: ok`, 0 erreur). À partir du point de plage, en 8 s : 1,49 m sur +X, 23,41 m sur -X, 27,07 m sur +Y, 24,46 m sur -Y, en mode marche. La faible progression dans une direction reste à expliquer ; voir `docs/preuves/T184.md` et les deux JSON.

### 2026-12-19 — Banc de marche par biome (T184)

- `Scripts/agent/perf_biome_walk.py` mesure séparément les trajets courts à 13 points recherchés par biome, après téléportation et stabilisation ; distance, écart au sol, instances et temps d'image sont écrits progressivement dans `Saved/biome_walk_reprise_20261219_10000000.json`.
- Jeu autonome PID 39668 avec `-AgentMode` et limites : sortie 0, `reason: ok`, 0 erreur, 56 avertissements. Treize points mesurés ; plage 0 m, prairie 26,2 m, autres 46,5 à 171,4 m ; pics de 26,7 à 112,9 ms. Résultats et limites dans `docs/preuves/T184.md` et `docs/preuves/T184/biome_walk_20261219.json`. À examiner : immobilité en plage ; les temps d'image incluent le surcoût du rendu hors écran et ne sont pas comparables directement au budget à l'écran. Les parcours ne garantissent ni la traversabilité de toute l'étendue ni le maintien du même biome durant la marche.

### 2026-12-19 — Compilation et vues des biomes (T184)

- À la demande du titulaire, réservation `build` de `claude-eau` libérée après vérification des processus ; tâche, éditeur et compilation réservés par `codex-reprise`. `build.sh` : `Result: Succeeded` sur l'arbre local.
- PIE : cinq vues inspectées et conservées dans `docs/preuves/T184/` ; marais et sous-marin visibles, ainsi que savane, forêt tropicale et glacier. Les images historiques noires sont conservées. Aucune mesure de fluidité ni de parcours n'est déduite des images.
- Essai ciblé `BiomeExtent` : résultat d'automatisation `Success`, sortie 0 ; résultat AgentMode `exit_request_forced`, 18 entrées `LogAutomationTest: Condition failed` présentes aussi dans le journal de référence. Éditeur : sortie 0, `reason: ok`, mêmes 18 entrées et deux avertissements de performance nouveaux dans le digest. G20 inchangé.
- Suite `CodexMCPTest` sur cet arbre : 72 résultats `Success`, sortie 0 ; résultat AgentMode `exit_request_forced` et les mêmes 18 entrées d'erreur, aucune ligne d'erreur ou d'avertissement nouvelle selon le digest comparé à `Intermediate/agent_test.log`. Ce n'est pas un `verify.sh` complet ni une preuve de performance en jeu.

### 2026-12-19 — Reprise T184 et contrôle des preuves

- `coord.py status` et `handoff T184` consultés ; tâche T184 réservée et démarrée. Le suivi est cohérent (`tasks.py check`).
- Les captures marais et sous-marin ont la même empreinte et sont noires ; les limites du test et des captures sont ajoutées à `docs/preuves/T184.md`. Aucun score relevé.
- Aucun processus Unreal, UnrealBuildTool, MSBuild ou compilateur détecté au contrôle ; réservation `build` encore active. Aucune compilation ou validation en jeu effectuée sur l'état actuel.

### 2026-12-19 — Documentation Unreal 5.9 (T188)

- Documentation active, chemins moteur, procédure de veille, performances et consignes des agents actualisés ; observations 5.8 conservées comme historiques. Inventaire des dépendances régénéré depuis le moteur 5.9 et le manifeste local.
- Vérification documentaire, `tasks.py check` et `git diff --check` réussis. Clôture automatique refusée en raison des modifications préexistantes du projet et d'un test C++ ; tâche bloquée pour préserver ces fichiers. Compilation et essais Unreal non relancés : éditeur ouvert et réservation de compilation encore présente. Ne pas traiter les mesures historiques comme une validation de la configuration actuelle.

### 2026-12-19 — Clients ACP des agents externes de l'assistant (poste du titulaire)

- Préréglages du plugin AIAssistant (`AIAssistantExternalAgent.cpp`) : Claude Code `claude-agent-acp`, Codex `codex-acp`,
  Cursor `agent acp`, OpenCode `opencode acp`, Antigravity `agy acp`.
- Installés : `@agentclientprotocol/claude-agent-acp` 0.118.1 (mis à jour), `@agentclientprotocol/codex-acp` 2.16.1,
  `opencode-ai` 1.19.6 (npm global) ; Antigravity CLI 1.6.0 (`winget Google.AntigravityCLI`). `agy acp` et
  `opencode acp` répondent.
- Manque : Cursor CLI (`agent`), installateur officiel `irm 'https://cursor.com/install?win32=true' | iex` refusé
  par le mode automatique ; à lancer par le titulaire. Redémarrer l'éditeur pour qu'il voie le nouveau PATH.

### 2026-12-19 — 31 plugins de plus activés (D126, D127)

- Véhicules : ChaosModularVehicle(+Examples). Destruction : GeometryCollectionPlugin, Fracture, PlanarCut, ChaosCaching. Rendu : Volumetrics, ColorCorrectRegions, NeuralRendering. Animation : ControlRigDynamics. Audio : Soundscape, AudioModulation, AudioMotorSim, MotoSynth, MotorSimOutputMotoSynth. Mesure : WorldStreamingInsights, GameplayInsights, ExternalGPUStatistics, MemoryUsageQueries, PerformanceMonitor, ShaderToolkit, Reflex, SignificanceManager. Monde peuplé : GameplayBehaviorSmartObjects, MassCharacters, LevelStreamingPersistence, NNERuntimeORT. À évaluer : GeoReferencing, Water, WaterAdvanced, Buoyancy (monde plat, ne pas remplacer l'océan sphérique).
- Tous livrés avec le moteur. Chargement à vérifier au prochain lancement de l'éditeur des agents (journal comparé à la référence).

### 2026-12-19 — Plugins : tout activé (D125)

- Gardés : ActorModifier, ActorModifierCore, AlembicHairImporter, ApexDestruction, AutomationDriverTests (ajoutés par l'éditeur le 18 à 23 h 29).
- Activés : MetaHumanGenerator et GeometryToolset (éditeur), UnrealConsoleRuntime, MeshTerrainMode, LearningAgents. Binaires livrés et dépendances présentes dans le moteur ; chargement à vérifier au prochain lancement de l'éditeur des agents (aucun éditeur libre : mesure E5 en cours, éditeur PID 26152 non lancé par nous).

### 2026-12-19 — Claude (lot L0, T184)
- `52805fd`, `257f35c`, `575f86b`, `8cce3ef` : rayon 100 km par défaut, réglable 100-10 000 km ; départ émergé ; véhicules conservés ; essai 3 km retiré ; bancs `perf_flight`/`perf_origin`. `verify.sh` complet ok, 71 essais.
- D6 → 2 (vol de 169 km à 520 m/s), D13 → 2 (stable au départ, au quart de tour, à l'antipode). G20 reste 1 : revue visuelle des biomes à 100 km à faire.
- L'assistant d'Unreal a relu le travail (doublon Respawn/SpawnVehicles retiré) avant son abandon (R96). Le MCP n'était pas chargé dans la session de l'agent.
- `CodexMCPTest.uproject` modifié à 23:29 dans l'éditeur du titulaire (5 plugins en plus : ActorModifier, ActorModifierCore, AlembicHairImporter, ApexDestruction, AutomationDriverTests, et format réécrit) : non commité, à trancher.

### 2026-12-18 (nuit) — Claude (lots et grande planète)
- R93/R94 : planète de 3 km abandonnée (T101, T112, T115 abandonnées), T184 ouverte ; lots L0 à L5 définis (`docs/LOTS.md`, `docs/lots.json`), `Scripts/agent/lots.py` et son essai (`test_lots.py`, dans `verify.sh`).

### 2026-12-18 (soir) — Claude (passage à Unreal 5.9, T183)
- Branche `agent/claude/T183-ue59`, `eb95dfa` : projet et scripts agent sur `UE_5.9` ; compilation sans avertissement ; `verify.sh` complet ok. **Les assets enregistrés en 5.9 ne s'ouvrent plus en 5.8.**
- Défaut révélé par 5.9 : la copie d'`IMC_Sandbox` (adaptation AZERTY) sortait vide, plus aucune touche ne déplaçait le joueur ; copie reconstruite mappage par mappage.
- MCP 5.9 sur le port 8000 (`.mcp.json` inchangé). Plugins IA activés : AIAssistant, AgentCapability, ToolsetRegistry, LiveDebugViewMcp, AgentLook. Assistant réglé sur l'agent externe Claude Code (`claude-agent-acp`, préférences locales) ; le titulaire l'approuve dans l'éditeur.
- Grooms MetaHuman optionnels copiés de l'installation 5.8 vers 5.9 (hors dépôt). TerrainDesigner (tiers, 5.8) ignoré par 5.9 : seul le prototype l'utilise ; décision du titulaire.

### 2026-12-18 (suite) — Claude (escalade et assis T164)
- `55335fe` : cause = `AS_Climb` et `AS_Sit` n'animaient pas `ik_foot_l/r`, l'IK de l'ABP ramenait les pieds à la pose debout. `free_feet=True` ; écart du pied 35,6 → 0,4 cm (escalade), 76,3 → 0 cm (assis). Films avant/après de l'escalade.
- Reste : à juger sur une vraie paroi et assis en voiture ; l'assise n'est pas filmée. `M_PlanetOcean`, `M_PlanetRiver`, `M_PlanetMark` toujours modifiés (reconstruits par le script, non commités).

### 2026-12-18 — Claude (usine T165)
- `13e1a6a` : `inventory.environment()` ne transmet plus qu'une liste blanche de variables (`ALLOWED_ENVIRONMENT`) ; 179 essais OK. Les clés d'API par variable (ANTHROPIC_API_KEY…) ne passent plus : à ajouter si un agent en a besoin.
- **L'exception de `specfactory/inventory.py` (ligne 36) est retombée** car le fichier a changé (empreinte). Seul le titulaire la redonne : `python -m specfactory cases .` dans `factory/`.

### 2026-12-17 (nuit, suite) — Claude (neige progressive T173)
- `2584194` loi `PlanetSnow` (C++ et `snow.hlsl`) : stades, orientation, abri (toit < 6 m, canopée −30 %), épaisseur jusqu'à 30 cm ; 10 matériaux de décor et `M_PlanetWet` reconstruits ; essais `Snow.*`. Références : 5 photos CC en local (`Saved/SnowRefs`, hors dépôt), notes dans `docs/veille/neige.md`.
- Restes : sol sous toit non protégé, pas d'épaisseur géométrique, motif fixé au monde sur la végétation, épaisseur voiture/rochers non vue. `M_PlanetOcean`, `M_PlanetRiver`, `M_PlanetMark` reconstruits par le script mais non commités.

### 2026-12-17 (nuit) — Claude (houle T177, rouleaux T176)
- `6c89282` houle selon l'exposition (0,65 distance à la côte + 0,35 profondeur), même formule en C++ et dans `M_PlanetOcean` ; eau ouverte 26/84/90 % à 3/30/100 km ; 14 sphères suivent la surface.
- `e1606f4` rouleaux `PlanetSurf` (hauteur selon le fetch 4 cm à 1,1 m, Iribarren, amplitude ≤ 0,78 profondeur) ; film des plages longue et courte.
- Restes : `SeaHeightAt` sans rouleaux (écart ~0,39 × profondeur sur 10 m), coût GPU non mesuré, plongeant non comparé. Question : le déferlement pousse-t-il le nageur/bateau ? `shore.py` donne des images noires si soleil sous l'horizon.

### 2026-12-17 (fin) — Claude (T178 étapes 8 à 10, T182)
- `b9699fe` : relief proportionnel au rayon (sommet 1,5 % du rayon borné 200 m à 8,85 km, abysse 0,3 fois ; 3 km → 200/60 m, 30 km → 450/135 m, 100 km → 1,5 km/450 m) ; seuils d'espace comptés depuis le sommet ; avion quitté se pose ; vitesse de l'avion selon le rayon (520 m/s à 100 km) ; budget de plantes 60 000 respecté ; garde de position non finie ; `GroundAt`/`AltitudeAt` ré-exposées ; rentrée orbitale vue à 100 km. Voiture : l'échec venait du pilotage par script.
- `e334453` : exceptions de l'usine redonnées par le titulaire ; T182 close.
- Reste T178 : mesures en jeu autonome, plantage `ContainsNaN` (cause inconnue, garde ajoutée), cohérence vagues/nage à 100 km, gravité de surface, bruit répété tous les 8 km. Le titulaire vérifie la voiture de sport dans son éditeur.

### 2026-12-17 (suite) — Claude (planète paramétrique : T178, étapes 5 à 8 partielles)
- Étape 5 `ca53b03` : végétation à niveaux déduits du rayon ; forêt 146 818 / 124 040 / 88 924 instances à 3 / 30 / 100 km
  (avant : 80 724 / 38 649-47 501 / 6 696). Défaut indépendant : la forêt dépasse le budget de 60 000 même à 3 km.
- Étape 6 `014b7b9` : atmosphère posée d'après le rayon (`AtmosphereHeight`, 790 m), ciel centré ; essai `Air.FollowsTheRadius`.
- Étape 7 `361db1d` : bandes de mer non reproduites ; écume et moutons passés au hachage entier ; véhicules reposés après
  un Regenerate en jeu. Cohérence vagues visibles / nage / bateau à 100 km non mesurée.
- Étape 8 `6d7796c` (partielle, éditeur PIE) : marche 100 m/s, 4 images > 50 ms (max 125 ms) ; avion 21 km, 6 images > 50 ms.
  Verticale ≤ 0,60°. Non conclus : voiture sur 10 km (pilotage par script, `playtest.py vehicles` cassé),
  rentrée orbitale, marche réelle. Avion quitté en plein ciel reste immobile (défaut hors rayon).
- Plantage `ContainsNaN` : non reproduit en 19 téléports, cause non établie, aucun changement.
- Restes : bruit répété tous les 8 km, volcans plafonnés à 400, ciel gris au-dessus de la mer, étapes 9 (voyage rapide) et 10.

### 2026-12-17 — Claude (planète paramétrique : T178, étapes 0 à 4)
- Référence figée à 3 km (`Planet.Reference3km`) ; découpe et collision à la hauteur réelle ; relief exprimé en mètres
  (`Scale`, `Rise`, identique au bit près à 3 km) ; sol précis loin du centre ; niveau le plus fin déduit du rayon.
  Chaque étape : `verify.sh` vert, commit signé (`98600f1` à `80bf8db`), chiffres dans `docs/preuves/T178.md`.
- Mesures (éditeur) 3 / 30 / 100 km : tuiles 104 / 135-168 / 167-207, `BuildNow` 0,40 / 0,59 / 0,79 s, image moyenne
  21,7 / 18,5 / 16,7 ms, aucune image au-dessus de 50 ms en marche.
- Valeurs de départ proposées (non confirmées) : montagnes 1,5 km et abysses 300 m à 100 km ; 600 m et 200 m à 30 km.
- Reste constaté à 100 km : végétation (niveaux absolus, 6 696 instances contre 80 724), eau (bandes et hauteur près
  des côtes), **plantage éditeur** `ContainsNaN` dans `AnimNode_FootPlacement` au deuxième téléport, atmosphère et
  nuages non recalés, bruit répété tous les 8 km. Étapes 5 à 10 non faites.

### 2026-12-17 — Claude (framework : faille de téléchargement à la demande, T182)
- Un dépôt « clone partiel » non fiable pouvait faire lancer une commande par `git` : essai vu en échec, puis
  `inventory.git` pose `GIT_ALLOW_PROTOCOL` vide et `GIT_NO_LAZY_FETCH` (178 essais réussis).
- **Indexé, non commité** (1Password verrouillé). Les exceptions d’`inventory.py` et de son essai sont tombées : le
  titulaire doit les redonner (`python -m specfactory cases .` les montre).

### 2026-12-17 — Claude (rivières et cascades, première version : T067)
- 22 cours tirés de la graine, tous finis à la mer (le plus long : 1 186 m), 39 lacs, 91 chutes ; lit et vallée creusés,
  eau visible et nageable. Pour voir une cascade : console, `planet.Visit water:fall-view`.
- Limites : nappe sans embruns ni son, bords anguleux, 50 points de ruban sur 1 278 au-dessus d’un terrain plus bas,
  aucun confluent sur la graine, coût GPU non mesuré, mouvement non jugé. À juger par le titulaire.
- Reste : hydrographie plus riche (grille, érosion, pluie selon le vent) avec la planète paramétrique (T178).

### 2026-12-15 — Claude (framework : relecture du code corrigé, T134)
- Second agent : défauts bien corrigés mais plusieurs corrections contournables (`9b04846`, 176 essais).
- Revue de sécurité : `rules check` lançait le `gpg.program` d’un dépôt non fiable à la lecture de l’historique ;
  essai vu en échec puis corrigé dans `rules.py` (177 essais). `inventory.py` intact, son exception tient.
- Restes dans `docs/preuves/T134.md`. Au titulaire : préversions SemVer ; publier tel quel un `VERSION` sans version
  au changelog, ou l’incrémenter ?

### 2026-12-15 — Claude (véhicules et entrée atmosphérique : T179 à T181)
- Bulles : bateau, avion et hybride jouaient le même gabarit « fontaine » ; effets propres à chaque engin et à chaque sol.
- Voiture de sport : les assets `SportsCar` modifiés sur le disque (pas par un agent) ajoutent une collision qui passe
  sous le sol et projetait la voiture ; la carrosserie ignore désormais le sol et sa voiture.
- Entrée : densité de l'air et vitesse, en retombant seulement ; gaine sur la forme de l'objet. `verify.sh` vert.
- Attend le jugement du titulaire ; restes dans `docs/preuves/T179.md` à `T181.md`.

### 2026-12-14 soir — Claude (agents à tour de rôle : nage, usine)
- Nage (T175) : onze clips du Game Kit Controller copiés dans `H:\ue5.8\AnimSources\GKC` (hors dépôt, licence Asset
  Store) ; bloqué par la session Unity expirée. La brasse et le surplace disparus sont les clips Mixamo retirés par
  `7695329` ; le crawl généré joue depuis à toute vitesse.
- Usine (T134) : `changelog`, `rules`, `cli` relus, défauts corrigés, 168 essais réussis. **Non commité** : 1Password
  refuse de signer ; 44 fichiers indexés dans `H:\ue5.8\CodexMCPTest-usine`. À relire par un second agent.
  Préversions SemVer : à décider.
- Éditeur Unreal du titulaire ouvert : aucun travail d’agent dans l’éditeur. Erreur du matin : lancer des commandes
  sans vérifier quel éditeur répondait (ouverture d’une partie dans le sien).

### 2026-12-14 — Claude (eau et humidité : T169, T170, T171)
- Jonctions sous l’eau : les rabats entre carrés de mer passaient devant la surface ; masqués quand l’œil est sous
  la mer. Mer vue d’avion : moiré des vagues planes et ombre lue sans filtrage (deux réglages moteur).
- Humidité (R76) : niveau d’eau entretenu par chaque pluie, rien sous la surface de la mer, neige qui revient.
- Pas vu : séchage sous la bruine (tests seuls), véhicules à demi immergés. Restes de la mer : T172. Mer à 150 m :
  17,7 ms de GPU, au-dessus du budget (15,7 à 16 ms déjà avant).

### 2026-12-14 — Claude (essai Mixamo refusé, nage de côté, eau)
- Le titulaire refuse les animations (« avant c’était mieux ») : carte et code d’avant rétablis (`7695329`), assets
  Mixamo gardés mais non joués. Leçon : ne pas brancher un clip jugé sur images fixes ; le faire voir en mouvement.
- T163 : le Blueprint du personnage ramenait le corps sur la vue (`5074850`) ; en attente de jugement.
- T164 confirmé : `AS_Climb` et `AS_Sit` n’animent pas les os d’IK (48 et 76 cm).
- En cours, agent eau : T169, T170, T171 (R76). Exceptions de l’usine redonnées, branche T134 fusionnée.

### 2026-12-13 — Claude (animations Mixamo : T158, T159)
- Téléchargées par l’extension Claude dans Edge, session du titulaire (`@browser`) : Y Bot et quatre clips, dans
  `H:\ue5.8\AnimSources\Mixamo`. `import_mixamo.py` importe et recible ; surplace et brasse remplacent les clips
  générés, le crawl généré reste pour le sprint.
- Pièges : après reciblage, les os d’IK des pieds restent en pose de référence et le corps flotte à la hauteur de la
  source ; l’aperçu d’une pose dans l’éditeur passe par `animation_data` du composant.

### 2026-12-13 — Claude (T161 close)
- Décisions du titulaire appliquées, puis quatre relectures jusqu’à l’acceptation. Elles ont trouvé : liste élargie
  dans un correctif, identifiant du projet effacé, fichier échangé entre inspection et copie.
- Piège : une exception tombe dès que le fichier change ; la redemander au titulaire, ne jamais l’écrire soi-même.

### 2026-12-13 — Claude (agent nage : T152)
- Roulis des bras, tête, jambes : règles en C++ testées, appliquées par `ABP_PlanetSwimPose` (post-traitement).
  `verify.sh` vert. Jambes pendantes corrigées (l’IK de l’ABP tirait les pieds : clips régénérés).
- Pièges : ne pas appeler l’ABP d’origine par graphe lié (pose en A) ; `build_assets.py` ne recrée pas un ABP
  existant ; un virage simulé par paliers fausse la vitesse de virage.

### 2026-12-13 — Claude (agents relancés : usine et étude ; T161)
- Agent usine : tri des écarts de T134, trois défauts corrigés. Agent étude : T157, sources d’animations.
- T161 réalisée. L’évaluateur ne voit que chemin, type, règle et ligne masquée ; son avis varie d’un passage à
  l’autre sur un faux secret d’essai : il conseille, le titulaire décide.
- Pièges : sous Windows l’entrée `NUL` passe pour un clavier ; une règle de masquage trop large change l’avis.

### 2026-12-13 — Claude (1Password en place, T162)
- Compte de service `compte-local` vérifié : seul le coffre `Agents`. Jeton chiffré hors du dépôt, à renouveler vers
  le 2027-03-13 (`docs/procedures/secrets-1password.md`). L’usine ne transmet plus les variables `OP_*`.

### 2026-12-13 — Claude (R71, secrets des agents)
- Procédure écrite (`docs/procedures/secrets-1password.md`), `op` absent de la machine. Attend le titulaire
  (installation, coffre, compte de service, dépôt du jeton), puis vérification et T162.

### 2026-12-13 — Claude (demandes R69 et R70)
- R69, animations nautiques : quatre tâches (T157 à T160), liste des sources consignée, non vérifiée.
- R70, secrets : copie sur liste désignée et agent évaluateur ; conception écrite, à approuver avant le code (T161).

### 2026-12-13 — Claude (reprise après redémarrage du PC ; essai T134)
- Seul travail coupé : l’essai `adopt --revisions`. Relancé avec la même commande, il a repris où il en était.
- Piège : la détection de secrets écartait `inventory.py` de la copie sans le dire ; `adopt` le dit désormais
  (`withheld`, et échec si c’est du code). Les règles de détection ne changent pas (choix du titulaire, T136).
- Piège : un relecteur qui ne peut pas lire rend un « écart bloquant », gardé comme une relecture ; l’effacer
  pour la refaire.

### 2026-12-13 — Claude (rendu sous-marin, T072 et T034)
- `M_PlanetUnderwater` (`build_underwater.py`) : absorption et diffusion par couleur, mêmes coefficients que
  l’océan (`FPlanetShape::WaterCoefficients`), lueur proportionnelle au soleil. Teinte, flou et brouillard retirés.
- Pièges : `build.sh` refuse sans `AGENT_NAME` et le journal lu est alors l’ancien ; les mèches n’écrivent pas la
  profondeur (cartes sous l’eau) ; la passe reçoit l’image sans pré-exposition.

### 2026-12-13 — Claude (verify.sh, sécurité, rétro-spécification)
- `verify.sh` complet (commits, LFS, tests, compilation, scénario, journaux dans `Saved/Verify/`), rc=0.
- Il a trouvé une compilation complète cassée (nom masqué), corrigée. Piège : la compilation partielle ne suffit pas.
- Plugins de pilotage de l’éditeur réservés à l’éditeur (ils auraient été livrés avec le jeu).
- `describe` (usine) essayé à l’aveugle avec Claude (`docs/preuves/T118.md`). Codex échoue : modèle
  `gpt-6.3-astra` refusé par le compte, à régler dans `~/.codex/config.toml` par le titulaire.
- Piège : mon environnement pose `NoDefaultCurrentDirectoryInExePath`, ce qui masque des détournements.

### 2026-12-13 — Claude (usine : couverture, vérité des tâches, installation)
- `factory/` : `check` (T117) et `install`/`uninstall` (T132), 29 tests, essayés depuis une copie hors dépôt.
- T129 bloquée : les Blueprints du personnage référencent Mover.
- Suite de l’usine : T133 (outils existants), T118 puis T134 (rétro-spécifications), T135, T136, T137.

### 2026-12-13 — Claude (rejeu des essais en jeu)
- Déplacements et véhicules rejoués (`docs/preuves/rejeu-20261213.md`), aussi avec recentrage permanent.
- T011, T013 à T016, T019, T021 closes. Deux échecs venaient des essais (bateau vers la côte, enchaînement du dérapage).
- Piège : une capture dans la végétation ne prouve rien ; `clear_shot` la masque.

### 2026-12-13 — Claude (origine flottante)
- Défaut : le joueur n’était déplacé que posé sur la planète ; en saut, elle reculait sous lui. Corrigé, commit 5de0783.
- Piège : déplacer l’acteur emporte déjà les corps d’un ragdoll ; les déplacer en plus les décale deux fois.
- T114, T116, T141 closes.

### 2026-12-13 — Claude (registre des demandes)
- Les messages de la conversation relus ; 75 demandes dans `docs/DEMANDES.md`, chacune liée à une exigence, une
  tâche ou un critère. Contrôle ajouté à `tasks.py check` (10 tests sur 10).
- Ajouts : R62, critères E14, E15, F16 à F19, G25, tâches T119 à T141. Corrections : cahier (plusieurs planètes
  n’est plus hors périmètre, biomes, véhicules, rayon), T058, T060, T099 remises à faire, T101 après T115.
- Fidélité des reformulations non relue par un autre agent (T139).

### 2026-12-13 — Claude (météo en jeu ; cadre de reprise)
- `PlanetWeather` (testé) et `PlanetSky` : nuages qui se ferment, soleil et image ternis, brouillard, pluie,
  neige. `planet.Weather` 1, 2, 3 force un temps ; les quatre ont été vus en jeu. Pluie sans son.
  Pièges : le brouillard par défaut est noir, donc invisible sous cette atmosphère ; l’exposition automatique
  annule un soleil assombri.
- Jeton Android retiré et plugin désactivé ; aucun jeton recréé au redémarrage. L’ancien reste dans
  l’historique Git.
- Cadre relu : scripts de jeu et de capture entrés dans le dépôt ; `ue.sh` échoue désormais quand le script
  échoue et accepte un commentaire contenant `.py`.
- Écart de ma part : éditeur et tâche non réservés pendant une partie de la séance.

### 2026-12-13 — Claude, avec Codex et un second Claude par ACP
- Climat et biomes (`FPlanetShape`) : fosses, volcans, marais, hauts plateaux ; 15 valeurs testées sur 3 graines.
- Sol teinté par biome, végétation propre (93 entrées sur la carte). `FindBiome` sert aux visites et aux essais.
  Vu en jeu : 13 biomes. Volcan : le personnage arrive bien ; les vues depuis l’orbite d’une première visite
  venaient sans doute d’une frappe dans la fenêtre de jeu (non prouvé).
- Faune (agent Claude) : table et règles. Renommé `EMedium` en `EHabitat` (conflit avec les cheveux).
- Scénarios (agent Codex) : corrigés pour la distance (recentrage), le clavier AZERTY (touches désignées par
  leur position QWERTY) et le chemin de carte sous Git Bash. Deux passes au relevé identique.
- Particules : 0,7 ms mesuré avant de les retirer de l’éclairage indirect ; à remesurer.
- Délégation : `npx acpx@0.25.0 <codex|claude> exec`, chacun dans sa copie (`git worktree`), sans build ni éditeur.

### 2026-12-13 — Claude (texture du sol, essais de performance)
- Retour du titulaire : texture d’herbe au sol étirée. Corrigé dans `build_materials.py`, vu après redémarrage.
- Essais proposés par Opus sur la performance : aucun gain utile (tableau dans `PERF.md`).

### 2026-12-13 — Claude (sons par biome)
- Oiseaux et insectes synthétisés selon le biome sous la caméra (règles et signal testés). Non écoutés.

### 2026-12-13 — Claude (herbe rase, ombres du feuillage)
- Demande du titulaire : l’herbe n’est pas toujours haute. `FPlanetShape::GrassGrowth` (testée) : plaques rases
  d’au plus 11 cm, touffes triplées dans le tapis pour couvrir le sol. Vu en jeu.
- Ombres du feuillage figées pendant le vent : -0,5 ms.

### 2026-12-13 — Claude (rivières ; océan réparé)
- **Correction.** Depuis c90d75d, `M_PlanetOcean` ne compilait plus au chargement : la mer était dessinée avec le
  matériau par défaut. Les captures « eau transparente » venaient de la session de construction, et la barre
  sombre venait surtout de là. `delete_all_material_expressions` laisse les nœuds de sortie personnalisés.
  Toujours vérifier un matériau après redémarrage.
- Rivières (`FPlanetShape::River`, test `RiversCutTheLowlands`) : vues en jeu, eau transparente, nage.
- Mer : 19,5 ms (et non 17,0). Une trace discrète reste visible sous l’eau près d’une jointure.

### 2026-12-13 — Claude (mesures en mer et en vol)
- `perf_scenes.py` : mer 17,0 ms (95e centile 18,8), vol 16,7 ms (18,6). Pires images 55 et 38 ms : à-coups
  à analyser avec Insights.

### 2026-12-13 — Claude (ambiance sonore, réglage des cheveux)
- `PlanetAmbience` : niveaux (règles testées) et synthèse par bruit filtré dans un `USynthComponent`.
- Vérifié en jeu autonome par enregistrement de la sortie. En PIE, l’enregistrement reste muet (même avec un
  son du projet) : ne pas s’y fier. Personne n’a encore écouté le mixage.
- `planet.HairSimulation 0` : 18,1 ms au lieu de 19,5.

### 2026-12-13 — Claude (barre sombre en mer : diagnostic)
- La barre disparaît quand on masque la section mer : c’est bien l’eau. Caméra à la ligne d’eau (altitude -1 cm),
  matériau à double face ; la barre dépasse l’horizon, donc probablement une crête de houle vue par la tranche.
- Essai rejeté : jupe de mer repliée sous la cellule voisine, sans effet démontré. Ne pas recommencer sans
  une prise à houle figée.

### 2026-12-13 — Claude (allures à pied, T010)
- Scénario `gait` ajouté à `playtest.py` : il injecte les actions Enhanced Input de GASP (les touches simulées
  de `PlanetInput` ne les atteignent pas). Course 500, sprint 700, accroupi 225, saut, rebord de 2 m : vus.
- Non jugé : fluidité des transitions, animation de saut d’obstacle sur un mur bas.
- Performance : leviers mesurés dans `PERF.md` ; 16,7 ms demande un arbitrage visuel du titulaire.

### 2026-12-12 — Claude (herbe au loin, T083)
- Cinquième strate (touffes larges, 150 m, sans ombre) sur les mêmes cellules que la couverture du sol ; le
  gouverneur ne réduit plus les strates d’herbe sous 0,8. L’herbe suit la neige peinte par le sol.
- Vu en PIE : prairie dense au sol et depuis 25 m de haut. 19,5 ms en jeu seul (+0,3 ms). Non mesuré en
  déplacement ni en vol ; pas de vue sur une très grande plaine (le point de départ est surtout enneigé).

### 2026-12-12 — Claude (eau transparente et courants, T077, T078)
- `PlanetWaves::Current` (testée) et même formule dans le shader. En Single Layer Water, l’entrée Opacité
  couvre la surface : la laisser à l’écume, sinon l’eau reste opaque.
- Vu en jeu : bateau, nage, plongée. Défaut restant : sous l’eau, une barre sombre à l’horizon (jointure de
  morceaux de mer). Vagues de rivage non refaites ; pas de rivières. Performance en mer non mesurée.

### 2026-12-12 — Claude (tapis d’herbe, T076)
- Strate 3 : cellules de 18 m dans 35 m, petites touffes Nanite sans ombres ni présence dans le tracé de rayons.
- Capture en jeu : prairie dense ; +0,7 ms. Essai seulement à l’arrêt : pas encore mesuré en déplacement.

### 2026-12-12 — Claude (veille, extensions, travail à plusieurs, R38 à R40)
- `Scripts/agent/coord.py` (réservations, notes, reprise ; 8 tests) et garde dans `ue.sh`, `build.sh`,
  `start_editor.sh`. Procédures communes dans `docs/procedures/` ; `GEMINI.md` et `QWEN.md` renvoient à `AGENTS.md`.
  Essayé avec ce seul agent : aucun essai réel avec un autre fournisseur.
- Veille herbe dans `docs/veille/herbe.md` (`Scripts/agent/yt.py`). Démo Unity non identifiée.
- 14 extensions du marketplace officiel installées (actives à la prochaine session) ; `clangd` manque.

### 2026-12-12 — Claude (cheveux longs, vent commun, profilage, R31 à R37)
- Coupe longue (copie de la coupe MetaHuman) liée au visage, simulée. Piège : surcharger les réglages d’un groom
  désactive la simulation sans `SolverSettings.bEnableSimulation`.
- Vent commun branché dans six matériaux maîtres tiers (inactif hors jeu : `MPC_PlanetWind.Enabled` = 0).
  Piège : en mode Jeu, l’enregistrement d’assets échoue en silence ; `build_wind.py` l’exige arrêté.
- Tests 15/15. Image 18,3 ms (voir `PERF.md`). Nouvelles demandes R31 à R37 inscrites.

### 2026-12-12 — Claude (essai complet, clavier, dérapage, nouvelles demandes)
- Essai scripté : tous les scénarios passent. La voiture « immobile » butait sur le véhicule voisin : sites de
  départ espacés de 12 m. Rebond mural : l'essai appuyait trop tard ou trop tôt.
- QWERTY/AZERTY par position physique (`PlanetKeys`), dérapage (6° sans frein à main, 35° avec). Tests 12/12.
- R19 à R30, critères G, B11-B13, C13, D8-D10, E9, A9, F7 ; inventaire des assets (`ASSETS.md`).

### 2026-12-12 — Claude (déplacements, contenus, crash)
- Règles pures `PlanetMoves`, entrées simulables `PlanetInput`, HUD séparé, plongée, rebond mural, EVA. Tests 7/7.
- Animations nage / surplace / escalade générées, glissade sans root motion, bateau, avion, hybride
  (`build_assets.py`) ; MetaHuman Kellan affiché en jeu.
- **Crash** dès ~80 m de marche : couper la simulation physique d'une voiture Chaos lointaine. Un premier
  diagnostic (corps d'instances au recentrage) était faux. Les voitures lointaines sont maintenant détruites
  puis recréées. La collision des instances reste limitée aux cellules proches (mémoire).
- R18 (niveaux de détail de l'orbite au grain) : spec, critères A8, B10, E8, tâches.

### 2026-12-12 — Claude (ingénierie et premier essai en jeu)
- Règles d'ingénierie, domaine, specs, README, changelog, version 0.1.0, critères F.
- Premier PIE : personnage au sol, 546 tuiles, 9 000 à 19 000 instances, voitures, ~51 images/s (indicatif).
- TDD sur `PlanetShape` : neige à 30 % des terres et relief hors bornes ; corrigés, 4/4 tests.
- La carte doit être reconstruite (`build_map.py`) quand le point de départ change.
- Incident Git : signature 1Password refusée une fois puis changement de branche éditeur ouvert (fichiers
  verrouillés). Aucune perte ; trois `.uasset` non commités d’avant session restaurés depuis leur sauvegarde.

### 2026-12-12 — Claude (cahier des charges et suivi)
- Demandes R12-R16 ajoutées : rendu Unrecord, richesse GTA 6 / Genesis, déplacements Apex, plongée, EVA.
- `docs/CAHIER_DES_CHARGES.md`, `docs/tracking.json`, `Scripts/agent/tasks.py` ; TASKS et CRITERIA générés.
- Carte créée (38 espèces) ; la capture montre ciel et nuages mais pas de terrain (0 tuile).

### 2026-12-12 — Claude (suite)
- Module complet compilé (code de sortie 0). `SandboxCharacter_CMC` restauré (b6839eb) ; il ne contient pas
  `BP_PlanetaryWalkComponent`. Les deux voitures Chaos se chargent.
- Manquent aux voitures : textures de carrosserie de la sportive, quelques assets d'interface non critiques ;
  `SM_SportsCar` n'a aucune collision simple.
- `ProceduralPlanet` transmet le centre de chaque tuile au matériau (CustomPrimitiveData 0-2).
  **À recompiler** (éditeur fermé) avant de juger le texturage.
- Matériaux créés : terrain 613 instructions, océan 319.

### 2026-12-12 — Claude
- Gameplay : `PlanetCharacterComponent`, `PlanetCraft`, recentrage de la planète, falaises.
- Modèle Véhicule d'Epic copié dans `Content/Vehicles` et `Content/VehicleTemplate`.
- Première version du module compilée ; unity build désactivé dans `TerrainDesigner.Build.cs` (conflit de noms).
- `bRemoteExecution=True` ajouté à `DefaultEngine.ini`.
- Décision : garder le personnage CMC (déjà : sprint, accroupi, saut, traversée, `Ragdoll_Start/End`).
- Aucune anim de nage/escalade dans le projet : à générer. Glissade : `Animations/Slide`, montages en `DefaultSlot`.
- Les `.uasset` modifiés au début de session sont sauvegardés (dossier temporaire) et restent non commités.
- Aucun commit fait : l'utilisateur ne l'a pas demandé.

### 2026-12-13 — Claude, Codex (usine, personnage)
- Personnage (demandes 54 à 56) : au repos la mer arrive aux omoplates (T143) ; plus de neige sur la tête ni de
  film sur les cheveux (T142) ; nage procédurale inscrite (R63, C16, T144).
- Usine : relectures successives de Codex, chaque défaut corrigé avec un essai d’abord (copie jugée et historique
  hors d’atteinte de l’agent, mots de passe, motifs bornés, désinstallation liée au dossier, outils jamais pris
  dans le dossier courant).
- Adoption réelle (rédacteur Claude, relecteur Codex) : 6 spécifications sur 7, 16 écarts bloquants à corriger.

### 2026-12-13 — Claude (nage, usine)
- Nage : `PlanetSwim` (spec `docs/specs/nage.md`), corps tête la première en plongée, roulis, houle, cadence.
  Vu en PIE ; les clips restent ceux générés par script.
- Usine : une branche et un worktree par agent (`flow`), changelog et version (`changelog`), règles
  d’ingénierie (`rules`), chacun testé puis essayé en réel.

### 2026-12-13 — Publication publique (R72, T166)

Copie de e16840b publiée sur https://github.com/K4M1coder/unrealtest (main, df38c41). Sources, scripts, configuration, documentation filtrée et carte PlanetExplorer. Les contenus tiers et dérivés restent locaux. Clone anonyme vérifié, git fsck et 4 tests de sécurité réussis. Les preuves historiques du suivi ne se résolvent que localement. Aucun essai PIE du clone.

### 2026-12-13 — Historique public filtré (R73, T167)

153 commits de développement jusqu’à e16840b, puis publication c377c4d. Identité GitHub publique, dates et messages vérifiés, trois commits vides. Ancien jeton Android retiré. Seul README.md diffère de df38c41 au sommet. Sauvegarde locale .git/unrealtest-before-history.bundle et correspondance .git/unrealtest-commit-map.tsv. Clone anonyme, fsck et 4 tests de sécurité réussis.

### 2026-12-13 — Racine commune locale (R74, T168)

Après sauvegarde vérifiée .git/T168-local-before.bundle, git replace --graft c7c30f3 2fd4efd. Base commune vérifiée sur 23 branches locales et dans les deux copies de travail. Références, index et fichiers de travail préservés pendant la greffe. Les 153 objets signés restent intacts, le remplacement local du premier est non signé. Les outils ignorant refs/replace voient les deux racines originales. Annulation locale par git replace -d c7c30f3. Aucune publication.
