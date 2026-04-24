/*
 * Earth.cpp - Simple Earth Project (Instrumented, no macros)
 * - Comprehensive logging of every function call and key operations up to a.exec()
 * - Logging uses direct Logger calls (no preprocessor macros)
 * - Procedural starfield fallback with persistence, Earth mirrors only
 * - GUI progress bars for initial downloads; CLI progress for tile downloads
 * - Networking: redirects, timeouts, User-Agent
 * - Rendering guards: valid GL context, safe aspect ratio, state restore
 * - Convention over configuration: static mirrors in code
 */

#include <QtOpenGL>
#include <GL/glu.h>
#include <QApplication>
#include <QTimer>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QFile>
#include <QUrl>
#include <QDir>
#include <QNetworkRequest>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QDialog>
#include <QVBoxLayout>
#include <QProgressBar>
#include <QLabel>
#include <QMessageBox>
#include <QEventLoop>
#include <QFileInfo>
#include <QOpenGLFunctions>
#include <QHBoxLayout>
#include <QImage>
#include <QGLWidget>
#include <QMap>
#include <QQueue>
#include <QMutex>
#include <QMutexLocker>
#include <QThread>
#include <QDateTime>
#include <QTextStream>
#include <QStack>
#include <QVariant>
#include <math.h>
#include <QDebug>
#include <cstdlib>
#include <cstdio>

// ---------------------------
// 0. Logging framework (no macros)
// ---------------------------
class Logger {
public:
    static Logger& instance() {
        static Logger inst;
        return inst;
    }

    void setFile(const QString& path) {
        QMutexLocker lock(&mMutex);
        if (mFile.isOpen()) mFile.close();
        mFile.setFileName(path);
        if (!mFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
            fprintf(stderr, "Logger: failed to open %s\n", qPrintable(path));
            return;
        }
        mStream.setDevice(&mFile);
        mStream.setCodec("UTF-8");
        log("Logger", "init", QString("Opened log file: %1").arg(path));
    }

    void log(const char* cls, const char* func, const QString& msg) {
        QMutexLocker lock(&mMutex);
        QString ts = QDateTime::currentDateTime().toString(Qt::ISODateWithMs);
        QString line = QString("[%1] %2::%3 | %4\n").arg(ts, cls, func, msg);
        fprintf(stdout, "%s", line.toLocal8Bit().constData());
        fflush(stdout);
        if (mFile.isOpen()) { mStream << line; mStream.flush(); }
    }

    void enter(const char* cls, const char* func, const QString& args = QString()) {
        log(cls, func, QString("ENTER %1").arg(args));
        QMutexLocker lock(&mMutex);
        mStack.push(QString("%1::%2").arg(cls, func));
    }

    void leave(const char* cls, const char* func, const QString& result = QString()) {
        log(cls, func, QString("LEAVE %1").arg(result));
        QMutexLocker lock(&mMutex);
        if (!mStack.isEmpty()) mStack.pop();
    }

private:
    Logger() {}
    Q_DISABLE_COPY(Logger)
    QMutex mMutex;
    QFile mFile;
    QTextStream mStream;
    QStack<QString> mStack;
};

// ---------------------------
// 1. Constants & helpers
// ---------------------------
namespace Constants {
    const float PI = 3.14159265358979323846f;
    const float DEGREES_TO_RADIANS = PI / 180.0f;
    const float RADIANS_TO_DEGREES = 180.0f / PI;
    const double EARTH_MEAN_RADIUS = 6371.0;
    const double CAMERA_INITIAL_ALTITUDE = 15000.0;
    const float CAMERA_LERP_FACTOR = 0.05f;

    const QString DEFAULT_TEXTURE_URL = "http://antwrp.gsfc.nasa.gov/apod/image/0304/bluemarble2k_big.jpg";
    const QString DEFAULT_TEXTURE_FILE = "earth_texture.jpg";

    const QString STAR_TEXTURE_URL = "https://cdn.spacetelescope.org/archives/images/wallpaper3/heic0604a.jpg";
    const QString STAR_TEXTURE_FILE = "star_background.jpg";

    const QString TILE_BASE_URL = "http://a0.ortho.tiles.virtualearth.net/tiles/";

    static const QStringList EARTH_TEXTURE_MIRRORS = {
        "https://eoimages.gsfc.nasa.gov/images/imagerecords/74000/74420/world.topo.bathy.200412.3x5400x2700.jpg",
        "https://www.nasa.gov/sites/default/files/thumbnails/image/blue_marble.jpg"
    };

    static const QStringList STAR_TEXTURE_MIRRORS = {};
}

struct SimpleVector { double x; double y; double z; };
struct GeodeticPosition { double latitude; double longitude; double altitude; };
struct ScreenCoordinates { int x; int y; };

// ---------------------------
// 2. CLI progress bar helper
// ---------------------------
class CliProgress {
public:
    static void print(const QString& label, qint64 received, qint64 total) {
        Logger::instance().enter("CliProgress", "print", QString("label=%1, recv=%2, total=%3").arg(label).arg(received).arg(total));
        static QMutex m;
        QMutexLocker lock(&m);
        double pct = (total > 0) ? (received * 100.0 / total) : 0.0;
        const int barWidth = 30;
        int filled = (int)(pct / 100.0 * barWidth);
        if (filled < 0) filled = 0;
        if (filled > barWidth) filled = barWidth;

        QString bar; bar.reserve(barWidth);
        for (int i = 0; i < barWidth; ++i) bar.append(i < filled ? '#' : '.');

        QString line = QString("\r[%1] %2% — %3 (%4 KB / %5 KB)")
                       .arg(bar)
                       .arg((int)pct, 3)
                       .arg(label, -24)
                       .arg(received / 1024, 6)
                       .arg(total / 1024, 6);

        fprintf(stdout, "%s", line.toLocal8Bit().constData());
        fflush(stdout);

        if (total > 0 && received >= total) { fprintf(stdout, "\n"); fflush(stdout); }
        Logger::instance().leave("CliProgress", "print", QString("pct=%1").arg(pct));
    }
};

// ---------------------------
// 3. Utilities
// ---------------------------
class Utilities {
public:
    static SimpleVector geodeticToXYZ(const GeodeticPosition& g) {
        Logger::instance().enter("Utilities", "geodeticToXYZ", QString("lat=%1, lon=%2, alt=%3").arg(g.latitude).arg(g.longitude).arg(g.altitude));
        double r = g.altitude + Constants::EARTH_MEAN_RADIUS;
        double lat = g.latitude * Constants::DEGREES_TO_RADIANS;
        double lon = g.longitude * Constants::DEGREES_TO_RADIANS;
        SimpleVector v;
        v.x = r * cos(lat) * cos(lon);
        v.y = r * cos(lat) * sin(lon);
        v.z = r * sin(lat);
        Logger::instance().leave("Utilities", "geodeticToXYZ", QString("x=%1,y=%2,z=%3").arg(v.x).arg(v.y).arg(v.z));
        return v;
    }
    static GeodeticPosition xyzToGeodetic(const SimpleVector& p) {
        Logger::instance().enter("Utilities", "xyzToGeodetic", QString("x=%1,y=%2,z=%3").arg(p.x).arg(p.y).arg(p.z));
        GeodeticPosition g;
        double r = sqrt(p.x*p.x + p.y*p.y + p.z*p.z);
        g.latitude = asin(p.z / r) * Constants::RADIANS_TO_DEGREES;
        g.longitude = atan2(p.y, p.x) * Constants::RADIANS_TO_DEGREES;
        g.altitude = r - Constants::EARTH_MEAN_RADIUS;
        Logger::instance().leave("Utilities", "xyzToGeodetic", QString("lat=%1,lon=%2,alt=%3").arg(g.latitude).arg(g.longitude).arg(g.altitude));
        return g;
    }
    static SimpleVector screenToWorld(const ScreenCoordinates& s) {
        Logger::instance().enter("Utilities", "screenToWorld", QString("sx=%1, sy=%2").arg(s.x).arg(s.y));
        SimpleVector v; GLdouble x, y, z; GLdouble model[16], proj[16]; GLint view[4]; GLfloat winX, winY, winZ;
        glGetIntegerv(GL_VIEWPORT, view);
        winX = (float)s.x; winY = (float)view[3] - (float)s.y;
        glReadPixels((int)winX, (int)winY, 1, 1, GL_DEPTH_COMPONENT, GL_FLOAT, &winZ);
        glGetDoublev(GL_MODELVIEW_MATRIX, model); glGetDoublev(GL_PROJECTION_MATRIX, proj);
        gluUnProject(winX, winY, winZ, model, proj, view, &x, &y, &z);
        v.x = x; v.y = y; v.z = z;
        Logger::instance().leave("Utilities", "screenToWorld", QString("wx=%1,wy=%2,wz=%3").arg(v.x).arg(v.y).arg(v.z));
        return v;
    }
    static SimpleVector worldToScreen(const SimpleVector& w) {
        Logger::instance().enter("Utilities", "worldToScreen", QString("wx=%1,wy=%2,wz=%3").arg(w.x).arg(w.y).arg(w.z));
        SimpleVector v; GLdouble model[16], proj[16], sx, sy, sz; GLint view[4];
        glGetDoublev(GL_MODELVIEW_MATRIX, model); glGetDoublev(GL_PROJECTION_MATRIX, proj); glGetIntegerv(GL_VIEWPORT, view);
        gluProject(w.x, w.y, w.z, model, proj, view, &sx, &sy, &sz);
        v.x = sx; v.y = view[3] - sy; v.z = sz;
        Logger::instance().leave("Utilities", "worldToScreen", QString("sx=%1,sy=%2,sz=%3").arg(v.x).arg(v.y).arg(v.z));
        return v;
    }
};

// ---------------------------
// 4. Camera
// ---------------------------
class Camera {
public:
    enum DiscreteMove { MOVE_FORWARD, MOVE_BACKWARD, YAW_LEFT, YAW_RIGHT };
    static Camera* getInstance() {
        Logger::instance().enter("Camera", "getInstance");
        if (!mInstance) { mInstance = new Camera(); Logger::instance().log("Camera","getInstance","created singleton"); }
        Logger::instance().leave("Camera", "getInstance");
        return mInstance;
    }
    Camera() {
        Logger::instance().enter("Camera", "Camera");
        mPosition.latitude = mDesiredPosition.latitude = 0.0;
        mPosition.longitude = mDesiredPosition.longitude = 0.0;
        mPosition.altitude = mDesiredPosition.altitude = Constants::CAMERA_INITIAL_ALTITUDE;
        mDesiredYaw = Constants::PI / 2.0; mDesiredLookAtAltitude = -50.0; mDesiredTilt = 0.0;
        computeUpVectorAndLookAt();
        Logger::instance().leave("Camera", "Camera", QString("alt=%1").arg(mPosition.altitude));
    }
    void update(double elapsedTime) {
        Logger::instance().enter("Camera", "update", QString("dt=%1").arg(elapsedTime));
        mPosition.latitude = lerp(mPosition.latitude, mDesiredPosition.latitude, Constants::CAMERA_LERP_FACTOR);
        mPosition.longitude = lerp(mPosition.longitude, mDesiredPosition.longitude, Constants::CAMERA_LERP_FACTOR);
        mPosition.altitude = lerp(mPosition.altitude, mDesiredPosition.altitude, Constants::CAMERA_LERP_FACTOR);
        mPositionXYZ = Utilities::geodeticToXYZ(mPosition);
        mLookAt = lerpVector(mLookAt, mDesiredLookAt, Constants::CAMERA_LERP_FACTOR);
        mUpVector = lerpVector(mUpVector, mDesiredUpVector, Constants::CAMERA_LERP_FACTOR);
        Logger::instance().leave("Camera", "update", QString("lat=%1,lon=%2,alt=%3").arg(mPosition.latitude).arg(mPosition.longitude).arg(mPosition.altitude));
    }
    void moveByScreen(const ScreenCoordinates& a, const ScreenCoordinates& b) {
        Logger::instance().enter("Camera", "moveByScreen", QString("ax=%1,ay=%2,bx=%3,by=%4").arg(a.x).arg(a.y).arg(b.x).arg(b.y));
        double dx = b.x - a.x; double dy = b.y - a.y;
        double lonF = 0.1 * (mPosition.altitude / Constants::CAMERA_INITIAL_ALTITUDE);
        double latF = 0.05 * (mPosition.altitude / Constants::CAMERA_INITIAL_ALTITUDE);
        mDesiredPosition.longitude += dx * lonF;
        mDesiredPosition.latitude += dy * latF;
        if (mDesiredPosition.longitude > 180.0) mDesiredPosition.longitude -= 360.0;
        if (mDesiredPosition.longitude < -180.0) mDesiredPosition.longitude += 360.0;
        if (mDesiredPosition.latitude > 89.9) mDesiredPosition.latitude = 89.9;
        if (mDesiredPosition.latitude < -89.9) mDesiredPosition.latitude = -89.9;
        computeUpVectorAndLookAt();
        Logger::instance().leave("Camera", "moveByScreen", QString("dlat=%1,dlon=%2").arg(mDesiredPosition.latitude).arg(mDesiredPosition.longitude));
    }
    void moveByDiscrete(int m) {
        Logger::instance().enter("Camera", "moveByDiscrete", QString("move=%1").arg(m));
        if (m == MOVE_FORWARD) mDesiredPosition.altitude -= mDesiredPosition.altitude * 0.1;
        else if (m == MOVE_BACKWARD) mDesiredPosition.altitude += mDesiredPosition.altitude * 0.1;
        else if (m == YAW_LEFT) mDesiredYaw += 0.05;
        else if (m == YAW_RIGHT) mDesiredYaw -= 0.05;
        if (mDesiredPosition.altitude < 100.0) mDesiredPosition.altitude = 100.0;
        if (mDesiredPosition.altitude > 200000.0) mDesiredPosition.altitude = 200000.0;
        computeUpVectorAndLookAt();
        Logger::instance().leave("Camera", "moveByDiscrete", QString("alt=%1,yaw=%2").arg(mDesiredPosition.altitude).arg(mDesiredYaw));
    }
    void setScreenSize(const ScreenCoordinates& s) { Logger::instance().enter("Camera","setScreenSize",QString("w=%1,h=%2").arg(s.x).arg(s.y)); mScreenSize = s; Logger::instance().leave("Camera","setScreenSize"); }
    void computeUpVectorAndLookAt() {
        Logger::instance().enter("Camera", "computeUpVectorAndLookAt", QString("dlat=%1,dlon=%2,alt=%3").arg(mDesiredPosition.latitude).arg(mDesiredPosition.longitude).arg(mDesiredPosition.altitude));
        SimpleVector desiredPos = Utilities::geodeticToXYZ(mDesiredPosition);
        float radius = mDesiredPosition.altitude + Constants::EARTH_MEAN_RADIUS;
        mDesiredUpVector.x = desiredPos.x / radius; mDesiredUpVector.y = desiredPos.y / radius; mDesiredUpVector.z = desiredPos.z / radius;
        mDesiredLookAt.x = 0.0; mDesiredLookAt.y = 0.0; mDesiredLookAt.z = 0.0;
        Logger::instance().leave("Camera", "computeUpVectorAndLookAt", QString("up=(%1,%2,%3)").arg(mDesiredUpVector.x).arg(mDesiredUpVector.y).arg(mDesiredUpVector.z));
    }
    SimpleVector getPosition() const { Logger::instance().enter("Camera","getPosition"); Logger::instance().leave("Camera","getPosition"); return mPositionXYZ; }
    SimpleVector getLookAt() const { Logger::instance().enter("Camera","getLookAt"); Logger::instance().leave("Camera","getLookAt"); return mLookAt; }
    SimpleVector getUpVector() const { Logger::instance().enter("Camera","getUpVector"); Logger::instance().leave("Camera","getUpVector"); return mUpVector; }

private:
    static Camera* mInstance;
    SimpleVector mPositionXYZ, mLookAt, mUpVector;
    GeodeticPosition mPosition, mDesiredPosition;
    SimpleVector mDesiredLookAt, mDesiredUpVector;
    ScreenCoordinates mScreenSize;
    float mDesiredYaw, mDesiredLookAtAltitude, mDesiredTilt;

    static double lerp(double s, double e, double a) { return s + a * (e - s); }
    static SimpleVector lerpVector(const SimpleVector& s, const SimpleVector& e, double a) {
        SimpleVector r; r.x = lerp(s.x, e.x, a); r.y = lerp(s.y, e.y, a); r.z = lerp(s.z, e.z, a); return r;
    }
};
Camera* Camera::mInstance = nullptr;

// ---------------------------
// 5. Earth (geometry, textures)
// ---------------------------
enum ImageryType { AERIAL, MAP };

class Earth {
public:
    static Earth* getInstance() {
        Logger::instance().enter("Earth","getInstance");
        if (!mInstance) { mInstance = new Earth(); Logger::instance().log("Earth","getInstance","created singleton"); }
        Logger::instance().leave("Earth","getInstance");
        return mInstance;
    }
    Earth() {
        Logger::instance().enter("Earth","Earth");
        mEarthTextureHandle = 0; mStarTextureHandle = 0;
        mNumberOfTileSubdivisions = 1; mRenderLatLonGrid = true;
        for (int i = 0; i < NUMBER_OF_DISPLAY_LISTS; i++) mDisplayLists[i] = 0;
        Logger::instance().leave("Earth","Earth");
    }

    void render() {
        Logger::instance().enter("Earth","render");
        renderStarBackground();
        glEnable(GL_TEXTURE_2D); glEnable(GL_LIGHTING); glEnable(GL_LIGHT0);
        glBindTexture(GL_TEXTURE_2D, mEarthTextureHandle);
        glPushMatrix();
        if (mDisplayLists[EARTH_SPHERE_LIST]) glCallList(mDisplayLists[EARTH_SPHERE_LIST]);
        glPopMatrix();
        glDisable(GL_TEXTURE_2D);

        if (mRenderLatLonGrid) {
            GLboolean prevLighting = glIsEnabled(GL_LIGHTING);
            if (prevLighting) glDisable(GL_LIGHTING);
            glColor4f(0.0f, 0.7f, 0.0f, 1.0f); glLineWidth(1.0f);
            for (double lon = 0.0; lon < 360.0; lon += 15.0) renderLongitudeLine(lon);
            for (double lat = -90.0; lat <= 90.0; lat += 15.0) renderLatitudeLine(lat);
            if (prevLighting) glEnable(GL_LIGHTING);
        }
        Logger::instance().leave("Earth","render");
    }

    void renderLongitudeLine(double longitude) {
        Logger::instance().enter("Earth","renderLongitudeLine", QString("lon=%1").arg(longitude));
        int n = 360; double phi = longitude * Constants::DEGREES_TO_RADIANS;
        glBegin(GL_LINE_STRIP);
        for (int i = -n / 4; i <= n / 4; i++) {
            double theta = (double)i * Constants::DEGREES_TO_RADIANS;
            double x = Constants::EARTH_MEAN_RADIUS * cos(theta) * cos(phi);
            double y = Constants::EARTH_MEAN_RADIUS * cos(theta) * sin(phi);
            double z = Constants::EARTH_MEAN_RADIUS * sin(theta);
            glVertex3f(x, y, z);
        }
        glEnd();
        Logger::instance().leave("Earth","renderLongitudeLine");
    }

    void renderLatitudeLine(double latitude) {
        Logger::instance().enter("Earth","renderLatitudeLine", QString("lat=%1").arg(latitude));
        int n = 360; double latRad = latitude * Constants::DEGREES_TO_RADIANS;
        double radius = Constants::EARTH_MEAN_RADIUS * cos(latRad);
        double z = Constants::EARTH_MEAN_RADIUS * sin(latRad);
        glBegin(GL_LINE_STRIP);
        for (int i = 0; i <= n; i++) {
            double lonRad = (double)i * Constants::DEGREES_TO_RADIANS;
            double x = radius * cos(lonRad); double y = radius * sin(lonRad);
            glVertex3f(x, y, z);
        }
        glEnd();
        Logger::instance().leave("Earth","renderLatitudeLine");
    }

    void createSphereGeometry() {
        Logger::instance().enter("Earth","createSphereGeometry");
        if (mDisplayLists[EARTH_SPHERE_LIST]) glDeleteLists(mDisplayLists[EARTH_SPHERE_LIST], 1);
        mDisplayLists[EARTH_SPHERE_LIST] = glGenLists(1);
        glNewList(mDisplayLists[EARTH_SPHERE_LIST], GL_COMPILE);
        GLUquadric* earthQuad = gluNewQuadric(); gluQuadricTexture(earthQuad, GL_TRUE);
        gluSphere(earthQuad, Constants::EARTH_MEAN_RADIUS, 64, 64);
        gluDeleteQuadric(earthQuad); glEndList();

        if (mDisplayLists[STAR_SPHERE_LIST]) glDeleteLists(mDisplayLists[STAR_SPHERE_LIST], 1);
        mDisplayLists[STAR_SPHERE_LIST] = glGenLists(1);
        glNewList(mDisplayLists[STAR_SPHERE_LIST], GL_COMPILE);
        GLUquadric* starQuad = gluNewQuadric(); gluQuadricTexture(starQuad, GL_TRUE);
        gluSphere(starQuad, 250000.0, 32, 32);
        gluDeleteQuadric(starQuad); glEndList();
        Logger::instance().leave("Earth","createSphereGeometry");
    }

    void loadTextures(QOpenGLFunctions *f, const QString& earthTexturePath) {
        Logger::instance().enter("Earth","loadTextures", QString("path=%1").arg(earthTexturePath));
        // Earth texture
        QFile earthFile(earthTexturePath);
        if (earthFile.exists()) {
            QImage image(earthFile.fileName());
            if (!image.isNull()) {
                QImage texture = QGLWidget::convertToGLFormat(image);
                glGenTextures(1, &mEarthTextureHandle);
                glBindTexture(GL_TEXTURE_2D, mEarthTextureHandle);
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, texture.width(), texture.height(), 0, GL_RGBA, GL_UNSIGNED_BYTE, texture.bits());
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                if (f) f->glGenerateMipmap(GL_TEXTURE_2D);
                glBindTexture(GL_TEXTURE_2D, 0);
                Logger::instance().log("Earth","loadTextures", QString("Earth texture loaded id=%1").arg(mEarthTextureHandle));
            } else {
                Logger::instance().log("Earth","loadTextures", "Earth image invalid");
                qCritical("FEHLER: Konnte Bilddatei nicht lesen oder ist leer: %s", qPrintable(earthTexturePath));
            }
        } else {
            Logger::instance().log("Earth","loadTextures","Earth texture missing, creating placeholder");
            glGenTextures(1, &mEarthTextureHandle);
            glBindTexture(GL_TEXTURE_2D, mEarthTextureHandle);
            unsigned char data[] = { 255, 0, 0, 255 };
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
            glBindTexture(GL_TEXTURE_2D, 0);
        }

        // Star texture
        QString starFilePath = QDir::currentPath() + "/" + Constants::STAR_TEXTURE_FILE;
        Logger::instance().log("Earth","loadTextures", QString("star attempt path=%1").arg(starFilePath));
        QFile starFile(starFilePath);
        if (starFile.exists()) {
            QImage starImage(starFile.fileName());
            if (!starImage.isNull()) {
                QImage starTexture = QGLWidget::convertToGLFormat(starImage);
                glGenTextures(1, &mStarTextureHandle);
                glBindTexture(GL_TEXTURE_2D, mStarTextureHandle);
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, starTexture.width(), starTexture.height(), 0, GL_RGBA, GL_UNSIGNED_BYTE, starTexture.bits());
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                if (f) f->glGenerateMipmap(GL_TEXTURE_2D);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                glBindTexture(GL_TEXTURE_2D, 0);
                Logger::instance().log("Earth","loadTextures", QString("Star texture loaded id=%1").arg(mStarTextureHandle));
            } else {
                Logger::instance().log("Earth","loadTextures","Star image invalid -> procedural");
                generateProceduralStarTexture(f);
            }
        } else {
            Logger::instance().log("Earth","loadTextures","Star texture missing -> procedural");
            generateProceduralStarTexture(f);
        }
        Logger::instance().leave("Earth","loadTextures");
    }

private:
    void renderStarBackground() {
        Logger::instance().enter("Earth","renderStarBackground");
        if (mStarTextureHandle == 0 || mDisplayLists[STAR_SPHERE_LIST] == 0) { Logger::instance().leave("Earth","renderStarBackground","skip"); return; }
        GLboolean prevLighting = glIsEnabled(GL_LIGHTING);
        GLboolean prevDepth = glIsEnabled(GL_DEPTH_TEST);
        if (prevLighting) glDisable(GL_LIGHTING);
        if (prevDepth) glDisable(GL_DEPTH_TEST);
        glFrontFace(GL_CW);
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, mStarTextureHandle);
        glPushMatrix();
        glCallList(mDisplayLists[STAR_SPHERE_LIST]);
        glPopMatrix();
        glBindTexture(GL_TEXTURE_2D, 0);
        glDisable(GL_TEXTURE_2D);
        glFrontFace(GL_CCW);
        if (prevDepth) glEnable(GL_DEPTH_TEST);
        if (prevLighting) glEnable(GL_LIGHTING);
        Logger::instance().leave("Earth","renderStarBackground");
    }

    void generateProceduralStarTexture(QOpenGLFunctions* f) {
        Logger::instance().enter("Earth","generateProceduralStarTexture");
        const int W = 2048, H = 1024;
        QImage img(W, H, QImage::Format_ARGB32);
        img.fill(QColor(0, 0, 0, 255));
        std::srand(1337);

        auto putStar = [&](int cx, int cy, int size, int brightness) {
            for (int dy = -size; dy <= size; ++dy) {
                for (int dx = -size; dx <= size; ++dx) {
                    int x = cx + dx, y = cy + dy;
                    if (x < 0 || x >= W || y < 0 || y >= H) continue;
                    int dist2 = dx*dx + dy*dy;
                    int rad2 = size*size;
                    if (dist2 <= rad2) img.setPixel(x, y, qRgb(brightness, brightness, brightness));
                }
            }
        };

        int faintCount = 35000;
        for (int i = 0; i < faintCount; ++i) {
            int x = std::rand() % W; int y = std::rand() % H;
            int b = 140 + (std::rand() % 60); img.setPixel(x, y, qRgb(b, b, b));
        }

        int midCount = 8000;
        for (int i = 0; i < midCount; ++i) {
            int x = std::rand() % W; int y = std::rand() % H;
            int b = 200 + (std::rand() % 40); putStar(x, y, 1, b);
        }

        int brightCount = 1200;
        for (int i = 0; i < brightCount; ++i) {
            int x = std::rand() % W; int y = std::rand() % H;
            int b = 240 + (std::rand() % 15); putStar(x, y, 2, b);
        }

        QImage glTex = QGLWidget::convertToGLFormat(img);
        glGenTextures(1, &mStarTextureHandle);
        glBindTexture(GL_TEXTURE_2D, mStarTextureHandle);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, glTex.width(), glTex.height(), 0, GL_RGBA, GL_UNSIGNED_BYTE, glTex.bits());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        if (f) f->glGenerateMipmap(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, 0);

        Logger::instance().log("Earth","generateProceduralStarTexture", QString("starTexId=%1").arg(mStarTextureHandle));
        QString outPath = QDir::currentPath() + "/" + Constants::STAR_TEXTURE_FILE;
        bool saved = img.save(outPath, "JPG", 90);
        Logger::instance().log("Earth","generateProceduralStarTexture", saved ? QString("saved=%1").arg(outPath) : QString("save failed=%1").arg(outPath));
        Logger::instance().leave("Earth","generateProceduralStarTexture");
    }

    static Earth* mInstance;
    GLuint mEarthTextureHandle, mStarTextureHandle;
    int mNumberOfTileSubdivisions;
    bool mRenderLatLonGrid;
    static const int NUMBER_OF_DISPLAY_LISTS = 3;
    GLuint mDisplayLists[NUMBER_OF_DISPLAY_LISTS];
    static const int EARTH_SPHERE_LIST = 0;
    static const int STAR_SPHERE_LIST = 1;
};
Earth* Earth::mInstance = nullptr;

// ---------------------------
// 6. SatelliteImageDownloader (CLI progress, capped concurrency)
// ---------------------------
class SatelliteImageDownloader : public QObject {
    Q_OBJECT
public:
    static SatelliteImageDownloader* getInstance() {
        Logger::instance().enter("SatelliteImageDownloader","getInstance");
        if (!mInstance) { mInstance = new SatelliteImageDownloader(); Logger::instance().log("SatelliteImageDownloader","getInstance","created singleton"); }
        Logger::instance().leave("SatelliteImageDownloader","getInstance");
        return mInstance;
    }
    SatelliteImageDownloader() {
        Logger::instance().enter("SatelliteImageDownloader","SatelliteImageDownloader");
        setImageryType(AERIAL);
        Logger::instance().leave("SatelliteImageDownloader","SatelliteImageDownloader");
    }

    void setImageryType(int imageryType) {
        Logger::instance().enter("SatelliteImageDownloader","setImageryType", QString("type=%1").arg(imageryType));
        if (imageryType == AERIAL) { mImageryType = "a"; mImageryFileExtension = ".jpeg"; }
        else if (imageryType == MAP) { mImageryType = "r"; mImageryFileExtension = ".png"; }
        Logger::instance().leave("SatelliteImageDownloader","setImageryType", QString("code=%1, ext=%2").arg(mImageryType, mImageryFileExtension));
    }

    QString tileToQuadKey(int column, int row, int zoomLevel) {
        Logger::instance().enter("SatelliteImageDownloader","tileToQuadKey", QString("col=%1,row=%2,zoom=%3").arg(column).arg(row).arg(zoomLevel));
        QString quad = ""; int mask = 0; int cell = 0;
        for (int i = zoomLevel; i > 0; i--) {
            mask = 1 << (i - 1); cell = 0;
            if ((column & mask) != 0) cell++;
            if ((row & mask) != 0) cell += 2;
            quad.append(QString::number(cell));
        }
        Logger::instance().leave("SatelliteImageDownloader","tileToQuadKey", QString("quad=%1").arg(quad));
        return quad;
    }

    QString getUrl(int column, int row, int zoomLevel, QString& fileName) {
        Logger::instance().enter("SatelliteImageDownloader","getUrl", QString("col=%1,row=%2,zoom=%3").arg(column).arg(row).arg(zoomLevel));
        QString quadKey = tileToQuadKey(column, row, zoomLevel);
        if (zoomLevel == 0 && quadKey.isEmpty()) quadKey = "0";
        QString url = Constants::TILE_BASE_URL + mImageryType + quadKey + mImageryFileExtension + "?g=15";
        QString fileExtension = (mImageryFileExtension == ".jpeg") ? ".jpg" : ".png";
        fileName = mImageryType + quadKey + fileExtension;
        Logger::instance().leave("SatelliteImageDownloader","getUrl", QString("url=%1,file=%2").arg(url, fileName));
        return url;
    }

    void downloadTile(int column, int row, int zoomLevel) {
        Logger::instance().enter("SatelliteImageDownloader","downloadTile", QString("col=%1,row=%2,zoom=%3").arg(column).arg(row).arg(zoomLevel));
        QString fileName; QString url = getUrl(column, row, zoomLevel, fileName);
        QString filePath = QDir::currentPath() + "/tiles/" + fileName;
        if (QFile::exists(filePath)) { Logger::instance().log("SatelliteImageDownloader","downloadTile", QString("exists=%1").arg(fileName)); Logger::instance().leave("SatelliteImageDownloader","downloadTile","skip"); return; }
        QDir dir; if (!dir.mkpath(QDir::currentPath() + "/tiles")) { qCritical("Konnte Kachelverzeichnis nicht erstellen."); Logger::instance().leave("SatelliteImageDownloader","downloadTile","dir fail"); return; }

        QNetworkRequest request{QUrl{url}};
        request.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
        request.setTransferTimeout(20000);
#endif
        request.setRawHeader("User-Agent", QByteArray("SimpleEarthViewer/1.0 (Berlin)"));

        m_queue.enqueue({request, filePath});
        Logger::instance().log("SatelliteImageDownloader","downloadTile", QString("enqueued=%1").arg(fileName));
        pumpQueue();
        Logger::instance().leave("SatelliteImageDownloader","downloadTile");
    }

private slots:
    void onTileDownloadFinished() {
        Logger::instance().enter("SatelliteImageDownloader","onTileDownloadFinished");
        QNetworkReply *reply = qobject_cast<QNetworkReply*>(sender());
        if (!reply) { Logger::instance().leave("SatelliteImageDownloader","onTileDownloadFinished","no reply"); return; }
        QString savePath = reply->property("savePath").toString();

        if (reply->error() == QNetworkReply::NoError) {
            QFile file(savePath);
            if (file.open(QIODevice::WriteOnly)) {
                file.write(reply->readAll()); file.close();
                Logger::instance().log("SatelliteImageDownloader","onTileDownloadFinished", QString("saved=%1").arg(QFileInfo(savePath).fileName()));
            } else {
                qCritical("FEHLER beim Speichern der Kachel (%s): %s", qPrintable(QFileInfo(savePath).fileName()), qPrintable(file.errorString()));
                Logger::instance().log("SatelliteImageDownloader","onTileDownloadFinished","file open failed");
            }
        } else {
            qCritical("FEHLER beim Kachel-Download (%s) - %s: %s",
                      qPrintable(QFileInfo(savePath).fileName()),
                      qPrintable(reply->errorString()), qPrintable(reply->url().toString()));
            QFile::remove(savePath);
            Logger::instance().log("SatelliteImageDownloader","onTileDownloadFinished", "removed partial");
        }

        fprintf(stdout, "\n"); fflush(stdout);
        reply->deleteLater();

        if (m_active > 0) m_active--;
        Logger::instance().log("SatelliteImageDownloader","onTileDownloadFinished", QString("active=%1").arg(m_active));
        pumpQueue();
        Logger::instance().leave("SatelliteImageDownloader","onTileDownloadFinished");
    }

private:
    struct TileReq { QNetworkRequest req; QString path; };
    void pumpQueue() {
        Logger::instance().enter("SatelliteImageDownloader","pumpQueue", QString("active=%1,queued=%2").arg(m_active).arg(m_queue.size()));
        while (m_active < m_maxActive && !m_queue.isEmpty()) {
            TileReq tr = m_queue.dequeue();
            QNetworkReply *reply = m_networkManager.get(tr.req);
            reply->setProperty("savePath", tr.path);
            reply->setProperty("label", QFileInfo(tr.path).fileName());
            QObject::connect(reply, &QNetworkReply::downloadProgress, this,
                [reply](qint64 received, qint64 total) {
                    CliProgress::print(reply->property("label").toString(), received, total);
                });
            connect(reply, &QNetworkReply::finished, this, &SatelliteImageDownloader::onTileDownloadFinished);
            m_active++;
            Logger::instance().log("SatelliteImageDownloader","pumpQueue", QString("started=%1").arg(QFileInfo(tr.path).fileName()));
        }
        Logger::instance().leave("SatelliteImageDownloader","pumpQueue");
    }

    static SatelliteImageDownloader* mInstance;
    QString mImageryType, mImageryFileExtension;
    QNetworkAccessManager m_networkManager;
    QQueue<TileReq> m_queue;
    int m_active{0};
    const int m_maxActive{4};
};
SatelliteImageDownloader* SatelliteImageDownloader::mInstance = nullptr;

// ---------------------------
/* FileDownloader: blocking with redirects, timeouts, UA */
class FileDownloader : public QObject {
    Q_OBJECT
public:
    explicit FileDownloader(QObject *parent = nullptr) : QObject(parent), m_reply(nullptr), m_file(nullptr) { Logger::instance().enter("FileDownloader","FileDownloader"); Logger::instance().leave("FileDownloader","FileDownloader"); }
    void startDownload(const QUrl &url, const QString &savePath) {
        Logger::instance().enter("FileDownloader","startDownload", QString("url=%1, save=%2").arg(url.toString(), savePath));
        if (m_reply) { Logger::instance().leave("FileDownloader","startDownload","busy"); return; }
        m_savePath = savePath;
        m_file = new QFile(m_savePath);
        if (!m_file->open(QIODevice::WriteOnly)) {
            qCritical("Konnte Datei nicht zum Schreiben öffnen: %s", qPrintable(m_savePath));
            Logger::instance().log("FileDownloader","startDownload","open failed");
            delete m_file; m_file = nullptr; emit downloadFinished(false); Logger::instance().leave("FileDownloader","startDownload","fail"); return;
        }
        QNetworkRequest request{url};
        request.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
        request.setTransferTimeout(30000);
#endif
        request.setRawHeader("User-Agent", QByteArray("SimpleEarthViewer/1.0 (Berlin)"));
        m_reply = m_networkManager.get(request);
        connect(m_reply, &QNetworkReply::downloadProgress, this, &FileDownloader::onDownloadProgress);
        connect(m_reply, &QNetworkReply::readyRead, this, &FileDownloader::onReadyRead);
        connect(m_reply, &QNetworkReply::finished, this, &FileDownloader::onDownloadFinished);
        Logger::instance().leave("FileDownloader","startDownload","started");
    }

signals:
    void downloadProgress(qint64 bytesReceived, qint64 bytesTotal);
    void downloadFinished(bool success);

private slots:
    void onReadyRead() {
        Logger::instance().enter("FileDownloader","onReadyRead");
        if (m_file && m_reply) m_file->write(m_reply->readAll());
        Logger::instance().leave("FileDownloader","onReadyRead");
    }
    void onDownloadProgress(qint64 r, qint64 t) {
        Logger::instance().enter("FileDownloader","onDownloadProgress", QString("r=%1,t=%2").arg(r).arg(t));
        emit downloadProgress(r, t);
        Logger::instance().leave("FileDownloader","onDownloadProgress");
    }
    void onDownloadFinished() {
        Logger::instance().enter("FileDownloader","onDownloadFinished");
        if (!m_reply) { Logger::instance().leave("FileDownloader","onDownloadFinished","no reply"); return; }
        bool success = (m_reply->error() == QNetworkReply::NoError);
        if (m_file) { m_file->close(); delete m_file; m_file = nullptr; }
        if (m_reply->error() != QNetworkReply::NoError) {
            qCritical("Download Fehler: %s (URL: %s)", qPrintable(m_reply->errorString()), qPrintable(m_reply->url().toString()));
            QFile::remove(m_savePath); success = false;
            Logger::instance().log("FileDownloader","onDownloadFinished","error and removed");
        } else {
            Logger::instance().log("FileDownloader","onDownloadFinished", QString("saved=%1").arg(m_savePath));
        }
        m_reply->deleteLater(); m_reply = nullptr;
        emit downloadFinished(success);
        Logger::instance().leave("FileDownloader","onDownloadFinished", QString("success=%1").arg(success));
    }

private:
    QNetworkAccessManager m_networkManager;
    QNetworkReply *m_reply;
    QFile *m_file;
    QString m_savePath;
};

// ---------------------------
// 7. InitialTextureDownloader (mirror-aware, GUI+CLI progress)
// ---------------------------
class InitialTextureDownloader : public QObject {
    Q_OBJECT
public:
    explicit InitialTextureDownloader(const QString& primaryUrl, const QString& fileName,
                                      const QStringList& mirrors = QStringList(), QObject *parent = nullptr)
        : QObject(parent), m_primaryUrl(primaryUrl), m_fileName(fileName), m_mirrors(mirrors) {
        Logger::instance().enter("InitialTextureDownloader","InitialTextureDownloader", QString("primary=%1,file=%2").arg(primaryUrl, fileName));
        m_filePath = QDir::currentPath() + "/" + m_fileName;
        connect(&m_downloader, &FileDownloader::downloadProgress, this, &InitialTextureDownloader::handleDownloadProgress);
        connect(&m_downloader, &FileDownloader::downloadFinished, this, &InitialTextureDownloader::handleDownloadFinished);
        Logger::instance().leave("InitialTextureDownloader","InitialTextureDownloader");
    }

    bool checkAndDownload() {
        Logger::instance().enter("InitialTextureDownloader","checkAndDownload", QString("filePath=%1").arg(m_filePath));
        if (QFile::exists(m_filePath)) {
            emit overallStatus(100, QString("Datei existiert: %1").arg(m_fileName));
            Logger::instance().leave("InitialTextureDownloader","checkAndDownload","exists");
            return true;
        }

        QStringList attempts; attempts << m_primaryUrl;
        for (const QString& m : m_mirrors) attempts << m;

        emit overallStatus(0, QString("Fehlende Datei erkannt: %1. Starte Download...").arg(m_fileName));
        Logger::instance().log("InitialTextureDownloader","checkAndDownload", QString("attempts=%1").arg(attempts.join(" | ")));

        int maxRetriesPerUrl = 3;
        for (int i = 0; i < attempts.size(); ++i) {
            const QString& url = attempts[i];
            m_currentAttemptIndex = i + 1;
            m_totalAttempts = attempts.size();

            for (int r = 1; r <= maxRetriesPerUrl; ++r) {
                Logger::instance().log("InitialTextureDownloader","checkAndDownload", QString("try url=%1, retry=%2").arg(url).arg(r));
                m_downloader.startDownload(QUrl(url), m_filePath);
                m_loop.exec(QEventLoop::ExcludeUserInputEvents);
                if (QFile::exists(m_filePath)) break;
                int backoffMs = 500 * r;
                qWarning() << "Retry" << r << "for URL:" << url << "after" << backoffMs << "ms";
                QThread::msleep(backoffMs);
            }

            if (QFile::exists(m_filePath)) {
                emit overallStatus(100, QString("Download abgeschlossen: %1").arg(m_fileName));
                Logger::instance().leave("InitialTextureDownloader","checkAndDownload", "success");
                return true;
            }
        }

        emit overallStatus(0, QString("Alle Versuche fehlgeschlagen: %1").arg(m_fileName));
        Logger::instance().leave("InitialTextureDownloader","checkAndDownload","fail");
        return false;
    }

signals:
    void fileDownloadProgress(qint64 bytesReceived, qint64 bytesTotal, const QString& fileName);
    void overallStatus(int percentage, const QString& statusText);

private slots:
    void handleDownloadProgress(qint64 received, qint64 total) {
        Logger::instance().enter("InitialTextureDownloader","handleDownloadProgress", QString("recv=%1,total=%2").arg(received).arg(total));
        int pct = (total > 0) ? (int)((received * 100) / total) : 0;
        emit fileDownloadProgress(received, total, m_fileName);
        QString label = QString("init:%1").arg(m_fileName);
        CliProgress::print(label, received, total);
        emit overallStatus(pct, QString("Versuch %1/%2 (%3): %4%")
                                .arg(m_currentAttemptIndex).arg(m_totalAttempts).arg(m_fileName).arg(pct));
        Logger::instance().leave("InitialTextureDownloader","handleDownloadProgress", QString("pct=%1").arg(pct));
    }
    void handleDownloadFinished(bool success) {
        Logger::instance().enter("InitialTextureDownloader","handleDownloadFinished", QString("success=%1").arg(success));
        (void)success; m_loop.quit();
        Logger::instance().leave("InitialTextureDownloader","handleDownloadFinished");
    }

private:
    FileDownloader m_downloader;
    QString m_primaryUrl, m_filePath, m_fileName;
    QStringList m_mirrors;
    QEventLoop m_loop;
    int m_currentAttemptIndex{0}, m_totalAttempts{0};
};

// ---------------------------
// 8. GLWidget (rendering)
// ---------------------------
class GLWidget : public QGLWidget, protected QOpenGLFunctions {
    Q_OBJECT
public:
    GLWidget(const QString& texturePath, QWidget *parent = 0)
        : QGLWidget(parent), mTexturePath(texturePath) {
        Logger::instance().enter("GLWidget","GLWidget", QString("texturePath=%1").arg(texturePath));
        camera = Camera::getInstance();
        earth = Earth::getInstance();
        mTileDownloader = SatelliteImageDownloader::getInstance();

        mRenderTimer = new QTimer(this);
        connect(mRenderTimer, SIGNAL(timeout()), this, SLOT(onRenderTimer()));
        mRenderTimer->start(17);

        mLeftButtonPressed = false;

        QGLFormat format = QGLFormat::defaultFormat();
        format.setVersion(3, 3);
        format.setProfile(QGLFormat::CompatibilityProfile);
        setFormat(format);
        setMouseTracking(true);
        Logger::instance().leave("GLWidget","GLWidget");
    }
    ~GLWidget() { Logger::instance().enter("GLWidget","~GLWidget"); Logger::instance().leave("GLWidget","~GLWidget"); }

public slots:
    void onRenderTimer() { Logger::instance().enter("GLWidget","onRenderTimer"); camera->update(0.017); updateGL(); Logger::instance().leave("GLWidget","onRenderTimer"); }

protected:
    void initializeGL() {
        Logger::instance().enter("GLWidget","initializeGL");
        initializeOpenGLFunctions();
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_LIGHTING);
        glEnable(GL_LIGHT0);
        glEnable(GL_COLOR_MATERIAL);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

        GLfloat lightPosition[] = { 100000.0f, 100000.0f, 100000.0f, 1.0f };
        glLightfv(GL_LIGHT0, GL_POSITION, lightPosition);

        earth->loadTextures(this, mTexturePath);
        earth->createSphereGeometry();

        mTileDownloader->downloadTile(0, 0, 0);
        Logger::instance().leave("GLWidget","initializeGL");
    }

    void resizeGL(int width, int height) {
        Logger::instance().enter("GLWidget","resizeGL", QString("w=%1,h=%2").arg(width).arg(height));
        glViewport(0, 0, width, height);
        ScreenCoordinates screenSize = { width, height };
        camera->setScreenSize(screenSize);
        Logger::instance().leave("GLWidget","resizeGL");
    }

    void paintEvent(QPaintEvent* event) {
        Logger::instance().enter("GLWidget","paintEvent");
        Q_UNUSED(event);
        if (!isValid()) { Logger::instance().leave("GLWidget","paintEvent","invalid context"); return; }
        makeCurrent();

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glMatrixMode(GL_PROJECTION); glLoadIdentity();
        int w = width(), h = height(); if (h <= 0) h = 1;
        GLfloat aspectRatio = (GLfloat)w / (GLfloat)h;
        gluPerspective(45.0, aspectRatio, 100.0, 500000.0);

        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        SimpleVector pos = camera->getPosition();
        SimpleVector lookAt = camera->getLookAt();
        SimpleVector up = camera->getUpVector();
        gluLookAt(pos.x, pos.y, pos.z, lookAt.x, lookAt.y, lookAt.z, up.x, up.y, up.z);

        earth->render();
        doneCurrent();
        Logger::instance().leave("GLWidget","paintEvent");
    }

    void mousePressEvent(QMouseEvent* event) {
        Logger::instance().enter("GLWidget","mousePressEvent", QString("btn=%1,x=%2,y=%3").arg(event->button()).arg(event->x()).arg(event->y()));
        if (event->button() == Qt::LeftButton) {
            mLeftButtonPressed = true;
            mLastMouseCoordinates.x = event->x();
            mLastMouseCoordinates.y = event->y();
        }
        Logger::instance().leave("GLWidget","mousePressEvent");
    }

    void mouseReleaseEvent(QMouseEvent* event) {
        Logger::instance().enter("GLWidget","mouseReleaseEvent", QString("btn=%1,x=%2,y=%3").arg(event->button()).arg(event->x()).arg(event->y()));
        if (event->button() == Qt::LeftButton) mLeftButtonPressed = false;
        Logger::instance().leave("GLWidget","mouseReleaseEvent");
    }

    void mouseMoveEvent(QMouseEvent* event) {
        Logger::instance().enter("GLWidget","mouseMoveEvent", QString("x=%1,y=%2").arg(event->x()).arg(event->y()));
        if (mLeftButtonPressed) {
            ScreenCoordinates initialPosition = mLastMouseCoordinates;
            ScreenCoordinates finalPosition = { event->x(), event->y() };
            camera->moveByScreen(initialPosition, finalPosition);
            mLastMouseCoordinates.x = event->x();
            mLastMouseCoordinates.y = event->y();
        }
        Logger::instance().leave("GLWidget","mouseMoveEvent");
    }

    void wheelEvent(QWheelEvent* event) {
        Logger::instance().enter("GLWidget","wheelEvent", QString("dy=%1").arg(event->angleDelta().y()));
        if (event->angleDelta().y() > 0) camera->moveByDiscrete(Camera::MOVE_FORWARD);
        else if (event->angleDelta().y() < 0) camera->moveByDiscrete(Camera::MOVE_BACKWARD);
        Logger::instance().leave("GLWidget","wheelEvent");
    }

private:
    QTimer* mRenderTimer;
    Camera* camera;
    Earth* earth;
    ScreenCoordinates mLastMouseCoordinates;
    bool mLeftButtonPressed;
    QString mTexturePath;
    SatelliteImageDownloader* mTileDownloader;
};

// ---------------------------
// 9. main()
// ---------------------------
int main(int argc, char *argv[])
{
    Logger::instance().setFile(QDir::currentPath() + "/earth_run.log");
    Logger::instance().enter("main","main", QString("argc=%1").arg(argc));
    qDebug() << "--- Simple Earth Viewer: Anwendung gestartet ---";
    QApplication a(argc, argv);
    qDebug() << "QApplication erfolgreich initialisiert.";

    QString textureUrl = Constants::DEFAULT_TEXTURE_URL;
    QString textureName = Constants::DEFAULT_TEXTURE_FILE;
    QString texturePath = QDir::currentPath() + "/" + textureName;

    QString starTextureUrl = Constants::STAR_TEXTURE_URL;
    QString starTextureName = Constants::STAR_TEXTURE_FILE;
    QString starTexturePath = QDir::currentPath() + "/" + starTextureName;

    Logger::instance().log("main","main", QString("cfg earthUrl=%1, earthPath=%2").arg(textureUrl, texturePath));
    Logger::instance().log("main","main", QString("cfg starUrl=%1, starPath=%2").arg(starTextureUrl, starTexturePath));

    bool earthTextureMissing = !QFile::exists(texturePath);
    bool starTextureMissing = !QFile::exists(starTexturePath);
    Logger::instance().log("main","main", QString("missing earth=%1, star=%2").arg(earthTextureMissing).arg(starTextureMissing));

    if (earthTextureMissing || starTextureMissing) {
        Logger::instance().enter("main","init_dialog");
        qDebug() << "Mindestens eine Textur fehlt. Starte Initialisierungs-Dialog mit getrennten Fortschrittsbalken...";

        QDialog progressDialog(nullptr);
        progressDialog.setWindowTitle("Daten-Download und Initialisierung");
        progressDialog.setWindowModality(Qt::WindowModal);

        QLabel *statusLabel = new QLabel("Initialisiere Anwendung und prüfe Daten...");
        QLabel *overallLabel = new QLabel("Gesamt-Fortschritt: 0%");
        QProgressBar *overallBar = new QProgressBar(); overallBar->setRange(0, 100); overallBar->setValue(0);

        QLabel *earthLabel = new QLabel("Erde: 0% (wartet)");
        QProgressBar *earthBar = new QProgressBar(); earthBar->setRange(0, 100); earthBar->setValue(0);

        QLabel *starLabel = new QLabel("Sterne: 0% (wartet)");
        QProgressBar *starBar = new QProgressBar(); starBar->setRange(0, 100); starBar->setValue(0);

        QVBoxLayout *vLayout = new QVBoxLayout(&progressDialog);
        vLayout->addWidget(statusLabel);
        vLayout->addSpacing(10);
        vLayout->addWidget(overallLabel);
        vLayout->addWidget(overallBar);
        vLayout->addSpacing(10);
        vLayout->addWidget(earthLabel);
        vLayout->addWidget(earthBar);
        vLayout->addSpacing(5);
        vLayout->addWidget(starLabel);
        vLayout->addWidget(starBar);
        progressDialog.setLayout(vLayout);
        progressDialog.setWindowFlags(progressDialog.windowFlags() & ~Qt::WindowCloseButtonHint);

        InitialTextureDownloader earthDownloader(textureUrl, textureName, Constants::EARTH_TEXTURE_MIRRORS);
        InitialTextureDownloader starDownloader(starTextureUrl, starTextureName, Constants::STAR_TEXTURE_MIRRORS);

        QObject::connect(&earthDownloader, &InitialTextureDownloader::fileDownloadProgress,
                         [&](qint64 received, qint64 total, const QString& fileName) {
                             Logger::instance().enter("main","earthProgress", QString("recv=%1,total=%2,file=%3").arg(received).arg(total).arg(fileName));
                             int pct = (total > 0) ? (int)((received * 100) / total) : 0;
                             earthBar->setValue(pct);
                             earthLabel->setText(QString("Erde (%1): %2% — %3 KB / %4 KB")
                                                 .arg(fileName).arg(pct).arg(received/1024).arg(total/1024));
                             Logger::instance().leave("main","earthProgress", QString("pct=%1").arg(pct));
                         });
        QObject::connect(&earthDownloader, &InitialTextureDownloader::overallStatus,
                         [&](int percentage, const QString& statusText) {
                             Logger::instance().enter("main","earthOverall", QString("pct=%1, status=%2").arg(percentage).arg(statusText));
                             overallBar->setValue(percentage);
                             statusLabel->setText(statusText);
                             overallLabel->setText(QString("Gesamt-Fortschritt: %1%").arg(percentage));
                             Logger::instance().leave("main","earthOverall");
                         });

        QObject::connect(&starDownloader, &InitialTextureDownloader::fileDownloadProgress,
                         [&](qint64 received, qint64 total, const QString& fileName) {
                             Logger::instance().enter("main","starProgress", QString("recv=%1,total=%2,file=%3").arg(received).arg(total).arg(fileName));
                             int pct = (total > 0) ? (int)((received * 100) / total) : 0;
                             starBar->setValue(pct);
                             starLabel->setText(QString("Sterne (%1): %2% — %3 KB / %4 KB")
                                                .arg(fileName).arg(pct).arg(received/1024).arg(total/1024));
                             Logger::instance().leave("main","starProgress", QString("pct=%1").arg(pct));
                         });
        QObject::connect(&starDownloader, &InitialTextureDownloader::overallStatus,
                         [&](int percentage, const QString& statusText) {
                             Logger::instance().enter("main","starOverall", QString("pct=%1,status=%2").arg(percentage).arg(statusText));
                             statusLabel->setText(statusLabel->text() + " | " + statusText);
                             Logger::instance().leave("main","starOverall");
                         });

        progressDialog.show();
        a.processEvents();

        bool earthSuccess = true;
        if (earthTextureMissing) {
            Logger::instance().log("main","init_dialog","earth missing -> download");
            overallBar->setValue(0); overallLabel->setText("Gesamt-Fortschritt: 0% (Erde)");
            earthLabel->setText("Erde: Download gestartet...");
            qDebug() << "Starte Download mit Mirrors für ERDTEXTUR...";
            earthSuccess = earthDownloader.checkAndDownload();
        } else {
            Logger::instance().log("main","init_dialog","earth present");
            earthBar->setValue(100);
            earthLabel->setText("Erde: vorhanden");
        }

        if (starTextureMissing) {
            Logger::instance().log("main","init_dialog","star missing -> procedural");
            starBar->setValue(0);
            starLabel->setText("Sterne: wird prozedural erzeugt (offline)");
        } else {
            Logger::instance().log("main","init_dialog","star present");
            starBar->setValue(100);
            starLabel->setText("Sterne: vorhanden");
        }

        progressDialog.close();

        if (!earthSuccess) {
            Logger::instance().log("main","init_dialog","earth failed -> abort");
            qDebug() << "FATALER FEHLER: Erdtextur konnte nicht geladen werden. Beende Anwendung (Return 1).";
            QMessageBox::critical(nullptr, "Fehler",
                                  "Die kritische Erdtextur konnte nicht geladen werden (alle Mirrors fehlgeschlagen). "
                                  "Bitte prüfen Sie die Internetverbindung oder die Mirror-Listen im Code.");
            Logger::instance().leave("main","main","return 1");
            return 1;
        }
        Logger::instance().leave("main","init_dialog");
    }

    Logger::instance().log("main","main","initialization done, creating window");
    QWidget window;
    window.setWindowTitle("Simple Earth Viewer (FIXED, LERP, STARBOX, GUI+CLI Progress)");

    GLWidget* glWidget = new GLWidget(texturePath, &window);
    QHBoxLayout* layout = new QHBoxLayout(&window);
    layout->addWidget(glWidget);

    window.resize(1024, 768);
    window.show();
    Logger::instance().log("main","main","window shown, entering event loop");
    int rc = a.exec();
    Logger::instance().leave("main","main", QString("a.exec rc=%1").arg(rc));
    return rc;
}

// Amalgamation moc include for QObject subclasses
#include "earth.moc"

