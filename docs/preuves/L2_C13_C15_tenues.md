# L2 — tenues et tissus au vent (C13, C15), niveau 1

Date : 2026-12-20. Planète de 100 km, graine 1337, jeu autonome.
Commande : `DAYLIGHT=1 sh Scripts/agent/outfit_look.sh` (soleil placé pour les images seulement).

Principe :
- touche **T** ou `planet.Outfit` : cinq tenues (Randonnée, Explorateur, Nomade, Polaire, Forestier) ;
- les vêtements d'origine sont reteints (`M_PlanetGarment` garde plis et coutures) ; chapeau, bonnet, sac à dos, écharpe et
  cape sont modelés par le code et portés par les os (`PlanetOutfit`) ;
- la cape et le pan de l'écharpe sont un tissu simulé (`PlanetCloth`) : même vent que l'herbe, les cheveux et la houle,
  vitesse du corps, appui sur le corps, eau, vide spatial ; un saut de position ne les fait pas fouetter.

Essais : `CodexMCPTest.Outfit.Cloth` et `.Wardrobe`, vus rouges puis verts ; 99 essais verts en tout ; compilation groupée verte.

Mesures (`L2_C13_C15_tenues.json`), angle du tissu avec la verticale, le plus écarté des deux pans :
- debout dans la brise : 5,7° en moyenne (5,1 à 6,3) ;
- en course à 5 m/s : 61,5° en moyenne (40,6 à 80,6) ;
- image médiane : 17,58 ms tissu en mouvement, 17,66 et 17,51 ms tissu figé : pas de coût mesurable.

Planche `L2_C13_C15_tenues.jpg` : chaque tenue de face et de dos, puis la course en cape.

Limites :
- un seul modèle de sweat, pantalon et chaussures : les tenues changent leur couleur, pas leur coupe ;
- le sweat et le pantalon eux-mêmes ne réagissent pas au vent (T075 reste ouverte, Chaos Cloth) ;
- une mèche dépasse parfois du chapeau ; le tissu ne se heurte pas à lui-même ;
- le choix n'est pas conservé d'une partie à l'autre.
