# Menus : principal, pause, options (R160, R53, E22, E11)

Une seule fenêtre, des pages empilées : `FPlanetMenu` (affichage) et `FPlanetMenuWay` (d'où l'on vient). Un retour mène toujours à la page précédente.

| Page | Ouverte par | Contenu |
|---|---|---|
| Menu principal | Le lancement, ou « Menu principal » dans la pause | Jouer (ou Continuer), Nouveau monde, Options, Quitter |
| Pause | Échap, F10, bouton Menu de la manette | Reprendre, Options, Menu principal, Quitter. **Le jeu est arrêté** |
| Options | L'une ou l'autre | Trois pages séparées : Commandes, Monde, Graphismes |
| Commandes | Options | Disposition du clavier, sensibilités, chaque action au clavier, à la manette et au joystick (`manette-joystick.md`) |
| Monde | Options, ou « Nouveau monde » | Graine et rayon, « Créer ce monde » ; météo et durée du jour du monde en cours, le temps de la partie |
| Graphismes | Options | Qualité, plein écran ou fenêtre, synchro verticale, images par seconde, éclairs des orages |

## Règles
- Au lancement, le menu principal s'affiche si le joueur n'a pas déjà choisi de graine (`?Seed=` ou `-PlanetSeed=`) et si le jeu n'est pas automatisé
  (`-unattended` : scénarios et essais). `-PlanetMenu` le force. Le monde se construit derrière : le jeu n'y est pas arrêté.
- Tout se parcourt aux flèches ou à la croix, Entrée ou A pour choisir, Échap ou B pour revenir. L'entrée atteinte est claire, le choix en vigueur est bleu.
- Une saisie de graine ou de rayon non numérique ou vide garde l'ancienne ; le rayon reste entre 100 et 10 000 km.
- Commandes et graphismes sont conservés d'une partie à l'autre (`GameUserSettings.ini`, section `Planet`). Météo et durée du jour ne le sont pas :
  un monde qui pleut toujours sans qu'on sache pourquoi serait pris pour un défaut.
- L'affichage de jeu (vitesse, aide, compteurs) disparaît tant qu'un menu est ouvert.
- Dimensions données pour un écran de 1080 points de haut ; une page trop haute est réduite d'un bloc, jamais coupée.

## Essais
`planet.MenuPage main|pause|options|controls|world|picture`, `planet.PressKey Down`, `planet.MenuPlay [graine]` ; `sh Scripts/agent/menu_look.sh` parcourt
les pages, au clavier puis aux boutons de la manette, et vérifie l'arrêt du jeu.
