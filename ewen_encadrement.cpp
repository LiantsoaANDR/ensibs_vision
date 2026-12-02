// ============================================================================
//  vision.cpp  -  Traitement d'images en C++ avec CImg (tout dans le main)
//
//  Compilation :  g++ -std=c++17 -O2 vision.cpp -o vision -lX11 -lpthread
//  Execution   :  ./vision                -> image de test generee (formes)
//                 ./vision image.bmp      -> ta propre image
//                 ./vision image.bmp 100  -> ta propre image + seuil fixe 100

//udo apt install g++ libx11-dev cimg-dev imagemagick
//g++ -std=c++17 -O2 vision.cpp -o vision -lX11 -lpthread
//./vision                  # image de test
//./vision photo.jpg 100    # ton image avec un seuil fixe de 100
// ============================================================================
#include "CImg.h"      // toute la bibliotheque CImg est dans ce seul fichier
#include <iostream>
#include <vector>
#include <queue>
#include <cstdlib>

using namespace cimg_library;
using namespace std;

int main(int argc, char** argv)
{
    // ========================================================================
    // 1. IMPORTER UNE IMAGE
    // ========================================================================
    // CImg<unsigned char> = image dont chaque pixel vaut entre 0 et 255.
    // Une image a 4 dimensions : largeur (x), hauteur (y), profondeur (z,
    // toujours 1 en 2D) et nombre de canaux (1 = gris, 3 = RGB).
    CImg<unsigned char> img;

    if (argc > 1) {
        // Chargement depuis un fichier. BMP / PPM / PGM sont lus directement,
        // JPG / PNG necessitent ImageMagick installe sur la machine.
        img.load(argv[1]);
    } else {
        // Pas d'image fournie : on en fabrique une pour tester.
        // Image 400x300, 1 plan, 3 canaux (RGB), fond gris clair (220).
        img.assign(400, 300, 1, 3, 220);
        unsigned char noir[]   = {40, 40, 40};
        unsigned char rouge[]  = {120, 30, 30};
        unsigned char bleu[]   = {30, 30, 120};
        img.draw_rectangle(30, 40, 150, 110, noir);             // rectangle plein
        img.draw_circle(280, 80, 50, rouge);                    // disque plein
        img.draw_triangle(60, 270, 180, 270, 120, 160, bleu);   // triangle plein
        img.draw_rectangle(250, 180, 330, 260, noir);           // carre plein
        img.noise(10);                                          // un peu de bruit
        img.cut(0, 255);                                        // reste dans [0,255]
    }

    int W = img.width();      // largeur
    int H = img.height();     // hauteur
    cout << "Image : " << W << " x " << H
         << " pixels, " << img.spectrum() << " canal(aux)" << endl;

    // Acces a un pixel : img(x, y, 0, c) avec c = 0 (R), 1 (G), 2 (B)
    // Ex : valeur du canal rouge du pixel au centre
    cout << "Rouge au centre : " << (int)img(W / 2, H / 2, 0, 0) << endl;


    // ========================================================================
    // 2. VISUALISER L'IMAGE
    // ========================================================================
    // display() ouvre une fenetre et BLOQUE le programme jusqu'a sa fermeture
    // (croix ou touche Echap). Molette = zoom dans la fenetre.
    img.display("1 - Image originale");


    // ========================================================================
    // 3. CONVERSION EN NIVEAUX DE GRIS
    // ========================================================================
    // On cree une image de meme taille mais avec 1 seul canal.
    // Formule de luminance : gris = 0.299 R + 0.587 G + 0.114 B
    // (l'oeil est plus sensible au vert, d'ou le poids plus fort).
    CImg<unsigned char> gris(W, H, 1, 1, 0);

    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            if (img.spectrum() >= 3) {
                gris(x, y) = (unsigned char)(0.299 * img(x, y, 0, 0)
                                           + 0.587 * img(x, y, 0, 1)
                                           + 0.114 * img(x, y, 0, 2));
            } else {
                gris(x, y) = img(x, y);      // image deja en gris : on recopie
            }
        }
    }
    gris.save("1_gris.bmp");                 // sauvegarde sur le disque
    gris.display("2 - Niveaux de gris");


    // ========================================================================
    // 4. SEUILLAGE AVEC UN PARAMETRE PRE-DEFINI -> NOIR ET BLANC
    // ========================================================================
    // Principe : pixel > seuil -> blanc (255), sinon -> noir (0).
    // L'image obtenue ne contient plus que 2 valeurs : c'est une image binaire.
    int seuilFixe = 128;                               // valeur par defaut
    if (argc > 2) seuilFixe = atoi(argv[2]);           // ou donnee en argument

    CImg<unsigned char> nbFixe(W, H, 1, 1, 0);
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            if (gris(x, y) > seuilFixe) nbFixe(x, y) = 255;
            else                        nbFixe(x, y) = 0;
        }
    }
    nbFixe.save("2_noir_blanc_fixe.bmp");
    nbFixe.display("3 - Noir et blanc, seuil fixe");


    // ========================================================================
    // 5. SEUILLAGE AUTOMATIQUE
    // ========================================================================
    // --- 5a. Seuil au milieu de la dynamique de l'image ---
    // Dynamique = intervalle [min, max] des niveaux de gris presents.
    // Seuil = (min + max) / 2. Simple, mais sensible aux pixels aberrants.
    int vmin = gris.min();
    int vmax = gris.max();
    int seuilDynamique = (vmin + vmax) / 2;

    // --- 5b. Seuil d'Otsu (le plus utilise) ---
    // On calcule d'abord l'histogramme : nombre de pixels pour chaque valeur.
    vector<int> histo(256, 0);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
            histo[gris(x, y)]++;

    // On teste tous les seuils t de 0 a 255. Pour chacun, les pixels sont
    // coupes en 2 classes (<= t et > t). Otsu garde le t qui maximise la
    // variance inter-classes :  w0 * w1 * (mu0 - mu1)^2
    //   w0, w1  = nombre de pixels de chaque classe
    //   mu0, mu1 = niveau de gris moyen de chaque classe
    double N = (double)W * H;
    double sommeTotale = 0;
    for (int i = 0; i < 256; i++) sommeTotale += (double)i * histo[i];

    double w0 = 0, somme0 = 0, meilleureVariance = -1;
    int seuilOtsu = 0;
    for (int t = 0; t < 256; t++) {
        w0 += histo[t];
        if (w0 == 0) continue;                 // classe 0 vide : on continue
        double w1 = N - w0;
        if (w1 == 0) break;                    // classe 1 vide : on arrete
        somme0 += (double)t * histo[t];
        double mu0 = somme0 / w0;
        double mu1 = (sommeTotale - somme0) / w1;
        double variance = w0 * w1 * (mu0 - mu1) * (mu0 - mu1);
        if (variance > meilleureVariance) {
            meilleureVariance = variance;
            seuilOtsu = t;
        }
    }

    cout << "Dynamique       : [" << vmin << ", " << vmax << "]" << endl;
    cout << "Seuil fixe      : " << seuilFixe << endl;
    cout << "Seuil dynamique : " << seuilDynamique << endl;
    cout << "Seuil Otsu      : " << seuilOtsu << endl;

    // --- 5c. Binarisation avec le seuil automatique choisi ---
    // On choisit ici Otsu (remplacer par seuilDynamique pour comparer).
    int seuil = seuilOtsu;

    // Convention : les OBJETS doivent etre BLANCS et le fond NOIR.
    // Si les objets sont sombres sur fond clair, il faut inverser le test.
    // On compte les pixels au-dessus du seuil : s'ils sont majoritaires,
    // c'est que le fond est clair -> on inverse.
    int nbClairs = 0;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
            if (gris(x, y) > seuil) nbClairs++;
    bool inverser = (nbClairs > N / 2);

    CImg<unsigned char> nb(W, H, 1, 1, 0);
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            bool objet = gris(x, y) > seuil;
            if (inverser) objet = !objet;
            nb(x, y) = objet ? 255 : 0;
        }
    }
    nb.save("3_noir_blanc_auto.bmp");
    nb.display("4 - Noir et blanc, seuil automatique (objets en blanc)");


    // ========================================================================
    // 6. DETECTION DES FORMES (etiquetage en composantes connexes)
    // ========================================================================
    // Idee : chaque groupe de pixels blancs qui se touchent = 1 objet.
    // On parcourt l'image ; des qu'on trouve un pixel blanc pas encore visite,
    // on "inonde" tout son groupe avec une file (parcours en largeur) et on
    // lui donne un numero. Pendant l'inondation on mesure l'objet.
    CImg<int> etiquette(W, H, 1, 1, 0);   // 0 = pas encore visite / fond
    int numero = 0;
    int aireMin = 100;                     // objets plus petits = bruit, ignores

    // Mesures de chaque objet garde (un tableau par mesure)
    vector<int> listeXmin, listeYmin, listeXmax, listeYmax, listeAire;
    vector<int> listeCx, listeCy;

    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {

            // On ne demarre que sur un pixel blanc non encore etiquete
            if (nb(x, y) == 0 || etiquette(x, y) != 0) continue;

            numero++;
            int xmin = x, xmax = x, ymin = y, ymax = y;
            int aire = 0;
            long sx = 0, sy = 0;           // sommes des x et y (centre de gravite)

            queue<pair<int, int>> file;    // pixels a traiter
            file.push(make_pair(x, y));
            etiquette(x, y) = numero;

            while (!file.empty()) {
                int px = file.front().first;
                int py = file.front().second;
                file.pop();

                // Mise a jour des mesures avec ce pixel
                aire++;
                sx += px;
                sy += py;
                if (px < xmin) xmin = px;
                if (px > xmax) xmax = px;
                if (py < ymin) ymin = py;
                if (py > ymax) ymax = py;

                // On regarde les 8 voisins du pixel
                for (int dy = -1; dy <= 1; dy++) {
                    for (int dx = -1; dx <= 1; dx++) {
                        int nx = px + dx, ny = py + dy;
                        if (nx < 0 || ny < 0 || nx >= W || ny >= H) continue; // hors image
                        if (nb(nx, ny) == 255 && etiquette(nx, ny) == 0) {
                            etiquette(nx, ny) = numero;     // marque comme visite
                            file.push(make_pair(nx, ny));   // a traiter plus tard
                        }
                    }
                }
            }

            // On garde l'objet seulement s'il est assez grand
            if (aire >= aireMin) {
                listeXmin.push_back(xmin);  listeYmin.push_back(ymin);
                listeXmax.push_back(xmax);  listeYmax.push_back(ymax);
                listeAire.push_back(aire);
                listeCx.push_back(sx / aire);
                listeCy.push_back(sy / aire);
            }
        }
    }
    int nbObjets = listeAire.size();
    cout << nbObjets << " objet(s) detecte(s)" << endl;


    // ========================================================================
    // 7. RECTANGLE AUTOUR DES FORMES + TEXTE SUR L'IMAGE
    // ========================================================================
    // Pour dessiner en couleur il faut une image a 3 canaux.
    // On repart de l'image originale ; si elle est en gris, on recopie le
    // canal gris dans R, G et B.
    CImg<unsigned char> resultat(W, H, 1, 3, 0);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
            for (int c = 0; c < 3; c++)
                resultat(x, y, 0, c) = (img.spectrum() >= 3) ? img(x, y, 0, c) : img(x, y);

    unsigned char ROUGE[] = {255, 0, 0};
    unsigned char VERT[]  = {0, 255, 0};
    unsigned char BLEU[]  = {0, 0, 255};
    unsigned char JAUNE[] = {255, 255, 0};
    unsigned char NOIR[]  = {0, 0, 0};

    for (int i = 0; i < nbObjets; i++) {
        int xmin = listeXmin[i], ymin = listeYmin[i];
        int xmax = listeXmax[i], ymax = listeYmax[i];

        // Rectangle : coin haut-gauche, coin bas-droit, couleur, opacite,
        // motif. ~0U = trait continu -> rectangle VIDE (contour seulement).
        // Sans les 2 derniers arguments le rectangle serait REMPLI.
        resultat.draw_rectangle(xmin, ymin, xmax, ymax, ROUGE, 1.0f, ~0U);

        // Petit disque vert au centre de gravite
        resultat.draw_circle(listeCx[i], listeCy[i], 3, VERT);

        // Texte : position, texte (format comme printf), couleur du texte,
        // couleur du fond (0 = transparent), opacite, taille de police,
        // puis les valeurs a inserer. Pas d'accents (police CImg = ASCII).
        int yTexte = ymin - 15;
        if (yTexte < 0) yTexte = ymax + 3;        // pas de place au-dessus
        resultat.draw_text(xmin, yTexte, "Objet %d  aire=%d", BLEU, 0, 1.0f, 13,
                           i + 1, listeAire[i]);

        cout << "Objet " << i + 1 << " : aire = " << listeAire[i]
             << ", centre = (" << listeCx[i] << ", " << listeCy[i] << ")"
             << ", boite = [" << xmin << "," << ymin << "] -> ["
             << xmax << "," << ymax << "]" << endl;
    }

    // --- Croix sur l'objet le plus petit ---
    if (nbObjets > 0) {
        // 1) Recherche de l'objet de plus petite aire
        int iMin = 0;                              // indice du plus petit objet
        for (int i = 1; i < nbObjets; i++) {
            if (listeAire[i] < listeAire[iMin]) iMin = i;
        }

        // 2) Croix en X : les deux diagonales de sa boite englobante
        resultat.draw_line(listeXmin[iMin], listeYmin[iMin],
                           listeXmax[iMin], listeYmax[iMin], VERT);   // diagonale haut-gauche -> bas-droite
        resultat.draw_line(listeXmax[iMin], listeYmin[iMin],
                           listeXmin[iMin], listeYmax[iMin], VERT);   // diagonale haut-droite -> bas-gauche

        cout << "Plus petit objet : n." << iMin + 1
             << " (aire = " << listeAire[iMin] << ")" << endl;
    }

    // Titre general en haut a gauche, texte jaune sur fond noir, taille 20
    resultat.draw_text(5, 5, "%d objet(s) - seuil %d", JAUNE, NOIR, 1.0f, 20,
                       nbObjets, seuil);

    resultat.save("4_detection.bmp");
    resultat.display("5 - Objets detectes");


    
    
    
    return 0;
}
