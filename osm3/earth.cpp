/*
 * The Simple Earth Project Amalgamation (Fixed and Full Implementation)
 * Copyright (C) 2016 HueSoft LLC - Angepasst und korrigiert 2024
 * * Enthält Earth, Camera, GLWidget, Utilities, SatelliteImageDownloader, 
 * und Download-Logik mit ZWEI Progress-Bars für die Initialisierung.
 */

// ***********************************************
// 1. SYSTEM INCLUDES
// ***********************************************
#include <QtOpenGL>
#include <GL/glu.h>
#include <QTimer>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QFile>
#include <QTextStream>
#include <QUrl>
#include <QDir>
#include <QNetworkRequest>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QDialog>      // Neu für Custom Dialog
#include <QVBoxLayout>  // Neu für Custom Dialog
#include <QProgressBar> // Neu für Custom Dialog
#include <QLabel>       // Neu für Custom Dialog
#include <QPushButton>  // Neu für Custom Dialog
#include <QMessageBox>
#include <QEventLoop>
#include <QFileInfo>
#include <QOpenGLFunctions>
#include <QHBoxLayout>
#include <math.h>

// ***********************************************
// 2. WICHTIGE DATENSTRUKTUREN & KONSTANTEN
// ***********************************************

namespace Constants {
    const float PI = 3.14159265358979323846f;
    const float DEGREES_TO_RADIANS = PI / 180.0f;
    const float RADIANS_TO_DEGREES = 180.0f / PI;
    const double EARTH_MEAN_RADIUS = 6371.0; // Mittlerer Erdradius in km
    const double CAMERA_INITIAL_ALTITUDE = 15000.0; // Anfangshöhe in km
    
    // Korrigierte URL für die Haupttextur (Blue Marble APOD)
    const QString DEFAULT_TEXTURE_URL = "http://antwrp.gsfc.nasa.gov/apod/image/0304/bluemarble2k_big.jpg"; 
    const QString DEFAULT_TEXTURE_FILE = "earth_texture.jpg";

    // Basis-URL für Bing Maps (V8-Struktur)
    const QString TILE_BASE_URL = "http://a0.ortho.tiles.virtualearth.net/tiles/"; 
}

/** 3D-Vektor-Struktur für XYZ-Koordinaten */
struct SimpleVector {
    double x, y, z;
};

/** Geodätische Position für Breiten-/Längengrad und Höhe */
struct GeodeticPosition {
    double latitude, longitude, altitude;
};

/** 2D-Struktur für Bildschirmkoordinaten */
struct ScreenCoordinates {
    int x, y;
};

// ***********************************************
// 3. VORWÄRTSDEKLARATIONEN & MINIMALISTISCHE KLASSENSTRUKTUREN
// ***********************************************

// --- Utilities ---
class Utilities {
public:
    static SimpleVector geodeticToXYZ(const GeodeticPosition& geodeticPosition);
    static GeodeticPosition xyzToGeodetic(const SimpleVector& xyzPosition);
    static SimpleVector screenToWorld(const ScreenCoordinates& screenPosition);
    static SimpleVector worldToScreen(const SimpleVector& worldPosition);
};

// --- Camera ---
class Camera {
public:
    enum DiscreteMove { MOVE_FORWARD, MOVE_BACKWARD, YAW_LEFT, YAW_RIGHT };
    static Camera* getInstance();
    Camera();
    void update(double elapsedTime);
    void moveByScreen(const ScreenCoordinates& initialPosition, const ScreenCoordinates& finalPosition);
    void moveByDiscrete(int discreteMove);
    void setScreenSize(const ScreenCoordinates& screenSize);
    void computeUpVectorAndLookAt();
    SimpleVector getPosition() const { return mPositionXYZ; }
    SimpleVector getLookAt() const { return mLookAt; }
    SimpleVector getUpVector() const { return mUpVector; }
private:
    static Camera* mInstance;
    SimpleVector mPositionXYZ;
    SimpleVector mLookAt;
    SimpleVector mUpVector;
    GeodeticPosition mPosition;
    GeodeticPosition mDesiredPosition;
    SimpleVector mDesiredLookAt;
    SimpleVector mDesiredUpVector;
    ScreenCoordinates mScreenSize;
    float mDesiredYaw;
    float mDesiredLookAtAltitude;
    float mDesiredTilt; 
};
Camera* Camera::mInstance = nullptr;

// --- Earth ---
enum ImageryType { AERIAL, MAP };

class Earth {
public:
    static Earth* getInstance();
    Earth();
    void render();
    void renderLongitudeLine(double longitude);
    void renderLatitudeLine(double latitude);
    void createSphereGeometry(int numberOfSlices);
    void loadTextures(QOpenGLFunctions *f, const QString& filePath);
private:
    static Earth* mInstance;
    GLuint mEarthTextureHandle;
    GLuint mStarTextureHandle; 
    int mNumberOfTileSubdivisions; 
    bool mRenderLatLonGrid;
    static const int NUMBER_OF_DISPLAY_LISTS = 3;
    GLuint mDisplayLists[NUMBER_OF_DISPLAY_LISTS];
};
Earth* Earth::mInstance = nullptr;

// --- SatelliteImageDownloader ---
class SatelliteImageDownloader : public QObject {
    Q_OBJECT
public:
    static SatelliteImageDownloader* getInstance() {
        if (!mInstance) mInstance = new SatelliteImageDownloader();
        return mInstance;
    }
    SatelliteImageDownloader();
    void setImageryType(int imageryType);
    QString getUrl(int column, int row, int zoomLevel, QString& fileName);
    QString tileToQuadKey(int column, int row, int zoomLevel);
    void downloadTile(int column, int row, int zoomLevel); 

private slots:
    void onTileDownloadFinished();

private:
    static SatelliteImageDownloader* mInstance;
    QString mImageryType;
    QString mImageryFileExtension;
    QNetworkAccessManager m_networkManager; 
};
SatelliteImageDownloader* SatelliteImageDownloader::mInstance = nullptr;


// --- Initialer Downloader (synchron) ---
class FileDownloader : public QObject {
    Q_OBJECT
public:
    explicit FileDownloader(QObject *parent = nullptr) : QObject(parent), m_reply(nullptr), m_file(nullptr) {}
    void startDownload(const QUrl &url, const QString &savePath);
signals:
    // Geändertes Signal, um den Dateifortschritt zu senden (Bar 1)
    void downloadProgress(qint64 bytesReceived, qint64 bytesTotal);
    void downloadFinished(bool success);
private slots:
    void onDownloadProgress(qint64 bytesReceived, qint64 bytesTotal) { emit downloadProgress(bytesReceived, bytesTotal); }
    void onDownloadFinished();
    void onReadyRead();
private:
    QNetworkAccessManager m_networkManager;
    QNetworkReply *m_reply;
    QFile *m_file;
    QString m_savePath;
};

class InitialTextureDownloader : public QObject {
    Q_OBJECT
public:
    explicit InitialTextureDownloader(const QString& url, const QString& fileName, QObject *parent = nullptr);
    bool checkAndDownload(); 
signals:
    // Signal für den Fortschritt der aktuell geladenen Datei (Bar 1)
    void fileDownloadProgress(qint64 bytesReceived, qint64 bytesTotal, const QString& fileName);
    // Signal für den Gesamtfortschritt/Status (Bar 2)
    void overallStatus(int percentage, const QString& statusText);

private:
    FileDownloader m_downloader;
    QString m_url;
    QString m_filePath;
    QString m_fileName;
    QEventLoop m_loop;
private slots:
    void handleDownloadProgress(qint64 received, qint64 total);
    void handleDownloadFinished(bool success) { (void)success; m_loop.quit(); }
};


// ***********************************************
// 4. KLASSEN IMPLEMENTIERUNGEN
// ***********************************************

// --- Utilities.cpp (Implementierung) ---
SimpleVector Utilities::geodeticToXYZ(const GeodeticPosition& geodeticPosition) {
  double radius = geodeticPosition.altitude + Constants::EARTH_MEAN_RADIUS;
  double latitudeRad = geodeticPosition.latitude * Constants::DEGREES_TO_RADIANS;
  double longitudeRad = geodeticPosition.longitude * Constants::DEGREES_TO_RADIANS;
  SimpleVector returnValue;
  returnValue.x = radius * cos(latitudeRad) * cos(longitudeRad);
  returnValue.y = radius * cos(latitudeRad) * sin(longitudeRad);
  returnValue.z = radius * sin(latitudeRad);
  return returnValue;
}
GeodeticPosition Utilities::xyzToGeodetic(const SimpleVector& xyzPosition) {
    GeodeticPosition returnValue;
    double radius = sqrt(pow(xyzPosition.x, 2) + pow(xyzPosition.y, 2) + pow(xyzPosition.z, 2));
    returnValue.latitude = asin(xyzPosition.z / radius) * Constants::RADIANS_TO_DEGREES;
    returnValue.longitude = atan2(xyzPosition.y, xyzPosition.x) * Constants::RADIANS_TO_DEGREES;
    returnValue.altitude = radius - Constants::EARTH_MEAN_RADIUS;
    return returnValue;
}
SimpleVector Utilities::screenToWorld(const ScreenCoordinates& screenPosition) {
    SimpleVector returnValue; GLdouble x, y, z;
    GLdouble model[16]; GLdouble projection[16]; GLint view[4]; GLfloat winX, winY, winZ;
    glGetIntegerv(GL_VIEWPORT, view); winX = (float)screenPosition.x; winY = (float)view[3] - (float)screenPosition.y;
    glGetDoublev(GL_MODELVIEW_MATRIX, model); glGetDoublev(GL_PROJECTION_MATRIX, projection);
    glReadPixels((int)winX, (int)winY, 1, 1, GL_DEPTH_COMPONENT, GL_FLOAT, &winZ);
    gluUnProject(winX, winY, winZ, model, projection, view, &x, &y, &z);
    returnValue.x = x; returnValue.y = y; returnValue.z = z;
    return returnValue;
}
SimpleVector Utilities::worldToScreen(const SimpleVector& worldPosition) {
    SimpleVector returnValue; GLdouble model[16]; GLdouble projection[16]; GLint view[4]; GLdouble screenX, screenY, screenZ;
    glGetDoublev(GL_MODELVIEW_MATRIX, model); glGetDoublev(GL_PROJECTION_MATRIX, projection); glGetIntegerv(GL_VIEWPORT, view);
    gluProject(worldPosition.x, worldPosition.y, worldPosition.z, model, projection, view, &screenX, &screenY, &screenZ);
    returnValue.x = screenX; returnValue.y = view[3] - screenY; returnValue.z = screenZ;
    return returnValue;
}

// --- Camera.cpp (Implementierung) ---
Camera* Camera::getInstance() { if (!mInstance) { mInstance = new Camera(); } return mInstance; }
Camera::Camera() {
  mPosition.latitude = mDesiredPosition.latitude = 0.0; mPosition.longitude = mDesiredPosition.longitude = 0.0;
  mPosition.altitude = mDesiredPosition.altitude = Constants::CAMERA_INITIAL_ALTITUDE;
  mDesiredYaw = Constants::PI / 2.0; mDesiredLookAtAltitude = -50.0; mDesiredTilt = 0.0;
  computeUpVectorAndLookAt();
}
void Camera::computeUpVectorAndLookAt() {
  SimpleVector desiredPosition = Utilities::geodeticToXYZ(mDesiredPosition);
  float cameraRadius = mDesiredPosition.altitude + Constants::EARTH_MEAN_RADIUS;
  mDesiredUpVector.x = desiredPosition.x / cameraRadius;
  mDesiredUpVector.y = desiredPosition.y / cameraRadius;
  mDesiredUpVector.z = desiredPosition.z / cameraRadius;
  GeodeticPosition lookAtPosition = mDesiredPosition;
  lookAtPosition.latitude += sin(mDesiredYaw) / 2.0;
  lookAtPosition.longitude += cos(mDesiredYaw) / 2.0;
  lookAtPosition.altitude = mDesiredLookAtAltitude;
  mDesiredLookAt = Utilities::geodeticToXYZ(lookAtPosition);
}
void Camera::moveByScreen(const ScreenCoordinates& initialPosition, const ScreenCoordinates& finalPosition) {
    double deltaX = finalPosition.x - initialPosition.x;
    double deltaY = finalPosition.y - initialPosition.y;
    double longitudeFactor = 0.1 * (mPosition.altitude / Constants::CAMERA_INITIAL_ALTITUDE);
    double latitudeFactor = 0.05 * (mPosition.altitude / Constants::CAMERA_INITIAL_ALTITUDE);
    mDesiredPosition.longitude += deltaX * longitudeFactor;
    mDesiredPosition.latitude += deltaY * latitudeFactor;
    if (mDesiredPosition.longitude > 180.0) mDesiredPosition.longitude -= 360.0;
    if (mDesiredPosition.longitude < -180.0) mDesiredPosition.longitude += 360.0;
    if (mDesiredPosition.latitude > 89.9) mDesiredPosition.latitude = 89.9;
    if (mDesiredPosition.latitude < -89.9) mDesiredPosition.latitude = -89.9;
    computeUpVectorAndLookAt();
}
void Camera::moveByDiscrete(int discreteMove) {
  if (discreteMove == MOVE_FORWARD) { mDesiredPosition.altitude -= mDesiredPosition.altitude * 0.1; }
  else if (discreteMove == MOVE_BACKWARD) { mDesiredPosition.altitude += mDesiredPosition.altitude * 0.1; }
  else if (discreteMove == YAW_LEFT) { mDesiredYaw += 0.05; }
  else if (discreteMove == YAW_RIGHT) { mDesiredYaw -= 0.05; }
  if (mDesiredPosition.altitude < 100.0) mDesiredPosition.altitude = 100.0;
  if (mDesiredPosition.altitude > 200000.0) mDesiredPosition.altitude = 200000.0;
  computeUpVectorAndLookAt();
}
void Camera::update(double elapsedTime) {
    (void)elapsedTime; 
    mPosition = mDesiredPosition;
    mPositionXYZ = Utilities::geodeticToXYZ(mPosition);
    mLookAt = mDesiredLookAt;
    mUpVector = mDesiredUpVector;
}
void Camera::setScreenSize(const ScreenCoordinates& screenSize) { mScreenSize = screenSize; }

// --- Earth.cpp (Implementierung) ---
Earth* Earth::getInstance() { if (!mInstance) { mInstance = new Earth(); } return mInstance; }
Earth::Earth() { 
  mEarthTextureHandle = 0; mStarTextureHandle = 0; mNumberOfTileSubdivisions = 1; 
  mRenderLatLonGrid = true; for (int i = 0; i < NUMBER_OF_DISPLAY_LISTS; i++) { mDisplayLists[i] = 0; }
}
void Earth::createSphereGeometry(int numberOfSlices) {
    if (mDisplayLists[0]) glDeleteLists(mDisplayLists[0], 1);
    mDisplayLists[0] = glGenLists(1);
    glNewList(mDisplayLists[0], GL_COMPILE);
    GLUquadric* quad = gluNewQuadric();
    gluQuadricTexture(quad, GL_TRUE);
    gluSphere(quad, Constants::EARTH_MEAN_RADIUS, numberOfSlices, numberOfSlices);
    gluDeleteQuadric(quad);
    glEndList();
}
void Earth::loadTextures(QOpenGLFunctions *f, const QString& filePath) {
    QFile file(filePath);
    if (file.exists()) {
        QImage image(file.fileName());
        if (!image.isNull()) {
            QImage texture = QGLWidget::convertToGLFormat(image);
            glGenTextures(1, &mEarthTextureHandle);
            glBindTexture(GL_TEXTURE_2D, mEarthTextureHandle);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, texture.width(), texture.height(), 0, GL_RGBA, GL_UNSIGNED_BYTE, texture.bits());
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            if (f) { f->glGenerateMipmap(GL_TEXTURE_2D); } else { qWarning("QOpenGLFunctions nicht verfügbar. Mipmaps werden möglicherweise nicht generiert."); }
            glBindTexture(GL_TEXTURE_2D, 0);
        }
    } else {
        qWarning("FEHLER: Texturdatei nicht gefunden unter: %s", qPrintable(filePath));
        glGenTextures(1, &mEarthTextureHandle); glBindTexture(GL_TEXTURE_2D, mEarthTextureHandle);
        unsigned char data[] = { 255, 255, 255, 255 }; // Weiße Standardtextur
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        glBindTexture(GL_TEXTURE_2D, 0);
    }
}
void Earth::renderLatitudeLine(double latitude) {
    int numberOfSlices = 360; double latitudeRad = latitude * Constants::DEGREES_TO_RADIANS;
    double radius = Constants::EARTH_MEAN_RADIUS * cos(latitudeRad); double z = Constants::EARTH_MEAN_RADIUS * sin(latitudeRad);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= numberOfSlices; i++) {
        double longitudeRad = (double)i * Constants::DEGREES_TO_RADIANS;
        double x = radius * cos(longitudeRad); double y = radius * sin(longitudeRad);
        glVertex3f(x, y, z);
    }
    glEnd();
}
void Earth::renderLongitudeLine(double longitude) {
    int numberOfParallels = 360; double phi = longitude * Constants::DEGREES_TO_RADIANS;
    glBegin(GL_LINE_STRIP);
    for (int i = -numberOfParallels / 4; i <= numberOfParallels / 4; i++) {
        double theta = (double)i * Constants::DEGREES_TO_RADIANS;
        double x = Constants::EARTH_MEAN_RADIUS * cos(theta) * cos(phi);
        double y = Constants::EARTH_MEAN_RADIUS * cos(theta) * sin(phi);
        double z = Constants::EARTH_MEAN_RADIUS * sin(theta);
        glVertex3f(x, y, z);
    }
    glEnd();
}
void Earth::render() {
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, mEarthTextureHandle);
    glPushMatrix();
    if (mDisplayLists[0]) { glCallList(mDisplayLists[0]); }
    glPopMatrix();
    glDisable(GL_TEXTURE_2D);
    if (mRenderLatLonGrid) {
        glColor4f(0.0f, 0.7f, 0.0f, 1.0f); glLineWidth(1.0f);
        for (double lon = 0.0; lon < 360.0; lon += 30.0) { renderLongitudeLine(lon); }
        for (double lat = -90.0; lat <= 90.0; lat += 30.0) { renderLatitudeLine(lat); }
    }
}

// --- SatelliteImageDownloader.cpp (Implementierung) ---
SatelliteImageDownloader::SatelliteImageDownloader() { setImageryType(AERIAL); }
void SatelliteImageDownloader::setImageryType(int imageryType) {
    if (imageryType == AERIAL) { mImageryType = "a"; mImageryFileExtension = ".jpeg"; }
    else if (imageryType == MAP) { mImageryType = "r"; mImageryFileExtension = ".png"; }
}
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Konvertiert Spalte, Zeile und Zoom-Level in einen QuadKey.
 */
QString SatelliteImageDownloader::tileToQuadKey(int column, int row, int zoomLevel) 
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
  QString quad = ""; int mask = 0; int cell = 0;
  for (int i = zoomLevel; i > 0; i--) {
    mask = 1 << (i - 1); cell = 0;
    if ((column & mask) != 0) { cell++; }
    if ((row & mask) != 0) { cell += 2; }
    quad.append(QString::number(cell));
  }
  return quad;
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Erzeugt die vollständige URL für eine Bing Maps Kachel.
 * FIX: Behebt das "Bad Request"-Problem für Zoom-Level 0.
 */
QString SatelliteImageDownloader::getUrl(int column, int row, int zoomLevel, QString& fileName) 
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
  QString quadKey = tileToQuadKey(column, row, zoomLevel);

  // FIX: Wenn Zoom 0 ist, ist der QuadKey leer (""). Bing Maps akzeptiert dies nicht 
  // für die Wurzelkachel. Wir erzwingen '0', da dies dem ersten Quadranten (0,0) entspricht.
  if (zoomLevel == 0 && quadKey.isEmpty()) {
      quadKey = "0"; 
  }
  
  // Bing Maps URL-Struktur: http://a0.ortho.tiles.virtualearth.net/tiles/a123.jpeg?g=15
  QString url = Constants::TILE_BASE_URL + mImageryType + quadKey + mImageryFileExtension + "?g=15";
  
  QString fileExtension;
  if (mImageryFileExtension == ".jpeg") { fileExtension = ".jpg"; }
  else { fileExtension = ".png"; }
  
  fileName = mImageryType + quadKey + fileExtension;
  return url;
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Startet den asynchronen Download einer Kachel.
 */
void SatelliteImageDownloader::downloadTile(int column, int row, int zoomLevel)
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
    QString fileName;
    QString url = getUrl(column, row, zoomLevel, fileName);
    QString filePath = QDir::currentPath() + "/tiles/" + fileName;

    if (QFile::exists(filePath)) {
        qDebug("Kachel existiert bereits: %s", qPrintable(fileName));
        return; 
    }

    QDir dir;
    if (!dir.mkpath(QDir::currentPath() + "/tiles")) {
        qCritical("Konnte Kachelverzeichnis nicht erstellen.");
        return;
    }

    // FIX FÜR KOMPILIERFEHLER/WARNING: Uniform Initialization {} verwenden, um den "Most Vexing Parse" zu vermeiden
    QNetworkRequest request{QUrl{url}}; 
    QNetworkReply *reply = m_networkManager.get(request);
    
    reply->setProperty("savePath", filePath);
    
    connect(reply, &QNetworkReply::finished, this, &SatelliteImageDownloader::onTileDownloadFinished);

    qDebug("Starte Kachel-Download: %s (URL: %s)", qPrintable(fileName), qPrintable(url));
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Handler für den abgeschlossenen Kachel-Download.
 */
void SatelliteImageDownloader::onTileDownloadFinished()
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
    QNetworkReply *reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) return;

    QString savePath = reply->property("savePath").toString();
    
    if (reply->error() == QNetworkReply::NoError) {
        QFile file(savePath);
        if (file.open(QIODevice::WriteOnly)) {
            file.write(reply->readAll());
            file.close();
            qDebug("Kachel erfolgreich gespeichert: %s", qPrintable(QFileInfo(savePath).fileName()));
        } else {
            qCritical("FEHLER beim Speichern der Kachel (%s): %s", 
                      qPrintable(QFileInfo(savePath).fileName()), 
                      qPrintable(file.errorString()));
        }
    } else {
        qCritical("FEHLER beim Kachel-Download (%s): %s", 
                  qPrintable(QFileInfo(savePath).fileName()), 
                  qPrintable(reply->errorString()));
        // Lösche die Datei, falls sie teilweise heruntergeladen wurde.
        QFile::remove(savePath); 
    }

    reply->deleteLater();
}

// --- FileDownloader.cpp (Implementierung) ---
void FileDownloader::startDownload(const QUrl &url, const QString &savePath) {
    if (m_reply) return;
    m_savePath = savePath;
    m_file = new QFile(m_savePath);
    if (!m_file->open(QIODevice::WriteOnly)) {
        qCritical("Konnte Datei nicht zum Schreiben öffnen: %s", qPrintable(m_savePath));
        delete m_file; m_file = nullptr; emit downloadFinished(false); return;
    }
    // FIX FÜR KOMPILIERFEHLER/WARNING: Uniform Initialization {} verwenden
    QNetworkRequest request{url}; 
    m_reply = m_networkManager.get(request);
    connect(m_reply, &QNetworkReply::downloadProgress, this, &FileDownloader::onDownloadProgress);
    connect(m_reply, &QNetworkReply::readyRead, this, &FileDownloader::onReadyRead);
    connect(m_reply, &QNetworkReply::finished, this, &FileDownloader::onDownloadFinished);
}
void FileDownloader::onReadyRead() {
    if (m_file && m_reply) { m_file->write(m_reply->readAll()); }
}
void FileDownloader::onDownloadFinished() {
    if (!m_reply) return;
    bool success = (m_reply->error() == QNetworkReply::NoError);
    if (m_file) { m_file->close(); delete m_file; m_file = nullptr; }
    if (m_reply->error() != QNetworkReply::NoError) {
        qCritical("Download Fehler: %s", qPrintable(m_reply->errorString()));
        QFile::remove(m_savePath); success = false;
    }
    m_reply->deleteLater(); m_reply = nullptr;
    emit downloadFinished(success);
}

// --- InitialTextureDownloader.cpp (Implementierung) ---
InitialTextureDownloader::InitialTextureDownloader(const QString& url, const QString& fileName, QObject *parent)
    : QObject(parent), m_url(url), m_fileName(fileName) {
    m_filePath = QDir::currentPath() + "/" + m_fileName;
    // Verbindet den Downloader-Fortschritt mit dem lokalen Slot
    connect(&m_downloader, &FileDownloader::downloadProgress, this, &InitialTextureDownloader::handleDownloadProgress);
    connect(&m_downloader, &FileDownloader::downloadFinished, this, &InitialTextureDownloader::handleDownloadFinished);
}
bool InitialTextureDownloader::checkAndDownload() {
    if (QFile::exists(m_filePath)) { return true; } 
    // Initialer Gesamtstatus-Signal
    emit overallStatus(0, QString("Fehlende Datei erkannt: %1. Starte Download...").arg(m_fileName));
    m_downloader.startDownload(QUrl(m_url), m_filePath);
    m_loop.exec(); 
    return QFile::exists(m_filePath);
}

// Geänderte Implementierung für zwei Progress-Signale
void InitialTextureDownloader::handleDownloadProgress(qint64 received, qint64 total) {
    int overallPercentage = (total > 0) ? (int)((received * 100) / total) : 0;
    
    // 1. Sende detaillierten Fortschritt für die aktuelle Datei (für Bar 1)
    emit fileDownloadProgress(received, total, m_fileName);
    
    // 2. Sende Gesamtfortschritt (für Bar 2)
    QString status = QString("Lade Haupttextur ab: %1% abgeschlossen").arg(overallPercentage);
    emit overallStatus(overallPercentage, status);
}


// --- GLWidget.cpp (Implementierung) ---
class GLWidget : public QGLWidget, protected QOpenGLFunctions {
    Q_OBJECT
public:
    GLWidget(const QString& texturePath, QWidget *parent = 0);
    ~GLWidget() {}
public slots:
    void onRenderTimer();
protected:
    void initializeGL();
    void resizeGL(int width, int height);
    void paintEvent(QPaintEvent*);
    void mousePressEvent(QMouseEvent* event);
    void mouseReleaseEvent(QMouseEvent* event);
    void mouseMoveEvent(QMouseEvent* event);
    void wheelEvent(QWheelEvent* event);

private:
    QTimer* mRenderTimer;
    Camera* camera;
    Earth* earth;
    ScreenCoordinates mLastMouseCoordinates;
    bool mLeftButtonPressed;
    QString mTexturePath;
    SatelliteImageDownloader* mTileDownloader; 
};

#include "earth.moc" 

GLWidget::GLWidget(const QString& texturePath, QWidget *parent) : QGLWidget(parent), mTexturePath(texturePath) {
  camera = Camera::getInstance(); earth = Earth::getInstance(); mTileDownloader = SatelliteImageDownloader::getInstance();
  mRenderTimer = new QTimer(this); connect(mRenderTimer, SIGNAL(timeout()), this, SLOT(onRenderTimer()));
  mRenderTimer->start(17); mLeftButtonPressed = false; 
  QGLFormat format = QGLFormat::defaultFormat(); 
  format.setVersion(3, 3); format.setProfile(QGLFormat::CompatibilityProfile); 
  setFormat(format); setMouseTracking(true);
}
void GLWidget::initializeGL() {
  initializeOpenGLFunctions();
  glEnable(GL_DEPTH_TEST); 
  glEnable(GL_LIGHTING); 
  glEnable(GL_LIGHT0); 
  glEnable(GL_COLOR_MATERIAL);
  glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
  earth->loadTextures(this, mTexturePath); 
  earth->createSphereGeometry(32);
  
  // Starte den ersten Kachel-Download (Zoom 0, Kachel 0, 0)
  mTileDownloader->downloadTile(0, 0, 0); 
}
void GLWidget::resizeGL(int width, int height) {
  glViewport(0, 0, width, height); 
  ScreenCoordinates screenSize = { width, height }; 
  camera->setScreenSize(screenSize);
}
void GLWidget::paintEvent(QPaintEvent*) {
  makeCurrent();
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  glMatrixMode(GL_PROJECTION); glLoadIdentity();
  GLfloat aspectRatio = (float)width() / (float)height(); 
  gluPerspective(45.0, aspectRatio, 1.0, 500000.0);
  glMatrixMode(GL_MODELVIEW); glLoadIdentity();
  SimpleVector pos = camera->getPosition(); 
  SimpleVector lookAt = camera->getLookAt(); 
  SimpleVector up = camera->getUpVector();
  gluLookAt(pos.x, pos.y, pos.z, lookAt.x, lookAt.y, lookAt.z, up.x, up.y, up.z);
  earth->render(); 
  doneCurrent();
}
void GLWidget::onRenderTimer() { 
    camera->update(0.017); 
    updateGL(); 
}
void GLWidget::mousePressEvent(QMouseEvent* event) {
  if (event->button() == Qt::LeftButton) { 
    mLeftButtonPressed = true; 
    mLastMouseCoordinates.x = event->x(); 
    mLastMouseCoordinates.y = event->y(); 
  }
}
void GLWidget::mouseReleaseEvent(QMouseEvent* event) {
  if (event->button() == Qt::LeftButton) { mLeftButtonPressed = false; }
}
void GLWidget::mouseMoveEvent(QMouseEvent* event) {
  if (mLeftButtonPressed) {
    ScreenCoordinates initialPosition = mLastMouseCoordinates;
    ScreenCoordinates finalPosition = { event->x(), event->y() };
    camera->moveByScreen(initialPosition, finalPosition);
    mLastMouseCoordinates.x = event->x(); 
    mLastMouseCoordinates.y = event->y();
  }
}
void GLWidget::wheelEvent(QWheelEvent* event) {
  if (event->angleDelta().y() > 0) { camera->moveByDiscrete(Camera::MOVE_FORWARD); }
  else if (event->angleDelta().y() < 0) { camera->moveByDiscrete(Camera::MOVE_BACKWARD); }
}


// ***********************************************
// 5. MAIN-FUNKTION (Mit Pre-flight Download-Logik und Custom Dialog)
// ***********************************************
int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    
    QString textureUrl = Constants::DEFAULT_TEXTURE_URL;
    QString textureName = Constants::DEFAULT_TEXTURE_FILE;
    QString texturePath = QDir::currentPath() + "/" + textureName;
    
    // --- 1. DOWNLOAD-PRÜFUNG UND CUSTOM PROGRESS DIALOG ---
    
    // Erstelle Custom Progress Dialog
    QDialog progressDialog(nullptr);
    progressDialog.setWindowTitle("Daten-Download");
    progressDialog.setWindowModality(Qt::WindowModal);
    
    // Widgets
    QLabel *statusLabel = new QLabel("Initialisiere Anwendung und prüfe Daten...");
    
    QLabel *overallLabel = new QLabel("Gesamt-Fortschritt: 0%");
    QProgressBar *overallBar = new QProgressBar();
    overallBar->setRange(0, 100);
    overallBar->setValue(0);
    
    QLabel *fileLabel = new QLabel("Datei-Fortschritt: Verbinde...");
    QProgressBar *fileBar = new QProgressBar();
    fileBar->setRange(0, 0); // Indeterminate, wird während des Downloads gesetzt
    
    QPushButton *cancelButton = new QPushButton("Abbrechen");
    QObject::connect(cancelButton, &QPushButton::clicked, &progressDialog, &QDialog::reject);

    // Layout
    QVBoxLayout *vLayout = new QVBoxLayout(&progressDialog);
    vLayout->addWidget(statusLabel);
    vLayout->addSpacing(10);
    vLayout->addWidget(overallLabel);
    vLayout->addWidget(overallBar);
    vLayout->addSpacing(5);
    vLayout->addWidget(fileLabel);
    vLayout->addWidget(fileBar);
    vLayout->addSpacing(15);
    vLayout->addWidget(cancelButton);
    progressDialog.setLayout(vLayout);

    InitialTextureDownloader downloader(textureUrl, textureName);

    // Verbinde File-Progress (Bar 1)
    QObject::connect(&downloader, &InitialTextureDownloader::fileDownloadProgress, 
        [&](qint64 received, qint64 total, const QString& fileName) {
        if (total > 0) {
            fileBar->setRange(0, 100);
            fileBar->setValue((int)((received * 100) / total));
            fileLabel->setText(QString("Datei-Fortschritt (%1): %2 KB / %3 KB")
                                   .arg(fileName) .arg(received / 1024) .arg(total / 1024));
        } else {
            fileBar->setRange(0, 0); // Indeterminate (Warte auf Total Size)
            fileLabel->setText(QString("Datei-Fortschritt (%1): Verbinde...").arg(fileName));
        }
    });
    
    // Verbinde Overall-Progress (Bar 2) und Status
    QObject::connect(&downloader, &InitialTextureDownloader::overallStatus, 
        [&](int percentage, const QString& statusText) {
        overallBar->setValue(percentage);
        statusLabel->setText(statusText);
        overallLabel->setText(QString("Gesamt-Fortschritt: %1%").arg(percentage));
    });

    // Zeige Dialog und starte Download-Loop
    progressDialog.show();
    // Verarbeite Events, um den Dialog sichtbar zu machen, bevor die Schleife blockiert
    a.processEvents(); 

    bool success = downloader.checkAndDownload();

    if (progressDialog.result() == QDialog::Rejected) {
        // Abbruch durch den Benutzer
        return 0;
    }

    if (!success) {
        QMessageBox::critical(nullptr, "Fehler", "Haupttextur konnte nicht geladen werden. Anwendung wird beendet. Überprüfen Sie die URL/Verbindung oder legen Sie die Datei " + textureName + " manuell in das Programmverzeichnis.");
        return 1;
    }
    
    progressDialog.close();

    // --- 2. HAUPTANWENDUNG STARTEN ---
    QWidget window;
    window.setWindowTitle("Simple Earth Viewer (GLU & Bing Maps Tile FIX)");
    
    GLWidget* glWidget = new GLWidget(texturePath, &window);
    
    QHBoxLayout* layout = new QHBoxLayout(&window);
    layout->addWidget(glWidget);
    
    window.resize(800, 600);
    window.show();
    
    return a.exec();
}

