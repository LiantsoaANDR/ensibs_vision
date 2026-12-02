#include <stdio.h>
#include <iostream>
#include <sstream>
#include <vector>
#include <opencv2/opencv.hpp>
using namespace std;
using namespace cv;

// Livrable 3 : détection de présence de PLUSIEURS personnes.
// Même soustraction de fond que le livrable 2, mais au lieu d'un unique
// boundingRect sur tout le masque, on extrait chaque zone de changement
// séparément avec findContours. Chaque contour assez gros = une personne.
int main(int argc, char** argv )
{
    VideoCapture cap(0);//ouverture de la webcam (périphérique 0)
    if ( !cap.isOpened())
    {
        cout << "Error retrieving frame \n";
        cout << "Could not open reference " << endl;
        return -1;
    }
    //Force le flux MJPEG : plus léger que le YUYV brut, évite la corruption de
    //trames à travers le pont USB/IP de WSL (voir detect_single.cpp).
    cap.set(CAP_PROP_FOURCC, VideoWriter::fourcc('M','J','P','G'));
    cap.set(CAP_PROP_FRAME_WIDTH, 640);
    cap.set(CAP_PROP_FRAME_HEIGHT, 480);

    Mat background;
    bool backgroundReady = false;
    int frameCount = 0;
    //Warm-up : on laisse la caméra stabiliser son auto-exposition / balance des
    //blancs avant de figer le fond, sinon tout l'écran apparaît comme "changé".
    const int warmupFrames = 30;
    const int diffThreshold = 30;//en dessous : bruit, pas un vrai mouvement

    //Aire minimale d'un contour pour être compté comme une personne. Filtre les
    //petits contours parasites (bruit capteur, ombres, variations de lumière
    //pixel à pixel) qui sinon seraient comptés comme autant de "personnes".
    const double minArea = 1500.0;

    TickMeter tm;
    while(true) //Boucle principale
    {
        Mat imgOriginal, imgGRAY, imgDiff, imgBIN;
        cap >> imgOriginal;
        if( imgOriginal.empty() )
        {
            cout << " < < < Frame Empty ! > > > ";
            break;
        }

        //BGR2GRAY : OpenCV capture en BGR. Travail en gris = détection basée
        //sur la luminance et traitement plus rapide (un seul canal).
        cvtColor(imgOriginal, imgGRAY, cv::COLOR_BGR2GRAY);

        frameCount++;
        if (!backgroundReady)
        {
            if (frameCount >= warmupFrames)
            {
                imgGRAY.copyTo(background);
                backgroundReady = true;
                cout << "Fond de reference capture (frame " << frameCount << ")" << endl;
            }
            imshow("couleurs", imgOriginal);
            if (waitKey(30) == 27) break;
            continue;
        }

        tm.start();

        //absdiff : valeur absolue de l'écart au fond (évite le débordement des
        //unsigned char et capte un changement dans les deux sens).
        absdiff(imgGRAY, background, imgDiff);
        threshold(imgDiff, imgBIN, diffThreshold, 255, THRESH_BINARY);

        //findContours isole chaque composante connexe du masque : chaque zone
        //de changement distincte devient un contour indépendant, ce qui permet
        //de compter et d'encadrer plusieurs personnes séparément.
        //RETR_EXTERNAL : on ne garde que les contours extérieurs (pas les trous
        //internes). CHAIN_APPROX_SIMPLE : compresse les points alignés.
        vector< vector<Point> > contours;
        findContours(imgBIN, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

        tm.stop();
        double frameTimeMs = tm.getTimeMilli();
        tm.reset();

        int personCount = 0;
        for (size_t i = 0; i < contours.size(); i++)
        {
            //On ignore les contours trop petits (bruit), seuls les gros blocs
            //de changement sont retenus comme des personnes.
            if (contourArea(contours[i]) < minArea)
                continue;

            personCount++;
            Rect boundRect = boundingRect(contours[i]);
            rectangle(imgOriginal, boundRect, cv::Scalar(0,255,0), 2);
        }

        //Incruste le nombre de personnes détectées en haut de l'image.
        std::ostringstream oss;
        oss << "personnes: " << personCount;
        putText(imgOriginal, oss.str(), Point(10,20), FONT_HERSHEY_SIMPLEX,
                0.5, CV_RGB(255,0,0), 2, 8, false);

        cout << "Temps de traitement de la frame : " << frameTimeMs
             << " ms | personnes : " << personCount << endl;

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
