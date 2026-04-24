// earth.cpp
// Minimaler Qt/OpenGL-Globus in einer Datei (C++/Qt5/Qt6)
// Nur Framework-Includes, keine projektinternen Includes

#include <QApplication>
#include <QMainWindow>
#include <QSurfaceFormat>
#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QMatrix4x4>
#include <QTimer>
#include <QMouseEvent>
#include <QWheelEvent>
#include <vector>
#include <cmath>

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
          gridMinorDeg_(2.0f) {
        setFocusPolicy(Qt::StrongFocus);
        setMinimumSize(640, 480);
    }

    ~EarthWidget() override {
        makeCurrent();
        if (program_) { delete program_; program_ = nullptr; }
        if (vbo_ != 0) { glDeleteBuffers(1, &vbo_); }
        if (ibo_ != 0) { glDeleteBuffers(1, &ibo_); }
        doneCurrent();
    }

protected:
    void initializeGL() override {
        initializeOpenGLFunctions();

        glEnable(GL_DEPTH_TEST);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);

        buildSphereMesh(128, 64); // Längs-/Breitengitter-Auflösung

        // Shader
        const char* vsSrc = R"(
            #version 330 core
            layout(location=0) in vec3 aPos;
            layout(location=1) in vec3 aNormal;
            layout(location=2) in vec2 aUV;

            uniform mat4 uMVP;
            uniform mat4 uModel;
            uniform mat3 uNormalMat;

            out vec3 vNormal;
            out vec3 vWorldPos;
            out vec2 vUV;

            void main(){
                vec4 worldPos = uModel * vec4(aPos,1.0);
                vWorldPos = worldPos.xyz;
                vNormal = normalize(uNormalMat * aNormal);
                vUV = aUV;
                gl_Position = uMVP * vec4(aPos,1.0);
            }
        )";

        const char* fsSrc = R"(
            #version 330 core
            in vec3 vNormal;
            in vec3 vWorldPos;
            in vec2 vUV;
            out vec4 fragColor;

            uniform vec3 uLightDir;
            uniform vec3 uBaseColor;
            uniform float uMajorStepDeg; // z.B. 10°
            uniform float uMinorStepDeg; // z.B. 2°

            // UV: u = lon in [0,1], v = lat in [0,1]
            // Wir zeichnen Gitterlinien anhand von u,v Schritten.
            float gridLine(vec2 uv, float stepDeg){
                // lon in Grad: 360*u - 180
                // lat in Grad: 180*v - 90
                float lonDeg = 360.0 * uv.x - 180.0;
                float latDeg = 180.0 * uv.y - 90.0;

                float lonMod = abs(mod(lonDeg, stepDeg));
                lonMod = min(lonMod, stepDeg - lonMod);
                float latMod = abs(mod(latDeg, stepDeg));
                latMod = min(latMod, stepDeg - latMod);

                float w = 0.25; // Linienhalbbreite in Grad
                float lonLine = smoothstep(w, 0.0, lonMod) - smoothstep(0.0, w, lonMod);
                float latLine = smoothstep(w, 0.0, latMod) - smoothstep(0.0, w, latMod);
                return max(lonLine, latLine);
            }

            void main(){
                // Einfaches Lambert-Licht
                float NdotL = max(dot(normalize(vNormal), normalize(uLightDir)), 0.0);
                vec3 base = uBaseColor * (0.25 + 0.75 * NdotL);

                // Gitter: Minor + Major (Major stärker)
                float minor = gridLine(vUV, uMinorStepDeg);
                float major = gridLine(vUV, uMajorStepDeg);
                float grid = max(minor * 0.6, major);

                vec3 gridColor = mix(base, vec3(0.05, 0.05, 0.05), grid); // dunkle Linien
                fragColor = vec4(gridColor, 1.0);
            }
        )";

        program_ = new QOpenGLShaderProgram();
        program_->addShaderFromSourceCode(QOpenGLShader::Vertex, vsSrc);
        program_->addShaderFromSourceCode(QOpenGLShader::Fragment, fsSrc);
        program_->link();

        // Buffer erstellen
        glGenBuffers(1, &vbo_);
        glBindBuffer(GL_ARRAY_BUFFER, vbo_);
        glBufferData(GL_ARRAY_BUFFER, vertexData_.size() * sizeof(Vertex), vertexData_.data(), GL_STATIC_DRAW);

        glGenBuffers(1, &ibo_);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo_);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices_.size() * sizeof(uint32_t), indices_.data(), GL_STATIC_DRAW);
    }

    void resizeGL(int w, int h) override {
        glViewport(0, 0, w, h);
    }

    void paintGL() override {
        glClearColor(0.04f, 0.06f, 0.10f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        QMatrix4x4 proj;
        proj.perspective(45.0f, float(width())/float(height()), 0.01f, 100.0f);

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
        program_->setUniformValue("uBaseColor", QVector3D(0.20f, 0.35f, 0.60f)); // ozeanisch-blau
        program_->setUniformValue("uMajorStepDeg", gridMajorDeg_);
        program_->setUniformValue("uMinorStepDeg", gridMinorDeg_);

        glBindBuffer(GL_ARRAY_BUFFER, vbo_);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo_);

        // Attribute: Position (0), Normal (1), UV (2)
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
    }

    void mousePressEvent(QMouseEvent* e) override {
        lastPos_ = e->pos();
    }

    void mouseMoveEvent(QMouseEvent* e) override {
        QPoint delta = e->pos() - lastPos_;
        lastPos_ = e->pos();
        if (e->buttons() & Qt::LeftButton) {
            yaw_   += float(delta.x()) * 0.5f;
            pitch_ += float(delta.y()) * 0.5f;
            pitch_ = std::max(-89.9f, std::min(89.9f, pitch_));
            update();
        }
    }

    void wheelEvent(QWheelEvent* e) override {
        float steps = e->angleDelta().y() / 120.0f;
        distance_ -= steps * 0.2f;
        distance_ = std::max(1.5f, std::min(15.0f, distance_));
        update();
    }

private:
    struct Vertex {
        float pos[3];
        float nrm[3];
        float uv[2];
    };

    void buildSphereMesh(int longs, int lats) {
        vertexData_.clear();
        indices_.clear();

        // Erzeuge UV-Sphere: lon in [0, longs], lat in [0, lats]
        for (int j = 0; j <= lats; ++j) {
            float v = float(j) / float(lats);        // [0,1]
            float lat = (v - 0.5f) * float(M_PI);    // [-pi/2, pi/2]
            float cosLat = std::cos(lat);
            float sinLat = std::sin(lat);

            for (int i = 0; i <= longs; ++i) {
                float u = float(i) / float(longs);   // [0,1]
                float lon = (u * 2.0f - 1.0f) * float(M_PI); // [-pi, pi]
                float cosLon = std::cos(lon);
                float sinLon = std::sin(lon);

                float x = cosLat * cosLon;
                float y = sinLat;
                float z = cosLat * sinLon;

                Vertex vtx;
                vtx.pos[0] = x;
                vtx.pos[1] = y;
                vtx.pos[2] = z;
                vtx.nrm[0] = x;
                vtx.nrm[1] = y;
                vtx.nrm[2] = z;
                // UV: u in [0,1] von lon; v in [0,1] von lat
                vtx.uv[0] = u;
                vtx.uv[1] = v;

                vertexData_.push_back(vtx);
            }
        }

        auto idx = [longs](int i, int j) { return j * (longs + 1) + i; };
        for (int j = 0; j < lats; ++j) {
            for (int i = 0; i < longs; ++i) {
                uint32_t i0 = idx(i, j);
                uint32_t i1 = idx(i + 1, j);
                uint32_t i2 = idx(i, j + 1);
                uint32_t i3 = idx(i + 1, j + 1);

                // Zwei Dreiecke pro Quad
                indices_.push_back(i0);
                indices_.push_back(i2);
                indices_.push_back(i1);

                indices_.push_back(i1);
                indices_.push_back(i2);
                indices_.push_back(i3);
            }
        }
    }

private:
    QOpenGLShaderProgram* program_;
    GLuint vbo_ = 0;
    GLuint ibo_ = 0;

    std::vector<Vertex> vertexData_;
    std::vector<uint32_t> indices_;

    float radius_;
    float yaw_;
    float pitch_;
    float distance_;
    QPoint lastPos_;

    float gridMajorDeg_;
    float gridMinorDeg_;
};

class EarthWindow : public QMainWindow {
    Q_OBJECT
public:
    EarthWindow() {
        setWindowTitle("Minimal Earth (Qt/OpenGL)");
        widget_ = new EarthWidget(this);
        setCentralWidget(widget_);
        resize(960, 600);
    }
private:
    EarthWidget* widget_;
};

int main(int argc, char** argv) {
    QApplication app(argc, argv);

    // Empfehlenswerte OpenGL-Einstellungen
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

#include "earth.cpp" // Für Single-File ohne .pro/.cmake kann dies entfallen, wenn keine Qt-Signale/Slots generiert werden.

