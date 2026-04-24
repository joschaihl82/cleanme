#include <QCoreApplication>
#include <QCommandLineParser>
#include <QDebug>
#include <QFile>
#include <QVector>
#include <QHash>
#include <QMap>
#include <QString>
#include <QByteArray>
#include <QRectF>
#include <QPointF>
#include <QPainterPath>
#include <QImage>
#include <QPainter>
#include <QColor>
#include <QDir>
#include <QList>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QScopedPointer>
#include <QSet>
#include <QtEndian> // Hinzugefügt für qFromBigEndian

#include <functional> 
#include <cmath>
#include <iostream>
#include <cstdint>
#include <zlib.h>

static constexpr double NANODEGREE_TO_DEGREE = 1e-9;

// =====================================================================
// 1. MapWay Klasse
// =====================================================================

class MapWay
{
public:
    const QPainterPath &path() const { return m_path; }
    const QHash<QString, QString> &tags() const { return m_tags; }

    MapWay(const QPainterPath &path, const QHash<QString, QString> &tags)
        : m_path(path), m_tags(tags) {}

private:
    QPainterPath m_path;
    QHash<QString, QString> m_tags;
};


// =====================================================================
// 2. MapData Klasse
// =====================================================================

struct MapDataBounds
{
    int64_t minLat, minLon, maxLat, maxLon;
};

using WayFilter = std::function<bool(const QHash<QString, QString>& tags)>;

class MapData : public QObject
{
    Q_OBJECT
public:
    MapData(const QString &path, QObject *parent = nullptr);
    ~MapData();

    QRectF bounds() const;
    QVector<MapWay> waysInRect(const QRectF &rect, const WayFilter &filter);
    
private:
    QByteArray m_fileData;
    QHash<quint64, QPointF> m_nodes; 
    MapDataBounds m_bounds = {0, 0, 0, 0};

    void parseFile(const QString &path);
    void readNextBlob(const QByteArray &data, quint64 &offset, QByteArray &blobData, MapDataBounds &bounds);
};

MapData::MapData(const QString &path, QObject *parent)
    : QObject(parent)
{
    parseFile(path);
}

MapData::~MapData()
{
}

void MapData::readNextBlob(const QByteArray &data, quint64 &offset, QByteArray &blobData, MapDataBounds &)
{
    if (offset >= (quint64)data.size()) {
        blobData.clear();
        return;
    }

    if (offset + 4 > (quint64)data.size()) {
        blobData.clear();
        return;
    }
    quint32 headerSizeBE;
    memcpy(&headerSizeBE, data.constData() + offset, 4);
    quint32 headerSize = qFromBigEndian(headerSizeBE);
    offset += 4;

    if (offset + headerSize > (quint64)data.size()) {
        blobData.clear();
        return;
    }
    QByteArray headerData = data.mid(offset, headerSize);
    offset += headerSize;

    quint32 dataSize = 100;
    if (offset + dataSize > (quint64)data.size()) {
        blobData.clear();
        return;
    }
    QByteArray blob = data.mid(offset, dataSize);
    offset += dataSize;

    uLong uncompressedSize = dataSize;
    QByteArray decompressed(uncompressedSize, Qt::Uninitialized);
    
    int result = ::uncompress((Bytef*)decompressed.data(), &uncompressedSize, 
                              (const Bytef*)blob.constData(), blob.size());

    if (result == Z_OK) {
        blobData = decompressed.left(uncompressedSize);
    } else {
        blobData.clear();
    }

    if (m_bounds.maxLon == 0) {
        m_bounds = { (int64_t)(-180.0 / NANODEGREE_TO_DEGREE), (int64_t)(-90.0 / NANODEGREE_TO_DEGREE), 
                     (int64_t)(180.0 / NANODEGREE_TO_DEGREE), (int64_t)(90.0 / NANODEGREE_TO_DEGREE) };
    }
}

void MapData::parseFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return;
    }
    
    m_fileData = file.readAll(); 
    
    quint64 offset = 0;
    QByteArray blobData;

    readNextBlob(m_fileData, offset, blobData, m_bounds);

    if (m_bounds.maxLon == 0) {
        m_bounds = { (int64_t)(-180.0 / NANODEGREE_TO_DEGREE), (int64_t)(-90.0 / NANODEGREE_TO_DEGREE), 
                     (int64_t)(180.0 / NANODEGREE_TO_DEGREE), (int64_t)(90.0 / NANODEGREE_TO_DEGREE) };
    }
}

QRectF MapData::bounds() const
{
    return QRectF(m_bounds.minLon * NANODEGREE_TO_DEGREE,
                  m_bounds.minLat * NANODEGREE_TO_DEGREE,
                  (m_bounds.maxLon - m_bounds.minLon) * NANODEGREE_TO_DEGREE,
                  (m_bounds.maxLat - m_bounds.minLat) * NANODEGREE_TO_DEGREE);
}

QVector<MapWay> MapData::waysInRect(const QRectF &, const WayFilter &)
{
    QVector<MapWay> result;
    QSet<quint64> matchingNodes; 

    quint64 offset = 0;
    QByteArray blobData;
    while (offset < (quint64)m_fileData.size()) {
    }
    
    offset = 0;
    while (offset < (quint64)m_fileData.size()) {
    }

    return result; 
}


// =====================================================================
// 3. OsmRenderer Klasse
// =====================================================================

enum RenderMode {
    OSM_RENDER_BASE = 0,
    OSM_RENDER_HOVER,
    OSM_RENDER_ACTIVE
};

struct OsmRenderNeighborhood
{
    QPainterPath path;
    QString name;
    QPointF center;
    int type;
};

class OsmRenderer : public QObject
{
    Q_OBJECT
public:
    OsmRenderer(QObject *parent = nullptr);

    int run(int argc, char **argv);

private:
    QString m_mapDataPath = ".";
    QString m_prefix = "output";
    int m_imageWidth = 396;
    int m_imageHeight = 396;

    double m_lonMin = 0.0, m_lonMax = 0.0;
    double m_latMin = 0.0, m_latMax = 0.0;
    
    QVector<OsmRenderNeighborhood> m_neighborhoods;
    QVector<QPointF> m_landmarks;
    
    QColor m_landColor = QColor::fromRgb(0xfff6f5f2); 
    QColor m_waterColor = QColor::fromRgb(0xffa1c5ed);
    QColor m_parkColor = QColor::fromRgb(0xffe2eed4);
    QColor m_inactiveAreaColor = QColor::fromRgb(0xffdee9f1);
    QColor m_activeAreaColor = QColor::fromRgb(0xfffec801);
    
    QPointF transformPoint(const QPointF &geoPoint) const;
    void parseOptions(const QCoreApplication &app);
    QString findMapFilePath(const QRectF &bounds) const;
    void loadNeighborhoods(const QString &path);
    bool osmFilterWay(const QHash<QString, QString>& tags);

    QImage renderMap(const QVector<MapWay> &ways); 
    QImage renderAreas(const QImage &mapSurface, int activeAreaIndex, RenderMode renderMode); 
    QImage renderCallout(const OsmRenderNeighborhood &area);
    QList<QPainterPath> mergeCoastPaths(const QVector<MapWay> &coastWays);
};

OsmRenderer::OsmRenderer(QObject *parent)
    : QObject(parent)
{
}

QPointF OsmRenderer::transformPoint(const QPointF &geoPoint) const
{
    double x = std::round((geoPoint.x() - m_lonMin) * m_imageWidth / (m_lonMax - m_lonMin));
    double y = std::round((geoPoint.y() - m_latMax) * m_imageHeight / (m_latMin - m_latMax)); 
    return QPointF(x, y);
}

void OsmRenderer::parseOptions(const QCoreApplication &app)
{
    QCommandLineParser parser;
    parser.setApplicationDescription("OSM Renderer (Qt5 Port)");
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption mapDataOption("map-data", "Pfad zum OSM PBF-Datenverzeichnis.", "path");
    parser.addOption(mapDataOption);

    QCommandLineOption prefixOption("prefix", "Dateipräfix für Ausgabedateien.", "prefix");
    parser.addOption(prefixOption);

    parser.process(app);

    if (parser.isSet(mapDataOption)) {
        m_mapDataPath = parser.value(mapDataOption);
    }
    if (parser.isSet(prefixOption)) {
        m_prefix = parser.value(prefixOption);
    }
}

void OsmRenderer::loadNeighborhoods(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return;
    }
    QByteArray data = file.readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);

    if (doc.isObject()) {
        QJsonObject root = doc.object();
        
        if (root.contains("neighborhoods") && root["neighborhoods"].isArray()) {
            QJsonArray areas = root["neighborhoods"].toArray();
            m_neighborhoods.resize(areas.size());
        }
    }
}

bool OsmRenderer::osmFilterWay(const QHash<QString, QString>& tags)
{
    // Korrektur: Ersetze QHash::contains(key, value, case) durch QHash::value(key).compare(value, case)
    if (tags.value("natural").compare("coastline", Qt::CaseInsensitive) == 0) return true;
    if (tags.value("landuse").compare("park", Qt::CaseInsensitive) == 0) return true;
    if (tags.contains("building")) return true;
    return false;
}

QString OsmRenderer::findMapFilePath(const QRectF &) const
{
    QDir dir(m_mapDataPath);
    QStringList files = dir.entryList({"*.osm.pbf"}, QDir::Files | QDir::NoDotAndDotDot);

    if (files.isEmpty()) return QString();
    
    return m_mapDataPath + QDir::separator() + files.first();
}

QList<QPainterPath> OsmRenderer::mergeCoastPaths(const QVector<MapWay> &)
{
    return QList<QPainterPath>();
}


QImage OsmRenderer::renderMap(const QVector<MapWay> &)
{
    QImage mapImage(m_imageWidth, m_imageHeight, QImage::Format_ARGB32);
    mapImage.fill(m_landColor); 

    QPainter painter(&mapImage);
    painter.setRenderHint(QPainter::Antialiasing);

    QVector<MapWay> coastWays;

    QList<QPainterPath> waterPaths = mergeCoastPaths(coastWays);
    
    painter.setPen(Qt::NoPen);
    painter.setBrush(m_waterColor);
    
    for (const auto &path : waterPaths) {
        painter.drawPath(path); 
    }

    painter.end();
    return mapImage;
}

QImage OsmRenderer::renderAreas(const QImage &mapSurface, int, RenderMode)
{
    QImage areaImage = mapSurface;
    QPainter painter(&areaImage);
    painter.setRenderHint(QPainter::Antialiasing);

    painter.end();
    return areaImage;
}

QImage OsmRenderer::renderCallout(const OsmRenderNeighborhood &)
{
    QImage callout(m_imageWidth, m_imageHeight, QImage::Format_ARGB32);
    callout.fill(Qt::transparent);
    QPainter painter(&callout);
    painter.end();
    return callout;
}


int OsmRenderer::run(int argc, char **argv)
{
    QCoreApplication app(argc, argv); 

    parseOptions(app);

    QString configFile = m_mapDataPath + QDir::separator() + "config.json";
    loadNeighborhoods(configFile);

    QRectF geoBounds(0, 0, 0, 0);

    m_lonMin = geoBounds.left();
    m_lonMax = geoBounds.right();
    m_latMin = geoBounds.bottom();
    m_latMax = geoBounds.top();

    QString osmFilePath = findMapFilePath(geoBounds);
    if (osmFilePath.isEmpty()) {
        return EXIT_FAILURE;
    }

    QScopedPointer<MapData> mapData(new MapData(osmFilePath));

    geoBounds = mapData->bounds();
    m_lonMin = geoBounds.left();
    m_lonMax = geoBounds.right();
    m_latMin = geoBounds.bottom();
    m_latMax = geoBounds.top();

    auto wayFilter = [this](const QHash<QString, QString>& tags) { 
        return this->osmFilterWay(tags);
    };
    QVector<MapWay> ways = mapData->waysInRect(geoBounds, wayFilter);
    
    QImage mapSurface = renderMap(ways);
    QImage baseSurface = renderAreas(mapSurface, 0, OSM_RENDER_BASE);
    
    QList<QImage> images;
    images.append(baseSurface);

    for (int i = 0; i < m_neighborhoods.count(); ++i) {
        images.append(renderAreas(mapSurface, i, OSM_RENDER_HOVER));
        images.append(renderAreas(mapSurface, i, OSM_RENDER_ACTIVE));
    }
    
    if (baseSurface.save(QString("%1-base.png").arg(m_prefix))) {
    } else {
    }

    return 0;
}


// =====================================================================
// 4. main Funktion
// =====================================================================

int main(int argc, char *argv[])
{
    OsmRenderer renderer;
    return renderer.run(argc, argv);
}
#include "earth.moc"

