#include <iostream>
#include <sstream>
#include <vector>
#include <cstdlib>
#include <opencv2/opencv.hpp>
using namespace std;
using namespace cv;

// Sujet libre : "encadrer les cellules" dans une image de microscopie
// (coupe de cellules vegetales, parois claires formant un maillage,
// cytoplasme mouchete, noyaux sombres). Pas d'enonce fourni : approche
// definie avec l'utilisateur -> segmentation par parois + contours.
int main(int argc, char** argv)
{
    string path = (argc > 1) ? argv[1] : "img/image_cellule.jpg";
    Mat img = imread(path, IMREAD_COLOR);
    if (img.empty())
    {
        cout << "Impossible de charger l'image : " << path << endl;
        return -1;
    }

    Mat gray;
    cvtColor(img, gray, COLOR_BGR2GRAY);

    //Le bandeau noir (legende/watermark) en bas de l'image n'est pas du
    //tissu : on le detecte en remontant depuis le bas tant que la luminosite
    //moyenne de la ligne reste tres faible, et on l'exclut du traitement
    //(sinon il forme un blob de la bonne taille et est pris pour une cellule).
    //Seuil 100 (pas 15) : le bandeau contient aussi du texte blanc, dont les
    //lignes ont une moyenne intermediaire (~15-30) bien en dessous de la
    //luminosite du tissu (~180+) mais au-dessus d'un seuil trop strict, ce
    //qui arretait la detection prematurement sur la premiere ligne de texte.
    int validRows = gray.rows;
    while (validRows > 0 && mean(gray.row(validRows - 1))[0] < 100.0)
        validRows--;
    Mat roi = gray(Rect(0, 0, gray.cols, validRows));

    //Flou gaussien fort (15x15) : la texture mouchetee du cytoplasme a une
    //frequence spatiale plus haute que les parois (larges et continues). Un
    //flou leger (essaye d'abord, 5x5) ne l'attenue pas assez : un seuillage
    //(global ou adaptatif) dessus restait domine par le bruit de texture
    //plutot que par le reseau de parois. Un flou fort lisse le grain tout en
    //preservant les parois, bien plus larges.
    Mat blurred;
    GaussianBlur(roi, blurred, Size(15, 15), 0);

    //Detection de contours (Canny) plutot qu'un seuillage : apres le flou
    //fort, les parois sont les transitions de luminosite nettes qui
    //subsistent ; Canny les capte directement sans etre sensible au niveau
    //de gris absolu (qui varie d'une zone a l'autre de l'image).
    Mat edges;
    Canny(blurred, edges, 20, 60);

    //Dilatation : comble les petites discontinuites du contour de chaque
    //cellule (sinon le trou laisse fuir l'interieur vers la cellule voisine
    //et findContours ne les separe plus). Une fermeture morphologique
    //(dilate+erode) plus agressive a ete essayee mais fusionnait des zones de
    //bruit disjointes en gros blobs parasites ; une simple dilatation legere
    //s'est averee suffisante ici et plus sure.
    Mat kernel = getStructuringElement(MORPH_ELLIPSE, Size(5, 5));
    Mat dilated;
    dilate(edges, dilated, kernel, Point(-1, -1), 2);

    //Inversion : l'interieur de chaque cellule (zone non bordee par un trait
    //de contour) devient un blob connecte exploitable par findContours.
    Mat cellBlobs;
    bitwise_not(dilated, cellBlobs);

    vector< vector<Point> > contours;
    findContours(cellBlobs, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

    //Bornes d'aire determinees empiriquement sur cette image (voir note.md) :
    //en dessous de minArea, ce sont des fragments de bruit ou des eclats de
    //cellule coupes en bord d'image ; au-dessus de maxArea, ce sont des zones
    //fusionnees (fond hors tissu en haut a gauche, parois non detectees) qui
    //regroupent plusieurs cellules en un seul blob.
    const double minArea = 6000.0;
    const double maxArea = 60000.0;

    Mat annotated = img.clone();
    int count = 0;
    for (size_t i = 0; i < contours.size(); i++)
    {
        double area = contourArea(contours[i]);
        if (area < minArea || area > maxArea)
            continue;

        count++;
        Rect r = boundingRect(contours[i]);
        rectangle(annotated, r, Scalar(0, 255, 0), 2);

        ostringstream label;
        label << count;
        putText(annotated, label.str(), Point(r.x, max(r.y - 5, 15)),
                FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0, 0, 255), 2);
    }

    ostringstream header;
    header << "cellules detectees: " << count;
    putText(annotated, header.str(), Point(10, 30), FONT_HERSHEY_SIMPLEX,
            0.8, Scalar(255, 0, 0), 2);

    cout << "Cellules detectees : " << count << endl;

    string outPath = "output/cellules_encadrees.jpg";
    imwrite(outPath, annotated);
    cout << "Image annotee enregistree dans " << outPath << endl;

    //Pas de DISPLAY (ex. execution headless) : on s'arrete apres l'ecriture
    //du fichier plutot que de planter sur un imshow sans serveur X.
    if (getenv("DISPLAY") != nullptr)
    {
        imshow("cellules encadrees", annotated);
        imshow("masque", cellBlobs);
        waitKey(0);
    }

    return 0;
}
