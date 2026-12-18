# Boîte de coordination entre agents

Dossier d'échange entre l'agent principal (Claude Code, terminal) et l'assistant IA d'Unreal (panneau de l'éditeur),
ou tout autre agent. Tout passe par des fichiers du dépôt, lisibles par n'importe quel fournisseur.

| Dossier | Contenu | Qui écrit |
|---|---|---|
| `a-faire/` | Une fiche par tâche confiée : `Txxx-titre.md` | l'agent principal |
| `en-cours/` | La fiche déplacée par l'agent qui la prend, avec son nom et l'heure | l'agent qui exécute |
| `fait/` | Le rapport `Txxx-rapport.md` à côté de la fiche terminée | l'agent qui exécute |
| `questions/` | Une question bloquante : `Txxx-question.md` ; la réponse est ajoutée au même fichier | l'un ou l'autre |

## Règles

1. **Un seul agent à la fois sur l'éditeur et la compilation** : prendre `python Scripts/agent/coord.py claim editor`
   (et `build`) avant, les rendre après. Si la réservation est prise, attendre ; ne jamais agir dans un éditeur qui
   n'est pas le sien.
2. Prendre une fiche : la déplacer de `a-faire/` vers `en-cours/` (`git mv`), écrire en tête `Pris par : <agent>,
   <date heure>`, puis `coord.py claim task:Txxx --agent <agent>`.
3. S'arrêter à la cible du lot (`docs/LOTS.md`) écrite dans la fiche. Pas de détail en plus.
4. Terminer : `sh Scripts/agent/verify.sh` complet ok, commit signé **sans ligne de co-auteur ni mention d'outil**,
   rapport dans `fait/Txxx-rapport.md` (fait, preuves, commits, reste, note proposée par critère), fiche déplacée
   dans `fait/`, réservations rendues.
5. Seul l'agent principal modifie le suivi (`docs/tracking.json`, `PROGRESS.md`, `CAHIER`, `DEMANDES`) et lit les
   rapports pour le consigner. Personne d'autre que le titulaire ne décide des exceptions de `factory/`.
6. Bloqué : écrire `questions/Txxx-question.md`, laisser la fiche dans `en-cours/`, rendre l'éditeur.

## Modèle de fiche

```markdown
# Txxx · Titre
Lot : L0 · Cible : G20 → 2 (correct)
Modèle conseillé : sonnet (opus pour la conception, haiku pour le répétitif)
## À faire
## Fini quand
## Interdits
```
