# Spec : nage procédurale (R63, C16, T144)

## Besoin
La nage doit atteindre le même standard que les déplacements à terre : elle suit la vitesse, la direction, la houle
et le courant, sans à-coups. Cette première tranche (T150) fixe les règles ; l’animation les lit ensuite (T151, T152).

## Règles (`PlanetSwim`, pures, testées)

Entrées : vitesse **par rapport à l’eau** (le courant est déjà retiré), verticale locale, pente de la houle vers
l’avant et vers la droite, tête sous l’eau ou non, vitesse de virage.

| Sortie | Règle |
|---|---|
| Nage engagée | au-dessus de 80 cm/s ; abandonnée sous 40 cm/s (pas d’oscillation au seuil) |
| Allure | 0 sur place, 1 brasse (jusqu’à 260 cm/s), 2 nage rapide (à partir de 420 cm/s) |
| Tangage | angle de la vitesse avec l’horizontale : la tête plonge la première ; 0 sur place ; en surface, le rebond (moins de 120 cm/s) ne compte pas |
| Roulis | penché vers l’intérieur du virage, 30° au plus ; 0 sur place |
| Inclinaison de surface | suit la pente de la houle ; nulle quand la tête est sous l’eau |
| Phase du cycle | un cycle tous les 220 cm parcourus, et au moins un demi-cycle par seconde (on bat l’eau sur place) |

Toutes les sorties angulaires et l’allure changent progressivement.

## Critères d’acceptation
Essais `CodexMCPTest.Swim.*`, un par ligne du tableau.
