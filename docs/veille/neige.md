# Veille : la neige qui s'accumule (R77, T173)

Recherche du 2026-12-17. Les images de référence sont gardées en local seulement (`Saved/SnowRefs/`, exclu via `.git/info/exclude`, jamais dans le dépôt). Licences : Wikimedia Commons, CC BY / CC BY-SA ; on ne les redistribue pas.

## Photos de référence (stades)

| Stade | Photo (Wikimedia Commons) | Ce qu'on y voit |
|---|---|---|
| Saupoudrage | « A dusting of snow », geograph 1660482 ; « A light dusting of snow », geograph 754786 | Herbe encore verte, fines taches blanches sur le haut des brins ; les champs apparaissent rayés et tachetés |
| Plaques | même série (pré ensoleillé), « Snow-covered bench, Omagh », geograph 1629729 | Blanc continu sur le plein soleil, trous d'herbe, bandes nues ; dessus des lattes blanc, faces verticales nues |
| Couverture | « Snow covered bench », geograph 1752411 | Sol uni, quelques touffes dépassent |
| Épaisseur | « Cars in Adams Morgan buried in snow during 2010 blizzard » ; « Heavy snow on pine branches in Tuntorp 2 » | Volumes arrondis, détails lissés, plus de 30 cm sur les dessus, paquets sur les branches, un peu de neige collée aux faces verticales |

## Constats retenus
- La neige se pose d'abord sur ce qui regarde le ciel ; les murs n'en gardent que lorsque la couche est épaisse ; le dessous n'en a jamais.
- Au début elle est en grains fins épars ; elle s'agglomère en plaques de quelques dizaines de cm puis se rejoint.
- Plus la couche est épaisse, plus elle arrondit et masque le relief (les détails de la surface disparaissent).
- Abri : sous toit ou pont rien ne se dépose ; sous couvert forestier la couche est plus mince et plus tardive (interception par la canopée, plus forte quand il fait doux).

## Sources
- Ohlsson & Seipel, « Real-time Rendering of Accumulated Snow » (Linköping) : normale distordue par un bruit, seuil de pente, https://ep.liu.se/ecp/013/007/ecp01307.pdf
- Reynolds, Laycock, Day, accumulation de neige par occlusion (cité par la thèse CVUT https://dspace.cvut.cz/bitstream/handle/10467/100865/F3-BP-2022-Dinh-Dominik-dinhdomi-bp.pdf)
- Shader de neige Softimage : pente maximale, épaisseur maximale, fréquence du bruit ; https://download.autodesk.com/global/docs/softimage2014/en_us/files/shaderpresets179.htm
- Neige à l'écran par seuil de bruit (forum three.js) : https://discourse.threejs.org/t/how-to-make-a-fast-screen-space-snow/88319
- Interception par la canopée et vent : Staines & Pomeroy 2023, https://research-groups.usask.ca/hydrology/documents/pubs/papers/staines_pomeroy_2023.pdf ; https://tc.copernicus.org/articles/15/2187/2021/
- Profondeur et densité de la neige : https://news.ucar.edu/977/snow-depth-and-density-whats-foot-snow

## Traduction en règles (`PlanetSnow`, `PlanetWetness.cpp`, `snow.hlsl`)
Stades à 0,02 / 0,25 / 0,55 / 0,85 de couverture ; part tenue = couverture x inclinaison (dessus 1, pente raide moins, mur seulement au-delà de 0,85, dessous 0) x (1 - abri) ; seuil bruité (grain fin puis plaques) ; épaisseur 30 cm x couverture au cube ; détails du sol estompés sous la neige épaisse.
