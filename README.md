# Planète explorable

Prototype Unreal Engine 5.8 : une planète procédurale à explorer à pied, en véhicule et, à terme, en
apesanteur. État actuel : **en développement**, seules les bases sont validées en jeu (voir les critères).

![Vue orbitale](docs/captures/0.1.0_orbite.jpg)

## Édition publique

Cette copie de la révision `e16840b` contient les sources C++, les scripts, la configuration, la carte
`PlanetExplorer` et les ressources originales sélectionnées. **Le clone seul ne permet pas de jouer
à la scène complète.** Les captures et les résultats de tests concernent la version locale complète.

Pour reconstituer la scène avec vos propres licences, consultez
[build_map.py](Scripts/ProceduralPlanet/explorer/build_map.py) pour les chemins Unreal attendus.
Il faut notamment le Game Animation Sample (`/Game/Blueprints/SandboxCharacter_CMC`),
le modèle Vehicle, le MetaHuman Kellan, les animations Mixamo, MWBroadleafForest, NordicForest
et Meadow Environment Set. Les packs Fab, le plugin Marketplace TerrainDesigner et les ressources
tierces ou dérivées sont exclus. [build_assets.py](Scripts/ProceduralPlanet/explorer/build_assets.py)
décrit la création des ressources dérivées, dont le véhicule hybride et les effets Niagara.
Les procédures locales de gestion des identifiants sont également exclues.

Avec Unreal Engine 5.8 et Visual Studio 2022, compiler avec `sh Scripts/agent/build.sh`, puis
ouvrir `CodexMCPTest.uproject` après restauration des dépendances. Les fichiers binaires inclus
sont stockés directement dans Git.

## Commandes prévues (à vérifier en jeu)

| Touche | Action |
|---|---|
| ZQSD / WASD, souris | se déplacer, regarder |
| Espace | sauter, franchir ; maintenu contre une paroi : escalader |
| C ou Ctrl gauche | s'accroupir ; en courant : glisser |
| R | ragdoll |
| E | monter / descendre d'un véhicule |
| F | véhicule hybride : mode vol |
| O · N · Retour arrière · H | orbite · nouvelle planète · réapparaître · aide |

## Documentation

| Fichier | Contenu |
|---|---|
| [Cahier des charges](docs/CAHIER_DES_CHARGES.md) | demandes et fonctionnalités |
| [Tâches](docs/TASKS.md) · [Critères](docs/CRITERIA.md) | suivi (générés) |
| [Ingénierie](docs/INGENIERIE.md) · [Domaine](docs/DOMAINE.md) · [Specs](docs/specs/) | méthode et architecture |
| [Journal](docs/PROGRESS.md) · [Changelog](CHANGELOG.md) | historique |
| [AGENTS.md](AGENTS.md) | point d'entrée des agents |

Version : voir [VERSION](VERSION) (SemVer). Les contenus d'Epic et du Marketplace gardent leur licence.

## Historique public

Les 153 commits de développement jusqu’à `e16840b` ont été filtrés avant publication.
Trois commits ne contiennent plus de changements après exclusion des fichiers privés ou tiers.
Les dates et messages sont conservés. Les identifiants Git ont changé. Les références du suivi
local restent celles du dépôt de développement, donc `tasks.py check` ne peut pas toutes les résoudre ici.
