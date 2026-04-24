#include <QApplication>
#include <QWidget>
#include <QPainter>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QMessageBox>
#include <QThread>
#include <QElapsedTimer>
#include <QImage>
#include <QPainterPath>
#include <QTransform>
#include <QFileInfo>
#include <QVector>
#include <QMap>
#include <QHash>
#include <QSet>
#include <QtMath>

// libosmium
#include <osmium/io/any_input.hpp>
#include <osmium/handler.hpp>
#include <osmium/visitor.hpp>
#include <osmium/geom/coordinates.hpp>
#include <osmium/osm/node.hpp>
#include <osmium/osm/way.hpp>
#include <osmium/osm/types.hpp>
#include <osmium/index/map/flex_mem.hpp>
#include <osmium/handler/node_locations_for_ways.hpp>
#include <osmium/osm/box.hpp>

// -------------------------------
// Datenstrukturen (kompakt)
// -------------------------------
struct WayTag {
    bool highway = false;
    QString highwayKind;
    bool waterway = false;
    bool building = false;
    bool railway = false;
};

struct OsmWayLite {
    osmium::object_id_type id = 0;
    QVector<osmium::object_id_type> nodeRefs; // nur IDs
    WayTag tags;
    QRectF bboxLonLat;
    bool isClosed() const { return nodeRefs.size() >= 3 && nodeRefs.front() == nodeRefs.back(); }
};

struct OsmData {
    // Knotenpositionen: erst beim Index-Aufbau (Weltkoordinaten gecacht)
    QHash<osmium::object_id_type, QPointF> nodeWorld; // WebMercator-Koordinaten
    QVector<OsmWayLite> ways;
    QRectF bboxLonLat;
    bool hasBbox() const { return bboxLonLat.isValid(); }
};

// -------------------------------
// Projektion und Styles
// -------------------------------
static constexpr double EarthRadius = 6378137.0;
static inline double deg2rad(double d) { return d * M_PI / 180.0; }

static QPointF projectLonLat(double lonDeg, double latDeg) {
    double x = deg2rad(lonDeg) * EarthRadius;
    double latRad = deg2rad(latDeg);
    latRad = std::clamp(latRad, -deg2rad(85.05112878), deg2rad(85.05112878));
    double y = EarthRadius * std::log(std::tan(M_PI/4.0 + latRad/2.0));
    return QPointF(x, y);
}

static QColor colorForWay(const OsmWayLite& w) {
    if (w.tags.highway) {
        const QString& h = w.tags.highwayKind;
        if (h == "motorway" || h == "trunk") return QColor(255, 160, 0);
        if (h == "primary") return QColor(255, 200, 0);
        if (h == "secondary") return QColor(255, 220, 120);
        if (h == "tertiary") return QColor(255, 235, 180);
        return QColor(255, 255, 255);
    }
    if (w.tags.waterway) return QColor(120, 170, 255);
    if (w.tags.railway) return QColor(100, 100, 100);
    return QColor(200, 200, 200);
}

static int widthForWay(const OsmWayLite& w) {
    if (w.tags.highway) {
        const QString& h = w.tags.highwayKind;
        if (h == "motorway" || h == "trunk") return 6;
        if (h == "primary") return 5;
        if (h == "secondary") return 4;
        if (h == "tertiary") return 3;
        return 2;
    }
    if (w.tags.waterway) return 3;
    if (w.tags.railway) return 2;
    return 1;
}

// -------------------------------
// Spatial-Index (Uniform-Grid)
// -------------------------------
struct GridIndex {
    QRectF worldBBox;     // Meter
    int cols = 512;
    int rows = 512;
    double cellW = 0;
    double cellH = 0;
    QVector<QVector<int>> cells;

    void initFromLatLonBBox(const QRectF& bboxLonLat) {
        QPointF pMin = projectLonLat(bboxLonLat.left(), bboxLonLat.top());
        QPointF pMax = projectLonLat(bboxLonLat.right(), bboxLonLat.bottom());
        double minX = std::min(pMin.x(), pMax.x()), maxX = std::max(pMin.x(), pMax.x());
        double minY = std::min(pMin.y(), pMax.y()), maxY = std::max(pMin.y(), pMax.y());
        worldBBox = QRectF(minX, minY, maxX - minX, maxY - minY);
        cellW = worldBBox.width() / cols;
        cellH = worldBBox.height() / rows;
        cells.resize(rows*cols);
        for (int i=0;i<rows*cols;i++) cells[i].clear();
    }

    void insertWayWorldBBox(const QRectF& wayWorldBBox, int wayIndex) {
        int c0 = std::clamp(int((wayWorldBBox.left() - worldBBox.left()) / cellW), 0, cols-1);
        int c1 = std::clamp(int((wayWorldBBox.right() - worldBBox.left()) / cellW), 0, cols-1);
        int r0 = std::clamp(int((wayWorldBBox.top() - worldBBox.top()) / cellH), 0, rows-1);
        int r1 = std::clamp(int((wayWorldBBox.bottom() - worldBBox.top()) / cellH), 0, rows-1);
        for (int r=r0; r<=r1; ++r) for (int c=c0; c<=c1; ++c) cells[r*cols + c].push_back(wayIndex);
    }

    void query(const QRectF& viewWorld, QVector<int>& outIndices) const {
        outIndices.clear();
        int c0 = std::clamp(int((viewWorld.left() - worldBBox.left()) / cellW), 0, cols-1);
        int c1 = std::clamp(int((viewWorld.right() - worldBBox.left()) / cellW), 0, cols-1);
        int r0 = std::clamp(int((viewWorld.top() - worldBBox.top()) / cellH), 0, rows-1);
        int r1 = std::clamp(int((viewWorld.bottom() - worldBBox.top()) / cellH), 0, rows-1);
        QSet<int> uniq;
        for (int r=r0; r<=r1; ++r) for (int c=c0; c<=c1; ++c) for (int wi : cells[r*cols + c]) uniq.insert(wi);
        outIndices = uniq.values().toVector();
    }
};

// -------------------------------
// PBF-Streaming: nur nötige Daten, geringe Speicherlast
// -------------------------------
struct ParseResult {
    OsmData data;
};

// Handler, der Ways sammelt und minimal taggt
class WayCollectorHandler : public osmium::handler::Handler {
public:
    QVector<OsmWayLite> ways;
    QRectF bboxLonLat;
    double minLon = 180.0, minLat = 90.0, maxLon = -180.0, maxLat = -90.0;

    void way(const osmium::Way& w) {
        // Nur einfache, relevante Tags
        WayTag tags;
        const char* highway = w.tags().get_value_by_key("highway");
        const char* waterway = w.tags().get_value_by_key("waterway");
        const char* building = w.tags().get_value_by_key("building");
        const char* railway  = w.tags().get_value_by_key("railway");
        if (highway) { tags.highway = true; tags.highwayKind = QString::fromUtf8(highway); }
        if (waterway) tags.waterway = true;
        if (building) tags.building = true;
        if (railway && strcmp(railway, "rail")==0) tags.railway = true;

        // Optional: LOD-Filter (kleine Gebäude etc. später)
        OsmWayLite wl;
        wl.id = w.id();
        wl.tags = tags;
        wl.nodeRefs.reserve(w.nodes().size());
        for (const auto& nd : w.nodes()) {
            wl.nodeRefs.push_back(nd.ref());
            if (nd.location().valid()) {
                double lon = nd.location().lon();
                double lat = nd.location().lat();
                minLon = std::min(minLon, lon); maxLon = std::max(maxLon, lon);
                minLat = std::min(minLat, lat); maxLat = std::max(maxLat, lat);
            }
        }
        // bbox aus den verfügbaren Node-Locations (werden später vollständig)
        if (minLon <= maxLon && minLat <= maxLat)
            wl.bboxLonLat = QRectF(minLon, minLat, maxLon - minLon, maxLat - minLat);

        ways.push_back(std::move(wl));
    }

    void setBoundsFromHeader(const osmium::io::Header& header) {
        const osmium::Box b = header.box();
        if (b.valid()) {
            bboxLonLat = QRectF(b.bottom_left().lon(), b.bottom_left().lat(),
                                b.top_right().lon() - b.bottom_left().lon(),
                                b.top_right().lat() - b.bottom_left().lat());
        }
    }
};

static bool parsePbf(const QString& path, ParseResult& out, QString* errText=nullptr) {
    try {
        osmium::io::File infile(path.toStdString());
        osmium::io::Reader reader(infile, osmium::osm_entity_bits::way | osmium::osm_entity_bits::node);

        WayCollectorHandler collector;
        collector.setBoundsFromHeader(reader.header());

        // Node-Locations für Ways: flex_mem hält Koordinaten im Arbeitsspeicher, aber nur, was gebraucht wird
        using index_type = osmium::index::map::FlexMem<osmium::unsigned_object_id_type, osmium::Location>;
        using location_handler_type = osmium::handler::NodeLocationsForWays<index_type>;
        index_type index;
        location_handler_type loc_handler(index);
        loc_handler.ignore_errors(); // Ways ohne Koordinaten überspringen

        // Wir besuchen erst Nodes, dann Ways, ohne alles dauerhaft zu speichern
        osmium::apply(reader, loc_handler, collector);
        reader.close();

        // Ergebnisse übernehmen
        out.data.ways = collector.ways;
        // Setze bbox, falls Header unvollständig
        if (!collector.bboxLonLat.isValid() && !collector.ways.isEmpty()) {
            double minLon=180.0, minLat=90.0, maxLon=-180.0, maxLat=-90.0;
            for (const auto& w : collector.ways) {
                if (!w.bboxLonLat.isValid()) continue;
                minLon = std::min(minLon, w.bboxLonLat.left());
                maxLon = std::max(maxLon, w.bboxLonLat.right());
                minLat = std::min(minLat, w.bboxLonLat.top());
                maxLat = std::max(maxLat, w.bboxLonLat.bottom());
            }
            out.data.bboxLonLat = QRectF(minLon, minLat, maxLon - minLon, maxLat - minLat);
        } else {
            out.data.bboxLonLat = collector.bboxLonLat;
        }

        // Weltkoordinaten-Cache für Knoten nur für referenzierte Node-IDs:
        // Wir iterieren erneut, lesen Nodes und befüllen nodeWorld on-demand.
        osmium::io::Reader node_reader(infile, osmium::osm_entity_bits::node);
        QSet<osmium::object_id_type> needed;
        needed.reserve(100000);
        for (const auto& w : out.data.ways) for (auto ref : w.nodeRefs) needed.insert(ref);

        while (osmium::memory::Buffer buffer = node_reader.read()) {
            for (const osmium::OSMEntity& entity : buffer) {
                if (entity.type() == osmium::item_type::node) {
                    const osmium::Node& n = static_cast<const osmium::Node&>(entity);
                    if (!needed.contains(n.id())) continue;
                    if (!n.location().valid()) continue;
                    double lon = n.location().lon();
                    double lat = n.location().lat();
                    out.data.nodeWorld.insert(n.id(), projectLonLat(lon, lat));
                }
            }
        }
        node_reader.close();

        return true;
    } catch (const std::exception& ex) {
        if (errText) *errText = QString("PBF-Fehler: %1").arg(ex.what());
        return false;
    }
}

// -------------------------------
// Grid-Aufbau aus den Way-Bboxen
// -------------------------------
static void buildGridIndex(const OsmData& data, GridIndex& grid) {
    grid.initFromLatLonBBox(data.bboxLonLat);
    for (int wi=0; wi<data.ways.size(); ++wi) {
        const auto& w = data.ways[wi];
        if (!w.bboxLonLat.isValid()) continue;
        QPointF a = projectLonLat(w.bboxLonLat.left(), w.bboxLonLat.top());
        QPointF b = projectLonLat(w.bboxLonLat.right(), w.bboxLonLat.bottom());
        QRectF wayWorld(std::min(a.x(), b.x()), std::min(a.y(), b.y()),
                        std::abs(a.x()-b.x()), std::abs(a.y()-b.y()));
        grid.insertWayWorldBBox(wayWorld, wi);
    }
}

// -------------------------------
// Rendering im Hintergrund
// -------------------------------
struct RenderRequest {
    QSize sizePx;
    QTransform worldToScreen;
    QRectF viewWorld;
    quint64 seq = 0;
    bool antialias = true;
};

class RenderWorker : public QObject {
    Q_OBJECT
public:
    explicit RenderWorker(const OsmData& data, const GridIndex& grid)
        : m_data(data), m_grid(grid) {}

public slots:
    void render(const RenderRequest& req) {
        QImage img(req.sizePx, QImage::Format_ARGB32_Premultiplied);
        img.fill(QColor(240,240,240));
        QPainter p(&img);
        p.setRenderHint(QPainter::Antialiasing, req.antialias);

        QVector<int> indices;
        m_grid.query(req.viewWorld, indices);

        // Füll-Layer (Wasser/Gebäude)
        for (int wi : indices) {
            const auto& w = m_data.ways[wi];
            if (!w.isClosed()) continue;
            bool isWater = w.tags.waterway;
            bool isBuilding = w.tags.building;
            if (!isWater && !isBuilding) continue;

            QPainterPath path;
            bool first = true;
            for (auto nid : w.nodeRefs) {
                auto it = m_data.nodeWorld.find(nid);
                if (it == m_data.nodeWorld.end()) continue;
                const QPointF& world = it.value();
                if (!req.viewWorld.adjusted(-50,-50,50,50).contains(world)) {
                    // optional: clipping
                }
                QPointF screen = req.worldToScreen.map(world);
                if (first) { path.moveTo(screen); first = false; } else { path.lineTo(screen); }
            }
            p.setPen(Qt::NoPen);
            p.setBrush(isWater ? QColor(180,205,255) : QColor(200,200,200));
            p.drawPath(path);
        }

        // Linien-Layer
        for (int wi : indices) {
            const auto& w = m_data.ways[wi];
            if (w.nodeRefs.size() < 2) continue;

            QPen pen(colorForWay(w));
            pen.setWidth(widthForWay(w));
            pen.setCosmetic(true);
            pen.setJoinStyle(Qt::RoundJoin);
            pen.setCapStyle(Qt::RoundCap);
            p.setPen(pen);
            p.setBrush(Qt::NoBrush);

            QPainterPath path;
            bool first = true;
            for (auto nid : w.nodeRefs) {
                auto it = m_data.nodeWorld.find(nid);
                if (it == m_data.nodeWorld.end()) continue;
                const QPointF& world = it.value();
                QPointF screen = req.worldToScreen.map(world);
                if (first) { path.moveTo(screen); first = false; } else { path.lineTo(screen); }
            }
            p.drawPath(path);
        }

        p.end();
        emit rendered(img, req.seq);
    }

signals:
    void rendered(const QImage& img, quint64 seq);

private:
    OsmData m_data;
    GridIndex m_grid;
};

// -------------------------------
// MapWidget UI
// -------------------------------
class MapWidget : public QWidget {
    Q_OBJECT
public:
    explicit MapWidget(QWidget* parent=nullptr) : QWidget(parent) {
        setMouseTracking(true);
        setAutoFillBackground(true);
        setBackgroundRole(QPalette::Base);
        m_thread = new QThread(this);
    }
    ~MapWidget() override {
        if (m_thread && m_thread->isRunning()) { m_thread->quit(); m_thread->wait(); }
        delete m_worker;
    }

    void setData(const OsmData& data) {
        m_data = data;
        buildGridIndex(m_data, m_grid);
        setupWorker();
        fitToView();
        requestRender();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.fillRect(rect(), QColor(240,240,240));
        if (!m_image.isNull()) p.drawImage(0,0,m_image);

        // Maßstab
        p.setPen(Qt::black);
        const int barPx = 150;
        double meters = barPx / m_scale;
        QString label = QString("%1 m").arg((int)meters);
        int y = height() - 20;
        p.drawLine(10, y, 10 + barPx, y);
        p.drawLine(10, y - 5, 10, y + 5);
        p.drawLine(10 + barPx, y - 5, 10 + barPx, y + 5);
        p.drawText(10, y - 8, label);
    }
    void resizeEvent(QResizeEvent*) override { requestRender(); }
    void wheelEvent(QWheelEvent* ev) override {
        const double factor = (ev->angleDelta().y() > 0) ? 1.2 : 1.0/1.2;
        QPointF mouse = ev->position();
        QPointF worldBefore = m_screenToWorld.map(mouse);
        m_scale *= factor;
        updateTransforms();
        QPointF screenAfter = m_worldToScreen.map(worldBefore);
        QPointF delta = mouse - screenAfter;
        m_offsetPx += delta;
        updateTransforms();
        requestRender();
    }
    void mousePressEvent(QMouseEvent* ev) override {
        if (ev->buttons() & Qt::LeftButton) { m_lastPos = ev->pos(); m_dragging = true; }
    }
    void mouseReleaseEvent(QMouseEvent*) override { m_dragging = false; requestRender(); }
    void mouseMoveEvent(QMouseEvent* ev) override {
        if (m_dragging) {
            QPoint delta = ev->pos() - m_lastPos; m_lastPos = ev->pos();
            m_offsetPx += delta; updateTransforms();
            update(); throttleRender();
        }
    }
    void keyPressEvent(QKeyEvent* ev) override {
        if (ev->key() == Qt::Key_F) { fitToView(); requestRender(); }
    }

private slots:
    void onRendered(const QImage& img, quint64 seq) {
        if (seq == m_seq) { m_image = img; update(); }
    }

private:
    void setupWorker() {
        if (!m_thread->isRunning()) m_thread->start(QThread::LowPriority);
        if (!m_worker) {
            m_worker = new RenderWorker(m_data, m_grid);
            m_worker->moveToThread(m_thread);
            connect(this, &MapWidget::renderRequested, m_worker, &RenderWorker::render, Qt::QueuedConnection);
            connect(m_worker, &RenderWorker::rendered, this, &MapWidget::onRendered, Qt::QueuedConnection);
        }
    }
    void fitToView() {
        if (!m_data.hasBbox()) return;
        const QRectF bb = m_data.bboxLonLat;
        QPointF pMin = projectLonLat(bb.left(), bb.top());
        QPointF pMax = projectLonLat(bb.right(), bb.bottom());
        double minX = std::min(pMin.x(), pMax.x()), maxX = std::max(pMin.x(), pMax.x());
        double minY = std::min(pMin.y(), pMax.y()), maxY = std::max(pMin.y(), pMax.y());
        double worldW = (maxX - minX), worldH = (maxY - minY);
        const double margin = 40.0;
        double sx = (width() - 2*margin) / worldW;
        double sy = (height() - 2*margin) / worldH;
        m_scale = qMax(1e-6, qMin(sx, sy));
        double cx = (minX + maxX) * 0.5, cy = (minY + maxY) * 0.5;
        m_offsetPx = QPointF(width()/2.0, height()/2.0) - QPointF(cx * m_scale, cy * m_scale);
        updateTransforms();
    }
    void updateTransforms() {
        m_worldToScreen = QTransform::fromTranslate(m_offsetPx.x(), m_offsetPx.y()) * QTransform::fromScale(m_scale, m_scale);
        m_screenToWorld = m_worldToScreen.inverted();
    }
    QRectF currentViewWorld() const {
        QPointF tl = m_screenToWorld.map(QPointF(0,0));
        QPointF br = m_screenToWorld.map(QPointF(width(), height()));
        double minX = std::min(tl.x(), br.x()), maxX = std::max(tl.x(), br.x());
        double minY = std::min(tl.y(), br.y()), maxY = std::max(tl.y(), br.y());
        return QRectF(minX, minY, maxX - minX, maxY - minY);
    }
    void requestRender() {
        if (!m_worker) return;
        m_seq++;
        RenderRequest req;
        req.sizePx = size();
        req.worldToScreen = m_worldToScreen;
        req.viewWorld = currentViewWorld();
        req.seq = m_seq;
        req.antialias = true;
        emit renderRequested(req);
    }
    void throttleRender() {
        static const int intervalMs = 60;
        if (!m_timer.isValid()) { m_timer.start(); m_lastRenderMs = 0; requestRender(); return; }
        qint64 now = m_timer.nsecsElapsed() / 1000000;
        if (now - m_lastRenderMs >= intervalMs) { m_lastRenderMs = now; requestRender(); }
    }

signals:
    void renderRequested(const RenderRequest& req);

private:
    OsmData m_data;
    GridIndex m_grid;

    QPoint m_lastPos;
    bool m_dragging = false;
    QTransform m_worldToScreen, m_screenToWorld;
    QPointF m_offsetPx = QPointF(0,0);
    double m_scale = 1.0;

    QImage m_image;
    QThread* m_thread = nullptr;
    RenderWorker* m_worker = nullptr;
    quint64 m_seq = 0;
    QElapsedTimer m_timer;
    qint64 m_lastRenderMs = 0;
};

// -------------------------------
// main
// -------------------------------
int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    if (argc < 2) {
        QMessageBox::information(nullptr, "OSM Viewer", "Verwendung:\n  osmviewer <pfad/zur/datei.osm.pbf>");
        return 0;
    }
    QString path = QString::fromLocal8Bit(argv[1]);
    QFileInfo fi(path);
    if (!fi.exists()) { QMessageBox::critical(nullptr, "Fehler", "Datei nicht gefunden:\n" + path); return 1; }

    ParseResult result;
    QString err;
    if (!parsePbf(path, result, &err)) {
        QMessageBox::critical(nullptr, "PBF-Parser-Fehler", err);
        return 1;
    }

    MapWidget view;
    view.setWindowTitle("OSM PBF Viewer - " + fi.fileName());
    view.resize(1200, 800);
    view.setData(result.data);
    view.show();
    return app.exec();
}

#include "maps.moc"

