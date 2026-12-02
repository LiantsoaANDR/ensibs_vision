#include <iostream>
#include "CImg.h"
using namespace cimg_library;

int main(int argc,char **argv) {
    // Read image filename from the command line (or set it to "lena.jpg" if option '-i' is not provided)
    const char* file_i = cimg_option("-i","/home/liantsoa/ensibs_vision/tp1/img/lena.jpg","Input image");
    // Load an image
    CImg<unsigned char> image = CImg<>(file_i);
    // Magenta (R=255,G=0,B=255) : couleur vive absente de l'image, donc bien
    // lisible par-dessus les tons chair/bruns de Lena
    unsigned char purple[] = {255,0,255};
    // draw_text ecrit DANS les pixels de l'image (modification en place),
    // elle ne se contente pas d'un calque d'affichage
    image.draw_text(10,10,"Hello World",purple);
    // display bloque jusqu'a fermeture de la fenetre : c'est ce qui maintient
    // le programme en vie pour qu'on voie le resultat
    image.display("lena");
    return 0;
}
