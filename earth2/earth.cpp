// earth.cpp
// Selbstständiges Modul: Projektion, Cache-I/O (Index + mmap + selektives Laden) und ein minimaler Qt-Viewer mit main()
// Kompiliert mit Qt5/Qt6 (QtCore, QtGui, QtWidgets). POSIX-APIs (mmap, fstat, open, close) werden verwendet.
// Hinweis: Dieses Beispiel lädt nur den Binär-Cache (.osmcache). Falls kein Cache vorhanden ist, zeigt es eine Fehlermeldung.
// Du kannst es als Ausgangspunkt verwenden und später libosmium-Fallback oder Integration in maps.cpp ergänzen.

#include <QApplication>
#include <QWidget>
#include <QPainter>
#include <QImage>
#include <QTransform>
#include <QFile>
#include <QDataStream>
#include <QFileInfo>
#include <QMessageBox>
#include <QVBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QTimer>
#include <QDebug>
#include <QPainterPath>
#include <QPointF>
#include <QRectF>
#include <QVector>
#include <QString>
#include <QHash>

#include <cmath>
#include <cstring>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>

// -------------------------------
// Datentypen
// -------------------------------
struct WayTag {
    bool highway = false;
    bool waterway = false;
    bool building = false;
    bool railway = false;
};

struct RenderGeom {
    QVector<QPointF> worldPts;
    QRectF worldBBox;
    WayTag tags;
    bool closed = false;
    bool isValid() const { return !worldPts.isEmpty() && worldBBox.isValid(); }
};

struct OsmData {
    QHash<qint64, QPointF> nodeWorld; // optional
    QRectF bboxLonLat;
    bool hasBbox() const { return bboxLonLat.isValid(); }
};

struct CacheIndexEntry {
    quint64 offset;
    quint32 pointCount;
    float minX, minY, maxX, maxY;
    uint32_t flags;
};

// -------------------------------
// Konstanten & Hilfsfunktionen
// -------------------------------
static constexpr double EarthRadius = 6378137.0;
static inline double deg2rad(double d) { return d * M_PI / 180.0; }

QPointF projectLonLat(double lonDeg, double latDeg) {
    double x = deg2rad(lonDeg) * EarthRadius;
    double latRad = deg2rad(latDeg);
    latRad = qBound(-deg2rad(85.05112878), latRad, deg2rad(85.05112878));
    double y = EarthRadius * std::log(std::tan(M_PI/4.0 + latRad/2.0));
    return QPointF(x, y);
}

bool file_stat(const QString& path, quint64& size_out, quint64& mtime_out) {
    struct stat st;
    if (stat(path.toLocal8Bit().constData(), &st) != 0) return false;
    size_out = static_cast<quint64>(st.st_size);
    mtime_out = static_cast<quint64>(st.st_mtime);
    return true;
}

// Tag-Bitflags
static const uint32_t TAG_HIGHWAY = 1u << 0;
static const uint32_t TAG_WATER   = 1u << 1;
static const uint32_t TAG_BUILD   = 1u << 2;
static const uint32_t TAG_RAIL    = 1u << 3;

// -------------------------------
// Cache: writeCacheWithIndex (optional, kann extern genutzt werden)
// -------------------------------
bool writeCacheWithIndex(const QString& cachePath, const QString& srcPbfPath,
                         const QVector<RenderGeom>& geoms, const OsmData& data, float quantScale = 10.0f)
{
    QFile f(cachePath);
    if (!f.open(QIODevice::WriteOnly)) {
        qWarning() << "writeCacheWithIndex: cannot open" << cachePath;
        return false;
    }
    QDataStream out(&f);
    out.setByteOrder(QDataStream::LittleEndian);

    // Header
    const char magic[8] = {'O','S','M','C','A','C','H','E'};
    out.writeRawData(magic, 8);
    out << (quint32)1; // version

    quint64 srcSize = 0, srcMtime = 0;
    file_stat(srcPbfPath, srcSize, srcMtime);
    out << (quint64)srcSize;
    out << (quint64)srcMtime;

    // bbox lon/lat
    out << (double)data.bboxLonLat.left();
    out << (double)data.bboxLonLat.top();
    out << (double)data.bboxLonLat.right();
    out << (double)data.bboxLonLat.bottom();

    out << (float)quantScale;
    out << (quint32)geoms.size();

    // Reserve index space
    quint32 geomCount = (quint32)geoms.size();
    qint64 indexStart = f.pos();
    quint64 indexBytes = (uint64_t)geomCount * (sizeof(quint64) + sizeof(quint32) + 4 * sizeof(float));
    QByteArray zeros(indexBytes, 0);
    out.writeRawData(zeros.constData(), zeros.size());

    QVector<quint64> offsets; offsets.reserve(geomCount);
    QVector<quint32> pointCounts; pointCounts.reserve(geomCount);

    // Geom blocks
    for (quint32 i=0;i<geomCount;++i) {
        offsets.push_back((quint64)f.pos());
        const RenderGeom& g = geoms[i];
        quint32 n = (quint32)g.worldPts.size();
        pointCounts.push_back(n);
        uint32_t flags = 0;
        if (g.tags.highway) flags |= TAG_HIGHWAY;
        if (g.tags.waterway) flags |= TAG_WATER;
        if (g.tags.building) flags |= TAG_BUILD;
        if (g.tags.railway) flags |= TAG_RAIL;
        out << (quint32)flags;
        out << (quint32)n;
        float minX = (float)g.worldBBox.left();
        float minY = (float)g.worldBBox.top();
        float maxX = (float)g.worldBBox.right();
        float maxY = (float)g.worldBBox.bottom();
        out << minX << minY << maxX << maxY;
        for (const QPointF& p : g.worldPts) {
            int32_t qx = int32_t(std::lround(p.x() * quantScale));
            int32_t qy = int32_t(std::lround(p.y() * quantScale));
            out << qx << qy;
        }
    }

    // Write index entries
    f.seek(indexStart);
    for (quint32 i=0;i<geomCount;++i) {
        out << (quint64)offsets[i];
        out << (quint32)pointCounts[i];
        const RenderGeom& g = geoms[i];
        float minX = (float)g.worldBBox.left();
        float minY = (float)g.worldBBox.top();
        float maxX = (float)g.worldBBox.right();
        float maxY = (float)g.worldBBox.bottom();
        out << minX << minY << maxX << maxY;
    }

    f.close();
    return true;
}

// -------------------------------
// readCacheIndex: Header + Index lesen (schnell)
// -------------------------------
bool readCacheIndex(const QString& cachePath, const QString& srcPbfPath,
                    QVector<CacheIndexEntry>& indexOut, OsmData& metaOut, float& quantScaleOut)
{
    QFile f(cachePath);
    if (!f.open(QIODevice::ReadOnly)) {
        qWarning() << "readCacheIndex: cannot open" << cachePath;
        return false;
    }
    QDataStream in(&f);
    in.setByteOrder(QDataStream::LittleEndian);

    char magic[8];
    if (in.readRawData(magic, 8) != 8) { f.close(); return false; }
    const char expected[8] = {'O','S','M','C','A','C','H','E'};
    if (std::memcmp(magic, expected, 8) != 0) { f.close(); return false; }

    quint32 version; in >> version;
    if (version != 1) { f.close(); return false; }

    quint64 srcSizeStored, srcMtimeStored;
    in >> srcSizeStored; in >> srcMtimeStored;

    quint64 srcSizeNow=0, srcMtimeNow=0;
    file_stat(srcPbfPath, srcSizeNow, srcMtimeNow);
    if (srcSizeNow != srcSizeStored || srcMtimeNow != srcMtimeStored) { f.close(); return false; }

    double minLon, minLat, maxLon, maxLat;
    in >> minLon >> minLat >> maxLon >> maxLat;
    metaOut.bboxLonLat = QRectF(minLon, minLat, maxLon - minLon, maxLat - minLat);

    float quantScale; in >> quantScale; quantScaleOut = quantScale;

    quint32 geomCount; in >> geomCount;
    indexOut.clear(); indexOut.reserve(geomCount);

    for (quint32 i=0;i<geomCount;++i) {
        CacheIndexEntry e;
        in >> e.offset;
        in >> e.pointCount;
        in >> e.minX >> e.minY >> e.maxX >> e.maxY;
        e.flags = 0;
        indexOut.push_back(e);
    }

    f.close();
    return true;
}

// -------------------------------
// loadGeomsByIndex: selektives Laden anhand Index
// -------------------------------
bool loadGeomsByIndex(const QString& cachePath, const QVector<CacheIndexEntry>& index,
                      const QVector<int>& geomIndicesToLoad, QVector<RenderGeom>& outGeoms, float quantScale)
{
    QFile f(cachePath);
    if (!f.open(QIODevice::ReadOnly)) {
        qWarning() << "loadGeomsByIndex: cannot open" << cachePath;
        return false;
    }
    QDataStream in(&f);
    in.setByteOrder(QDataStream::LittleEndian);

    // Prepare outGeoms with placeholders sized to index
    outGeoms.clear();
    outGeoms.resize(index.size());

    for (int idx : geomIndicesToLoad) {
        if (idx < 0 || idx >= index.size()) continue;
        const CacheIndexEntry& e = index[idx];
        if (!f.seek((qint64)e.offset)) continue;
        quint32 flags; in >> flags;
        quint32 n; in >> n;
        float minX, minY, maxX, maxY;
        in >> minX >> minY >> maxX >> maxY;
        RenderGeom rg;
        rg.tags.highway = (flags & TAG_HIGHWAY);
        rg.tags.waterway = (flags & TAG_WATER);
        rg.tags.building = (flags & TAG_BUILD);
        rg.tags.railway = (flags & TAG_RAIL);
        rg.closed = false;
        rg.worldBBox = QRectF(minX, minY, maxX - minX, maxY - minY);
        rg.worldPts.reserve(n);
        for (quint32 i=0;i<n;++i) {
            int32_t qx, qy; in >> qx >> qy;
            QPointF p(double(qx) / quantScale, double(qy) / quantScale);
            rg.worldPts.push_back(p);
        }
        outGeoms[idx] = std::move(rg);
    }

    f.close();
    return true;
}

// -------------------------------
// readCacheMmap: mmap-basierter Voll-Lader (Fallback / Full load)
// -------------------------------
bool readCacheMmap(const QString& cachePath, const QString& srcPbfPath,
                   QVector<RenderGeom>& geomsOut, OsmData& dataOut, float& quantScaleOut)
{
    int fd = open(cachePath.toLocal8Bit().constData(), O_RDONLY);
    if (fd < 0) {
        qWarning() << "readCacheMmap: open failed for" << cachePath;
        return false;
    }

    struct stat st;
    if (fstat(fd, &st) != 0) { close(fd); return false; }
    size_t fileSize = static_cast<size_t>(st.st_size);
    if (fileSize < 32) { close(fd); return false; }

    void* mapPtr = mmap(nullptr, fileSize, PROT_READ, MAP_PRIVATE, fd, 0);
    if (mapPtr == MAP_FAILED) { close(fd); return false; }

    const unsigned char* p = reinterpret_cast<const unsigned char*>(mapPtr);
    const unsigned char* end = p + fileSize;

    auto read_bytes = [&](void* dst, size_t n)->bool {
        if (p + n > end) return false;
        std::memcpy(dst, p, n);
        p += n;
        return true;
    };

    auto read_u32_le = [&](uint32_t& out)->bool {
        uint32_t v;
        if (!read_bytes(&v, sizeof(v))) return false;
        out = v;
        return true;
    };
    auto read_u64_le = [&](uint64_t& out)->bool {
        uint64_t v;
        if (!read_bytes(&v, sizeof(v))) return false;
        out = v;
        return true;
    };
    auto read_f32 = [&](float& out)->bool {
        float v;
        if (!read_bytes(&v, sizeof(v))) return false;
        out = v;
        return true;
    };
    auto read_f64 = [&](double& out)->bool {
        double v;
        if (!read_bytes(&v, sizeof(v))) return false;
        out = v;
        return true;
    };
    auto read_i32 = [&](int32_t& out)->bool {
        int32_t v;
        if (!read_bytes(&v, sizeof(v))) return false;
        out = v;
        return true;
    };

    // Magic
    char magic[8];
    if (!read_bytes(magic, 8)) { munmap(mapPtr, fileSize); close(fd); return false; }
    const char expected[8] = {'O','S','M','C','A','C','H','E'};
    if (std::memcmp(magic, expected, 8) != 0) { munmap(mapPtr, fileSize); close(fd); return false; }

    uint32_t version = 0;
    if (!read_u32_le(version)) { munmap(mapPtr, fileSize); close(fd); return false; }
    if (version != 1) { munmap(mapPtr, fileSize); close(fd); return false; }

    uint64_t srcSizeStored = 0, srcMtimeStored = 0;
    if (!read_u64_le(srcSizeStored) || !read_u64_le(srcMtimeStored)) { munmap(mapPtr, fileSize); close(fd); return false; }

    // Validate source file quickly
    struct stat stsrc;
    if (stat(srcPbfPath.toLocal8Bit().constData(), &stsrc) == 0) {
        quint64 srcSizeNow = static_cast<quint64>(stsrc.st_size);
        quint64 srcMtimeNow = static_cast<quint64>(stsrc.st_mtime);
        if (srcSizeNow != srcSizeStored || srcMtimeNow != srcMtimeStored) {
            munmap(mapPtr, fileSize);
            close(fd);
            return false;
        }
    }

    double minLon, minLat, maxLon, maxLat;
    if (!read_f64(minLon) || !read_f64(minLat) || !read_f64(maxLon) || !read_f64(maxLat)) { munmap(mapPtr, fileSize); close(fd); return false; }
    dataOut.bboxLonLat = QRectF(minLon, minLat, maxLon - minLon, maxLat - minLat);

    float quantScale = 0.0f;
    if (!read_f32(quantScale)) { munmap(mapPtr, fileSize); close(fd); return false; }
    quantScaleOut = quantScale;

    uint32_t geomCount = 0;
    if (!read_u32_le(geomCount)) { munmap(mapPtr, fileSize); close(fd); return false; }

    geomsOut.clear();
    geomsOut.reserve(geomCount);

    for (uint32_t i = 0; i < geomCount; ++i) {
        uint32_t flags = 0;
        if (!read_u32_le(flags)) { munmap(mapPtr, fileSize); close(fd); return false; }
        uint32_t n = 0;
        if (!read_u32_le(n)) { munmap(mapPtr, fileSize); close(fd); return false; }

        float minXf, minYf, maxXf, maxYf;
        if (!read_f32(minXf) || !read_f32(minYf) || !read_f32(maxXf) || !read_f32(maxYf)) { munmap(mapPtr, fileSize); close(fd); return false; }

        RenderGeom rg;
        rg.worldPts.reserve(n);
        rg.worldBBox = QRectF(minXf, minYf, maxXf - minXf, maxYf - minYf);
        rg.tags.highway = (flags & TAG_HIGHWAY);
        rg.tags.waterway = (flags & TAG_WATER);
        rg.tags.building = (flags & TAG_BUILD);
        rg.tags.railway = (flags & TAG_RAIL);
        rg.closed = false;

        for (uint32_t j = 0; j < n; ++j) {
            int32_t qx = 0, qy = 0;
            if (!read_i32(qx) || !read_i32(qy)) { munmap(mapPtr, fileSize); close(fd); return false; }
            QPointF p( double(qx) / quantScale, double(qy) / quantScale );
            rg.worldPts.push_back(p);
        }
        geomsOut.push_back(std::move(rg));
    }

    munmap(mapPtr, fileSize);
    close(fd);
    return true;
}

// -------------------------------
// Minimaler Qt-Viewer (nutzt geladene RenderGeom)
// -------------------------------
class SimpleMapWidget : public QWidget {
    Q_OBJECT
public:
    explicit SimpleMapWidget(QWidget* parent = nullptr) : QWidget(parent) {
        setMinimumSize(800, 600);
    }

    void setGeoms(const QVector<RenderGeom>& geoms, const QRectF& worldBBox) {
        m_geoms = geoms;
        m_worldBBox = worldBBox;
        fitToView();
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.fillRect(rect(), QColor(240,240,240));

        if (m_geoms.isEmpty()) {
            p.setPen(Qt::black);
            p.drawText(rect(), Qt::AlignCenter, "Keine Geometrien geladen");
            return;
        }

        p.setRenderHint(QPainter::Antialiasing, true);

        // Draw polygons/fills first (buildings/water)
        for (const auto& g : m_geoms) {
            if (!g.isValid()) continue;
            if (!g.tags.building && !g.tags.waterway) continue;
            QPainterPath path;
            path.moveTo(worldToScreen(g.worldPts[0]));
            for (int i=1;i<g.worldPts.size();++i) path.lineTo(worldToScreen(g.worldPts[i]));
            p.setPen(Qt::NoPen);
            p.setBrush(g.tags.waterway ? QColor(180,205,255) : QColor(200,200,200));
            p.drawPath(path);
        }

        // Draw lines
        for (const auto& g : m_geoms) {
            if (!g.isValid()) continue;
            if (g.worldPts.size() < 2) continue;
            QPen pen(g.tags.highway ? QColor(255,160,0) : QColor(120,120,120));
            pen.setWidth(g.tags.highway ? 3 : 1);
            pen.setCosmetic(true);
            p.setPen(pen);
            for (int i=1;i<g.worldPts.size();++i) {
                p.drawLine(worldToScreen(g.worldPts[i-1]), worldToScreen(g.worldPts[i]));
            }
        }
    }

    void resizeEvent(QResizeEvent*) override { fitToView(); }

private:
    QPointF worldToScreen(const QPointF& w) const {
        return QPointF((w.x() - m_worldBBox.left()) * m_scale + m_offset.x(),
                       (w.y() - m_worldBBox.top())  * m_scale + m_offset.y());
    }

    void fitToView() {
        if (!m_worldBBox.isValid()) return;
        double w = m_worldBBox.width(), h = m_worldBBox.height();
        if (w <= 0 || h <= 0) return;
        double sx = width() / w;
        double sy = height() / h;
        m_scale = qMin(sx, sy) * 0.95; // margin
        m_offset = QPointF((width() - w * m_scale) * 0.5 - m_worldBBox.left() * m_scale,
                           (height() - h * m_scale) * 0.5 - m_worldBBox.top() * m_scale);
    }

    QVector<RenderGeom> m_geoms;
    QRectF m_worldBBox;
    double m_scale = 1.0;
    QPointF m_offset = QPointF(0,0);
};

// -------------------------------
// main: cache-index-first startup, selective load, minimal viewer
// -------------------------------
int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    if (argc < 2) {
        QMessageBox::information(nullptr, "OSM Cache Viewer", "Verwendung:\n  earth <pfad/zur/datei.osm.pbf>.osmcache");
        return 0;
    }

    QString srcPbfPath = QString::fromLocal8Bit(argv[1]);
    QFileInfo fi(srcPbfPath);
    if (!fi.exists()) {
        QMessageBox::critical(nullptr, "Fehler", "Datei nicht gefunden:\n" + srcPbfPath);
        return 1;
    }

    QString cachePath = srcPbfPath + ".osmcache";
    float quantScale = 10.0f;

    SimpleMapWidget view;
    view.setWindowTitle("Earth Cache Viewer - " + fi.fileName());
    view.show();

    // Try index-based cache load
    QVector<CacheIndexEntry> index;
    OsmData meta;
    QVector<RenderGeom> geomsLoaded;

    if (QFile::exists(cachePath) && readCacheIndex(cachePath, srcPbfPath, index, meta, quantScale)) {
        // Build a simple world bbox from meta and load visible geoms (here: load first N as demo)
        QRectF worldBBox = meta.bboxLonLat.isValid() ? meta.bboxLonLat : QRectF(-180,-90,360,180);
        // For demo: load first 500 geoms (or all if fewer)
        QVector<int> toLoad;
        int limit = qMin<int>(500, index.size());
        for (int i=0;i<limit;++i) toLoad.push_back(i);

        if (!loadGeomsByIndex(cachePath, index, toLoad, geomsLoaded, quantScale)) {
            // fallback to full mmap read
            QVector<RenderGeom> full;
            if (readCacheMmap(cachePath, srcPbfPath, full, meta, quantScale)) {
                geomsLoaded = std::move(full);
                worldBBox = meta.bboxLonLat;
            } else {
                QMessageBox::critical(nullptr, "Cache Fehler", "Cache konnte nicht gelesen werden.");
                return 1;
            }
        }

        // Compact loaded geoms (remove empty placeholders)
        QVector<RenderGeom> compact;
        for (const auto& g : geomsLoaded) if (g.isValid()) compact.push_back(g);
        view.setGeoms(compact, QRectF(projectLonLat(worldBBox.left(), worldBBox.top()),
                                      projectLonLat(worldBBox.right(), worldBBox.bottom())));
    } else {
        QMessageBox::information(nullptr, "Kein Cache", "Kein gültiger .osmcache gefunden.\nBitte erstelle den Cache mit dem vollständigen Parser.");
        return 0;
    }

    return app.exec();
}

#include "earth.moc"

