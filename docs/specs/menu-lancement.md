# Menus : principal, pause, options (R160, R164, R53, E22, E23, E11)

Une seule fenêtre, un seul cadre : `FPlanetMenu` dessine, `FPlanetMenuWay` retient d'où l'on vient, `PlanetSettings` tient la liste des réglages.

## Le cadre
Le même sur toutes les pages, du haut vers le bas :
1. **Bandeau** : le chemin (« Pause › Options »), le titre, puis les onglets dans les options. L'onglet ouvert est souligné.
2. **Contenu** : les lignes à gauche ; à droite, ce que fait la ligne tenue et ce qu'elle coûte.
3. **Pied** : les touches utiles, écrites pour l'appareil utilisé en dernier, puis les boutons « Valeurs par défaut » et « Retour ».

| Page | Ouverte par | Contenu |
|---|---|---|
| Menu principal | Le lancement, ou « Menu principal » dans la pause | Jouer (ou Continuer), Nouveau monde, Options, Quitter |
| Pause | Échap, F10, bouton Menu de la manette | Reprendre, Options, Menu principal, Quitter. **Le jeu est arrêté** |
| Monde | Onglet, ou « Nouveau monde » | Graine et rayon, « Créer ce monde » ; météo et durée du jour, le temps de la partie |
| Graphismes | Onglet, ou « Options » | Qualité d'ensemble, puis chaque ligne à part |
| Affichage | Onglet | Écran, plein écran, taille, synchro, limite et compteur d'images, luminosité, champ de vision, carte graphique |
| Son | Onglet | Volume général, son en arrière-plan |
| Commandes | Onglet | Disposition du clavier, sensibilités, inversion verticale |
| Touches | Onglet | Chaque action au clavier, à la manette et au joystick (`manette-joystick.md`) |

## Règles
- **Un réglage a une seule description**, dans `PlanetSettings::All()` : nom, explication, choix, lecture, écriture, valeur par défaut. Le menu, le fichier et les
  essais en sortent. Tout nouveau réglage destiné au joueur s'y ajoute, sinon il n'existe pas pour lui (R164).
- Haut et bas vont d'une ligne à l'autre ; gauche et droite changent la valeur ; Entrée ou A prend la suivante et revient au début. Page préc. et Page suiv., ou LB et
  RB, changent d'onglet. Échap ou B quitte les options d'un coup, vers la page d'où elles ont été ouvertes.
- Une ligne sans effet dans l'état présent est grisée : taille de la fenêtre en plein écran, choix de l'écran quand il n'y en a qu'un.
- **Qualité** règle toutes ses lignes d'un coup. En changer une donne « Personnalisée ». Le régulateur de définition agit par-dessus, sans toucher au choix.
- **Redémarrage** : une ligne qui n'agit qu'au démarrage porte « au redémarrage ». En quittant les options, le jeu demande : redémarrer maintenant, plus tard, ou annuler
  le changement. Il ne redemande pas pour le même choix ; un bouton reste au pied de la page. Au redémarrage, le nouveau jeu attend la fin de l'ancien
  (deux ne tiennent pas en mémoire) et reprend sur la même graine et le même rayon, au point d'arrivée. La position n'est pas gardée : aucune sauvegarde de partie n'existe.
- **Carte graphique** : gardée par son nom, jamais par son numéro. Une carte retirée rend la main au choix automatique. Le module `UnrealMCPTestBoot`, chargé avant le
  rendu, donne le numéro au moteur (`-graphicsadapter`).
- Au lancement, le menu principal s'affiche si aucune graine n'est donnée (`?Seed=` ou `-PlanetSeed=`) et si le jeu n'est pas automatisé (`-unattended`).
  `-PlanetMenu` le force. Le monde se construit derrière : le jeu n'y est pas arrêté.
- Une saisie de graine ou de rayon non numérique ou vide garde l'ancienne ; le rayon reste entre 100 et 10 000 km.
- Les réglages sont gardés (`GameUserSettings.ini`, section `Planet`), sauf météo et durée du jour : un monde où il pleut toujours passerait pour un défaut.
  Une valeur qui n'est plus un choix (écran débranché) reprend celle par défaut. `-ResX` ou `-windowed` l'emportent sur la taille gardée.
- L'affichage de jeu disparaît tant qu'un menu est ouvert. Dimensions données pour 1080 points de haut ; une page trop haute est réduite d'un bloc, jamais coupée.

## À venir
Agrandissement par IA et génération d'images (T327, T329), suivi de la carte (T328), image étendue sur plusieurs écrans (T330) : des lignes de plus dans
la même liste, proposées seulement si la machine en est capable (R163).

## Essais
`planet.MenuPage main|pause|world|picture|display|sound|controls|keys`, `planet.PressKey Down`, `planet.Setting <clé> [valeur]`, `planet.Window`,
`planet.MenuPlay [graine]`. `sh Scripts/agent/menu_look.sh` parcourt tout au clavier puis à la manette ; variables `MENU_SCREENS`, `MENU_CARD`, `MENU_RESTART`.
Automatiques : `UnrealMCPTest.Menu.*`.
