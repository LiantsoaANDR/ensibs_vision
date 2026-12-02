#include <stdio.h>
#include <iostream>
#include <sstream>
#include <opencv2/opencv.hpp>
using namespace std;
using namespace cv;

// Livrable 2 : détection de présence d'UNE personne par soustraction de fond.
// Principe : on fige une image de référence de la scène vide ("le fond"), puis
// pour chaque frame on repère ce qui a changé par rapport à ce fond. Une zone
// de changement = quelque chose qui bouge devant la caméra (typiquement une
// personne). On encadre la plus grande zone et on affiche son centre.
int main(int argc, char** argv )
{
    VideoCapture cap(0);//ouverture de la webcam (périphérique 0)
    if ( !cap.isOpened())
    {
        cout << "Error retrieving frame \n";
        cout << "Could not open reference " << endl;
        return -1;
    }
    //Force le flux MJPEG : le flux brut YUYV sature la bande passante du pont
    //USB/IP de WSL et corrompt des trames (image verte/noire). Le MJPEG est
    //compressé donc plus léger et stable à travers ce pont réseau.
    cap.set(CAP_PROP_FOURCC, VideoWriter::fourcc('M','J','P','G'));
    cap.set(CAP_PROP_FRAME_WIDTH, 640);
    cap.set(CAP_PROP_FRAME_HEIGHT, 480);

    Mat background;        //image de fond de référence (en niveaux de gris)
    bool backgroundReady = false;
    int frameCount = 0;
    //On ignore les premières frames avant de figer le fond : à l'ouverture, la
    //webcam ajuste encore son auto-exposition / auto-balance des blancs / mise
    //au point. Un fond capturé trop tôt serait plus sombre/flou que les frames
    //suivantes, ce qui créerait un faux "changement" global sur toute l'image.
    const int warmupFrames = 30;

    //Seuil de binarisation de la différence : en dessous de 30 (sur 0-255) on
    //considère que l'écart avec le fond est du bruit capteur / micro-variation
    //de lumière, pas un vrai mouvement.
    const int diffThreshold = 30;

    TickMeter tm;
    while(true) //Boucle principale
    {
        Mat imgOriginal, imgGRAY, imgDiff, imgBIN;
        cap >> imgOriginal;//capture d'une frame
        if( imgOriginal.empty() )
        {
            cout << " < < < Frame Empty ! > > > ";
            break;
        }

        //Conversion en gris (BGR2GRAY : OpenCV capture en BGR, pas RGB). On
        //travaille en niveaux de gris car la détection de mouvement se base sur
        //la luminance, et un seul canal est 3x plus rapide à traiter.
        cvtColor(imgOriginal, imgGRAY, cv::COLOR_BGR2GRAY);

        frameCount++;
        if (!backgroundReady)
        {
            if (frameCount >= warmupFrames)
            {
                imgGRAY.copyTo(background);//on fige le fond une fois stabilisé
                backgroundReady = true;
                cout << "Fond de reference capture (frame " << frameCount << ")" << endl;
            }
            //Tant que le fond n'est pas prêt, on montre juste le flux et on
            //passe à la frame suivante (rien à détecter sans référence).
            imshow("couleurs", imgOriginal);
            if (waitKey(30) == 27) break;
            continue;
        }

        tm.start();//début mesure du temps de traitement

        //absdiff plutôt qu'une soustraction directe : les pixels sont des
        //unsigned char (0-255), une soustraction qui passerait sous 0
        //déborderait (wrap-around). La valeur absolue capte un changement dans
        //les deux sens (plus clair OU plus sombre que le fond).
        absdiff(imgGRAY, background, imgDiff);
        threshold(imgDiff, imgBIN, diffThreshold, 255, THRESH_BINARY);

        //boundingRect sur le masque : plus petit rectangle contenant tous les
        //pixels non nuls = englobe toute la zone de changement détectée.
        Rect boundRect = boundingRect(imgBIN);

        //moments : m00 = aire (nombre de pixels blancs), m10/m01 = sommes des
        //coordonnées x/y. Le centre de masse (centroïde) est donc m10/m00,
        //m01/m00. On protège la division : si m00 vaut ~0, aucun mouvement
        //détecté (scène vide), diviser donnerait un NaN / un plantage.
        Moments oMoments = moments(imgBIN, true);
        double area = oMoments.m00;

        tm.stop();
        double frameTimeMs = tm.getTimeMilli();
        tm.reset();

        if (area > 0)
        {
            int cx = static_cast<int>(oMoments.m10 / area);
            int cy = static_cast<int>(oMoments.m01 / area);

            //Rectangle vert autour de la détection sur le flux ORIGINAL couleur.
            rectangle(imgOriginal, boundRect, cv::Scalar(0,255,0), 2);
            //Marque le centre + affiche ses coordonnées (demande du sujet).
            circle(imgOriginal, Point(cx,cy), 4, cv::Scalar(0,255,0), -1);

            std::ostringstream oss;
            oss << "centre: (" << cx << "," << cy << ")";
            putText(imgOriginal, oss.str(), Point(10,20), FONT_HERSHEY_SIMPLEX,
                    0.5, CV_RGB(255,0,0), 2, 8, false);
        }
        else
        {
            putText(imgOriginal, "aucune presence", Point(10,20),
                    FONT_HERSHEY_SIMPLEX, 0.5, CV_RGB(255,0,0), 2, 8, false);
        }

        cout << "Temps de traitement de la frame : " << frameTimeMs << " ms" << endl;

        imshow("couleurs", imgOriginal);//flux original annoté
        imshow("masque", imgBIN);        //masque binaire de changement
        if (waitKey(30) == 27)
        {
            cout << "ESC key pressed by user - video thread terminates" << endl;
            break;
        }
    }
    return 0;
}
