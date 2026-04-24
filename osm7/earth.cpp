#include <QApplication>
#include <QSurfaceFormat>
#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QOpenGLExtraFunctions>
#include <QOpenGLContext>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QKeyEvent>
#include <QImage>
#include <QFile>
#include <QDir>
#include <QFileInfo>
#include <QDateTime>
#include <QStandardPaths>
#include <QTimer>
#include <QVector3D>
#include <QVector2D>
#include <QMatrix4x4>
#include <QDialog>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QProgressBar>
#include <QComboBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QMessageBox>
#include <QClipboard>
#include <QDebug>
#include <QThread>
#include <QElapsedTimer>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QLibraryInfo>
#include <QCommandLineParser>
#include <QCommandLineOption>
#include <QGuiApplication>
#include <QScreen>

#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
#include <string>
#include <sstream>
#include <fstream>
#include <mutex>
#include <map>
#include <set>

static const char* kReset  = "\x1b[0m";
static const char* kDim    = "\x1b[2m";
static const char* kRed    = "\x1b[31m";
static const char* kYellow = "\x1b[33m";
static const char* kGreen  = "\x1b[32m";
static const char* kCyan   = "\x1b[36m";

enum class LogLevel : int {
    Trace = 0,
    Debug = 1,
    Info  = 2,
    Warn  = 3,
    Error = 4
};

static const char* levelName(LogLevel lvl) {
    switch (lvl) {
    case LogLevel::Trace: return "TRACE";
    case LogLevel::Debug: return "DEBUG";
    case LogLevel::Info:  return "INFO";
    case LogLevel::Warn:  return "WARN";
    case LogLevel::Error: return "ERROR";
    }
    return "UNK";
}

static const char* levelColor(LogLevel lvl) {
    switch (lvl) {
    case LogLevel::Trace: return kDim;
    case LogLevel::Debug: return kCyan;
    case LogLevel::Info:  return kGreen;
    case LogLevel::Warn:  return kYellow;
    case LogLevel::Error: return kRed;
    }
    return kReset;
}

class Logger {
public:
    Logger()
        : m_consoleEnabled(true)
        , m_consoleAnsi(true)
        , m_fileEnabled(true)
        , m_jsonEnabled(false)
        , m_level(LogLevel::Debug)
        , m_rotateSizeBytes(8 * 1024 * 1024)
    {
        QString baseDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        if (baseDir.isEmpty()) baseDir = QDir::homePath() + "/.earth_viewer";
        QDir().mkpath(baseDir);
        m_logFilePath = baseDir + "/earth.log";
        openFile();
        writeHeader();
    }

    ~Logger() {
        if (m_file.is_open()) m_file.close();
    }

    void setLevel(LogLevel lvl) { m_level = lvl; }
    void enableConsole(bool on) { m_consoleEnabled = on; }
    void enableAnsi(bool on) { m_consoleAnsi = on; }
    void enableFile(bool on) { m_fileEnabled = on; }
    void enableJson(bool on) { m_jsonEnabled = on; }
    void setRotateSize(std::size_t bytes) { m_rotateSizeBytes = bytes; }
    void setCategoryMinLevel(const QString& cat, LogLevel lvl) { m_categoryMinLevel[cat] = lvl; }

    void log(LogLevel lvl, const QString& category, const QString& msg) {
        if (lvl < m_level) return;
        auto it = m_categoryMinLevel.find(category);
        if (it != m_categoryMinLevel.end() && lvl < it->second) return;
        const QString ts = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
        QString line;
        if (!m_jsonEnabled) {
            line = QString("[%1] [%2] [%3] %4").arg(ts).arg(levelName(lvl)).arg(category).arg(msg);
        } else {
            line = QString("{\"ts\":\"%1\",\"lvl\":\"%2\",\"cat\":\"%3\",\"msg\":%4}")
                   .arg(ts).arg(levelName(lvl)).arg(category).arg(jsonEscape(msg));
        }
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            if (m_consoleEnabled) {
                if (!m_jsonEnabled && m_consoleAnsi) {
                    QString c = levelColor(lvl) + line + kReset;
                    FILE* out = (lvl >= LogLevel::Warn) ? stderr : stdout;
                    fprintf(out, "%s\n", c.toUtf8().constData());
                    fflush(out);
                } else {
                    FILE* out = (lvl >= LogLevel::Warn) ? stderr : stdout;
                    fprintf(out, "%s\n", line.toUtf8().constData());
                    fflush(out);
                }
            }
            if (m_fileEnabled && m_file.is_open()) {
                m_file << line.toStdString() << "\n";
                m_file.flush();
                rotateIfNeeded();
            }
        }
    }

    QString path() const { return m_logFilePath; }

private:
    void openFile() {
        m_file.open(m_logFilePath.toStdString(), std::ios::out | std::ios::app);
    }

    void writeHeader() {
        log(LogLevel::Info, "Logger", "---- Logger gestartet ----");
        log(LogLevel::Info, "Logger", QString("Log file: %1").arg(m_logFilePath));
    }

    void rotateIfNeeded() {
        try {
            m_file.seekp(0, std::ios::end);
            auto size = m_file.tellp();
            if (size >= std::streampos(m_rotateSizeBytes)) {
                m_file.close();
                QString ts = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss");
                QString rotated = QFileInfo(m_logFilePath).absolutePath()
                                  + "/earth.log." + ts;
                QFile::rename(m_logFilePath, rotated);
                openFile();
                writeHeader();
                log(LogLevel::Info, "Logger", QString("Log rotation: %1").arg(rotated));
            }
        } catch (...) {
        }
    }

    QString jsonEscape(const QString& s) {
        QString out = "\"";
        for (QChar ch : s) {
            ushort u = ch.unicode();
            switch (u) {
                case '\"': out += "\\\""; break;
                case '\\': out += "\\\\"; break;
                case '\n': out += "\\n"; break;
                case '\r': out += "\\r"; break;
                case '\t': out += "\\t"; break;
                default:
                    if (u < 32) out += QString("\\u%1").arg(u, 4, 16, QChar('0'));
                    else out += ch;
            }
        }
        out += "\"";
        return out;
    }

private:
    bool m_consoleEnabled;
    bool m_consoleAnsi;
    bool m_fileEnabled;
    bool m_jsonEnabled;
    LogLevel m_level;
    QString m_logFilePath;
    std::ofstream m_file;
    std::mutex m_mutex;
    std::size_t m_rotateSizeBytes;
    std::map<QString, LogLevel> m_categoryMinLevel;
};

static Logger gLog;

#define LOGT(cat, msg) gLog.log(LogLevel::Trace, cat, msg)
#define LOGD(cat, msg) gLog.log(LogLevel::Debug, cat, msg)
#define LOGI(cat, msg) gLog.log(LogLevel::Info,  cat, msg)
#define LOGW(cat, msg) gLog.log(LogLevel::Warn,  cat, msg)
#define LOGE(cat, msg) gLog.log(LogLevel::Error, cat, msg)

class PerfTimer {
public:
    PerfTimer(const QString& cat, const QString& label, LogLevel lvl = LogLevel::Debug)
        : m_category(cat), m_label(label), m_level(lvl) {
        m_timer.start();
    }
    ~PerfTimer() {
        qint64 us = m_timer.nsecsElapsed() / 1000;
        gLog.log(m_level, m_category, QString("%1: %2 us").arg(m_label).arg(us));
    }
private:
    QString m_category;
    QString m_label;
    LogLevel m_level;
    QElapsedTimer m_timer;
};

static const char* glErrorName(GLenum e) {
    switch (e) {
    case GL_NO_ERROR: return "GL_NO_ERROR";
    case GL_INVALID_ENUM: return "GL_INVALID_ENUM";
    case GL_INVALID_VALUE: return "GL_INVALID_VALUE";
    case GL_INVALID_OPERATION: return "GL_INVALID_OPERATION";
    case GL_OUT_OF_MEMORY: return "GL_OUT_OF_MEMORY";
#ifdef GL_INVALID_FRAMEBUFFER_OPERATION
    case GL_INVALID_FRAMEBUFFER_OPERATION: return "GL_INVALID_FRAMEBUFFER_OPERATION";
#endif
    default: return "GL_UNKNOWN_ERROR";
    }
}

static void logGLErrors(const char* where) {
    QOpenGLFunctions* f = QOpenGLContext::currentContext() ? QOpenGLContext::currentContext()->functions() : nullptr;
    if (!f) return;
    GLenum err;
    int count = 0;
    while ((err = f->glGetError()) != GL_NO_ERROR && count < 32) {
        LOGE("GL", QString("%1: GL error %2 (%3)").arg(where).arg(err).arg(glErrorName(err)));
        count++;
    }
}

static void APIENTRY glDebugCallback(GLenum source, GLenum type, GLuint id, GLenum severity,
                                     GLsizei length, const GLchar* message, const GLvoid* userParam)
{
    Q_UNUSED(length); Q_UNUSED(userParam);
    QString sSource = QString::number(source, 16);
    QString sType   = QString::number(type, 16);
    QString sSev    = QString::number(severity, 16);
    QString msg = QString("GL DEBUG [src=%1 type=%2 id=%3 sev=%4] %5")
                  .arg(sSource).arg(sType).arg(id).arg(sSev).arg(message);
    LogLevel lvl = LogLevel::Debug;
#ifdef GL_DEBUG_SEVERITY_HIGH
    if (severity == GL_DEBUG_SEVERITY_HIGH)      lvl = LogLevel::Error;
#endif
#ifdef GL_DEBUG_SEVERITY_MEDIUM
    if (severity == GL_DEBUG_SEVERITY_MEDIUM)    lvl = LogLevel::Warn;
#endif
#ifdef GL_DEBUG_SEVERITY_LOW
    if (severity == GL_DEBUG_SEVERITY_LOW)       lvl = LogLevel::Info;
#endif
    gLog.log(lvl, "GLDebug", msg);
}

class Config {
public:
    Config() {
        coreProfile = true;
        glMajor = 3; glMinor = 3;
        depthBits = 24;
        stencilBits = 8;
        doubleBuffer = true;
        vsync = true;
        initialYaw = 0.0f;
        initialPitch = 0.0f;
        initialDistance = 2.8f;
        latitudes = 128;
        longitudes = 256;
        fov = 45.0f;
        nearPlane = 0.05f;
        farPlane = 100.0f;
        lightDir = QVector3D(0.3f, 0.6f, 0.7f);
        envTexturePath = "earth.jpg";
        checkerTile = 32;
        logLevel = LogLevel::Debug;
        enableGLDebug = true;
        ansiConsole = true;
        jsonLogs = false;
        readEnv();
    }

    void applySurfaceFormat() const {
        QSurfaceFormat fmt;
        fmt.setRenderableType(QSurfaceFormat::OpenGL);
        if (coreProfile) fmt.setProfile(QSurfaceFormat::CoreProfile);
        fmt.setVersion(glMajor, glMinor);
        fmt.setDepthBufferSize(depthBits);
        fmt.setStencilBufferSize(stencilBits);
        fmt.setSwapBehavior(doubleBuffer ? QSurfaceFormat::DoubleBuffer
                                         : QSurfaceFormat::SingleBuffer);
        fmt.setSwapInterval(vsync ? 1 : 0);
        QSurfaceFormat::setDefaultFormat(fmt);
        LOGI("Config", QString("Requested OpenGL: %1.%2, Core=%3, Depth=%4, Stencil=%5, DoubleBuff=%6, VSync=%7")
              .arg(glMajor).arg(glMinor).arg(coreProfile).arg(depthBits).arg(stencilBits).arg(doubleBuffer).arg(vsync));
    }

    void readEnv() {
        auto s = [](const char* var)->QString {
            QByteArray v = qgetenv(var);
            return v.isEmpty() ? QString() : QString::fromUtf8(v);
        };
        QString lvl = s("EARTH_LOG_LEVEL");
        if (!lvl.isEmpty()) {
            if (lvl == "TRACE") logLevel = LogLevel::Trace;
            else if (lvl == "DEBUG") logLevel = LogLevel::Debug;
            else if (lvl == "INFO") logLevel = LogLevel::Info;
            else if (lvl == "WARN") logLevel = LogLevel::Warn;
            else if (lvl == "ERROR") logLevel = LogLevel::Error;
        }
        QString glv = s("EARTH_GL_VERSION");
        if (!glv.isEmpty()) {
            QStringList parts = glv.split('.');
            if (parts.size() >= 2) {
                glMajor = parts[0].toInt();
                glMinor = parts[1].toInt();
            }
        }
        QString core = s("EARTH_GL_CORE");
        if (!core.isEmpty()) coreProfile = (core == "1" || core.toLower() == "true");
        QString lat = s("EARTH_LAT");
        if (!lat.isEmpty()) latitudes = lat.toInt();
        QString lon = s("EARTH_LON");
        if (!lon.isEmpty()) longitudes = lon.toInt();
        QString f = s("EARTH_FOV");
        if (!f.isEmpty()) fov = f.toFloat();
        QString np = s("EARTH_NEAR");
        if (!np.isEmpty()) nearPlane = np.toFloat();
        QString fp = s("EARTH_FAR");
        if (!fp.isEmpty()) farPlane = fp.toFloat();
        QString ld = s("EARTH_LIGHT");
        if (!ld.isEmpty()) {
            auto parts = ld.split(',');
            if (parts.size() == 3) {
                lightDir = QVector3D(parts[0].toFloat(), parts[1].toFloat(), parts[2].toFloat());
            }
        }
        QString tex = s("EARTH_TEX");
        if (!tex.isEmpty()) envTexturePath = tex;
        QString chk = s("EARTH_CHECKER");
        if (!chk.isEmpty()) checkerTile = chk.toInt();
        QString gldbg = s("EARTH_GL_DEBUG");
        if (!gldbg.isEmpty()) enableGLDebug = (gldbg == "1" || gldbg.toLower() == "true");
        QString ansi = s("EARTH_ANSI");
        if (!ansi.isEmpty()) ansiConsole = (ansi == "1" || ansi.toLower() == "true");
        QString jlogs = s("EARTH_JSON_LOGS");
        if (!jlogs.isEmpty()) jsonLogs = (jlogs == "1" || jlogs.toLower() == "true");
    }

    void dumpEnv() const {
        QStringList envVars = {
            "EARTH_LOG_LEVEL", "EARTH_GL_VERSION", "EARTH_GL_CORE", "EARTH_LAT", "EARTH_LON",
            "EARTH_FOV", "EARTH_NEAR", "EARTH_FAR", "EARTH_LIGHT", "EARTH_TEX",
            "EARTH_CHECKER", "EARTH_GL_DEBUG", "EARTH_ANSI", "EARTH_JSON_LOGS"
        };
        for (const QString& var : envVars) {
            QByteArray v = qgetenv(var.toUtf8().constData());
            LOGD("Env", QString("%1=%2").arg(var).arg(v.isEmpty() ? "<unset>" : QString::fromUtf8(v)));
        }
    }

    void validate() {
        if (glMajor < 3) { LOGW("Config", "GL Major < 3, korrigiere auf 3."); glMajor = 3; }
        if (glMinor < 0) glMinor = 0;
        if (depthBits < 16) { LOGW("Config", "Depth < 16, setze 24."); depthBits = 24; }
        if (stencilBits < 0) stencilBits = 0;
        if (latitudes < 8) { LOGW("Config", "Latitudes < 8, setze 64."); latitudes = 64; }
        if (longitudes < 8) { LOGW("Config", "Longitudes < 8, setze 128."); longitudes = 128; }
        if (fov < 10.0f || fov > 120.0f) { LOGW("Config", "FOV außerhalb [10..120], setze 45."); fov = 45.0f; }
        if (nearPlane <= 0.0f) { LOGW("Config", "NearPlane <= 0, setze 0.05."); nearPlane = 0.05f; }
        if (farPlane <= nearPlane) { LOGW("Config", "FarPlane <= NearPlane, setze 100."); farPlane = 100.0f; }
    }

    bool coreProfile;
    int glMajor, glMinor;
    int depthBits, stencilBits;
    bool doubleBuffer, vsync;
    float initialYaw, initialPitch, initialDistance;
    int latitudes, longitudes;
    float fov, nearPlane, farPlane;
    QVector3D lightDir;
    QString envTexturePath;
    int checkerTile;
    LogLevel logLevel;
    bool enableGLDebug;
    bool ansiConsole;
    bool jsonLogs;
};

static Config gCfg;

class BootDiagnostics {
public:
    BootDiagnostics() {}
    void runEarly() {
        LOGI("Boot", "---- Frühe Boot-Diagnostik ----");
        dumpQtInfo();
        dumpSystemPaths();
        dumpScreens();
        checkWritableLocations();
    }
    void dumpQtInfo() {
        LOGI("Boot", QString("Qt Version: %1").arg(QLatin1String(qVersion())));
        LOGI("Boot", QString("Qt Prefix: %1").arg(QLibraryInfo::location(QLibraryInfo::PrefixPath)));
        LOGD("Boot", QString("Qt Plugins: %1").arg(QLibraryInfo::location(QLibraryInfo::PluginsPath)));
        LOGD("Boot", QString("Qt Libraries: %1").arg(QLibraryInfo::location(QLibraryInfo::LibrariesPath)));
        LOGD("Boot", QString("Qt Settings: %1").arg(QLibraryInfo::location(QLibraryInfo::SettingsPath)));
    }
    void dumpSystemPaths() {
        auto show = [](QStandardPaths::StandardLocation loc, const char* name){
            QString p = QStandardPaths::writableLocation(loc);
            LOGD("Paths", QString("%1: %2").arg(name).arg(p));
        };
        show(QStandardPaths::AppDataLocation, "AppDataLocation");
        show(QStandardPaths::CacheLocation, "CacheLocation");
        show(QStandardPaths::TempLocation, "TempLocation");
        show(QStandardPaths::ConfigLocation, "ConfigLocation");
        show(QStandardPaths::HomeLocation, "HomeLocation");
        show(QStandardPaths::DocumentsLocation, "DocumentsLocation");
        show(QStandardPaths::DownloadLocation, "DownloadLocation");
    }
    void dumpScreens() {
        QList<QScreen*> screens = QGuiApplication::screens();
        LOGI("Display", QString("Bildschirme: %1").arg(screens.size()));
        for (int i = 0; i < screens.size(); ++i) {
            QScreen* s = screens[i];
            LOGD("Display", QString("#%1 %2 %3x%4 DPR=%5")
                 .arg(i).arg(s->name()).arg(s->geometry().width()).arg(s->geometry().height())
                 .arg(s->devicePixelRatio()));
        }
    }
    void checkWritableLocations() {
        QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        if (appData.isEmpty()) {
            LOGW("Paths", "AppDataLocation leer, fallback auf Home.");
            appData = QDir::homePath() + "/.earth_viewer";
        }
        if (!QDir().mkpath(appData)) {
            LOGE("Paths", QString("Konnte AppDataLocation nicht erstellen: %1").arg(appData));
        } else {
            LOGI("Paths", QString("AppDataLocation verfügbar: %1").arg(appData));
            QFile f(appData + "/.write_probe");
            if (f.open(QIODevice::WriteOnly)) {
                f.write("ok");
                f.close();
                LOGD("Paths", "Write-Probe erfolgreich.");
                QFile::remove(f.fileName());
            } else {
                LOGW("Paths", "Write-Probe fehlgeschlagen.");
            }
        }
    }
};

static BootDiagnostics gBootDiag;

static GLuint compileShader(GLenum type, const char* src) {
    PerfTimer pt("GL", type == GL_VERTEX_SHADER ? "compile VS" : "compile FS");
    QOpenGLFunctions* f = QOpenGLContext::currentContext() ? QOpenGLContext::currentContext()->functions() : nullptr;
    if (!f) {
        LOGE("GL", "No current QOpenGLFunctions in compileShader");
        return 0;
    }
    GLuint s = f->glCreateShader(type);
    f->glShaderSource(s, 1, &src, nullptr);
    f->glCompileShader(s);
    GLint ok = 0;
    f->glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    GLint len = 0;
    f->glGetShaderiv(s, GL_INFO_LOG_LENGTH, &len);
    if (len > 1) {
        std::string log(len, '\0');
        f->glGetShaderInfoLog(s, len, nullptr, log.data());
        LOGW("GL", QString("Shader log: %1").arg(QString::fromStdString(log)));
    }
    if (!ok) {
        LOGE("GL", "Shader compile failed.");
        logGLErrors("compileShader");
        f->glDeleteShader(s);
        return 0;
    }
    return s;
}

static GLuint linkProgram(GLuint vs, GLuint fs) {
    PerfTimer pt("GL", "link program");
    QOpenGLFunctions* f = QOpenGLContext::currentContext() ? QOpenGLContext::currentContext()->functions() : nullptr;
    if (!f) {
        LOGE("GL", "No current QOpenGLFunctions in linkProgram");
        return 0;
    }
    GLuint p = f->glCreateProgram();
    f->glAttachShader(p, vs);
    f->glAttachShader(p, fs);
    f->glLinkProgram(p);
    GLint ok = 0;
    f->glGetProgramiv(p, GL_LINK_STATUS, &ok);
    GLint len = 0;
    f->glGetProgramiv(p, GL_INFO_LOG_LENGTH, &len);
    if (len > 1) {
        std::string log(len, '\0');
        f->glGetProgramInfoLog(p, len, nullptr, log.data());
        LOGW("GL", QString("Program log: %1").arg(QString::fromStdString(log)));
    }
    if (!ok) {
        LOGE("GL", "Program link failed.");
        logGLErrors("linkProgram");
        f->glDeleteProgram(p);
        return 0;
    }
    return p;
}

static QString fmtToString(const QSurfaceFormat& fmt) {
    QString s;
    s += QString("RenderableType=%1 ").arg(fmt.renderableType() == QSurfaceFormat::OpenGL ? "OpenGL" : "Other");
    s += QString("Profile=%1 ").arg(fmt.profile() == QSurfaceFormat::CoreProfile ? "Core" :
                                     fmt.profile() == QSurfaceFormat::CompatibilityProfile ? "Compat" : "NoProfile");
    s += QString("Version=%1.%2 ").arg(fmt.majorVersion()).arg(fmt.minorVersion());
    s += QString("Depth=%1 Stencil=%2 ").arg(fmt.depthBufferSize()).arg(fmt.stencilBufferSize());
    s += QString("Samples=%1 ").arg(fmt.samples());
    s += QString("SwapBehavior=%1 ").arg(fmt.swapBehavior() == QSurfaceFormat::DoubleBuffer ? "Double" : "Single");
    s += QString("SwapInterval=%1 ").arg(fmt.swapInterval());
    return s;
}

static void dumpDefaultFormat(const char* stage) {
    QSurfaceFormat fmt = QSurfaceFormat::defaultFormat();
    LOGI("GLFormat", QString("[%1] DefaultFormat: %2").arg(stage).arg(fmtToString(fmt)));
}

class DiagnosticsDialog : public QDialog {
    Q_OBJECT
public:
    explicit DiagnosticsDialog(QWidget* parent = nullptr)
        : QDialog(parent)
    {
        setWindowTitle("Diagnostics");
        setModal(false);
        setMinimumSize(600, 400);
        QVBoxLayout* v = new QVBoxLayout(this);
        m_text = new QTextEdit(this);
        m_text->setReadOnly(true);
        v->addWidget(m_text);
        QHBoxLayout* h = new QHBoxLayout();
        QPushButton* btnCopy = new QPushButton("Copy", this);
        QPushButton* btnClose = new QPushButton("Close", this);
        h->addStretch();
        h->addWidget(btnCopy);
        h->addWidget(btnClose);
        v->addLayout(h);
        connect(btnCopy, &QPushButton::clicked, this, [this]() {
            QClipboard* cb = QApplication::clipboard();
            cb->setText(m_text->toPlainText());
        });
        connect(btnClose, &QPushButton::clicked, this, &QDialog::accept);
    }
    void setText(const QString& t) {
        m_text->setPlainText(t);
    }
private:
    QTextEdit* m_text;
};

class EarthWidget : public QOpenGLWidget, protected QOpenGLFunctions {
    Q_OBJECT
public:
    explicit EarthWidget(QWidget* parent = nullptr)
        : QOpenGLWidget(parent)
        , m_program(0)
        , m_vao(0)
        , m_vbo(0)
        , m_ebo(0)
        , m_tex(0)
        , m_indexCount(0)
        , m_radius(1.0f)
        , m_latitudes(gCfg.latitudes)
        , m_longitudes(gCfg.longitudes)
        , m_yaw(gCfg.initialYaw)
        , m_pitch(gCfg.initialPitch)
        , m_distance(gCfg.initialDistance)
        , m_lastPos(0,0)
        , m_diag(nullptr)
    {
        setFocusPolicy(Qt::StrongFocus);
        setMinimumSize(800, 600);
        LOGI("App", "EarthWidget erstellt.");
    }

    ~EarthWidget() override {
        makeCurrent();
        if (m_tex) glDeleteTextures(1, &m_tex);
        if (m_vbo) glDeleteBuffers(1, &m_vbo);
        if (m_ebo) glDeleteBuffers(1, &m_ebo);
        if (m_vao) {
            QOpenGLExtraFunctions* xf = QOpenGLContext::currentContext()->extraFunctions();
            if (xf) xf->glDeleteVertexArrays(1, &m_vao);
        }
        if (m_program) glDeleteProgram(m_program);
        doneCurrent();
        LOGI("App", "EarthWidget zerstört.");
    }

protected:
    void initializeGL() override {
        PerfTimer pt("BootGL", "initializeGL");
        initializeOpenGLFunctions();
        QOpenGLExtraFunctions* xf = QOpenGLContext::currentContext()->extraFunctions();
        {
            QSurfaceFormat ctxFmt = QOpenGLContext::currentContext()->format();
            LOGI("GLFormat", QString("ContextFormat: %1").arg(fmtToString(ctxFmt)));
        }
        if (gCfg.enableGLDebug) {
            GLint flags = 0;
            glGetIntegerv(GL_CONTEXT_FLAGS, &flags);
#ifdef GL_CONTEXT_FLAG_DEBUG_BIT
            if (flags & GL_CONTEXT_FLAG_DEBUG_BIT) {
                LOGI("GLDebug", "GL Debug Context erkannt, Callback aktivieren.");
#ifdef GL_DEBUG_OUTPUT
                glEnable(GL_DEBUG_OUTPUT);
#endif
#ifdef GL_DEBUG_OUTPUT_SYNCHRONOUS
                glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
#endif
              
                    LOGW("GLDebug", "glDebugMessageCallback not available via QOpenGLExtraFunctions");
                
            } else {
                LOGW("GLDebug", "Kein GL Debug Context. Fortfahren ohne Callback.");
            }
#else
            LOGW("GLDebug", "Debug-Bit nicht definiert. Fortfahren ohne Callback.");
#endif
        }
        const char* renderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
        const char* version  = reinterpret_cast<const char*>(glGetString(GL_VERSION));
        const char* vendor   = reinterpret_cast<const char*>(glGetString(GL_VENDOR));
        LOGI("GL", QString("Renderer: %1").arg(renderer ? renderer : "<null>"));
        LOGI("GL", QString("Version:  %1").arg(version  ? version  : "<null>"));
        LOGI("GL", QString("Vendor:   %1").arg(vendor   ? vendor   : "<null>"));
        dumpGpuCaps();
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glClearColor(0.03f, 0.05f, 0.08f, 1.0f);
        const char* vsSrc =
            "#version 330 core\n"
            "layout(location=0) in vec3 aPos;\n"
            "layout(location=1) in vec3 aNormal;\n"
            "layout(location=2) in vec2 aUV;\n"
            "uniform mat4 uMVP;\n"
            "uniform mat4 uModel;\n"
            "out vec3 vNormal;\n"
            "out vec2 vUV;\n"
            "void main(){\n"
            "  gl_Position = uMVP * vec4(aPos,1.0);\n"
            "  vNormal = mat3(uModel) * aNormal;\n"
            "  vUV = aUV;\n"
            "}\n";
        const char* fsSrc =
            "#version 330 core\n"
            "in vec3 vNormal;\n"
            "in vec2 vUV;\n"
            "uniform sampler2D uTex;\n"
            "uniform vec3 uLightDir;\n"
            "out vec4 fragColor;\n"
            "void main(){\n"
            "  vec3 N = normalize(vNormal);\n"
            "  float diff = max(dot(N, normalize(uLightDir)), 0.0);\n"
            "  vec3 base = texture(uTex, vUV).rgb;\n"
            "  vec3 ambient = 0.25 * base;\n"
            "  vec3 color = ambient + diff * base;\n"
            "  fragColor = vec4(color, 1.0);\n"
            "}\n";
        {
            PerfTimer pt2("BootGL", "compile+link shaders");
            GLuint vs = compileShader(GL_VERTEX_SHADER, vsSrc);
            GLuint fs = compileShader(GL_FRAGMENT_SHADER, fsSrc);
            m_program = linkProgram(vs, fs);
            glDeleteShader(vs);
            glDeleteShader(fs);
        }
        if (!m_program) {
            LOGE("BootGL", "Shaderprogramm konnte nicht erstellt werden.");
            QMessageBox::critical(this, "GL Error", "Shaderprogramm konnte nicht erstellt werden.");
            return;
        }
        std::vector<float> vertices;
        std::vector<uint32_t> indices;
        {
            PerfTimer pt3("BootGL", "generate sphere");
            generateSphere(vertices, indices, m_radius, m_latitudes, m_longitudes);
            m_indexCount = static_cast<GLsizei>(indices.size());
            LOGI("Mesh", QString("Vertices: %1, Indices: %2").arg(vertices.size()/8).arg(indices.size()));
        }
        {
            PerfTimer pt4("BootGL", "upload buffers");
            if (xf) xf->glGenVertexArrays(1, &m_vao);
            glGenBuffers(1, &m_vbo);
            glGenBuffers(1, &m_ebo);
            if (xf) xf->glBindVertexArray(m_vao);
            glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
            glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
            logGLErrors("glBufferData VBO");
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
            glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(uint32_t), indices.data(), GL_STATIC_DRAW);
            logGLErrors("glBufferData EBO");
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(float) * 8, reinterpret_cast<void*>(0));
            glEnableVertexAttribArray(0);
            glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(float) * 8, reinterpret_cast<void*>(sizeof(float) * 3));
            glEnableVertexAttribArray(1);
            glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 8, reinterpret_cast<void*>(sizeof(float) * 6));
            glEnableVertexAttribArray(2);
            if (xf) xf->glBindVertexArray(0);
        }
        createTexture();
        LOGI("BootGL", "initializeGL abgeschlossen.");
    }

    void resizeGL(int w, int h) override {
        PerfTimer pt("BootGL", "resizeGL");
        m_proj.setToIdentity();
        float aspect = (h > 0) ? float(w) / float(h) : 1.0f;
        m_proj.perspective(gCfg.fov, aspect, gCfg.nearPlane, gCfg.farPlane);
        LOGD("Render", QString("Viewport %1x%2, aspect=%3").arg(w).arg(h).arg(aspect));
    }

    void paintGL() override {
        PerfTimer pt("Render", "paintGL");
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        QOpenGLExtraFunctions* xf = QOpenGLContext::currentContext()->extraFunctions();
        if (xf) xf->glBindVertexArray(m_vao);
        glUseProgram(m_program);
        QMatrix4x4 view;
        view.translate(0, 0, -m_distance);
        QMatrix4x4 model;
        model.rotate(m_pitch, 1.0f, 0.0f, 0.0f);
        model.rotate(m_yaw,   0.0f, 1.0f, 0.0f);
        QMatrix4x4 mvp = m_proj * view * model;
        GLint locMVP   = glGetUniformLocation(m_program, "uMVP");
        GLint locModel = glGetUniformLocation(m_program, "uModel");
        GLint locLight = glGetUniformLocation(m_program, "uLightDir");
        GLint locTex   = glGetUniformLocation(m_program, "uTex");
        glUniformMatrix4fv(locMVP,   1, GL_FALSE, mvp.constData());
        glUniformMatrix4fv(locModel, 1, GL_FALSE, model.constData());
        glUniform3f(locLight, gCfg.lightDir.x(), gCfg.lightDir.y(), gCfg.lightDir.z());
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, m_tex);
        glUniform1i(locTex, 0);
        glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr);
        logGLErrors("glDrawElements");
        glBindTexture(GL_TEXTURE_2D, 0);
        glUseProgram(0);
        if (xf) xf->glBindVertexArray(0);
    }

    void mousePressEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton) {
            m_lastPos = e->pos();
            LOGD("Input", QString("MousePress L at %1,%2").arg(m_lastPos.x()).arg(m_lastPos.y()));
        }
        QOpenGLWidget::mousePressEvent(e);
    }

    void mouseMoveEvent(QMouseEvent* e) override {
        if (e->buttons() & Qt::LeftButton) {
            QPoint delta = e->pos() - m_lastPos;
            m_yaw   += float(delta.x()) * 0.3f;
            m_pitch += float(delta.y()) * 0.3f;
            m_pitch = std::fmax(std::fmin(m_pitch, 89.0f), -89.0f);
            m_lastPos = e->pos();
            LOGT("Input", QString("MouseMove delta=%1,%2 yaw=%3 pitch=%4")
                .arg(delta.x()).arg(delta.y()).arg(m_yaw).arg(m_pitch));
            update();
        }
        QOpenGLWidget::mouseMoveEvent(e);
    }

    void wheelEvent(QWheelEvent* e) override {
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
        const QPoint numDegrees = e->angleDelta() / 8;
#else
        const QPoint numDegrees = e->delta() * QPoint(0,1) / 8;
#endif
        float steps = float(numDegrees.y()) / 15.0f;
        m_distance -= steps * 0.2f;
        m_distance = std::fmax(1.6f, std::fmin(m_distance, 10.0f));
        LOGD("Input", QString("Wheel steps=%1 distance=%2").arg(steps).arg(m_distance));
        update();
        QOpenGLWidget::wheelEvent(e);
    }

    void keyPressEvent(QKeyEvent* e) override {
        if (e->key() == Qt::Key_R) {
            m_yaw = gCfg.initialYaw;
            m_pitch = gCfg.initialPitch;
            m_distance = gCfg.initialDistance;
            LOGI("Input", "Reset view (R).");
            update();
        } else if (e->key() == Qt::Key_D) {
            showDiagnostics();
        } else if (e->key() == Qt::Key_L) {
            static int idx = 0;
            LogLevel levels[5] = { LogLevel::Trace, LogLevel::Debug, LogLevel::Info, LogLevel::Warn, LogLevel::Error };
            gLog.setLevel(levels[idx]);
            LOGI("Input", QString("LogLevel: %1").arg(levelName(levels[idx])));
            idx = (idx + 1) % 5;
        } else {
            QOpenGLWidget::keyPressEvent(e);
        }
    }

private:
    void dumpGpuCaps() {
        QOpenGLExtraFunctions* xf = QOpenGLContext::currentContext()->extraFunctions();
        GLint maxTexSize = 0, maxCubeTexSize = 0, max3DTexSize = 0;
        GLint maxTexUnits = 0, maxFragTexUnits = 0, maxVertTexUnits = 0;
        GLint maxVAOAttribs = 0, maxDrawBuffers = 0;
        glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTexSize);
#ifdef GL_MAX_CUBE_MAP_TEXTURE_SIZE
        glGetIntegerv(GL_MAX_CUBE_MAP_TEXTURE_SIZE, &maxCubeTexSize);
#endif
#ifdef GL_MAX_3D_TEXTURE_SIZE
        glGetIntegerv(GL_MAX_3D_TEXTURE_SIZE, &max3DTexSize);
#endif
#ifdef GL_MAX_TEXTURE_IMAGE_UNITS
        glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS, &maxTexUnits);
#endif
#ifdef GL_MAX_FRAGMENT_TEXTURE_IMAGE_UNITS
        glGetIntegerv(GL_MAX_FRAGMENT_TEXTURE_IMAGE_UNITS, &maxFragTexUnits);
#endif
#ifdef GL_MAX_VERTEX_TEXTURE_IMAGE_UNITS
        glGetIntegerv(GL_MAX_VERTEX_TEXTURE_IMAGE_UNITS, &maxVertTexUnits);
#endif
#ifdef GL_MAX_VERTEX_ATTRIBS
        glGetIntegerv(GL_MAX_VERTEX_ATTRIBS, &maxVAOAttribs);
#endif
#ifdef GL_MAX_DRAW_BUFFERS
        glGetIntegerv(GL_MAX_DRAW_BUFFERS, &maxDrawBuffers);
#endif
        LOGI("GLCaps", QString("MaxTextureSize=%1 Cube=%2 3D=%3 TexUnits=%4 FragTex=%5 VertTex=%6 Attribs=%7 DrawBuffers=%8")
             .arg(maxTexSize).arg(maxCubeTexSize).arg(max3DTexSize).arg(maxTexUnits)
             .arg(maxFragTexUnits).arg(maxVertTexUnits).arg(maxVAOAttribs).arg(maxDrawBuffers));
#ifdef GL_NUM_EXTENSIONS
        if (xf) {
            GLint numExt = 0;
            xf->glGetIntegerv(GL_NUM_EXTENSIONS, &numExt);
            LOGI("GLCaps", QString("Extensions: %1").arg(numExt));
            int printed = 0;
            for (GLint i = 0; i < numExt; ++i) {
                const char* ext = reinterpret_cast<const char*>(xf->glGetStringi(GL_EXTENSIONS, i));
                if (!ext) continue;
                if (printed < 64) {
                    LOGD("GLExt", QString::fromUtf8(ext));
                    printed++;
                }
            }
            if (numExt > printed) {
                LOGD("GLExt", QString("... (%1 weitere)").arg(numExt - printed));
            }
        }
#endif
    }

    void generateSphere(std::vector<float>& vertices,
                        std::vector<uint32_t>& indices,
                        float radius,
                        int latCount,
                        int lonCount)
    {
        vertices.clear();
        indices.clear();
        vertices.reserve((latCount + 1) * (lonCount + 1) * 8);
        indices.reserve(latCount * lonCount * 6);
        const float PI = float(M_PI);
        const float TWO_PI = 2.0f * PI;
        for (int i = 0; i <= latCount; ++i) {
            float v = float(i) / float(latCount);
            float phi = v * PI;
            float sinPhi = std::sin(phi);
            float cosPhi = std::cos(phi);
            for (int j = 0; j <= lonCount; ++j) {
                float u = float(j) / float(lonCount);
                float theta = u * TWO_PI;
                float sinTheta = std::sin(theta);
                float cosTheta = std::cos(theta);
                float x = radius * sinPhi * cosTheta;
                float y = radius * cosPhi;
                float z = radius * sinPhi * sinTheta;
                QVector3D pos(x, y, z);
                QVector3D n = pos.normalized();
                QVector2D uv(1.0f - u, v);
                vertices.push_back(pos.x());
                vertices.push_back(pos.y());
                vertices.push_back(pos.z());
                vertices.push_back(n.x());
                vertices.push_back(n.y());
                vertices.push_back(n.z());
                vertices.push_back(uv.x());
                vertices.push_back(uv.y());
            }
        }
        auto idx = [&](int i, int j){ return i * (lonCount + 1) + j; };
        for (int i = 0; i < latCount; ++i) {
            for (int j = 0; j < lonCount; ++j) {
                uint32_t i0 = idx(i,     j);
                uint32_t i1 = idx(i+1,   j);
                uint32_t i2 = idx(i+1, j+1);
                uint32_t i3 = idx(i,   j+1);
                indices.push_back(i0); indices.push_back(i1); indices.push_back(i2);
                indices.push_back(i0); indices.push_back(i2); indices.push_back(i3);
            }
        }
    }

    void createTexture() {
        PerfTimer pt("BootGL", "createTexture");
        QImage img;
        if (QFile::exists(gCfg.envTexturePath)) {
            QImage src(gCfg.envTexturePath);
            if (!src.isNull()) {
                img = src.convertToFormat(QImage::Format_RGBA8888);
                LOGI("Texture", QString("Geladen: %1 (%2x%3)")
                    .arg(gCfg.envTexturePath).arg(img.width()).arg(img.height()));
            } else {
                LOGW("Texture", "Bild existiert aber konnte nicht geladen werden, fallback.");
            }
        }
        if (img.isNull()) {
            img = makeChecker(1024, 512, gCfg.checkerTile);
            LOGI("Texture", "Checker-Textur generiert.");
        }
        glGenTextures(1, &m_tex);
        glBindTexture(GL_TEXTURE_2D, m_tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, img.width(), img.height(), 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, img.constBits());
        glGenerateMipmap(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, 0);
        logGLErrors("createTexture");
    }

    QImage makeChecker(int w, int h, int tile) {
        QImage im(w, h, QImage::Format_RGBA8888);
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                int cx = (x / tile) & 1;
                int cy = (y / tile) & 1;
                int c  = ((cx ^ cy) ? 220 : 60);
                im.setPixel(x, y, qRgba(c, c, c, 255));
            }
        }
        return im;
    }

    void showDiagnostics() {
        if (!m_diag) m_diag = new DiagnosticsDialog(this);
        QString s;
        s += "Diagnostics\n";
        s += "-----------\n";
        s += QString("Renderer: %1\n").arg(reinterpret_cast<const char*>(glGetString(GL_RENDERER)));
        s += QString("Version:  %1\n").arg(reinterpret_cast<const char*>(glGetString(GL_VERSION)));
        s += QString("Vendor:   %1\n").arg(reinterpret_cast<const char*>(glGetString(GL_VENDOR)));
        s += QString("GL Program: %1\n").arg(m_program);
        s += QString("VAO: %1 VBO: %2 EBO: %3\n").arg(m_vao).arg(m_vbo).arg(m_ebo);
        s += QString("IndexCount: %1\n").arg(m_indexCount);
        s += QString("Yaw: %1 Pitch: %2 Distance: %3\n").arg(m_yaw).arg(m_pitch).arg(m_distance);
        s += QString("Log file: %1\n").arg(gLog.path());
        m_diag->setText(s);
        m_diag->show();
    }

private:
    GLuint m_program;
    GLuint m_vao, m_vbo, m_ebo;
    GLuint m_tex;
    GLsizei m_indexCount;
    float m_radius;
    int   m_latitudes;
    int   m_longitudes;
    float m_yaw;
    float m_pitch;
    float m_distance;
    QPoint m_lastPos;
    QMatrix4x4 m_proj;
    DiagnosticsDialog* m_diag;
};

static void applyLoggerFromConfig() {
    gLog.setLevel(gCfg.logLevel);
    gLog.enableAnsi(gCfg.ansiConsole);
    gLog.enableJson(gCfg.jsonLogs);
    LOGI("Logger", QString("Level=%1 ANSI=%2 JSON=%3")
         .arg(levelName(gCfg.logLevel)).arg(gCfg.ansiConsole).arg(gCfg.jsonLogs));
}

static void dumpCommandLine(const QCoreApplication& app) {
    QStringList args = app.arguments();
    LOGI("Cmd", QString("Argumente (%1):").arg(args.size()));
    for (int i = 0; i < args.size(); ++i) {
        LOGD("Cmd", QString("arg[%1]=%2").arg(i).arg(args[i]));
    }
}

static void parseCommandLine(QCoreApplication& app) {
    QCommandLineParser parser;
    parser.setApplicationDescription("Earth Viewer (Qt/OpenGL)");
    parser.addHelpOption();
    QCommandLineOption optLog("log", "Log-Level (TRACE,DEBUG,INFO,WARN,ERROR)", "level");
    QCommandLineOption optAnsi("ansi", "ANSI Farben für Konsole (true/false)", "on");
    QCommandLineOption optJson("jsonlogs", "Logs als JSON-Zeilen (true/false)", "on");
    QCommandLineOption optGL("gl", "GL-Version Major.Minor", "ver");
    QCommandLineOption optCore("core", "Core Profile (true/false)", "on");
    parser.addOption(optLog);
    parser.addOption(optAnsi);
    parser.addOption(optJson);
    parser.addOption(optGL);
    parser.addOption(optCore);
    parser.process(app);
    if (parser.isSet(optLog)) {
        QString lvl = parser.value(optLog).toUpper();
        if (lvl == "TRACE") gCfg.logLevel = LogLevel::Trace;
        else if (lvl == "DEBUG") gCfg.logLevel = LogLevel::Debug;
        else if (lvl == "INFO") gCfg.logLevel = LogLevel::Info;
        else if (lvl == "WARN") gCfg.logLevel = LogLevel::Warn;
        else if (lvl == "ERROR") gCfg.logLevel = LogLevel::Error;
        else LOGW("Cmd", QString("Unbekanntes Log-Level: %1").arg(lvl));
    }
    if (parser.isSet(optAnsi)) {
        QString v = parser.value(optAnsi).toLower();
        gCfg.ansiConsole = (v == "true" || v == "1");
    }
    if (parser.isSet(optJson)) {
        QString v = parser.value(optJson).toLower();
        gCfg.jsonLogs = (v == "true" || v == "1");
    }
    if (parser.isSet(optGL)) {
        QString v = parser.value(optGL);
        QStringList parts = v.split('.');
        if (parts.size() >= 2) {
            gCfg.glMajor = parts[0].toInt();
            gCfg.glMinor = parts[1].toInt();
        } else {
            LOGW("Cmd", QString("GL-Version-Format ungültig: %1").arg(v));
        }
    }
    if (parser.isSet(optCore)) {
        QString v = parser.value(optCore).toLower();
        gCfg.coreProfile = (v == "true" || v == "1");
    }
    LOGI("Cmd", "Kommandozeile geparst und angewendet.");
}

static void dumpThreadInfo(const char* stage) {
    LOGI("Thread", QString("[%1] Qt::thread=%2 (id)")
         .arg(stage).arg(reinterpret_cast<quintptr>(QThread::currentThreadId())));
}

static void preAppBoot() {
    LOGI("Boot", "---- Pre-App Boot ----");
    gCfg.dumpEnv();
    gCfg.validate();
    applyLoggerFromConfig();
    dumpDefaultFormat("pre-apply");
    gCfg.applySurfaceFormat();
    dumpDefaultFormat("post-apply");
}

static void postAppBoot(QApplication& app) {
    LOGI("Boot", "---- Post-App Boot ----");
    dumpCommandLine(app);
    gBootDiag.runEarly();
    dumpThreadInfo("post-app");
    LOGI("Boot", QString("Qt ApplicationName=%1 OrgName=%2 OrgDomain=%3")
         .arg(QCoreApplication::applicationName())
         .arg(QCoreApplication::organizationName())
         .arg(QCoreApplication::organizationDomain()));
}

int main(int argc, char** argv) {
    preAppBoot();
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName("Earth Viewer");
    QCoreApplication::setOrganizationName("EarthTools");
    QCoreApplication::setOrganizationDomain("example.local");
    parseCommandLine(app);
    postAppBoot(app);
    EarthWidget w;
    w.setWindowTitle("Earth (Qt/OpenGL, Core Profile, Diagnostics & Logging)");
    w.resize(1024, 720);
    w.show();
    LOGI("App", "Anwendung gestartet.");
    int rc = app.exec();
    LOGI("App", QString("Anwendung beendet, rc=%1").arg(rc));
    return rc;
}

#include "earth.moc"

