# Manette et joystick

Demande : R135 (D183) · Critères : E6, E14 · Tâches : T284, T285 · Complète `conduite-vehicules.md` et `affichage.md`

Un même stick ne demande pas la même chose à une voiture et à un avion. Chaque engin dit comment il se pilote (`APlanetCraft::GetWay`) ;
`PlanetPiloting` traduit chaque appareil. Clavier, manette et joystick s'ajoutent et restent utilisables ensemble.

## Manette Xbox

| | À pied, nage | Voiture, moto, vélo, bateau | Avion | Hélicoptère, sous-marin | Vaisseau VTOL | Vaisseau six axes |
|---|---|---|---|---|---|---|
| Stick gauche | se déplacer | tourner | virer ; vers soi, cabrer | avancer, tourner | avancer, glisser | avancer, glisser |
| Stick droit | regarder | regarder | regarder | regarder | tourner, regarder | lacet, tangage |
| RT / LT | | accélérer / freiner, reculer | gaz / ralentir | monter / descendre | monter / descendre | haut / bas |
| A | sauter, grimper | frein à main | cabrer | monter | monter | haut |
| B | s'accroupir, glisser | | piquer | descendre | descendre | bas |
| X | | phares | phares | phares | passer en six axes | passer en VTOL |
| Y | monter à bord | descendre | descendre | descendre | descendre | descendre |
| LB / RB | | RB : pleine puissance | RB : pleine puissance | RB : pleine puissance | | roulis |
| Clic stick gauche | courir | pleine puissance | pleine puissance | pleine puissance | pleine puissance | postcombustion |
| Clic stick droit | se laisser tomber | | | | hologramme | hologramme |
| Croix haut | aide | aide | aide | aide | aide | aide |
| Croix bas | tenue | tenue | tenue | tenue | phares | phares |
| Croix gauche | | vue du conducteur | vue du pilote | vue du pilote | vue du pilote | vue du pilote |
| Croix droite | | | | | cap sur l'astre visé | cap sur l'astre visé |
| Affichage | vue d'orbite | | | | portée de la carte | portée de la carte |
| Menu | menu | menu | menu | menu | menu | menu |

- Hologramme et portée n'agissent que dans la cabine ; leur bouton s'y enfonce.
- Clavier, pour ces trois boutons : L (phares), J (hologramme), K (portée).
- Voitures Chaos : la vue passe sur la croix gauche, la remise sur roues sur Affichage. Dans le modèle d'Epic, elles étaient sur les deux
  boutons du milieu, dont celui du menu.

## Joystick, manette des gaz, palonnier, volant

`PlanetSticks` lit tout ce que Windows voit comme un joystick, sans liste de modèles : jusqu'à quatre appareils, six axes, 32 boutons et un chapeau
chacun. Le branchement est vu en deux secondes environ, jeu ouvert. Les manettes Xbox restent lues par le moteur.

| Rôle | Avion | Hélicoptère, sous-marin | Vaisseau VTOL | Six axes, espace | Roues, bateau |
|---|---|---|---|---|---|
| Stick, côté | virer | tourner | glisser de côté | roulis | tourner |
| Stick, avant et arrière | piquer, cabrer | avancer, reculer | avancer, reculer | tangage | avancer, freiner |
| Torsion ou palonnier | direction au sol | tourner | tourner sur place | lacet | |
| Manette des gaz | vitesse tenue | monter, descendre ; au milieu, tenir | idem | poussée avant | poussée |
| Pédales d'un volant | | | | | accélérer, freiner |
| Chapeau | gaz, sans manette des gaz | monter, descendre | monter, descendre | glisser, monter, descendre | |

Boutons du premier appareil, qui est toujours le stick principal : 1 pleine puissance, 2 mode ou phares, 3 monter, 4 descendre, 5 vue,
6 cap, 7 monter à bord ou descendre, 8 phares, 9 hologramme, 10 portée, 11 aide, 12 menu. À pied, le joystick ne déplace pas le personnage.

### Règles

- Un axe ne compte qu'après avoir bougé : certains pilotes annoncent 0 pour une pédale jamais touchée.
- La manette des gaz ne compte qu'une fois bougée après l'embarquement, un changement de mode ou un cap : laissée en avant, elle ferait partir le
  vaisseau ou lui reprendrait le cap.
- Un bouton déjà enfoncé au branchement, ou au retour dans la fenêtre, ne déclenche rien : les interrupteurs restent enfoncés.
- Un axe de manette à moitié poussé et parfaitement immobile (manette posée sur son stick, stick usé) est ignoré, au lancement ou après cinq secondes ;
  il compte de nouveau dès qu'il bouge (`FPadRest`). Un stick tenu à fond n'est pas concerné.
- Menu ouvert ou fenêtre à l'arrière-plan, le joystick ne pilote rien.

### Réglages (F10)

- La colonne Joystick apparaît dès qu'un appareil est branché. Chaque bouton se réattribue comme une touche.
- Pour un axe : ouvrir sa case, puis le bouger à fond à droite, vers soi ou plein gaz. Le sens du geste donne le sens de l'axe ; un bouton l'inverse.
- Le choix est gardé pour chaque ensemble d'appareils (`GameUserSettings.ini`, `[Planet]`, `Sticks`). « Touches par défaut » efface tout.
- Le menu se parcourt à la manette : A ouvre une case ou joue, la croix se déplace.

## Vérification

- Lois sans appareil : essais `UnrealMCPTest.Keys.PadPresets`, `Keys.Sticks` et `Keys.Help`.
- En jeu : `sh Scripts/agent/controls_look.sh` fait bouger une manette et un joystick simulés, relève la réaction des engins et photographie l'aide et le menu.
- À la main : la sensation avec une vraie manette ou un vrai joystick ne peut être jugée que par le titulaire.

Limites : pas de retour de force ni de vibration ; au-delà de quatre appareils, ou d'un appareil de plus de six axes, le reste est ignoré ;
deux appareils du même modèle gardent l'ordre de leur branchement.
