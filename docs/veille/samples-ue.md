# Veille : exemples Unreal d'Epic, ce qu'on peut en tirer

Étudié le 2026-12-13, en lecture seule (documentation, moteur 5.8.1 installé, contenu et code du projet).
Le projet utilise maintenant UE 5.9 : cet état et les actions proposées ci-dessous sont historiques et doivent être revérifiés dans le suivi courant.
**Rien n'a été essayé** : ni éditeur, ni compilation, ni jeu.

Repères de lecture : **[Lu]** = écrit dans la source citée ; **[Local]** = constaté dans un fichier de ce poste ;
**[Déduit]** = mon raisonnement, à vérifier. Les noms relevés dans un `.uasset` viennent d'une recherche de
chaînes : ils prouvent qu'un nom est présent, pas comment le graphe l'utilise.

## L'essentiel

- Aucun exemple consulté ne traite la nage. Le Game Animation Sample (GASP) fournit l'outillage, pas les clips.
  **[Lu + Local]**
- La nage actuelle a des défauts de logique corrigeables sans acheter d'animations (voir T1 et T3). **[Local]**
- Le plugin Water n'est pas adaptable tel quel à une planète sphérique ; ses matériaux sous-marins sont une bonne
  base de travail. **[Déduit]**
- Aucun exemple ne donne une solution prête pour les 2,8 ms qui dépassent du budget. **[Déduit]**

## État constaté de la nage [Local]

`Source/CodexMCPTest/PlanetCharacterComponent.cpp` (`UpdateSwim`), `PlanetMoves.*`,
`Scripts/ProceduralPlanet/explorer/build_assets.py`.

- Déplacement en `MOVE_Flying` (pas `MOVE_Swimming`), vitesse visée 260 ou 420 cm/s, courant ajouté à part.
- Deux montages dans `DefaultSlot` (`AS_Swim`, `AS_SwimIdle`), choix binaire au seuil de 60 cm/s, sans
  hystérésis, cadence constante (1,0) quelle que soit la vitesse.
- Le corps ne tourne qu'en lacet (rotation tirée de la vitesse horizontale) : en plongée verticale, il reste à
  plat. Aucun roulis, aucune inclinaison avec la houle (seule la hauteur est suivie).
- Les deux clips sont générés par script avec des sinusoïdes sur bassin, `spine_03`, tête, bras et jambes. Ni
  clavicules, ni mains, ni pieds, ni roulis du tronc (`roll = 0.0` dans `crawl`).
- L'EVA réutilise `AS_SwimIdle`.
- Aucun fichier nommé `*swim*.uasset` hors de ces deux-là (projet, moteur, `H:\ue5.8`, `G:\unreal`). La recherche
  porte sur les noms : un clip nommé autrement aurait échappé.

Ce que le GASP du projet offre déjà :

| Élément | Constat |
|---|---|
| `SandboxCharacter_CMC_ABP` | Noms présents : Motion Matching, Chooser, BlendStack, Orientation Warping, Steering (expérimental), Offset Root Bone, Foot Placement, Leg IK, `DefaultSlot`, `Flying`. Aucun `Swim` |
| `E_MovementMode` | OnGround, InAir, Sliding, Traversing, Flying, Ragdoll |
| `CHT_PoseSearchDatabases` | Aucune entrée nommée Swim |
| `H:\ue5.8\GameAnimationSample` et VaultCache `GameAnimationSample_5.8` (7,0 Go) | Déjà présents, rien à télécharger |

## Techniques retenues

### T1. Une règle de nage pure qui pilote l'animation (P1)

- **Source** : méthode du projet (règles pures testées, `docs/INGENIERIE.md`) ; organisation de GASP, où les états
  de jeu sont rangés en énumérations lues par les Choosers **[Lu]**
  (https://dev.epicgames.com/documentation/unreal-engine/game-animation-sample-project-in-unreal-engine).
- **Apport** : C16 (vitesse, direction, houle, courant, transitions) devient testable sans éditeur.
- **Application** : nouveau `PlanetSwim.h/.cpp` et son test. Entrées : vitesse relative à l'eau (donc sans le
  courant), verticale, consigne, pente de la houle, immersion. Sorties lissées : allure (0 sur place, 1 brasse ou
  crawl, 2 rapide), tangage, roulis, inclinaison de houle, phase de battement (avancée selon la distance parcourue,
  avec un minimum sur place), poids surface ou immersion. Ajouter une hystérésis (par exemple entrée 80, sortie
  40 cm/s, à régler). La pente de houle s'obtient en échantillonnant `PlanetWaves::Height` en deux points voisins.
  **[Déduit]**
- **Coût et risques** : négligeable en temps ; aucun asset.

### T2. Blend Space synchronisé dans un graphe séparé, plutôt que deux montages (P1)

- **Sources** : Blend Spaces, lissage (dont ressort amorti) et cadence liée à un axe
  (https://dev.epicgames.com/documentation/unreal-engine/blend-spaces-in-unreal-engine) ; Sync Groups et Sync
  Markers, qui gardent des cycles de durées différentes en phase
  (https://dev.epicgames.com/documentation/unreal-engine/animation-sync-groups-in-unreal-engine) **[Lu]**.
- **Apport** : transitions continues entre sur place, brasse et crawl, sans coupure de cycle.
- **Application** : `ABP_PlanetSwim` en couche liée (ou sous-graphe lié), branchée dans
  `SandboxCharacter_CMC_ABP` sur l'état de nage, en amont du `DefaultSlot`. Axes : allure et tangage. Marqueurs de
  synchronisation au début de chaque traction de bras. Retirer les `PlayAction` de `UpdateSwim`. Couper Foot
  Placement, Offset Root Bone et Steering dans cet état. **[Déduit]**
- **Pourquoi pas Motion Matching d'emblée** : ses assets de locomotion exigent le mouvement racine et il
  n'accepte pas les montages **[Lu]**
  (https://dev.epicgames.com/documentation/unreal-engine/motion-matching-in-unreal-engine). Avec quelques clips,
  la recherche de pose n'a rien à choisir **[Déduit]**. À reconsidérer (base `PSD_Swim`, ligne de Chooser sur
  Flying) seulement avec un jeu de captures riche : départs, arrêts, demi-tours.
- **Coût et risques** : un seul personnage, coût processeur faible attendu. L'ABP est un binaire d'Epic modifié :
  un seul agent à la fois, et le moins de nœuds possible dans le graphe d'origine. Vérifier en PIE que l'ABP ne
  joue pas une pose de chute en Flying, et que le MetaHuman suit bien par `ABP_GenericRetarget`.

### T3. Couche procédurale : orientation du corps, houle, effort (P1)

- **Sources** : GASP ajoute au Motion Matching des corrections procédurales (penchement additif selon
  l'accélération latérale, Orientation Warping, visée) **[Lu]** (page GASP ci-dessus) ; Control Rig utilisable
  dans un Animation Blueprint **[Lu]** (https://dev.epicgames.com/documentation/unreal-engine/control-rig-in-unreal-engine).
  Nœuds présents dans `Engine/Plugins/Animation/AnimationWarping` **[Local]**.
- **Apport** : le « procédural » demandé ; le corps plonge tête la première, vire en roulant, épouse la vague.
- **Application** : un `CR_PlanetSwim` alimenté par T1 : tangage réparti bassin et colonne selon la vitesse 3D,
  roulis synchronisé sur la phase des bras, inclinaison de surface, tête qui compense et regarde la caméra,
  inertie des jambes dans les virages. Faire tourner le maillage ou les os, pas la capsule. Ne pas utiliser
  Orientation ou Stride Warping, conçus autour des pieds au sol. **[Déduit]**
- **Coût et risques** : faible pour un personnage **[Déduit]**. Control Rig Physics (bêta) et Control Rig Dynamics
  (expérimental) sont dans le moteur **[Local]** ; la page de documentation de Control Rig Physics était vide à la
  lecture. Ne pas les prendre au départ.

### T4. De vrais clips de nage, achetés ou retravaillés (P1, décision du titulaire)

- **Sources** : résultats de recherche Fab, **pages non ouvertes**, à vérifier avant tout achat :
  https://fab.com/listings/e57a16c3-26ff-48e3-afd9-12c53d8ba1f3 (annoncé animé à la main, variantes sur place et
  mouvement racine, sur place, avant, arrière, côtés, sous l'eau, transitions de surface) et
  https://www.fab.com/listings/1aabfb1a-73e4-40a9-ad00-ff75ae2fc408 (styles de nage). Aucun ne s'annonçait
  clairement en capture de mouvement dans ces résultats.
- **Apport** : c'est le levier principal de réalisme. Les clips générés actuels ne peuvent pas atteindre le niveau
  des captures du GASP **[Déduit]**.
- **Application** : liste à exiger : sur place vertical, brasse, crawl, plongée et remontée, immersion 3D (avant,
  haut, bas), entrée et sortie d'eau. Reciblage vers `SK_UEFN_Mannequin` avec `IK_UEFN_Mannequin`, puis T2 et T3
  par-dessus. Consigner dans `docs/ASSETS.md`.
- **Licence** **[Lu, résumé de https://www.fab.com/eula]** : usage non limité à Unreal pour les assets Fab en
  général, pas de revente ni de redistribution seule ; les dépôts privés entre collaborateurs sont admis. Vérifier
  les conditions de la fiche choisie et ne pas publier le dépôt avec les sources.
- **Sans achat** : enrichir le script (mains, pieds, clavicules, roulis, coudes hauts). Résultat correct au mieux.

### T5. Post-traitement sous-marin fondé sur la profondeur (P1 rendu, critère A6)

- **Sources** : `Engine/Plugins/Experimental/Water/Content/Materials/PostProcessing/M_UnderWater_PostProcess_Volume`
  **[Local, contenu du graphe non inspecté]** ; modèle Single Layer Water : diffusion, absorption, phase, et pas de
  vraies caustiques **[Lu]**
  (https://dev.epicgames.com/documentation/unreal-engine/single-layer-water-shading-model-in-unreal-engine).
- **Apport** : le rendu actuel est une teinte plate (`SceneColorTint`), une exposition, un vignettage et un flou de
  profondeur f/1,2, plus un brouillard si l'eau est trouble **[Local]**. Une absorption par canal selon la distance
  et la profondeur donne le recul des rouges, la perte de visibilité et l'obscurité des fosses (A6, G19).
- **Application** : `M_PlanetUnderwater` (matériau de post-traitement) alimenté par `FPlanetShape::WaterLook`,
  ajouté au composant `Underwater` de `PlanetCharacterComponent` ; retirer les réglages DepthOfField (coût et
  aspect peu crédible **[Déduit]**). Calculer la profondeur avec la verticale locale de la planète, jamais avec un
  plan d'eau fixe. Étudier le matériau du plugin Water pour la ligne de flottaison sur l'écran.
- **Coût et risques** : une passe plein écran, seulement sous l'eau. Traiter à part la nappe sombre (T034).
- **Plugin Water complet : ne pas l'adopter.** Expérimental, version 0.1 **[Local]**. Ses plans d'eau sont décrits
  par des splines et pensés avec un Landscape **[Lu]**
  (https://dev.epicgames.com/documentation/unreal-engine/water-system-in-unreal-engine) ; l'incompatibilité avec
  une sphère qui tourne est ma déduction. L'océan et la houle existants restent.

### T6. Caustiques près de la surface (P2)

- **Source** : `.../Water/Content/Caustics/Materials/LightFunctions/M_Caustics_LightFunction_Sun` **[Local]**.
- **Apport** : le signe visuel le plus reconnaissable des petits fonds (A6, A8, B6).
- **Application** : soit cette fonction de lumière sur le soleil quand l'œil est sous l'eau, soit un terme dans
  `M_PlanetTerrain` sous le niveau de la mer, atténué avec la profondeur (visible aussi à travers l'eau). La
  seconde voie évite de toucher au soleil et suit la sphère. **[Déduit]**
- **Coût et risques** : à mesurer. Contenu du moteur : utilisable dans ce projet Unreal, sous licence Unreal.

### T7. Essayer les réglages de l'eau Single Layer en mer (P2 performance)

- **Sources** : sous-échantillonner la couleur et la profondeur lues pour la réfraction accélère au prix d'objets
  immergés plus flous **[Lu]** (page Single Layer Water) ; variables présentes dans
  `Engine/Source/Runtime/Renderer/Private/SingleLayerWaterRendering.cpp` **[Local]**.
- **Apport** : la scène en mer est mesurée à 19,5 ms (`docs/PERF.md`).
- **Application** : avec `perf_scenes.py`, une variable à la fois :
  `r.Water.SingleLayer.RefractionDownsampleFactor 2`, `r.Water.SingleLayer.Reflection.DownsampleFactor 2`,
  `r.Water.SingleLayer.Refraction.DistanceCulling`. Retenir seulement avec capture comparée.
- **Coût et risques** : essai court ; gain inconnu, peut-être nul comme les essais déjà notés dans `PERF.md`.

### T8. LOD des cheveux (P3 performance)

- **Source** : https://dev.epicgames.com/documentation/unreal-engine/setting-up-level-of-detail-for-grooms-in-unreal-engine
  **[Lu]** : mode Auto ou manuel, Auto LOD Bias, décimation des mèches et des sommets, géométrie mèches, cartes ou
  maillage, simulation réglable par LOD.
- **Apport** : les cheveux pèsent environ 2,2 à 2,7 ms (`docs/PERF.md`).
- **Application** : sur `Explorer/Hair/Hair_Long`, essayer la décimation des sommets et un LOD sans simulation
  quand la caméra est loin (vue orbite, véhicule).
- **Coût et risques** : espérance faible : moins de mèches n'a rien gagné (`PERF.md`), et en vue à la troisième
  personne proche le LOD 0 reste actif **[Déduit]**. La génération de cartes est expérimentale **[Lu, résultat de
  recherche]** et changerait l'aspect demandé par le titulaire.

### T9. Assemblages PCG pour les lieux, à la manière d'Electric Dreams (P2 végétation et décors)

- **Source** : https://dev.epicgames.com/documentation/unreal-engine/electric-dreams-environment-in-unreal-engine
  **[Lu]** : niveaux d'étude `PCGLargeAssembly` (falaise faite d'assemblages), `PCGDitchAssembly` (règle de talus le
  long d'une spline), `PCGForest`, `PCGSplineExample`.
- **Apport** : B7 (camp, quai, ruines), B13 et B15 (falaises, amas rocheux) à partir de peu d'assets.
- **Application** : composer des assemblages (rochers, troncs, débris) avec les assets MWBroadleafForest et
  NordicForest, puis les poser par le semis C++ existant (HISM), dans le repère de la planète. On reprend l'idée,
  pas les graphes. Plugin moteur `PCGBiomeCore`, déjà activé : mêmes réserves que T10.
- **Coût et risques** : l'exemple recommande RTX 3080 et 64 Go (minimum RTX 2080, 32 Go) **[Lu]** : lourd pour ce
  poste. Taille du téléchargement non indiquée ; ne le prendre que sur demande. Licence à lire sur la fiche Fab.

### T10. PCG à l'exécution sur GPU : prototype isolé seulement (P3)

- **Sources** : https://dev.epicgames.com/documentation/unreal-engine/using-pcg-generation-modes-in-unreal-engine et
  https://dev.epicgames.com/documentation/unreal-engine/using-pcg-with-gpu-processing-in-unreal-engine **[Lu]** :
  génération par cellules autour de sources, budget `pcg.FrameTime` ; traitement GPU en bêta, apparition de
  maillages sur GPU expérimentale, sans collision, navigation, lancer de rayons ni champs de distance. Gabarit
  `TPL_Showcase_RuntimeGrassGPU` présent **[Local]**.
- **Apport** : piste pour une herbe plus lointaine à coût processeur réduit (B9, B14).
- **Risque principal** **[Déduit]** : la grille de génération est dans le monde, alors que `Recenter` déplace et
  fait tourner la planète (tous les 0,6 degré d'écart). Les cellules seraient recalculées ou décalées. Vérifier ce
  point avant tout le reste ; la documentation lue ne parle pas d'acteurs mobiles.
- **Décision proposée** : garder le semis actuel. Cohérent avec `docs/veille/herbe.md`.

### T11. Découper le composant du personnage par état (P2 architecture)

- **Sources** : Lyra est conçu en modules réutilisables (expériences, Game Features)
  (https://dev.epicgames.com/documentation/unreal-engine/lyra-sample-game-in-unreal-engine) ; Stack O Bot isole
  l'interaction dans un composant ajouté aux acteurs et les PNJ dans un StateTree
  (https://dev.epicgames.com/documentation/unreal-engine/stack-o-bot-sample-game-in-unreal-engine) **[Lu]**.
- **Apport** : `PlanetCharacterComponent.cpp` fait 1157 lignes et cumule glissade, nage, escalade, espace,
  véhicules, ambiance, météo, cheveux, HUD **[Local]**. La nage va l'alourdir.
- **Application** : à l'occasion de T144, sortir la nage (`PlanetSwim` de T1 et son application), puis l'ambiance
  (`UpdateAmbience`, `UpdateMotes`) ; placer les réglages de nage dans un Data Asset. **Ne pas** importer les
  expériences de Lyra ni le système GAS : aucun besoin (solo, pas de combat). **[Déduit]**
- **Coût et risques** : touche au cœur des déplacements, donc relecture indépendante (`INGENIERIE.md`) et rejeu.

### T12. Faune lointaine en maillages animés par texture, à la manière de City Sample (P3)

- **Source** : https://dev.epicgames.com/documentation/unreal-engine/city-sample-project-unreal-engine-demonstration
  **[Lu]** : personnages proches en squelette complet, lointains en maillages statiques animés par sommets ; Mass
  pour les foules. Plugin `Engine/Plugins/Animation/AnimToTexture` **[Local]**.
- **Apport** : G12 à G14 (bancs de poissons, oiseaux, insectes) en grand nombre dans le budget.
- **Application** : maillages instanciés depuis les règles de `PlanetFauna` ; squelette seulement pour les grands
  animaux proches. Mass n'est pas nécessaire au départ. **[Déduit]**
- **Coût et risques** : faible par instance ; production des animations à prévoir. Ne pas télécharger City Sample
  pour cela (projet très lourd, 64 Go recommandés **[Lu]**, taille non indiquée).

## Examiné et écarté

| Source | Raison |
|---|---|
| Broadcast Hype Chamber, Pixel Streaming, In-Camera VFX, Virtual Studio | Diffusion et production virtuelle : hors sujet |
| Meerkat, Slay | Cinématiques (Sequencer, Movie Render Queue) ; utiles au plus pour F12, plans filmés |
| Valley of the Ancient | Accès anticipé UE5 ; World Partition, Nanite, Lumen, Motion Warping : déjà en place ou sans objet ici |
| Content Examples (https://dev.epicgames.com/documentation/unreal-engine/content-examples-sample-project-for-unreal-engine) | Pas de carte d'eau ; `Niagara_Fluids` (simulation) et `PhysicalAnimation` à consulter le jour de G2 ou C11 |
| MetaHuman Crowds (https://dev.epicgames.com/documentation/metahuman/metahuman-crowds-in-unreal-engine) | Expérimental en 5.8 (résumé de recherche) ; aucune foule demandée |
| RealityScan | Gratuit sous 1 M$ de revenu annuel d'après les résultats de recherche (https://www.realityscan.com/license) ; utile seulement si le titulaire veut scanner ses propres roches |

## Pages inaccessibles ou incomplètes

- https://www.unrealengine.com/blog/game-animation-sample : refusée (403). Je n'ai pas insisté sur ce site. Les
  articles 5.7 et 5.8 ne sont connus que par des résumés de recherche (5.7 : nouvelles animations et Mover ; 5.8 :
  interactions à plusieurs personnages, Physics Control ; aucune mention de nage).
- Notes de version 5.8 : la page n'a rendu qu'un titre (et un titre « 5.9 »). Les nouveautés 5.8 ne sont donc pas
  vérifiées à la source.
- Plusieurs pages de documentation ont été servies dans leur version la plus récente, parfois étiquetée 5.9 :
  confirmer en 5.8 avant de s'appuyer sur un détail.
- Article arttechpost sur le dernier GASP : erreur SSL. Page MetaHuman sur les plateformes et LOD, et page Control
  Rig Physics : vides.
- La page GASP lue ne donne aucune licence : la lire sur la fiche Fab avant toute publication du dépôt.

## Actions proposées, dans l'ordre

1. **T144, étape 1** : `PlanetSwim` et ses tests (T1), avec hystérésis, tangage, roulis, inclinaison de houle et
   phase liée à la distance.
2. **Titulaire** : choisir un pack de clips de nage sur Fab (T4), ou accepter les clips générés en attendant.
3. **T144, étape 2** : `ABP_PlanetSwim` avec Blend Space synchronisé (T2), puis `CR_PlanetSwim` (T3) ; rejouer le
   scénario `swim` de `playtest.py` et juger en mouvement.
4. **T144, étape 3** : sortir la nage de `PlanetCharacterComponent` (T11) pendant ce travail.
5. **A6** : post-traitement d'absorption et retrait du flou de profondeur (T5), puis caustiques (T6).
6. **T130** : ajouter les essais de l'eau Single Layer (T7) et, ensuite seulement, ceux des cheveux (T8).
7. **Plus tard** : assemblages pour les lieux (T9), faune instanciée (T12), prototype PCG GPU sous `Recenter` (T10).
