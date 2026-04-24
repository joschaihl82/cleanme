// earth.cpp
// Ein-Datei Qt/OpenGL-Globus mit OSM-Textur (Qt5/Qt6), ohne WebEngine

#include <QApplication>
#include <QMainWindow>
#include <QSurfaceFormat>
#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QMatrix4x4>
#include <QTimer>
#include <QElapsedTimer>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QPainter>
#include <QFont>
#include <QImage>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>
#include <vector>
#include <cmath>
#include <algorithm>

// Konfiguration der OSM-Textur
struct TileConfig {
    int zoom = 2;          // Zoom-Level (2 => 4x4 Tiles weltweit)
    int tileSize = 256;    // Pixel pro Tile
    int gridCount = 4;     // 2^zoom
};

// Hilfsfunktion: OSM Tile-URL
static inline QUrl osmTileUrl(int z, int x, int y) {
    return QUrl(QString("https://tile.openstreetmap.org/%1/%2/%3.png").arg(z).arg(x).arg(y));
}

class EarthWidget : public QOpenGLWidget, protected QOpenGLFunctions {
    Q_OBJECT
public:
    explicit EarthWidget(QWidget* parent = nullptr)
        : QOpenGLWidget(parent),
          program_(nullptr),
          radius_(1.0f),
          yaw_(0.0f),
          pitch_(0.0f),
          distance_(3.0f),
          lastPos_(0,0),
          gridMajorDeg_(10.0f),
          gridMinorDeg_(2.0f),
          showGrid_(true),
          rotateAuto_(true),
          fps_(0.0f),
          textureId_(0),
          texReady_(false)
    {
        setFocusPolicy(Qt::StrongFocus);
        setMinimumSize(900, 560);

        connect(&timer_, &QTimer::timeout, this, [this]{
            if (rotateAuto_) yaw_ += 0.06f;
            update();
        });
        timer_.start(16);

        frameTimer_.start();

        // OSM Tiles vorbereiten
        tileConf_.zoom = 2; // klein & leicht
        tileConf_.gridCount = 1 << tileConf_.zoom;
        totalTexSize_ = tileConf_.gridCount * tileConf_.tileSize;
        atlas_. = QImage(totalTexSize_, totalTexSize_, QImage::Format_RGBA8888);
        atlas_.fill(Qt::black);

        nam_.reset(new QNetworkAccessManager(this));
        fetchTiles();
    }

    ~EarthWidget() override {
        makeCurrent();
        if (program_) { delete program_; program_ = nullptr; }
        if (vbo_ != 0) { glDeleteBuffers(1, &vbo_); }
        if (ibo_ != 0) { glDeleteBuffers(1, &ibo_); }
        if (textureId_ != 0) { glDeleteTextures(1, &textureId_); }
        doneCurrent();
    }

protected:
    void initializeGL() override {
        initializeOpenGLFunctions();

        glEnable(GL_DEPTH_TEST);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);

        buildSphereMesh(128, 64);

        const char* vsSrc = R"(
            #version 330 core
            layout(location=0) in vec3 aPos;
            layout(location=1) in vec3 aNormal;
            layout(location=2) in vec2 aUV;

            uniform mat4 uMVP;
            uniform mat4 uModel;
            uniform mat3 uNormalMat;

            out vec3 vNormal;
            out vec2 vUV;

            void main(){
                vNormal = normalize(uNormalMat * aNormal);
                vUV = aUV;
                gl_Position = uMVP * vec4(aPos,1.0);
            }
        )";

        const char* fsSrc = R"(
            #version 330 core
            in vec3 vNormal;
            in vec2 vUV;
            out vec4 fragColor;

            uniform vec3 uLightDir;
            uniform vec3 uBaseOcean;
            uniform vec3 uBaseLand;
            uniform float uMajorStepDeg;
            uniform float uMinorStepDeg;
            uniform bool uShowGrid;
            uniform sampler2D uAtlas;
            uniform bool uUseAtlas;

            float gridLine(vec2 uv, float stepDeg){
                float lonDeg = 360.0 * uv.x - 180.0;
                float latDeg = 180.0 * uv.y - 90.0;
                float lonMod = abs(mod(lonDeg, stepDeg));
                lonMod = min(lonMod, stepDeg - lonMod);
                float latMod = abs(mod(latDeg, stepDeg));
                latMod = min(latMod, stepDeg - latMod);
                float w = 0.25;
                float lonLine = smoothstep(w, 0.0, lonMod) - smoothstep(0.0, w, lonMod);
                float latLine = smoothstep(w, 0.0, latMod) - smoothstep(0.0, w, latMod);
                return max(lonLine, latLine);
            }

            void main(){
                vec3 N = normalize(vNormal);
                float NdotL = max(dot(N, normalize(uLightDir)), 0.0);

                vec3 base = mix(uBaseOcean, uBaseLand, 0.3) * (0.25 + 0.75 * NdotL);
                if (uUseAtlas) {
                    vec3 tex = texture(uAtlas, vec2(vUV.x, 1.0 - vUV.y)).rgb; // Flip V
                    base = tex * (0.35 + 0.65 * NdotL);
                }

                float grid = 0.0;
                if (uShowGrid) {
                    float minor = gridLine(vUV, uMinorStepDeg);
                    float major = gridLine(vUV, uMajorStepDeg);
                    grid = max(minor * 0.6, major);
                }

                vec3 gridColor = mix(base, vec3(0.08, 0.08, 0.08), grid);
                fragColor = vec4(gridColor, 1.0);
            }
        )";

        program_ = new QOpenGLShaderProgram();
        program_->addShaderFromSourceCode(QOpenGLShader::Vertex, vsSrc);
        program_->addShaderFromSourceCode(QOpenGLShader::Fragment, fsSrc);
        program_->link();

        glGenBuffers(1, &vbo_);
        glBindBuffer(GL_ARRAY_BUFFER, vbo_);
        glBufferData(GL_ARRAY_BUFFER, vertexData_.size() * sizeof(Vertex), vertexData_.data(), GL_STATIC_DRAW);

        glGenBuffers(1, &ibo_);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo_);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices_.size() * sizeof(uint32_t), indices_.data(), GL_STATIC_DRAW);

        // Texture-Objekt vorbereiten (leer)
        glGenTextures(1, &textureId_);
        glBindTexture(GL_TEXTURE_2D, textureId_);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        // Platz reservieren (leere Textur), später aktualisieren
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, totalTexSize_, totalTexSize_, 0, GL_RGBA, GL_UNSIGNED_BYTE, atlas_.bits());
        glGenerateMipmap(GL_TEXTURE_2D);
    }

    void resizeGL(int w, int h) override {
        glViewport(0, 0, w, h);
    }

    void paintGL() override {
        // FPS berechnen
        static int frames = 0;
        static qint64 lastMs = 0;
        frames++;
        qint64 now = frameTimer_.elapsed();
        if (now - lastMs >= 500) {
            fps_ = 1000.0f * float(frames) / float(now - lastMs);
            frames = 0;
            lastMs = now;
        }

        glClearColor(0.035f, 0.045f, 0.07f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        QMatrix4x4 proj;
        proj.perspective(45.0f, std::max(1.0f, float(width()))/std::max(1.0f, float(height())), 0.01f, 100.0f);

        QMatrix4x4 view;
        view.translate(0.0f, 0.0f, -distance_);
        view.rotate(pitch_, 1.0f, 0.0f, 0.0f);
        view.rotate(yaw_, 0.0f, 1.0f, 0.0f);

        QMatrix4x4 model;
        model.scale(radius_);

        QMatrix4x4 mvp = proj * view * model;
        QMatrix3x3 normalMat = model.normalMatrix();

        program_->bind();
        program_->setUniformValue("uMVP", mvp);
        program_->setUniformValue("uModel", model);
        program_->setUniformValue("uNormalMat", normalMat);
        program_->setUniformValue("uLightDir", QVector3D(0.5f, 0.7f, 0.5f));
        program_->setUniformValue("uBaseOcean", QVector3D(0.20f, 0.35f, 0.60f));
        program_->setUniformValue("uBaseLand", QVector3D(0.30f, 0.42f, 0.30f));
        program_->setUniformValue("uMajorStepDeg", gridMajorDeg_);
        program_->setUniformValue("uMinorStepDeg", gridMinorDeg_);
        program_->setUniformValue("uShowGrid", showGrid_);
        program_->setUniformValue("uUseAtlas", texReady_);

        if (texReady_) {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, textureId_);
            program_->setUniformValue(program_->uniformLocation("uAtlas"), 0);
        }

        glBindBuffer(GL_ARRAY_BUFFER, vbo_);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo_);

        GLint posLoc = 0, nrmLoc = 1, uvLoc = 2;
        glEnableVertexAttribArray(posLoc);
        glEnableVertexAttribArray(nrmLoc);
        glEnableVertexAttribArray(uvLoc);

        GLsizei stride = sizeof(Vertex);
        glVertexAttribPointer(posLoc, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void*>(offsetof(Vertex, pos)));
        glVertexAttribPointer(nrmLoc, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void*>(offsetof(Vertex, nrm)));
        glVertexAttribPointer(uvLoc, 2, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void*>(offsetof(Vertex, uv)));

        glDrawElements(GL_TRIANGLES, GLsizei(indices_.size()), GL_UNSIGNED_INT, nullptr);

        glDisableVertexAttribArray(posLoc);
        glDisableVertexAttribArray(nrmLoc);
        glDisableVertexAttribArray(uvLoc);

        program_->release();

        // HUD
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(Qt::white);
        QFont f = p.font(); f.setPointSize(10); p.setFont(f);
        QString info = QString("FPS: %1  |  yaw: %2  pitch: %3  dist: %4  |  grid: %5/%6 deg  |  Atlas: %7")
                       .arg(QString::number(fps_, 'f', 1))
                       .arg(QString::number(yaw_, 'f', 1))
                       .arg(QString::number(pitch_, 'f', 1))
                       .arg(QString::number(distance_, 'f', 2))
                       .arg(QString::number(gridMajorDeg_, 'f', 1))
                       .arg(QString::number(gridMinorDeg_, 'f', 1))
                       .arg(texReady_ ? "READY" : QString("%1/%2").arg(loadedCount_).arg(tileConf_.gridCount * tileConf_.gridCount));
        p.drawText(10, 20, info);
        p.drawText(10, 40, "Controls: LMB drag orbit | Wheel zoom | G toggle grid | R auto-rotate | Space recenter");
    }

    void mousePressEvent(QMouseEvent* e) override { lastPos_ = e->pos(); }
    void mouseMoveEvent(QMouseEvent* e) override {
        QPoint delta = e->pos() - lastPos_; lastPos_ = e->pos();
        if (e->buttons() & Qt::LeftButton) {
            yaw_   += float(delta.x()) * 0.4f;
            pitch_ += float(delta.y()) * 0.4f;
            pitch_ = std::max(-89.9f, std::min(89.9f, pitch_));
            update();
        }
    }
    void wheelEvent(QWheelEvent* e) override {
        float steps = e->angleDelta().y() / 120.0f;
        distance_ -= steps * 0.2f;
        distance_ = std::max(1.5f, std::min(20.0f, distance_));
        update();
    }
    void keyPressEvent(QKeyEvent* e) override {
        switch (e->key()) {
            case Qt::Key_G: showGrid_ = !showGrid_; break;
            case Qt::Key_R: rotateAuto_ = !rotateAuto_; break;
            case Qt::Key_Space: yaw_ = 0.0f; pitch_ = 0.0f; break;
            default: break;
        }
        update();
    }

private:
    struct Vertex {
        float pos[3];
        float nrm[3];
        float uv[2];
    };

    void buildSphereMesh(int longs, int lats) {
        vertexData_.clear(); indices_.clear();
        for (int j = 0; j <= lats; ++j) {
            float v = float(j) / float(lats);
            float lat = (v - 0.5f) * float(M_PI);
            float cosLat = std::cos(lat), sinLat = std::sin(lat);
            for (int i = 0; i <= longs; ++i) {
                float u = float(i) / float(longs);
                float lon = (u * 2.0f - 1.0f) * float(M_PI);
                float cosLon = std::cos(lon), sinLon = std::sin(lon);
                float x = cosLat * cosLon, y = sinLat, z = cosLat * sinLon;
                Vertex vtx;
                vtx.pos[0]=x; vtx.pos[1]=y; vtx.pos[2]=z;
                vtx.nrm[0]=x; vtx.nrm[1]=y; vtx.nrm[2]=z;
                vtx.uv[0]=u; vtx.uv[1]=v;
                vertexData_.push_back(vtx);
            }
        }
        auto idx = [longs](int i, int j){ return j*(longs+1)+i; };
        for (int j=0;j<lats;++j){
            for (int i=0;i<longs;++i){
                uint32_t i0=idx(i,j), i1=idx(i+1,j), i2=idx(i,j+1), i3=idx(i+1,j+1);
                indices_.push_back(i0); indices_.push_back(i2); indices_.push_back(i1);
                indices_.push_back(i1); indices_.push_back(i2); indices_.push_back(i3);
            }
        }
    }

    // OSM tiles laden und in atlas_ einfügen
    void fetchTiles() {
        loadedCount_ = 0;
        int z = tileConf_.zoom;
        int N = tileConf_.gridCount;

        // Einfache, kleine Parallelität: max 4 gleichzeitige Requests
        const int maxParallel = 4;
        int inFlight = 0;

        for (int y=0; y<N; ++y) {
            for (int x=0; x<N; ++x) {
                auto startRequest = [=](){
                    QNetworkRequest req(osmTileUrl(z, x, y));
                    req.setHeader(QNetworkRequest::UserAgentHeader, "MinimalEarthQt/1.0");
                    auto* reply = nam_->get(req);
                    connect(reply, &QNetworkReply::finished, this, [=](){
                        QByteArray data = reply->readAll();
                        reply->deleteLater();
                        QImage tile;
                        tile.loadFromData(data, "PNG");
                        if (!tile.isNull()) {
                            QImage tileRGBA = tile.convertToFormat(QImage::Format_RGBA8888);
                            blitTileToAtlas(tileRGBA, x, y);
                            loadedCount_++;
                        }
                        if (loadedCount_ == N*N) {
                            // Textur aktualisieren
                            makeCurrent();
                            glBindTexture(GL_TEXTURE_2D, textureId_);
                            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, totalTexSize_, totalTexSize_, 0, GL_RGBA, GL_UNSIGNED_BYTE, atlas_.bits());
                            glGenerateMipmap(GL_TEXTURE_2D);
                            texReady_ = true;
                            doneCurrent();
                        }
                    });
                };

                // einfache Drosselung über Timer (kein harter Parallelzähler nötig)
                QTimer::singleShot((y*N + x) * 120, this, startRequest); // 120 ms Abstand
            }
        }
    }

    void blitTileToAtlas(const QImage& tile, int x, int y) {
        QPainter p(&atlas_);
        int dstX = x * tileConf_.tileSize;
        int dstY = y * tileConf_.tileSize;
        p.drawImage(QPoint(dstX, dstY), tile);
    }

private:
    QOpenGLShaderProgram* program_ = nullptr;
    GLuint vbo_ = 0;
    GLuint ibo_ = 0;

    std::vector<Vertex> vertexData_;
    std::vector<uint32_t> indices_;

    QTimer timer_;
    QElapsedTimer frameTimer_;
    float fps_;

    float radius_;
    float yaw_;
    float pitch_;
    float distance_;
    QPoint lastPos_;

    float gridMajorDeg_;
    float gridMinorDeg_;
    bool showGrid_;
    bool rotateAuto_;

    // OSM Atlas
    TileConfig tileConf_;
    int totalTexSize_ = 0;
    QImage atlas_;
    std::unique_ptr<QNetworkAccessManager> nam_;
    int loadedCount_ = 0;
    GLuint textureId_;
    bool texReady_;
};

class EarthWindow : public QMainWindow {
    Q_OBJECT
public:
    EarthWindow() {
        setWindowTitle("Minimal Earth (Qt/OpenGL + OSM Tiles) — Single File");
        auto* widget = new EarthWidget(this);
        setCentralWidget(widget);
        resize(1100, 680);
    }
};

int main(int argc, char** argv) {
    QApplication app(argc, argv);

    QSurfaceFormat fmt;
    fmt.setVersion(3, 3);
    fmt.setProfile(QSurfaceFormat::CoreProfile);
    fmt.setDepthBufferSize(24);
    fmt.setStencilBufferSize(8);
    fmt.setSamples(4);
    QSurfaceFormat::setDefaultFormat(fmt);

    EarthWindow w;
    w.show();
    return app.exec();
}

// Keine MOC-Zeile erforderlich: Wir verwenden keine eigenen Q_OBJECT-Signale/Slots außerhalb von Qt-Objekten.

