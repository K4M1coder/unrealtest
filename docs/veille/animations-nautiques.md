# Animations nautiques : sources proposées (R69)

Liste transmise par le titulaire le 2026-12-13, **vérifiée le 2026-12-13 (T157)** : voir les verdicts plus bas.
Cible : le système d’animation du Game Animation Sample (« 500 animations », copie locale
`H:\ue5.8\GameAnimationSample`), déjà à la base du personnage.

## Liste d’origine (telle que transmise)

| Source | Contenu annoncé | Adresse donnée | À vérifier |
|---|---|---|---|
| Mixamo | nage sous l’eau, brasse, sur place, plongeon, sortie d’eau | huggingface.co/datasets/Linzhan/Mixamo-Animations-Characters | l’adresse est une copie par un tiers : prendre sur mixamo.com, sous la licence d’Adobe |
| Sketchfab, « Swimming Animations Pack » | 13 clips : crawl, brasse, dos, papillon, chien, plongée, repos | sketchfab.com/3d-models/swimming-animations-pack-428ee84c645d4c94bdae2bc901c21638 | licence du modèle, prix, root motion |
| Ara 3D Gen | nage, plongeon, sortie ; canoë, kayak, aviron, barre | github.com/olatunde85/3d-gen (et github.com/gustavtk/3d-gen-TU) | deux dépôts différents cités ; licence MIT annoncée, origine de chaque clip |
| CMU Motion Capture | 2 605 prises, quelques nages | afk.ai/fr/guides/free-mocap-fbx-animations | prises utiles, nettoyage nécessaire |
| Rokoko, packs gratuits | 263 clips, pack sport | idem | présence de nage, licence |
| Bandai Namco Research | environ 3 000 mouvements (quai, pont) | idem | licence : usage commercial probablement restreint |
| ActorCore | 10 téléchargements par jour | idem | licence, compte |

Remarques transmises avec la liste : pas de source gratuite de qualité pour surf, jet-ski, paddle ou voile ; les
« packs payants offerts » (ex. Unreal Swim Component) sont des copies pirates à écarter.

## Méthode et limites

- **[Lu]** : page ouverte le 2026-12-13. **[Résumé]** : seulement un résultat de moteur de recherche, page non
  lue. **[Local]** : constaté sur ce poste. **[Déduit]** : raisonnement, à vérifier. **[Non constaté]** : inconnu.
- **Aucune animation n’a été regardée ni essayée** : la qualité n’est constatée pour aucune source. Les vidéos
  d’aperçu restent à juger par le titulaire.
- Aucun asset téléchargé, aucun compte créé, aucun code exécuté. Seuls des textes ont été lus (dont l’index
  `metadata.csv` de la copie Mixamo, pour les noms de clips).
- Les pages de documentation d’Adobe (`helpx.adobe.com`) refusent la lecture automatique (403).
- Prix lus sur les fiches Fab, en euros **hors taxes** ; à revérifier à l’achat.

## Déjà sur la machine [Local]

- `H:\ue5.8\GameAnimationSample` : aucun fichier de nage, de plongeon ou d’embarcation (recherche par nom). Utile :
  interaction **banc** (`Animations/Interactions/Bench` : s’asseoir, rester assis, se relever) pour les postes à
  bord ; escalade et rétablissement (`Traversal/Climb`, `Mantle`) pour sortir sur un quai **[Déduit]** ;
  `IK_UEFN_Mannequin` et des `RTG_UEFN_to_*` comme base de reciblage.
- Projet : seuls `AS_Swim` (crawl) et `AS_SwimIdle` (sur place), générés par
  `Scripts/ProceduralPlanet/explorer/build_assets.py`.
- Epic n’annonce aucune nage dans le Sample 5.7 ou 5.8 **[Résumé]** (voir aussi `docs/veille/samples-ue.md`).

## Verdicts

### Mixamo : **à retenir pour un premier essai gratuit, couverture faible**

Adresses : https://huggingface.co/datasets/Linzhan/Mixamo-Animations-Characters (et son `metadata.csv`),
https://helpx.adobe.com/creative-cloud/faq/mixamo-faq.html (403),
https://community.adobe.com/questions-696/mixamo-faq-licensing-royalties-ownership-eula-and-tos-589400,
https://www.adobe.com/legal/terms.html.

- **Lien douteux** **[Lu]** : la copie Hugging Face d’un tiers (2 317 clips) se présente comme un miroir « pour la
  recherche » et renvoie aux conditions d’Adobe. **Ne pas l’utiliser** comme source de fichiers.
- **Clips d’eau dans l’index de ce miroir** **[Lu]** (instantané, à confirmer sur mixamo.com) : `Treading Water`
  (« Floating »), `Swimming` (« Swimming Underwater »), `Swimming To Edge` (« Swimming Breastroke To Edge Of
  Pool »), `Falling Into Pool` (deux : chute par perte d’équilibre), `Paddling` (« Paddling A Single Oar Canoe »).
  **Pas de crawl, pas de vrai plongeon, pas de sortie d’eau hors `Swimming To Edge`, pas de kayak, d’aviron ni de
  barre** (recherche par mots dans les noms et descriptions).
- **Licence** : usage libre de redevance, personnel et commercial **[Résumé de la FAQ d’Adobe]** ; compte Adobe
  gratuit **[Résumé]**. Une FAQ de forum (2022, auteur qui n’est pas identifié comme employé d’Adobe) : ne pas
  distribuer les fichiers bruts ; partage admis dans l’équipe du projet **[Lu]**. Les conditions générales d’Adobe
  (3 octobre 2025, § 3.6) interdisent de distribuer les « Content Files » seuls, hors du produit **[Lu]** ; que les
  clips Mixamo relèvent de ce paragraphe est **[Déduit]**.
- **Dépôt public** : non (ni FBX ni `.uasset` séparables) **[Déduit, prudence]**.
- **Format, reciblage** : FBX **[Résumé]**, squelette `mixamorig` sans os racine ; reciblage par IK Retargeter vers
  UEFN, difficulté faible à moyenne (mains et épaules à retoucher) **[Déduit]**. Prendre les versions « In Place » :
  chez nous la capsule porte le déplacement, pas le mouvement racine **[Déduit]**.

### Sketchfab « Swimming Animations Pack » : **indisponible, à écarter**

Adresses : https://sketchfab.com/3d-models/swimming-animations-pack-428ee84c645d4c94bdae2bc901c21638,
https://api.sketchfab.com/v3/models/428ee84c645d4c94bdae2bc901c21638, https://sketchfab.com/licenses,
https://sketchfab.com/blogs/community/sketchfab-update-what-you-need-to-know-now-that-fabs-live/.

- La fiche existe (auteur `ayushcodemate`, 13 clips, certains avec variante `[Root]`), licence « Standard »,
  non téléchargeable librement **[Lu]**.
- **La boutique Sketchfab est fermée** : ces fiches ne sont plus en vente **[Lu]**. Aucune copie de ce pack
  retrouvée sur Fab **[Résumé]**.
- Squelette non décrit **[Lu]**. La licence Standard interdit la diffusion en fichiers isolés **[Lu]**.

### Ara 3D Gen : **à écarter pour la nage et les embarcations**

Adresses : https://github.com/olatunde85/3d-gen, `docs/animations.md` et `clips.ts` des deux dépôts,
https://github.com/gustavtk/3d-gen-TU.

- `olatunde85/3d-gen` existe (54 étoiles, 399 commits), code MIT, personnages MakeHuman CC0, exports utilisables
  sans attribution d’après le README **[Lu]**.
- Il liste bien : sur place, crawl, brasse, dos, plongeon, sortie d’eau, `drive_boat`, `paddle_canoe`,
  `paddle_kayak`, `row_boat` **[Lu]**. Ces clips **ne figurent pas dans la liste des prises issues de CMU** et leur
  origine n’est pas indiquée **[Lu]** ; probablement des poses écrites en code **[Déduit]**, donc sans gain attendu
  sur nos clips générés. La fiche CMU reprise par ce dépôt interdit en plus la revente des données seules.
- **Second lien inutile** : `gustavtk/3d-gen-TU` est un embranchement de `TuriaArt/3d-gen-TU`, 2 étoiles, 48 clips,
  **aucune nage** (embarcations seulement), et son guide fait cloner le dépôt d’`olatunde85` **[Lu]**.
- Obtenir les fichiers suppose d’exécuter le code ou d’utiliser le site `ara3dgen.com` (non visité).

### CMU Motion Capture : **réserve pour le crawl et la brasse, gros travail**

Adresses : http://mocap.cs.cmu.edu/, `/faqs.php`, `/search.php?subjectnumber=125` et `126` (lues en HTTP, le
certificat HTTPS n’ayant pas pu être vérifié), index tiers
https://github.com/una-dinosauria/cmu-mocap/blob/master/cmu-mocap-index-text.txt.

- Sujet 125 : brasse (1 à 4), papillon (5), crawl (6) ; sujet 126 : dos (1, 2), brasse (3 à 5), papillon (6 à 9),
  crawl (10 à 12) **[Lu, site officiel]**. Aussi 79_02, 79_03, 80_72 « swimming » et 79_95 « rowing » (gestes
  joués) **[Lu, index tiers]**. **Ni sur place, ni plongeon, ni sous l’eau, ni sortie d’eau** dans ces intitulés.
- **Licence** **[Lu]** : « free for all uses » ; produits commerciaux admis ; **pas de revente directe des données,
  même converties**. Citation de la base demandée pour les publications. Dépôt public gratuit : pas explicitement
  traité, admissible **[Déduit]**, avec la mention d’origine. C’est la source la plus souple de la liste.
- Sans compte. ASF/AMC et C3D à 120 images/s ; ni FBX officiel ni root motion au sens d’Unreal **[Lu]**.
  Les adresses de 125 et 126 répondent **[Lu]**.
- **Qualité** : captation en studio à sec, donc nage mimée sans la portée de l’eau **[Déduit]** ; le site signale
  des mains et des orteils bruités **[Lu]**. Il faut convertir, recaler l’orientation, boucler, nettoyer, puis
  recibler : difficulté **élevée** **[Déduit]**.

### Guide afk.ai : **page de renvoi, rien à y prendre**

https://afk.ai/fr/guides/free-mocap-fbx-animations : la page existe, ne donne pas les licences des sources et ne
parle pas de nage **[Lu]**.

### Rokoko : **à écarter (pas de nage constatée)**

Adresse : https://www.rokoko.com/resources/download-263-rokoko-motion-capture-assets.

- Le pack de 263 clips est **à thème magie**, sans nage **[Lu]**. FBX 30 images/s pour Mixamo, UE4, UE5 et Human
  IK ; usage commercial admis ; formulaire avec adresse électronique et consentement aux envois **[Lu]**.
- Pack sport (12 clips) : contenu **non constaté**. Redistribution des fichiers : **non constatée** ; les
  conditions de Rokoko semblent l’interdire sauf mention contraire **[Résumé]**.

### Bandai Namco Research : **à écarter**

https://github.com/BandaiNamcoResearchInc/Bandai-Namco-Research-Motiondataset : **CC BY-NC 4.0** (pas d’usage
commercial), BVH, marche, gestes, combat, danse ; aucun mouvement d’eau annoncé **[Lu]**.

### ActorCore (Reallusion) : **à écarter pour la voie gratuite**

Adresses : https://actorcore.reallusion.com/eula et `/learn-and-support/faq/content` (pages vides à la lecture).

- Contenu utilisable dans un jeu, mais interdiction de le transmettre à des tiers **[Résumé]** : pas de dépôt
  public. Compte Reallusion requis **[Résumé]**. La limite de 10 par jour n’est **pas confirmée**.
- Aucune nage gratuite constatée. Des packs de nage payants sont annoncés sur la boutique Reallusion (« Swimming
  Movement Pack », 5 mouvements ; « Aquatic Legends », 52 animés à la main) **[Résumé]**, non vérifiés.

### Sites à ne pas utiliser

`zonegfx.com` et `gameassetsfree.com` proposent gratuitement des packs vendus sur Fab : copies sans droit
**[Déduit d’après les prix constatés sur Fab]**. La remarque du titulaire est confirmée : « Swim Component : 150
Animations + Blueprints » (Yummy Games) est **payant** (46,33 €) **[Lu]**.

## Fab et autres sources non listées

**Aucune meilleure option gratuite constatée sur Fab** (recherche non exhaustive).

| Source (gratuite) | Contenu et licence | Réserve |
|---|---|---|
| [Free Animation Library](https://www.fab.com/listings/481ef75b-892b-424f-a213-f1cc058c9c19) (voxel vision) | 4 clips de nage, format Unreal **[Lu]** | noms, squelette, licence et qualité non constatés |
| [Universal Animation Library](https://quaternius.itch.io/universal-animation-library) (Quaternius) | **CC0** (redistribuable, dépôt public admis), FBX et GLB, avec et sans root motion, sans compte obligatoire constaté ; 45 clips gratuits, 120+ à partir de 9,99 $ ; nage mentionnée **[Lu]** | noms des clips de nage et leur présence dans la partie gratuite **non constatés** ; style simple probable **[Déduit]** |

Le second volume de Quaternius ne mentionne pas de nage **[Lu]**.

Payant, pour décision (licence Fab : intégration dans un produit, partage entre collaborateurs en dépôt privé,
**pas de diffusion des fichiers seuls** **[Lu]**, https://www.fab.com/eula) :

| Fiche Fab (toutes **[Lu]**) | Contenu annoncé | Prix HT | Squelette, root motion |
|---|---|---|---|
| [Swimming - Animations](https://www.fab.com/listings/e57a16c3-26ff-48e3-afd9-12c53d8ba1f3) (Ursa.Animation) | 277 clips animés à la main, transitions, poses additives | 32,43 € | **UEFN**, UE5, UE4 ; sur place **et** root motion |
| [Fundamental Swimming](https://www.fab.com/listings/235f7a54-10d1-497a-8d4d-0a9b94435b9a) | 25 clips : sur place, brasse surface et sous l’eau, crawl, indienne ; FBX | 8,33 € | non précisés |
| [Swimming Animation Set](https://www.fab.com/listings/a355c671-9008-49cb-98bd-2fbc33d09e38) (Hammerhead) | 18 clips à la main, FBX et BlendSpaces | 18,52 € | non précisé ; sur place seulement |
| [Swim Techniques](https://www.fab.com/listings/1aabfb1a-73e4-40a9-ad00-ff75ae2fc408) | 70 clips : crawl, dos, brasse, papillon… | 6,47 € | non précisés |
| [Swim Animset](https://www.fab.com/listings/a584a2c9-91ea-448f-8476-69f895fda567) | nage, flottaison, plongée, captées en volume d’eau (UE 4.26+) | 37,99 € | non précisé |
| [Swimming Animations](https://www.fab.com/listings/aca90cc3-6a5e-46b9-90a5-29c433ef53b2) (Jane Gintsar) | 16 clips en capture, dont kayak et plongeon | 4,62 € | non précisé |
| [Paddle on water](https://www.fab.com/listings/e68ce596-7c65-468b-9464-cc2e17a799ef) | pagaie simple et double, toutes directions ; FBX | 10,18 € | non précisé |
| [Canoe Animation Pack](https://www.fab.com/listings/702a3394-90f1-4309-a69e-130e10754645) | canoë, avec maillages canoë et pagaie | 9,25 € | non précisés |
| [Small Boat Anim Set](https://www.fab.com/listings/41e078f3-5666-4413-ae40-19d5885edfa1) (RamsterZ) | barque : pagaies, montée, descente, attente (26 ou 268 clips : la fiche se contredit) | 12,04 € | non précisés |
| [Water Sports, Paddle and Kayak](https://www.fab.com/listings/2bbfed3b-ac37-4377-9a75-e4b6e094fc0b) | planche à pagaie et kayak | 27,79 € | non précisés |

## Couverture des besoins

| Besoin | Gratuit | Payant |
|---|---|---|
| Sur place | Mixamo `Treading Water` | Ursa |
| Brasse | Mixamo `Swimming To Edge` (à boucler) ; CMU 126_03 à 05 | Ursa, Fundamental |
| Crawl | CMU 125_06, 126_10 à 12 ; sinon `AS_Swim` généré | Ursa, Fundamental |
| Sous l’eau | Mixamo `Swimming` | Ursa, Fundamental |
| Plongeon | **rien de constaté** (procédural ou poses de saut du Sample) | Ursa (entrées d’eau : détail non constaté) |
| Entrée et sortie | `Swimming To Edge` + rétablissement du Sample **[Déduit]** | Ursa (transitions) |
| Kayak, pagaie | Mixamo `Paddling` (canoë, pagaie simple) | Paddle on water, Canoe |
| Aviron | CMU 79_95 (geste joué) | Small Boat (à confirmer) |
| Barre | poste assis du Sample ou `AS_Sit` + mains en IK **[Déduit]** | non cherché au-delà |
| Surf, jet-ski, voile | rien de constaté, confirme la remarque d’origine | hors périmètre |

## Recommandation

1. **Essai gratuit d’abord** : quatre clips Mixamo (sur place, sous l’eau, brasse vers le bord, pagaie), reciblés
   vers `SK_UEFN_Mannequin` et lus par le blend space et la couche procédurale (`PlanetSwim`). Garder `AS_Swim`
   pour le crawl. Entrée dans le projet seulement après jugement en mouvement et ligne dans `docs/ASSETS.md`
   (règle d’admission).
2. **Si la qualité ou la couverture ne suffit pas** (probable pour le plongeon et le crawl) : acheter **Ursa
   « Swimming - Animations »** (32,43 € HT), seule fiche qui annonce à la fois UEFN, root motion et sur place, et
   transitions. Animation à la main : regarder la vidéo avant d’acheter. Décision du titulaire.
3. **Embarcations** : plus tard, quand les bateaux définitifs existent ; les mains doivent de toute façon suivre
   la pagaie, la rame ou la barre par IK **[Déduit]**.
4. **Pas de motion matching au départ** : trop peu de clips (voir `docs/veille/samples-ue.md`, T2).
5. **Publication future** : ne mettre aucun FBX source dans le dépôt ; ranger les clips tiers dans un dossier par
   source. L’historique LFS conserve les fichiers retirés : publier supposerait de réécrire l’historique ou de
   partir d’un dépôt neuf **[Déduit]**. Seuls CC0 (Quaternius) et, avec mention, CMU pourraient y rester.

## Téléchargements à faire par le titulaire

**Fait le 2026-12-13** (liste gratuite Mixamo ci-dessous) : choix et contrôle dans `docs/preuves/T158.md`.

**À faire maintenant (gratuit, compte Adobe), sur https://www.mixamo.com** :

1. Personnage `Y Bot` en pose en T, avec maillage (squelette source du reciblage).
2. `Treading Water`.
3. `Swimming` (description « Swimming Underwater »).
4. `Swimming To Edge`.
5. `Paddling` (« Paddling A Single Oar Canoe »).

Réglages : format FBX (option Unreal si proposée), 30 images/s, sans réduction de clés, « Without Skin » pour les
clips 2 à 5, « In Place » coché quand la case existe. Les libellés exacts des options n’ont pas été vérifiés
(compte requis). Déposer les fichiers **hors du dépôt**, par exemple `H:\ue5.8\AnimSources\Mixamo`. Si un nom est
introuvable, le signaler : la liste vient de l’index du miroir.

**Facultatif, si le crawl ou la brasse manquent (gratuit, sans compte)** :

- http://mocap.cs.cmu.edu/subjects/125/125.asf et http://mocap.cs.cmu.edu/subjects/125/125_06.amc (crawl)
- http://mocap.cs.cmu.edu/subjects/126/126.asf, puis `126_03.amc` à `126_05.amc` (brasse) et `126_10.amc` à
  `126_12.amc` (crawl), dans le même dossier `subjects/126/`

**Facultatif, pour comparer (gratuit)** :

- Fab, compte Epic : « Free Animation Library » (voxel vision), à ajouter à la bibliothèque.
- Quaternius « Universal Animation Library », version Standard gratuite :
  https://quaternius.itch.io/universal-animation-library (vérifier qu’elle contient la nage).

**Seulement sur décision d’achat** : Ursa « Swimming - Animations » sur Fab.

**Ne pas télécharger** : miroir Hugging Face, Sketchfab, Ara 3D Gen, Bandai Namco, packs « offerts » de sites tiers.
