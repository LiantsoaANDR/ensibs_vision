#include <stdio.h>
#include <opencv2/opencv.hpp>
using namespace cv;

// Programme minimal de test : charge une image depuis un chemin et l'affiche.
// Sert à valider que la chaîne OpenCV (build + liens + affichage) fonctionne.
int main(int argc, char** argv )
{
// On exige exactement un argument (le chemin de l'image) ; sinon on sort
// avec un message d'usage pour éviter de lire un argv inexistant.
if ( argc != 2 )
{
    printf("usage: DisplayImage.out <Image_Path>\n");
    return -1;
}
    Mat image;
    // Le 2e argument (1) force une lecture en couleur (BGR, 3 canaux).
    image = imread( argv[1], 1 );
    /* Contrôle volontairement laissé en commentaire : en l'activant on
       détecterait un chemin invalide / une image illisible avant d'essayer
       de l'afficher (imshow sur une Mat vide ne montre rien d'utile).
    if ( !image.data )
    {
    printf("No image data \n");
    return -1;
    }
    */
    // WINDOW_AUTOSIZE : la fenêtre s'adapte à la taille de l'image (pas de
    // redimensionnement, l'image est montrée à l'échelle 1:1).
    namedWindow("Display Image", WINDOW_AUTOSIZE );
    imshow("Display Image", image);
    //waitKey(0); // sans attente, la fenêtre se ferme immédiatement : à
    //            // décommenter pour laisser l'image affichée jusqu'à une touche.
    return 0;
}
