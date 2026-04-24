/*
earth.cpp
Single-file Qt5 + C++ prototype "globe viewer" (amalgamated).
This version fixes the incomplete-type error by defining GlobeWidget before MainWindow.
Build (qmake):
  qmake earth.pro
  make

Notes:
 - Ensure AUTOMOC is enabled (qmake does this). If you get moc/link errors, run qmake again.
 - Default tile server: https://tile.openstreetmap.org/{z}/{x}/{y}.png
 - Respect tile provider usage policies.
*/

#include <QApplication>
#include <QMainWindow>
#include <QVBoxLayout>
#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLTexture>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>
#include <QImage>
#include <QPainter>
#include <QTimer>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QWheelEvent>
#include <QMutex>
#include <QMutexLocker>
#include <QMatrix4x4>
#include <QVector3D>
#include <QtMath>
#include <QDebug>

#include <vector>
#include <map>
#include <cmath>
#include <cstdint>

static constexpr double PI_D = 3.141592653589793238462643383279502884;

/* --- Helper TileKey --- */
struct TileKey {
    int z, x, y;
    bool operator<(TileKey const& o) const {
        if (z != o.z) return z < o.z;
        if (x != o.x) return x < o.x;
        return y < o.y;
    }
};

/* Forward declarations not required because GlobeWidget is defined first. */

/* --- GlobeWidget: QOpenGLWidget that draws the textured sphere and downloads tiles --- */
class GlobeWidget : public QOpenGLWidget, protected QOpenGLFunctions {
    Q_OBJECT
public:
    GlobeWidget(QWidget* parent = nullptr)
        : QOpenGLWidget(parent)
    {
        setFocusPolicy(Qt::StrongFocus);
        connect(&m_updateTimer, &QTimer::timeout, this, [this]() { update(); });
        m_updateTimer.start(16);
        resetView();
    }

    ~GlobeWidget() override {
        makeCurrent();
        if (m_texture) { delete m_texture; m_texture = nullptr; }
        if (m_prog) { delete m_prog; m_prog = nullptr; }
        glDeleteBuffers(1, &m_vbo);
        glDeleteBuffers(1, &m_ibo);
        doneCurrent();
    }

protected:
    // OpenGL lifecycle
    void initializeGL() override {
        initializeOpenGLFunctions();
        glEnable(GL_DEPTH_TEST);

        // Shader program (simple textured shader)
        m_prog = new QOpenGLShaderProgram();
        m_prog->addShaderFromSourceCode(QOpenGLShader::Vertex,
            R"(#version 330
            layout(location = 0) in vec3 aPos;
            layout(location = 1) in vec2 aTex;
            uniform mat4 mvp;
            out vec2 vTex;
            void main() {
                gl_Position = mvp * vec4(aPos, 1.0);
                vTex = aTex;
            })");
        m_prog->addShaderFromSourceCode(QOpenGLShader::Fragment,
            R"(#version 330
            in vec2 vTex;
            out vec4 fragColor;
            uniform sampler2D tex;
            void main() {
                vec4 t = texture(tex, vTex);
                if (t.a < 0.01) {
                    fragColor = vec4(0.1, 0.15, 0.35, 1.0);
                } else {
                    fragColor = t;
                }
            })");
        if (!m_prog->link()) {
            qWarning() << "Shader link error:" << m_prog->log();
        }

        // Build sphere mesh
        buildSphereMesh(160, 80);

        // Create VBO/IBO
        glGenBuffers(1, &m_vbo);
        glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
        glBufferData(GL_ARRAY_BUFFER, m_vertices.size() * sizeof(float), m_vertices.data(), GL_STATIC_DRAW);

        glGenBuffers(1, &m_ibo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ibo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, m_indices.size() * sizeof(uint32_t), m_indices.data(), GL_STATIC_DRAW);

        // Placeholder texture (1x1)
        QImage placeholder(1,1,QImage::Format_RGBA8888);
        placeholder.fill(Qt::white);
        m_texture = new QOpenGLTexture(placeholder);
        m_texture->setMinificationFilter(QOpenGLTexture::Linear);
        m_texture->setMagnificationFilter(QOpenGLTexture::Linear);

        // Start initial downloads
        requestTilesForCurrentView();
    }

    void resizeGL(int w, int h) override {
        glViewport(0,0,w,h);
    }

    void paintGL() override {
        glClearColor(0.06f, 0.08f, 0.12f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // If stitched QImage present, upload to GL texture
        {
            QMutexLocker locker(&m_tilesMutex);
            if (!m_stitched.isNull()) {
                if (m_texture) { delete m_texture; m_texture = nullptr; }
                // mirrored to match GL vertical convention
                m_texture = new QOpenGLTexture(m_stitched.mirrored());
                m_texture->setMinificationFilter(QOpenGLTexture::LinearMipMapLinear);
                m_texture->setMagnificationFilter(QOpenGLTexture::Linear);
                m_texture->generateMipMaps();
                m_stitched = QImage();
            }
        }

        if (!m_prog) return;
        m_prog->bind();

        // Camera / projection
        float aspect = float(width()) / float(height() ? height() : 1);
        float fovy = 45.0f;
        float nearPlane = 0.1f;
        float farPlane = 100.0f;
        QMatrix4x4 proj;
        proj.perspective(fovy, aspect, nearPlane, farPlane);

        QMatrix4x4 view;
        double rx = qDegreesToRadians(m_rotElevation);
        double ry = qDegreesToRadians(m_rotAzimuth);
        float camX = float(m_distance * std::cos(rx) * std::sin(ry));
        float camY = float(m_distance * std::sin(rx));
        float camZ = float(m_distance * std::cos(rx) * std::cos(ry));
        QVector3D camPos(camX, camY, camZ);
        view.lookAt(camPos, QVector3D(0,0,0), QVector3D(0,1,0));

        QMatrix4x4 mvp = proj * view;
        m_prog->setUniformValue("mvp", mvp);

        // bind texture
        if (m_texture) {
            m_texture->bind(0);
            m_prog->setUniformValue("tex", 0);
        }

        // Vertex layout: position(3) then texcoord(2)
        glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ibo);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));

        // Recompute texcoords mapping to the currently stitched tile-area.
        int tileCount = 1 << m_tileZoom;
        int cx = int(std::floor((m_centerLon + 180.0) / 360.0 * tileCount));
        int cy = int(std::floor((1.0 - std::log(std::tan(qDegreesToRadians(m_centerLat)) + 1.0 / std::cos(qDegreesToRadians(m_centerLat))) / M_PI) / 2.0 * tileCount));
        int r = m_tileRadius;
        int x0 = cx - r;
        int x1 = cx + r;
        int y0 = cy - r;
        int y1 = cy + r;
        double lonLeft = tile2lon(x0, m_tileZoom);
        double lonRight = tile2lon(x1 + 1, m_tileZoom);
        double latTop = tile2lat(y0, m_tileZoom);
        double latBottom = tile2lat(y1 + 1, m_tileZoom);

        std::vector<float> cpuBuf = m_vertices; // copy to update texcoords
        for (size_t i = 0; i < cpuBuf.size(); i += 5) {
            float vx = cpuBuf[i+0];
            float vy = cpuBuf[i+1];
            float vz = cpuBuf[i+2];
            double lon = std::atan2((double)vx, (double)vz) * 180.0 / PI_D;
            double hyp = std::sqrt(vx*vx + vz*vz);
            double lat = std::atan2((double)vy, hyp) * 180.0 / PI_D;
            double u = (lon - lonLeft) / (lonRight - lonLeft);
            double v = (lat - latTop) / (latBottom - latTop);
            cpuBuf[i+3] = float(u);
            cpuBuf[i+4] = float(1.0 - v);
        }
        // upload updated buffer (we replace full buffer for simplicity)
        glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
        glBufferSubData(GL_ARRAY_BUFFER, 0, cpuBuf.size() * sizeof(float), cpuBuf.data());

        glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr);

        glDisableVertexAttribArray(0);
        glDisableVertexAttribArray(1);

        if (m_texture) m_texture->release();
        m_prog->release();
    }

    // Interaction
    void mousePressEvent(QMouseEvent* ev) override {
        m_lastMouse = ev->pos();
        ev->accept();
    }
    void mouseMoveEvent(QMouseEvent* ev) override {
        QPoint delta = ev->pos() - m_lastMouse;
        m_lastMouse = ev->pos();
        if (ev->buttons() & Qt::LeftButton) {
            m_rotAzimuth += delta.x() * 0.5;
            m_rotElevation += delta.y() * 0.5;
            if (m_rotElevation > 89.9) m_rotElevation = 89.9;
            if (m_rotElevation < -89.9) m_rotElevation = -89.9;
            update();
        }
        ev->accept();
    }
    void wheelEvent(QWheelEvent* ev) override {
        int delta = ev->angleDelta().y();
        if (delta > 0) {
            m_tileZoom = std::min(19, m_tileZoom + 1);
            m_distance *= 0.85;
        } else {
            m_tileZoom = std::max(0, m_tileZoom - 1);
            m_distance *= 1.2;
        }
        requestTilesForCurrentView();
        update();
        ev->accept();
    }
    void keyPressEvent(QKeyEvent* ev) override {
        if (ev->key() == Qt::Key_R) {
            resetView();
            requestTilesForCurrentView();
            update();
        } else {
            QOpenGLWidget::keyPressEvent(ev);
        }
    }

private slots:
    void onTileDownloaded() {
        QNetworkReply* r = qobject_cast<QNetworkReply*>(sender());
        if (!r) return;
        TileKey found{-1,-1,-1};
        for (auto it = m_pendingReplies.begin(); it != m_pendingReplies.end(); ++it) {
            if (it->second == r) {
                found = it->first;
                break;
            }
        }
        if (found.z == -1) {
            r->deleteLater();
            return;
        }

        QByteArray data = r->readAll();
        r->deleteLater();

        QImage tile;
        tile.loadFromData(data);
        if (!tile.isNull() && tile.format() != QImage::Format_RGBA8888) tile = tile.convertToFormat(QImage::Format_RGBA8888);

        {
            QMutexLocker locker(&m_tilesMutex);
            if (!tile.isNull()) m_downloadedTiles[found] = tile;
        }

        m_pendingReplies.erase(found);

        if (m_pendingReplies.empty()) {
            updateTextureFromTiles();
        }
    }

private:
    // Mesh generation
    void buildSphereMesh(int lonSteps = 120, int latSteps = 60) {
        m_vertices.clear();
        m_indices.clear();

        for (int yi = 0; yi <= latSteps; ++yi) {
            double v = double(yi) / double(latSteps);
            double lat = (v - 0.5) * M_PI; // -pi/2..pi/2
            for (int xi = 0; xi <= lonSteps; ++xi) {
                double u = double(xi) / double(lonSteps);
                double lon = (u - 0.5) * 2.0 * M_PI; // -pi..pi
                float x,y,z;
                lonLatToXYZ(lon * 180.0/PI_D, lat * 180.0/PI_D, x, y, z);
                m_vertices.push_back(x);
                m_vertices.push_back(y);
                m_vertices.push_back(z);
                // placeholder texcoord
                m_vertices.push_back(0.0f);
                m_vertices.push_back(0.0f);
            }
        }
        for (int yi = 0; yi < latSteps; ++yi) {
            for (int xi = 0; xi < lonSteps; ++xi) {
                int i0 = yi * (lonSteps + 1) + xi;
                int i1 = i0 + 1;
                int i2 = i0 + (lonSteps + 1);
                int i3 = i2 + 1;
                m_indices.push_back(i0);
                m_indices.push_back(i2);
                m_indices.push_back(i1);
                m_indices.push_back(i1);
                m_indices.push_back(i2);
                m_indices.push_back(i3);
            }
        }
        m_indexCount = static_cast<int>(m_indices.size());
    }

    void updateTextureFromTiles() {
        int tileCount = 1 << m_tileZoom;
        int cx = int(std::floor((m_centerLon + 180.0) / 360.0 * tileCount));
        int cy = int(std::floor((1.0 - std::log(std::tan(qDegreesToRadians(m_centerLat)) + 1.0 / std::cos(qDegreesToRadians(m_centerLat))) / M_PI) / 2.0 * tileCount));
        int r = m_tileRadius;
        int widthTiles = 2 * r + 1;
        int heightTiles = 2 * r + 1;
        int tilePx = 256;

        QImage stitched(widthTiles * tilePx, heightTiles * tilePx, QImage::Format_RGBA8888);
        stitched.fill(Qt::transparent);
        QPainter p(&stitched);

        QMutexLocker locker(&m_tilesMutex);
        for (int dx = -r; dx <= r; ++dx) {
            for (int dy = -r; dy <= r; ++dy) {
                int tx = cx + dx;
                int ty = cy + dy;
                int wrappedTx = ((tx % tileCount) + tileCount) % tileCount;
                if (ty < 0 || ty >= tileCount) continue;
                TileKey key{m_tileZoom, wrappedTx, ty};
                auto it = m_downloadedTiles.find(key);
                if (it != m_downloadedTiles.end()) {
                    int sx = (dx + r) * tilePx;
                    int sy = (dy + r) * tilePx;
                    p.drawImage(sx, sy, it->second);
                }
            }
        }
        p.end();

        {
            QMutexLocker locker2(&m_tilesMutex);
            m_stitched = stitched;
        }

        update();
    }

    void requestTilesForCurrentView() {
        // cancel outstanding
        for (auto &kv : m_pendingReplies) {
            if (kv.second) {
                kv.second->abort();
                kv.second->deleteLater();
            }
        }
        m_pendingReplies.clear();

        int tileCount = 1 << m_tileZoom;
        int cx = int(std::floor((m_centerLon + 180.0) / 360.0 * tileCount));
        int cy = int(std::floor((1.0 - std::log(std::tan(qDegreesToRadians(m_centerLat)) + 1.0 / std::cos(qDegreesToRadians(m_centerLat))) / M_PI) / 2.0 * tileCount));
        int r = m_tileRadius;

        QMutexLocker locker(&m_tilesMutex);
        for (int dx = -r; dx <= r; ++dx) {
            for (int dy = -r; dy <= r; ++dy) {
                int tx = cx + dx;
                int ty = cy + dy;
                int wrappedTx = ((tx % tileCount) + tileCount) % tileCount;
                if (ty < 0 || ty >= tileCount) continue;
                TileKey key{m_tileZoom, wrappedTx, ty};
                if (m_downloadedTiles.find(key) != m_downloadedTiles.end()) continue;
                QString url = tileUrlFromTemplate(m_tileUrlTemplate, key.z, key.x, key.y);

                // Use '=' initialization to avoid most-vexing-parse ambiguity
                QNetworkRequest req = QNetworkRequest(QUrl(url));
                req.setRawHeader(QByteArray("User-Agent"), QByteArray("Qt-Globe-Demo/1.0 (example)"));

                QNetworkReply* rep = m_nam.get(req);
                m_pendingReplies[key] = rep;
                connect(rep, &QNetworkReply::finished, this, &GlobeWidget::onTileDownloaded);
            }
        }

        if (m_pendingReplies.empty()) {
            updateTextureFromTiles();
        }
    }

    void resetView() {
        m_rotAzimuth = 0.0;
        m_rotElevation = 10.0;
        m_distance = 2.5;
        m_tileZoom = 2;
        m_centerLat = 0.0;
        m_centerLon = 0.0;
    }

    static double tile2lon(int x, int z) {
        double n = double(1 << z);
        return double(x) / n * 360.0 - 180.0;
    }
    static double tile2lat(int y, int z) {
        double n = double(1 << z);
        double latRad = std::atan(std::sinh(PI_D * (1.0 - 2.0 * double(y) / n)));
        return latRad * 180.0 / PI_D;
    }
    static void lonLatToXYZ(double lonDeg, double latDeg, float& x, float& y, float& z) {
        double lon = qDegreesToRadians(lonDeg);
        double lat = qDegreesToRadians(latDeg);
        double cl = std::cos(lat);
        x = float(cl * std::sin(lon));
        y = float(std::sin(lat));
        z = float(cl * std::cos(lon));
    }

    static QString tileUrlFromTemplate(const QString& tpl, int z, int x, int y) {
        QString s = tpl;
        s.replace("{z}", QString::number(z));
        s.replace("{x}", QString::number(x));
        s.replace("{y}", QString::number(y));
        return s;
    }

    // GL objects
    QOpenGLShaderProgram* m_prog = nullptr;
    GLuint m_vbo = 0;
    GLuint m_ibo = 0;
    int m_indexCount = 0;
    std::vector<float> m_vertices;
    std::vector<uint32_t> m_indices;

    // Texture
    QImage m_stitched;
    QOpenGLTexture* m_texture = nullptr;

    // Networking / tile cache
    QNetworkAccessManager m_nam;
    std::map<TileKey, QNetworkReply*> m_pendingReplies;
    std::map<TileKey, QImage> m_downloadedTiles;
    QMutex m_tilesMutex;

    // View state
    double m_rotAzimuth = 0.0;
    double m_rotElevation = 0.0;
    double m_distance = 2.5;
    QPoint m_lastMouse;
    int m_tileZoom = 2;
    int m_tileRadius = 3;
    double m_centerLon = 0.0, m_centerLat = 0.0;

    // Timer to keep updating (simple)
    QTimer m_updateTimer;

    // Tile server template
    QString m_tileUrlTemplate = "https://tile.openstreetmap.org/{z}/{x}/{y}.png";
};

/* --- MainWindow (simple container) --- */
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(QWidget* parent = nullptr) : QMainWindow(parent) {
        QWidget* central = new QWidget(this);
        auto layout = new QVBoxLayout(central);
        m_globe = new GlobeWidget(central);
        layout->addWidget(m_globe);
        setCentralWidget(central);
        setWindowTitle("GlobeViewer - Qt5 prototype (single-file)");
        resize(1200, 800);
    }
    ~MainWindow() override = default;
private:
    GlobeWidget* m_globe = nullptr;
};

#include "earth.moc" // allow single-file moc include (qmake/AUTOMOC normally generates this)

int main(int argc, char** argv) {
    QApplication a(argc, argv);
    MainWindow w;
    w.show();
    return a.exec();
}

#include "earth.moc" // redundant include is harmless; remove if your build system provides the moc automatically