/*
 * Simple Earth Viewer (GLU-free, QOpenGLWidget)
 * Amalgamation focused on stability, logging, and error resilience
 * - Custom matrices (perspective/lookAt)
 * - Generated sphere mesh (tri-strips with normals/UVs)
 * - Async download, timeouts, retries, safe cancellation
 * - Robust texture pipeline, context checks, guarded GL state
 * - Bing QuadKey fix preserved
 */

#include <QtCore>
#include <QtGui>
#include <QtWidgets>
#include <QtNetwork>

#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QSurfaceFormat>

#include <cmath>
#include <memory>
#include <vector>

/* ===============================
   1. Logging categories & helpers
   =============================== */

Q_LOGGING_CATEGORY(catApp, "earth.app")
Q_LOGGING_CATEGORY(catGL,  "earth.gl")
Q_LOGGING_CATEGORY(catNet, "earth.net")
Q_LOGGING_CATEGORY(catIO,  "earth.io")
Q_LOGGING_CATEGORY(catCfg, "earth.cfg")

static inline QString bytesToHuman(qint64 b) {
    const char* units[] = {"B","KB","MB","GB"};
    double val = double(b);
    int u=0;
    while (val >= 1024.0 && u < 3) { val/=1024.0; ++u; }
    return QString::number(val, 'f', (u==0?0:1)) + " " + units[u];
}

static inline void installMessageHandler() {
    // optional: route to file
    QFile *logFile = new QFile(QDir::currentPath() + "/earth.log");
    if (logFile->open(QIODevice::Append|QIODevice::Text)) {
        QTextStream *stream = new QTextStream(logFile);
        qInstallMessageHandler([stream](QtMsgType type, const QMessageLogContext &ctx, const QString &msg){
            const char *typeStr = nullptr;
            switch(type){
                case QtDebugMsg: typeStr="DEBUG"; break;
                case QtInfoMsg:  typeStr="INFO"; break;
                case QtWarningMsg:typeStr="WARN"; break;
                case QtCriticalMsg:typeStr="CRIT"; break;
                case QtFatalMsg: typeStr="FATAL"; break;
            }
            const QString line = QString("[%1] %2 (%3:%4, %5): %6\n")
                    .arg(QDateTime::currentDateTime().toString(Qt::ISODate))
                    .arg(typeStr)
                    .arg(ctx.file ? ctx.file : "?")
                    .arg(ctx.line)
                    .arg(ctx.function ? ctx.function : "?")
                    .arg(msg);
            *stream << line;
            stream->flush();
            if (type == QtFatalMsg) abort();
        });
        qCInfo(catApp) << "File logging initialized at" << logFile->fileName();
    } else {
        qCWarning(catIO) << "Cannot open earth.log; using default console logging.";
    }
}

/* ===============================
   2. Constants & data structures
   =============================== */

namespace Constants {
    const float PI = 3.14159265358979323846f;
    const float DEGREES_TO_RADIANS = PI / 180.0f;
    const float RADIANS_TO_DEGREES = 180.0f / PI;
    const double EARTH_MEAN_RADIUS = 6371.0;
    const double CAMERA_INITIAL_ALTITUDE = 15000.0;
    const QString DEFAULT_TEXTURE_URL = "http://antwrp.gsfc.nasa.gov/apod/image/0304/bluemarble2k_big.jpg";
    const QString DEFAULT_TEXTURE_FILE = "earth_texture.jpg";
    const QString TILE_BASE_URL = "http://a0.ortho.tiles.virtualearth.net/tiles/";
    const int    NET_TIMEOUT_MS = 30000;  // 30s
    const int    NET_RETRIES    = 2;      // retries after first failure
}

struct SimpleVector { double x=0, y=0, z=0; };
struct GeodeticPosition { double latitude=0, longitude=0, altitude=0; };
struct ScreenCoordinates { int x=0, y=0; };

/* ===============================
   3. Math helpers & utilities
   =============================== */

static inline void makeIdentity(float m[16]) {
    for (int i=0;i<16;++i) m[i] = 0.0f;
    m[0]=m[5]=m[10]=m[15]=1.0f;
}
static inline void multMatrix(float r[16], const float a[16], const float b[16]) {
    float t[16];
    for (int col=0; col<4; ++col) {
        for (int row=0; row<4; ++row) {
            t[col*4+row] =
                a[0*4+row]*b[col*4+0] +
                a[1*4+row]*b[col*4+1] +
                a[2*4+row]*b[col*4+2] +
                a[3*4+row]*b[col*4+3];
        }
    }
    std::memcpy(r, t, sizeof(t));
}
static inline void makePerspective(float m[16], float fovyDeg, float aspect, float zNear, float zFar) {
    float fovyRad = fovyDeg * (Constants::PI/180.0f);
    float f = 1.0f / std::tan(fovyRad/2.0f);
    for (int i=0;i<16;++i) m[i]=0.0f;
    m[0] = f / aspect;
    m[5] = f;
    m[10] = (zFar + zNear) / (zNear - zFar);
    m[11] = -1.0f;
    m[14] = (2.0f * zFar * zNear) / (zNear - zFar);
}
static inline void normalize3(SimpleVector &v) {
    double len = std::sqrt(v.x*v.x + v.y*v.y + v.z*v.z);
    if (len > 0.0) { v.x/=len; v.y/=len; v.z/=len; }
}
static inline SimpleVector cross3(const SimpleVector &a, const SimpleVector &b) {
    return SimpleVector{ a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x };
}
static inline void makeLookAt(float m[16], const SimpleVector &eye, const SimpleVector &center, const SimpleVector &up) {
    SimpleVector f{center.x - eye.x, center.y - eye.y, center.z - eye.z}; normalize3(f);
    SimpleVector upN = up; normalize3(upN);
    SimpleVector s = cross3(f, upN); normalize3(s);
    SimpleVector u = cross3(s, f);

    float M[16]; makeIdentity(M);
    M[0] = (float)s.x;  M[4] = (float)s.y;  M[8]  = (float)s.z;
    M[1] = (float)u.x;  M[5] = (float)u.y;  M[9]  = (float)u.z;
    M[2] = (float)(-f.x); M[6] = (float)(-f.y); M[10] = (float)(-f.z);

    float T[16]; makeIdentity(T);
    T[12] = (float)(-eye.x);
    T[13] = (float)(-eye.y);
    T[14] = (float)(-eye.z);

    multMatrix(m, M, T);
}

class Utilities {
public:
    static SimpleVector geodeticToXYZ(const GeodeticPosition& geodeticPosition) {
        double radius = geodeticPosition.altitude + Constants::EARTH_MEAN_RADIUS;
        double latRad = geodeticPosition.latitude * Constants::DEGREES_TO_RADIANS;
        double lonRad = geodeticPosition.longitude * Constants::DEGREES_TO_RADIANS;
        SimpleVector v;
        v.x = radius * std::cos(latRad) * std::cos(lonRad);
        v.y = radius * std::cos(latRad) * std::sin(lonRad);
        v.z = radius * std::sin(latRad);
        return v;
    }
    static GeodeticPosition xyzToGeodetic(const SimpleVector& xyzPosition) {
        GeodeticPosition gp;
        double radius = std::sqrt(xyzPosition.x*xyzPosition.x + xyzPosition.y*xyzPosition.y + xyzPosition.z*xyzPosition.z);
        gp.latitude = std::asin(xyzPosition.z / radius) * Constants::RADIANS_TO_DEGREES;
        gp.longitude = std::atan2(xyzPosition.y, xyzPosition.x) * Constants::RADIANS_TO_DEGREES;
        gp.altitude = radius - Constants::EARTH_MEAN_RADIUS;
        return gp;
    }
};

/* ===============================
   4. Camera
   =============================== */

class Camera {
public:
    enum DiscreteMove { MOVE_FORWARD, MOVE_BACKWARD, YAW_LEFT, YAW_RIGHT };
    static Camera* getInstance() { static Camera instance; return &instance; }
    void update(double elapsedTime) { Q_UNUSED(elapsedTime); mPosition = mDesiredPosition; mPositionXYZ = Utilities::geodeticToXYZ(mPosition); mLookAt = mDesiredLookAt; mUpVector = mDesiredUpVector; }
    void moveByScreen(const ScreenCoordinates& initial, const ScreenCoordinates& final) {
        double dx = final.x - initial.x;
        double dy = final.y - initial.y;
        double lonFactor = 0.1 * (mPosition.altitude / Constants::CAMERA_INITIAL_ALTITUDE);
        double latFactor = 0.05 * (mPosition.altitude / Constants::CAMERA_INITIAL_ALTITUDE);
        mDesiredPosition.longitude += dx * lonFactor;
        mDesiredPosition.latitude += dy * latFactor;
        if (mDesiredPosition.longitude > 180.0) mDesiredPosition.longitude -= 360.0;
        if (mDesiredPosition.longitude < -180.0) mDesiredPosition.longitude += 360.0;
        if (mDesiredPosition.latitude > 89.9) mDesiredPosition.latitude = 89.9;
        if (mDesiredPosition.latitude < -89.9) mDesiredPosition.latitude = -89.9;
        computeUpVectorAndLookAt();
    }
    void moveByDiscrete(int move) {
        if (move == MOVE_FORWARD) mDesiredPosition.altitude -= mDesiredPosition.altitude * 0.1;
        else if (move == MOVE_BACKWARD) mDesiredPosition.altitude += mDesiredPosition.altitude * 0.1;
        else if (move == YAW_LEFT) mDesiredYaw += 0.05;
        else if (move == YAW_RIGHT) mDesiredYaw -= 0.05;
        if (mDesiredPosition.altitude < 100.0) mDesiredPosition.altitude = 100.0;
        if (mDesiredPosition.altitude > 200000.0) mDesiredPosition.altitude = 200000.0;
        computeUpVectorAndLookAt();
    }
    void setScreenSize(const ScreenCoordinates& s) { mScreenSize = s; }
    SimpleVector getPosition() const { return mPositionXYZ; }
    SimpleVector getLookAt() const { return mLookAt; }
    SimpleVector getUpVector() const { return mUpVector; }
private:
    Camera() {
        mPosition.latitude = mDesiredPosition.latitude = 0.0;
        mPosition.longitude = mDesiredPosition.longitude = 0.0;
        mPosition.altitude = mDesiredPosition.altitude = Constants::CAMERA_INITIAL_ALTITUDE;
        mDesiredYaw = Constants::PI / 2.0; mDesiredLookAtAltitude = -50.0; mDesiredTilt = 0.0;
        computeUpVectorAndLookAt();
    }
    void computeUpVectorAndLookAt() {
        SimpleVector desiredPosition = Utilities::geodeticToXYZ(mDesiredPosition);
        float cameraRadius = (float)(mDesiredPosition.altitude + Constants::EARTH_MEAN_RADIUS);
        mDesiredUpVector.x = desiredPosition.x / cameraRadius;
        mDesiredUpVector.y = desiredPosition.y / cameraRadius;
        mDesiredUpVector.z = desiredPosition.z / cameraRadius;
        GeodeticPosition lookAtPosition = mDesiredPosition;
        lookAtPosition.latitude += std::sin(mDesiredYaw) / 2.0;
        lookAtPosition.longitude += std::cos(mDesiredYaw) / 2.0;
        lookAtPosition.altitude = mDesiredLookAtAltitude;
        mDesiredLookAt = Utilities::geodeticToXYZ(lookAtPosition);
    }
    SimpleVector mPositionXYZ, mLookAt, mUpVector, mDesiredLookAt, mDesiredUpVector;
    GeodeticPosition mPosition, mDesiredPosition;
    ScreenCoordinates mScreenSize;
    float mDesiredYaw=0, mDesiredLookAtAltitude=0, mDesiredTilt=0;
};

/* ===============================
   5. Earth (GLU-free sphere, hardened GL)
   =============================== */

class Earth {
public:
    static Earth* getInstance() { static Earth instance; return &instance; }
    void render() {
        // Guard against missing texture
        if (!mEarthTextureHandle) {
            qCWarning(catGL) << "Earth texture not initialized; rendering grid only.";
        }

        glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_LINE_BIT);
        if (mEarthTextureHandle) {
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, mEarthTextureHandle);
        }
        glPushMatrix();
        if (mDisplayLists[0]) {
            glCallList(mDisplayLists[0]);
        } else {
            qCWarning(catGL) << "Sphere display list missing; call createSphereGeometry() first.";
        }
        glPopMatrix();

        if (mEarthTextureHandle) {
            glBindTexture(GL_TEXTURE_2D, 0);
            glDisable(GL_TEXTURE_2D);
        }

        if (mRenderLatLonGrid) {
            glColor4f(0.0f, 0.7f, 0.0f, 1.0f); glLineWidth(1.0f);
            for (double lon = 0.0; lon < 360.0; lon += 30.0) renderLongitudeLine(lon);
            for (double lat = -90.0; lat <= 90.0; lat += 30.0) renderLatitudeLine(lat);
        }
        glPopAttrib();
    }
    void createSphereGeometry(int slices) {
        int stacks = std::max(8, slices);
        int sectors = std::max(8, slices);
        double R = Constants::EARTH_MEAN_RADIUS;

        if (mDisplayLists[0]) glDeleteLists(mDisplayLists[0], 1);
        mDisplayLists[0] = glGenLists(1);
        glNewList(mDisplayLists[0], GL_COMPILE);

        // Lighting normal setup
        glEnable(GL_NORMALIZE);

        for (int i = 0; i < stacks; ++i) {
            double lat0 = (-Constants::PI/2.0) + (double)i     * (Constants::PI / (double)stacks);
            double lat1 = (-Constants::PI/2.0) + (double)(i+1) * (Constants::PI / (double)stacks);

            glBegin(GL_TRIANGLE_STRIP);
            for (int j = 0; j <= sectors; ++j) {
                double lon = (double)j * (2.0 * Constants::PI / (double)sectors);

                // First vertex (lat0, lon)
                double x0 = R * std::cos(lat0) * std::cos(lon);
                double y0 = R * std::cos(lat0) * std::sin(lon);
                double z0 = R * std::sin(lat0);
                double nx0 = x0 / R, ny0 = y0 / R, nz0 = z0 / R;
                double u0 = (double)j / (double)sectors;
                double v0 = (lat0 + Constants::PI/2.0) / Constants::PI;

                glNormal3d(nx0, ny0, nz0);
                glTexCoord2d(u0, v0);
                glVertex3d(x0, y0, z0);

                // Second vertex (lat1, lon)
                double x1 = R * std::cos(lat1) * std::cos(lon);
                double y1 = R * std::cos(lat1) * std::sin(lon);
                double z1 = R * std::sin(lat1);
                double nx1 = x1 / R, ny1 = y1 / R, nz1 = z1 / R;
                double u1 = (double)j / (double)sectors;
                double v1 = (lat1 + Constants::PI/2.0) / Constants::PI;

                glNormal3d(nx1, ny1, nz1);
                glTexCoord2d(u1, v1);
                glVertex3d(x1, y1, z1);
            }
            glEnd();
        }

        glEndList();
        qCInfo(catGL) << "Sphere geometry created:" << stacks << "stacks," << sectors << "sectors";
    }
    void loadTextureFromImage(const QImage& image, QOpenGLFunctions* f) {
        if (!f) { qCCritical(catGL) << "QOpenGLFunctions null; cannot create texture."; return; }

        QImage glImg = image;
        if (glImg.isNull()) {
            qCWarning(catGL) << "Input image is null; using white fallback.";
            glImg = QImage(1,1,QImage::Format_RGBA8888);
            glImg.fill(Qt::white);
        } else if (glImg.format() != QImage::Format_RGBA8888 && glImg.format() != QImage::Format_ARGB32) {
            glImg = glImg.convertToFormat(QImage::Format_RGBA8888);
        }

#if QT_VERSION >= QT_VERSION_CHECK(5, 0, 0)
        glImg = QOpenGLWidget::convertToGLFormat(glImg);
#endif
        if (glImg.isNull() || glImg.width() <= 0 || glImg.height() <= 0) {
            qCWarning(catGL) << "Converted GL image invalid; using fallback.";
            glImg = QImage(1,1,QImage::Format_RGBA8888);
            glImg.fill(Qt::white);
        }

        if (mEarthTextureHandle) { glDeleteTextures(1, &mEarthTextureHandle); mEarthTextureHandle = 0; }
        glGenTextures(1, &mEarthTextureHandle);
        if (!mEarthTextureHandle) {
            qCCritical(catGL) << "glGenTextures failed; texture handle is 0.";
            return;
        }
        glBindTexture(GL_TEXTURE_2D, mEarthTextureHandle);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, glImg.width(), glImg.height(), 0, GL_RGBA, GL_UNSIGNED_BYTE, glImg.bits());
        if (f->glGenerateMipmap) {
            f->glGenerateMipmap(GL_TEXTURE_2D);
        } else {
            // fallback: simple min filter without mipmaps
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        }

        glBindTexture(GL_TEXTURE_2D, 0);
        qCInfo(catGL) << "Earth texture loaded:" << glImg.width() << "x" << glImg.height();
    }
    void renderLatitudeLine(double latitude) {
        int n = 180; double latRad = latitude * Constants::DEGREES_TO_RADIANS;
        double r = Constants::EARTH_MEAN_RADIUS * std::cos(latRad); double z = Constants::EARTH_MEAN_RADIUS * std::sin(latRad);
        glBegin(GL_LINE_STRIP);
        for (int i = 0; i <= n; ++i) {
            double lonRad = (double)i * (2.0 * Constants::PI / (double)n);
            double x = r * std::cos(lonRad), y = r * std::sin(lonRad);
            glVertex3f((float)x, (float)y, (float)z);
        }
        glEnd();
    }
    void renderLongitudeLine(double longitude) {
        int n = 180; double phi = longitude * Constants::DEGREES_TO_RADIANS;
        glBegin(GL_LINE_STRIP);
        for (int i = -n/2; i <= n/2; ++i) {
            double theta = (double)i * (Constants::PI / (double)n);
            double x = Constants::EARTH_MEAN_RADIUS * std::cos(theta) * std::cos(phi);
            double y = Constants::EARTH_MEAN_RADIUS * std::cos(theta) * std::sin(phi);
            double z = Constants::EARTH_MEAN_RADIUS * std::sin(theta);
            glVertex3f((float)x, (float)y, (float)z);
        }
        glEnd();
    }
private:
    Earth() { mEarthTextureHandle = 0; mRenderLatLonGrid = true; mDisplayLists[0] = 0; }
    GLuint mEarthTextureHandle;
    bool mRenderLatLonGrid;
    static const int NUMBER_OF_DISPLAY_LISTS = 1;
    GLuint mDisplayLists[NUMBER_OF_DISPLAY_LISTS];
};

/* ===============================
   6. Networking: Tile & File downloader (timeouts, retries)
   =============================== */

enum ImageryType { AERIAL, MAP };

class SatelliteImageDownloader : public QObject {
    Q_OBJECT
public:
    static SatelliteImageDownloader* getInstance() { static SatelliteImageDownloader instance; return &instance; }
    void setImageryType(int imageryType) {
        if (imageryType == AERIAL) { mImageryType = "a"; mImageryFileExtension = ".jpeg"; }
        else { mImageryType = "r"; mImageryFileExtension = ".png"; }
    }
    QString tileToQuadKey(int column, int row, int zoomLevel) {
        QString quad; int mask=0, cell=0;
        for (int i = zoomLevel; i > 0; --i) {
            mask = 1 << (i - 1); cell = 0;
            if ((column & mask) != 0) cell++;
            if ((row & mask) != 0) cell += 2;
            quad.append(QString::number(cell));
        }
        return quad;
    }
    QString getUrl(int column, int row, int zoomLevel, QString& fileName) {
        QString quadKey = tileToQuadKey(column, row, zoomLevel);
        if (zoomLevel == 0 && quadKey.isEmpty()) quadKey = "0"; // Fix
        QString url = Constants::TILE_BASE_URL + mImageryType + quadKey + mImageryFileExtension + "?g=15";
        QString fileExt = (mImageryFileExtension == ".jpeg") ? ".jpg" : ".png";
        fileName = mImageryType + quadKey + fileExt;
        return url;
    }
    void downloadTile(int column, int row, int zoomLevel) {
        QString fileName;
        QString url = getUrl(column, row, zoomLevel, fileName);
        QString filePath = QDir::currentPath() + "/tiles/" + fileName;
        if (QFile::exists(filePath)) { qCInfo(catNet) << "Tile exists:" << fileName; return; }
        if (!QDir().mkpath(QDir::currentPath() + "/tiles")) {
            qCCritical(catIO) << "Cannot create tile directory.";
            return;
        }

        QNetworkRequest req{QUrl{url}};
        req.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);
        req.setTransferTimeout(Constants::NET_TIMEOUT_MS);
        QNetworkReply* reply = m_networkManager.get(req);
        reply->setProperty("savePath", filePath);
        reply->setProperty("triesLeft", Constants::NET_RETRIES);

        QTimer *timeout = new QTimer(reply);
        timeout->setSingleShot(true);
        timeout->setInterval(Constants::NET_TIMEOUT_MS);
        connect(timeout, &QTimer::timeout, reply, [reply](){
            qCWarning(catNet) << "Tile request timed out for" << reply->url();
            reply->abort();
        });
        timeout->start();

        connect(reply, &QNetworkReply::finished, this, &SatelliteImageDownloader::onTileDownloadFinished);
        connect(reply, &QNetworkReply::downloadProgress, this, [](qint64 r,qint64 t){
            qCDebug(catNet) << "Tile progress:" << bytesToHuman(r) << "/" << bytesToHuman(t);
        });

        qCInfo(catNet) << "Start tile download:" << fileName << "from" << url;
    }
private slots:
    void onTileDownloadFinished() {
        QNetworkReply *reply = qobject_cast<QNetworkReply*>(sender());
        if (!reply) return;

        const QString savePath = reply->property("savePath").toString();
        int triesLeft = reply->property("triesLeft").toInt();
        const bool ok = (reply->error() == QNetworkReply::NoError);

        if (ok) {
            QByteArray data = reply->readAll();
            if (data.isEmpty()) {
                qCWarning(catNet) << "Empty tile response; not saving.";
            } else {
                QFile file(savePath);
                if (file.open(QIODevice::WriteOnly)) {
                    file.write(data); file.close();
                    qCInfo(catNet) << "Tile saved:" << QFileInfo(savePath).fileName() << "(" << bytesToHuman(data.size()) << ")";
                } else {
                    qCCritical(catIO) << "Tile save error for" << QFileInfo(savePath).fileName() << ":" << file.errorString();
                }
            }
        } else {
            qCWarning(catNet) << "Tile download error:" << reply->errorString() << "URL:" << reply->url();
            if (triesLeft > 0) {
                qCInfo(catNet) << "Retrying tile; tries left:" << triesLeft;
                reply->setProperty("triesLeft", triesLeft-1);
                // retry: re-issue request
                QString savePathRetry = savePath;
                QString url = reply->url().toString();
                reply->deleteLater();
                QNetworkRequest req{QUrl{url}};
                req.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);
                req.setTransferTimeout(Constants::NET_TIMEOUT_MS);
                QNetworkReply* r = m_networkManager.get(req);
                r->setProperty("savePath", savePathRetry);
                r->setProperty("triesLeft", triesLeft-1);
                QTimer *timeout = new QTimer(r);
                timeout->setSingleShot(true);
                timeout->setInterval(Constants::NET_TIMEOUT_MS);
                connect(timeout, &QTimer::timeout, r, [r](){
                    qCWarning(catNet) << "Retry tile timed out for" << r->url();
                    r->abort();
                });
                timeout->start();
                connect(r, &QNetworkReply::finished, this, &SatelliteImageDownloader::onTileDownloadFinished);
                connect(r, &QNetworkReply::downloadProgress, this, [](qint64 rr,qint64 tt){
                    qCDebug(catNet) << "Tile progress (retry):" << bytesToHuman(rr) << "/" << bytesToHuman(tt);
                });
                return;
            } else {
                QFile::remove(savePath);
                qCWarning(catNet) << "Tile failed after retries; removed partial file:" << QFileInfo(savePath).fileName();
            }
        }

        reply->deleteLater();
    }
private:
    SatelliteImageDownloader() { setImageryType(AERIAL); }
    QString mImageryType, mImageryFileExtension;
    QNetworkAccessManager m_networkManager;
};

class FileDownloader : public QObject {
    Q_OBJECT
public:
    explicit FileDownloader(QObject *parent = nullptr) : QObject(parent) {}
    void startDownload(const QUrl &url, const QString &savePath) {
        if (m_reply) { qCWarning(catNet) << "Download already in progress."; return; }
        m_savePath = savePath;
        m_file.reset(new QFile(m_savePath));
        if (!m_file->open(QIODevice::WriteOnly)) {
            qCCritical(catIO) << "Cannot open file for writing:" << m_savePath;
            m_file.reset(); emit downloadFinished(false); return;
        }

        QNetworkRequest request{url};
        request.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);
        request.setTransferTimeout(Constants::NET_TIMEOUT_MS);
        m_reply = m_networkManager.get(request);

        m_timeout.reset(new QTimer(this));
        m_timeout->setSingleShot(true);
        m_timeout->setInterval(Constants::NET_TIMEOUT_MS);
        connect(m_timeout.get(), &QTimer::timeout, this, [this](){
            if (m_reply) {
                qCWarning(catNet) << "Initial texture download timed out; aborting.";
                m_reply->abort();
            }
        });
        m_timeout->start();

        connect(m_reply, &QNetworkReply::downloadProgress, this, &FileDownloader::downloadProgress);
        connect(m_reply, &QNetworkReply::readyRead, this, &FileDownloader::onReadyRead);
        connect(m_reply, &QNetworkReply::finished, this, &FileDownloader::onDownloadFinished);
    }
signals:
    void downloadProgress(qint64 bytesReceived, qint64 bytesTotal);
    void downloadFinished(bool success);
private slots:
    void onReadyRead() {
        if (m_file && m_reply) {
            QByteArray chunk = m_reply->readAll();
            if (!chunk.isEmpty()) m_file->write(chunk);
        }
    }
    void onDownloadFinished() {
        if (!m_reply) return;
        bool ok = (m_reply->error() == QNetworkReply::NoError);
        if (m_file) { m_file->close(); }
        if (!ok) {
            qCWarning(catNet) << "Download error:" << m_reply->errorString();
            QFile::remove(m_savePath);
        } else {
            QFileInfo fi(m_savePath);
            if (!fi.exists() || fi.size() == 0) {
                qCWarning(catIO) << "Downloaded file is empty; removing:" << fi.fileName();
                QFile::remove(m_savePath);
                ok = false;
            } else {
                qCInfo(catIO) << "Downloaded" << fi.fileName() << "(" << bytesToHuman(fi.size()) << ")";
            }
        }
        m_reply->deleteLater(); m_reply = nullptr;
        m_file.reset();
        m_timeout.reset();
        emit downloadFinished(ok);
    }
private:
    QNetworkAccessManager m_networkManager;
    QNetworkReply *m_reply = nullptr;
    QScopedPointer<QFile> m_file;
    QString m_savePath;
    QScopedPointer<QTimer> m_timeout;
};

class InitialTextureDownloader : public QObject {
    Q_OBJECT
public:
    explicit InitialTextureDownloader(const QString& url, const QString& fileName, QObject *parent = nullptr)
        : QObject(parent), m_url(url), m_fileName(fileName) {
        m_filePath = QDir::currentPath() + "/" + m_fileName;
        connect(&m_downloader, &FileDownloader::downloadProgress, this, &InitialTextureDownloader::handleDownloadProgress);
        connect(&m_downloader, &FileDownloader::downloadFinished, this, &InitialTextureDownloader::handleDownloadFinished);
    }
    void startIfNeeded() {
        QFileInfo fi(m_filePath);
        if (fi.exists() && fi.size() > 0) {
            emit overallStatus(100, "Datei vorhanden, kein Download nötig.");
            emit completed(true);
            return;
        }
        emit overallStatus(0, QString("Fehlende Datei erkannt: %1. Starte Download...").arg(m_fileName));
        m_downloader.startDownload(QUrl(m_url), m_filePath);
    }
signals:
    void fileDownloadProgress(qint64 bytesReceived, qint64 bytesTotal, const QString& fileName);
    void overallStatus(int percentage, const QString& statusText);
    void completed(bool success);
private slots:
    void handleDownloadProgress(qint64 received, qint64 total) {
        int pct = (total > 0) ? int((received * 100) / total) : 0;
        emit fileDownloadProgress(received, total, m_fileName);
        emit overallStatus(pct, QString("Lade Haupttextur: %1% abgeschlossen").arg(pct));
    }
    void handleDownloadFinished(bool success) {
        QFileInfo fi(m_filePath);
        const bool ok = success && fi.exists() && fi.size() > 0;
        emit completed(ok);
    }
private:
    FileDownloader m_downloader;
    QString m_url, m_filePath, m_fileName;
};

/* ===============================
   7. GL Widget (QOpenGLWidget) with guarded GL paths
   =============================== */

class GLWidget : public QOpenGLWidget, protected QOpenGLFunctions {
    Q_OBJECT
public:
    GLWidget(const QString& texturePath, QWidget *parent=nullptr) : QOpenGLWidget(parent), mTexturePath(texturePath) {
        mRenderTimer = new QTimer(this);
        connect(mRenderTimer, &QTimer::timeout, this, &GLWidget::onRenderTimer);
        mRenderTimer->start(17);
        camera = Camera::getInstance();
        earth = Earth::getInstance();
        setMouseTracking(true);
        setUpdateBehavior(QOpenGLWidget::PartialUpdate);
    }
protected:
    void initializeGL() override {
        initializeOpenGLFunctions();
        // Feature checks
        if (!context() || !context()->isValid()) {
            qCCritical(catGL) << "OpenGL context invalid in initializeGL.";
            return;
        }
        const auto fmt = context()->format();
        qCInfo(catGL) << "GL Version:" << fmt.majorVersion() << "." << fmt.minorVersion()
                      << " Profile:" << (fmt.profile()==QSurfaceFormat::CoreProfile?"Core":"Compat")
                      << " Depth:" << fmt.depthBufferSize() << " Samples:" << fmt.samples();

        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LEQUAL);
        glEnable(GL_LIGHTING);
        glEnable(GL_LIGHT0);
        glEnable(GL_COLOR_MATERIAL);
        glClearColor(0.05f, 0.05f, 0.07f, 1.0f);

        // Safe texture load
        QImage image(mTexturePath);
        if (image.isNull()) {
            qCWarning(catIO) << "Texture file not found; using fallback:" << mTexturePath;
            QImage fallback(1,1,QImage::Format_RGBA8888);
            fallback.fill(Qt::white);
            earth->loadTextureFromImage(fallback, this);
        } else {
            earth->loadTextureFromImage(image, this);
        }
        earth->createSphereGeometry(64);
    }
    void resizeGL(int w, int h) override {
        glViewport(0, 0, w, h);
        ScreenCoordinates s{ w, h };
        camera->setScreenSize(s);
    }
    void paintGL() override {
        // Guard against device loss
        if (!context() || !context()->isValid()) {
            qCWarning(catGL) << "Context invalid in paintGL; skipping frame.";
            return;
        }

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        float P[16]; float V[16];
        float aspect = (height() > 0) ? float(width())/float(height()) : 1.0f;
        makePerspective(P, 45.0f, aspect, 1.0f, 500000.0f);

        SimpleVector pos = camera->getPosition();
        SimpleVector lookAt = camera->getLookAt();
        SimpleVector up = camera->getUpVector();
        makeLookAt(V, pos, lookAt, up);

        glMatrixMode(GL_PROJECTION);
        glLoadMatrixf(P);
        glMatrixMode(GL_MODELVIEW);
        glLoadMatrixf(V);

        earth->render();
    }
    void mousePressEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton) { mLeftButtonPressed = true; mLastMouseCoordinates.x = e->x(); mLastMouseCoordinates.y = e->y(); }
    }
    void mouseReleaseEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton) mLeftButtonPressed = false;
    }
    void mouseMoveEvent(QMouseEvent* e) override {
        if (mLeftButtonPressed) {
            ScreenCoordinates initial = mLastMouseCoordinates;
            ScreenCoordinates final{ e->x(), e->y() };
            camera->moveByScreen(initial, final);
            mLastMouseCoordinates = final;
        }
    }
    void wheelEvent(QWheelEvent* e) override {
        if (e->angleDelta().y() > 0) camera->moveByDiscrete(Camera::MOVE_FORWARD);
        else if (e->angleDelta().y() < 0) camera->moveByDiscrete(Camera::MOVE_BACKWARD);
    }
private slots:
    void onRenderTimer() { camera->update(0.017); update(); }
private:
    QTimer* mRenderTimer=nullptr;
    Camera* camera=nullptr;
    Earth* earth=nullptr;
    ScreenCoordinates mLastMouseCoordinates;
    bool mLeftButtonPressed=false;
    QString mTexturePath;
};

/* ===============================
   8. Main (config, dialog, lifecycle)
   =============================== */

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    installMessageHandler();
    qCInfo(catApp) << "Starting Simple Earth Viewer";

    // Robust format for fixed-function
    QSurfaceFormat fmt;
    fmt.setRenderableType(QSurfaceFormat::OpenGL);
    fmt.setVersion(2, 1); // maximize compatibility
    fmt.setProfile(QSurfaceFormat::CompatibilityProfile);
    fmt.setDepthBufferSize(24);
    fmt.setSwapBehavior(QSurfaceFormat::DoubleBuffer);
    fmt.setSwapInterval(1); // vsync if available
    QSurfaceFormat::setDefaultFormat(fmt);

    // CLI overrides
    QString textureUrl = Constants::DEFAULT_TEXTURE_URL;
    QString textureName = Constants::DEFAULT_TEXTURE_FILE;
    for (int i=1;i<argc;++i) {
        QString arg = argv[i];
        if (arg.startsWith("--texture-url=")) textureUrl = arg.mid(QString("--texture-url=").size());
        else if (arg.startsWith("--texture-file=")) textureName = arg.mid(QString("--texture-file=").size());
    }
    QString texturePath = QDir::currentPath() + "/" + textureName;
    qCInfo(catCfg) << "Config:" << "textureUrl=" << textureUrl << "textureFile=" << textureName;

    // Progress Dialog
    QDialog progressDialog(nullptr);
    progressDialog.setWindowTitle("Daten-Download");
    progressDialog.setWindowModality(Qt::WindowModal);
    progressDialog.setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

    QLabel *statusLabel = new QLabel("Initialisiere Anwendung und prüfe Daten...");
    QLabel *overallLabel = new QLabel("Gesamt-Fortschritt: 0%");
    QProgressBar *overallBar = new QProgressBar(); overallBar->setRange(0,100); overallBar->setValue(0);
    QLabel *fileLabel = new QLabel("Datei-Fortschritt: Verbinde...");
    QProgressBar *fileBar = new QProgressBar(); fileBar->setRange(0,0);
    QPushButton *cancelButton = new QPushButton("Abbrechen");
    cancelButton->setDefault(true);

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

    QObject::connect(&downloader, &InitialTextureDownloader::fileDownloadProgress,
        [&](qint64 received, qint64 total, const QString& fileName) {
            if (total > 0) {
                fileBar->setRange(0, 100);
                fileBar->setValue(int((received * 100) / total));
                fileLabel->setText(QString("Datei-Fortschritt (%1): %2 / %3")
                                   .arg(fileName).arg(bytesToHuman(received)).arg(bytesToHuman(total)));
            } else {
                fileBar->setRange(0, 0);
                fileLabel->setText(QString("Datei-Fortschritt (%1): Verbinde...").arg(fileName));
            }
        });

    QObject::connect(&downloader, &InitialTextureDownloader::overallStatus,
        [&](int percentage, const QString& statusText) {
            overallBar->setValue(percentage);
            statusLabel->setText(statusText);
            overallLabel->setText(QString("Gesamt-Fortschritt: %1%").arg(percentage));
        });

    QObject::connect(cancelButton, &QPushButton::clicked, [&](){
        qCInfo(catApp) << "User canceled initial download.";
        progressDialog.reject();
    });

    bool finishedOk = false;
    QObject::connect(&downloader, &InitialTextureDownloader::completed, [&](bool success){
        finishedOk = success;
        if (progressDialog.isVisible()) progressDialog.accept();
    });

    progressDialog.show();
    a.processEvents();
    downloader.startIfNeeded();

    if (progressDialog.exec() == QDialog::Rejected) {
        qCInfo(catApp) << "Application terminated by user during preflight.";
        return 0;
    }
    if (!finishedOk) {
        qCCritical(catApp) << "Initial texture missing; aborting.";
        QMessageBox::critical(nullptr, "Fehler",
            "Haupttextur konnte nicht geladen werden. Anwendung wird beendet.\n"
            "Überprüfen Sie die URL/Verbindung oder legen Sie die Datei "
            + textureName + " manuell in das Programmverzeichnis.");
        return 1;
    }

    // Main window
    QWidget window;
    window.setWindowTitle("Simple Earth Viewer (Stable, GLU-free)");
    window.resize(900, 700);

    GLWidget* glWidget = new GLWidget(texturePath, &window);
    QHBoxLayout* layout = new QHBoxLayout(&window);
    layout->addWidget(glWidget);
    window.setLayout(layout);
    window.show();

    // Tile download after eventloop active
    QTimer::singleShot(0, [&](){
        SatelliteImageDownloader::getInstance()->downloadTile(0,0,0);
    });

    const int rc = a.exec();
    qCInfo(catApp) << "Application exit code:" << rc;
    return rc;
}

#include "earth.moc"
