# Livrable 3 — Détection de présence de plusieurs personnes

## Méthode

Même base que le livrable 2 (**soustraction de fond** : warm-up, fond de
référence en gris, `absdiff` + `threshold` → masque binaire). La différence se
situe dans l'exploitation du masque.

## Différence avec le livrable 2

Le livrable 2 utilise un unique `boundingRect` sur tout le masque : il n'encadre
donc qu'**une seule** zone globale de changement, même si plusieurs personnes
sont présentes.

Le livrable 3 remplace cela par `findContours` :

- `findContours(masque, ..., RETR_EXTERNAL, CHAIN_APPROX_SIMPLE)` isole chaque
  **composante connexe** du masque — chaque zone de changement distincte devient
  un contour indépendant. `RETR_EXTERNAL` ne garde que les contours extérieurs
  (pas les trous internes).
- **Filtrage par aire** : chaque contour dont `contourArea` est inférieure à un
  seuil (1500 px ici) est ignoré. Ce filtre élimine les petits contours
  parasites (bruit capteur, ombres, variations de luminosité pixel à pixel) qui
  seraient autrement comptés comme autant de fausses « personnes ».
- Pour chaque contour retenu : une boîte englobante verte (`boundingRect(contour)`)
  sur le flux original.
- **Comptage** : le nombre de contours retenus est incrusté en haut de l'image
  (`personnes: N`).

Le reste (fond de référence, masque, double affichage, `TickMeter`, sortie ESC)
est identique au livrable 2.

## Limite évidente : personnes qui se touchent / se superposent

Puisque `findContours` sépare les zones par **connexité**, deux personnes qui se
touchent, se croisent ou se chevauchent dans le champ forment **un seul contour
connexe** → elles sont comptées comme **une seule** personne (sous-comptage).
Symétriquement, une seule personne partiellement masquée (par un meuble) peut se
scinder en deux contours → sur-comptage.

Fondamentalement, la soustraction de fond **ne distingue pas les individus** :
elle segmente des régions de mouvement, pas des personnes. Pour séparer des
personnes proches il faudrait une méthode dédiée (détecteur de personnes type
HOG/SVM, réseau de neurones, ou suivi multi-objets), hors du périmètre de ce TP.

## Conditions expérimentales et niveau de difficulté

Identiques au livrable 2 : **caméra fixe** obligatoire, **fond statique**,
sensibilité aux **changements de luminosité** et aux **ombres**, et aucune
reconnaissance sémantique (tout objet mobile est « détecté »). Le réglage le
plus sensible ici est le **seuil d'aire minimale** : trop bas, le bruit est
compté comme des personnes ; trop haut, une personne éloignée (petite dans
l'image) est ignorée.

## Méthode de comparaison qualitative / quantitative

- **Quantitatif** : sur une séquence filmée et annotée à la main (nombre réel de
  personnes par frame), comparer le nombre détecté au nombre réel → erreur de
  comptage moyenne, taux de frames au comptage exact, analyse des sous/sur-comptages.
  Faire varier le seuil d'aire et tracer l'erreur en fonction du seuil pour
  trouver le compromis.
- **Qualitatif** : scénarios types (deux personnes séparées, deux personnes qui
  se croisent, une personne + une ombre marquée) pour observer quand le comptage
  dérape.

## Limite de test (données fournies)

**Aucune vidéo de caméra de surveillance n'était fournie** dans le dossier du TP.
Tests réalisés avec la **webcam locale** (WSL via usbipd-win, flux MJPEG forcé).
La compilation des 4 cibles est propre ; la qualité du comptage multi-personnes
reste à valider par l'utilisateur avec la webcam attachée.
