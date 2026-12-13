# Spec : fichiers désignés et agent évaluateur des exceptions (R70, T161)

**État : approuvée par le titulaire le 2026-12-13.** Plan : `docs/superpowers/plans/2026-12-13-fichiers-designes.md`.

## Besoin
La détection de secrets rate des formes (jeton GitLab) et se trompe (`inventory.py` retiré). Le titulaire choisit :
les agents ne reçoivent que les fichiers désignés ; un agent évalue les cas qui remontent et demande s’il faut
ajouter des exceptions. Aucun agent n’accorde une exception lui-même.

## Approches
1. **Liste désignée, détection gardée en second barrage** (proposée) : deux protections ; un fichier désigné qui
   ressemble à un secret devient un cas. Coût : une liste à tenir.
2. Liste désignée seule : plus simple, mais un fichier désigné qui contient une clé part à l’agent.
3. Détection actuelle avec exceptions : écartée par le titulaire (tout est copié par défaut).

## Règles proposées
- La liste appartient au projet (chemins et motifs de dossiers, ex. `src/**/*.py`). Sans liste, rien n’est copié ;
  une commande propose une première liste à partir de l’inventaire, que l’utilisateur relit.
- Un cas : un fichier de code non désigné, ou un fichier désigné que la détection retient.
- L’évaluateur reçoit le chemin, le type, la règle déclenchée et le numéro de ligne, **jamais un texte du fichier**
  (décision du titulaire du 13/12, qui remplace « la ligne avec la valeur masquée »). Il répond « exception
  recommandée » ou « non », avec sa raison.
- L’utilisateur répond. Une exception acceptée est enregistrée avec l’empreinte du fichier : fichier modifié,
  exception à redemander.
- Sans personne pour répondre (mode autonome, R66) : les fichiers restent dehors, les questions sont listées au
  rapport, et le passage échoue s’il s’agit de code.
- `describe`, `adopt` et `finish` suivent la même règle.

## Critères d’acceptation
Un essai par règle. Cas d’école : le commentaire « Bearer followed » (exception recommandée) et un jeton GitLab
dans un fichier non désigné (jamais copié).
