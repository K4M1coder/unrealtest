# Spec : relief de l'eau et ombres sur l'eau

Demandes : R78 · Critères : A5, A7 · Tâches : T174

**État : réalisée et essayée en jeu, voir `docs/preuves/T174.md`.** Le texte ci-dessous est la proposition d'origine ;
écarts retenus : la houle garde `SEEN` (sans lui, rayures à 2 km), pas de modulation par groupes, abri × 0,75, et la
lumière qui échappe à l'ombre vient de l'atmosphère (nœuds du matériau), pas de C++. Surcoût mesuré : 1,2 à 1,7 ms.

## But
La mer, les rivières et les lacs gardent un relief visible de près comme de loin, sans bandes ni grilles (T170), et les
ombres posées sur l'eau restent discrètes.

## Pourquoi c'est lisse (analyse de `build_materials.py`, 7dcb776)

1. `SEEN(len) = saturate((16 - dist/len) / 12)` : une vague commence à s'effacer à 4 fois sa longueur et a disparu à
   16 fois. La vaguelette de 70 cm s'éteint à 11 m, celle de 1,35 m à 22 m, celle de 2,6 m à 42 m, la houle de 52 m à
   830 m. Ce fondu a été ajouté contre la **répétition** des ondes planes, pas contre le crénelage.
2. Pente efficace restante (calcul, œil à 2,5 m, 1080p, champ de 90°, vagues vues de travers ; total possible 0,148) :

   | Distance | 5 m | 10 m | 20 m | 40 m | 100 m | 300 m | 1 km |
   |---|---:|---:|---:|---:|---:|---:|---:|
   | Actuel | 0,143 | 0,134 | 0,122 | 0,108 | 0,082 | 0,035 | 0 |
   | Sans `SEEN` | 0,148 | 0,148 | 0,148 | 0,148 | 0,148 | 0,133 | 0,110 |

   Dans le sens du regard, l'empreinte à l'écran (`KEPT`) efface de toute façon presque tout au-delà de 100 m depuis le sol.
3. La perte devient de la rugosité : 0,07 au plus près, 0,30 à 10 m, 0,46 au loin. La formule ajoute **deux fois** la
   variance perdue (`alpha² + 2·lost`) ; pour une rugosité de type Beckmann/GGX, `alpha²` vaut la variance totale des
   pentes, donc `alpha² + lost`. Le reflet serait aujourd'hui trop flou d'autant (à confirmer à l'œil).
4. La mer est peu agitée même sans fondu : pente efficace 0,148 (une brise de 6 m/s donne environ 0,18) et rien sous
   70 cm de longueur d'onde.

Limite : à moins de 10 m le fondu n'enlève qu'environ 10 % de la pente. Si le titulaire voit l'eau lisse à bout portant,
les causes 3 et 4 pèsent davantage que la cause 1. La comparaison en jeu ci-dessous tranche.

## Règles proposées

- Les douze ondes planes de ride sont remplacées par **sept octaves de bruit de gradient** (mailles de 8 m à 12,5 cm,
  longueur dominante environ deux mailles), à hachage entier, chacune tournée différemment et dérivant à la vitesse d'une
  vague de sa longueur. Sans période, donc plus besoin de fondu par la distance.
- Une octave ne s'efface que selon son **empreinte à l'écran**.
- Pente efficace visée : 0,07 par octave, 0,185 au total (rafales : × `gain`). Eaux intérieures : × 0,7.
- La variance non dessinée élargit le reflet : `rugosité = (0,07⁴ + lost)^0,25`.
- Houle : `SEEN` retiré ; `KEPT` seul, et une modulation par groupes (bruit de 120 m, × 0,4 à × 1,6) sur la pente
  dessinée au-delà de 200 m, pour casser le réseau sans toucher à la géométrie ni à `PlanetWaves`.

### Code proposé (nœud Custom `OCEAN`)

Remplace le bloc depuis `#define SEEN` jusqu'à `NormalOut = normalize(up - slope);`. Les fonctions vivent dans une
structure, seule forme qu'un nœud Custom accepte.

```hlsl
struct FWaterNoise
{
    uint3 Hash(uint3 v)   // pcg3d : exact aux grandes coordonnées, contrairement à frac(sin())
    {
        v = v * 1664525u + 1013904223u;
        v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
        v ^= v >> 16u;
        v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
        return v;
    }
    float3 G(int3 c) { return float3(Hash(asuint(c))) / 2147483647.5 - 1.0; }
    // Gradient du bruit de Perlin en 3D (dérivée analytique). Écart type tangentiel mesuré : 0,705.
    float3 Slope(float3 q)
    {
        int3 c = int3(floor(q));
        float3 f = frac(q);
        float3 u = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
        float3 du = 30.0 * f * f * (f * (f - 2.0) + 1.0);
        float3 sum = 0;
        for (int k = 0; k < 8; ++k)
        {
            int3 o = int3(k & 1, (k >> 1) & 1, (k >> 2) & 1);
            float3 g = G(c + o);
            float v = dot(g, f - float3(o));
            float3 w = lerp(1.0 - u, u, float3(o));
            float3 dw = du * (float3(o) * 2.0 - 1.0);
            sum += g * (w.x * w.y * w.z) + v * dw * w.yzx * w.zxy;
        }
        return sum;
    }
};
FWaterNoise Water;

float dist = length(Camera);
// Empreinte du pixel sur la surface : moyenne des deux axes, avec une anisotropie limitée à 4.
#if PIXELSHADER
float a = length(ddx(P)), b = length(ddy(P));
float footprint = max(sqrt(a * b), max(a, b) / 4.0);
#else
float footprint = 0.0;
#endif

float gain = 1.0 + 0.35 * sin(t * 0.061) + 0.15 * sin(t * 0.17);
float sheltered = lerp(1.0, 0.7, saturate(Turbid * 6.0));   // rivières et lacs (eau teintée)
float lost = 0;
float3 slope = 0;
// Une rotation différente par octave, pour qu'aucun axe du réseau ne se voie.
const float3x3 Turn = float3x3(0.00, 0.80, 0.60, -0.80, 0.36, -0.48, -0.60, -0.48, 0.64);
float3x3 R = Turn;
for (int o = 0; o < 7; ++o)
{
    float cell = 800.0 * pow(0.5, o);
    float speed = sqrt(980.0 * 2.0 * cell / 6.28318);       // dispersion en eau profonde, longueur = 2 mailles
    float3 way = normalize(float3(sin(o * 2.4), cos(o * 1.7), sin(o * 3.1 + 1.0)));
    float keep = saturate((cell / max(footprint, 0.001) - 1.5) / 3.0);
    float rms = 0.07 * gain * sheltered;
    if (keep > 0.0)
        slope += mul(Water.Slope(mul(R, P - way * speed * t) / cell), R) * (rms / 0.705 * keep);
    lost += rms * rms * (1.0 - keep * keep);
    R = mul(Turn, R);
}
slope -= up * dot(slope, up);
NormalOut = normalize(up - slope);
```

Dans la boucle de la houle :

```hlsl
    float keep = KEPT(along, lengths[j]);
    // Au loin, les quatre ondes dessinent un réseau : des groupes de vagues le cassent.
    float group = lerp(1.0, 0.4 + 1.2 * ValueNoise(P / 12000.0 + j), saturate((dist - 20000.0) / 20000.0));
```

(`ValueNoise` : le bruit de valeur déjà écrit deux fois dans le shader, à sortir dans la structure.) Et la rugosité :

```hlsl
Roughness = lerp(pow(pow(0.07, 4.0) + lost, 0.25), 0.6, foam);
```

Points à vérifier à la compilation : `Turbid` comme indice d'eau intérieure, et `mul(v, R)` qui applique bien la
transposée (sinon les reflets « glissent » dans la mauvaise direction).

**Coût** : jusqu'à 7 × 8 hachages par pixel d'eau au premier plan (les octaves effacées sont sautées). La mer à 150 m
dépasse déjà le budget (17,7 ms) : mesurer, et repli sur cinq octaves ou sur une texture de bruit 3D.

## Ombres sur l'eau

Observation historique dans le moteur (`SingleLayerWaterShading.ush`, UE 5.8 ; comportement en 5.9 à revérifier) : l'ombre du soleil (`DirectionalLightShadow`) éteint le
reflet direct **et** la lumière diffusée dans l'eau ; seul l'ambiant reste. En eau profonde, une ombre devient donc très
sombre. Depuis 7dcb776 elle est filtrée. `r.Water.SingleLayerWater.SupportCloudShadow` vaut 0 par défaut et n'est pas
activé : les nuages ne passent pas par là.

Causes possibles, à isoler une par une (même point de vue, jeu en pause pour figer les vagues, puis retour à l'état
initial et capture témoin avant l'essai suivant) :

| Essai | Réglage | Si l'ombre change, la cause est |
|---|---|---|
| 1 | `ShowFlag.DynamicShadows 0` | une ombre portée (sinon aller à 6) |
| 2 | `r.Water.SingleLayer.VSMFiltering 0` | le filtrage lui-même |
| 3 | `cast_shadow` coupé sur les `ProceduralMeshComponent` (attendre 5 s : le cache VSM repart) | terre **ou** mer qui projette |
| 4 | dans une copie temporaire : mer dans un composant à part, sans ombre portée | la mer sur elle-même ou sur le fond |
| 5 | végétation masquée (`ShowFlag.InstancedFoliage 0`) | les arbres de la rive |
| 6 | `ShowFlag.LumenReflections 0` | un reflet sombre de la côte, pas une ombre |
| 7 | `ShowFlag.VolumetricCloud 0` | reflet ou ombrage des nuages |
| 8 | `r.Water.SingleLayer.Reflection 0` | le reflet en général |
| 9 | matériau : `Scattering` doublé | la couleur propre de l'eau, trop faible face au fond |

Remèdes selon la cause : ombre portée par la mer → composant d'eau séparé sans ombre ; ombre portée par le relief et jugée
trop dure → rendre en émissif une part (à régler, 30 à 50 %) de la couleur diffusée, multipliée par un éclairement du jour
envoyé par C++ dans `MPC_PlanetWind`, pour qu'elle échappe à l'ombre ; reflet sombre → réglage de rugosité ci-dessus.

## Critères d'acceptation
- Étant donné la mer vue de 2 m, quand on regarde entre 5 et 100 m, alors des rides restent visibles sur toute la plage.
- Étant donné un vol à 150 m, 600 m et 2 km, alors aucune bande, grille ni rayure (acquis de T170) et la surface garde
  une texture à 150 m.
- Étant donné un lac et une rivière, alors leur surface n'est pas un miroir.
- Étant donné une eau à l'ombre d'un relief, alors le titulaire juge l'ombre discrète.
- Étant donné la mer à 150 m, alors le surcoût GPU mesuré est inférieur à 0,8 ms (à confirmer par le titulaire).

## Tests
Automatique : aucun pour l'aspect. `PlanetWaves` (géométrie) n'est pas modifié.

En jeu, avant (7dcb776) et après, mêmes points de vue, jeu en pause ; ajouter le matériau d'avant T170 (copie tirée de
`cb9aaa0`) pour vérifier l'hypothèse « trop lisse » :

1. nageur en surface, caméra à 1 ou 2 m ;
2. debout sur la rive, mer de 5 à 100 m ;
3. face au soleil bas (traînée de reflets) ;
4. lac, puis rivière, depuis la berge, dont une zone à l'ombre ;
5. large à 150 m, 600 m et 2 km ; hauts-fonds à 150 m ;
6. vue de dessous (acquis de T169) ;
7. 10 s de vol filmées : scintillement et glissement des rides.

## Hors périmètre
Houle (T177), rouleaux (T176), restes de T172. Aux grandes coordonnées (T178), `P` en simple précision a un pas de 1 cm :
la position devra être découpée avant que les deux plus fines octaves restent propres.

## L'eau contre les solides (T292)

- La matière de l'océan et des rivières lit `DistanceToNearestSurface` et son gradient : écume en dentelle près du solide, large de 8 cm par calme
  et de quelques dizaines quand la vague monte, et vaguelettes qui repartent de lui.
- `UPlanetDrift::Break` suit les cinq rochers les plus présents à l'image ; la vitesse de montée de l'eau (`PlanetDrift::Force`, de 18 à 80 cm/s)
  donne la force de la gerbe, une par vague au plus.
- Ligne mouillée : `SeaLine` (hauteur de la mer dans le monde, courbure, portée) assombrit et lustre roches, bois et plantes du bord.
- Coût du champ de distance dans l'eau : non mesurable (moins de 0,3 ms).
- Limite : un objet absent du champ de distance (végétation, personnage) n'a pas de liseré ; le sillage et les ondes s'en chargent (`PlanetRipples`).
- **Sillage** (T312) : `FPlanetWake` garde la route de l'engin conduit, 40 points, 11 s ; `WAKE` (`build_materials.py`) la dessine dans l'eau. Écume de
  l'hélice trouée avec l'âge, eau laiteuse, deux vagues à 19,5° au plus. Étant donné un virage serré, alors le sillage suit la route sans angle visible ;
  étant donné l'arrêt, alors il a disparu en 11 s.
- Tout carré de mer transmet la profondeur de son fond (`Crest.Y`), rouleaux ou non : le matériau efface l'écume là où l'eau est mince.
