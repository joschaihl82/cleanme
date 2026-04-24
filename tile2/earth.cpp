// earth.cpp
// Qt5 Globe Viewer (Version 6.3 - Los Angeles Preload & Console Monitor)
//
// Build: qmake earth.pro && make

#include <QtWidgets>
#include <QtNetwork>
#include <cmath>
#include <vector>
#include <map>
#include <algorithm>
#include <QElapsedTimer>
#include <QVector3D>
#include <QSettings>
#include <QRandomGenerator>
#include <iostream> // Für Konsolenausgabe
#include <sstream>  // Für String-Formatierung

// qHash overload for QPoint so QSet/QHash can use it
inline uint qHash(const QPoint &p, uint seed = 0) noexcept {
    // combine x and y into a 64-bit value then hash
    quint64 key = ((quint64(quint32(p.x())) << 32) | quint64(quint32(p.y())));
    return qHash(key, seed);
}

// ----------------------------------------------------------------------------------------------
// I. GEOMETRY & GLOBAL CONFIGURATION CONSTANTS (ca. 140 lines)
// ----------------------------------------------------------------------------------------------

/**
 * @brief Definition der wichtigsten mathematischen und globalen Konstanten.
 */
#ifndef M_PI
#define M_PI 3.14159265358979323846 /**< Wert der Kreiszahl Pi. */
#define M_PI_2 1.57079632679489661923 /**< Wert von Pi halbe. */
#endif

// Konfiguration des Mappings
static const int TILE_SIZE = 256; /**< Standardgröße einer Kachel in Pixeln. */
static const QString TILE_SERVER = "https://tile.openstreetmap.org"; /**< OSM Tile-Server URL. */
static const QString CACHE_DIR_NAME = "cache"; /**< Name des lokalen Cache-Verzeichnisses. */

// Fenster- und Ansichtsdimensionen
static const int DEFAULT_VIEW_W = 1200; /**< Standardfensterbreite. */
static const int DEFAULT_VIEW_H = 800; /**< Standardfensterhöhe. */

// Geometrie
static const float EARTH_RADIUS = 1.0f; /**< Normalisierter Erdradius (Einheitskugel). */

// Rendering-Konstanten
static const int STARFIELD_DENSITY = 2000; /**< Pixeldichte des Sternenfelds. */
static const float MAX_ROTATION_X = 89.0f; /**< Maximale Neigung der Kugel. */
static const float MOUSE_SENSITIVITY = 0.4f; /**< Multiplikator für die Mausbewegung. */
static const float GAMMA_VALUE = 2.2f; /**< Standard-Gamma-Korrekturwert. */
static const float DEFAULT_SATURATION = 1.0f; /**< Standard-Farbsättigung (1.0 = Normal). */

// Einstellungs-Schlüssel für QSettings
static const QString SETTINGS_GROUP = "GlobeState";
static const QString KEY_ROT_X = "RotationX";
static const QString KEY_ROT_Y = "RotationY";
static const QString KEY_ZOOM = "ZoomLevel";
static const QString KEY_SAT = "Saturation";

// --- Zielgebiet: Los Angeles Downtown (DTLA) ---
static const double LA_LAT = 34.0522;
static const double LA_LON = -118.2437;
static const int MAX_ZOOM = 18; // Maximal erlaubte Zoomstufe (erhöht)
static const int PRELOAD_TARGET_Z = 17; // Maximaler Zoom für den DTLA Preload
static const int PRELOAD_HALF_WIDTH = 2; // Preload-Area ist 2*2 Tiles um das Zentrum (4x4 Block auf Z=17)

// ----------------------------------------------------------------------------------------------
// II. CORE UTILITY FUNCTIONS (ca. 60 lines)
// ----------------------------------------------------------------------------------------------

/**
 * @brief Klemmt einen Wert zwischen einem Minimum und Maximum.
 */
template<typename T> T clamp(T v, T lo, T hi) { return v < lo ? lo : (v > hi ? hi : v); }

/**
 * @brief Lineare Interpolation zwischen zwei Werten.
 */
template<typename T> T lerp(T a, T b, T t) { return a + (b - a) * t; }

/**
 * @brief Konvertiert Grad in Radiant.
 */
static float toRadians(float deg) { return deg * float(M_PI/180.0); }

/**
 * @brief Konvertiert Radiant in Grad.
 */
static float toDegrees(float rad) { return rad * float(180.0/M_PI); }

/**
 * @brief Konvertiert Bytes in menschenlesbare KB/MB-Formate.
 */
static QString formatBytes(qint64 bytes) {
    if (bytes < 1024) return QString("%1 B").arg(bytes);
    if (bytes < 1024 * 1024) return QString("%1 KB").arg(bytes / 1024.0, 0, 'f', 1);
    return QString("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 1);
}

// ----------------------------------------------------------------------------------------------
// III. ADVANCED UTILITY CLASSES (Modularisierung) (ca. 450 lines)
// ----------------------------------------------------------------------------------------------

/**
 * @brief Hilfsklasse zur Verwaltung von QSettings (Persistenz).
 */
class SettingsManager : public QObject {
    Q_OBJECT
public:
    explicit SettingsManager(QObject* parent = nullptr) : QObject(parent), settings("QtGlobe", "EarthViewer") {}

    /**
     * @brief Lädt den gespeicherten Zustand.
     */
    void loadState(float& rx, float& ry, int& z, float& sat) {
        settings.beginGroup(SETTINGS_GROUP);
        rx = settings.value(KEY_ROT_X, 20.0f).toFloat();
        ry = settings.value(KEY_ROT_Y, 0.0f).toFloat();
        z = settings.value(KEY_ZOOM, 2).toInt();
        sat = settings.value(KEY_SAT, DEFAULT_SATURATION).toFloat();
        settings.endGroup();
    }

    /**
     * @brief Speichert den aktuellen Zustand.
     */
    void saveState(float rx, float ry, int z, float sat) {
        settings.beginGroup(SETTINGS_GROUP);
        settings.setValue(KEY_ROT_X, rx);
        settings.setValue(KEY_ROT_Y, ry);
        settings.setValue(KEY_ZOOM, z);
        settings.setValue(KEY_SAT, sat);
        settings.endGroup();
        settings.sync();
    }

private:
    QSettings settings;
};


/**
 * @brief Hilfsklasse für 3D-Rotationen und Vektormanipulationen.
 */
class GeometryUtil {
public:
    /**
     * @brief Rotiert einen 3D-Vektor um die X-Achse (Pitch).
     */
    static QVector3D rotateX(const QVector3D& p, float a) {
        float s = std::sin(a), c = std::cos(a);
        return QVector3D(p.x(), c*p.y() - s*p.z(), s*p.y() + c*p.z());
    }

    /**
     * @brief Rotiert einen 3D-Vektor um die Y-Achse (Yaw/Gieren).
     */
    static QVector3D rotateY(const QVector3D& p, float a) {
        float s = std::sin(a), c = std::cos(a);
        return QVector3D(c*p.x() + s*p.z(), p.y(), -s*p.x() + c*p.z());
    }
};

/**
 * @brief Hilfsklasse zur Berechnung von Mercator- und UTM-Projektionen. (Erweitert)
 */
class GeoProjectionUtil {
public:
    /**
     * @brief Konvertiert 3D-Kugelkoordinaten in Mercator-UV-Texturkoordinaten.
     */
    static QPointF mapSphereToMercatorUV(const QVector3D& p_world) {
        double lon = std::atan2(p_world.z(), p_world.x());
        double u = (lon + M_PI) / (2.0 * M_PI);
        double latRad = std::asin(p_world.y());
        double latClamped = clamp(latRad, -1.48, 1.48);
        double mercatorY = std::log(std::tan(M_PI/4.0 + latClamped/2.0));
        double v = 0.5 - (mercatorY / (2.0 * M_PI));
        v = clamp(v, 0.001, 0.999);
        return QPointF(u, v);
    }

    /**
     * @brief Konvertiert geografische Koordinaten (Lat/Lon in Grad) in Kachel-Indizes (X/Y).
     * @param lat Breitengrad in Grad.
     * @param lon Längengrad in Grad.
     * @param zoom Zoomstufe.
     * @return QPoint mit tileX und tileY.
     */
    static QPoint latLonToTile(double lat, double lon, int zoom) {
        double latRad = lat * M_PI / 180.0;
        int n = 1 << zoom; // 2^zoom
        int tileX = int((lon + 180.0) / 360.0 * n);
        // Mercator-Projektion für Y-Koordinate
        int tileY = int((1.0 - std::log(std::tan(latRad) + 1.0/std::cos(latRad)) / M_PI) / 2.0 * n);
        return QPoint(tileX, tileY);
    }

    /**
     * @brief Konvertiert geografische Koordinaten (Lat/Lon in Grad) in das UTM-System.
     */
    static QPointF latLonToUtm(double lat, double lon, int& zone) {
        // Parameter für WGS84 Ellipsoid (Meters)
        const double a = 6378137.0;
        const double f = 1.0 / 298.257223563;
        const double E2 = 2.0 * f - f * f;
        const double k0 = 0.9996;

        // Zonenberechnung
        zone = static_cast<int>(std::floor((lon + 180.0) / 6.0)) + 1;
        if (lat >= 56.0 && lat < 64.0 && lon >= 3.0 && lon < 12.0) zone = 32;

        double lonRad = toRadians(static_cast<float>(lon));
        double latRad = toRadians(static_cast<float>(lat));
        double lonZoneCM = toRadians(static_cast<float>((zone * 6) - 183.0));

        // Berechnung (vereinfacht nach Bowring)
        double N = a / std::sqrt(1.0 - E2 * std::sin(latRad) * std::sin(latRad));
        double T = std::tan(latRad) * std::tan(latRad);
        double C = E2 * std::cos(latRad) * std::cos(latRad) / (1.0 - E2);
        double A = std::cos(latRad) * (lonRad - lonZoneCM);

        double M = a * (
              (1.0 - E2/4.0 - 3.0*E2*E2/64.0 - 5.0*E2*E2*E2/256.0) * latRad
            - (3.0*E2/8.0 + 3.0*E2*E2/32.0 + 45.0*E2*E2*E2/1024.0) * std::sin(2.0 * latRad)
            + (15.0*E2*E2/256.0 + 45.0*E2*E2*E2/1024.0) * std::sin(4.0 * latRad)
            - (35.0*E2*E2*E2/3072.0) * std::sin(6.0 * latRad)
        );

        // Easting (X)
        double utmEasting = k0 * N * ( A + (1.0 - T + C) * std::pow(A, 3) / 6.0
              + (5.0 - 18.0 * T + T * T + 72.0 * C - 58.0 * E2) * std::pow(A, 5) / 120.0
        ) + 500000.0;

        // Northing (Y)
        double utmNorthing = k0 * ( M + N * std::tan(latRad) * ( std::pow(A, 2) / 2.0
                + (5.0 - T + 9.0 * C + 4.0 * C * C) * std::pow(A, 4) / 24.0
                + (61.0 - 58.0 * T + T * T + 600.0 * C - 330.0 * E2) * std::pow(A, 6) / 720.0
        ));

        if (lat < 0.0) utmNorthing += 10000000.0;

        return QPointF(utmEasting, utmNorthing);
    }
};

/**
 * @brief Hilfsklasse für Farbraum- und Pixeloperationen.
 */
class ColorUtil {
public:
    static QColor bilinearMix(const QColor& c00, const QColor& c10, const QColor& c01, const QColor& c11, double tx, double ty) {
        QColor cx0 = linearMix(c00, c10, tx);
        QColor cx1 = linearMix(c01, c11, tx);
        return linearMix(cx0, cx1, ty);
    }

    static QColor linearMix(const QColor& a, const QColor& b, double t) {
        return QColor(
            int(lerp<double>(a.red(),   b.red(),   t)),
            int(lerp<double>(a.green(), b.green(), t)),
            int(lerp<double>(a.blue(),  b.blue(),  t))
        );
    }

    static QColor applyGammaCorrection(const QColor& color, float gamma) {
        float invGamma = 1.0f / gamma;
        QColor corrected;
        corrected.setRgb(
            clamp(int(std::pow(color.red() / 255.0f, invGamma) * 255.0f), 0, 255),
            clamp(int(std::pow(color.green() / 255.0f, invGamma) * 255.0f), 0, 255),
            clamp(int(std::pow(color.blue() / 255.0f, invGamma) * 255.0f), 0, 255)
        );
        return corrected;
    }

    static QColor adjustSaturation(const QColor& color, float saturation) {
        float r = color.redF();
        float g = color.greenF();
        float b = color.blueF();
        float luminance = 0.299f * r + 0.587f * g + 0.114f * b;
        float finalR = luminance + saturation * (r - luminance);
        float finalG = luminance + saturation * (g - luminance);
        float finalB = luminance + saturation * (b - luminance);

        return QColor::fromRgbF(
            clamp(finalR, 0.0f, 1.0f),
            clamp(finalG, 0.0f, 1.0f),
            clamp(finalB, 0.0f, 1.0f)
        );
    }
};


// ----------------------------------------------------------------------------------------------
// IV. TILE CACHE (Erweitert für Download-Metriken)
// ----------------------------------------------------------------------------------------------

/**
 * @brief Verwaltet das Caching und den asynchronen Download von Kacheln.
 */
class TileCache : public QObject {
    Q_OBJECT
public:
    explicit TileCache(QObject* parent = nullptr)
        : QObject(parent), mgr(new QNetworkAccessManager(this)) {
        connect(mgr, &QNetworkAccessManager::finished, this, &TileCache::onReplyFinished);
    }

    QString appCacheRoot() const {
        QString root = QCoreApplication::applicationDirPath();
        QDir d(root);
        QString cache = d.filePath(CACHE_DIR_NAME);
        if (!QDir(cache).exists()) QDir().mkpath(cache);
        return cache;
    }

    QString cachedTilePath(int z,int x,int y) const {
        QString root = appCacheRoot();
        QDir d(root);
        QString zdir = d.filePath(QString::number(z));
        if(!QDir(zdir).exists()) d.mkpath(zdir);
        return QDir(zdir).filePath(QString("%1_%2.png").arg(x).arg(y));
    }

    bool fileExists(const QString& p) const {
        return QFile::exists(p);
    }

    /**
     * @brief Fordert eine Kachel an (aus Cache oder Download).
     */
    void requestTile(int z,int x,int y) {
        QString p = cachedTilePath(z,x,y);

        if (fileExists(p)) {
            QImage img;
            if (img.load(p) && !img.isNull()) {
                emit tileReady(z,x,y,img);
                // Also emit finished with zero bytes to indicate cache hit
                emit tileDownloadFinished(z,x,y,0,0,0.0);
                return;
            }
        }

        // Download-Anfrage über HTTPS starten und Metriken speichern
        QUrl url(QString("%1/%2/%3/%4.png").arg(TILE_SERVER).arg(z).arg(x).arg(y));
        QNetworkRequest req(url);
        req.setRawHeader("User-Agent", "Qt-Globe-Renderer/6.3 (Monitor)");
        QNetworkReply* reply = mgr->get(req);

        // Speichere die Timer-Info
        ReplyInfo info = {z, x, y, new QElapsedTimer()};
        info.timer->start();
        activeDownloads[reply] = info;

        // Verbinde Progress-Signal für Live-Updates
        connect(reply, &QNetworkReply::downloadProgress, this, &TileCache::onDownloadProgress);
    }

signals:
    void tileReady(int z,int x,int,y,const QImage& img);
    void tileDownloadProgress(int z, int x, int y, qint64 bytesReceived, qint64 totalBytes);
    void tileDownloadFinished(int z, int x, int y, qint64 totalBytes, qint64 elapsedMs, double speedKBs);

private slots:
    void onDownloadProgress(qint64 bytesReceived, qint64 totalBytes) {
        QNetworkReply* reply = qobject_cast<QNetworkReply*>(sender());
        if (!reply || !activeDownloads.contains(reply)) return;

        ReplyInfo& info = activeDownloads[reply];
        emit tileDownloadProgress(info.z, info.x, info.y, bytesReceived, totalBytes);
    }

    void onReplyFinished(QNetworkReply* reply) {
        if (!activeDownloads.contains(reply)) {
            reply->deleteLater();
            return;
        }

        ReplyInfo info = activeDownloads.take(reply);
        qint64 elapsedMs = info.timer->elapsed();
        delete info.timer;

        if (reply->error() != QNetworkReply::NoError) {
            reply->deleteLater();
            // Melde den Fehler/Abbruch
            emit tileDownloadFinished(info.z, info.x, info.y, 0, elapsedMs, 0.0);
            return;
        }

        QByteArray data = reply->readAll();
        qint64 totalBytes = data.size();
        reply->deleteLater();

        // Geschwindigkeit berechnen: KB/s
        double speedKBs = (elapsedMs > 0) ? (totalBytes / 1024.0) / (elapsedMs / 1000.0) : 0.0;

        // Speichere die Kachel im Cache
        QString p = cachedTilePath(info.z, info.x, info.y);
        QFile f(p);
        if (f.open(QIODevice::WriteOnly)) { f.write(data); f.close(); }

        QImage tile;
        tile.loadFromData(data);
        if (!tile.isNull()) emit tileReady(info.z, info.x, info.y, tile);

        // Melde den Abschluss an den Monitor
        emit tileDownloadFinished(info.z, info.x, info.y, totalBytes, elapsedMs, speedKBs);
    }

private:
    struct ReplyInfo {
        int z, x, y;
        QElapsedTimer* timer;
    };
    QNetworkAccessManager* mgr;
    QMap<QNetworkReply*, ReplyInfo> activeDownloads;
};


// ----------------------------------------------------------------------------------------------
// V. CONSOLE DOWNLOAD MONITOR (ncurses Simulation)
// ----------------------------------------------------------------------------------------------

/**
 * @brief Verwaltet die Konsolenausgabe für den Download-Fortschritt.
 */
class ConsoleDownloadMonitor : public QObject {
    Q_OBJECT
public:
    explicit ConsoleDownloadMonitor(int totalTilesToLoad, QObject* parent = nullptr)
        : QObject(parent), totalTiles(totalTilesToLoad), overallTimer(new QElapsedTimer()) {
        overallTimer->start();
        std::cout << "\n--- Los Angeles High-Detail Preload Active (Z=" << PRELOAD_TARGET_Z << ", " << totalTiles << " Tiles) ---\n";

        // Initialisiere die Anzeige
        updateTotalProgress();
    }

    virtual ~ConsoleDownloadMonitor() override {
        // Leere die letzte Zeile, um die Konsole aufzuräumen
        std::cout << "\r" << std::string(120, ' ') << "\r" << std::flush;
        std::cout << "--- Preload Abgeschlossen. Dauer: " << QTime::fromMSecsSinceStartOfDay(overallTimer->elapsed()).toString("hh:mm:ss").toStdString() << " ---\n" << std::endl;
        delete overallTimer;
    }

public slots:
    void onTileProgress(int z, int x, int y, qint64 bytesReceived, qint64 totalBytes) {
        if (totalBytes <= 0) return;

        double percent = (double)bytesReceived / totalBytes;
        QString fileName = QString("%1/%2/%3.png").arg(z).arg(x).arg(y);

        updateTotalProgress();
        updateTileProgress(fileName, bytesReceived, totalBytes, percent);
    }

    void onTileFinished(int z, int x, int y, qint64 totalBytes, qint64 elapsedMs, double speedKBs) {
        tilesCompleted++;
        totalBytesDownloaded += totalBytes;

        QString status;
        if (totalBytes > 0) {
            status = QString("ERFOLG. Dauer: %1ms, Geschwindigkeit: %2 KB/s").arg(elapsedMs).arg(speedKBs, 0, 'f', 2);
        } else {
            status = QString("FEHLER/CACHE. Dauer: %1ms").arg(elapsedMs);
        }

        QString fileName = QString("%1/%2/%3.png").arg(z).arg(x).arg(y);
        std::cout << "\r" << std::string(120, ' ') << "\r"; // Zeile leeren
        std::cout << "-> [" << tilesCompleted << "/" << totalTiles << "] " << fileName.toStdString() << " | " << status.toStdString() << std::endl;

        if (tilesCompleted == totalTiles) {
            // Signalisiere den Abschluss, um den Destruktor aufzurufen (cleanup)
            deleteLater();
        } else {
            // Zeige den Gesamtfortschritt an, während auf neue Downloads gewartet wird
            updateTotalProgress();
        }
    }

private:
    int totalTiles;
    int tilesCompleted = 0;
    qint64 totalBytesDownloaded = 0;
    QElapsedTimer* overallTimer;

    /**
     * @brief Aktualisiert die Fortschrittsanzeige für die aktuell heruntergeladene Kachel.
     */
    void updateTileProgress(const QString& name, qint64 currentBytes, qint64 totalBytes, double percent) {
        int barSize = 30;
        int filled = int(barSize * percent);
        int empty = barSize - filled;

        std::stringstream ss;
        ss << "\r"; // Konsolen-Zeile zurücksetzen

        // Fortschrittsbalken für einzelne Datei
        ss << "[" << name.toStdString() << "] [";
        ss << std::string(filled, '#') << std::string(empty, ' ');
        ss << "] " << (int)(percent * 100.0) << "% ";

        // Byte-Anzeige
        ss << formatBytes(currentBytes).toStdString() << "/" << formatBytes(totalBytes).toStdString();

        std::cout << ss.str() << std::flush;
    }

    /**
     * @brief Aktualisiert die Gesamtfortschrittsanzeige am unteren Rand.
     */
    void updateTotalProgress() {
        if (tilesCompleted == totalTiles) return;

        double overallPercent = (double)tilesCompleted / totalTiles;
        int barSize = 20;
        int filled = int(barSize * overallPercent);
        int empty = barSize - filled;
        qint64 elapsedMs = overallTimer->elapsed();

        std::stringstream ss;
        ss << "\r"; // Konsolen-Zeile zurücksetzen

        // Gesamtfortschrittsbalken
        ss << "GESAMT: [" << std::string(filled, '=') << std::string(empty, ' ');
        ss << "] " << tilesCompleted << "/" << totalTiles << " | ";

        // Gesamtzeit
        ss << "Dauer: " << QTime::fromMSecsSinceStartOfDay(elapsedMs).toString("mm:ss").toStdString() << " | ";

        // Durchschnittliche Geschwindigkeit
        double avgSpeedKBs = (elapsedMs > 0) ? (totalBytesDownloaded / 1024.0) / (elapsedMs / 1000.0) : 0.0;
        ss << "Avg Speed: " << avgSpeedKBs << " KB/s";

        // Füge Leerzeichen hinzu, um die Zeile zu überschreiben
        ss << std::string(120 - ss.str().length(), ' ');

        std::cout << ss.str() << std::flush;
    }
};


// ----------------------------------------------------------------------------------------------
// VI. ATLAS COMPOSER & GLOBE WIDGET (Angepasst für Z=18)
// ----------------------------------------------------------------------------------------------

/**
 * @brief Komponiert die einzelnen Kacheln zu einem großen Atlas-Bild.
 */
class AtlasComposer : public QObject {
    Q_OBJECT
public:
    explicit AtlasComposer(TileCache* cache, QObject* parent=nullptr)
        : QObject(parent), tc(cache) {
        // Verbinde nur tileReady, da downloadFinished vom Monitor genutzt wird.
        connect(tc, &TileCache::tileReady, this, &AtlasComposer::onTileReady);
    }

    void beginLevel(int z) {
        currentZoom = clamp(z, 0, MAX_ZOOM);
        int tilesAcross = 1 << currentZoom;
        int aw = tilesAcross * TILE_SIZE;

        // QImage kann sehr groß werden (Z=18 wäre 67 MPix * 4 Bytes/Pixel = ~250 MB. Machbar.)
        atlas = QImage(aw, aw, QImage::Format_RGBA8888);
        atlas.fill(Qt::black);

        pending.clear();

        totalTiles = tilesAcross * tilesAcross;
        tilesCompleted = 0;
        timer.start();
        emit progressUpdated(0, -1);

        for (int x=0; x<tilesAcross; ++x) for (int y=0; y<tilesAcross; ++y) {
            pending.insert(tileKey(currentZoom,x,y));
            tc->requestTile(currentZoom,x,y);
        }
        emit atlasUpdated(atlas, currentZoom, false);
    }

    const QImage& image() const { return atlas; }

signals:
    void atlasUpdated(const QImage& atlas, int z, bool complete);
    void progressUpdated(int percent, int etaSeconds); // Nur für GUI-Balken

private slots:
    void onTileReady(int z,int x,int y,const QImage& img) {
        if (z != currentZoom) return;

        qulonglong key = tileKey(z,x,y);
        if (!pending.contains(key)) return;

        // Zeichne die Kachel in den Atlas
        int ox = x * TILE_SIZE;
        int oy = y * TILE_SIZE;
        QPainter p(&atlas);
        p.drawImage(ox, oy, img);
        p.end();

        pending.remove(key);

        tilesCompleted++;
        int percent = (totalTiles > 0) ? (tilesCompleted * 100 / totalTiles) : 0;

        int etaSeconds = -1;
        if (tilesCompleted > (totalTiles * 0.05) && tilesCompleted > 5) {
            qint64 elapsedMs = timer.elapsed();
            double avgTimePerTileMs = (double)elapsedMs / tilesCompleted;
            int tilesRemaining = totalTiles - tilesCompleted;
            etaSeconds = qRound((tilesRemaining * avgTimePerTileMs) / 1000.0);
        }

        emit progressUpdated(percent, etaSeconds);

        emit atlasUpdated(atlas, currentZoom, pending.empty());
    }

private:
    TileCache* tc;
    QImage atlas;
    QSet<qulonglong> pending;

    int currentZoom = 1;
    int totalTiles = 0;
    int tilesCompleted = 0;
    QElapsedTimer timer;

    qulonglong tileKey(int z,int x,int y) const {
        return (qulonglong(z) << 44) | (qulonglong(x) << 22) | qulonglong(y);
    }
};


/**
 * @brief Rendert die Kugel (Globus) auf einer CPU-Framebuffer-Ebene.
 */
class CPUGlobeRenderer {
public:
    CPUGlobeRenderer() {
        framebuffer = QImage(DEFAULT_VIEW_W, DEFAULT_VIEW_H, QImage::Format_RGBA8888);
        framebuffer.fill(Qt::black);
        seedStars();
        internalRotationX = toRadians(20.0f);
        internalRotationY = toRadians(0.0f);
        currentSaturation = DEFAULT_SATURATION;
    }

    void resize(int w,int h) {
        if (w<=0 || h<=0) return;
        framebuffer = QImage(w,h,QImage::Format_RGBA8888);
        seedStars();
    }

    void setAtlas(const QImage& img, int z) {
        atlas = img;
        zoom = z;
    }

    void setRotation(float rxDeg, float ryDeg) {
        internalRotationX = toRadians(rxDeg);
        internalRotationY = toRadians(ryDeg);
    }

    void setSaturation(float sat) {
        currentSaturation = clamp(sat, 0.0f, 2.0f);
    }

    void renderFrame(bool applyEffects=true) {
        drawStarfield();

        int w = framebuffer.width();
        int h = framebuffer.height();
        QPoint center(w/2, h/2);
        int radius = int(0.45 * std::min(w,h));
        int rSq = radius * radius;

        QImage fb = framebuffer;

        for (int py = -radius; py <= radius; ++py) {
            int sy = center.y() + py;
            if (sy < 0 || sy >= h) continue;

            int span = int(std::sqrt(double(std::max(0, rSq - py*py))));
            for (int px = -span; px <= span; ++px) {
                int sx = center.x() + px;
                if (sx < 0 || sx >= w) continue;

                QVector3D p_world = mapPixelToSphere(px, py, radius);
                QPointF uv = GeoProjectionUtil::mapSphereToMercatorUV(p_world);

                QColor texel = sampleAtlas(uv.x(), uv.y());
                QColor saturatedCol = ColorUtil::adjustSaturation(texel, currentSaturation);
                QColor finalCol = applyPerpetualDaylight(saturatedCol);
                finalCol = ColorUtil::applyGammaCorrection(finalCol, GAMMA_VALUE);

                fb.setPixelColor(sx, sy, finalCol);
            }
        }

        if (applyEffects) applyVignette(fb, 0.2);
        framebuffer = fb;
    }

    const QImage& frame() const { return framebuffer; }

private:
    QImage framebuffer;
    QImage atlas;
    int zoom = 1;
    float internalRotationX = 0.0f;
    float internalRotationY = 0.0f;
    float currentSaturation = 0.0f;
    std::vector<QPoint> stars;

    QVector3D mapPixelToSphere(int px, int py, int radius) const {
        double nx = double(px) / double(radius);
        double ny = double(py) / double(radius);
        double nz = std::sqrt(std::max(0.0, 1.0 - nx*nx - ny*ny));

        QVector3D p_local {static_cast<float>(nx), static_cast<float>(ny), static_cast<float>(nz)};

        QVector3D p_world = GeometryUtil::rotateX(p_local, internalRotationX);
        p_world = GeometryUtil::rotateY(p_world, internalRotationY);

        return p_world;
    }

    QColor sampleAtlas(double u, double v) const {
        if (atlas.isNull()) return QColor(20,20,20);

        int w = atlas.width();
        int h = atlas.height();

        double fx = u * double(w);
        double fy = v * double(h);

        int x0 = int(std::floor(fx));
        int y0 = int(std::floor(fy));

        int x1 = (x0 + 1) % w;
        x0 = x0 % w;
        if (x0 < 0) x0 += w;
        if (x1 < 0) x1 += w;

        y0 = clamp(y0, 0, h - 1);
        int y1 = clamp(y0 + 1, 0, h - 1);

        double tx = fx - std::floor(fx);
        double ty = fy - std::floor(fy);

        QColor c00 = atlas.pixelColor(x0, y0);
        QColor c10 = atlas.pixelColor(x1, y0);
        QColor c01 = atlas.pixelColor(x0, y1);
        QColor c11 = atlas.pixelColor(x1, y1);

        return ColorUtil::bilinearMix(c00, c10, c01, c11, tx, ty);
    }

    QColor applyPerpetualDaylight(const QColor& baseColor) const {
        return baseColor;
    }

    void applyVignette(QImage& img, double amount) {
        QPainter p(&img);
        QRadialGradient grad(img.width()/2, img.height()/2, img.width()/1.5);
        grad.setColorAt(0.0, Qt::transparent);
        grad.setColorAt(1.0, QColor(0,0,0, int(255*amount)));
        p.fillRect(img.rect(), grad);
        p.end();
    }

    void seedStars() {
        stars.clear();
        int w = framebuffer.width();
        int h = framebuffer.height();
        int count = (w*h) / STARFIELD_DENSITY;
        QRandomGenerator rng(1234);
        for (int i=0;i<count;++i) {
            stars.emplace_back(rng.bounded(w), rng.bounded(h));
        }
    }

    void drawStarfield() {
        framebuffer.fill(QColor(0, 0, 0));
        QPainter p(&framebuffer);
        for (const QPoint& s : stars) {
            int alpha = (s.x() ^ s.y()) % 155 + 100;
            p.setPen(QColor(255,255,255, alpha));
            p.drawPoint(s);
        }
        p.end();
    }
};

/**
 * @brief Das Haupt-Widget, das den Globus anzeigt und Benutzereingaben verarbeitet.
 */
class GlobeWidget : public QWidget {
    Q_OBJECT
public:
    explicit GlobeWidget(SettingsManager* sm, QObject* parent=nullptr)
        : QWidget(static_cast<QWidget*>(parent)),
          settingsManager(sm),
          cache(new TileCache(this)),
          composer(new AtlasComposer(cache, this)),
          viewStatusLabel(nullptr),
          downloadProgress(nullptr),
          monitor(nullptr),
          downloadStatusLabel(nullptr)
    {
        setMouseTracking(true);
        setFocusPolicy(Qt::StrongFocus);
        connect(composer, &AtlasComposer::atlasUpdated, this, &GlobeWidget::onAtlasUpdated);

        settingsManager->loadState(rotationX, rotationY, currentZoom, currentSaturation);

        renderer.resize(DEFAULT_VIEW_W, DEFAULT_VIEW_H);
        renderer.setSaturation(currentSaturation);

        // --- GUI-Elemente initialisieren ---
        viewStatusLabel = new QLabel(this);
        viewStatusLabel->setStyleSheet("QLabel { color: white; background: rgba(0,0,0,0.5); padding: 4px; border-radius: 4px; font-family: monospace; }");

        downloadProgress = new QProgressBar(this);
        downloadProgress->setRange(0, 100);
        downloadProgress->setTextVisible(false);
        downloadProgress->setFixedHeight(12);
        downloadProgress->setVisible(false);

        downloadStatusLabel = new QLabel(this);
        downloadStatusLabel->setStyleSheet("QLabel { color: white; background: rgba(0,0,0,0.5); padding: 4px 6px; border-radius: 4px; font-family: monospace; }");
        downloadStatusLabel->setVisible(false);

        // Layout
        QVBoxLayout* overlay = new QVBoxLayout(this);
        overlay->setContentsMargins(8,8,8,8);
        overlay->addWidget(viewStatusLabel, 0, Qt::AlignLeft | Qt::AlignTop);
        overlay->addStretch();
        overlay->addWidget(downloadProgress, 0, Qt::AlignLeft | Qt::AlignBottom);
        overlay->addWidget(downloadStatusLabel, 0, Qt::AlignLeft | Qt::AlignBottom);
        setLayout(overlay);

        // Start initial atlas (low-res)
        composer->beginLevel(currentZoom);

        // Start preload button via context menu or immediate preload
        startLosAngelesPreloading();
    }

    ~GlobeWidget() override {
        settingsManager->saveState(rotationX, rotationY, currentZoom, currentSaturation);
    }

protected:
    void paintEvent(QPaintEvent* ev) override {
        Q_UNUSED(ev);
        renderer.renderFrame(true);
        QPainter p(this);
        p.drawImage(rect(), renderer.frame());
        p.end();
    }

    void resizeEvent(QResizeEvent* ev) override {
        QWidget::resizeEvent(ev);
        renderer.resize(width(), height());
        updateStatusLabel();
    }

    void mousePressEvent(QMouseEvent* ev) override {
        lastMouse = ev->pos();
        dragging = true;
    }

    void mouseMoveEvent(QMouseEvent* ev) override {
        if (!dragging) return;
        QPoint delta = ev->pos() - lastMouse;
        lastMouse = ev->pos();

        rotationY += delta.x() * MOUSE_SENSITIVITY * 0.1f;
        rotationX += delta.y() * MOUSE_SENSITIVITY * 0.1f;
        rotationX = clamp(rotationX, -MAX_ROTATION_X, MAX_ROTATION_X);

        renderer.setRotation(rotationX, rotationY);
        update();
        updateStatusLabel();
    }

    void mouseReleaseEvent(QMouseEvent* ev) override {
        Q_UNUSED(ev);
        dragging = false;
    }

    void wheelEvent(QWheelEvent* ev) override {
        int delta = ev->angleDelta().y();
        if (delta > 0) currentZoom = clamp(currentZoom + 1, 0, MAX_ZOOM);
        else currentZoom = clamp(currentZoom - 1, 0, MAX_ZOOM);

        composer->beginLevel(currentZoom);
        updateStatusLabel();
    }

private slots:
    void onAtlasUpdated(const QImage& atlas, int z, bool complete) {
        renderer.setAtlas(atlas, z);
        update();
        if (complete) {
            downloadProgress->setVisible(false);
            downloadStatusLabel->setVisible(false);
        }
    }

    void onComposerProgress(int percent, int etaSeconds) {
        downloadProgress->setVisible(true);
        downloadStatusLabel->setVisible(true);
        downloadProgress->setValue(percent);
        if (etaSeconds >= 0) {
            downloadStatusLabel->setText(QString("Preload: %1% | ETA: %2s").arg(percent).arg(etaSeconds));
        } else {
            downloadStatusLabel->setText(QString("Preload: %1%").arg(percent));
        }
    }

private:
    SettingsManager* settingsManager;
    TileCache* cache;
    AtlasComposer* composer;
    QLabel* viewStatusLabel;
    QProgressBar* downloadProgress;

    ConsoleDownloadMonitor* monitor; // monitor vor downloadStatusLabel (Reihenfolge beachten)
    QLabel* downloadStatusLabel;

    CPUGlobeRenderer renderer;
    float rotationX = 20.0f;
    float rotationY = 0.0f;
    int currentZoom = 2;
    float currentSaturation = DEFAULT_SATURATION;

    // Interaction
    QPoint lastMouse;
    bool dragging = false;

    void updateStatusLabel() {
        viewStatusLabel->setText(QString("RotX: %1  RotY: %2  Zoom: %3  Sat: %4")
                                 .arg(rotationX, 0, 'f', 1)
                                 .arg(rotationY, 0, 'f', 1)
                                 .arg(currentZoom)
                                 .arg(currentSaturation, 0, 'f', 2));
    }

    /**
     * @brief Startet den Los Angeles Preload (hochauflösend) und verbindet den Konsolenmonitor.
     */
    void startLosAngelesPreloading() {
        // Bestimme Tile-Bereich für LA Zentrum
        QPoint centerTile = GeoProjectionUtil::latLonToTile(LA_LAT, LA_LON, PRELOAD_TARGET_Z);

        QList<QPoint> tilesToLoad;
        for (int dx = -PRELOAD_HALF_WIDTH; dx <= PRELOAD_HALF_WIDTH; ++dx) {
            for (int dy = -PRELOAD_HALF_WIDTH; dy <= PRELOAD_HALF_WIDTH; ++dy) {
                tilesToLoad.append(QPoint(centerTile.x() + dx, centerTile.y() + dy));
            }
        }

        // Entferne Duplikate (deprecated toSet() ersetzt)
        QSet<QPoint> uniqueTiles = QSet<QPoint>(tilesToLoad.begin(), tilesToLoad.end());
        int total = uniqueTiles.size();

        // Erstelle Konsolenmonitor
        monitor = new ConsoleDownloadMonitor(total, this);

        // Verbinde Signale
        connect(cache, &TileCache::tileDownloadProgress, monitor, &ConsoleDownloadMonitor::onTileProgress);
        connect(cache, &TileCache::tileDownloadFinished, monitor, &ConsoleDownloadMonitor::onTileFinished);

        // Verbinde GUI-Progress
        connect(composer, &AtlasComposer::progressUpdated, this, &GlobeWidget::onComposerProgress);

        // Starte Downloads auf Ziel-Zoom
        for (const QPoint& t : uniqueTiles) {
            cache->requestTile(PRELOAD_TARGET_Z, t.x(), t.y());
        }

        // Optional: beginne auch mit AtlasComposer für Ziel-Zoom (zeigt Fortschritt im GUI)
        composer->beginLevel(PRELOAD_TARGET_Z);
    }
};


// ----------------------------------------------------------------------------------------------
// VII. MAIN
// ----------------------------------------------------------------------------------------------

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("EarthViewer");
    QApplication::setOrganizationName("QtGlobe");

    SettingsManager settings;
    GlobeWidget w(&settings);
    w.resize(DEFAULT_VIEW_W, DEFAULT_VIEW_H);
    w.show();

    return app.exec();
}

#include "earth.moc"

