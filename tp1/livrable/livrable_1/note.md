# Livrable 1

Premier programme CImg : on charge `lena.jpg`, on y écrit "Hello World" en magenta avec `draw_text`, puis on affiche le résultat avec `display`.

- Le chemin de l'image est lu via `cimg_option("-i", ...)` : on peut donc surcharger l'image en ligne de commande (`-i autre.jpg`) sans recompiler, sinon Lena par défaut.
- `draw_text` modifie **directement les pixels** de l'image (ce n'est pas un simple calque d'affichage) : le texte fait désormais partie de l'image.
- Le magenta `{255,0,255}` est choisi parce qu'il est absent des tons chair/bruns de Lena, donc bien lisible.
- `display` ouvre une fenêtre **bloquante** : c'est elle qui garde le programme en vie le temps qu'on observe le résultat.

Observation : le texte apparaît en haut à gauche, bien visible par-dessus l'image. Prise en main réussie de la chaîne charger → dessiner → afficher.
