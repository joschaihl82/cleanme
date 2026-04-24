// olitographie_ghost_removal.cpp
// Implementiert eine vereinfachte, prior-basierte Methode zur Einzelbild-Reflexionsentfernung (Olitographie)
// Basierend auf der Annahme, dass die Reflexion glatter oder verschobener ist als die Szene.

#include <iostream>
#include <QApplication>
#include <QMainWindow>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QImage>
#include <QPixmap>
#include <QTimer>
#include <QStatusBar>
#include <QDebug>

#include <opencv2/opencv.hpp>
#include <opencv2/objdetect.hpp>
#include <vector>
#include <cmath>

using namespace std;
using namespace cv;

// --- KONFIGURATION ---
// Verschiebung für den Prior-basierten Gradientencheck (typisch für "Ghosting" durch dickes Glas)
const int PRIOR_DISPLACEMENT = 3;
// Schwellenwert für die Gradienten-Ausrichtung (1.0 = perfekt ausgerichtet)
const float ALIGNMENT_THRESHOLD = 0.95f;

// --- Utility: Mat zu QImage Konvertierung ---
static QImage matToQImage(const cv::Mat &mat) {
    if (mat.empty()) return QImage();
    if (mat.type() == CV_8UC3) {
        cv::Mat rgb;
        cv::cvtColor(mat, rgb, COLOR_BGR2RGB);
        return QImage((const uchar*)rgb.data, rgb.cols, rgb.rows, rgb.step, QImage::Format_RGB888).copy();
    }
    if (mat.type() == CV_8UC1) {
        return QImage((const uchar*)mat.data, mat.cols, mat.rows, mat.step, QImage::Format_Grayscale8).copy();
    }
    return QImage();
}

// ====================================================================
// OLITOGRAPHIE KERN: Prior-basierte Layer-Separation
// ====================================================================

// Funktion 1: Erstellt eine Maske, die Reflexions-Kanten identifiziert.
// Reflexionen werden oft durch Kanten mit einer bestimmten Verschiebung
// (Ghosting) oder durch glatte Bereiche identifiziert.
void createReflectionPriorMask(const Mat& gray, Mat& reflection_mask)
{
    // Berechne Gradienten
    Mat grad_x, grad_y;
    Sobel(gray, grad_x, CV_32F, 1, 0, 3);
    Sobel(gray, grad_y, CV_32F, 0, 1, 3);

    // Initialisiere die Maske (Standard: 1.0 = Szene, 0.0 = Reflexion)
    reflection_mask.create(gray.size(), CV_32FC1);
    reflection_mask.setTo(1.0f);

    const int rows = gray.rows;
    const int cols = gray.cols;
    const float MIN_MAGNITUDE = 5.0f; // Ignoriere sehr schwache Gradienten

    for (int i = PRIOR_DISPLACEMENT; i < rows; ++i) {
        for (int j = PRIOR_DISPLACEMENT; j < cols; ++j) {

            // Aktueller Gradient (Gx, Gy)
            const Vec2f current_G(grad_x.at<float>(i, j), grad_y.at<float>(i, j));
            float current_mag = norm(current_G);

            if (current_mag < MIN_MAGNITUDE) continue;

            // Gradient an der verschobenen Position (Ghost)
            const Vec2f shifted_G(grad_x.at<float>(i - PRIOR_DISPLACEMENT, j - PRIOR_DISPLACEMENT),
                                  grad_y.at<float>(i - PRIOR_DISPLACEMENT, j - PRIOR_DISPLACEMENT));
            float shifted_mag = norm(shifted_G);

            if (shifted_mag > MIN_MAGNITUDE) {
                // Cosinus-Ähnlichkeit (Dot-Produkt normalisiert)
                // Hoher Wert bedeutet: Der aktuelle Gradient ist ein "Ghost" des verschobenen Gradienten
                float alignment_score = (current_G.dot(shifted_G)) / (current_mag * shifted_mag);

                if (alignment_score > ALIGNMENT_THRESHOLD) {
                    reflection_mask.at<float>(i, j) = 0.0f; // Markiere als Reflexion
                }
            }
        }
    }
    // Glätten der Maske für sanftere Übergänge
    GaussianBlur(reflection_mask, reflection_mask, Size(5, 5), 1.0);
}

// Funktion 2: Trennt Transmission und Reflexion unter Verwendung der Maske.
// T = I - R. Wir schätzen R durch eine Kombination aus Maskierung und Glättung.
Mat performOlitography(const Mat& inputImage) {
    if (inputImage.empty()) return Mat();

    Mat gray;
    cvtColor(inputImage, gray, COLOR_BGR2GRAY);

    // Schritt 1: Prior-Maske erstellen (identifiziert Bereiche mit Ghosting/Reflexion)
    Mat reflection_mask_float;
    createReflectionPriorMask(gray, reflection_mask_float);

    // Konvertiere die Maske auf 8-Bit für die Anwendung
    Mat mask_8u;
    reflection_mask_float.convertTo(mask_8u, CV_8UC1, 255); // 255 = Szene, 0 = Reflexion

    // Schritt 2: Schätzung des Transmissionsbildes (T)
    // Wir verwenden die Maske, um die Reflexionsbereiche zu identifizieren.
    // In den maskierten (Reflexions-)Bereichen wird eine Inpainting- oder Glättungstechnik angewendet,
    // um die Reflexion zu "entfernen".

    Mat transmission_estimate = inputImage.clone();

    // Inpaint (Füllung) der als Reflexion erkannten Bereiche.
    // Bereiche mit Maskenwert 0 (Reflexion) werden repariert.
    // Da unsere Maske invertiert ist (0=Reflexion), müssen wir sie invertieren.
    Mat inpainting_mask;
    // Die Maske enthält 0.0 (Reflexion) bis 1.0 (Szene).
    // Wir brauchen eine Inpainting-Maske, bei der 255 die zu füllenden Bereiche sind.
    bitwise_not(mask_8u, inpainting_mask);

    // Inpainting-Bereiche füllen (CV_INPAINT_TELEA ist schnell und gut)
    // Versucht, die Struktur aus dem Umfeld zu rekonstruieren, wo die Reflexion maskiert ist.
    inpaint(inputImage, inpainting_mask, transmission_estimate, 3, INPAINT_TELEA);

    // Schritt 3: Visualisierung der getrennten Schicht
    // Optional: Die Reflexionsschicht (R) kann als I - T_Estimate berechnet werden:
    // Mat reflection_layer = inputImage - transmission_estimate;

    return transmission_estimate;
}

// ====================================================================
// ANWENDUNG (Live-Video-Frame-Verarbeitung)
// ====================================================================

class OlitographyApp : public QMainWindow {
    Q_OBJECT
public:
    OlitographyApp(QWidget *parent = nullptr) : QMainWindow(parent)
    {
        setWindowTitle("Olitographie (Geisterphotographie) Live Demo");

        // --- UI Setup ---
        QWidget *central = new QWidget;
        QVBoxLayout *mainLayout = new QVBoxLayout(central);

        inputLabel = new QLabel("Quellbild (I)");
        inputLabel->setAlignment(Qt::AlignCenter);

        outputLabel = new QLabel("Olitographie-Ergebnis (Transmissionsschicht T)");
        outputLabel->setAlignment(Qt::AlignCenter);

        QHBoxLayout *videoLayout = new QHBoxLayout;
        videoLayout->addWidget(inputLabel);
        videoLayout->addWidget(outputLabel);
        mainLayout->addLayout(videoLayout);

        setCentralWidget(central);

        // --- OpenCV Video Setup ---
        cap.open("/dev/video0");
        if (!cap.isOpened()) {
            QMessageBox::critical(this, "Fataler Fehler", "Kann Webcam unter /dev/video0 nicht öffnen. Überprüfen Sie Berechtigungen oder Pfad.");
            qApp->exit(1);
            return;
        }

        cap.set(CAP_PROP_FRAME_WIDTH, 640);
        cap.set(CAP_PROP_FRAME_HEIGHT, 480);

        statusBar()->showMessage("Live-Kamera verbunden. Olitographie-Prior aktiv.");

        timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, &OlitographyApp::processFrame);
        timer->start(33); // 30 FPS
    }

    ~OlitographyApp() override {
        if (cap.isOpened()) {
            cap.release();
        }
    }

private slots:
    void processFrame() {
        Mat inputFrame;
        cap >> inputFrame;

        if (inputFrame.empty()) return;

        // 1. Olitographie-Verarbeitung (Layer-Trennung)
        Mat transmissionFrame = performOlitography(inputFrame);

        // 2. Anzeige
        QSize labelSize = inputLabel->size();
        QImage qimg_input = matToQImage(inputFrame);
        QImage qimg_out = matToQImage(transmissionFrame);

        if (!qimg_input.isNull() && !qimg_out.isNull()) {
            inputLabel->setPixmap(QPixmap::fromImage(qimg_input).scaled(labelSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
            outputLabel->setPixmap(QPixmap::fromImage(qimg_out).scaled(labelSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        }
    }

private:
    cv::VideoCapture cap;
    QTimer *timer;
    QLabel *inputLabel;
    QLabel *outputLabel;
};

// =========================================================================
// WICHTIG: MOC-Include
// Wird von qmake/Qt Creator zur Korrekten Verlinkung benötigt.
// =========================================================================
#include "main.moc"

int main(int argc, char *argv[]) {
    // Stellen Sie sicher, dass OpenCV-Bibliotheken korrekt verknüpft sind.
    QApplication a(argc, argv);
    OlitographyApp w;
    w.show();
    return a.exec();
}
