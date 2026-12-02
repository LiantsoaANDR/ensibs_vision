# TP3 (version CImg) — Encadrer les cellules dans une image

Variante CImg du même sujet libre que `../tp3/` (version OpenCV) — même
image, même objectif, bibliothèque différente. Directement inspirée de
`vision_code_a_inspirer.cpp` (fourni par l'utilisateur) : seuillage +
étiquetage en composantes connexes par inondation (BFS), boîte englobante,
centre de gravité, texte, croix sur le plus petit objet.

## Image

`img/image_cellule.jpg` — même image que `../tp3/img/`.

## Compilation et exécution

```
cd tp3_cimg
cmake -DCMAKE_BUILD_TYPE=Release .
make
./bin/Release/encadrer_cellules            # utilise img/image_cellule.jpg par defaut
./bin/Release/encadrer_cellules autre.jpg  # ou un autre chemin d'image
```

Le résultat annoté est toujours écrit dans `output/cellules_encadrees.jpg`.
Si `$DISPLAY` est défini (WSLg ou session graphique Linux), une fenêtre
s'ouvre aussi.

## Différence avec `vision_code_a_inspirer.cpp`

Son seuillage d'Otsu global, testé tel quel sur cette image, détecte les
**noyaux** et le **bandeau de légende**, pas les cellules (parois et
cytoplasme ont des niveaux de gris trop proches sur l'ensemble de l'image).
Modification apportée : un filtre de Canny écrit à la main (CImg n'en
fournit pas) détecte le réseau de parois à la place du seuil global ; le
reste de l'algorithme (étiquetage BFS, boîtes, centroïdes, croix sur le plus
petit objet) est repris tel quel. Détail complet dans `note.md`.

## Comparaison avec la version OpenCV (`../tp3/`)

Les deux versions utilisent la même idée générale (détecter les parois,
inverser, étiqueter les régions connexes), mais :
- OpenCV fournit `Canny` et `findContours` tout faits ; CImg n'a ni l'un ni
  l'autre, donc les deux sont réimplémentés à la main ici.
- Résultat légèrement différent : ~9 cellules (OpenCV) contre ~11 (CImg) sur
  cette image, le Canny maison étant un peu plus bruité que celui d'OpenCV.
  Voir `note.md` pour le détail.
