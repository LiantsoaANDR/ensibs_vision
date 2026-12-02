# TP3 (CImg) — Encadrer les cellules dans une image

## Sujet
Même sujet libre que `../tp3/` (version OpenCV) : détecter et encadrer
chaque cellule visible dans `image_cellule.jpg`. Cette version utilise
**CImg** au lieu d'OpenCV, en partant directement de
`vision_code_a_inspirer.cpp` fourni par l'utilisateur (code d'un camarade de
promo).

## Ce qui est repris tel quel de `vision_code_a_inspirer.cpp`
- Conversion en niveaux de gris par la même formule BT.601.
- **Étiquetage en composantes connexes par inondation (BFS)**, pixel par
  pixel, 8-connexité, avec accumulation de l'aire, de la boîte englobante et
  du centre de gravité pendant l'inondation — code quasiment identique
  (mêmes noms de variables : `listeXmin`, `listeAire`, `listeCx`, etc.).
- Dessin : rectangle vert vide, point/cercle au centre de gravité, numéro en
  texte, titre global avec le nombre d'objets, et la **croix sur le plus
  petit objet retenu**.

## Ce qui a dû être modifié, et pourquoi

### 1. Le seuillage d'Otsu global ne fonctionne pas pour cette image
Le code original binarise avec un seuil d'Otsu unique sur toute l'image
(section 5 du fichier d'origine), avec inversion automatique objet
clair/sombre. **Testé tel quel sur `image_cellule.jpg`** (voir aussi
`../tp3/note.md`, même constat fait côté OpenCV) :
- Seuil Otsu trouvé : 108.
- **24 "objets" détectés, mais ce sont les noyaux sombres** (aires
  ~100-3400) **et le bandeau de légende** (aire 113511) — pas les cellules.
- Raison : parois (claires) et cytoplasme (gris moucheté) ont des niveaux de
  gris globalement trop proches ; seuls les noyaux (nettement plus sombres)
  et le bandeau (nettement plus clair/sombre selon la zone) se détachent
  d'un seuil global unique.

### 2. CImg n'a pas de Canny → implémenté à la main
Remplacement nécessaire : détecter les **parois** (transitions de
luminosité nettes, indépendamment du niveau de gris absolu qui varie d'une
zone à l'autre de l'image) plutôt qu'un seuil de niveau de gris. OpenCV a
`cv::Canny` tout fait (utilisé dans `../tp3/`) ; CImg n'a pas d'équivalent,
donc réimplémenté ici (fonction `canny()`) :
1. Gradient de Sobel (`get_gradient("xy", 2)`).
2. Suppression des non-maxima le long de la direction du gradient (évite un
   trait de contour épais de plusieurs pixels).
3. Seuillage double (bas=15, haut=45, sur l'échelle de magnitude du
   gradient de Sobel après flou — valeurs déterminées empiriquement en
   inspectant la distribution réelle : médiane ≈18, p90≈45, p99≈83) +
   hystérésis (un pixel faible n'est gardé que s'il est connecté à un pixel
   fort).

### 3. Essais qui n'ont PAS fonctionné avant la version retenue
- **Seuillage adaptatif local** sur l'image peu floutée : masque trop
  bruité (texture du cytoplasme captée comme des parois).
- **Gradient morphologique** (`dilate(3) - erode(3)`) + seuil d'Otsu sur ce
  gradient : seuil trouvé beaucoup trop bas (6/255), masque beaucoup trop
  perméable, quasiment aucune cellule isolée (0-2 selon essais).
- **Seuil par percentile sur la magnitude du gradient** (sans NMS ni
  hystérésis, sigma de flou 6 à 10, dilatation jusqu'à 19) : la totalité (ou
  presque) de l'intérieur du tissu reste connectée en un seul blob géant via
  le bord de l'image (aucune paroi au bord → fuite), `kept=0` dans presque
  tous les cas testés.
- Seul le Canny maison avec NMS + hystérésis + une **dilatation large
  (15)** pour fermer les discontinuités restantes a permis une séparation
  correcte (voir résultats ci-dessous).

## Résultat obtenu
**11 cellules détectées** (`output/cellules_encadrees.jpg`), aires de
6405 à 38396. Comparé à la version OpenCV (9 cellules, bornes d'aire
6000-60000 identiques) : le Canny maison est visiblement un peu plus
bruité que `cv::Canny` (moins de suppression fine), ce qui laisse quelques
discontinuités supplémentaires dans le réseau de parois détecté → une
dilatation plus forte (15 au lieu de 5 côté OpenCV) a été nécessaire pour
compenser, ce qui déforme légèrement certaines boîtes (quelques cellules
coupées en deux, ex. n°3/n°6, ou fusionnées partiellement).

## Limites connues
- Paramètres (flou, seuils de Canny, taille de dilatation, bornes d'aire)
  réglés empiriquement pour **cette image précise**, comme pour la version
  OpenCV.
- Résultat légèrement moins propre que la version OpenCV : le Canny maison
  est une implémentation simplifiée (pas de sous-échantillonnage gaussien
  multi-échelle, pas d'optimisations de `cv::Canny`).
- Pas de séparation individuelle des noyaux (hors scope, comme pour la
  version OpenCV).

## Vérification
Vérifiable directement (image statique, pas de GUI bloquante ni de
matériel) : script compilé et exécuté par l'agent, résultat
`output/cellules_encadrees.jpg` inspecté visuellement avant livraison.
