#include <stdio.h>
#include <iostream>
#include <sstream>
#include <opencv2/opencv.hpp>
using namespace std;
using namespace cv;

int main(int argc, char** argv )
{
    VideoCapture cap(0);//pour capturer depuis la cam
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

    TickMeter tm;
        while(true) //Boucle principale
    {
    Mat imgOriginal, imgGRAY, imgBIN;
    cap >> imgOriginal;//on capture une frame depuis le flux video
    if( imgOriginal.empty() )
    {
        cout << " < < < Frame Empty ! > > > ";
        break;
    }

    tm.start();//début de la mesure du temps de traitement de la frame
    //OpenCV stocke nativement les frames en BGR (et non RGB) : utiliser
    //COLOR_BGR2GRAY applique les bons poids de luminance à chaque canal.
    //Avec RGB2GRAY, les poids du rouge et du bleu seraient intervertis
    //(erreur silencieuse, pas de plantage, mais gris légèrement faussé).
    cvtColor(imgOriginal, imgGRAY, cv::COLOR_BGR2GRAY);
    //Seuil fixe à 128 (moitié de l'échelle 0-255) : binarisation simple,
    //tout pixel plus clair que le gris moyen devient blanc, le reste noir.
    threshold( imgGRAY, imgBIN, 128, 255, 0 );
    tm.stop();//fin de la mesure

    double frameTimeMs = tm.getTimeMilli();
    tm.reset();
    cout << "Temps de traitement de la frame : " << frameTimeMs << " ms" << endl;

    std::ostringstream oss;
    oss << "frame: " << frameTimeMs << " ms";
    putText(imgOriginal, oss.str(), Point(10,20), FONT_HERSHEY_SIMPLEX, 0.5, CV_RGB(255,0,0), 2, 8, false);

    //show the images
    imshow("couleurs", imgOriginal); //show the original image
    imshow("niveaux de gris",imgGRAY);
    imshow("binaire", imgBIN);
    if (waitKey(30) == 27) //wait for 'esc' key press for 30ms. If 'esc' key is pressed, break loop
    {
        cout << "ESC key pressed by user - video thread terminates" << endl;
        break;
    }
    }//fin du while boucle principale
    return 0;
}