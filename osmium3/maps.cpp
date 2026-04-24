
// earth.cpp
// Qt + libosmium viewer with index-cache, mmap, selective load and libosmium fallback
// Amalgamated, self-contained implementation without Q_OBJECT / moc usage
// Build: Qt5/6 (Core Gui Widgets Concurrent) + libosmium + protozero + zlib + expat
// Adjust your .pro / CMake to link the required libraries.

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
#include <QThread>
#include <QElapsedTimer>
#include <QDebug>
#include <QtConcurrent>
#include <QPainterPath>
#include <QPointF>
#include <QRectF>
#include <QVector>
#include <QString>
#include <QHash>
#include <QSet>

#include <functional>
#include <thread>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>

// libosmium
#include <osmium/io/any_input.hpp>
#include <osmium/handler.hpp>
#include <osmium/visitor.hpp>
#include <osmium/osm/node.hpp>
#include <osmium/osm/way.hpp>
#include <osmium/index/map/flex_mem.hpp>
#include <osmium/handler/node_locations_for_ways.hpp>
#include <osmium/osm/box.hpp>

// -------------------------------
// Datentypen
// -------------------------------
struct WayTag {
    bool highway = false;
    QString highwayKind;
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

struct OsmWayLite {
    osmium::object_id_type id = 0;
    QVector<osmium::object_id_type> nodeRefs;
    WayTag tags;
    QRectF bboxLonLat;
    bool isClosed() const { return nodeRefs.size() >= 3 && nodeRefs.front() == nodeRefs.back(); }
};

struct OsmData {
    QHash<osmium::object_id_type, QPointF> nodeWorld;
    QVector<OsmWayLite> ways;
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

static QPointF projectLonLat(double lonDeg, double latDeg) {
    double x = deg2rad(lonDeg) * EarthRadius;
    double latRad = deg2rad(latDeg);
    latRad = qBound(-deg2rad(85.05112878), latRad, deg2rad(85.05112878));
    double y = EarthRadius * std::log(std::tan(M_PI/4.0 + latRad/2.0));
    return QPointF(x, y);
}

static bool file_stat(const QString& path, quint64& size_out, quint64& mtime_out) {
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
// Cache I/O: writeCacheWithIndex, readCacheIndex, loadGeomsByIndex, readCacheMmap
// -------------------------------
static bool writeCacheWithIndex(const QString& cachePath, const QString& srcPbfPath,
                                const QVector<RenderGeom>& geoms, const OsmData& data, float quantScale = 10.0f)
{
    QFile f(cachePath);
    if (!f.open(QIODevice::WriteOnly)) { qWarning() << "writeCache: cannot open" << cachePath; return false; }
    QDataStream out(&f); out.setByteOrder(QDataStream::LittleEndian);

    const char magic[8] = {'O','S','M','C','A','C','H','E'};
    out.writeRawData(magic, 8);
    out << (quint32)1;

    quint64 srcSize=0, srcMtime=0; file_stat(srcPbfPath, srcSize, srcMtime);
    out << (quint64)srcSize; out << (quint64)srcMtime;

    out << (double)data.bboxLonLat.left();
    out << (double)data.bboxLonLat.top();
    out << (double)data.bboxLonLat.right();
    out << (double)data.bboxLonLat.bottom();

    out << (float)quantScale;
    out << (quint32)geoms.size();

    quint32 geomCount = (quint32)geoms.size();
    qint64 indexStart = f.pos();
    quint64 indexBytes = (uint64_t)geomCount * (sizeof(quint64) + sizeof(quint32) + 4 * sizeof(float));
    QByteArray zeros(indexBytes, 0);
    out.writeRawData(zeros.constData(), zeros.size());

    QVector<quint64> offsets; offsets.reserve(geomCount);
    QVector<quint32> pointCounts; pointCounts.reserve(geomCount);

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

static bool readCacheIndex(const QString& cachePath, const QString& srcPbfPath,
                           QVector<CacheIndexEntry>& indexOut, OsmData& metaOut, float& quantScaleOut)
{
    QFile f(cachePath);
    if (!f.open(QIODevice::ReadOnly)) { qWarning() << "readCacheIndex: cannot open" << cachePath; return false; }
    QDataStream in(&f); in.setByteOrder(QDataStream::LittleEndian);

    char magic[8];
    if (in.readRawData(magic, 8) != 8) { f.close(); return false; }
    const char expected[8] = {'O','S','M','C','A','C','H','E'};
    if (std::memcmp(magic, expected, 8) != 0) { f.close(); return false; }

    quint32 version; in >> version; if (version != 1) { f.close(); return false; }

    quint64 srcSizeStored, srcMtimeStored; in >> srcSizeStored; in >> srcMtimeStored;
    quint64 srcSizeNow=0, srcMtimeNow=0; file_stat(srcPbfPath, srcSizeNow, srcMtimeNow);
    if (srcSizeNow != srcSizeStored || srcMtimeNow != srcMtimeStored) { f.close(); return false; }

    double minLon, minLat, maxLon, maxLat; in >> minLon >> minLat >> maxLon >> maxLat;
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

static bool loadGeomsByIndex(const QString& cachePath, const QVector<CacheIndexEntry>& index,
                             const QVector<int>& geomIndicesToLoad, QVector<RenderGeom>& outGeoms, float quantScale)
{
    QFile f(cachePath);
    if (!f.open(QIODevice::ReadOnly)) { qWarning() << "loadGeomsByIndex: cannot open" << cachePath; return false; }
    QDataStream in(&f); in.setByteOrder(QDataStream::LittleEndian);

    outGeoms.clear();
    outGeoms.resize(index.size());

    for (int idx : geomIndicesToLoad) {
        if (idx < 0 || idx >= index.size()) continue;
        const CacheIndexEntry& e = index[idx];
        if (!f.seek((qint64)e.offset)) continue;
        quint32 flags; in >> flags;
        quint32 n; in >> n;
        float minX, minY, maxX, maxY; in >> minX >> minY >> maxX >> maxY;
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

static bool readCacheMmap(const QString& cachePath, const QString& srcPbfPath,
                          QVector<RenderGeom>& geomsOut, OsmData& dataOut, float& quantScaleOut)
{
    int fd = open(cachePath.toLocal8Bit().constData(), O_RDONLY);
    if (fd < 0) { qWarning() << "readCacheMmap: open failed"; return false; }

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

    auto read_u32_le = [&](uint32_t& out)->bool { uint32_t v; if (!read_bytes(&v, sizeof(v))) return false; out = v; return true; };
    auto read_u64_le = [&](uint64_t& out)->bool { uint64_t v; if (!read_bytes(&v, sizeof(v))) return false; out = v; return true; };
    auto read_f32 = [&](float& out)->bool { float v; if (!read_bytes(&v, sizeof(v))) return false; out = v; return true; };
    auto read_f64 = [&](double& out)->bool { double v; if (!read_bytes(&v, sizeof(v))) return false; out = v; return true; };
    auto read_i32 = [&](int32_t& out)->bool { int32_t v; if (!read_bytes(&v, sizeof(v))) return false; out = v; return true; };

    char magic[8];
    if (!read_bytes(magic, 8)) { munmap(mapPtr, fileSize); close(fd); return false; }
    const char expected[8] = {'O','S','M','C','A','C','H','E'};
    if (std::memcmp(magic, expected, 8) != 0) { munmap(mapPtr, fileSize); close(fd); return false; }

    uint32_t version = 0; if (!read_u32_le(version)) { munmap(mapPtr, fileSize); close(fd); return false; }
    if (version != 1) { munmap(mapPtr, fileSize); close(fd); return false; }

    uint64_t srcSizeStored = 0, srcMtimeStored = 0;
    if (!read_u64_le(srcSizeStored) || !read_u64_le(srcMtimeStored)) { munmap(mapPtr, fileSize); close(fd); return false; }

    struct stat stsrc;
    if (stat(srcPbfPath.toLocal8Bit().constData(), &stsrc) == 0) {
        quint64 srcSizeNow = static_cast<quint64>(stsrc.st_size);
        quint64 srcMtimeNow = static_cast<quint64>(stsrc.st_mtime);
        if (srcSizeNow != srcSizeStored || srcMtimeNow != srcMtimeStored) { munmap(mapPtr, fileSize); close(fd); return false; }
    }

    double minLon, minLat, maxLon, maxLat;
    if (!read_f64(minLon) || !read_f64(minLat) || !read_f64(maxLon) || !read_f64(maxLat)) { munmap(mapPtr, fileSize); close(fd); return false; }
    dataOut.bboxLonLat = QRectF(minLon, minLat, maxLon - minLon, maxLat - minLat);

    float quantScale = 0.0f; if (!read_f32(quantScale)) { munmap(mapPtr, fileSize); close(fd); return false; }
    quantScaleOut = quantScale;

    uint32_t geomCount = 0; if (!read_u32_le(geomCount)) { munmap(mapPtr, fileSize); close(fd); return false; }

    geomsOut.clear(); geomsOut.reserve(geomCount);

    for (uint32_t i = 0; i < geomCount; ++i) {
        uint32_t flags = 0; if (!read_u32_le(flags)) { munmap(mapPtr, fileSize); close(fd); return false; }
        uint32_t n = 0; if (!read_u32_le(n)) { munmap(mapPtr, fileSize); close(fd); return false; }
        float minXf, minYf, maxXf, maxYf;
        if (!read_f32(minXf) || !read_f32(minYf) || !read_f32(maxXf) || !read_f32(maxYf)) { munmap(mapPtr, fileSize); close(fd); return false; }
        RenderGeom rg; rg.worldPts.reserve(n);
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
// GridIndex (Uniform grid) for fast spatial queries
// -------------------------------
struct GridIndex {
    QRectF worldBBox;
    int cols = 512;
    int rows = 512;
    double cellW = 0;
    double cellH = 0;
    QVector<QVector<int>> cells;

    void initFromWorldBBox(const QRectF& wb) {
        worldBBox = wb;
        if (worldBBox.width() <= 0 || worldBBox.height() <= 0) {
            cols = rows = 1;
            cellW = cellH = 1.0;
            cells.resize(1);
            return;
        }
        cellW = worldBBox.width() / cols;
        cellH = worldBBox.height() / rows;
        cells.clear();
        cells.resize(rows*cols);
    }

    void insertBBox(const QRectF& b, int idx) {
        if (!b.isValid()) return;
        int c0 = qBound(0, int((b.left()  - worldBBox.left()) / cellW), cols-1);
        int c1 = qBound(0, int((b.right() - worldBBox.left()) / cellW), cols-1);
        int r0 = qBound(0, int((b.top()   - worldBBox.top())  / cellH), rows-1);
        int r1 = qBound(0, int((b.bottom()- worldBBox.top())  / cellH), rows-1);
        for (int r=r0; r<=r1; ++r) for (int c=c0; c<=c1; ++c) cells[r*cols + c].push_back(idx);
    }

    void query(const QRectF& viewWorld, QVector<int>& outIndices) const {
        outIndices.clear();
        if (!viewWorld.isValid()) return;
        int c0 = qBound(0, int((viewWorld.left()  - worldBBox.left()) / cellW), cols-1);
        int c1 = qBound(0, int((viewWorld.right() - worldBBox.left()) / cellW), cols-1);
        int r0 = qBound(0, int((viewWorld.top()   - worldBBox.top())  / cellH), rows-1);
        int r1 = qBound(0, int((viewWorld.bottom()- worldBBox.top())  / cellH), rows-1);
        QSet<int> uniq;
        for (int r=r0; r<=r1; ++r) for (int c=c0; c<=c1; ++c) for (int wi : cells[r*cols + c]) uniq.insert(wi);
        outIndices = uniq.values().toVector();
    }
};

// -------------------------------
// libosmium parsing (fallback) with progress callbacks (non-moc, thread-based)
// -------------------------------
struct ParseProgressSink {
    std::function<void(const QString&)> status;
    std::function<void(quint64, quint64)> counters;
    std::function<void(const QRectF&, const QVector<QPair<QPointF,QPointF>>&)> preview;
};

class WayCollectorHandler : public osmium::handler::Handler {
public:
    QVector<OsmWayLite> ways;
    QRectF bboxLonLat;
    void setBoundsFromHeader(const osmium::io::Header& header) {
        const osmium::Box b = header.box();
        if (b.valid()) {
            bboxLonLat = QRectF(b.bottom_left().lon(), b.bottom_left().lat(),
                                b.top_right().lon() - b.bottom_left().lon(),
                                b.top_right().lat() - b.bottom_left().lat());
        }
    }
    void way(const osmium::Way& w) {
        WayTag tags;
        const char* highway = w.tags().get_value_by_key("highway");
        const char* waterway = w.tags().get_value_by_key("waterway");
        const char* building = w.tags().get_value_by_key("building");
        const char* railway  = w.tags().get_value_by_key("railway");
        if (highway) { tags.highway = true; tags.highwayKind = QString::fromUtf8(highway); }
        if (waterway) tags.waterway = true;
        if (building) tags.building = true;
        if (railway && strcmp(railway, "rail")==0) tags.railway = true;

        OsmWayLite wl;
        wl.id = w.id();
        wl.tags = tags;
        wl.nodeRefs.reserve(w.nodes().size());

        double minLon=180.0, minLat=90.0, maxLon=-180.0, maxLat=-90.0;
        for (const auto& nd : w.nodes()) {
            wl.nodeRefs.push_back(nd.ref());
            if (nd.location().valid()) {
                double lon = nd.location().lon();
                double lat = nd.location().lat();
                minLon = std::min(minLon, lon); maxLon = std::max(maxLon, lon);
                minLat = std::min(minLat, lat); maxLat = std::max(maxLat, lat);
            }
        }
        if (minLon <= maxLon && minLat <= maxLat)
            wl.bboxLonLat = QRectF(minLon, minLat, maxLon - minLon, maxLat - minLat);

        ways.push_back(std::move(wl));
    }
};

static bool parsePbf(const QString& path, OsmData& out, QString* errText, ParseProgressSink* sink) {
    try {
        if (sink && sink->status) sink->status("Öffne PBF und scanne Ways …");
        osmium::io::File infile(path.toStdString());
        osmium::io::Reader reader(infile, osmium::osm_entity_bits::way | osmium::osm_entity_bits::node);

        WayCollectorHandler collector;
        collector.setBoundsFromHeader(reader.header());

        using index_type = osmium::index::map::FlexMem<osmium::unsigned_object_id_type, osmium::Location>;
        using location_handler_type = osmium::handler::NodeLocationsForWays<index_type>;
        index_type index;
        location_handler_type loc_handler(index);
        loc_handler.ignore_errors();

        quint64 waysCount = 0;
        QVector<QPair<QPointF,QPointF>> previewSamples;
        const int previewTarget = 200;

        class CountingHandler : public osmium::handler::Handler {
        public:
            CountingHandler(WayCollectorHandler& base, quint64& cnt, ParseProgressSink* s, QVector<QPair<QPointF,QPointF>>& samples)
                : m_base(base), m_cnt(cnt), m_sink(s), m_samples(samples) {}
            void way(const osmium::Way& w) {
                m_base.way(w);
                ++m_cnt;
                if (m_samples.size() < 200) {
                    const auto& nodes = w.nodes();
                    if (!nodes.empty()) {
                        const auto& first = nodes.front();
                        const auto& last = nodes.back();
                        if (first.location().valid() && last.location().valid()) {
                            QPointF a = projectLonLat(first.location().lon(), first.location().lat());
                            QPointF b = projectLonLat(last.location().lon(), last.location().lat());
                            m_samples.push_back(qMakePair(a,b));
                            if (m_sink && m_sink->status && (m_cnt % 5000 == 0)) {
                                m_sink->status(QString("Preview sammelt Beispiele… Ways: %1").arg(m_cnt));
                            }
                        }
                    }
                }
                if (m_cnt % 50000 == 0 && m_sink && m_sink->counters) m_sink->counters(m_cnt, 0);
            }
        private:
            WayCollectorHandler& m_base;
            quint64& m_cnt;
            ParseProgressSink* m_sink;
            QVector<QPair<QPointF,QPointF>>& m_samples;
        } counting(collector, waysCount, sink, previewSamples);

        if (sink && sink->status) sink->status("Scanne Ways (schnelle Phase) …");
        osmium::apply(reader, loc_handler, counting);
        reader.close();

        out.ways = collector.ways;
        if (collector.bboxLonLat.isValid()) out.bboxLonLat = collector.bboxLonLat;
        if (sink && sink->counters) sink->counters(waysCount, 0);
        if (sink && sink->status) sink->status("Preview erzeugen …");
        if (!previewSamples.isEmpty() && sink && sink->preview) sink->preview(out.bboxLonLat, previewSamples);

        if (sink && sink->status) sink->status("Bestimme benötigte Knoten und cache Positionen …");
        QSet<osmium::object_id_type> needed;
        needed.reserve(out.ways.size() * 4);
        for (const auto& w : out.ways) for (auto ref : w.nodeRefs) needed.insert(ref);

        osmium::io::Reader node_reader(infile, osmium::osm_entity_bits::node);
        quint64 nodesCached = 0;
        while (osmium::memory::Buffer buffer = node_reader.read()) {
            for (const osmium::OSMEntity& entity : buffer) {
                if (entity.type() == osmium::item_type::node) {
                    const osmium::Node& n = static_cast<const osmium::Node&>(entity);
                    if (!needed.contains(n.id())) continue;
                    if (!n.location().valid()) continue;
                    out.nodeWorld.insert(n.id(), projectLonLat(n.location().lon(), n.location().lat()));
                    ++nodesCached;
                    if (nodesCached % 100000 == 0 && sink && sink->counters) sink->counters(waysCount, nodesCached);
                }
            }
        }
        node_reader.close();
        if (sink && sink->counters) sink->counters(waysCount, nodesCached);
        if (sink && sink->status) sink->status("Parsing abgeschlossen.");
        return true;
    } catch (const std::exception& ex) {
        if (errText) *errText = QString("PBF-Fehler: %1").arg(ex.what());
        return false;
    }
}

// -------------------------------
// Flatten: build RenderGeom from OsmData
// -------------------------------
static void buildFlattened(const OsmData& data, QVector<RenderGeom>& geoms, GridIndex& grid) {
    geoms.resize(data.ways.size());
    QPointF pMin = projectLonLat(data.bboxLonLat.left(), data.bboxLonLat.top());
    QPointF pMax = projectLonLat(data.bboxLonLat.right(), data.bboxLonLat.bottom());
    QRectF worldBBox(std::min(pMin.x(), pMax.x()), std::min(pMin.y(), pMax.y()),
                     std::abs(pMax.x()-pMin.x()), std::abs(pMax.y()-pMin.y()));
    grid.initFromWorldBBox(worldBBox);

    for (int wi=0; wi<data.ways.size(); ++wi) {
        const auto& w = data.ways[wi];
        RenderGeom rg;
        rg.tags = w.tags;
        rg.closed = w.isClosed();
        rg.worldPts.reserve(w.nodeRefs.size());

        double minX=std::numeric_limits<double>::infinity();
        double minY=minX, maxX=-minX, maxY=-minX;

        for (auto nid : w.nodeRefs) {
            auto it = data.nodeWorld.find(nid);
            if (it == data.nodeWorld.end()) continue;
            const QPointF& world = it.value();
            rg.worldPts.push_back(world);
            minX = std::min(minX, world.x()); maxX = std::max(maxX, world.x());
            minY = std::min(minY, world.y()); maxY = std::max(maxY, world.y());
        }
        if (minX <= maxX && minY <= maxY)
            rg.worldBBox = QRectF(minX, minY, maxX-minX, maxY-minY);

        geoms[wi] = std::move(rg);
        if (geoms[wi].isValid()) grid.insertBBox(geoms[wi].worldBBox, wi);
    }
}

// -------------------------------
// Simple MapWidget (uses RenderGeom vector)
// -------------------------------
class MapWidget : public QWidget {
public:
    explicit MapWidget(QWidget* parent=nullptr) : QWidget(parent) { setMinimumSize(800,600); }

    void setPreview(const QRectF& bboxLonLat, const QVector<QPair<QPointF,QPointF>>& samples) {
        m_previewBbox = bboxLonLat;
        m_previewLines = samples;
        if (m_previewBbox.isValid()) {
            QPointF pMin = projectLonLat(m_previewBbox.left(), m_previewBbox.top());
            QPointF pMax = projectLonLat(m_previewBbox.right(), m_previewBbox.bottom());
            double minX = std::min(pMin.x(), pMax.x()), maxX = std::max(pMin.x(), pMax.x());
            double minY = std::min(pMin.y(), pMax.y()), maxY = std::max(pMin.y(), pMax.y());
            m_worldBBox = QRectF(minX, minY, maxX-minX, maxY-minY);
            fitToView();
        }
        update();
    }

    void setData(const QVector<RenderGeom>& geoms, const QRectF& worldBBox) {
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
            if (m_previewBbox.isValid()) {
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(230,230,230));
                QRectF r(worldToScreen(projectLonLat(m_previewBbox.left(), m_previewBbox.top())),
                         worldToScreen(projectLonLat(m_previewBbox.right(), m_previewBbox.bottom())));
                p.drawRect(r.normalized());
            }
            p.setPen(QPen(QColor(180,0,0), 2));
            for (const auto& pr : m_previewLines) p.drawLine(worldToScreen(pr.first), worldToScreen(pr.second));
            return;
        }

        p.setRenderHint(QPainter::Antialiasing, true);
        for (const auto& g : m_geoms) {
            if (!g.isValid() || !g.closed) continue;
            if (!g.tags.building && !g.tags.waterway) continue;
            QPainterPath path;
            path.moveTo(worldToScreen(g.worldPts[0]));
            for (int i=1;i<g.worldPts.size();++i) path.lineTo(worldToScreen(g.worldPts[i]));
            p.setPen(Qt::NoPen);
            p.setBrush(g.tags.waterway ? QColor(180,205,255) : QColor(200,200,200));
            p.drawPath(path);
        }
        for (const auto& g : m_geoms) {
            if (!g.isValid() || g.worldPts.size() < 2) continue;
            QPen pen(g.tags.highway ? QColor(255,160,0) : QColor(120,120,120));
            pen.setWidth(g.tags.highway ? 3 : 1);
            pen.setCosmetic(true);
            p.setPen(pen);
            for (int i=1;i<g.worldPts.size();++i) p.drawLine(worldToScreen(g.worldPts[i-1]), worldToScreen(g.worldPts[i]));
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
        double sx = width() / w, sy = height() / h;
        m_scale = qMin(sx, sy) * 0.95;
        m_offset = QPointF((width() - w * m_scale) * 0.5 - m_worldBBox.left() * m_scale,
                           (height() - h * m_scale) * 0.5 - m_worldBBox.top() * m_scale);
    }

    QVector<RenderGeom> m_geoms;
    QRectF m_worldBBox;
    QRectF m_previewBbox;
    QVector<QPair<QPointF,QPointF>> m_previewLines;
    double m_scale = 1.0;
    QPointF m_offset = QPointF(0,0);
};

// -------------------------------
// main: cache-index-first, selective load, libosmium fallback, async cache write
// -------------------------------
int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    if (argc < 2) {
        QMessageBox::information(nullptr, "OSM Viewer", "Verwendung:\n  earth <pfad/zur/datei.osm.pbf>");
        return 0;
    }
    QString path = QString::fromLocal8Bit(argv[1]);
    QFileInfo fi(path);
    if (!fi.exists()) { QMessageBox::critical(nullptr, "Fehler", "Datei nicht gefunden:\n" + path); return 1; }

    QString cachePath = path + ".osmcache";
    float quantScale = 10.0f;

    MapWidget:; // no-op to avoid unused warnings in some toolchains

    MapWidget* viewWidget = new MapWidget();
    QWidget window;
    QVBoxLayout* layout = new QVBoxLayout(&window);
    layout->addWidget(viewWidget);
    window.setWindowTitle("OSM Viewer - " + fi.fileName());
    window.resize(1200, 800);
    window.show();
    app.processEvents();

    QVector<CacheIndexEntry> index;
    OsmData meta;
    QVector<RenderGeom> geomsPartial;
    GridIndex grid;
    bool usedCacheIndex = false;

    if (QFile::exists(cachePath) && readCacheIndex(cachePath, path, index, meta, quantScale)) {
        QPointF pMin = projectLonLat(meta.bboxLonLat.left(), meta.bboxLonLat.top());
        QPointF pMax = projectLonLat(meta.bboxLonLat.right(), meta.bboxLonLat.bottom());
        QRectF worldBBox(std::min(pMin.x(), pMax.x()), std::min(pMin.y(), pMax.y()),
                         std::abs(pMax.x()-pMin.x()), std::abs(pMax.y()-pMin.y()));
        grid.initFromWorldBBox(worldBBox);
        for (int i=0;i<index.size();++i) {
            QRectF wb(index[i].minX, index[i].minY, index[i].maxX - index[i].minX, index[i].maxY - index[i].minY);
            grid.insertBBox(wb, i);
        }

        double minX = worldBBox.left(), maxX = worldBBox.right(), minY = worldBBox.top(), maxY = worldBBox.bottom();
        double cx = (minX + maxX) * 0.5, cy = (minY + maxY) * 0.5;
        double worldW = worldBBox.width(), worldH = worldBBox.height();
        const double margin = 40.0;
        double sx = (viewWidget->width() - 2*margin) / worldW;
        double sy = (viewWidget->height() - 2*margin) / worldH;
        double scale = qMax(1e-6, qMin(sx, sy));
        QTransform w2s = QTransform::fromTranslate((viewWidget->width()/2.0) - cx*scale, (viewWidget->height()/2.0) - cy*scale) * QTransform::fromScale(scale, scale);
        QTransform s2w = w2s.inverted();
        QPointF tl = s2w.map(QPointF(0,0));
        QPointF br = s2w.map(QPointF(viewWidget->width(), viewWidget->height()));
        QRectF viewWorld(std::min(tl.x(), br.x()), std::min(tl.y(), br.y()), std::abs(br.x()-tl.x()), std::abs(br.y()-tl.y()));

        QVector<int> visible;
        grid.query(viewWorld, visible);

        if (!visible.isEmpty()) {
            if (!loadGeomsByIndex(cachePath, index, visible, geomsPartial, quantScale)) {
                QVector<RenderGeom> full;
                if (readCacheMmap(cachePath, path, full, meta, quantScale)) {
                    geomsPartial = std::move(full);
                } else {
                    QFile::remove(cachePath);
                    index.clear();
                }
            } else {
                QVector<RenderGeom> compact;
                compact.reserve(visible.size());
                for (int idx : visible) if (idx >= 0 && idx < geomsPartial.size()) {
                    if (geomsPartial[idx].isValid()) compact.push_back(std::move(geomsPartial[idx]));
                }
                geomsPartial = std::move(compact);
            }
        }

        viewWidget->setData(geomsPartial, QRectF(projectLonLat(meta.bboxLonLat.left(), meta.bboxLonLat.top()),
                                                projectLonLat(meta.bboxLonLat.right(), meta.bboxLonLat.bottom())));
        usedCacheIndex = true;
    }

    if (!usedCacheIndex) {
        QDialog progressDlg;
        progressDlg.setWindowTitle("Lade OSM PBF …");
        QVBoxLayout* v = new QVBoxLayout(&progressDlg);
        QLabel* status = new QLabel("Initialisiere …", &progressDlg);
        QProgressBar* bar = new QProgressBar(&progressDlg);
        bar->setRange(0,0);
        QLabel* counters = new QLabel("Ways: 0 | Nodes: 0", &progressDlg);
        v->addWidget(status); v->addWidget(bar); v->addWidget(counters);
        progressDlg.show();
        app.processEvents();

        ParseProgressSink sink;
        sink.status = [&](const QString& s){ QMetaObject::invokeMethod(status, "setText", Qt::QueuedConnection, Q_ARG(QString, s)); };
        sink.counters = [&](quint64 w, quint64 n){ QMetaObject::invokeMethod(counters, "setText", Qt::QueuedConnection, Q_ARG(QString, QString("Ways: %1 | Nodes: %2").arg(w).arg(n))); };
        // preview: use invokeMethod with queued lambda to avoid Q_ARG macro issues
        sink.preview = [viewWidget](const QRectF& bbox, const QVector<QPair<QPointF,QPointF>>& samples){
            QMetaObject::invokeMethod(viewWidget, [viewWidget, bbox, samples]() {
                viewWidget->setPreview(bbox, samples);
            }, Qt::QueuedConnection);
        };

        OsmData parsedData;
        QString err;
        std::atomic<bool> finished{false};
        std::atomic<bool> success{false};

        std::thread loaderThread([&](){
            QString localErr;
            bool ok = parsePbf(path, parsedData, &localErr, &sink);
            err = localErr;
            success = ok;
            finished = true;
        });

        // keep UI responsive while parsing
        while (!finished.load()) {
            app.processEvents(QEventLoop::AllEvents, 50);
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
        if (loaderThread.joinable()) loaderThread.join();
        progressDlg.close();

        if (!success.load()) {
            QMessageBox::critical(nullptr, "PBF-Parser-Fehler", err);
            return 1;
        }

        QVector<RenderGeom> fullGeoms;
        GridIndex fullGrid;
        buildFlattened(parsedData, fullGeoms, fullGrid);

        viewWidget->setData(fullGeoms, fullGrid.worldBBox);

        QVector<RenderGeom> geomsToWrite = fullGeoms;
        OsmData dataToWrite = parsedData;
        QString cachePathLocal = cachePath;
        QString srcPathLocal = path;
        float qScaleLocal = quantScale;
        QtConcurrent::run([cachePathLocal, srcPathLocal, geomsToWrite, dataToWrite, qScaleLocal]() {
            writeCacheWithIndex(cachePathLocal, srcPathLocal, geomsToWrite, dataToWrite, qScaleLocal);
        });
    }

    return app.exec();
}

