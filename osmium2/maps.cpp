#include <QApplication>
#include <QWidget>
#include <QPainter>
#include <QPainterPath>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QMessageBox>
#include <QThread>
#include <QElapsedTimer>
#include <QImage>
#include <QTransform>
#include <QFileInfo>
#include <QFile>
#include <QTimer>
#include <QVector>
#include <QMap>
#include <QHash>
#include <QSet>
#include <QtMath>
#include <limits>
#include <cstring>

// zlib für Blob-Dekompression
#include <zlib.h>

// ----------------------------------------
// Kartendaten und Styles
// ----------------------------------------
struct WayTag {
    bool highway = false;
    QString highwayKind;
    bool waterway = false;
    bool building = false;
    bool railway = false;
};

struct OsmWayLite {
    qint64 id = 0;
    QVector<qint64> nodeRefs;
    WayTag tags;
    QRectF bboxLonLat;
    bool isClosed() const { return nodeRefs.size() >= 3 && nodeRefs.front() == nodeRefs.back(); }
};

struct OsmData {
    QHash<qint64, QPointF> nodeWorld; // Weltkoordinaten projiziert (WebMercator)
    QVector<OsmWayLite> ways;
    QRectF bboxLonLat;
    bool hasBbox() const { return bboxLonLat.isValid(); }
};

struct RenderGeom {
    QVector<QPointF> worldPts;
    QRectF worldBBox;
    WayTag tags;
    bool closed = false;
    bool isValid() const { return !worldPts.isEmpty() && worldBBox.isValid(); }
};

static constexpr double EarthRadius = 6378137.0;
static inline double deg2rad(double d) { return d * M_PI / 180.0; }
static QPointF projectLonLat(double lonDeg, double latDeg) {
    double x = deg2rad(lonDeg) * EarthRadius;
    double latRad = deg2rad(latDeg);
    latRad = qBound(-deg2rad(85.05112878), latRad, deg2rad(85.05112878));
    double y = EarthRadius * std::log(std::tan(M_PI/4.0 + latRad/2.0));
    return QPointF(x, y);
}
static QColor colorForWay(const WayTag& t) {
    if (t.highway) {
        const QString& h = t.highwayKind;
        if (h == "motorway" || h == "trunk") return QColor(255, 160, 0);
        if (h == "primary") return QColor(255, 200, 0);
        if (h == "secondary") return QColor(255, 220, 120);
        if (h == "tertiary") return QColor(255, 235, 180);
        return QColor(255, 255, 255);
    }
    if (t.waterway) return QColor(120, 170, 255);
    if (t.railway) return QColor(100, 100, 100);
    return QColor(200, 200, 200);
}
static int widthForWay(const WayTag& t) {
    if (t.highway) {
        const QString& h = t.highwayKind;
        if (h == "motorway" || h == "trunk") return 6;
        if (h == "primary") return 5;
        if (h == "secondary") return 4;
        if (h == "tertiary") return 3;
        return 2;
    }
    if (t.waterway) return 3;
    if (t.railway) return 2;
    return 1;
}

// ----------------------------------------
// Minimaler OSM PBF Reader (from scratch)
// Unterstützt: PrimitiveBlock, StringTable, DenseNodes, Ways
// ----------------------------------------

// Wire-format Hilfen
static inline quint32 read_u32_be(const unsigned char* p) {
    return (quint32(p[0])<<24) | (quint32(p[1])<<16) | (quint32(p[2])<<8) | quint32(p[3]);
}
static inline quint32 read_u32_le(const unsigned char* p) {
    return (quint32(p[0])) | (quint32(p[1])<<8) | (quint32(p[2])<<16) | (quint32(p[3])<<24);
}
static inline quint64 read_varint(const unsigned char*& p, const unsigned char* end) {
    quint64 result=0; int shift=0;
    while (p<end) {
        quint8 b = *p++;
        result |= quint64(b & 0x7F) << shift;
        if (!(b & 0x80)) break;
        shift += 7;
    }
    return result;
}
// ZigZag decode für sint32/sint64
static inline qint64 zzdecode(quint64 v) { return (v >> 1) ^ -qint64(v & 1); }

// zlib Dekompression
static bool inflate_zlib(const QByteArray& in, QByteArray& out, int expected_size) {
    out.resize(expected_size);
    z_stream strm;
    std::memset(&strm, 0, sizeof(strm));
    strm.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(in.constData()));
    strm.avail_in = in.size();
    strm.next_out = reinterpret_cast<Bytef*>(out.data());
    strm.avail_out = out.size();
    if (inflateInit(&strm) != Z_OK) return false;
    int ret = inflate(&strm, Z_FINISH);
    inflateEnd(&strm);
    if (ret != Z_STREAM_END) return false;
    return true;
}

// PrimitiveBlock-Kontext
struct StringTable {
    QVector<QByteArray> s;
    inline QString str(int idx) const {
        if (idx < 0 || idx >= s.size()) return QString();
        return QString::fromUtf8(s[idx]);
    }
};

struct BlockCtx {
    StringTable st;
    // Granularität und Offsets zur Koordinatenberechnung
    qint32 granularity = 100;     // Default
    qint64 lat_offset = 0;
    qint64 lon_offset = 0;
    qint32 date_granularity = 1000;
};

// Parser für PrimitiveBlock (nur relevante Felder)
static bool parsePrimitiveBlock(const QByteArray& buf, BlockCtx& ctx,
                                QHash<qint64, QPointF>& nodeWorldOut,
                                QVector<OsmWayLite>& waysOut,
                                QRectF& bboxLonLat)
{
    const unsigned char* p = reinterpret_cast<const unsigned char*>(buf.constData());
    const unsigned char* end = p + buf.size();

    // Lokale BBox-Aggregation
    double minLon=180.0, minLat=90.0, maxLon=-180.0, maxLat=-90.0;

    // PrimitiveBlock ist ein Protobuf-Message. Wir lesen Felder per key (tag<<3 | wiretype).
    while (p < end) {
        quint64 key = read_varint(p, end);
        int field = key >> 3;
        int wt = key & 0x7;

        auto read_len_delimited = [&](QByteArray& out)->bool {
            quint64 len = read_varint(p, end);
            if (p + len > end) return false;
            out = QByteArray(reinterpret_cast<const char*>(p), len);
            p += len;
            return true;
        };

        if (field == 1 && wt == 2) {
            // stringtable
            QByteArray stbuf;
            if (!read_len_delimited(stbuf)) return false;
            // stringtable: repeated bytes s = 1
            const unsigned char* sp = reinterpret_cast<const unsigned char*>(stbuf.constData());
            const unsigned char* se = sp + stbuf.size();
            ctx.st.s.clear();
            while (sp < se) {
                quint64 skey = read_varint(sp, se);
                int sf = skey >> 3, sw = skey & 0x7;
                if (sf == 1 && sw == 2) {
                    quint64 slen = read_varint(sp, se);
                    if (sp + slen > se) return false;
                    ctx.st.s.push_back(QByteArray(reinterpret_cast<const char*>(sp), slen));
                    sp += slen;
                } else {
                    // skip unknown
                    if (sw == 0) { read_varint(sp, se); }
                    else if (sw == 2) {
                        quint64 skip = read_varint(sp, se);
                        sp += skip;
                    } else if (sw == 5) { sp += 4; }
                    else if (sw == 1) { sp += 8; }
                    else return false;
                }
            }
        } else if (field == 17 && wt == 0) {
            // granularity (varint)
            ctx.granularity = int(read_varint(p, end));
        } else if (field == 19 && wt == 0) {
            ctx.date_granularity = int(read_varint(p, end));
        } else if (field == 20 && wt == 0) {
            // lat_offset (varint zigzag?)
            ctx.lat_offset = qint64(read_varint(p, end)); // stored as sint64? In practice: int64 raw
        } else if (field == 21 && wt == 0) {
            ctx.lon_offset = qint64(read_varint(p, end));
        } else if (field == 2 && wt == 2) {
            // PrimitiveGroup (repeated)
            QByteArray pgroup;
            if (!read_len_delimited(pgroup)) return false;
            const unsigned char* gp = reinterpret_cast<const unsigned char*>(pgroup.constData());
            const unsigned char* ge = gp + pgroup.size();

            // In der Gruppe: dense nodes oder ways
            // DenseNodes: field=2, wire=2; Ways: field=3, wire=2
            while (gp < ge) {
                quint64 gkey = read_varint(gp, ge);
                int gf = gkey >> 3;
                int gw = gkey & 0x7;
                if (gf == 2 && gw == 2) {
                    // DenseNodes
                    QByteArray dnbuf;
                    quint64 len = read_varint(gp, ge);
                    if (gp + len > ge) return false;
                    dnbuf = QByteArray(reinterpret_cast<const char*>(gp), len); gp += len;

                    // DenseNodes message:
                    const unsigned char* dp = reinterpret_cast<const unsigned char*>(dnbuf.constData());
                    const unsigned char* de = dp + dnbuf.size();

                    // repeated int64 id=1; repeated sint64 lat=8; repeated sint64 lon=9; repeated DenseInfo info=5; repeated int32 keys_vals=10;
                    QVector<qint64> ids;
                    QVector<qint64> lats, lons;
                    // keys_vals ignorieren (Labels optional)
                    while (dp < de) {
                        quint64 dkey = read_varint(dp, de);
                        int df = dkey >> 3; int dw = dkey & 0x7;
                        if (dw == 2) {
                            quint64 dlen = read_varint(dp, de);
                            if (dp + dlen > de) return false;
                            const unsigned char* lp = dp; const unsigned char* le = dp + dlen;
                            dp += dlen;
                            if (df == 1) {
                                // packed int64 ids
                                while (lp < le) { quint64 v = read_varint(lp, le); ids.push_back(qint64(v)); }
                            } else if (df == 8) {
                                // packed sint64 lats (zigzag, delta)
                                qint64 acc=0;
                                while (lp < le) { quint64 v = read_varint(lp, le); acc += zzdecode(v); lats.push_back(acc); }
                            } else if (df == 9) {
                                qint64 acc=0;
                                while (lp < le) { quint64 v = read_varint(lp, le); acc += zzdecode(v); lons.push_back(acc); }
                            } else {
                                // skip other packed fields
                            }
                        } else {
                            // skip non-length-delimited fields
                            if (dw == 0) { read_varint(dp, de); }
                            else if (dw == 5) { dp += 4; }
                            else if (dw == 1) { dp += 8; }
                            else {
                                quint64 sl = read_varint(dp, de);
                                dp += sl;
                            }
                        }
                    }
                    // Koordinaten berechnen: (offset + value) / granularity -> in NANOdegrees? In OSM PBF: coord = 1e-9 * (lon_offset + granularity * lon)
                    // Hier: lon/lat = 1e-9 * (lon_offset + granularity * lonDelta)
                    for (int i=0;i<ids.size() && i<lats.size() && i<lons.size(); ++i) {
                        double lat = 1e-9 * (ctx.lat_offset + ctx.granularity * lats[i]);
                        double lon = 1e-9 * (ctx.lon_offset + ctx.granularity * lons[i]);
                        QPointF world = projectLonLat(lon, lat);
                        nodeWorldOut.insert(ids[i], world);
                        minLon = std::min(minLon, lon); maxLon = std::max(maxLon, lon);
                        minLat = std::min(minLat, lat); maxLat = std::max(maxLat, lat);
                    }
                } else if (gf == 3 && gw == 2) {
                    // Way
                    QByteArray waybuf;
                    quint64 len = read_varint(gp, ge);
                    if (gp + len > ge) return false;
                    waybuf = QByteArray(reinterpret_cast<const char*>(gp), len); gp += len;

                    const unsigned char* wp = reinterpret_cast<const unsigned char*>(waybuf.constData());
                    const unsigned char* we = wp + waybuf.size();

                    OsmWayLite wl;
                    QVector<qint32> keys, vals;
                    QVector<qint64> refs; // delta-kodiert

                    while (wp < we) {
                        quint64 wkey = read_varint(wp, we);
                        int wf = wkey >> 3; int ww = wkey & 0x7;
                        if (wf == 1 && ww == 0) {
                            // id varint
                            wl.id = qint64(read_varint(wp, we));
                        } else if (wf == 2 && ww == 2) {
                            // keys packed int32
                            quint64 l = read_varint(wp, we);
                            const unsigned char* lp = wp; const unsigned char* le = wp + l; wp += l;
                            while (lp < le) keys.push_back(int(read_varint(lp, le)));
                        } else if (wf == 3 && ww == 2) {
                            // vals packed int32
                            quint64 l = read_varint(wp, we);
                            const unsigned char* lp = wp; const unsigned char* le = wp + l; wp += l;
                            while (lp < le) vals.push_back(int(read_varint(lp, le)));
                        } else if (wf == 8 && ww == 2) {
                            // refs packed sint64 (delta, zigzag)
                            quint64 l = read_varint(wp, we);
                            const unsigned char* lp = wp; const unsigned char* le = wp + l; wp += l;
                            qint64 acc=0;
                            while (lp < le) { quint64 v = read_varint(lp, le); acc += zzdecode(v); refs.push_back(acc); }
                        } else {
                            // skip andere Felder
                            if (ww == 0) { read_varint(wp, we); }
                            else if (ww == 1) { wp += 8; }
                            else if (ww == 5) { wp += 4; }
                            else if (ww == 2) { quint64 sl = read_varint(wp, we); wp += sl; }
                            else { return false; }
                        }
                    }

                    // Tags reduzieren
                    for (int i=0;i<keys.size() && i<vals.size(); ++i) {
                        QString k = ctx.st.str(keys[i]);
                        QString v = ctx.st.str(vals[i]);
                        if (k == "highway") { wl.tags.highway = true; wl.tags.highwayKind = v; }
                        else if (k == "waterway") { wl.tags.waterway = true; }
                        else if (k == "building") { wl.tags.building = true; }
                        else if (k == "railway" && v == "rail") { wl.tags.railway = true; }
                    }

                    // NodeRefs aufnehmen
                    wl.nodeRefs.reserve(refs.size());
                    for (qint64 r : refs) wl.nodeRefs.push_back(r);

                    // bbox wird später aus nodeWorld berechnet (nach Flattening)
                    waysOut.push_back(std::move(wl));
                } else {
                    // Andere Gruppenelemente ignorieren (Nodes als non-dense, Relations, Changesets etc.)
                    if (gw == 0) { read_varint(gp, ge); }
                    else if (gw == 1) { gp += 8; }
                    else if (gw == 5) { gp += 4; }
                    else if (gw == 2) { quint64 sl = read_varint(gp, ge); gp += sl; }
                    else return false;
                }
            }
        } else {
            // Unbekannte Felder überspringen.
            if (wt == 0) { read_varint(p, end); }
            else if (wt == 1) { p += 8; }
            else if (wt == 5) { p += 4; }
            else if (wt == 2) { quint64 sl = read_varint(p, end); p += sl; }
            else return false;
        }
    }

    if (minLon <= maxLon && minLat <= maxLat) {
        if (!bboxLonLat.isValid()) bboxLonLat = QRectF(minLon, minLat, maxLon - minLon, maxLat - minLat);
        else {
            double l = std::min(bboxLonLat.left(), minLon);
            double r = std::max(bboxLonLat.right(), maxLon);
            double t = std::min(bboxLonLat.top(), minLat);
            double b = std::max(bboxLonLat.bottom(), maxLat);
            bboxLonLat = QRectF(l, t, r - l, b - t);
        }
    }
    return true;
}

// OSMData aus .osm.pbf laden
static bool parsePbfFile(const QString& path, OsmData& out, QString* errText=nullptr) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        if (errText) *errText = QString("Kann Datei nicht öffnen: %1").arg(path);
        return false;
    }

    QByteArray header_data;
    // Datei: [BlobHeaderLen (4 bytes BE)] [BlobHeader] [Blob]
    while (!f.atEnd()) {
        unsigned char lenbuf[4];
        if (f.read(reinterpret_cast<char*>(lenbuf), 4) != 4) break;
        quint32 hlen = read_u32_be(lenbuf);
        QByteArray blobHeader = f.read(hlen);
        if (blobHeader.size() != int(hlen)) break;

        // BlobHeader: name:string (field=1), type:string? data_size:int32 (field=3)
        const unsigned char* p = reinterpret_cast<const unsigned char*>(blobHeader.constData());
        const unsigned char* end = p + blobHeader.size();
        QString name;
        int datasize = -1;
        while (p < end) {
            quint64 key = read_varint(p, end);
            int field = key >> 3;
            int wt = key & 0x7;
            if (field == 1 && wt == 2) {
                quint64 len = read_varint(p, end);
                name = QString::fromUtf8(reinterpret_cast<const char*>(p), len);
                p += len;
            } else if (field == 3 && wt == 0) {
                datasize = int(read_varint(p, end));
            } else {
                if (wt == 0) read_varint(p, end);
                else if (wt == 1) p += 8;
                else if (wt == 5) p += 4;
                else if (wt == 2) { quint64 sl = read_varint(p, end); p += sl; }
            }
        }
        if (datasize <= 0) { if (errText) *errText = "Ungültiger BlobHeader"; return false; }

        QByteArray blob = f.read(datasize);
        if (blob.size() != datasize) { if (errText) *errText = "Blob unvollständig"; return false; }

        // Blob message: raw, zlib_data, lz4_data, zlib_raw, etc. plus raw_size:int32
        const unsigned char* bp = reinterpret_cast<const unsigned char*>(blob.constData());
        const unsigned char* be = bp + blob.size();
        QByteArray raw;
        int raw_size = -1;
        while (bp < be) {
            quint64 key = read_varint(bp, be);
            int field = key >> 3; int wt = key & 0x7;
            if (field == 1 && wt == 2) {
                // raw
                quint64 len = read_varint(bp, be);
                raw = QByteArray(reinterpret_cast<const char*>(bp), len); bp += len;
            } else if (field == 2 && wt == 2) {
                // zlib_data
                quint64 len = read_varint(bp, be);
                QByteArray comp(reinterpret_cast<const char*>(bp), len); bp += len;
                // Wir brauchen raw_size
                // Hinweis: raw_size kommt als Feld 3
                // Wir sammeln comp und inflaten später, wenn raw_size bekannt
                // Hier puffern wir comp in temp
                QByteArray zcomp = comp;
                // raw_size lesen (falls schon vorhanden, später setzen)
                // Wir müssen restliche Felder weiterlesen; raw_size wird unten gesetzt
                // Trick: speichern und inflaten nach Loop, wenn raw_size gesetzt ist.
                // Dafür: temporär merken
                // -> wir machen später inflate, sobald raw_size != -1
                // Wir setzen raw als zlib-decompressed, wenn möglich
                // Besser: zcomp und später inflate nach while
                // Speichern im lokalen Scope:
                // Wir ersetzen raw nach Ende der Schleife
                // Also: keep in a local variable
                // Wir lösen gleich nach Schleifenende (siehe unten)
                // Für Einfachheit: wir halten zcomp hier und inflaten sofort, wenn raw_size schon gesetzt war.
                // Da Reihenfolge nicht garantiert ist, verschieben wir Inflatierung ans Ende.
                // Implementieren: store zcomp in a local static?
                // Einfach: wir kopieren comp in raw und markieren mit raw_size>0 -> inflaten später.
                raw = zcomp;
                raw_size = -raw_size; // Marker für "zlib pending"
            } else if (field == 3 && wt == 0) {
                raw_size = int(read_varint(bp, be));
            } else {
                if (wt == 0) read_varint(bp, be);
                else if (wt == 1) bp += 8;
                else if (wt == 5) bp += 4;
                else if (wt == 2) { quint64 sl = read_varint(bp, be); bp += sl; }
            }
        }

        // Falls zlib_data: raw_size wurde als positiv gesetzt, aber wir markierten mit negativ.
        if (raw_size < 0 && !raw.isEmpty()) {
            int expect = -raw_size; // zuvor invertiert (falls 0 invertiert, robustheit)
            if (expect <= 0) { if (errText) *errText = "raw_size fehlt für zlib_data"; return false; }
            QByteArray outbuf;
            if (!inflate_zlib(raw, outbuf, expect)) { if (errText) *errText = "zlib Dekompression fehlgeschlagen"; return false; }
            raw = outbuf;
            raw_size = expect;
        }

        if (name == "OSMHeader") {
            // Ignorieren, optional später lesen (BBox aus Header)
            // Wir könnten hier die Bounding Box extrahieren, aber unser PrimitiveBlock-Parsing aggregiert ohnehin.
            continue;
        } else if (name == "OSMData") {
            // raw enthält PrimitiveBlock
            BlockCtx ctx;
            if (!parsePrimitiveBlock(raw, ctx, out.nodeWorld, out.ways, out.bboxLonLat)) {
                if (errText) *errText = "Fehler beim PrimitiveBlock-Parsing";
                return false;
            }
        } else {
            // Unbekannt: überspringen
            continue;
        }
    }

    return !out.ways.isEmpty();
}

// ----------------------------------------
/* Grid-Index (Uniform-Grid) */
struct GridIndex {
    QRectF worldBBox;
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
        int c0 = qBound(0, int((wayWorldBBox.left()  - worldBBox.left()) / cellW), cols-1);
        int c1 = qBound(0, int((wayWorldBBox.right() - worldBBox.left()) / cellW), cols-1);
        int r0 = qBound(0, int((wayWorldBBox.top()   - worldBBox.top())  / cellH), rows-1);
        int r1 = qBound(0, int((wayWorldBBox.bottom()- worldBBox.top())  / cellH), rows-1);
        for (int r=r0; r<=r1; ++r) for (int c=c0; c<=c1; ++c) cells[r*cols + c].push_back(wayIndex);
    }

    void query(const QRectF& viewWorld, QVector<int>& outIndices) const {
        outIndices.clear();
        int c0 = qBound(0, int((viewWorld.left()  - worldBBox.left()) / cellW), cols-1);
        int c1 = qBound(0, int((viewWorld.right() - worldBBox.left()) / cellW), cols-1);
        int r0 = qBound(0, int((viewWorld.top()   - worldBBox.top())  / cellH), rows-1);
        int r1 = qBound(0, int((viewWorld.bottom()- worldBBox.top())  / cellH), rows-1);
        QSet<int> uniq;
        for (int r=r0; r<=r1; ++r) for (int c=c0; c<=c1; ++c) for (int wi : cells[r*cols + c]) uniq.insert(wi);
        outIndices = uniq.values().toVector();
    }
};

// ----------------------------------------
// Flatten: Weltpunkte pro Way + Grid-Aufbau
// ----------------------------------------
static void buildFlattened(const OsmData& data, QVector<RenderGeom>& geoms, GridIndex& grid) {
    geoms.resize(data.ways.size());
    grid.initFromLatLonBBox(data.bboxLonLat);

    for (int wi=0; wi<data.ways.size(); ++wi) {
        const auto& w = data.ways[wi];
        RenderGeom rg;
        rg.tags = w.tags;
        rg.closed = w.isClosed();
        rg.worldPts.reserve(w.nodeRefs.size());

        double minX=std::numeric_limits<double>::infinity();
        double minY=minX, maxX=-minX, maxY=-minY;

        for (auto nid : w.nodeRefs) {
            auto it = data.nodeWorld.find(nid);
            if (it == data.nodeWorld.end()) continue; // manche Nodes evtl. fehlen; robust bleiben
            const QPointF& world = it.value();
            rg.worldPts.push_back(world);
            minX = std::min(minX, world.x()); maxX = std::max(maxX, world.x());
            minY = std::min(minY, world.y()); maxY = std::max(maxY, world.y());
        }
        if (minX <= maxX && minY <= maxY)
            rg.worldBBox = QRectF(minX, minY, maxX-minX, maxY-minY);

        geoms[wi] = std::move(rg);
        if (geoms[wi].isValid())
            grid.insertWayWorldBBox(geoms[wi].worldBBox, wi);
    }
}

// ----------------------------------------
// RenderRequest + Worker (progressiv, tiles, LOD)
// ----------------------------------------
struct RenderRequest {
    QSize sizePx;
    QTransform worldToScreen;
    QRectF viewWorld;
    quint64 seq = 0;
    int renderLevel = 0;   // 0 = Preview, 1 = Details
    bool antialias = false;
};

class RenderWorker : public QObject {
    Q_OBJECT
public:
    RenderWorker(const QVector<RenderGeom>& g, const GridIndex& grid)
        : m_geoms(g), m_grid(grid) {}

public slots:
    void render(const RenderRequest& req) {
        QImage img(req.sizePx, QImage::Format_ARGB32_Premultiplied);
        img.fill(QColor(240,240,240));
        QPainter p(&img);

        bool nearZoom = (req.viewWorld.width() < 200000.0);
        p.setRenderHint(QPainter::Antialiasing, nearZoom && req.antialias);

        QVector<int> indices;
        m_grid.query(req.viewWorld, indices);

        auto isMajorRoad = [&](const RenderGeom& rg)->bool {
            return rg.tags.highway && (rg.tags.highwayKind=="motorway" || rg.tags.highwayKind=="trunk" || rg.tags.highwayKind=="primary");
        };
        auto isBigPoly = [&](const RenderGeom& rg)->bool {
            if (!rg.closed || !rg.worldBBox.isValid()) return false;
            double area = rg.worldBBox.width()*rg.worldBBox.height();
            double viewA = req.viewWorld.width()*req.viewWorld.height();
            return area > viewA * 0.0001;
        };
        auto pixelLength = [&](const RenderGeom& rg)->double {
            if (rg.worldPts.size() < 2) return 0.0;
            double L=0; QPointF a = req.worldToScreen.map(rg.worldPts[0]);
            for (int i=1;i<rg.worldPts.size();++i) { QPointF b = req.worldToScreen.map(rg.worldPts[i]); L += QLineF(a,b).length(); a=b; }
            return L;
        };

        // Tiles sortiert nach Zentrum
        const int tile = 512;
        QPoint center = QPoint(req.sizePx.width()/2, req.sizePx.height()/2);
        struct Tile { QRect rect; double dist2; };
        QVector<Tile> tiles;
        for (int y=0; y<req.sizePx.height(); y+=tile) {
            for (int x=0; x<req.sizePx.width(); x+=tile) {
                QRect r(x,y, qMin(tile, req.sizePx.width()-x), qMin(tile, req.sizePx.height()-y));
                QPoint c = r.center();
                double d2 = double(c.x()-center.x())*double(c.x()-center.x()) + double(c.y()-center.y())*double(c.y()-center.y());
                tiles.push_back({r, d2});
            }
        }
        std::sort(tiles.begin(), tiles.end(), [](const Tile& A, const Tile& B){ return A.dist2 < B.dist2; });

        for (const Tile& t : tiles) {
            p.save();
            p.setClipRect(t.rect);

            // Füll-Layer
            for (int wi : indices) {
                const RenderGeom& rg = m_geoms[wi];
                if (!rg.isValid() || !rg.closed) continue;
                if (!rg.worldBBox.intersects(req.viewWorld)) continue;

                bool drawWater = rg.tags.waterway;
                bool drawBuilding = rg.tags.building;
                if (req.renderLevel == 0 && !(drawWater || drawBuilding)) continue;
                if (req.renderLevel == 0 && !isBigPoly(rg)) continue;

                QPainterPath path;
                path.moveTo(req.worldToScreen.map(rg.worldPts[0]));
                for (int i=1;i<rg.worldPts.size();++i) path.lineTo(req.worldToScreen.map(rg.worldPts[i]));
                p.setPen(Qt::NoPen);
                p.setBrush(drawWater ? QColor(180,205,255) : QColor(200,200,200));
                p.drawPath(path);
            }

            // Linien-Layer
            for (int wi : indices) {
                const RenderGeom& rg = m_geoms[wi];
                if (!rg.isValid() || rg.worldPts.size() < 2) continue;
                if (!rg.worldBBox.intersects(req.viewWorld)) continue;

                if (req.renderLevel == 0) {
                    if (!isMajorRoad(rg)) continue;
                    if (pixelLength(rg) < 3.0) continue;
                }

                QPen pen(colorForWay(rg.tags));
                pen.setWidth(widthForWay(rg.tags));
                pen.setCosmetic(true);
                pen.setJoinStyle(Qt::RoundJoin);
                pen.setCapStyle(Qt::RoundCap);
                p.setPen(pen);
                p.setBrush(Qt::NoBrush);

                QVector<QLineF> lines;
                lines.reserve(rg.worldPts.size());
                QPointF a = req.worldToScreen.map(rg.worldPts[0]);
                for (int i=1;i<rg.worldPts.size();++i) {
                    QPointF b = req.worldToScreen.map(rg.worldPts[i]);
                    lines.push_back(QLineF(a,b));
                    a = b;
                }
                p.drawLines(lines);
            }

            p.restore();
        }

        p.end();
        emit rendered(img, req.seq);
    }

signals:
    void rendered(const QImage& img, quint64 seq);

private:
    QVector<RenderGeom> m_geoms;
    GridIndex m_grid;
};

// ----------------------------------------
// MapWidget mit Progressive-Start
// ----------------------------------------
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

    void setData(const OsmData& data, const QVector<RenderGeom>& geoms, const GridIndex& grid) {
        m_data = data;
        m_geoms = geoms;
        m_grid = grid;
        setupWorker();
        fitToView();
        requestRender(0, false);
        QTimer::singleShot(200, this, [this](){ requestRender(1, true); });
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.fillRect(rect(), QColor(240,240,240));
        if (!m_image.isNull()) p.drawImage(0,0,m_image);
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
    void resizeEvent(QResizeEvent*) override { requestRender(0, false); QTimer::singleShot(120, this, [this](){ requestRender(1, true); }); }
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
        requestRender(0, false);
        throttleRenderDetails();
    }
    void mousePressEvent(QMouseEvent* ev) override { if (ev->buttons() & Qt::LeftButton) { m_lastPos = ev->pos(); m_dragging = true; } }
    void mouseReleaseEvent(QMouseEvent*) override { m_dragging = false; requestRender(1, true); }
    void mouseMoveEvent(QMouseEvent* ev) override {
        if (m_dragging) {
            QPoint delta = ev->pos() - m_lastPos; m_lastPos = ev->pos();
            m_offsetPx += delta; updateTransforms();
            update();
            requestRender(0, false);
            throttleRenderDetails();
        }
    }
    void keyPressEvent(QKeyEvent* ev) override {
        if (ev->key() == Qt::Key_F) { fitToView(); requestRender(0, false); QTimer::singleShot(120, this, [this](){ requestRender(1, true); }); }
    }

private slots:
    void onRendered(const QImage& img, quint64 seq) {
        if (seq == m_seq) { m_image = img; update(); }
    }

private:
    void setupWorker() {
        if (!m_thread->isRunning()) m_thread->start(QThread::LowPriority);
        if (!m_worker) {
            m_worker = new RenderWorker(m_geoms, m_grid);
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
    void requestRender(int level, bool aa) {
        if (!m_worker) return;
        m_seq++;
        RenderRequest req;
        req.sizePx = size();
        req.worldToScreen = m_worldToScreen;
        req.viewWorld = currentViewWorld();
        req.seq = m_seq;
        req.renderLevel = level;
        req.antialias = aa;
        emit renderRequested(req);
    }
    void throttleRenderDetails() {
        static const int intervalMs = 120;
        if (!m_timer.isValid()) { m_timer.start(); m_lastRenderMs = 0; QTimer::singleShot(intervalMs, this, [this](){ requestRender(1, true); }); return; }
        qint64 now = m_timer.nsecsElapsed() / 1000000;
        if (now - m_lastRenderMs >= intervalMs) { m_lastRenderMs = now; requestRender(1, true); }
    }

signals:
    void renderRequested(const RenderRequest& req);

private:
    // Daten
    OsmData m_data;
    QVector<RenderGeom> m_geoms;
    GridIndex m_grid;

    // UI/transform
    QPoint m_lastPos;
    bool m_dragging = false;
    QTransform m_worldToScreen, m_screenToWorld;
    QPointF m_offsetPx = QPointF(0,0);
    double m_scale = 1.0;

    // Rendering
    QImage m_image;
    QThread* m_thread = nullptr;
    RenderWorker* m_worker = nullptr;
    quint64 m_seq = 0;
    QElapsedTimer m_timer;
    qint64 m_lastRenderMs = 0;
};

// ----------------------------------------
// main: PBF laden, flatten, starten
// ----------------------------------------
int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    if (argc < 2) {
        QMessageBox::information(nullptr, "OSM PBF Viewer", "Verwendung:\n  osm <pfad/zur/datei.osm.pbf>");
        return 0;
    }
    QString path = QString::fromLocal8Bit(argv[1]);
    QFileInfo fi(path);
    if (!fi.exists()) { QMessageBox::critical(nullptr, "Fehler", "Datei nicht gefunden:\n" + path); return 1; }

    OsmData data;
    QString err;
    if (!parsePbfFile(path, data, &err)) {
        QMessageBox::critical(nullptr, "PBF-Parser-Fehler", err);
        return 1;
    }

    // Flatten + Grid
    QVector<RenderGeom> geoms;
    GridIndex grid;
    buildFlattened(data, geoms, grid);

    MapWidget view;
    view.setWindowTitle("OSM PBF Viewer - " + fi.fileName());
    view.resize(1200, 800);
    view.setData(data, geoms, grid);
    view.show();

    return app.exec();
}

#include "maps.moc"

