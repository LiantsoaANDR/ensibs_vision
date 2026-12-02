#include <iostream>
#include "CImg.h"
using namespace cimg_library;
using namespace std;

int main(int argc,char **argv) {
    // Read image filename from the command line (or set it to "lena.jpg" if option '-i' is not provided)
    const char* file_i = cimg_option("-i","/home/liantsoa/ensibs_vision/tp1/img/lena.jpg","Input image");
    // Load an image
    CImg<unsigned char> image = CImg<>(file_i);
    unsigned char purple[] = {255,0,255};// Define a purple color
    image.draw_text(10,10,"Hello World",purple);//Write text on image

    cout << "bruitage" << endl;
    // get_noise (vs noise) renvoie une COPIE bruitee sans toucher l'originale :
    // on garde ainsi une image_noised de reference unique. Type 2 = sel & poivre.
    CImg<unsigned char> image_noised = image.get_noise(10,2);
    // variance = contraste global de l'image ; variance_noise = estimation du
    // seul bruit residuel -> c'est cette 2e metrique qui mesure l'efficacite du filtre
    cout << "variance noisee = " << image_noised.variance(0) << endl;
    cout << "variance_noise noisee = " << image_noised.variance_noise(0) << endl;
    cout << endl;

    // Les 3 filtres partent TOUS de la meme image_noised (copie) : comparaison
    // a bruit strictement egal, seul le filtre change -> comparaison equitable.
    CImg<unsigned char> img_median = image_noised;
    img_median.blur_median(5,0);// mediane 5x5 : efface les pixels impulsionnels
    cout << "variance blur_median = " << img_median.variance(0) << endl;
    cout << "variance_noise blur_median = " << img_median.variance_noise(0) << endl;
    cout << endl;

    CImg<unsigned char> img_box = image_noised;
    // blur_box(5) : moyenne sur fenetre 5x5 (meme taille que la mediane pour
    // comparer a parametre egal) ; la moyenne dilue le bruit mais floute aussi les bords
    img_box.blur_box(5);
    cout << "variance blur_box = " << img_box.variance(0) << endl;
    cout << "variance_noise blur_box = " << img_box.variance_noise(0) << endl;
    cout << endl;

    CImg<unsigned char> img_aniso = image_noised;
    // blur_anisotropic(100) : diffusion qui lisse en PRESERVANT les contours.
    // Son parametre (100) est une force de diffusion, pas une taille de fenetre,
    // donc non directement comparable a 5 ; pense pour le bruit gaussien, il est
    // peu efficace sur le sel & poivre (il prend les points isoles pour des contours)
    img_aniso.blur_anisotropic(100);
    cout << "variance blur_anisotropic = " << img_aniso.variance(0) << endl;
    cout << "variance_noise blur_anisotropic = " << img_aniso.variance_noise(0) << endl;   
    cout << endl;

    CImgDisplay disp(image,"OG");
    CImgDisplay disp_noised(image_noised,"noised");
    CImgDisplay disp_median(img_median,"blur_median");
    CImgDisplay disp_box(img_box,"blur_box");
    CImgDisplay disp_aniso(img_aniso,"blur_anisotropic");


    cin.get();

    return 0;
}
