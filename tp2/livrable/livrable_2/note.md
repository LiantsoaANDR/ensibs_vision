# Livrable 2 — Détection de présence d'une personne

## Méthode

Détection par **soustraction de fond** (background subtraction) :

1. **Capture du fond** : au démarrage, on ignore les ~30 premières frames (warm-up),
   puis on fige une image de référence de la scène vide, convertie en niveaux de
   gris. Le warm-up laisse à la webcam le temps de stabiliser son auto-exposition,
   sa balance des blancs et sa mise au point ; un fond figé trop tôt serait plus
   sombre/flou que les frames suivantes et provoquerait un faux « changement »
   global.
2. **Différence** : pour chaque frame, conversion en gris (`cvtColor` en
   `COLOR_BGR2GRAY` car OpenCV capture en BGR), puis `absdiff(frame, fond)`. On
   utilise la valeur absolue car les pixels sont des `unsigned char` (0-255) :
   une soustraction directe déborderait pour les écarts négatifs. `absdiff`
   capte un changement dans les deux sens (plus clair ou plus sombre).
3. **Seuillage** : `threshold` à 30 → masque binaire. En dessous de 30 on
   considère l'écart comme du bruit capteur / micro-variation de lumière.
4. **Localisation** : `boundingRect` sur le masque donne la boîte englobant toute
   la zone de changement ; `moments` donne l'aire (`m00`) et le centroïde
   (`cx = m10/m00`, `cy = m01/m00`). La division par `m00` est protégée : si
   `m00` vaut ~0 (scène vide, aucun mouvement), diviser produirait un NaN / un
   plantage, donc on affiche « aucune presence » à la place.
5. **Incrustation** : rectangle vert + point central + coordonnées du centre
   (`putText`) sur le flux original couleur. Deux fenêtres : flux annoté et
   masque binaire.

Le temps de traitement par frame est mesuré avec `TickMeter` et affiché.

## Conditions expérimentales et niveau de difficulté

Cette approche est simple et rapide mais fragile. Elle suppose :

- **Caméra fixe** : tout déplacement de la caméra invalide le fond de référence
  (toute l'image devient « changement »).
- **Fond statique** : un objet déplacé dans le décor reste détecté comme présence
  tant que le fond n'est pas recapturé.
- **Sensibilité à la luminosité** : un changement d'éclairage global (nuage,
  interrupteur) fausse la différence sur toute l'image.
- **Ombres** : l'ombre portée d'une personne est détectée comme du mouvement et
  élargit artificiellement la boîte.
- **Pas de reconnaissance** : la méthode détecte *du mouvement par rapport au
  fond*, pas *une personne*. N'importe quel objet qui bouge (porte, animal,
  rideau) est détecté de la même façon.

Difficulté : faible en conditions contrôlées (fond uni, bon éclairage, caméra
fixe), élevée en conditions réelles de vidéosurveillance (éclairage variable,
fond encombré).

## Méthode de comparaison qualitative / quantitative

Pour comparer objectivement différentes versions du code (seuil, warm-up,
filtrage) :

- **Quantitatif** : filmer une séquence de référence, annoter manuellement
  frame par frame la présence/absence réelle et, quand une personne est présente,
  sa position de centre « vérité terrain » pointée à la main. On calcule alors :
  le taux de frames correctement classées (présence détectée quand il y a
  présence), le taux de faux positifs/négatifs, et l'erreur moyenne en pixels
  entre le centroïde détecté et la position de référence.
- **Qualitatif** : observer sur quelques scénarios types (personne immobile,
  personne qui traverse, changement de lumière) si la boîte suit correctement la
  personne et si des faux positifs apparaissent.

## Limite de test (données fournies)

**Aucune vidéo de caméra de surveillance n'était fournie** dans le dossier du TP.
Les traitements ont donc été testés avec la **webcam locale** (accessible sous
WSL via usbipd-win, flux forcé en MJPEG pour éviter la corruption de trames via
le pont USB/IP). La compilation des 4 cibles est propre ; la détection elle-même
doit être validée par l'utilisateur avec la webcam attachée.
