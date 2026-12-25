# Registre des décisions (R130)

Une ligne par choix qui engage la suite : ce qui a été décidé, pourquoi, ce que cela touche. Ce que le joueur voit changer est dans
[CHANGELOG.md](../CHANGELOG.md), le déroulé dans [PROGRESS.md](PROGRESS.md), les demandes dans [DEMANDES.md](DEMANDES.md).

- Une décision ne s'efface pas : une nouvelle ligne la remplace et la cite.
- **Qui** : `titulaire` (demandé ou tranché) ou `agent` (choix technique, le titulaire peut le renverser).
- Les décisions d'avant le 25 décembre sont reprises des documents existants, sans prétendre à l'exhaustivité.

| N° | Date | Qui | Décision | Raison | Touche | Source |
|---|---|---|---|---|---|---|
| K1 | 2026-12-12 | titulaire | Un seul système de déplacement (CharacterMovementComponent) | Pas de personnage qui change de règles selon le lieu | personnage | AGENTS.md |
| K2 | 2026-12-12 | agent | La planète tourne sous le joueur, pas de gravité radiale | Physique, animations et véhicules du moteur marchent sans modification | tout | AGENTS.md |
| K3 | 2026-12-18 | titulaire | Avancer par lots, niveau visé par critère | Aller vite en largeur avant de finir | suivi | R94 |
| K4 | 2026-12-23 | titulaire | Plus de planète de 3 km, tailles crédibles seulement | La cible est réaliste | relief, essais | R107 |
| K5 | 2026-12-24 | titulaire | Chacun son tour sur le PC partagé | Une autre session attend la carte graphique | méthode | R119 |
| K6 | 2026-12-24 | agent | Une seule description du milieu souterrain, pas de simulation de volumes | Moins cher, lu par tous les systèmes | sites, surfaces | R122 |
| K7 | 2026-12-24 | agent | Les cheveux se dessinent après les effets transparents | Une règle générale au lieu d'une correction par effet | personnage, particules | R123 |
| K8 | 2026-12-25 | agent | Le ciel assombri la nuit rend sa lumière à l'ambiance | Sinon le sous-bois devient noir | ciel, vegetation | T264 |
| K9 | 2026-12-25 | agent | Textures du sol : photographies CC0 (Poly Haven, ambientCG) à leur taille réelle | Licence claire, le dépôt distant est public ; relief et taille fournis | relief | R124 |
| K10 | 2026-12-25 | agent | Megascans d'Electric Dreams : usage local, jamais diffusés seuls ni envoyés au dépôt public | Licence d'Epic limitée à Unreal | relief, sites | R124 |
| K11 | 2026-12-25 | agent | La faune reste une fonction de la graine et du temps, y compris en troupeau, en banc et en nuée | Même monde pour tous, aucun état à garder | faune | R129 |
| K12 | 2026-12-25 | titulaire | Tout effet d'un système sur un autre se mesure et se corrige sans casser la cohérence de la génération | Éviter les régressions en chaîne | tout | R130 |
