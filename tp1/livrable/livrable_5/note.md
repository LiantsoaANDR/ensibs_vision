# Livrable 5

Seuillage interactif de Lena. Le programme :
1. convertit Lena en niveaux de gris (on n'utilise que `rgb2grayw`, la conversion pondérée ITU-R BT.601 retenue comme la meilleure au Livrable 4) ;
2. affiche son histogramme dans une fenêtre dédiée (`draw_graph`) ;
3. affiche l'image binarisée par `get_threshold(seuil).normalize(0,255)`, dont le seuil suit **en temps réel** la position de la souris dans la fenêtre d'histogramme ;
4. affiche la valeur courante du seuil, à la fois dans une fenêtre texte séparée (jaune) et incrustée sur l'image binarisée (bleu).

Le mapping souris → seuil remappe l'abscisse `mouse_x()` (0..largeur de la fenêtre) linéairement sur 0..255, ce qui aligne naturellement la position horizontale dans l'histogramme avec le niveau de gris correspondant.

## Question 1 — Pourquoi une seconde fenêtre pour afficher le seuil ?

Parce que la fenêtre d'histogramme contient un **graphe fixe** dessiné une seule fois avec `draw_graph`. Si on voulait y superposer le texte du seuil (qui change à chaque frame), il faudrait, à chaque itération de la boucle : effacer l'image (`fill(0)`), **redessiner tout l'histogramme**, puis réécrire le texte — sinon le texte de la frame précédente resterait « collé » par-dessus le graphe. Redessiner le graphe complet à chaque mouvement de souris est inutilement coûteux et alourdit le code.

En dédiant une petite fenêtre au seul texte du seuil, on obtient une **séparation des responsabilités** propre : l'histogramme est un affichage statique (dessiné une fois, puis seulement interrogé pour la position souris), tandis que la fenêtre de seuil est un affichage dynamique qu'on efface/réécrit à chaque frame — mais comme elle ne contient qu'une ligne de texte, ce rafraîchissement est trivial et instantané. Chaque fenêtre fait une seule chose, ce qui rend la boucle plus simple et plus efficace.

## Question 2 — Quelles valeurs de seuil permettent de reconnaître Lena ?

> **Estimation calculée, à confirmer visuellement par l'utilisateur.** Je n'ai pas pu interagir avec le rendu (programme GUI bloquant). L'estimation ci-dessous s'appuie sur les statistiques de l'image grise et sur la proportion de pixels blancs par seuil, pas sur une observation directe du résultat binarisé.

Statistiques de l'image grise (`rgb2grayw`) : `mean ≈ 123.5`, `variance ≈ 2277`, `médiane ≈ 128`.

Proportion de pixels passant au blanc selon le seuil (calculée sur l'image) :

| seuil | % de blancs |
|---:|---:|
| 50  | 91.7 % |
| 70  | 81.8 % |
| 90  | 74.7 % |
| 110 | 62.2 % |
| 130 | 48.7 % |
| 150 | 32.0 % |
| 170 | 16.9 % |
| 190 | 9.7 % |
| 210 | 2.8 % |

Pour reconnaître Lena, il faut un bon **équilibre noir/blanc** : un seuil trop bas rend presque tout blanc (90 %+ de blancs, les formes disparaissent), un seuil trop haut rend presque tout noir (ne restent que les reflets les plus clairs). Les visages/formes restent identifiables tant que les deux classes gardent une masse significative (ni l'une ni l'autre proche de 0 ou 100 %).

**Estimation : probablement entre ~100 et ~160**, avec un optimum vraisemblable autour de la médiane **≈ 128** (≈ 49 % de blancs, équilibre quasi parfait), car c'est là que le contraste entre les zones claires (visage, épaule, plumes du chapeau) et sombres (fond, cheveux, ombre) sépare le mieux les structures de Lena. En dehors de cette plage, l'image bascule trop vite vers le tout-blanc (seuil < 90) ou le tout-noir (seuil > 180).

**À vérifier en bougeant soi-même la souris** : la plage exacte où « on reconnaît Lena » reste subjective et doit être confirmée à l'œil — mon estimation donne la zone de départ la plus prometteuse (autour de 110–150).
