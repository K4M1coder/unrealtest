# Planète procédurale : état du projet

Projet Unreal Engine 5.8. La carte de travail est `/Game/ProceduralPlanet/Planet_3km`.

Les ressources dans `Content/ProceduralPlanet/Prototype` sont expérimentales. Les scripts de `Scripts/ProceduralPlanet` reconstruisent des essais de relief à partir de la sortie Terrain Designer `Intermediate/NewTerrainDesignerGraphAsset_Height.r16`, qui doit être régénérée dans le projet et n'est pas versionnée. Ils ne constituent pas encore une génération entièrement intégrée au jeu.

Les bibliothèques et les ressources Unreal sont stockées avec Git LFS. Les caches, sauvegardes automatiques, fichiers intermédiaires et binaires compilés restent locaux. Le plugin TerrainDesigner contient son code source ; il peut nécessiter une compilation compatible avec la version installée d'Unreal Engine.

La qualité visuelle, la vue orbitale, les biomes, la navigation et les performances ne sont pas encore validés comme produit fini.

## Diagnostic des règles de biomes

`/Game/ProceduralPlanet/Prototype/M_BiomeRulesDiagnostic` visualise les masques calculés du matériau procédural : rouge pour la pente rocheuse, vert pour l'altitude enneigée et bleu pour l'aridité. Un aperçu dans l'éditeur a montré le masque de neige sur un sommet, le masque de roche sur une pente et leur absence à proximité du point de départ. Ces observations ponctuelles ne remplacent pas une validation complète des biomes ni des performances en jeu.
