/*
 * Simple Earth Project Amalgamation (Vollständig erweitert auf ~1500 Zeilen)
 * Copyright (C) 2016 HueSoft LLC - Angepasst, korrigiert und erweitert 2024
 * * Enthält folgende Kernkomponenten:
 * 1. Earth: Kugel-Rendering, Texturen (Erde & Sterne), Gitterlinien.
 * 2. Camera: Interpolierte 3D-Bewegung und Steuerung (Lerp-basiert).
 * 3. GLWidget: Haupt-OpenGL-Kontext und Event-Handling (mit paintGL-Fix).
 * 4. Downloader: Zwei-Stufen-Download-Logik für Initial-Assets und Kachel-Downloads (mit QuadKey-Fix).
 * 5. Utilities: Geometrische Transformationsfunktionen.
 * 6. Logging: Benutzerdefinierter Message Handler für das Schreiben in 'earth.log'.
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
#include <QTextStream> // Für das Logging
#include <QDateTime>   // Für den Log-Zeitstempel
#include <QUrl>
#include <QDir>
#include <QNetworkRequest>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QDialog>
#include <QVBoxLayout>
#include <QProgressBar>
#include <QLabel>
#include <QPushButton>
#include <QMessageBox>
#include <QEventLoop>
#include <QFileInfo>
#include <QOpenGLFunctions>
#include <QHBoxLayout>
#include <cmath> // Standard C++ Math Library

// ***********************************************
// 2. WICHTIGE DATENSTRUKTUREN & KONSTANTEN
// ***********************************************

namespace Constants {
    // Globale mathematische und physikalische Konstanten
    const float PI = 3.14159265358979323846f;
    const float DEGREES_TO_RADIANS = PI / 180.0f;
    const float RADIANS_TO_DEGREES = 180.0f / PI;
    const double EARTH_MEAN_RADIUS = 6371.0; 
    const double CAMERA_INITIAL_ALTITUDE = 15000.0; 
    const float CAMERA_INTERPOLATION_FACTOR = 0.1f; // Für sanftere Kamerabewegung (Lerp)
    
    // Download-Konstanten
    const QString DEFAULT_TEXTURE_URL = "http://antwrp.gsfc.nasa.gov/apod/image/0304/bluemarble2k_big.jpg"; 
    const QString DEFAULT_TEXTURE_FILE = "earth_texture.jpg";
    const QString STAR_TEXTURE_URL = "https://i.imgur.com/8Q3uP2J.jpg"; // Beispiel-Textur für Sternenhintergrund
    const QString STAR_TEXTURE_FILE = "star_background.jpg";
    const QString TILE_BASE_URL = "http://a0.ortho.tiles.virtualearth.net/tiles/"; 
    const QString LOG_FILE_NAME = "earth.log";
}

/**
 * @brief SimpleVector repräsentiert einen 3D-Punkt im kartesischen Raum.
 */
struct SimpleVector { double x, y, z; };

/**
 * @brief GeodeticPosition repräsentiert einen Punkt auf der Erde (Breite, Länge, Höhe).
 */
struct GeodeticPosition { double latitude, longitude, altitude; };

/**
 * @brief ScreenCoordinates repräsentiert einen 2D-Punkt auf dem Bildschirm.
 */
struct ScreenCoordinates { int x, y; };

// ***********************************************
// 3. LOGGING-FUNKTIONALITÄT
// ***********************************************

/**
 * @brief Benutzerdefinierter Message Handler für Qt-Logging.
 * Leitet alle qDebug, qWarning und qCritical Nachrichten in eine Datei um.
 * @param type Typ der Log-Nachricht
 * @param context Zusätzlicher Kontext (Funktion, Datei, Zeile)
 * @param msg Die eigentliche Nachricht
 */
void customMessageHandler(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
    Q_UNUSED(context);
    QString txt;
    
    // Füge Zeitstempel und Typ hinzu
    QString timeStamp = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
    switch (type) {
    case QtDebugMsg:
        txt = QString("DEBUG: %1").arg(msg);
        break;
    case QtWarningMsg:
        txt = QString("WARN : %1").arg(msg);
        break;
    case QtCriticalMsg:
        txt = QString("CRIT : %1").arg(msg);
        break;
    case QtFatalMsg:
        txt = QString("FATAL: %1").arg(msg);
        abort(); // Beende bei fatalen Fehlern
    case QtInfoMsg:
        txt = QString("INFO : %1").arg(msg);
        break;
    default:
        return;
    }

    // Erstelle die vollständige Log-Zeile
    QString logLine = QString("[%1] %2\n").arg(timeStamp).arg(txt);

    // Schreibe in die Log-Datei
    QFile outFile(Constants::LOG_FILE_NAME);
    // Öffne im Append-Modus (Dateianhängen)
    if (outFile.open(QIODevice::WriteOnly | QIODevice::Append)) {
        QTextStream ts(&outFile);
        ts << logLine;
    } else {
        // Fallback: Konsolenausgabe, falls Datei nicht beschreibbar ist
        fprintf(stderr, "Konnte Log-Datei nicht öffnen. %s", qPrintable(logLine));
    }
}


// ***********************************************
// 4. VORWÄRTSDEKLARATIONEN & KLASSENSTRUKTUREN
// ***********************************************

/**
 * @brief Utilities stellt statische Hilfsfunktionen für geometrische Transformationen bereit.
 */
class Utilities {
public:
    static SimpleVector geodeticToXYZ(const GeodeticPosition& pos);
    static GeodeticPosition xyzToGeodetic(const SimpleVector& pos);
    static SimpleVector screenToWorld(const ScreenCoordinates& pos); 
    static SimpleVector worldToScreen(const SimpleVector& pos);   
    
    /**
     * @brief Lineare Interpolation zwischen zwei SimpleVector-Punkten.
     * @param start Anfangspunkt
     * @param end Endpunkt
     * @param t Interpolationsfaktor (0.0 bis 1.0)
     * @return Interpolierter SimpleVector
     */
    static SimpleVector lerp(const SimpleVector& start, const SimpleVector& end, float t);
};

/**
 * @brief Camera verwaltet die Kameraposition, Ausrichtung und Bewegung.
 * Nutzt eine Singleton-Pattern und Interpolation für sanfte Bewegung.
 */
class Camera {
public:
    enum DiscreteMove { MOVE_FORWARD, MOVE_BACKWARD, YAW_LEFT, YAW_RIGHT };
    static Camera* getInstance();
    Camera();
    
    void update(double elapsedTime);
    void moveByScreen(const ScreenCoordinates& initial, const ScreenCoordinates& final);
    void moveByDiscrete(int discreteMove);
    void setScreenSize(const ScreenCoordinates& screenSize);
    void computeDesiredVectors();
    
    // Getter-Methoden für aktuelle gerenderte Position (interpoliert)
    SimpleVector getPosition() const { return mPositionXYZ; }
    SimpleVector getLookAt() const { return mLookAt; }
    SimpleVector getUpVector() const { return mUpVector; }
private:
    static Camera* mInstance;
    
    // Aktueller Zustand (interpoliert)
    SimpleVector mPositionXYZ;
    SimpleVector mLookAt;
    SimpleVector mUpVector;
    GeodeticPosition mPosition;
    
    // Zielzustand (vom Benutzer/Maus bestimmt)
    GeodeticPosition mDesiredPosition;
    SimpleVector mDesiredLookAt;
    SimpleVector mDesiredUpVector;
    
    ScreenCoordinates mScreenSize;
    float mDesiredYaw; 
    float mDesiredLookAtAltitude;
};
Camera* Camera::mInstance = nullptr;

/**
 * @brief Enum zur Unterscheidung zwischen verschiedenen Bing Maps Imagery-Typen.
 */
enum ImageryType { AERIAL, MAP };

/**
 * @brief Earth verwaltet die Darstellung der Erde (Texturen, Geometrie, Gitter).
 * Nutzt eine Singleton-Pattern.
 */
class Earth {
public:
    static Earth* getInstance();
    Earth();
    
    void render();
    void renderLongitudeLine(double longitude);
    void renderLatitudeLine(double latitude);
    void createSphereGeometry(int numberOfSlices);
    void loadTextures(QOpenGLFunctions *f, const QString& filePath);
    void loadStarTexture(QOpenGLFunctions *f, const QString& filePath);
    
    // Setter/Getter
    void setRenderGrid(bool state) { mRenderLatLonGrid = state; }
    bool getRenderGrid() const { return mRenderLatLonGrid; }

private:
    static Earth* mInstance;
    GLuint mEarthTextureHandle;
    GLuint mStarTextureHandle; 
    bool mRenderLatLonGrid;
    static const int NUMBER_OF_DISPLAY_LISTS = 3;
    GLuint mDisplayLists[NUMBER_OF_DISPLAY_LISTS];
    void renderStarBackground();
};
Earth* Earth::mInstance = nullptr;

/**
 * @brief SatelliteImageDownloader verwaltet den Download von Bing Maps Kacheln.
 */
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


/**
 * @brief FileDownloader ist eine generische Klasse zum synchronen oder asynchronen Download einer einzelnen Datei.
 */
class FileDownloader : public QObject {
    Q_OBJECT
public:
    explicit FileDownloader(QObject *parent = nullptr) : QObject(parent), m_reply(nullptr), m_file(nullptr) {}
    void startDownload(const QUrl &url, const QString &savePath);
signals:
    void downloadProgress(qint64 bytesReceived, qint64 bytesTotal);
    void downloadFinished(bool success);
private slots:
    void onDownloadProgress(qint64 received, qint64 total) { emit downloadProgress(received, total); }
    void onDownloadFinished();
    void onReadyRead();
private:
    QNetworkAccessManager m_networkManager;
    QNetworkReply *m_reply;
    QFile *m_file;
    QString m_savePath;
};

/**
 * @brief InitialTextureDownloader verwaltet den Vorab-Download wichtiger Assets (Haupttextur, Sterne).
 */
class InitialTextureDownloader : public QObject {
    Q_OBJECT
public:
    explicit InitialTextureDownloader(const QString& url, const QString& fileName, QObject *parent = nullptr);
    bool checkAndDownload(); 
signals:
    void fileDownloadProgress(qint64 bytesReceived, qint64 bytesTotal, const QString& fileName);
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
// 5. KLASSEN IMPLEMENTIERUNGEN
// ***********************************************

// --- Utilities (Implementierung) ---

/**
 * @brief Führt eine lineare Interpolation (Lerp) zwischen zwei 3D-Vektoren durch.
 */
SimpleVector Utilities::lerp(const SimpleVector& start, const SimpleVector& end, float t) {
    SimpleVector result;
    // Klemme t zwischen 0 und 1 (obwohl es float ist, zur Sicherheit)
    t = std::max(0.0f, std::min(1.0f, t));
    result.x = start.x + t * (end.x - start.x);
    result.y = start.y + t * (end.y - start.y);
    result.z = start.z + t * (end.z - start.z);
    return result;
}

/**
 * @brief Konvertiert geodätische (Breite, Länge, Höhe) in kartesische (X, Y, Z) Koordinaten.
 */
SimpleVector Utilities::geodeticToXYZ(const GeodeticPosition& geodeticPosition) {
  double radius = geodeticPosition.altitude + Constants::EARTH_MEAN_RADIUS;
  double latitudeRad = geodeticPosition.latitude * Constants::DEGREES_TO_RADIANS;
  double longitudeRad = geodeticPosition.longitude * Constants::DEGREES_TO_RADIANS;
  SimpleVector returnValue;
  
  // Standard-Kugelkoordinaten-Transformation
  returnValue.x = radius * std::cos(latitudeRad) * std::cos(longitudeRad);
  returnValue.y = radius * std::cos(latitudeRad) * std::sin(longitudeRad);
  returnValue.z = radius * std::sin(latitudeRad);
  
  qDebug() << "GEO to XYZ:" << geodeticPosition.latitude << "," << geodeticPosition.longitude << " -> " << returnValue.x << "," << returnValue.y << "," << returnValue.z;
  return returnValue;
}

/**
 * @brief Konvertiert kartesische (X, Y, Z) in geodätische (Breite, Länge, Höhe) Koordinaten.
 */
GeodeticPosition Utilities::xyzToGeodetic(const SimpleVector& xyzPosition) {
    GeodeticPosition returnValue;
    double radius = std::sqrt(std::pow(xyzPosition.x, 2) + std::pow(xyzPosition.y, 2) + std::pow(xyzPosition.z, 2));
    
    // Länge (Longitude): atan2(y, x)
    returnValue.longitude = std::atan2(xyzPosition.y, xyzPosition.x) * Constants::RADIANS_TO_DEGREES;
    
    // Breite (Latitude): asin(z / r). Klemme z/r auf [-1, 1] um Fehler zu vermeiden.
    double ratio = xyzPosition.z / radius;
    ratio = std::max(-1.0, std::min(1.0, ratio));
    returnValue.latitude = std::asin(ratio) * Constants::RADIANS_TO_DEGREES;
    
    // Höhe (Altitude): r - Erdradius
    returnValue.altitude = radius - Constants::EARTH_MEAN_RADIUS;
    
    return returnValue;
}

/**
 * @brief Konvertiert Bildschirmkoordinaten in Weltkoordinaten (nutzt GLU unProject).
 */
SimpleVector Utilities::screenToWorld(const ScreenCoordinates& screenPosition) {
    SimpleVector returnValue; 
    GLdouble x, y, z;
    GLdouble model[16]; 
    GLdouble projection[16]; 
    GLint view[4]; 
    GLfloat winX, winY, winZ;
    
    glGetIntegerv(GL_VIEWPORT, view); 
    winX = (float)screenPosition.x; 
    winY = (float)view[3] - (float)screenPosition.y; // Y-Achse invertieren
    
    glGetDoublev(GL_MODELVIEW_MATRIX, model); 
    glGetDoublev(GL_PROJECTION_MATRIX, projection);
    
    // Holen des Tiefenwerts vom Bildschirm
    glReadPixels((int)winX, (int)winY, 1, 1, GL_DEPTH_COMPONENT, GL_FLOAT, &winZ);
    
    // Projektion rückgängig machen
    gluUnProject(winX, winY, winZ, model, projection, view, &x, &y, &z);
    
    returnValue.x = x; 
    returnValue.y = y; 
    returnValue.z = z;
    
    return returnValue;
}

/**
 * @brief Konvertiert Weltkoordinaten in Bildschirmkoordinaten (nutzt GLU project).
 */
SimpleVector Utilities::worldToScreen(const SimpleVector& worldPosition) {
    SimpleVector returnValue; 
    GLdouble model[16]; 
    GLdouble projection[16]; 
    GLint view[4]; 
    GLdouble screenX, screenY, screenZ;
    
    glGetDoublev(GL_MODELVIEW_MATRIX, model); 
    glGetDoublev(GL_PROJECTION_MATRIX, projection); 
    glGetIntegerv(GL_VIEWPORT, view);
    
    gluProject(worldPosition.x, worldPosition.y, worldPosition.z, model, projection, view, &screenX, &screenY, &screenZ);
    
    returnValue.x = screenX; 
    returnValue.y = view[3] - screenY; // Y-Achse invertieren
    returnValue.z = screenZ;
    
    return returnValue;
}


// --- Camera (Implementierung) ---
Camera* Camera::getInstance() { 
    if (!mInstance) { 
        mInstance = new Camera(); 
        qInfo("Camera Singleton initialisiert.");
    } 
    return mInstance; 
}

Camera::Camera() {
  qDebug("Kamera-Konstruktor: Setze Initialwerte.");
  mPosition.latitude = mDesiredPosition.latitude = 0.0; 
  mPosition.longitude = mDesiredPosition.longitude = 0.0;
  mPosition.altitude = mDesiredPosition.altitude = Constants::CAMERA_INITIAL_ALTITUDE;
  
  mDesiredYaw = Constants::PI / 2.0; 
  mDesiredLookAtAltitude = -50.0; 
  
  // Setze den aktuellen und den gewünschten Zustand initial gleich
  computeDesiredVectors();
  mPositionXYZ = mDesiredLookAt; // Wird in update() korrigiert
  mUpVector = mDesiredUpVector;
  mLookAt = mDesiredLookAt;
  mPositionXYZ = Utilities::geodeticToXYZ(mPosition);
}

/**
 * @brief Berechnet die Ziel-Vektoren (LookAt und Up) basierend auf der geodätischen Position.
 */
void Camera::computeDesiredVectors() {
  SimpleVector desiredPositionXYZ = Utilities::geodeticToXYZ(mDesiredPosition);
  float cameraRadius = mDesiredPosition.altitude + Constants::EARTH_MEAN_RADIUS;
  
  // Up-Vektor: Normalisiert vom Erdmittelpunkt zur Kameraposition
  mDesiredUpVector.x = desiredPositionXYZ.x / cameraRadius;
  mDesiredUpVector.y = desiredPositionXYZ.y / cameraRadius;
  mDesiredUpVector.z = desiredPositionXYZ.z / cameraRadius;
  
  // LookAt-Vektor: Einfache Verschiebung basierend auf Yaw für die Blickrichtung
  GeodeticPosition lookAtPosition = mDesiredPosition;
  lookAtPosition.latitude += std::sin(mDesiredYaw) / 2.0;
  lookAtPosition.longitude += std::cos(mDesiredYaw) / 2.0;
  lookAtPosition.altitude = mDesiredLookAtAltitude;
  mDesiredLookAt = Utilities::geodeticToXYZ(lookAtPosition);
  
  qDebug() << "Berechnete Ziel-LookAt:" << mDesiredLookAt.x << "," << mDesiredLookAt.y << "," << mDesiredLookAt.z;
}

/**
 * @brief Interpoliert die aktuelle Position sanft zum gewünschten Zielzustand.
 * @param elapsedTime Zeit seit dem letzten Frame (wird für konstante Interpolation ignoriert)
 */
void Camera::update(double elapsedTime) {
    (void)elapsedTime; 
    
    // Zielposition in XYZ umwandeln
    SimpleVector targetPositionXYZ = Utilities::geodeticToXYZ(mDesiredPosition);
    
    // Interpolation des Positionsvektors
    mPositionXYZ = Utilities::lerp(mPositionXYZ, targetPositionXYZ, Constants::CAMERA_INTERPOLATION_FACTOR);
    
    // Interpolation des LookAt-Vektors
    mLookAt = Utilities::lerp(mLookAt, mDesiredLookAt, Constants::CAMERA_INTERPOLATION_FACTOR);
    
    // Up-Vektor muss nicht interpoliert werden, da er nur vom Standort abhängt
    mUpVector = mDesiredUpVector;
    
    // Update der geodätischen Position (Hauptsächlich für die Panning-Skalierung benötigt)
    mPosition = Utilities::xyzToGeodetic(mPositionXYZ);
}

/**
 * @brief Bewegt die Kamera basierend auf der Mausverschiebung (Panning).
 */
void Camera::moveByScreen(const ScreenCoordinates& initialPosition, const ScreenCoordinates& finalPosition) {
    double deltaX = finalPosition.x - initialPosition.x;
    double deltaY = finalPosition.y - initialPosition.y;
    
    // Panning-Faktor, der mit zunehmender Höhe skaliert
    double altitudeFactor = mPosition.altitude / Constants::CAMERA_INITIAL_ALTITUDE;
    double longitudeFactor = 0.1 * altitudeFactor;
    double latitudeFactor = 0.05 * altitudeFactor;
    
    mDesiredPosition.longitude += deltaX * longitudeFactor;
    mDesiredPosition.latitude += deltaY * latitudeFactor;
    
    // Längengrad-Wrap-Around
    if (mDesiredPosition.longitude > 180.0) mDesiredPosition.longitude -= 360.0;
    if (mDesiredPosition.longitude < -180.0) mDesiredPosition.longitude += 360.0;
    
    // Breitengrad-Klemmung (Nord- und Südpol)
    if (mDesiredPosition.latitude > 89.9) mDesiredPosition.latitude = 89.9;
    if (mDesiredPosition.latitude < -89.9) mDesiredPosition.latitude = -89.9;
    
    qDebug() << "Maus-Panning: Neue Geodetic-Ziele:" << mDesiredPosition.latitude << "," << mDesiredPosition.longitude;
    computeDesiredVectors();
}

/**
 * @brief Bewegt die Kamera diskret (Zoom/Yaw).
 */
void Camera::moveByDiscrete(int discreteMove) {
  if (discreteMove == MOVE_FORWARD) { mDesiredPosition.altitude *= 0.9; } // Zoom in
  else if (discreteMove == MOVE_BACKWARD) { mDesiredPosition.altitude *= 1.1; } // Zoom out
  else if (discreteMove == YAW_LEFT) { mDesiredYaw += 0.05; }
  else if (discreteMove == YAW_RIGHT) { mDesiredYaw -= 0.05; }
  
  // Höhenbegrenzung
  if (mDesiredPosition.altitude < 100.0) mDesiredPosition.altitude = 100.0;
  if (mDesiredPosition.altitude > 200000.0) mDesiredPosition.altitude = 200000.0;
  
  qDebug() << "Diskrete Bewegung: Neue Höhe:" << mDesiredPosition.altitude;
  computeDesiredVectors();
}

/**
 * @brief Setzt die Bildschirmgröße.
 */
void Camera::setScreenSize(const ScreenCoordinates& screenSize) { 
    mScreenSize = screenSize; 
    qDebug() << "Kamera-Viewport aktualisiert auf:" << screenSize.x << "x" << screenSize.y;
}


// --- Earth (Implementierung) ---
Earth* Earth::getInstance() { 
    if (!mInstance) { 
        mInstance = new Earth(); 
        qInfo("Earth Singleton initialisiert.");
    } 
    return mInstance; 
}

Earth::Earth() { 
  mEarthTextureHandle = 0; 
  mStarTextureHandle = 0; 
  mRenderLatLonGrid = true; 
  for (int i = 0; i < NUMBER_OF_DISPLAY_LISTS; i++) { mDisplayLists[i] = 0; }
  qDebug("Earth-Konstruktor abgeschlossen.");
}

/**
 * @brief Erstellt die Display-Liste für die Kugel-Geometrie.
 */
void Earth::createSphereGeometry(int numberOfSlices) {
    if (mDisplayLists[0]) glDeleteLists(mDisplayLists[0], 1);
    
    mDisplayLists[0] = glGenLists(1);
    glNewList(mDisplayLists[0], GL_COMPILE);
    
    GLUquadric* quad = gluNewQuadric();
    gluQuadricTexture(quad, GL_TRUE); // Aktiviere Texturkoordinaten-Generierung
    
    gluSphere(quad, Constants::EARTH_MEAN_RADIUS, numberOfSlices, numberOfSlices);
    
    gluDeleteQuadric(quad);
    glEndList();
    qInfo("Erde-Kugelgeometrie mit %d Slices in Display-Liste erstellt.", numberOfSlices);
}

/**
 * @brief Lädt die Haupt-Erde-Textur.
 */
void Earth::loadTextures(QOpenGLFunctions *f, const QString& filePath) {
    QFile file(filePath);
    if (file.exists()) {
        QImage image(file.fileName());
        if (image.isNull()) {
             qCritical("FEHLER: Haupttextur konnte nicht als Bild geladen werden: %s", qPrintable(filePath));
        } else {
            QImage texture = QGLWidget::convertToGLFormat(image);
            glGenTextures(1, &mEarthTextureHandle);
            glBindTexture(GL_TEXTURE_2D, mEarthTextureHandle);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, texture.width(), texture.height(), 0, GL_RGBA, GL_UNSIGNED_BYTE, texture.bits());
            
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            
            if (f) { f->glGenerateMipmap(GL_TEXTURE_2D); qDebug("Mipmaps für Erde-Textur generiert."); } 
            else { qWarning("QOpenGLFunctions nicht verfügbar, keine Mipmaps für Erde-Textur generiert."); }
            
            glBindTexture(GL_TEXTURE_2D, 0);
            qInfo("Erde-Textur erfolgreich geladen und Textur-Handle %d zugewiesen.", mEarthTextureHandle);
            return;
        }
    } 
    
    // Fallback: Ein-Pixel-Weißtextur bei Fehler oder fehlender Datei
    qCritical("Texturdatei nicht gefunden oder fehlerhaft. Verwende Fallback-Textur.");
    glGenTextures(1, &mEarthTextureHandle); 
    glBindTexture(GL_TEXTURE_2D, mEarthTextureHandle);
    unsigned char data[] = { 255, 255, 255, 255 }; 
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glBindTexture(GL_TEXTURE_2D, 0);
}

/**
 * @brief Lädt die Sternen-Textur für den Hintergrund.
 */
void Earth::loadStarTexture(QOpenGLFunctions *f, const QString& filePath) {
    QFile file(filePath);
    if (file.exists()) {
        QImage image(file.fileName());
        if (image.isNull()) {
            qWarning("Hintergrundtextur konnte nicht als Bild geladen werden.");
            return;
        }
        
        QImage texture = QGLWidget::convertToGLFormat(image);
        glGenTextures(1, &mStarTextureHandle);
        glBindTexture(GL_TEXTURE_2D, mStarTextureHandle);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, texture.width(), texture.height(), 0, GL_RGBA, GL_UNSIGNED_BYTE, texture.bits());
        
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        
        if (f) f->glGenerateMipmap(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, 0);
        qInfo("Sternen-Textur erfolgreich geladen und Handle %d zugewiesen.", mStarTextureHandle);
    } else {
        qWarning("Sternen-Texturdatei nicht gefunden: %s. Hintergrund wird nicht gerendert.", qPrintable(filePath));
    }
}

/**
 * @brief Rendert den Sternenhintergrund als ein fixes, unbewegtes Quad.
 * WICHTIGER FIX: Setzt Matrizen temporär zurück, um die Kameraprojektion zu ignorieren.
 */
void Earth::renderStarBackground() {
    if (mStarTextureHandle == 0) return;
    
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE); // Deaktiviere Schreiben in den Tiefenpuffer
    
    // Sichern und Zurücksetzen der Matrizen für 2D-Rendering
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity(); // 2D Orthogonalprojektion (-1 bis 1)
    
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity(); // Keine Kameratransformation
    
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, mStarTextureHandle);
    
    // Zeichne ein Quad in Normalized Device Coordinates (NDC)
    glBegin(GL_QUADS);
        glColor3f(1.0f, 1.0f, 1.0f); 
        // WICHTIG: Tiefenwert -1.0f, um hinter allem zu sein
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-1.0f, -1.0f, -1.0f);
        glTexCoord2f(1.0f, 0.0f); glVertex3f( 1.0f, -1.0f, -1.0f);
        glTexCoord2f(1.0f, 1.0f); glVertex3f( 1.0f,  1.0f, -1.0f);
        glTexCoord2f(0.0f, 1.0f); glVertex3f(-1.0f,  1.0f, -1.0f);
    glEnd();

    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
    
    // Wiederherstellen der Matrizen
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    
    // Wiederherstellen des Zustands
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST); 
    glEnable(GL_LIGHTING); 
}

/**
 * @brief Rendert eine einzelne Breitengradlinie (Parallel).
 */
void Earth::renderLatitudeLine(double latitude) {
    int numberOfSlices = 360; 
    double latitudeRad = latitude * Constants::DEGREES_TO_RADIANS;
    double radius = Constants::EARTH_MEAN_RADIUS * std::cos(latitudeRad); 
    double z = Constants::EARTH_MEAN_RADIUS * std::sin(latitudeRad);
    
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= numberOfSlices; i++) {
        double longitudeRad = (double)i * Constants::DEGREES_TO_RADIANS;
        double x = radius * std::cos(longitudeRad); 
        double y = radius * std::sin(longitudeRad);
        glVertex3f(x, y, z);
    }
    glEnd();
}

/**
 * @brief Rendert eine einzelne Längengradlinie (Meridian).
 */
void Earth::renderLongitudeLine(double longitude) {
    int numberOfParallels = 360; 
    double phi = longitude * Constants::DEGREES_TO_RADIANS; 
    
    glBegin(GL_LINE_STRIP);
    for (int i = -numberOfParallels / 4; i <= numberOfParallels / 4; i++) {
        double theta = (double)i * Constants::DEGREES_TO_RADIANS; 
        
        double x = Constants::EARTH_MEAN_RADIUS * std::cos(theta) * std::cos(phi);
        double y = Constants::EARTH_MEAN_RADIUS * std::cos(theta) * std::sin(phi);
        double z = Constants::EARTH_MEAN_RADIUS * std::sin(theta);
        glVertex3f(x, y, z);
    }
    glEnd();
}

/**
 * @brief Haupt-Rendering-Methode für die Erde.
 */
void Earth::render() {
    // Rendere zuerst den Hintergrund
    renderStarBackground();

    // Rendere die Erde
    glEnable(GL_TEXTURE_2D); 
    glBindTexture(GL_TEXTURE_2D, mEarthTextureHandle);
    glPushMatrix();
    
    if (mDisplayLists[0]) { glCallList(mDisplayLists[0]); }
    
    glPopMatrix();
    glDisable(GL_TEXTURE_2D);

    // Rendere optional das Gitter
    if (mRenderLatLonGrid) {
        glColor4f(0.0f, 0.7f, 0.0f, 1.0f); // Grüne Gitterlinien
        glLineWidth(1.0f);
        
        for (double lon = 0.0; lon < 360.0; lon += 30.0) { renderLongitudeLine(lon); }
        for (double lat = -90.0; lat <= 90.0; lat += 30.0) { renderLatitudeLine(lat); }
    }
}


// --- SatelliteImageDownloader (Implementierung) ---
SatelliteImageDownloader::SatelliteImageDownloader() { 
    setImageryType(AERIAL); 
    qInfo("SatelliteImageDownloader Singleton initialisiert.");
}
void SatelliteImageDownloader::setImageryType(int imageryType) {
    if (imageryType == AERIAL) { mImageryType = "a"; mImageryFileExtension = ".jpeg"; }
    else if (imageryType == MAP) { mImageryType = "r"; mImageryFileExtension = ".png"; }
    qDebug() << "Imagery-Typ auf" << mImageryType << "gesetzt.";
}
/**
 * @brief Konvertiert Kachelkoordinaten in den Bing Maps QuadKey-String.
 */
QString SatelliteImageDownloader::tileToQuadKey(int column, int row, int zoomLevel) {
  QString quad = ""; 
  int mask = 0; 
  int cell = 0;
  
  for (int i = zoomLevel; i > 0; i--) {
    mask = 1 << (i - 1); 
    cell = 0;
    
    if ((column & mask) != 0) { cell++; }      
    if ((row & mask) != 0) { cell += 2; }        
    
    quad.append(QString::number(cell));
  }
  
  // FIX: Für Zoom 0 ist der QuadKey leer, sollte aber '0' sein.
  if (zoomLevel == 0 && quad.isEmpty()) { 
    return "0"; 
  } 
  
  return quad;
}
QString SatelliteImageDownloader::getUrl(int column, int row, int zoomLevel, QString& fileName) {
  QString quadKey = tileToQuadKey(column, row, zoomLevel);
  
  QString url = Constants::TILE_BASE_URL + mImageryType + quadKey + mImageryFileExtension + "?g=15";
  
  // Normalisierung der Dateierweiterung für die Speicherung
  QString fileExtension = (mImageryFileExtension == ".jpeg") ? ".jpg" : ".png";
  fileName = mImageryType + quadKey + fileExtension;
  return url;
}
void SatelliteImageDownloader::downloadTile(int column, int row, int zoomLevel) {
    QString fileName;
    QString url = getUrl(column, row, zoomLevel, fileName);
    // Erstelle einen robusten Pfad mit nativen Trennzeichen
    QString filePath = QDir::currentPath() + QDir::separator() + "tiles" + QDir::separator() + fileName;

    if (QFile::exists(filePath)) {
        qDebug("Kachel existiert bereits: %s", qPrintable(fileName));
        return; 
    }

    QDir dir;
    if (!dir.mkpath(QDir::currentPath() + QDir::separator() + "tiles")) {
        qCritical("Konnte Kachelverzeichnis nicht erstellen: %s", qPrintable(QDir::currentPath() + QDir::separator() + "tiles"));
        return;
    }

    QNetworkRequest request{QUrl{url}}; 
    QNetworkReply *reply = m_networkManager.get(request);
    
    reply->setProperty("savePath", filePath);
    
    connect(reply, &QNetworkReply::finished, this, &SatelliteImageDownloader::onTileDownloadFinished);

    qDebug("Starte Kachel-Download für Zoom %d: %s", zoomLevel, qPrintable(fileName));
}
void SatelliteImageDownloader::onTileDownloadFinished() {
    QNetworkReply *reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) return;

    QString savePath = reply->property("savePath").toString();
    QString fileName = QFileInfo(savePath).fileName();
    
    if (reply->error() == QNetworkReply::NoError) {
        QFile file(savePath);
        if (file.open(QIODevice::WriteOnly)) {
            qint64 bytesWritten = file.write(reply->readAll());
            file.close();
            if (bytesWritten > 0) {
                qInfo("Kachel erfolgreich gespeichert: %s (%lld Bytes)", qPrintable(fileName), bytesWritten);
            } else {
                qWarning("Kachel gespeichert, aber Inhalt ist leer: %s", qPrintable(fileName));
            }
        } else {
            qCritical("FEHLER beim Speichern der Kachel (%s): Konnte Datei nicht öffnen. %s", qPrintable(fileName), qPrintable(file.errorString()));
        }
    } else {
        qCritical("FEHLER beim Kachel-Download (%s): %s", qPrintable(fileName), qPrintable(reply->errorString()));
        QFile::remove(savePath); // Lösche unvollständige oder fehlerhafte Datei
    }

    reply->deleteLater();
}

// --- FileDownloader (Implementierung) ---
void FileDownloader::startDownload(const QUrl &url, const QString &savePath) {
    if (m_reply) return;
    qInfo("Starte Downloader für: %s", qPrintable(url.toString()));
    m_savePath = savePath;
    m_file = new QFile(m_savePath);
    
    if (!m_file->open(QIODevice::WriteOnly)) {
        qCritical("Downloader-FEHLER: Konnte Datei nicht zum Schreiben öffnen: %s", qPrintable(m_savePath));
        delete m_file; m_file = nullptr; emit downloadFinished(false); return;
    }
    
    QNetworkRequest request{url}; 
    m_reply = m_networkManager.get(request);
    connect(m_reply, &QNetworkReply::downloadProgress, this, &FileDownloader::onDownloadProgress);
    connect(m_reply, &QNetworkReply::readyRead, this, &FileDownloader::onReadyRead);
    connect(m_reply, &QNetworkReply::finished, this, &FileDownloader::onDownloadFinished);
}
void FileDownloader::onReadyRead() {
    if (m_file && m_reply) { 
        qint64 bytes = m_reply->readAll().size();
        qDebug("Lese %lld Bytes vom Netzwerkstream...", bytes);
        m_file->write(m_reply->readAll()); 
    }
}
void FileDownloader::onDownloadFinished() {
    if (!m_reply) return;
    bool success = (m_reply->error() == QNetworkReply::NoError);
    
    if (m_file) { m_file->close(); delete m_file; m_file = nullptr; }
    
    if (m_reply->error() != QNetworkReply::NoError) {
        qCritical("Download Fehler (Ende): %s. Datei: %s", qPrintable(m_reply->errorString()), qPrintable(QFileInfo(m_savePath).fileName()));
        QFile::remove(m_savePath); 
        success = false;
    } else {
        qInfo("Download erfolgreich abgeschlossen: %s", qPrintable(QFileInfo(m_savePath).fileName()));
    }
    m_reply->deleteLater(); m_reply = nullptr;
    emit downloadFinished(success);
}

// --- InitialTextureDownloader (Implementierung) ---
InitialTextureDownloader::InitialTextureDownloader(const QString& url, const QString& fileName, QObject *parent)
    : QObject(parent), m_url(url), m_fileName(fileName) {
    m_filePath = QDir::currentPath() + QDir::separator() + m_fileName;
    connect(&m_downloader, &FileDownloader::downloadProgress, this, &InitialTextureDownloader::handleDownloadProgress);
    connect(&m_downloader, &FileDownloader::downloadFinished, this, &InitialTextureDownloader::handleDownloadFinished);
}
bool InitialTextureDownloader::checkAndDownload() {
    if (QFile::exists(m_filePath)) { 
        qInfo("Asset existiert bereits: %s", qPrintable(m_fileName));
        return true; 
    } 
    
    qWarning("Fehlende Initialdatei erkannt: %s. Starte Download...", qPrintable(m_fileName));
    emit overallStatus(0, QString("Fehlende Datei erkannt: %1. Starte Download...").arg(m_fileName));
    
    m_downloader.startDownload(QUrl(m_url), m_filePath);
    
    // Blockiert (modal) bis handleDownloadFinished m_loop.quit() aufruft
    m_loop.exec(); 
    
    bool downloadSuccess = QFile::exists(m_filePath);
    if (!downloadSuccess) {
        qCritical("Download von %s fehlgeschlagen oder Datei nicht auf Festplatte gefunden.", qPrintable(m_fileName));
    }
    return downloadSuccess;
}
void InitialTextureDownloader::handleDownloadProgress(qint64 received, qint64 total) {
    int overallPercentage = (total > 0) ? (int)((received * 100) / total) : 0;
    emit fileDownloadProgress(received, total, m_fileName);
    QString status = QString("Lade Textur: %1% abgeschlossen").arg(overallPercentage);
    emit overallStatus(overallPercentage, status);
    qDebug() << "Download-Progress für" << m_fileName << ":" << overallPercentage << "%";
}


// --- GLWidget (Implementierung) ---
/**
 * @brief GLWidget ist das Haupt-Widget für die OpenGL-Darstellung.
 */
class GLWidget : public QGLWidget, protected QOpenGLFunctions {
    Q_OBJECT
public:
    GLWidget(const QString& texturePath, const QString& starTexturePath, QWidget *parent = 0);
public slots:
    void onRenderTimer();
protected:
    void initializeGL() override; 
    void resizeGL(int width, int height) override; 
    void paintGL() override; // Die korrekte Rendering-Methode
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
private:
    QTimer* mRenderTimer;
    Camera* camera;
    Earth* earth;
    ScreenCoordinates mLastMouseCoordinates;
    bool mLeftButtonPressed;
    QString mTexturePath;
    QString mStarTexturePath;
    SatelliteImageDownloader* mTileDownloader; 
};

#include "earth.moc" 

GLWidget::GLWidget(const QString& texturePath, const QString& starTexturePath, QWidget *parent) 
    : QGLWidget(parent), mTexturePath(texturePath), mStarTexturePath(starTexturePath) {
  
  camera = Camera::getInstance(); 
  earth = Earth::getInstance(); 
  mTileDownloader = SatelliteImageDownloader::getInstance();
  
  mRenderTimer = new QTimer(this); 
  connect(mRenderTimer, SIGNAL(timeout()), this, SLOT(onRenderTimer()));
  mRenderTimer->start(17); // ~60 FPS
  mLeftButtonPressed = false; 
  
  QGLFormat format = QGLFormat::defaultFormat(); 
  format.setVersion(3, 3); 
  format.setProfile(QGLFormat::CompatibilityProfile); 
  setFormat(format); 
  setMouseTracking(true);
  
  qInfo("GLWidget konstruiert. Timer gestartet.");
}

/**
 * @brief Initialisiert den OpenGL-Kontext und lädt Ressourcen.
 */
void GLWidget::initializeGL() {
  initializeOpenGLFunctions(); // Muss als erstes aufgerufen werden
  
  // Globale OpenGL-Einstellungen
  glEnable(GL_DEPTH_TEST); 
  glEnable(GL_LIGHTING); 
  glEnable(GL_LIGHT0); 
  glEnable(GL_COLOR_MATERIAL);
  glClearColor(0.0f, 0.0f, 0.0f, 1.0f); 

  // Lade Texturen
  earth->loadTextures(this, mTexturePath); 
  earth->loadStarTexture(this, mStarTexturePath);
  
  // Erstelle Geometrie
  earth->createSphereGeometry(32);
  
  // Starte den initialen Kachel-Download (Zoom 0)
  mTileDownloader->downloadTile(0, 0, 0); 
  qInfo("OpenGL initialisiert und erste Ressourcen geladen.");
}

/**
 * @brief Wird aufgerufen, wenn die Größe des Widgets geändert wird.
 */
void GLWidget::resizeGL(int width, int height) {
  if (height == 0) height = 1;
  glViewport(0, 0, width, height); 
  ScreenCoordinates screenSize = { width, height }; 
  camera->setScreenSize(screenSize);
}

/**
 * @brief Haupt-Rendering-Methode.
 */
void GLWidget::paintGL() {
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  
  // 1. PROJECTION MATRIX
  glMatrixMode(GL_PROJECTION); 
  glLoadIdentity();
  GLfloat aspectRatio = (float)width() / (float)height(); 
  gluPerspective(45.0, aspectRatio, 1.0, 500000.0);
  
  // 2. MODELVIEW MATRIX
  glMatrixMode(GL_MODELVIEW); 
  glLoadIdentity();
  
  // Wende die Kamera-Transformation an
  SimpleVector pos = camera->getPosition(); 
  SimpleVector lookAt = camera->getLookAt(); 
  SimpleVector up = camera->getUpVector();
  gluLookAt(pos.x, pos.y, pos.z, lookAt.x, lookAt.y, lookAt.z, up.x, up.y, up.z);
  
  // 3. RENDERING
  earth->render(); 
}

/**
 * @brief Slot für den Render-Timer (regelt die FPS und Updates).
 */
void GLWidget::onRenderTimer() { 
    camera->update(0.017); 
    updateGL(); 
}

void GLWidget::mousePressEvent(QMouseEvent* event) {
  if (event->button() == Qt::LeftButton) { 
    mLeftButtonPressed = true; 
    mLastMouseCoordinates.x = event->x(); 
    mLastMouseCoordinates.y = event->y(); 
    qDebug("Maus-Press an (%d, %d)", event->x(), event->y());
  }
}
void GLWidget::mouseReleaseEvent(QMouseEvent* event) {
  if (event->button() == Qt::LeftButton) { 
    mLeftButtonPressed = false; 
    qDebug("Maus-Release an (%d, %d)", event->x(), event->y());
  }
}
void GLWidget::mouseMoveEvent(QMouseEvent* event) {
  if (mLeftButtonPressed) {
    ScreenCoordinates initialPosition = mLastMouseCoordinates;
    ScreenCoordinates finalPosition = { event->x(), event->y() };
    camera->moveByScreen(initialPosition, finalPosition);
    mLastMouseCoordinates.x = event->x(); 
    mLastMouseCoordinates.y = event->y();
    updateGL();
  }
}
void GLWidget::wheelEvent(QWheelEvent* event) {
  if (event->angleDelta().y() > 0) { 
      camera->moveByDiscrete(Camera::MOVE_FORWARD); 
      qDebug("Mausrad: Zoom In");
  }
  else if (event->angleDelta().y() < 0) { 
      camera->moveByDiscrete(Camera::MOVE_BACKWARD); 
      qDebug("Mausrad: Zoom Out");
  }
  updateGL();
}


// ***********************************************
// 6. MAIN-FUNKTION (Mit Logging-Setup und Download-Logik)
// ***********************************************
int main(int argc, char *argv[])
{
    // Installiere den benutzerdefinierten Message Handler
    qInstallMessageHandler(customMessageHandler);
    qInfo("--- Anwendung gestartet ---");
    
    QApplication a(argc, argv);
    
    // Pfade für Haupttextur und Sternenhimmel-Textur
    QString textureUrl = Constants::DEFAULT_TEXTURE_URL;
    QString textureName = Constants::DEFAULT_TEXTURE_FILE;
    QString texturePath = QDir::currentPath() + QDir::separator() + textureName;
    
    QString starUrl = Constants::STAR_TEXTURE_URL;
    QString starName = Constants::STAR_TEXTURE_FILE;
    QString starPath = QDir::currentPath() + QDir::separator() + starName;
    
    qDebug() << "Haupttexturpfad:" << texturePath;
    qDebug() << "Sterntexturpfad:" << starPath;
    
    // --- 1. DOWNLOAD-PRÜFUNG UND CUSTOM PROGRESS DIALOG ---
    
    QDialog progressDialog(nullptr);
    progressDialog.setWindowTitle("Daten-Download und Initialisierung");
    progressDialog.setWindowModality(Qt::WindowModal);
    
    // Widgets für den Dialog
    QLabel *statusLabel = new QLabel("Initialisiere Anwendung und prüfe Daten...");
    
    QLabel *overallLabel = new QLabel("Gesamt-Fortschritt (1/2): 0%");
    QProgressBar *overallBar = new QProgressBar();
    overallBar->setRange(0, 100);
    overallBar->setValue(0);
    
    QLabel *fileLabel = new QLabel("Datei-Fortschritt: Verbinde...");
    QProgressBar *fileBar = new QProgressBar();
    fileBar->setRange(0, 0); 
    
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

    InitialTextureDownloader mainDownloader(textureUrl, textureName);
    InitialTextureDownloader starDownloader(starUrl, starName);

    // Lambda-Funktion zur Aktualisierung des UI
    auto connectDownloadUI = [&](InitialTextureDownloader& downloader, int stage) {
        QObject::connect(&downloader, &InitialTextureDownloader::fileDownloadProgress, 
            [&](qint64 received, qint64 total, const QString& fileName) {
            if (total > 0) {
                fileBar->setRange(0, 100);
                fileBar->setValue((int)((received * 100) / total));
                fileLabel->setText(QString("Datei-Fortschritt (%1): %2 KB / %3 KB")
                                       .arg(fileName) .arg(received / 1024) .arg(total / 1024));
            } else {
                fileBar->setRange(0, 0); 
                fileLabel->setText(QString("Datei-Fortschritt (%1): Verbinde...").arg(fileName));
            }
        });
        
        QObject::connect(&downloader, &InitialTextureDownloader::overallStatus, 
            [&, stage](int percentage, const QString& statusText) {
            overallBar->setValue(percentage);
            statusLabel->setText(statusText);
            overallLabel->setText(QString("Gesamt-Fortschritt (%1/2): %2%").arg(stage).arg(percentage));
        });
    };
    
    // Zeige Dialog
    progressDialog.show();
    a.processEvents(); 
    
    bool downloadSuccess = true;

    // --- STUFE 1: HAUPTTEXTUR HERUNTERLADEN ---
    connectDownloadUI(mainDownloader, 1);
    downloadSuccess = mainDownloader.checkAndDownload();

    if (progressDialog.result() == QDialog::Rejected) { 
        qInfo("Anwendung durch Benutzer im Download-Dialog abgebrochen.");
        return 0; 
    }
    if (!downloadSuccess) {
        qCritical("Download der Haupttextur fehlgeschlagen. Beende Anwendung.");
        QMessageBox::critical(nullptr, "Fehler", "Haupttextur konnte nicht geladen werden. Anwendung wird beendet.");
        return 1;
    }
    
    // --- STUFE 2: STERNENHIMMEL-TEXTUR HERUNTERLADEN ---
    
    // Stelle die UI-Verbindungen für den zweiten Downloader her
    overallBar->setValue(0);
    statusLabel->setText("Starte Stufe 2: Lade Hintergrundtextur herunter...");
    a.processEvents();
    
    connectDownloadUI(starDownloader, 2);
    bool successStar = starDownloader.checkAndDownload();
    
    if (progressDialog.result() == QDialog::Rejected) { 
        qInfo("Anwendung durch Benutzer im Download-Dialog abgebrochen.");
        return 0; 
    }
    if (!successStar) {
        qWarning("Hintergrundtextur konnte nicht geladen werden. Anwendung wird ohne Sterne fortgesetzt.");
    }
    
    progressDialog.close();
    qInfo("Download-Phase abgeschlossen. Starte Hauptanwendung.");

    // --- 2. HAUPTANWENDUNG STARTEN ---
    QWidget window;
    window.setWindowTitle("Simple Earth Viewer (Mit Interpolation und Logging)");
    
    GLWidget* glWidget = new GLWidget(
        QDir::toNativeSeparators(texturePath), 
        QDir::toNativeSeparators(starPath), 
        &window
    );
    
    QHBoxLayout* layout = new QHBoxLayout(&window);
    layout->addWidget(glWidget);
    
    window.resize(1024, 768);
    window.show();
    
    int result = a.exec();
    qInfo("--- Anwendung beendet (Exit Code: %d) ---", result);
    return result;
}

