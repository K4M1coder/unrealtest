# Ce qui existe déjà pour adopter un projet avec Spec Kit (T133, 2026-12-13)

Recherche web seulement : aucune extension n’a été installée ni son code lu.

| Source | Ce qu’elle annonce |
|---|---|
| [Guide officiel « existing projects »](https://github.github.io/spec-kit/how-to/existing-projects.html) | L’initialisation ne déduit aucune spec du code existant ; `--force` peut remplacer des fichiers : partir d’un état relisible |
| [Extension Brownfield Bootstrap](https://speckit-community.github.io/extensions/brownfield) (Quratulain-bilal, au [catalogue communautaire](https://github.com/github/spec-kit/blob/main/extensions/catalog.community.json)) | `scan`, `bootstrap`, `validate`, `migrate` : `spec.md`, `plan.md`, `tasks.md` des fonctionnalités existantes, marquées « migrées » |
| [spec-kit-brownfield-extensions](https://github.com/wcpaxx/spec-kit-brownfield-extensions) (wcpaxx) | `brownfield-bootstrap` : analyse du projet et modèles adaptés |

`speckit-baseline` et `BrownKit`, cités par les rapports fournis, n’ont pas été retrouvés par cette recherche.

## Conséquence pour `factory/`
- Ne pas réécrire les modèles ni les commandes de Spec Kit : `install` passe par `specify`.
- Rien de trouvé n’annonce le contrôle par script des preuves (`fichier:ligne`), de la couverture et des tâches
  cochées : c’est la partie à garder. À confirmer en lisant le code de Brownfield avant de publier le framework.
- Pour les étapes 2 à 4, l’extension `migrate` peut servir d’agent : sa sortie passerait par les mêmes contrôles.
  Lire son code avant installation.
