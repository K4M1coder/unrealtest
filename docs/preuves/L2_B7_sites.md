# L2 — points d'intérêt : camp, quai, piste, ruines (B7), niveau 1

Date : 2026-12-20. Planète de 100 km, graine 1337, jeu autonome.

Commande : `DAYLIGHT=1 sh Scripts/agent/sites_look.sh` (soleil placé au-dessus du site, pour les images seulement).

Règles (`PlanetSites`, 5 essais `CodexMCPTest.Sites.*` vus rouges puis verts, 92 essais verts en tout) :
- au plus un site par maille de 2 km, choisi par la graine, identique quel que soit l'ordre de visite ;
- un quai là où la rive plonge d'au moins 1,5 m à 21 m du bord ; il rejoint la terre à hauteur du tablier ;
- camp, ruines et piste (180 × 24 m) sur un sol sec dont la hauteur varie de moins de 50 cm tous les 3 m ;
- herbes, arbres et rochers s'écartent de la piste et du camp ; l'herbe reste dans les ruines ;
- rien à moins de 60 m du site d'arrivée, où sont garés les véhicules.

Assemblages de 29 à 102 pièces en rondins, planches, clôtures et blocs déjà présents dans le projet, posés par le code
C++ (choix de la veille, note de T028) : ce n'est pas un graphe PCG d'Unreal. Aucun téléchargement.

Mesures (`L2_B7_sites.json`) : les quatre types sont trouvés. Lâché de 4 m de haut sur chaque site, le personnage s'y
tient et marche ; sur le quai, il est à 4,4 m du fond et 1,25 m au-dessus de l'eau.

Planche `L2_B7_sites.jpg` : camp, quai, piste (sous la neige), ruines.

Limites : un seul plan par type, avec des variations faibles ; la piste n'est pas nivelée ni revêtue ; le feu du camp ne
brûle pas ; les planches du toit laissent passer le jour ; l'atterrissage sur la piste n'a pas été essayé.

Incident : au premier lancement, plantage dans `AnimationWarpingRuntime` (moteur) à l'image 1, avant l'arrivée
sur un site. Il ne s'est pas reproduit sur les trois lancements suivants ; cause inconnue.
