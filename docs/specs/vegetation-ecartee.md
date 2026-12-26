# Spec : végétation écartée au passage

Critères : G4, B5 · Tâche : T064 · Code : `PlanetParting`, `UPlanetCharacterComponent::UpdateParting`, `CODE` de `build_wind.py`

## But
L'herbe et les buissons s'ouvrent devant le joueur et les véhicules, restent couchés sous eux et se redressent derrière.

## Règles
- Chaque corps au sol tient une trouée : 90 cm de rayon pour le marcheur, la taille de l'engin (90 à 350 cm) pour un véhicule, conduit ou garé.
  À plus de 60 cm du sol, il n'écarte rien.
- Quand le corps s'est éloigné de 1,4 rayon, il lâche la trouée et en prend une autre : c'est ce qui dessine le sillage.
- Une trouée lâchée se referme comme un ressort amorti : départ doux, un dixième de dépassement après 1,2 s, repos en 3,5 s
  derrière un marcheur ; 2,5 fois plus lent derrière une voiture.
- Douze trouées au plus : le joueur et les six engins les plus proches à moins de 60 m, le reste pour les sillages. Une trouée tenue n'est
  jamais reprise ; sinon la plus ancienne, déjà presque refermée, sert de nouveau.
- Plantes de moins de 1,70 m : elles se penchent depuis le pied. Plus hautes : seul bouge ce qui est à côté de la tige et à la hauteur du
  corps ; les troncs restent immobiles.
- Les trouées vivent dans l'espace de la planète : elles restent en place quand la planète tourne sous le joueur.
- Au-dessus de 1,5 m/s, un véhicule fauche (G5) ; il écarte aussi ce qu'il ne fauche pas.

## Critères d'acceptation
- Étant donné un marcheur ou un coureur dans l'herbe, quand il avance, alors le sol derrière lui est encore couché une demi-seconde après, et
  aucune plante ne se redresse d'un coup.
- Étant donné une voiture garée, quand le joueur s'éloigne dans les 60 m, alors l'herbe reste couchée sous elle.

## Tests
`UnrealMCPTest.Parting.*` : ressort, sillage à 1,5 et 6 m/s, affluence, codage lu par le matériau.
En jeu : `python Scripts/agent/survey.py parting` (film). Coût : `COST_CVAR=planet.Parting:2 python Scripts/agent/survey.py terrain_cost`.

## Hors périmètre
Animaux (ils ne couchent pas l'herbe), souffle de l'hélicoptère, plantes sous-marines, traces durables dans l'herbe.
