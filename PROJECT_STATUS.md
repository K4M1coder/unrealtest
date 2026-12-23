# Planète procédurale : état du projet

> Historique du prototype `Planet_3km`, **supprimé le 23/12/2026** (R107) ; la carte reste dans l’historique Git. Pour l'état actuel et la reprise du travail, voir `AGENTS.md`.

Projet Unreal Engine 5.8. La carte de travail est `/Game/ProceduralPlanet/Planet_3km`.

Les ressources dans `Content/ProceduralPlanet/Prototype` sont expérimentales. Les scripts de `Scripts/ProceduralPlanet` reconstruisent des essais de relief à partir de la sortie Terrain Designer `Intermediate/NewTerrainDesignerGraphAsset_Height.r16`, qui doit être régénérée dans le projet et n'est pas versionnée. Ils ne constituent pas encore une génération entièrement intégrée au jeu.

Les bibliothèques et les ressources Unreal sont stockées avec Git LFS. Les caches, sauvegardes automatiques, fichiers intermédiaires et binaires compilés restent locaux. Le plugin TerrainDesigner contient son code source ; il peut nécessiter une compilation compatible avec la version installée d'Unreal Engine.

La qualité visuelle, la vue orbitale, les biomes, la navigation et les performances ne sont pas encore validés comme produit fini.

## Diagnostic des règles de biomes

`/Game/ProceduralPlanet/Prototype/M_BiomeRulesDiagnostic` visualise les masques calculés du matériau procédural : rouge pour la pente rocheuse, vert pour l'altitude enneigée et bleu pour l'aridité. Un aperçu dans l'éditeur a montré le masque de neige sur un sommet, le masque de roche sur une pente et leur absence à proximité du point de départ. Ces observations ponctuelles ne remplacent pas une validation complète des biomes ni des performances en jeu.

## Prototype PCG : limites de végétation

`PCG_GlobalUndergrowth_BiomeAware` filtre les points selon leur distance au centre de la planète (actuellement origine du monde) : rayon de 299 700 à 310 000 cm, puis produit scalaire entre la verticale radiale et la normale de surface supérieur ou égal à 0,85. Ces seuils correspondent au niveau de mer d'essai et au début du masque de neige du matériau. Les paramètres doivent être généralisés si la planète change de centre ou de rayon. Le biome aride du shader n'est pas encore partagé avec le PCG.

Essai isolé sur le relief expérimental : 5 000 points échantillonnés, 2 603 retenus après altitude et 2 578 après pente. Les mêmes filtres sont désormais branchés dans `PCG_GlobalUndergrowth`, utilisé par la carte jouable. Après demande de régénération sur la sphère lisse actuelle, les huit composants affichaient toujours 69 395 instances au total. Ce contrôle ne démontre ni leur comportement sur le relief expérimental dans la carte jouable, ni les performances ou la cohérence du placement sur toute la planète.

## Atmosphère et aperçu en jeu

L’atmosphère a été ramenée de 2 km à 150 m pour une planète de 3 km de rayon ; les coefficients de diffusion Rayleigh et Mie ont été ajustés à 0,40 et 0,04. En PIE, l’anneau orbital est devenu plus fin et le ciel restait bleu au sol. Le HUD était visible et une caméra orbitale a été sélectionnée par script ; cela ne vérifie pas le raccourci clavier. La planète vue en orbite reste très éloignée des références : relief, océans, nuages et matériaux adaptés restent à intégrer et à valider.

## Nuages volumétriques

Le composant de nuages de la carte est activé ; sa couche commence à 35 m et mesure 100 m de hauteur. L’instance `MI_Clouds_Planet_Test` ajuste la taille et la couverture au globe de 3 km. Des nuages ont été observés en PIE au sol et en orbite ; les réglages ont été retrouvés dans une nouvelle session PIE. Le rendu au sol reste granuleux et le coût GPU de la couche, avec un facteur de 2 pour les échantillons de vue, n’a pas été mesuré.

## Déplacement relatif au personnage

Dans `SandboxCharacter_CMC`, l’action `IA_Move` utilise les vecteurs avant et droite de l’acteur pour les directions de déplacement, au lieu de vecteurs calculés uniquement à partir du lacet dans le plan mondial. Le Blueprint compile. En PIE, l’injection d’une action avant a donné un vecteur de déplacement aligné avec l’avant de l’acteur ; la marche autonome étant également active pendant cet essai, il faut encore vérifier séparément les touches physiques, les déplacements latéraux et plusieurs positions autour du globe. L’action distincte `IA_Move_WorldSpace` conserve ses axes mondiaux.

## Essai combiné du relief et de l’océan

En PIE, la sphère de relief `SM_GlobalRelief_WideClearing`, le matériau de biomes et la sphère d’eau `SM_OceanSphere_Test` ont été affichés ensemble avec l’atmosphère et les nuages. Les côtes apparaissent là où les deux sphères se croisent, mais la vue orbitale reste très lisse, claire et peu réaliste ; la végétation existante ne suit pas ce relief. Cet essai n’a pas été conservé dans la carte : le relief visible ne correspond pas encore à la surface parcourue. Les deux acteurs de la carte utilisés pour la démonstration ont été restaurés après l’essai.

## Essai de variation du matériau à grande échelle

`M_PlanetBiomes_Macro_Test` est une variante du matériau de biomes qui multiplie sa couleur par un bruit 3D évalué en position monde. L’essai orbital sur le relief expérimental montre des variations à grande échelle, mais aussi un motif répétitif et un aspect trop clair, encore loin du photoréalisme ; au sol, la répétition des textures et le décalage entre relief visible et sol parcouru restent manifestes. Le coût GPU du bruit n’a pas été mesuré. Ce matériau est conservé comme prototype et n’est pas appliqué à la carte jouable.

## Relief global stratifié expérimental

`Scripts/ProceduralPlanet/build_global_relief_stratified.py` produit un globe avec déformation spatiale 3D des côtes, collines et crêtes régionales à plusieurs échelles, tout en conservant le raccord vers la zone de départ Terrain Designer. L’OBJ généré contient 163 842 sommets et 327 680 triangles ; ses 491 520 arêtes appartiennent chacune à deux faces. Il a été importé comme `SM_GlobalRelief_Stratified` et affiché en PIE avec la sphère d’eau : les contours des côtes sont plus découpés, mais la surface reste lisse et éloignée de la référence. La géométrie n’est pas appliquée au niveau jouable ; les ressources de végétation et la surface parcourue doivent encore être coordonnées avec elle. Le script dépend toujours du heightmap Terrain Designer local non versionné.

## Végétation mondiale

L’instance `PCG_Global_Undergrowth` utilise huit modèles de plantes, graminées et fleurs ; son plafond est de 100 000 points avec un rayon d’échantillonnage de 1 300 cm. La génération n’a renvoyé aucun message et une session PIE contenait 100 000 instances des huit modèles. La couverture reste clairsemée à l’échelle de toute la sphère, non différenciée par biome aride, et le coût mémoire et GPU n’a pas été mesuré. Une génération partitionnée autour du joueur reste nécessaire pour densifier localement sans multiplier uniformément les instances sur toute la planète.

## PCG Biome Core

Les plugins expérimentaux fournis avec Unreal 5.8 `PCGBiomeCore` et `PCGBiomeSample` sont activés dans le projet. Après redémarrage, le graphe `/PCGBiomeCore/BiomeCore`, le graphe `/PCGBiomeCore/Runtime/BiomeCoreRuntime_Graph` et la carte d’exemple sont accessibles. Aucune génération Biome Core n’est encore configurée dans la carte de la planète ; les règles basées sur la hauteur verticale devront être adaptées à la gravité radiale.

## Prototype PCG de couche radiale

`PCG_RadialShell_Runtime_Test` échantillonne une grille volumique espacée de 500 cm puis filtre les points dont la distance à l’origine est comprise entre 299 750 et 300 250 cm. La génération hiérarchique du graphe est configurée en grille 3D de 64 m. Dans deux volumes d’essai séparés, un au pôle et un à l’équateur, 625 points ont été retenus sur 15 625 échantillons ; les coordonnées inspectées variaient selon l’orientation du globe. Ce test n’établit pas le fonctionnement de la génération partitionnée à l’exécution. Les points sont ensuite projetés sur une sphère de rayon fixe 300 000 cm et leur rotation aligne leur axe vertical sur la direction radiale. L’inspection à l’équateur et au pôle sud a confirmé ces coordonnées et orientations sur les points consultés. La projection ne suit pas encore le relief et aucun modèle de végétation n’est branché ; le rayon et le centre restent fixes. Le graphe n’est pas utilisé dans la carte jouable.
