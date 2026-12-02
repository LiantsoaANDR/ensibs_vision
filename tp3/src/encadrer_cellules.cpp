#include <iostream>
#include <sstream>
#include <vector>
#include <queue>
#include <cstdlib>
#include <opencv2/opencv.hpp>
using namespace std;
using namespace cv;

// Sujet libre : "encadrer les cellules" dans une image de microscopie
// (coupe de cellules vegetales, parois claires formant un maillage,
// cytoplasme mouchete, noyaux sombres). Pas d'enonce fourni : approche
// definie avec l'utilisateur -> segmentation par parois + etiquetage en
// composantes connexes.
//
// L'etiquetage ci-dessous (BFS/inondation a la main, voir labelConnectedComponents)
// s'inspire directement d'un code camarade de promo (vision_code_a_inspirer.cpp,
// base CImg) qui construit ses objets par parcours en largeur plutot que
// d'appeler une fonction toute faite comme cv::findContours. Modification
// apportee par rapport a l'original : son seuillage global (Otsu brut sur
// toute l'image) detecte bien des objets en general, mais sur CETTE image
// precise il isole les noyaux sombres (et le bandeau de legende), pas les
// cellules elles-memes (parois+cytoplasme ont des niveaux de gris trop
// proches globalement). Le pretraitement (bandeau exclu, flou fort, Canny,
// dilatation) a donc ete conserve de la version precedente -- c'est lui qui
// fait ressortir le reseau de parois -- et seule l'etape d'etiquetage finale
// reprend l'algorithme du camarade (BFS + aire + centre de gravite + boite
// englobante + reperage du plus petit objet).
struct Objet
{
    int xmin, ymin, xmax, ymax;
    int aire;
    double cx, cy;
};

// Etiquetage en composantes connexes par inondation (BFS), 8-connexite.
// Repris du code camarade : on part d'un pixel non etiquete du masque, on
// inonde tout son groupe de pixels connectes en mesurant au passage boite
// englobante, aire et centre de gravite, puis on recommence sur le pixel
// non etiquete suivant.
static vector<Objet> labelConnectedComponents(const Mat& mask)
{
    Mat label = Mat::zeros(mask.size(), CV_32S);
    vector<Objet> objets;

    for (int y = 0; y < mask.rows; y++)
    {
        for (int x = 0; x < mask.cols; x++)
        {
            if (mask.at<uchar>(y, x) == 0 || label.at<int>(y, x) != 0)
                continue;

            int xmin = x, xmax = x, ymin = y, ymax = y, aire = 0;
            long sx = 0, sy = 0;

            queue<Point> file;
            file.push(Point(x, y));
            label.at<int>(y, x) = 1;

            while (!file.empty())
            {
                Point p = file.front();
                file.pop();

                aire++;
                sx += p.x;
                sy += p.y;
                xmin = min(xmin, p.x); xmax = max(xmax, p.x);
                ymin = min(ymin, p.y); ymax = max(ymax, p.y);

                for (int dy = -1; dy <= 1; dy++)
                {
                    for (int dx = -1; dx <= 1; dx++)
                    {
                        int nx = p.x + dx, ny = p.y + dy;
                        if (nx < 0 || ny < 0 || nx >= mask.cols || ny >= mask.rows)
                            continue;
                        if (mask.at<uchar>(ny, nx) != 0 && label.at<int>(ny, nx) == 0)
                        {
                            label.at<int>(ny, nx) = 1;
                            file.push(Point(nx, ny));
                        }
                    }
                }
            }

            Objet o;
            o.xmin = xmin; o.ymin = ymin; o.xmax = xmax; o.ymax = ymax;
            o.aire = aire;
            o.cx = (double)sx / aire;
            o.cy = (double)sy / aire;
            objets.push_back(o);
        }
    }
    return objets;
}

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

    //Detection de contours (Canny) plutot qu'un seuillage global (Otsu) : la
    //luminosite absolue des parois varie d'une zone a l'autre de l'image, un
    //seuil global unique (essaye d'abord, comme dans le code camarade) ne
    //separe pas parois/cytoplasme mais nuclei/fond. Canny capte les
    //transitions nettes quel que soit le niveau de gris local.
    Mat edges;
    Canny(blurred, edges, 20, 60);

    //Dilatation : comble les petites discontinuites du contour de chaque
    //cellule (sinon le trou laisse fuir l'interieur vers la cellule voisine
    //et l'etiquetage ne les separe plus). Une fermeture morphologique
    //(dilate+erode) plus agressive a ete essayee mais fusionnait des zones de
    //bruit disjointes en gros blobs parasites ; une simple dilatation legere
    //s'est averee suffisante ici et plus sure.
    Mat kernel = getStructuringElement(MORPH_ELLIPSE, Size(5, 5));
    Mat dilated;
    dilate(edges, dilated, kernel, Point(-1, -1), 2);

    //Inversion : l'interieur de chaque cellule (zone non bordee par un trait
    //de contour) devient un blob connecte exploitable par l'etiquetage.
    Mat cellBlobs;
    bitwise_not(dilated, cellBlobs);

    vector<Objet> composantes = labelConnectedComponents(cellBlobs);

    //Bornes d'aire determinees empiriquement sur cette image (voir note.md) :
    //en dessous de minArea, ce sont des fragments de bruit ou des eclats de
    //cellule coupes en bord d'image ; au-dessus de maxArea, ce sont des zones
    //fusionnees (fond hors tissu en haut a gauche, parois non detectees) qui
    //regroupent plusieurs cellules en un seul blob.
    const int minArea = 6000;
    const int maxArea = 60000;

    vector<Objet> cellules;
    for (size_t i = 0; i < composantes.size(); i++)
        if (composantes[i].aire >= minArea && composantes[i].aire <= maxArea)
            cellules.push_back(composantes[i]);

    Mat annotated = img.clone();

    for (size_t i = 0; i < cellules.size(); i++)
    {
        const Objet& o = cellules[i];
        Rect r(o.xmin, o.ymin, o.xmax - o.xmin + 1, o.ymax - o.ymin + 1);
        rectangle(annotated, r, Scalar(0, 255, 0), 2);
        circle(annotated, Point((int)o.cx, (int)o.cy), 4, Scalar(0, 0, 255), -1);

        ostringstream label;
        label << (i + 1);
        putText(annotated, label.str(), Point(r.x, max(r.y - 5, 15)),
                FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0, 0, 255), 2);

        cout << "cellule " << (i + 1) << " : aire=" << o.aire
             << " centre=(" << (int)o.cx << "," << (int)o.cy << ")"
             << " boite=[" << o.xmin << "," << o.ymin << "]->["
             << o.xmax << "," << o.ymax << "]" << endl;
    }

    //Croix magenta sur la plus petite cellule retenue (repris du code
    //camarade : met en evidence l'objet limite, utile pour juger si les
    //bornes d'aire sont bien choisies).
    if (!cellules.empty())
    {
        size_t iMin = 0;
        for (size_t i = 1; i < cellules.size(); i++)
            if (cellules[i].aire < cellules[iMin].aire)
                iMin = i;

        const Objet& o = cellules[iMin];
        line(annotated, Point(o.xmin, o.ymin), Point(o.xmax, o.ymax), Scalar(255, 0, 255), 2);
        line(annotated, Point(o.xmax, o.ymin), Point(o.xmin, o.ymax), Scalar(255, 0, 255), 2);
        cout << "Plus petite cellule retenue : n." << (iMin + 1)
             << " (aire=" << o.aire << ")" << endl;
    }

    ostringstream header;
    header << "cellules detectees: " << cellules.size();
    putText(annotated, header.str(), Point(10, 30), FONT_HERSHEY_SIMPLEX,
            0.8, Scalar(255, 0, 0), 2);

    cout << "Cellules detectees : " << cellules.size() << endl;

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
