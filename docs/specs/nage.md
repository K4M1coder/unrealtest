# Spec : nage procédurale (R63, C16, T144)

## Besoin
La nage doit atteindre le même standard que les déplacements à terre : elle suit la vitesse, la direction, la houle
et le courant, sans à-coups. Cette première tranche (T150) fixe les règles ; l’animation les lit ensuite (T151, T152).

## Règles (`PlanetSwim`, pures, testées)

Entrées : vitesse **par rapport à l’eau** (le courant est déjà retiré), verticale locale, pente de la houle vers
l’avant et vers la droite, tête sous l’eau ou non, vitesse de virage.

| Sortie | Règle |
|---|---|
| Cap du corps | tourne vers la vitesse horizontale au-delà de 60 cm/s (de côté et en arrière compris), sinon garde son cap ; la vue ne l’entraîne pas, seule la tête la suit (T163) |
| Nage engagée | au-dessus de 80 cm/s ; abandonnée sous 40 cm/s (pas d’oscillation au seuil) |
| Allure | 0 sur place, 1 brasse (allure normale, et toujours sous l’eau), 2 crawl (sprint en surface) |
| Tangage | angle de la vitesse avec l’horizontale : la tête plonge la première ; 0 sur place ; en surface, le rebond (moins de 120 cm/s) ne compte pas |
| Roulis | penché vers l’intérieur du virage, 30° au plus ; 0 sur place |
| Inclinaison de surface | suit la pente de la houle ; nulle quand la tête est sous l’eau |
| Phase du cycle | un cycle tous les 300 cm en brasse et 320 cm en crawl, et au moins un demi-cycle par seconde (on bat l’eau sur place) |
| Membres | bras, jambes et pointes de pieds calculés à chaque image (`Limbs`) : traction, retour des mains, ramené des talons, coup de ciseau, glisse pour la brasse ; quatre battements de jambes par cycle pour le crawl ; pédalage sur place. Passage progressif d’une nage à l’autre |
| Roulis des bras | le corps roule vers le bras tendu devant, 30° au plus aux épaules, 40 % de cela aux hanches ; lu dans la pose jouée ; nul sur place |
| Tête | annule le roulis des bras, suit le regard jusqu’à 50° de côté et 30° de haut en bas ; abandonne un regard venant de face (au-delà de 150°) |
| Jambes | en nage, traînent dans les virages, avec retard, 15° au plus ; rien sur place |

Toutes les sorties angulaires et l’allure changent progressivement.

## Application
- `PlanetSwim` calcule les angles ; `UPlanetSwimPose` (C++) les ajoute aux os après l’ABP du personnage.
- `ABP_PlanetSwimPose` (créé par `build_assets.py`) : copie du post-traitement du mannequin, reparentée sur
  `UPlanetSwimPose`, posée sur le maillage en jeu. Pas de Control Rig : les règles restent testables, et l’ABP d’Epic
  n’est pas modifié.
- Les clips joués pieds hors du sol doivent animer `ik_foot_l/r` avec les pieds, sinon l’IK des jambes de l’ABP les
  ramène sous le corps.

Le Blueprint du personnage (GASP, `AC_PreCMCTick` puis `UpdateRotation_PreCMC`) demande à chaque image au mouvement de
tourner le corps vers la vue. En nage, `UPlanetCharacterComponent` s’exécute après lui et annule cette demande
(`PlanetSwim::ReleaseFromView`) ; hors de l’eau le Blueprint reprend la main dès l’image suivante.

## Clips joués

| Situation | Clip | Cadence |
|---|---|---|
| Sur place (et en apesanteur) | `AS_SwimIdle` généré | celle du clip |
| Toute nage | `AS_Swim` généré | ne sert plus qu’à coucher le torse : les membres viennent de `PlanetSwim::Limbs` |

Avant T288, les jambes venaient d’un clip à quelques poses et avançaient par saccades (relevé du titulaire, D185).

Essai refusé par le titulaire (2026-12-14) : les clips Mixamo (surplace et brasse, crawl réservé au sprint, T158 et
T159, commit `bd2c8c2`) rendaient les animations et les transitions moins bonnes qu’avant. L’état précédent est rétabli.
`import_mixamo.py` et les assets de `ThirdParty/Mixamo` sont conservés, mais rien ne les joue. Ne pas les rebrancher
sans son accord, jugé en mouvement et non sur images fixes.

## Critères d’acceptation
Essais `UnrealMCPTest.Swim.*`, un par ligne du tableau, et `ViewDoesNotTurnBody` (la vue ne tourne pas le corps).
