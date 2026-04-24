/*
 * The Simple Earth Project Amalgamation (Core Viewer)
 * Limited to Globe and Map Viewing Functionality
 *
 * Enthält die Implementierungen von:
 * - Earth (Globus-Rendering, Texturen)
 * - Camera (Position, Bewegung, Look-At)
 * - GLWidget (OpenGL-Setup, Rendering, Benutzereingaben)
 * - Utilities (Geodetic/XYZ/Screen-Konvertierungen)
 * - SatelliteImageDownloader (Kachel-Logik für Mercator/QuadKey)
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
#include <math.h>

// ***********************************************
// 2. WICHTIGE DATENSTRUKTUREN & KONSTANTEN
// ***********************************************

namespace Constants {
    // Inferred constants from the project snippets
    const float PI = 3.14159265358979323846f;
    const float DEGREES_TO_RADIANS = PI / 180.0f;
    const float RADIANS_TO_DEGREES = 180.0f / PI;
    const double EARTH_MEAN_RADIUS = 6371.0; // Mean Earth Radius in km
    const double CAMERA_INITIAL_ALTITUDE = 15000.0; // Initial altitude in km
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

// Nur die notwendigen Methoden/Member, um die Logik zu ermöglichen
class Utilities {
public:
    static SimpleVector geodeticToXYZ(const GeodeticPosition& geodeticPosition);
    static GeodeticPosition xyzToGeodetic(const SimpleVector& xyzPosition);
    static SimpleVector screenToWorld(const ScreenCoordinates& screenPosition);
    static SimpleVector worldToScreen(const SimpleVector& worldPosition);
};

class Camera {
public:
    enum DiscreteMove {
        MOVE_FORWARD,
        MOVE_BACKWARD,
        YAW_LEFT,
        YAW_RIGHT
    };

    static Camera* getInstance();
    Camera();

    void update(double elapsedTime);
    void moveByScreen(const ScreenCoordinates& initialPosition, const ScreenCoordinates& finalPosition);
    void moveByDiscrete(int discreteMove);
    void setScreenSize(const ScreenCoordinates& screenSize);
    void computeUpVectorAndLookAt();

    // Getters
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

enum ImageryType {
    AERIAL,
    MAP
};

class SatelliteImageDownloader {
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
    // ... weitere Methoden, die für die Kachel-Logik benötigt werden

private:
    static SatelliteImageDownloader* mInstance;
    QString mImageryType;
    QString mImageryFileExtension;
    // ... QNetworkAccessManager, QNetworkReply, etc.
};
SatelliteImageDownloader* SatelliteImageDownloader::mInstance = nullptr;

class Earth {
public:
    static Earth* getInstance();
    Earth();
    void render();
    void renderLongitudeLine(double longitude);
    void renderLatitudeLine(double latitude);
    void createSphereGeometry(int numberOfSlices);
    void loadTextures();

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

// ***********************************************
// 4. KLASSEN IMPLEMENTIERUNGEN
// ***********************************************

// --- Utilities.cpp ---
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Konvertiert die gegebene geodätische Position in XYZ-Kartesische Koordinaten.
 */
SimpleVector Utilities::geodeticToXYZ(const GeodeticPosition& geodeticPosition)
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
  // Vereinfachte Formel für eine perfekte Kugel (angenommen, da die ellipsoide Form fehlt)
  double radius = geodeticPosition.altitude + Constants::EARTH_MEAN_RADIUS;
  double latitudeRad = geodeticPosition.latitude * Constants::DEGREES_TO_RADIANS;
  double longitudeRad = geodeticPosition.longitude * Constants::DEGREES_TO_RADIANS;

  SimpleVector returnValue;
  returnValue.x = radius * cos(latitudeRad) * cos(longitudeRad);
  returnValue.y = radius * cos(latitudeRad) * sin(longitudeRad);
  returnValue.z = radius * sin(latitudeRad);

  return returnValue;
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Konvertiert die gegebene XYZ-Position in geodätisch.
 */
GeodeticPosition Utilities::xyzToGeodetic(const SimpleVector& xyzPosition)
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
    // Implementation der XYZ->Geodetic Konvertierung (kürzer gehalten)
    GeodeticPosition returnValue;

    double radius = sqrt(pow(xyzPosition.x, 2) + pow(xyzPosition.y, 2) + pow(xyzPosition.z, 2));

    returnValue.latitude = asin(xyzPosition.z / radius) * Constants::RADIANS_TO_DEGREES;
    returnValue.longitude = atan2(xyzPosition.y, xyzPosition.x) * Constants::RADIANS_TO_DEGREES;
    returnValue.altitude = radius - Constants::EARTH_MEAN_RADIUS;

    return returnValue;
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Konvertiert Bildschirmkoordinaten in Weltkoordinaten.
 */
SimpleVector Utilities::screenToWorld(const ScreenCoordinates& screenPosition)
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
    SimpleVector returnValue;
    GLdouble x, y, z;
    GLdouble model[16];
    GLdouble projection[16];
    GLint view[4];
    GLfloat winX, winY, winZ;

    // Koordinaten
    winX = (float)screenPosition.x;
    winY = (float)view[3] - (float)screenPosition.y;

    // Hole Depth-Wert (Z-Buffer) am Klickpunkt
    // Annahme: glReadPixels ist im Rendering-Kontext verfügbar
    glGetDoublev(GL_MODELVIEW_MATRIX, model);
    glGetDoublev(GL_PROJECTION_MATRIX, projection);
    glGetIntegerv(GL_VIEWPORT, view);
    glReadPixels((int)winX, (int)winY, 1, 1, GL_DEPTH_COMPONENT, GL_FLOAT, &winZ);

    // Konvertiere zurück in Weltkoordinaten
    gluUnProject(winX, winY, winZ, model, projection, view, &x, &y, &z);

    returnValue.x = x;
    returnValue.y = y;
    returnValue.z = z;

    return returnValue;
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Konvertiert Weltkoordinaten in Bildschirmkoordinaten.
 */
SimpleVector Utilities::worldToScreen(const SimpleVector& worldPosition)
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
    SimpleVector returnValue;
    GLdouble model[16];
    GLdouble projection[16];
    GLint view[4];
    GLdouble screenX, screenY, screenZ;

    glGetDoublev(GL_MODELVIEW_MATRIX, model);
    glGetDoublev(GL_PROJECTION_MATRIX, projection);
    glGetIntegerv(GL_VIEWPORT, view);

    gluProject(worldPosition.x, worldPosition.y, worldPosition.z, model,
               projection, view, &screenX, &screenY, &screenZ);

    returnValue.x = screenX;
    returnValue.y = view[3] - screenY; // Flip Y-Koordinate
    returnValue.z = screenZ;

    return returnValue;
}

// --- Camera.cpp ---
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Singleton-Instanz.
 */
Camera* Camera::getInstance()
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
  if (!mInstance)
  {
    mInstance = new Camera();
  }
  return mInstance;
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Konstruktor. Initialisiert Attribute.
 */
Camera::Camera()
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
  mPosition.latitude = mDesiredPosition.latitude = 0.0;
  mPosition.longitude = mDesiredPosition.longitude = 0.0;
  mPosition.altitude = mDesiredPosition.altitude = Constants::CAMERA_INITIAL_ALTITUDE;
  mDesiredYaw = Constants::PI / 2.0;
  mDesiredLookAtAltitude = -50.0; // Angenommener Wert
  mDesiredTilt = 0.0;
  computeUpVectorAndLookAt();
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Berechnet den Up-Vektor und die Look-At-Position basierend auf der aktuellen Position.
 */
void Camera::computeUpVectorAndLookAt()
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
  SimpleVector desiredPosition = Utilities::geodeticToXYZ(mDesiredPosition);
  float cameraRadius = mDesiredPosition.altitude + Constants::EARTH_MEAN_RADIUS;

  // Berechne Up-Vektor (zeigt vom Erdmittelpunkt zur Kamera)
  mDesiredUpVector.x = desiredPosition.x / cameraRadius;
  mDesiredUpVector.y = desiredPosition.y / cameraRadius;
  mDesiredUpVector.z = desiredPosition.z / cameraRadius;

  // Look-at-Punkt ist leicht nach vorne (basierend auf Yaw)
  GeodeticPosition lookAtPosition = mDesiredPosition;
  lookAtPosition.latitude += sin(mDesiredYaw) / 2.0;
  lookAtPosition.longitude += cos(mDesiredYaw) / 2.0;
  lookAtPosition.altitude = mDesiredLookAtAltitude;
  mDesiredLookAt = Utilities::geodeticToXYZ(lookAtPosition);
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Bewegt die Kamera basierend auf der Verschiebung der Bildschirmkoordinaten.
 * Wird typischerweise für die "Orbit"-Bewegung verwendet.
 */
void Camera::moveByScreen(const ScreenCoordinates& initialPosition, const ScreenCoordinates& finalPosition)
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
    // Vereinfachte Orbit-Bewegung (Horizontale Bewegung beeinflusst Längengrad, Vertikale den Breitengrad)
    double deltaX = finalPosition.x - initialPosition.x;
    double deltaY = finalPosition.y - initialPosition.y;

    // Empirisch festgelegte Faktoren für die Bewegungsgeschwindigkeit
    double longitudeFactor = 0.1 * (mPosition.altitude / Constants::CAMERA_INITIAL_ALTITUDE);
    double latitudeFactor = 0.05 * (mPosition.altitude / Constants::CAMERA_INITIAL_ALTITUDE);

    mDesiredPosition.longitude += deltaX * longitudeFactor;
    mDesiredPosition.latitude += deltaY * latitudeFactor;

    // Sorge für eine kontinuierliche Bewegung zwischen 0 und 360 Grad
    if (mDesiredPosition.longitude > 180.0) mDesiredPosition.longitude -= 360.0;
    if (mDesiredPosition.longitude < -180.0) mDesiredPosition.longitude += 360.0;

    // Begrenze den Breitengrad
    if (mDesiredPosition.latitude > 89.9) mDesiredPosition.latitude = 89.9;
    if (mDesiredPosition.latitude < -89.9) mDesiredPosition.latitude = -89.9;

    computeUpVectorAndLookAt();
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Bewegt die Kamera diskret (z.B. durch Mausrad oder Tasten).
 */
void Camera::moveByDiscrete(int discreteMove)
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
  if (discreteMove == MOVE_FORWARD)
  {
    mDesiredPosition.altitude -= mDesiredPosition.altitude * 0.1; // Zoom In
  }
  else if (discreteMove == MOVE_BACKWARD)
  {
    mDesiredPosition.altitude += mDesiredPosition.altitude * 0.1; // Zoom Out
  }
  else if (discreteMove == YAW_LEFT)
  {
    mDesiredYaw += 0.05; // Drehe nach links
  }
  else if (discreteMove == YAW_RIGHT)
  {
    mDesiredYaw -= 0.05; // Drehe nach rechts
  }

  // Altitude begrenzen (Minimum und Maximum)
  if (mDesiredPosition.altitude < 100.0) mDesiredPosition.altitude = 100.0;
  if (mDesiredPosition.altitude > 200000.0) mDesiredPosition.altitude = 200000.0;

  computeUpVectorAndLookAt();
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Aktualisiert die tatsächliche Position und LookAt-Vektoren (Smooth-Transition-Logik).
 */
void Camera::update(double elapsedTime)
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
    // Vereinfachte Update-Logik (Instant-Update für dieses Amalgam)
    mPosition = mDesiredPosition;
    mPositionXYZ = Utilities::geodeticToXYZ(mPosition);
    mLookAt = mDesiredLookAt;
    mUpVector = mDesiredUpVector;
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Setzt die Bildschirmgröße.
 */
void Camera::setScreenSize(const ScreenCoordinates& screenSize)
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
  mScreenSize = screenSize;
}

// --- Earth.cpp ---
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Singleton-Instanz.
 */
Earth* Earth::getInstance()
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
  if (!mInstance)
  {
    mInstance = new Earth();
  }
  return mInstance;
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Konstruktor.
 */
Earth::Earth()
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
  mEarthTextureHandle = 0;
  mStarTextureHandle = 0;
  mNumberOfTileSubdivisions = 1;
  mRenderLatLonGrid = true;
  for (int i = 0; i < NUMBER_OF_DISPLAY_LISTS; i++) { mDisplayLists[i] = 0; }
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Erzeugt die OpenGL-Geometrie für die Kugel.
 */
void Earth::createSphereGeometry(int numberOfSlices)
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
    // Erstellt eine Kugel-Geometrie und speichert sie in einer Display-Liste.
    // gluSphere wird für eine einfache Implementierung verwendet.
    if (mDisplayLists[0]) glDeleteLists(mDisplayLists[0], 1);
    mDisplayLists[0] = glGenLists(1);
    glNewList(mDisplayLists[0], GL_COMPILE);
    GLUquadric* quad = gluNewQuadric();
    gluQuadricTexture(quad, GL_TRUE);
    gluSphere(quad, Constants::EARTH_MEAN_RADIUS, numberOfSlices, numberOfSlices);
    gluDeleteQuadric(quad);
    glEndList();
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Lädt die Texturen für die Erde (hier nur ein Platzhalter).
 */
void Earth::loadTextures()
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
    // In einer echten Implementierung würde hier ein Satellitenbild geladen werden.
    // Für dieses Amalgam dient es als Platzhalter.
    // QTextStream für Debugging, falls erforderlich.
    QFile file(":/textures/earth.jpg"); // Annahme: Existiert als Qt-Ressource
    if (file.exists()) {
        QImage image(file.fileName());
        if (!image.isNull()) {
            QImage texture = QGLWidget::convertToGLFormat(image);
            glGenTextures(1, &mEarthTextureHandle);
            glBindTexture(GL_TEXTURE_2D, mEarthTextureHandle);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, texture.width(), texture.height(), 0, GL_RGBA, GL_UNSIGNED_BYTE, texture.bits());
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glGenerateMipmap(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, 0);
        }
    } else {
        // Fallback: Erzeuge eine leere Textur oder warne
        glGenTextures(1, &mEarthTextureHandle);
        glBindTexture(GL_TEXTURE_2D, mEarthTextureHandle);
        unsigned char data[] = { 255, 255, 255, 255 }; // Weiß
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        glBindTexture(GL_TEXTURE_2D, 0);
    }
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Rendert eine Breitengrad-Linie (Parallel).
 */
void Earth::renderLatitudeLine(double latitude)
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
    int numberOfSlices = 360;
    double latitudeRad = latitude * Constants::DEGREES_TO_RADIANS;
    double radius = Constants::EARTH_MEAN_RADIUS * cos(latitudeRad);
    double z = Constants::EARTH_MEAN_RADIUS * sin(latitudeRad);

    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= numberOfSlices; i++)
    {
        double longitudeRad = (double)i * Constants::DEGREES_TO_RADIANS;
        double x = radius * cos(longitudeRad);
        double y = radius * sin(longitudeRad);
        glVertex3f(x, y, z);
    }
    glEnd();
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Rendert eine Längengrad-Linie (Meridian).
 */
void Earth::renderLongitudeLine(double longitude)
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
    int numberOfParallels = 360;
    double phi = longitude * Constants::DEGREES_TO_RADIANS; // Ähnlich wie Längengrad

    glBegin(GL_LINE_STRIP);
    for (int i = -numberOfParallels / 4; i <= numberOfParallels / 4; i++) // Von Pol zu Pol
    {
        double theta = (double)i * Constants::DEGREES_TO_RADIANS; // Ähnlich wie Breitengrad
        double x = Constants::EARTH_MEAN_RADIUS * cos(theta) * cos(phi);
        double y = Constants::EARTH_MEAN_RADIUS * cos(theta) * sin(phi);
        double z = Constants::EARTH_MEAN_RADIUS * sin(theta);
        glVertex3f(x, y, z);
    }
    glEnd();
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Haupt-Rendering-Funktion.
 */
void Earth::render()
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, mEarthTextureHandle);

    glPushMatrix();
    // In einer vollständigen Implementierung wäre hier die Logik für Kachel-Rendering
    // (LOD-System und SatImgDownloader-Interaktion).
    // Hier verwenden wir die Display-Liste für eine einfache Kugel mit Textur.
    if (mDisplayLists[0])
    {
        glCallList(mDisplayLists[0]);
    }
    glPopMatrix();

    glDisable(GL_TEXTURE_2D);

    // Render Grid
    if (mRenderLatLonGrid)
    {
        glColor4f(0.0f, 0.7f, 0.0f, 1.0f); // Grüne Linien
        glLineWidth(1.0f);
        // Längengrade (Meridiane)
        for (double lon = 0.0; lon < 360.0; lon += 30.0) { renderLongitudeLine(lon); }
        // Breitengrade (Parallelen)
        for (double lat = -90.0; lat <= 90.0; lat += 30.0) { renderLatitudeLine(lat); }
    }
}

// --- SatelliteImageDownloader.cpp ---
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Konstruktor.
 */
SatelliteImageDownloader::SatelliteImageDownloader()
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
    setImageryType(AERIAL); // Standardmäßig Satellitenbilder
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Setzt den Bildtyp (Aerial oder Map).
 */
void SatelliteImageDownloader::setImageryType(int imageryType)
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
    if (imageryType == AERIAL)
    {
        mImageryType = "a";
        mImageryFileExtension = ".jpeg";
    }
    else if (imageryType == MAP)
    {
        mImageryType = "r";
        mImageryFileExtension = ".png";
    }
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Konvertiert Spalte, Zeile und Zoomstufe in einen QuadKey.
 */
QString SatelliteImageDownloader::tileToQuadKey(int column, int row, int zoomLevel)
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
  QString quad = "";
  int mask = 0;
  int cell = 0;
  for (int i = zoomLevel; i > 0; i--)
  {
    mask = 1 << (i - 1);
    cell = 0;
    if ((column & mask) != 0) { cell++; }
    if ((row & mask) != 0) { cell += 2; }
    quad.append(QString::number(cell));
  }
  return quad;
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Erzeugt die URL für eine Kachel basierend auf Spalte, Zeile und Zoomstufe.
 */
QString SatelliteImageDownloader::getUrl(int column, int row, int zoomLevel, QString& fileName)
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
  QString quadKey = tileToQuadKey(column, row, zoomLevel);

  // Bing Maps Tile System URL-Format (angenommen aus dem Snippet)
  QString url = "http://" + mImageryType + quadKey[quadKey.length() - 1] + ".ortho.tiles.virtualearth.net/tiles/" +
    mImageryType + quadKey + mImageryFileExtension + "?g=15";

  QString fileExtension;
  if (mImageryFileExtension == ".jpeg") { fileExtension = ".jpg"; }
  else { fileExtension = ".png"; }
  fileName = mImageryType + quadKey + fileExtension;

  return url;
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Startet den Download einer einzelnen Kachel (Stub, da QNetworkAccessManager
 * und Signale/Slots hier nicht vollständig implementiert werden können).
 */
void SatelliteImageDownloader::downloadTile(int column, int row, int zoomLevel)
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
    // Hier müsste die Logik mit QNetworkAccessManager implementiert werden.
    // In einer vollständigen Amalgamation müsste auch die gesamte Netzwerklogik
    // und das Caching enthalten sein.
}

// --- GLWidget.cpp ---
class GLWidget : public QGLWidget {
    Q_OBJECT // Notwendig für Qt Slots/Signals

public:
    GLWidget(QWidget *parent = 0);
    ~GLWidget() {}

public slots:
    void onRenderTimer();
    void onFrameRateTimer() { /* mFrameRate++; */ } // Minimal gehalten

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
};

#include "earth.moc" // MOC-Generierung für Slots/Signals

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Konstruktor.
 */
GLWidget::GLWidget(QWidget *parent) : QGLWidget(parent)
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
  camera = Camera::getInstance();
  earth = Earth::getInstance();

  mRenderTimer = new QTimer(this);
  connect(mRenderTimer, SIGNAL(timeout()), this, SLOT(onRenderTimer()));
  mRenderTimer->start(17); // ca. 60 FPS

  // Maus-Initialisierung
  mLeftButtonPressed = false;

  setMouseTracking(true); // Wichtig für Maus-Interaktionen
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Wird einmal beim Start aufgerufen (OpenGL-Initialisierung).
 */
void GLWidget::initializeGL()
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
  glEnable(GL_DEPTH_TEST);
  glEnable(GL_LIGHTING);
  glEnable(GL_LIGHT0);
  glEnable(GL_COLOR_MATERIAL);
  glClearColor(0.0f, 0.0f, 0.0f, 1.0f); // Schwarzer Hintergrund (Weltraum)

  earth->loadTextures();
  earth->createSphereGeometry(32); // Kugel-Detail
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Wird bei Größenänderung des Widgets aufgerufen.
 */
void GLWidget::resizeGL(int width, int height)
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
  glViewport(0, 0, width, height);

  ScreenCoordinates screenSize = { width, height };
  camera->setScreenSize(screenSize);
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Der Haupt-Rendering-Aufruf (wird durch updateGL() ausgelöst).
 */
void GLWidget::paintEvent(QPaintEvent*)
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
  makeCurrent(); // Stelle sicher, dass der GL-Kontext aktiv ist

  // 1. Setup
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  // 2. Projektionsmatrix
  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  GLfloat aspectRatio = (float)width() / (float)height();
  gluPerspective(45.0, aspectRatio, 1.0, 500000.0); // Sichtweite anpassen

  // 3. Modellansichtsmatrix (Kamera-Setup)
  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();
  SimpleVector pos = camera->getPosition();
  SimpleVector lookAt = camera->getLookAt();
  SimpleVector up = camera->getUpVector();
  gluLookAt(pos.x, pos.y, pos.z,
            lookAt.x, lookAt.y, lookAt.z,
            up.x, up.y, up.z);

  // 4. Rendering
  earth->render();

  // 5. Cleanup
  doneCurrent();
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Timer-Slot für die Animation und Aktualisierung der Kamera.
 */
void GLWidget::onRenderTimer()
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
  // Hier sollte die elapsed time berechnet werden, für dieses Amalgam
  // verwenden wir einen Platzhalterwert.
  camera->update(0.017); // Update (z.B. 17ms)
  updateGL(); // Fordere ein Neuzeichnen an
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Wird bei einem Mausklick aufgerufen.
 */
void GLWidget::mousePressEvent(QMouseEvent* event)
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
  if (event->button() == Qt::LeftButton)
  {
    mLeftButtonPressed = true;
    mLastMouseCoordinates.x = event->x();
    mLastMouseCoordinates.y = event->y();
  }
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Wird beim Loslassen der Maustaste aufgerufen.
 */
void GLWidget::mouseReleaseEvent(QMouseEvent* event)
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
  if (event->button() == Qt::LeftButton)
  {
    mLeftButtonPressed = false;
  }
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Wird bei Mausbewegung aufgerufen.
 */
void GLWidget::mouseMoveEvent(QMouseEvent* event)
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
  if (mLeftButtonPressed)
  {
    ScreenCoordinates initialPosition = mLastMouseCoordinates;
    ScreenCoordinates finalPosition = { event->x(), event->y() };
    camera->moveByScreen(initialPosition, finalPosition);

    mLastMouseCoordinates.x = event->x();
    mLastMouseCoordinates.y = event->y();
  }
}

//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
/**
 * Wird bei einer Mausrad-Bewegung aufgerufen.
 */
void GLWidget::wheelEvent(QWheelEvent* event)
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
{
  if (event->delta() > 0)
  {
    camera->moveByDiscrete(Camera::MOVE_FORWARD);
  }
  else
  {
    camera->moveByDiscrete(Camera::MOVE_BACKWARD);
  }
}

// ***********************************************
// 5. MAIN-FUNKTION (Minimales Qt-Setup)
// ***********************************************
int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    
    // Erstelle ein minimales Hauptfenster
    QWidget window;
    window.setWindowTitle("Simple Earth Viewer Amalgam");
    
    GLWidget* glWidget = new GLWidget(&window);
    
    QHBoxLayout* layout = new QHBoxLayout(&window);
    layout->addWidget(glWidget);
    
    window.resize(800, 600);
    window.show();
    
    return a.exec();
}
