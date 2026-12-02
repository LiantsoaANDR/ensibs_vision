# Livrable 2

On reprend le Livrable 1 (texte sur Lena), puis on **bruite** l'image et on la **débruite**.

- `noise(10, 2)` : le second argument `2` sélectionne un bruit **sel & poivre** (impulsionnel), pas gaussien. Il remplace des pixels isolés par des valeurs extrêmes (points noirs et blancs épars) au lieu de perturber légèrement tous les pixels. Visuellement on voit apparaître des grains blancs/noirs dispersés.
- `blur_median(5, 0)` : filtre médian sur une fenêtre 5x5. Chaque pixel est remplacé par la **médiane** de son voisinage. La médiane ignore par nature les valeurs aberrantes isolées, c'est donc exactement l'outil adapté au sel & poivre : il efface les points parasites tout en préservant les contours (contrairement à une moyenne qui les flouterait).

Observation : après `blur_median`, les points parasites ont quasiment disparu et l'image reste nette. Ce constat est cohérent avec le Livrable 3, où le filtre médian obtient le meilleur `variance_noise` (bruit résiduel) sur ce type de bruit.
