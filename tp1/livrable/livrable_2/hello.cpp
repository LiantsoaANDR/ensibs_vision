#include <iostream>
#include "CImg.h"
using namespace cimg_library;

int main(int argc,char **argv) {
    // Read image filename from the command line (or set it to "lena.jpg" if option '-i' is not provided)
    const char* file_i = cimg_option("-i","/home/liantsoa/ensibs_vision/tp1/img/lena.jpg","Input image");
    // Load an image
    CImg<unsigned char> image = CImg<>(file_i);
    unsigned char purple[] = {255,0,255};// couleur vive, lisible sur Lena
    image.draw_text(10,10,"Hello World",purple);//texte ecrit dans les pixels
    // noise(amplitude, type) : le type 2 = bruit "sel & poivre" (impulsionnel).
    // Il remplace des pixels isoles par des valeurs extremes (noir/blanc) au
    // lieu de perturber legerement tous les pixels comme un bruit gaussien.
    image.noise(10,2);
    image.display("lena");//on visualise l'image bruitee avant filtrage
    // blur_median remplace chaque pixel par la MEDIANE de son voisinage 5x5 :
    // la mediane ignore les valeurs aberrantes isolees, donc c'est le filtre
    // ideal contre le sel & poivre (il efface les points sans flouter les bords)
    image.blur_median(5,0);
    image.display("lena");//image debruitee : les points parasites ont disparu
    return 0;
}
