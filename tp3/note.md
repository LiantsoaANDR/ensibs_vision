# TP3 — Encadrer les cellules dans une image

## Sujet
Aucun énoncé fourni : sujet libre défini avec l'utilisateur. Objectif :
détecter chaque cellule visible dans une image de microscopie et l'encadrer
d'une boîte englobante, par analogie avec la détection de personnes du TP2
(soustraction de fond + `findContours`), mais sur une image statique unique
et sans référence de fond (pas de vidéo ici, une seule image).

## Image utilisée
`img/image_cellule.jpg` (fournie par l'utilisateur) : coupe de cellules
végétales, parois cellulaires visibles comme un maillage de traits clairs,
cytoplasme gris moucheté à l'intérieur de chaque cellule, noyaux comme
disques sombres circulaires. Contient aussi un bandeau noir en bas de
l'image (légende/texte d'agence photo), qui n'est pas du tissu.

## Approche retenue et pourquoi (essais successifs)

1. **Exclusion du bandeau noir** : repérage en remontant depuis la dernière
   ligne de l'image tant que sa luminosité moyenne reste `< 100`. Premier
   essai à un seuil de `15` : échouait, car le bandeau contient aussi du
   texte blanc dont certaines lignes ont une moyenne intermédiaire
   (~15-30), ce qui arrêtait la détection prématurément en laissant une
   bonne partie du bandeau dans la zone traitée.

2. **Segmentation des parois** : deux approches essayées avant la version
   retenue :
   - *Seuillage d'Otsu global* : échec total — les parois et le cytoplasme
     ont des niveaux de gris trop proches globalement (la variation vient
     surtout de l'éclairage local), tout le tissu finit dans une seule classe
     et seul le bandeau (hors tissu) ressort comme un blob "cellule".
   - *Seuillage adaptatif local* (`adaptiveThreshold`) sur image peu flouée :
     trop bruité — capte la texture fine du cytoplasme en plus des parois,
     résultat en un masque constellé de petits points sans structure
     exploitable.
   - **Retenu** : flou gaussien fort (`GaussianBlur` 15×15) pour lisser le
     grain du cytoplasme (haute fréquence) sans effacer les parois (basse
     fréquence, continues) — puis `Canny(20,60)` pour détecter les
     transitions nettes (les parois) indépendamment du niveau de gris absolu.
   - Pour fermer les petits trous du tracé de Canny, une fermeture
     morphologique agressive (`MORPH_CLOSE`, noyau 9×9, 3 itérations) a été
     essayée : résultat pire, elle fusionnait des amas de bruit disjoints en
     gros blobs parasites et détruisait les frontières utiles. Retenu à la
     place : une **simple dilatation légère** (noyau elliptique 5×5, 2
     itérations), suffisante pour relier les tracés de parois proches sans
     créer de fusions indésirables.

3. **Étiquetage en composantes connexes** sur le masque inversé (intérieur de
   cellule = blob connecté) : **implémenté à la main par inondation (BFS)**
   plutôt qu'avec `cv::findContours`, en s'inspirant d'un code camarade de
   promo (`vision_code_a_inspirer.cpp`, base CImg) qui construit ses objets
   ainsi — parcours pixel par pixel, dès qu'un pixel du masque n'est pas
   encore étiqueté on inonde tout son groupe connecté (8-connexité) avec une
   file, en cumulant aire, boîte englobante et centre de gravité au passage.
   Le code du camarade utilisait en plus un seuillage d'Otsu global brut
   pour construire son masque : essayé tel quel sur cette image (voir plus
   bas), ça ne fonctionne pas pour délimiter des cellules — le prétraitement
   par parois (flou fort + Canny + dilatation, point 2 ci-dessus) a donc été
   conservé, seule l'étape d'étiquetage finale reprend son algorithme.
   Reprises aussi de son style d'annotation : point rouge au centre de
   gravité de chaque cellule, et croix magenta sur la plus petite cellule
   retenue (met en évidence l'objet limite pour juger si les bornes d'aire
   sont bien choisies).

### Essai du seuillage Otsu global brut (code camarade tel quel)
Le code source du camarade (seuillage d'Otsu sur l'image entière + inversion
automatique objet clair/sombre + étiquetage BFS, sans prétraitement parois)
a été testé directement sur `image_cellule.jpg` avant d'adapter l'approche :
résultat = **24 objets détectés, mais ce sont les noyaux sombres** (aires
~100-3400) **et le bandeau de légende** (aire 113511), pas les cellules. Le
seuillage global ne sépare pas parois/cytoplasme (niveaux de gris trop
proches sur l'ensemble de l'image) ; c'est pour cette raison précise que le
masque de parois (flou fort + Canny) a été gardé de la version précédente
plutôt que de repartir d'un seuillage global simple.

4. **Filtrage par aire** : bornes déterminées empiriquement en observant la
   distribution réelle des aires de contours sur cette image —
   `minArea = 6000`, `maxArea = 60000`. En dessous : fragments de bruit ou
   cellules coupées en bord d'image. Au-dessus : zones fusionnées (en
   particulier le coin en haut à gauche, hors tissu/flou, qui se confond
   avec la première rangée de cellules faute de paroi nette à cet endroit).

## Résultat obtenu
**9 cellules détectées** et encadrées sur l'image fournie (voir
`output/cellules_encadrees.jpg`). Globalement cohérent avec les cellules
visibles à l'œil, mais pas parfait :
- Quelques boîtes couvrent une cellule et demie (parois pas totalement
  fermées à cet endroit précis, ex. boîte n°9 en haut).
- Une zone (coin supérieur gauche, hors mise au point / hors tissu net) est
  exclue car elle dépasse `maxArea` : aucune paroi nette n'y est détectée,
  donc pas de cellule individualisée possible avec cette méthode.
- Les noyaux ne sont pas traités séparément (hors scope : le sujet demande
  les cellules, pas les noyaux).

## Limites connues
- Paramètres (flou, seuils Canny, bornes d'aire) réglés empiriquement pour
  **cette image précise** — pas garantis de généraliser à une autre image de
  cellules sans retuning (contrairement à `detect_single`/`detect_multi` du
  TP2 qui utilisent un fond de référence dynamique, ici il n'y a pas de
  "vérité terrain" fond/forme, uniquement de la texture statique).
- Pas de séparation individuelle quand deux cellules partagent une paroi mal
  détectée (sous-segmentation, cellules fusionnées en une boîte).
- Pas de détection des noyaux (hors scope du sujet tel que formulé).

## Vérification
Vérifiable directement (image statique, pas de GUI bloquante, pas de
matériel) : script compilé et exécuté par l'agent, résultat
`output/cellules_encadrees.jpg` inspecté visuellement avant livraison —
9 cellules correctement encadrées dans l'ensemble, limites ci-dessus
documentées plutôt que masquées.
