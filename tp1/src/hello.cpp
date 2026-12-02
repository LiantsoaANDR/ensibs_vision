#include <iostream>
#include "CImg.h"
using namespace cimg_library;
using namespace std;

//================================================
// Prototypes des fonctions de conversion RGB -> niveaux de gris

// rgb2gray : moyenne arithmetique (0.33R + 0.33G + 0.33B)
CImg<unsigned char> rgb2gray(CImg<unsigned char>);

// rgb2grayw : moyenne ponderee ITU-R BT.601 (0.299R + 0.587G + 0.114B)
CImg<unsigned char> rgb2grayw(CImg<unsigned char>);

//================================================
// Fonctions

//*******************************************************************
// rgb2gray : conversion par moyenne arithmetique simple des 3 canaux.
// Traite R, G et B a egalite : simple mais ne colle pas a la perception
// humaine (rendu un peu plat). Conservee ici pour reference / comparaison.
CImg<unsigned char> rgb2gray(CImg<unsigned char> prem)
{
    CImg<unsigned char> gray(prem.width(), prem.height(), 1, 1, 0);
    cimg_forXY(prem,x,y) {
        int R = (int)prem(x,y,0,0);
        int G = (int)prem(x,y,0,1);
        int B = (int)prem(x,y,0,2);
        // Pas de ponderation perceptuelle : les 3 canaux pesent pareil
        int grayValue = (int)(0.33*R + 0.33*G + 0.33*B);
        gray(x,y,0,0) = grayValue;
    }
    return gray;
}
//*******************************************************************

//********************************************************************
// rgb2grayw : conversion par moyenne ponderee (luma ITU-R BT.601).
// Les coefficients 0.299/0.587/0.114 suivent la sensibilite de l'oeil
// humain, bien plus sensible au vert qu'au rouge et au bleu. C'est la
// conversion retenue comme "meilleure" au livrable 4 (plus de contraste,
// rendu plus fidele a ce qu'on percoit) : c'est donc elle qu'on utilise
// comme image grise de reference pour tout le livrable 5.
CImg<unsigned char> rgb2grayw(CImg<unsigned char> prem)
{
    CImg<unsigned char> gray(prem.width(), prem.height(), 1, 1, 0);
    cimg_forXY(prem,x,y) {
        int R = (int)prem(x,y,0,0);
        int G = (int)prem(x,y,0,1);
        int B = (int)prem(x,y,0,2);
        // Le vert domine car l'oeil y est le plus sensible
        int grayValue = (int)(0.299*R + 0.587*G + 0.114*B);
        gray(x,y,0,0) = grayValue;
    }
    return gray;
}
//********************************************************************

int main(int argc,char **argv) {
    // Chemin de l'image (surchargeable par l'option -i en ligne de commande)
    const char* file_i = cimg_option("-i","/home/liantsoa/ensibs_vision/tp1/img/lena.jpg","Input image");
    // Chargement de l'image couleur
    CImg<unsigned char> image = CImg<>(file_i);

    // --- 1) Image en niveaux de gris ---
    // On n'utilise QUE rgb2grayw : d'apres le livrable 4 c'est la meilleure
    // conversion (ponderation perceptuelle, meilleur contraste).
    CImg<unsigned char> grayimg = rgb2grayw(image);

    // Fenetre 1 : affichage de l'image grise de reference
    CImgDisplay disp(grayimg,"lena - niveaux de gris");

    // --- 2) Histogramme de l'image grise ---
    // visu est l'image (500x400 RGB) dans laquelle on DESSINE le graphe.
    CImg<unsigned char> visu(500,400,1,3,0);
    // Fenetre 2 : c'est AUSSI cette fenetre qui capte la souris pour le seuil
    CImgDisplay draw_disp(visu,"histogramme");
    const unsigned char red[]    = { 255,0,0 };
    const unsigned char yellow[] = { 255,255,0 };
    const unsigned char blue[]   = { 0,0,255 };
    // get_histogram(256) renvoie des effectifs bruts (parfois >> 255) ; il faut
    // les normaliser sur 0..255 pour qu'ils tiennent dans la hauteur de visu
    // avant de les passer a draw_graph. On dessine le graphe une seule fois
    // (il est fixe) : la fenetre histogramme ne sera plus redessinee ensuite.
    visu.fill(0).draw_graph(grayimg.get_histogram(256).normalize(0,255),red,1,3,0,255,0).display(draw_disp);

    // --- 3) Image binarisee (seuillage) ---
    CImg<unsigned char> res;
    int seuil = 128; // seuil initial (milieu de la dynamique)
    // get_threshold renvoie une image 0/1 ; normalize(0,255) la ramene en 0/255
    // (noir/blanc) pour un affichage lisible
    res = grayimg.get_threshold(seuil).normalize(0,255);
    // Fenetre 3 : l'image binarisee
    CImgDisplay dispr(res,"binarized");

    // Fenetre 4 : fenetre DEDIEE a l'affichage texte de la valeur du seuil.
    // On la separe de la fenetre histogramme pour ne pas avoir a redessiner
    // le graphe (couteux) a chaque changement de seuil (cf. note.md Q1).
    CImg<unsigned char> visu2(500,60,1,3,0);
    CImgDisplay draw_disp2(visu2,"seuil");

    // --- Boucle interactive ---
    // Tant que les fenetres sont ouvertes et qu'on n'appuie pas sur Q ou ESC.
    while (!disp.is_closed() && !draw_disp.is_closed()
           && !draw_disp.is_keyQ() && !draw_disp.is_keyESC())
    {
        // Fenetre 4 : on efface puis on ecrit juste le texte du seuil courant.
        // Peu couteux car il n'y a rien d'autre a redessiner.
        visu2.fill(0).draw_text(50,5,"seuil = %i",yellow,0,1,24,seuil).display(draw_disp2);

        // Recalcul de l'image binarisee avec le seuil courant, et on y incruste
        // aussi la valeur du seuil (comme demande par le squelette du sujet).
        res = grayimg.get_threshold(seuil).normalize(0,255)
                     .draw_text(50,5,"seuil = %i",blue,0,1,24,seuil);
        dispr.display(res).set_title("binarized");

        // Lecture de la position souris DANS la fenetre histogramme :
        // l'abscisse (0..largeur) est remappee lineairement sur 0..255.
        if (draw_disp.button() && draw_disp.mouse_x()>=0)
            seuil = ((draw_disp.mouse_x() * 255) / visu.width());

        // Petite pause pour ne pas saturer le CPU et laisser les events arriver
        draw_disp.wait(20);
    }

    return 0;
}
