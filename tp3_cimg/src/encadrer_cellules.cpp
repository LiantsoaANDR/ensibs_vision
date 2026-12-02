// ============================================================================
//  encadrer_cellules.cpp - encadrer les cellules d'une image de microscopie
//  avec CImg, directement inspire de vision_code_a_inspirer.cpp (seuillage +
//  etiquetage en composantes connexes par inondation/BFS).
//
//  Compilation : voir CMakeLists.txt (cmake . && make), ou directement :
//      g++ -std=c++17 -O2 src/encadrer_cellules.cpp -o encadrer_cellules -lX11 -lpthread
//  Execution   : ./bin/Release/encadrer_cellules [image.jpg]
// ============================================================================
//
// Pourquoi ce fichier n'est PAS un simple copier-coller de
// vision_code_a_inspirer.cpp : son seuillage d'Otsu global (sections 5/6 du
// fichier original) a ete teste tel quel sur image_cellule.jpg. Resultat :
// 24 "objets" mais ce sont les NOYAUX sombres et le bandeau de legende, pas
// les cellules - parois et cytoplasme ont des niveaux de gris trop proches
// sur l'ensemble de l'image pour qu'un seuil global les separe. La structure
// generale du code (gris -> binaire -> etiquetage BFS -> boites + centre de
// gravite + texte + croix sur le plus petit objet) est gardee a l'identique ;
// seule l'etape "binaire" change : au lieu d'un seuil global, on detecte les
// PAROIS (transitions nettes) avec un filtre de Canny ecrit a la main (CImg
// n'en fournit pas), puis on inverse pour que l'interieur de chaque cellule
// devienne l'objet a etiqueter.
#include "CImg.h"
#include <iostream>
#include <sstream>
#include <vector>
#include <queue>
#include <cmath>
#include <cstdlib>

using namespace cimg_library;
using namespace std;

// ============================================================================
// Canny fait maison (CImg ne fournit pas cette fonction) : gradient de Sobel
// (get_gradient, scheme=2), suppression des non-maxima le long de la
// direction du gradient, puis seuillage double + hysteresis (un pixel
// "faible" n'est garde que s'il est connecte a un pixel "fort").
// ============================================================================
CImg<unsigned char> canny(const CImg<float>& src, float seuilBas, float seuilHaut)
{
    CImgList<float> g = src.get_gradient("xy", 2); // 2 = noyaux de Sobel
    const CImg<float>& Gx = g(0);
    const CImg<float>& Gy = g(1);
    const int W = src.width(), H = src.height();

    CImg<float> magnitude(W, H, 1, 1, 0), direction(W, H, 1, 1, 0);
    cimg_forXY(magnitude, x, y)
    {
        float gx = Gx(x, y), gy = Gy(x, y);
        magnitude(x, y) = std::sqrt(gx * gx + gy * gy);
        float a = std::atan2(gy, gx) * 180.0f / (float)M_PI;
        if (a < 0) a += 180.0f;
        direction(x, y) = a;
    }

    // Suppression des non-maxima : un pixel n'est garde que s'il est un
    // maximum local de la magnitude le long de la direction du gradient
    // (sinon le trait de contour serait epais de plusieurs pixels).
    CImg<float> nonMax(W, H, 1, 1, 0);
    cimg_forXY(nonMax, x, y)
    {
        if (x == 0 || y == 0 || x == W - 1 || y == H - 1) continue;
        float a = direction(x, y), m = magnitude(x, y), m1, m2;
        if (a < 22.5f || a >= 157.5f)      { m1 = magnitude(x - 1, y);     m2 = magnitude(x + 1, y); }
        else if (a < 67.5f)                 { m1 = magnitude(x - 1, y + 1); m2 = magnitude(x + 1, y - 1); }
        else if (a < 112.5f)                { m1 = magnitude(x, y - 1);     m2 = magnitude(x, y + 1); }
        else                                 { m1 = magnitude(x - 1, y - 1); m2 = magnitude(x + 1, y + 1); }
        nonMax(x, y) = (m >= m1 && m >= m2) ? m : 0.0f;
    }

    // Seuillage double : fort (>= seuilHaut), faible (entre les deux), rien.
    CImg<unsigned char> classe(W, H, 1, 1, 0); // 0=rien, 1=faible, 2=fort
    cimg_forXY(nonMax, x, y)
    {
        if (nonMax(x, y) >= seuilHaut) classe(x, y) = 2;
        else if (nonMax(x, y) >= seuilBas) classe(x, y) = 1;
    }

    // Hysteresis : on part de chaque pixel fort et on "contamine" les
    // pixels faibles connectes (8-connexite) ; les pixels faibles isoles
    // (bruit) ne sont jamais atteints et restent exclus.
    CImg<unsigned char> resultat(W, H, 1, 1, 0);
    queue<pair<int, int>> file;
    cimg_forXY(classe, x, y)
        if (classe(x, y) == 2) { resultat(x, y) = 255; file.push({x, y}); }

    while (!file.empty())
    {
        pair<int, int> p = file.front();
        file.pop();
        for (int dy = -1; dy <= 1; dy++)
        {
            for (int dx = -1; dx <= 1; dx++)
            {
                int nx = p.first + dx, ny = p.second + dy;
                if (nx < 0 || ny < 0 || nx >= W || ny >= H) continue;
                if (classe(nx, ny) == 1 && resultat(nx, ny) == 0)
                {
                    resultat(nx, ny) = 255;
                    file.push({nx, ny});
                }
            }
        }
    }
    return resultat;
}

int main(int argc, char** argv)
{
    // ========================================================================
    // 1. CHARGER L'IMAGE
    // ========================================================================
    string chemin = (argc > 1) ? argv[1] : "img/image_cellule.jpg";
    CImg<unsigned char> img(chemin.c_str());
    int W = img.width(), H = img.height();
    cout << "Image : " << W << " x " << H << " pixels, "
         << img.spectrum() << " canal(aux)" << endl;

    // ========================================================================
    // 2. NIVEAUX DE GRIS (meme formule que vision_code_a_inspirer.cpp)
    // ========================================================================
    CImg<unsigned char> gris(W, H, 1, 1, 0);
    cimg_forXY(gris, x, y)
    {
        if (img.spectrum() >= 3)
            gris(x, y) = (unsigned char)(0.299 * img(x, y, 0, 0)
                                       + 0.587 * img(x, y, 0, 1)
                                       + 0.114 * img(x, y, 0, 2));
        else
            gris(x, y) = img(x, y);
    }

    // ========================================================================
    // 3. EXCLURE LE BANDEAU DE LEGENDE (bas de l'image, pas du tissu)
    // ========================================================================
    // Repere en remontant depuis le bas tant que la ligne reste tres sombre
    // en moyenne. Seuil 100 (pas plus bas) : le bandeau contient du texte
    // blanc dont certaines lignes ont une luminosite moyenne intermediaire
    // (~15-30), bien en dessous du tissu (~180+) mais au-dessus d'un seuil
    // trop strict qui arreterait la detection prematurement.
    int ligneValide = H;
    while (ligneValide > 0 && gris.get_crop(0, ligneValide - 1, W - 1, ligneValide - 1).mean() < 100.0)
        ligneValide--;
    CImg<unsigned char> roi = gris.get_crop(0, 0, W - 1, ligneValide - 1);

    // ========================================================================
    // 4. DETECTION DES PAROIS (remplace le seuillage global de l'original)
    // ========================================================================
    // Flou pour attenuer la texture mouchetee du cytoplasme avant le calcul
    // du gradient (sinon le bruit de texture produit autant de "contours"
    // que les vraies parois).
    CImg<float> flou = roi;
    flou.blur(2.6f);

    CImg<unsigned char> parois = canny(flou, 15.0f, 45.0f);

    // Dilatation large : comble les discontinuites du trace de Canny pour
    // que chaque cellule forme une region VRAIMENT fermee (sinon une seule
    // fuite relie toutes les cellules au fond via le bord de l'image, et
    // l'etiquetage ne trouve plus qu'un unique objet géant).
    CImg<unsigned char> paroisDilatees = parois.get_dilate(15);

    // Inversion : l'interieur de chaque cellule (non borde par un trait de
    // paroi) devient la zone "objet" (255) a etiqueter, le reseau de parois
    // devient le "fond" (0).
    CImg<unsigned char> nb(roi.width(), roi.height(), 1, 1, 0);
    cimg_forXY(nb, x, y) nb(x, y) = paroisDilatees(x, y) ? 0 : 255;

    // ========================================================================
    // 5. ETIQUETAGE EN COMPOSANTES CONNEXES (repris tel quel de
    //    vision_code_a_inspirer.cpp : inondation/BFS, 8-connexite)
    // ========================================================================
    CImg<int> etiquette(roi.width(), roi.height(), 1, 1, 0);
    int numero = 0;
    const int aireMin = 6000;   // en dessous : fragment de bruit / bord d'image
    const int aireMax = 60000;  // au-dessus : plusieurs cellules fusionnees

    vector<int> listeXmin, listeYmin, listeXmax, listeYmax, listeAire;
    vector<int> listeCx, listeCy;

    int Wc = roi.width(), Hc = roi.height();
    for (int y = 0; y < Hc; y++)
    {
        for (int x = 0; x < Wc; x++)
        {
            if (nb(x, y) == 0 || etiquette(x, y) != 0) continue;

            numero++;
            int xmin = x, xmax = x, ymin = y, ymax = y, aire = 0;
            long sx = 0, sy = 0;

            queue<pair<int, int>> file;
            file.push({x, y});
            etiquette(x, y) = numero;

            while (!file.empty())
            {
                int px = file.front().first, py = file.front().second;
                file.pop();

                aire++;
                sx += px; sy += py;
                if (px < xmin) xmin = px; if (px > xmax) xmax = px;
                if (py < ymin) ymin = py; if (py > ymax) ymax = py;

                for (int dy = -1; dy <= 1; dy++)
                {
                    for (int dx = -1; dx <= 1; dx++)
                    {
                        int nx = px + dx, ny = py + dy;
                        if (nx < 0 || ny < 0 || nx >= Wc || ny >= Hc) continue;
                        if (nb(nx, ny) == 255 && etiquette(nx, ny) == 0)
                        {
                            etiquette(nx, ny) = numero;
                            file.push({nx, ny});
                        }
                    }
                }
            }

            if (aire >= aireMin && aire <= aireMax)
            {
                listeXmin.push_back(xmin); listeYmin.push_back(ymin);
                listeXmax.push_back(xmax); listeYmax.push_back(ymax);
                listeAire.push_back(aire);
                listeCx.push_back((int)(sx / aire));
                listeCy.push_back((int)(sy / aire));
            }
        }
    }
    int nbCellules = (int)listeAire.size();
    cout << nbCellules << " cellule(s) detectee(s)" << endl;

    // ========================================================================
    // 6. BOITES + CENTRE DE GRAVITE + TEXTE (repris de vision_code_a_inspirer.cpp)
    // ========================================================================
    CImg<unsigned char> resultat(W, H, 1, 3, 0);
    cimg_forXY(resultat, x, y)
        for (int c = 0; c < 3; c++)
            resultat(x, y, 0, c) = (img.spectrum() >= 3) ? img(x, y, 0, c) : img(x, y);

    unsigned char VERT[]   = {0, 255, 0};
    unsigned char ROUGE[]  = {255, 0, 0};
    unsigned char JAUNE[]  = {255, 255, 0};
    unsigned char NOIR[]   = {0, 0, 0};
    unsigned char MAGENTA[] = {255, 0, 255};

    for (int i = 0; i < nbCellules; i++)
    {
        int xmin = listeXmin[i], ymin = listeYmin[i];
        int xmax = listeXmax[i], ymax = listeYmax[i];

        resultat.draw_rectangle(xmin, ymin, xmax, ymax, VERT, 1.0f, ~0U);
        resultat.draw_circle(listeCx[i], listeCy[i], 4, ROUGE);

        int yTexte = ymin - 15;
        if (yTexte < 0) yTexte = ymax + 3;
        resultat.draw_text(xmin, yTexte, "%d", ROUGE, 0, 1.0f, 16, i + 1);

        cout << "Cellule " << i + 1 << " : aire = " << listeAire[i]
             << ", centre = (" << listeCx[i] << ", " << listeCy[i] << ")"
             << ", boite = [" << xmin << "," << ymin << "] -> ["
             << xmax << "," << ymax << "]" << endl;
    }

    // --- Croix sur la plus petite cellule retenue ---
    if (nbCellules > 0)
    {
        int iMin = 0;
        for (int i = 1; i < nbCellules; i++)
            if (listeAire[i] < listeAire[iMin]) iMin = i;

        resultat.draw_line(listeXmin[iMin], listeYmin[iMin],
                            listeXmax[iMin], listeYmax[iMin], MAGENTA);
        resultat.draw_line(listeXmax[iMin], listeYmin[iMin],
                            listeXmin[iMin], listeYmax[iMin], MAGENTA);

        cout << "Plus petite cellule retenue : n." << iMin + 1
             << " (aire = " << listeAire[iMin] << ")" << endl;
    }

    resultat.draw_text(5, 5, "%d cellule(s) detectee(s)", JAUNE, NOIR, 1.0f, 20, nbCellules);

    // ========================================================================
    // 7. SAUVEGARDE + AFFICHAGE
    // ========================================================================
    string sortie = "output/cellules_encadrees.jpg";
    resultat.save(sortie.c_str());
    cout << "Image annotee enregistree dans " << sortie << endl;

    if (getenv("DISPLAY") != nullptr)
        resultat.display("cellules encadrees");

    return 0;
}
