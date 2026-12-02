# TP3 — Encadrer les cellules dans une image (C++/OpenCV)

Sujet libre (pas d'énoncé fourni) : détecter et encadrer les cellules
visibles dans une image de microscopie, par analogie avec le style des
TP1/TP2 (CMake + OpenCV en C++).

## Image

`img/image_cellule.jpg` — coupe de cellules végétales (type épiderme
d'oignon), parois claires formant un maillage, cytoplasme gris moucheté,
noyaux visibles comme disques sombres. Contient un bandeau noir
(légende/watermark) en bas de l'image, exclu automatiquement du traitement.

## Compilation et exécution

Comme pour `tp1`/`tp2` (build in-source à la racine du dossier) :

```
cd tp3
cmake -DCMAKE_BUILD_TYPE=Release .
make
./bin/Release/encadrer_cellules            # utilise img/image_cellule.jpg par defaut
./bin/Release/encadrer_cellules autre.jpg  # ou un autre chemin d'image
```

Le résultat annoté est toujours écrit dans `output/cellules_encadrees.jpg`,
qu'un serveur d'affichage (WSLg) soit disponible ou non. S'il est disponible
(`$DISPLAY` défini), deux fenêtres s'ouvrent aussi (`cellules encadrees`,
`masque`), fermées en appuyant sur une touche.

## Approche

1. Repérer et exclure le bandeau noir du bas (analyse ligne par ligne).
2. Flou gaussien fort pour lisser le grain du cytoplasme sans effacer les
   parois (plus larges).
3. Détection de contours (Canny) + dilatation légère pour fermer les petites
   discontinuités du maillage de parois.
4. `findContours` sur l'image inversée : l'intérieur de chaque cellule
   devient un blob connecté.
5. Filtrage par aire (bornes empiriques) pour ne garder que des blobs de
   taille plausible pour une cellule.
6. Une boîte verte numérotée par cellule retenue + compteur total en
   overlay.

Voir `note.md` pour le détail des paramètres retenus et les limites connues.
