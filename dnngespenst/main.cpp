// ghost_filter.cpp
// Echtzeit Gespensterfilter mit OpenCV (keine AI).
// Kompiliere: g++ ghost_filter.cpp -o ghost_filter `pkg-config --cflags --libs opencv4` -std=c++11

#include <opencv2/opencv.hpp>
#include <iostream>
#include <chrono>

using namespace cv;
using namespace std;

// ---------------- Konfiguration (anpassen) ----------------
int TARGET_WIDTH  = 640;
int TARGET_HEIGHT = 480;

double BG_LEARNING_RATE = 0.02;   // wie schnell sich Hintergrund anpasst (low-pass)
double MOTION_THRESH     = 0.12;  // Schwelle für Bewegung (0..1)
int    MORPH_KERNEL      = 3;     // Morphologie-Größe
int    POSTERIZE_LEVELS  = 8;     // Farbstufen
double TRAIL_DECAY       = 0.92;  // Trail-Verfall pro Frame (0..1)
double TRAIL_GAIN        = 0.9;   // wie stark neue Bewegung in Trail einfliesst
double BLOOM_SIGMA       = 15.0;  // Bloom-Blur
double BLOOM_WEIGHT      = 0.6;   // Bloom Anteil
Scalar TINT_COLOR        = Scalar(180, 80, 200); // BGR Tönung für Geister
double TINT_ALPHA        = 0.25;  // Tönungsstärke
double EDGE_ALPHA        = 0.9;   // Kantenüberlagerung Stärke
// ---------------------------------------------------------

// Hilfsfunktion: Posterize (Farbreduktion)
static void posterize(Mat &img, int levels) {
    if (levels <= 1) return;
    int step = 256 / levels;
    for (int y = 0; y < img.rows; ++y) {
        Vec3b* row = img.ptr<Vec3b>(y);
        for (int x = 0; x < img.cols; ++x) {
            row[x][0] = (row[x][0] / step) * step;
            row[x][1] = (row[x][1] / step) * step;
            row[x][2] = (row[x][2] / step) * step;
        }
    }
}

// Hauptverarbeitung pro Frame
static void processFrame(const Mat &frameBGR, Mat &background32f, Mat &trail32f, Mat &out) {
    // 1) Resize / Normierung
    Mat frame;
    if (frameBGR.cols != TARGET_WIDTH || frameBGR.rows != TARGET_HEIGHT)
        resize(frameBGR, frame, Size(TARGET_WIDTH, TARGET_HEIGHT));
    else
        frame = frameBGR;

    Mat frame32f;
    frame.convertTo(frame32f, CV_32FC3, 1.0/255.0);

    // 2) Hintergrund-Lowpass (running average)
    if (background32f.empty()) {
        background32f = frame32f.clone();
    } else {
        accumulateWeighted(frame32f, background32f, BG_LEARNING_RATE);
    }

    // 3) Bewegung = |frame - background|
    Mat diff;
    absdiff(frame32f, background32f, diff);
    Mat diffGray;
    cvtColor(diff, diffGray, COLOR_BGR2GRAY);

    // 4) Threshold und Morphologie zur Rauschreduktion
    Mat motionMask;
    threshold(diffGray, motionMask, MOTION_THRESH, 1.0, THRESH_BINARY); // float mask (0..1)
    motionMask.convertTo(motionMask, CV_8U, 255.0);

    Mat kernel = getStructuringElement(MORPH_RECT, Size(MORPH_KERNEL, MORPH_KERNEL));
    morphologyEx(motionMask, motionMask, MORPH_OPEN, kernel);
    morphologyEx(motionMask, motionMask, MORPH_DILATE, kernel);

    // 5) Trail/Geisterpuffer aktualisieren
    // trail32f hält akkumulierte, verschwommene Spuren (float 0..1)
    if (trail32f.empty()) {
        trail32f = Mat::zeros(frame.size(), CV_32FC3);
    }
    // Erzeuge mask3 (float 0..1)
    Mat maskFloat;
    motionMask.convertTo(maskFloat, CV_32F, 1.0/255.0);
    Mat mask3;
    cvtColor(maskFloat, mask3, COLOR_GRAY2BGR);

    // Addiere aktuelle bewegte Bereiche in den Trail
    Mat add = frame32f.mul(mask3) * TRAIL_GAIN;
    trail32f = trail32f * TRAIL_DECAY + add;

    // 6) Bloom / Glow aus Trail erzeugen
    Mat trail8u;
    Mat trailVis;
    trail32f.convertTo(trail8u, CV_8UC3, 255.0);
    GaussianBlur(trail8u, trailVis, Size(0,0), BLOOM_SIGMA);
    Mat trailVis32f;
    trailVis.convertTo(trailVis32f, CV_32FC3, 1.0/255.0);

    // 7) Posterize Basisbild
    Mat base = frame.clone();
    posterize(base, POSTERIZE_LEVELS);

    // 8) Kanten (Canny) für dramatischen Look
    Mat gray;
    cvtColor(frame, gray, COLOR_BGR2GRAY);
    Mat edges;
    Canny(gray, edges, 50, 150);
    Mat edgesBGR;
    cvtColor(edges, edgesBGR, COLOR_GRAY2BGR);
    edgesBGR.convertTo(edgesBGR, CV_32FC3, 1.0/255.0);

    // 9) Tönung (Tint) aus Trail-Mittelwert
    Scalar meanTrail = mean(trail8u);
    Mat tint(frame.size(), frame.type(), TINT_COLOR);
    Mat tint32f;
    tint.convertTo(tint32f, CV_32FC3, 1.0/255.0);

    // 10) Zusammensetzen: base + bloom + trail + tint + edges
    Mat base32f;
    base.convertTo(base32f, CV_32FC3, 1.0/255.0);

    // clamp weights so result stays in [0,1]
    Mat composed = base32f * (1.0 - BLOOM_WEIGHT);
    composed += trailVis32f * BLOOM_WEIGHT; // bloom aus trail
    composed += trail32f * 0.6;             // direkte Trail-Einblendung
    composed = composed * (1.0 - TINT_ALPHA) + tint32f * TINT_ALPHA; // subtile Tönung

    // Kanten als helle Linien additiv
    composed += edgesBGR * EDGE_ALPHA;

    // Normalisieren / Clip
    cv::min(composed, 1.0, composed);
    cv::max(composed, 0.0, composed);

    // 11) Optional: maskiere nur in Bewegungsregionen stärker, sonst weniger
    Mat motionMaskFloat;
    motionMask.convertTo(motionMaskFloat, CV_32F, 1.0/255.0);
    Mat motionMask3;
    cvtColor(motionMaskFloat, motionMask3, COLOR_GRAY2BGR);

    // Blend: in Bewegungsregionen stärker den Effekt, sonst nur leicht
    Mat final32f = base32f.mul(1.0 - motionMask3) + composed.mul(motionMask3 * 0.95 + (1.0 - motionMask3) * 0.15);

    // 12) Ausgabe in 8-bit
    final32f.convertTo(out, CV_8UC3, 255.0);
}

// --------------------------- main ---------------------------
int main(int argc, char** argv) {
    string device = "0";
    if (argc > 1) device = argv[1];

    VideoCapture cap;
    // Wenn Argument eine Zahl ist, benutze Index, sonst Pfad
    bool opened = false;
    if (device.size() == 1 && isdigit(device[0])) {
        int idx = stoi(device);
        opened = cap.open(idx, CAP_V4L2);
        if (!opened) opened = cap.open(idx);
    } else {
        opened = cap.open(device);
    }
    if (!opened) {
        cerr << "Kamera konnte nicht geöffnet werden: " << device << endl;
        return -1;
    }

    cap.set(CAP_PROP_FRAME_WIDTH, TARGET_WIDTH);
    cap.set(CAP_PROP_FRAME_HEIGHT, TARGET_HEIGHT);

    Mat background32f, trail32f;
    Mat frame, out;

    namedWindow("Ghost Filter", WINDOW_AUTOSIZE);

    // FPS Anzeige
    auto t0 = chrono::high_resolution_clock::now();
    int frames = 0;

    while (true) {
        if (!cap.read(frame) || frame.empty()) break;

        processFrame(frame, background32f, trail32f, out);

        imshow("Ghost Filter", out);

        frames++;
        if (frames % 30 == 0) {
            auto t1 = chrono::high_resolution_clock::now();
            double sec = chrono::duration_cast<chrono::duration<double>>(t1 - t0).count();
            double fps = frames / sec;
            string title = "Ghost Filter - FPS: " + to_string((int)round(fps));
            setWindowTitle("Ghost Filter", title);
        }

        char k = (char)waitKey(1);
        if (k == 27 || k == 'q') break; // ESC oder q beendet
        // Tastensteuerung (optional)
        if (k == 'p') { POSTERIZE_LEVELS = max(2, POSTERIZE_LEVELS/2); cout<<"Posterize levels: "<<POSTERIZE_LEVELS<<"\n"; }
        if (k == 'P') { POSTERIZE_LEVELS = min(64, POSTERIZE_LEVELS*2); cout<<"Posterize levels: "<<POSTERIZE_LEVELS<<"\n"; }
    }

    cap.release();
    destroyAllWindows();
    return 0;
}

