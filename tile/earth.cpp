// earth.cpp
// Qt5 Globe Viewer (Version 3.3 - Full Light & Mercator Correction)
//
// Build: qmake earth.pro && make

#include <QtWidgets>
#include <QtNetwork>
#include <cmath>
#include <vector>
#include <map>
#include <algorithm>

// ----------------------------------------------------------------------------------------------
// Mathematische Konstanten und Utility-Funktionen
// ----------------------------------------------------------------------------------------------

#ifndef M_PI
#define M_PI 3.14159265358979323846
#define M_PI_2 1.57079632679489661923
#endif

static const int TILE_SIZE = 256;
static const QString TILE_SERVER = "https://tile.openstreetmap.org";
static const QString CACHE_DIR_NAME = "cache";
static const int DEFAULT_VIEW_W = 1200;
static const int DEFAULT_VIEW_H = 800;

template<typename T> T clamp(T v, T lo, T hi) { return v < lo ? lo : (v > hi ? hi : v); }
template<typename T> T lerp(T a, T b, T t) { return a + (b - a) * t; }

// ----------------------------------------------------------------------------------------------
// TileCache: lädt und speichert OSM-Tiles lokal
// ----------------------------------------------------------------------------------------------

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

    void requestTile(int z,int x,int y) {
        QString p = cachedTilePath(z,x,y);
        if (fileExists(p)) {
            QImage img;
            if (img.load(p) && !img.isNull()) {
                emit tileReady(z,x,y,img);
                return;
            }
        }
        QUrl url(QString("%1/%2/%3/%4.png").arg(TILE_SERVER).arg(z).arg(x).arg(y));
        QNetworkRequest req(url);
        req.setRawHeader("User-Agent", "Qt-CPU-Globe/3.3 (offline-first)");
        mgr->get(req);
    }

signals:
    void tileReady(int z,int x,int y,const QImage& img);

private slots:
    void onReplyFinished(QNetworkReply* reply) {
        if (reply->error() != QNetworkReply::NoError) {
            reply->deleteLater();
            return;
        }
        QUrl url = reply->url();
        QByteArray data = reply->readAll();
        reply->deleteLater();

        QString path = url.path();
        QStringList parts = path.split('/', Qt::SkipEmptyParts);
        if (parts.size() < 3) return;
        
        int z = parts.at(parts.size()-3).toInt();
        int x = parts.at(parts.size()-2).toInt();
        QString ypart = parts.at(parts.size()-1);
        int y = (ypart.contains('.') ? ypart.left(ypart.indexOf('.')) : ypart).toInt();

        QString p = cachedTilePath(z,x,y);
        QFile f(p);
        if (f.open(QIODevice::WriteOnly)) { f.write(data); f.close(); }

        QImage tile; 
        tile.loadFromData(data);
        if (!tile.isNull()) emit tileReady(z,x,y,tile);
    }

private:
    QNetworkAccessManager* mgr;
};

// ----------------------------------------------------------------------------------------------
// AtlasComposer
// ----------------------------------------------------------------------------------------------

class AtlasComposer : public QObject {
    Q_OBJECT
public:
    explicit AtlasComposer(TileCache* cache, QObject* parent=nullptr)
        : QObject(parent), tc(cache) {
        connect(tc, &TileCache::tileReady, this, &AtlasComposer::onTileReady);
    }

    void beginLevel(int z) {
        currentZoom = clamp(z, 0, 5);
        int tilesAcross = 1 << currentZoom;
        int aw = tilesAcross * TILE_SIZE;
        
        atlas = QImage(aw, aw, QImage::Format_RGBA8888);
        atlas.fill(Qt::black); 
        
        pending.clear();
        for (int x=0; x<tilesAcross; ++x) for (int y=0; y<tilesAcross; ++y) {
            pending.insert(tileKey(currentZoom,x,y));
            tc->requestTile(currentZoom,x,y);
        }
        emit atlasUpdated(atlas, currentZoom, false);
    }

    const QImage& image() const { return atlas; }

signals:
    void atlasUpdated(const QImage& atlas, int z, bool complete);

private slots:
    void onTileReady(int z,int x,int y,const QImage& img) {
        if (z != currentZoom) return;
        if (!pending.contains(tileKey(z,x,y))) return;

        int ox = x * TILE_SIZE;
        int oy = y * TILE_SIZE;
        QPainter p(&atlas);
        p.drawImage(ox, oy, img);
        p.end();

        pending.remove(tileKey(z,x,y));
        emit atlasUpdated(atlas, currentZoom, pending.empty());
    }

private:
    TileCache* tc;
    QImage atlas;
    int currentZoom=1;
    QSet<qulonglong> pending;

    qulonglong tileKey(int z,int x,int y) const {
        return (qulonglong(z) << 44) | (qulonglong(x) << 22) | qulonglong(y);
    }
};

// ----------------------------------------------------------------------------------------------
// CPUGlobeRenderer
// ----------------------------------------------------------------------------------------------

class CPUGlobeRenderer {
public:
    CPUGlobeRenderer() {
        framebuffer = QImage(DEFAULT_VIEW_W, DEFAULT_VIEW_H, QImage::Format_RGBA8888);
        framebuffer.fill(Qt::black);
        seedStars();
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
        rotationX = rxDeg; rotationY = ryDeg;
    }

    static QVector3D rotateX(const QVector3D& p, float a) {
        float s = std::sin(a), c = std::cos(a);
        return QVector3D(p.x(), c*p.y() - s*p.z(), s*p.y() + c*p.z());
    }
    static QVector3D rotateY(const QVector3D& p, float a) {
        float s = std::sin(a), c = std::cos(a);
        return QVector3D(c*p.x() + s*p.z(), p.y(), -s*p.x() + c*p.z());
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

                // 1. Kugel-Geometrie (Orthographische Projektion = Blick aus Weltraum/Unendlichkeit)
                double nx = double(px) / double(radius);
                double ny = double(py) / double(radius);
                double nz = std::sqrt(std::max(0.0, 1.0 - nx*nx - ny*ny));

                QVector3D p(static_cast<float>(nx), static_cast<float>(ny), static_cast<float>(nz));

                // 2. Rotation
                p = rotateX(p, rotationX * float(M_PI/180.0));
                p = rotateY(p, rotationY * float(M_PI/180.0));

                // 3. Mapping: Sphärisch -> Mercator UV
                // Längengrad ist linear
                double lon = std::atan2(p.z(), p.x()); 
                double u = (lon + M_PI) / (2.0 * M_PI);

                // Breitengrad: Sphärisch -> Radiant
                double latRad = std::asin(p.y());

                // FIX FÜR RATIO: Web Mercator Projektion für die V-Koordinate
                // OSM Tiles sind NICHT linear im Breitengrad. 
                // Web Mercator Limit ist ca. +/- 85.05 Grad. Wir clampen, damit der log nicht explodiert.
                double latClamped = clamp(latRad, -1.48, 1.48); // ca 85 grad
                double mercatorY = std::log(std::tan(M_PI/4.0 + latClamped/2.0));
                // Normalisieren auf 0..1 (Web Mercator range ist ca -PI bis PI)
                double v = 0.5 - (mercatorY / (2.0 * M_PI));

                // Safety Clamp
                v = clamp(v, 0.001, 0.999);

                // 4. Farbe holen
                QColor texel = sampleAtlas(u, v);

                // 5. Beleuchtung: Keine Sonne mehr, alles ist hell ("leuchtend")
                // Wir nutzen nur die Atmosphäre für den 3D-Look am Rand.
                QColor litColor = texel;

                // 6. Atmosphäre (Rim Light) für den "Space"-Look
                // Je mehr der Vektor zum Rand zeigt (nz geht gegen 0), desto mehr Atmosphäre.
                float viewDot = float(nz);
                float rim = std::pow(1.0f - viewDot, 4.0f) * 0.4f;
                
                QColor finalCol = addAtmosphere(litColor, rim);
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
    float rotationX = 0.0f;
    float rotationY = 0.0f;
    std::vector<QPoint> stars;

    QColor sampleAtlas(double u, double v) const {
        if (atlas.isNull()) return QColor(20,20,20);

        int w = atlas.width();
        int h = atlas.height();

        double fx = u * double(w);
        double fy = v * double(h); // KEIN 1.0-v hier, da Mercator-Formel oben das schon regelt (0.5 - ...)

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

        QColor cx0 = mixColor(c00, c10, tx);
        QColor cx1 = mixColor(c01, c11, tx);
        return mixColor(cx0, cx1, ty);
    }

    static QColor mixColor(const QColor& a, const QColor& b, double t) {
        return QColor(
            int(lerp<double>(a.red(),   b.red(),   t)),
            int(lerp<double>(a.green(), b.green(), t)),
            int(lerp<double>(a.blue(),  b.blue(),  t))
        );
    }

    QColor addAtmosphere(const QColor& base, float rim) const {
        // Helles Blau für Atmosphäre
        int r = clamp(int(base.red()   + rim * 100), 0, 255);
        int g = clamp(int(base.green() + rim * 140), 0, 255);
        int b = clamp(int(base.blue()  + rim * 200), 0, 255);
        return QColor(r,g,b);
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
        int count = (w*h) / 4000;
        QRandomGenerator rng(1234);
        for (int i=0;i<count;++i) stars.emplace_back(rng.bounded(w), rng.bounded(h));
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

// ----------------------------------------------------------------------------------------------
// GlobeWidget
// ----------------------------------------------------------------------------------------------

class GlobeWidget : public QWidget {
    Q_OBJECT
public:
    explicit GlobeWidget(QWidget* parent=nullptr)
        : QWidget(parent),
          cache(new TileCache(this)),
          composer(new AtlasComposer(cache, this))
    {
        setMouseTracking(true);
        setFocusPolicy(Qt::StrongFocus);
        connect(composer, &AtlasComposer::atlasUpdated, this, &GlobeWidget::onAtlasUpdated);

        renderer.resize(DEFAULT_VIEW_W, DEFAULT_VIEW_H);
        currentZoom = 2;
        composer->beginLevel(currentZoom);

        status = new QLabel(this);
        status->setStyleSheet("QLabel { color: white; background: rgba(0,0,0,0.5); padding: 4px; border-radius: 4px; font-family: monospace; }");
        updateStatus();
    }

protected:
    void resizeEvent(QResizeEvent*) override { 
        renderer.resize(width(), height());
        status->move(10,10);
        renderNow();
    }

    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.drawImage(0,0, renderer.frame());
    }

    void mousePressEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton) {
            dragging = true;
            lastPos = e->pos();
            setCursor(Qt::ClosedHandCursor);
        }
    }

    void mouseMoveEvent(QMouseEvent* e) override {
        if (dragging) {
            QPoint d = e->pos() - lastPos;
            lastPos = e->pos();
            rotationY += d.x() * 0.4f;
            rotationX += d.y() * 0.4f;
            rotationX = clamp(rotationX, -89.0f, 89.0f);
            renderNow();
        }
        updateStatus();
    }

    void mouseReleaseEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton) { dragging = false; setCursor(Qt::ArrowCursor); }
    }

    void wheelEvent(QWheelEvent* e) override {
        if (e->angleDelta().y() > 0) zoomIn(); else zoomOut();
    }

    void keyPressEvent(QKeyEvent* e) override {
        if (e->key() == Qt::Key_R) { rotationX = 0; rotationY = 0; renderNow(); }
        if (e->key() == Qt::Key_Plus) zoomIn();
        if (e->key() == Qt::Key_Minus) zoomOut();
        // Taste 'S' entfernt, da keine Sonne mehr simuliert wird.
        if (e->key() == Qt::Key_C) {
            QDir d(cache->appCacheRoot());
            d.removeRecursively();
            d.mkpath(".");
            composer->beginLevel(currentZoom);
        }
        updateStatus();
    }

private slots:
    void onAtlasUpdated(const QImage& atlas, int z, bool) {
        renderer.setAtlas(atlas, z);
        renderNow();
    }

private:
    TileCache* cache;
    AtlasComposer* composer;
    CPUGlobeRenderer renderer;
    QLabel* status;

    int currentZoom = 2;
    float rotationX = 20.0f;
    float rotationY = 0.0f;
    bool dragging = false;
    QPoint lastPos;

    void renderNow() {
        renderer.setRotation(rotationX, rotationY);
        renderer.renderFrame(true);
        update();
    }

    void zoomIn() {
        if (currentZoom < 5) {
            currentZoom++;
            composer->beginLevel(currentZoom);
            updateStatus();
        }
    }

    void zoomOut() {
        if (currentZoom > 0) {
            currentZoom--;
            composer->beginLevel(currentZoom);
            updateStatus();
        }
    }

    void updateStatus() {
        status->setText(QString("Zoom: %1 | Lat: %2 | Lon: %3")
                        .arg(currentZoom)
                        .arg(rotationX, 0, 'f', 1)
                        .arg(rotationY, 0, 'f', 1));
        status->adjustSize();
    }
};

// ----------------------------------------------------------------------------------------------
// MainWindow
// ----------------------------------------------------------------------------------------------

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow() {
        GlobeWidget* g = new GlobeWidget(this);
        setCentralWidget(g);
        setWindowTitle("Earth - Fully Lit & Ratio Corrected");
        resize(DEFAULT_VIEW_W, DEFAULT_VIEW_H);
    }
};

int main(int argc, char** argv) {
    QApplication a(argc, argv);
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
    MainWindow w;
    w.show();
    return a.exec();
}

#include "earth.moc"
