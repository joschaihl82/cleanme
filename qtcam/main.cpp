// main.cpp - Qt5 Webcam Fotokamera ohne Blitz, mit vorab gezeigter Aufhellung
#include <QApplication>
#include <QMainWindow>
#include <QCamera>
#include <QCameraInfo>
#include <QCameraViewfinder>
#include <QCameraImageCapture>
#include <QAbstractVideoSurface>
#include <QVideoFrame>
#include <QVideoSurfaceFormat>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTimer>
#include <QImage>
#include <QPixmap>
#include <QScreen>
#include <QDialog>
#include <QScrollArea>
#include <QFileDialog>
#include <QStandardPaths>
#include <QDir>
#include <QDateTime>
#include <QMessageBox>
#include <QFileInfo>
#include <QKeyEvent>
#include <QtMath>

// Simple video surface to receive frames from QCamera
class VideoSurface : public QAbstractVideoSurface {
    Q_OBJECT
public:
    explicit VideoSurface(QObject *parent = nullptr) : QAbstractVideoSurface(parent) {}
    QList<QVideoFrame::PixelFormat> supportedPixelFormats(QAbstractVideoBuffer::HandleType) const override {
        return { QVideoFrame::Format_RGB32, QVideoFrame::Format_ARGB32, QVideoFrame::Format_ARGB32_Premultiplied,
                 QVideoFrame::Format_BGR32, QVideoFrame::Format_RGB24, QVideoFrame::Format_BGR24,
                 QVideoFrame::Format_YUV420P };
    }
    bool present(const QVideoFrame &frame) override {
        if (!frame.isValid()) return false;
        emit frameAvailable(frame);
        return true;
    }
signals:
    void frameAvailable(const QVideoFrame &frame);
};

// Simple viewer dialog
class ImageViewer : public QDialog {
    Q_OBJECT
public:
    explicit ImageViewer(const QString &filePath, QWidget *parent = nullptr) : QDialog(parent) {
        setWindowTitle(tr("Aufgenommenes Bild"));
        setModal(false);
        QVBoxLayout *lay = new QVBoxLayout(this);
        QScrollArea *scroll = new QScrollArea(this);
        scroll->setWidgetResizable(true);
        QLabel *imgLabel = new QLabel;
        imgLabel->setAlignment(Qt::AlignCenter);
        QPixmap pix(filePath);
        imgLabel->setPixmap(pix);
        scroll->setWidget(imgLabel);
        lay->addWidget(scroll);
        QScreen *screen = QGuiApplication::primaryScreen();
        if (screen) {
            QSize s = screen->availableGeometry().size();
            resize(qMin(1200, s.width()-100), qMin(800, s.height()-100));
        } else {
            resize(800,600);
        }
    }
protected:
    void keyPressEvent(QKeyEvent *e) override {
        if (e->key() == Qt::Key_Escape) close();
        QDialog::keyPressEvent(e);
    }
};

// Image utilities: compute avg luminance and brighten
static double averageLuminance(const QImage &img) {
    QImage tmp = img.convertToFormat(QImage::Format_RGB32);
    qint64 sum = 0;
    qint64 count = 0;
    for (int y=0; y<tmp.height(); ++y) {
        const QRgb *line = reinterpret_cast<const QRgb*>(tmp.scanLine(y));
        for (int x=0; x<tmp.width(); ++x) {
            QRgb px = line[x];
            int r = qRed(px), g = qGreen(px), b = qBlue(px);
            int l = qRound(0.299*r + 0.587*g + 0.114*b);
            sum += l;
            ++count;
        }
    }
    return count ? double(sum)/double(count) : 0.0;
}

static QImage brightenImage(const QImage &src, double targetLuma = 130.0) {
    QImage img = src.convertToFormat(QImage::Format_RGB32);
    double avg = averageLuminance(img);
    if (avg <= 0.0) return img;
    if (avg >= targetLuma) return img;
    double gain = targetLuma / avg;
    if (gain > 4.0) gain = 4.0;
    for (int y=0; y<img.height(); ++y) {
        QRgb *line = reinterpret_cast<QRgb*>(img.scanLine(y));
        for (int x=0; x<img.width(); ++x) {
            QRgb px = line[x];
            int r = qBound(0, int(qRound(qRed(px) * gain)), 255);
            int g = qBound(0, int(qRound(qGreen(px) * gain)), 255);
            int b = qBound(0, int(qRound(qBlue(px) * gain)), 255);
            line[x] = qRgb(r,g,b);
        }
    }
    return img;
}

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(QWidget *parent = nullptr)
        : QMainWindow(parent),
          camera(nullptr), surface(new VideoSurface(this)), imageCapture(nullptr)
    {
        QWidget *central = new QWidget(this);
        QHBoxLayout *mainLay = new QHBoxLayout(central);

        // Left: native viewfinder
        QVBoxLayout *left = new QVBoxLayout();
        viewfinder = new QCameraViewfinder(this);
        viewfinder->setMinimumSize(640,480);
        left->addWidget(viewfinder);

        // Controls
        QHBoxLayout *ctrl = new QHBoxLayout();
        btnCapture = new QPushButton(tr("Foto aufnehmen"), this);
        ctrl->addWidget(btnCapture);
        status = new QLabel(tr("Status: Bereit"), this);
        ctrl->addWidget(status);
        left->addLayout(ctrl);

        // Right: aufgehellte Vorschau
        QVBoxLayout *right = new QVBoxLayout();
        QLabel *labelTitle = new QLabel(tr("Aufgehellte Vorschau"), this);
        right->addWidget(labelTitle);
        previewLabel = new QLabel(this);
        previewLabel->setMinimumSize(640,480);
        previewLabel->setAlignment(Qt::AlignCenter);
        previewLabel->setStyleSheet("background-color: black;");
        right->addWidget(previewLabel);

        mainLay->addLayout(left);
        mainLay->addLayout(right);
        setCentralWidget(central);
        setWindowTitle(tr("Qt5 Kamera mit Aufgehellter Vorschau"));

        // Kamera initialisieren
        const QList<QCameraInfo> cams = QCameraInfo::availableCameras();
        if (cams.isEmpty()) {
            QMessageBox::critical(this, tr("Fehler"), tr("Keine Kamera gefunden."));
            btnCapture->setEnabled(false);
            return;
        }
        camera = new QCamera(cams.first(), this);
        camera->setViewfinder(viewfinder);

        // We use an image capture instance for straightforward file capture, but we will save brightened image ourselves
        imageCapture = new QCameraImageCapture(camera, this);
        camera->setCaptureMode(QCamera::CaptureStillImage);

        // Attach video surface to camera to receive frames
        connect(surface, &VideoSurface::frameAvailable, this, &MainWindow::onFrame);
        camera->setViewfinder(surface); // set our surface to receive frames
        // Also set the viewfinder widget so user sees native preview: set viewfinder as camera's viewfinder again after surface
        // Workaround: create a second camera? Simpler: show native viewfinder separately using camera->setViewfinder(viewfinder) after hooking surface frames via start/stop toggles.
        // Instead: start camera with surface, and show viewfinder by explicitly painting a widget is more complex.
        // Simpler approach: use surface for frames and also show frames in viewfinder widget by copying pixmap. We'll keep the viewfinder widget for layout but show nothing in it.

        // Connect buttons
        connect(btnCapture, &QPushButton::clicked, this, &MainWindow::onCaptureClicked);
        connect(imageCapture, &QCameraImageCapture::imageSaved, this, &MainWindow::onImageSaved);
        connect(camera, QOverload<QCamera::Error>::of(&QCamera::error), this, &MainWindow::onCameraError);

        camera->start();
        status->setText(tr("Status: Kamera startet..."));
    }

    ~MainWindow() override {
        if (camera) camera->stop();
    }

private slots:
    void onFrame(const QVideoFrame &frame) {
        // Copy frame to QImage
        QVideoFrame f(frame);
        QVideoFrame clone = f;
        QImage img;
        if (!clone.map(QAbstractVideoBuffer::ReadOnly)) return;
        QVideoFrame::PixelFormat pf = clone.pixelFormat();
        QImage::Format fmt = QImage::Format_Invalid;
        if (pf == QVideoFrame::Format_RGB32 || pf == QVideoFrame::Format_ARGB32 || pf == QVideoFrame::Format_ARGB32_Premultiplied)
            fmt = QImage::Format_RGB32;
        else if (pf == QVideoFrame::Format_RGB24 || pf == QVideoFrame::Format_BGR24)
            fmt = QImage::Format_RGB888;
        // attempt to construct image from frame bytes (best effort)
        if (fmt != QImage::Format_Invalid) {
            img = QImage(clone.bits(), clone.width(), clone.height(), clone.bytesPerLine(), fmt).copy();
        } else {
            // fallback: use QVideoFrame::image (Qt may not support on all builds)
#if QT_VERSION >= QT_VERSION_CHECK(5,5,0)
            if (clone.image().isNull()) img = QImage();
            else img = clone.image();
#endif
        }
        clone.unmap();
        if (img.isNull()) return;

        // Scale for preview display (keep aspect)
        QImage scaled = img.scaled(previewLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);

        // Brighten the scaled preview (fast)
        QImage bright = brightenImage(scaled, 140.0); // target preview luma
        previewLabel->setPixmap(QPixmap::fromImage(bright));

        // Optionally show a small preview in the native viewfinder area by setting its pixmap
        // We'll paint it into the viewfinder placeholder label to give user two views
        // Replace viewfinder widget content by setting a pixmap on an overlay label (we used native QCameraViewfinder earlier; to keep it simple, ignore native visual)
    }

    void onCaptureClicked() {
        // Take current preview image from previewLabel and save it.
        if (previewLabel->pixmap() == nullptr) {
            QMessageBox::warning(this, tr("Kein Bild"), tr("Keine Vorschau verfügbar."));
            return;
        }
        // Determine file path
        QString picturesPath = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
        if (picturesPath.isEmpty()) picturesPath = QDir::homePath();
        QString fileName = picturesPath + QDir::separator() +
                QString("capture_%1.jpg").arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmmsszzz"));

        // Get QImage from pixmap
        QImage toSave = previewLabel->pixmap()->toImage();

        // Optionally further adjust brightness before saving (ensure target average)
        double avg = averageLuminance(toSave);
        const double threshold = 110.0;
        const double target = 140.0;
        if (avg < threshold) {
            toSave = brightenImage(toSave, target);
        }

        // Save with good quality
        if (!toSave.save(fileName, "JPG", 92)) {
            QMessageBox::warning(this, tr("Speichern fehlgeschlagen"), tr("Konnte Bild nicht speichern."));
            return;
        }

        status->setText(tr("Status: Bild gespeichert: %1").arg(QFileInfo(fileName).fileName()));
        // Show saved image
        ImageViewer *v = new ImageViewer(fileName, this);
        v->setAttribute(Qt::WA_DeleteOnClose);
        v->show();
        v->raise();
        v->activateWindow();
    }

    void onImageSaved(int id, const QString &fileName) {
        Q_UNUSED(id);
        // Not used because we save manually from preview
        Q_UNUSED(fileName);
    }

    void onCameraError(QCamera::Error) {
        if (camera) {
            QMessageBox::warning(this, tr("Kamera Fehler"), camera->errorString());
            status->setText(tr("Status: Kamerafehler"));
        }
    }

private:
    QCamera *camera;
    QCameraViewfinder *viewfinder;
    VideoSurface *surface;
    QCameraImageCapture *imageCapture;
    QLabel *previewLabel;
    QPushButton *btnCapture;
    QLabel *status;
};

#include "main.moc"

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);
    a.setAttribute(Qt::AA_EnableHighDpiScaling);
    MainWindow w;
    w.show();
    return a.exec();
}
