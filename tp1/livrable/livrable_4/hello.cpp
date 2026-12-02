#include <iostream>
#include "CImg.h"
using namespace cimg_library;
using namespace std;

// rgb2gray : niveau de gris = moyenne arithmetique simple des 3 canaux.
// Les coeffs 0.33 pesent R,G,B a egalite : aucune justification perceptuelle,
// rendu correct mais un peu plat (cf. comparaison des variances dans note.md)
CImg<unsigned char> rgb2gray(CImg<unsigned char> prem) {
    CImg<unsigned char> gray(prem.width(), prem.height(), 1, 1, 0);
    cimg_forXY(prem,x,y) {
        int R = (int)prem(x,y,0,0);
        int G = (int)prem(x,y,0,1);
        int B = (int)prem(x,y,0,2);
        int grayValue = (int)(0.33*R + 0.33*G + 0.33*B);
        gray(x,y,0,0) = grayValue;
    }
    return gray;
}

// rgb2grayw : combinaison ponderee ITU-R BT.601 (0.299R + 0.587G + 0.114B).
// Le vert pese le plus car l'oeil humain y est le plus sensible, le bleu le
// moins : c'est la formule du "luma" (TV/video), rendu plus fidele a la perception
CImg<unsigned char> rgb2grayw(CImg<unsigned char> prem) {
    CImg<unsigned char> gray(prem.width(), prem.height(), 1, 1, 0);
    cimg_forXY(prem,x,y) {
        int R = (int)prem(x,y,0,0);
        int G = (int)prem(x,y,0,1);
        int B = (int)prem(x,y,0,2);
        int grayValue = (int)(0.299*R + 0.587*G + 0.114*B);
        gray(x,y,0,0) = grayValue;
    }
    return gray;
}

int main(int argc,char **argv) {
    const char* file_i = cimg_option("-i","/home/liantsoa/ensibs_vision/tp1/img/lena.jpg","Input image");
    CImg<unsigned char> image = CImg<>(file_i);

    // Conversion en niveaux de gris avec les deux variantes
    CImg<unsigned char> gray_mean = rgb2gray(image);
    CImg<unsigned char> gray_weighted = rgb2grayw(image);

    // Affichage des deux images en niveaux de gris
    CImgDisplay disp_mean(gray_mean,"gris - moyenne arithmetique");
    CImgDisplay disp_weighted(gray_weighted,"gris - moyenne ponderee");

    // Histogrammes : on dessine le graphe dans une image visu dediee (500x400),
    // sans ecraser gray_mean/gray_weighted.
    const unsigned char red[] = { 255,0,0 };

    CImg<unsigned char> visu_mean(500,400,1,3,0);
    CImgDisplay disp_hist_mean(visu_mean,"histogramme - moyenne arithmetique");
    // normalize(0,255) est INDISPENSABLE : get_histogram renvoie des effectifs
    // bruts (souvent des milliers) qui depasseraient la hauteur de visu ; on les
    // ramene sur 0..255 pour que la courbe tienne dans l'image de visualisation
    visu_mean.fill(0).draw_graph(gray_mean.get_histogram(256).normalize(0,255),red,1,3,0,255,0).display(disp_hist_mean);

    CImg<unsigned char> visu_weighted(500,400,1,3,0);
    CImgDisplay disp_hist_weighted(visu_weighted,"histogramme - moyenne ponderee");
    visu_weighted.fill(0).draw_graph(gray_weighted.get_histogram(256).normalize(0,255),red,1,3,0,255,0).display(disp_hist_weighted);

    cin.get();

    return 0;
}
