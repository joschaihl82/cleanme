// main.cpp
// qclamrt: Qt6 tray + daemon scanner using libclamav
// Enhanced: auto-quarantine to /virus and QuickScan window with progress/ETA.
// Build:
//   g++ -std=c++17 main.cpp -o qclamrt `pkg-config --cflags --libs Qt6Widgets Qt6Core` -lclamav -pthread
//
// Notes:
// - Linux-specific (/proc).
// - Run daemon as root for memory scanning: sudo ./qclamrt --daemon
// - Prototype: harden IPC, quarantine, and privilege separation before production.

#include <QApplication>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QAction>
#include <QIcon>
#include <QTimer>
#include <QThread>
#include <QMutex>
#include <QMutexLocker>
#include <QDateTime>
#include <QFile>
#include <QDir>
#include <QTextStream>
#include <QStandardPaths>
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonArray>
#include <QDebug>
#include <QProcess>
#include <QFileInfo>
#include <QTemporaryFile>
#include <QCryptographicHash>
#include <QWidget>
#include <QVBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>

#include <atomic>
#include <thread>
#include <vector>
#include <string>
#include <sstream>
#include <fstream>
#include <iostream>
#include <optional>
#include <set>
#include <map>
#include <memory>
#include <chrono>
#include <functional>

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include <dirent.h>

#include <clamav.h>

// Compatibility fallback
#ifndef CL_SCAN_STDOPT
#define CL_SCAN_STDOPT 0
#endif

// ----------------------------- Utilities ------------------------------------

static QString nowIso() { return QDateTime::currentDateTime().toString(Qt::ISODate); }
static QString appDataDir() {
    QString d = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (d.isEmpty()) d = "/tmp/clamrt";
    QDir().mkpath(d);
    return d;
}
static QString logFilePath() { return QDir(appDataDir()).filePath("clamrt.log"); }
static void logAppend(const QString &line) {
    QString path = logFilePath();
    QFile f(path);
    if (!f.open(QIODevice::Append | QIODevice::Text)) return;
    QTextStream ts(&f);
    ts << line << "\n";
    f.close();
}
static QJsonObject loadConfig() {
    QString cfgPath = QDir(appDataDir()).filePath("config.json");
    QFile f(cfgPath);
    QJsonObject cfg;
    cfg["scan_interval_seconds"] = 300;
    cfg["memory_scan_enabled"] = false;
    cfg["max_memory_snapshot_bytes"] = 4 * 1024 * 1024;
    cfg["max_file_scan_size"] = 200 * 1024 * 1024;
    cfg["socket_path"] = "/tmp/clamrt.sock";
    cfg["quarantine_enabled"] = true;
    cfg["quarantine_dir"] = "/virus"; // default to /virus per request
    QJsonArray ex; ex.append("/proc"); ex.append("/sys"); ex.append("/dev"); ex.append("socket:");
    cfg["exclusions"] = ex;
    if (!f.exists()) {
        if (f.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QJsonDocument doc(cfg);
            f.write(doc.toJson(QJsonDocument::Indented));
            f.close();
        }
        return cfg;
    }
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return cfg;
    QByteArray data = f.readAll(); f.close();
    QJsonParseError err; QJsonDocument doc = QJsonDocument::fromJson(data, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) return cfg;
    QJsonObject obj = doc.object();
    for (auto it = obj.begin(); it != obj.end(); ++it) cfg[it.key()] = it.value();
    return cfg;
}

// ----------------------------- IPC classes ----------------------------------

class UnixSocketServer {
public:
    UnixSocketServer(const QString &path) : sockPath(path), listenFd(-1) {}
    ~UnixSocketServer(){ stop(); }
    bool start(std::function<void(int)> onClientConnected, QString &errOut) {
        stop();
        ::unlink(sockPath.toUtf8().constData());
        listenFd = socket(AF_UNIX, SOCK_STREAM, 0);
        if (listenFd < 0) { errOut = QString("socket() failed: %1").arg(strerror(errno)); return false; }
        struct sockaddr_un addr; memset(&addr,0,sizeof(addr)); addr.sun_family = AF_UNIX;
        QByteArray b = sockPath.toUtf8();
        if (b.size() >= (int)sizeof(addr.sun_path)) { errOut = "socket path too long"; ::close(listenFd); listenFd=-1; return false; }
        memcpy(addr.sun_path, b.constData(), b.size()+1);
        if (bind(listenFd, (struct sockaddr*)&addr, sizeof(addr)) < 0) { errOut = QString("bind() failed: %1").arg(strerror(errno)); ::close(listenFd); listenFd=-1; return false; }
        chmod(sockPath.toUtf8().constData(), 0660);
        if (listen(listenFd, 5) < 0) { errOut = QString("listen() failed: %1").arg(strerror(errno)); ::close(listenFd); listenFd=-1; return false; }
        acceptThread = std::thread([this,onClientConnected](){
            while (listenFd >= 0) {
                int client = accept(listenFd, nullptr, nullptr);
                if (client < 0) { if (errno==EINTR) continue; break; }
                onClientConnected(client);
            }
        });
        return true;
    }
    void stop() {
        if (listenFd >= 0) { ::close(listenFd); listenFd = -1; }
        if (!sockPath.isEmpty()) ::unlink(sockPath.toUtf8().constData());
        if (acceptThread.joinable()) acceptThread.join();
    }
private:
    QString sockPath; int listenFd; std::thread acceptThread;
};

class UnixSocketClient {
public:
    UnixSocketClient(): fd(-1) {}
    ~UnixSocketClient(){ disconnect(); }
    bool connectTo(const QString &path, QString &errOut) {
        disconnect();
        fd = socket(AF_UNIX, SOCK_STREAM, 0);
        if (fd < 0) { errOut = QString("socket() failed: %1").arg(strerror(errno)); return false; }
        struct sockaddr_un addr; memset(&addr,0,sizeof(addr)); addr.sun_family = AF_UNIX;
        QByteArray b = path.toUtf8();
        if (b.size() >= (int)sizeof(addr.sun_path)) { errOut = "socket path too long"; ::close(fd); fd=-1; return false; }
        memcpy(addr.sun_path, b.constData(), b.size()+1);
        if (::connect(fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) { errOut = QString("connect() failed: %1").arg(strerror(errno)); ::close(fd); fd=-1; return false; }
        int flags = fcntl(fd, F_GETFL, 0); fcntl(fd, F_SETFL, flags | O_NONBLOCK);
        return true;
    }
    void disconnect() { if (fd >= 0) { ::close(fd); fd = -1; } }
    bool sendJson(const QJsonObject &obj) {
        if (fd < 0) return false;
        QJsonDocument doc(obj); QByteArray line = doc.toJson(QJsonDocument::Compact) + "\n";
        ssize_t n = ::send(fd, line.constData(), line.size(), 0);
        return (n == (ssize_t)line.size());
    }
    std::vector<QJsonObject> readAvailable() {
        std::vector<QJsonObject> out;
        if (fd < 0) return out;
        char buf[4096];
        ssize_t n = ::recv(fd, buf, sizeof(buf)-1, 0);
        if (n <= 0) return out;
        buf[n] = '\0';
        buffer += QByteArray(buf, n);
        while (true) {
            int idx = buffer.indexOf('\n');
            if (idx < 0) break;
            QByteArray line = buffer.left(idx); buffer = buffer.mid(idx+1);
            QJsonParseError err; QJsonDocument doc = QJsonDocument::fromJson(line, &err);
            if (err.error == QJsonParseError::NoError && doc.isObject()) out.push_back(doc.object());
        }
        return out;
    }
    bool isConnected() const { return fd >= 0; }
private:
    int fd; QByteArray buffer;
};

// ----------------------------- ClamEngine -----------------------------------

class ClamEngine {
public:
    ClamEngine(): engine(nullptr), initialized(false) {}
    ~ClamEngine(){ cleanup(); }
    bool init(QString &errOut) {
        int ret = cl_init(CL_INIT_DEFAULT);
        if (ret != CL_SUCCESS) { errOut = QString("cl_init failed: %1").arg(cl_strerror(ret)); return false; }
        engine = cl_engine_new();
        if (!engine) { errOut = "cl_engine_new returned null"; return false; }
        unsigned int sigs = 0;
        ret = cl_load(NULL, engine, &sigs, CL_DB_STDOPT);
        if (ret != CL_SUCCESS) { errOut = QString("cl_load failed: %1").arg(cl_strerror(ret)); cl_engine_free(engine); engine=nullptr; return false; }
        ret = cl_engine_compile(engine);
        if (ret != CL_SUCCESS) { errOut = QString("cl_engine_compile failed: %1").arg(cl_strerror(ret)); cl_engine_free(engine); engine=nullptr; return false; }
        initialized = true; logAppend(QString("[%1] ClamAV engine initialized (%2 signatures)").arg(nowIso()).arg(sigs));
        return true;
    }
    void cleanup() { if (engine) { cl_engine_free(engine); engine = nullptr; } initialized = false; }
    std::pair<bool, QString> scanFilePath(const QString &path) {
        if (!engine) return {false, QString()};
        const char *virname = nullptr;
        int ret = cl_scanfile(path.toUtf8().constData(), &virname, nullptr, engine, CL_SCAN_STDOPT);
        if (ret == CL_VIRUS) return {true, QString::fromUtf8(virname)};
        return {false, QString()};
    }
    std::pair<bool, QString> scanBuffer(const QByteArray &buf) {
        if (!engine) return {false, QString()};
#if defined(HAVE_CL_SCANBUFFER)
        const char *virname = nullptr;
        int ret = cl_scanbuffer(reinterpret_cast<const unsigned char*>(buf.constData()), static_cast<unsigned long>(buf.size()), &virname, nullptr, engine, CL_SCAN_STDOPT);
        if (ret == CL_VIRUS) return {true, QString::fromUtf8(virname)};
        return {false, QString()};
#else
        QTemporaryFile tf(QDir::temp().filePath("clamrt-XXXXXX.bin"));
        if (!tf.open()) return {false, QString()};
        tf.write(buf); tf.flush(); QString tmpPath = tf.fileName(); tf.close();
        auto res = scanFilePath(tmpPath); QFile::remove(tmpPath); return res;
#endif
    }
    static void runFreshclamBackground() {
        logAppend(QString("[%1] Running freshclam (background)").arg(nowIso()));
        QProcess p; p.start("freshclam", QStringList());
        if (!p.waitForFinished(60*1000)) logAppend(QString("[%1] freshclam timed out or failed").arg(nowIso()));
        else logAppend(QString("[%1] freshclam finished").arg(nowIso()));
    }
private:
    struct cl_engine *engine; bool initialized;
};

// -------------------------- ProcessInspector --------------------------------

struct MemoryRegion { uintptr_t start; uintptr_t end; QString perms; QString pathname; };

class ProcessInspector {
public:
    std::vector<pid_t> listPids() {
        std::vector<pid_t> out; DIR *d = opendir("/proc"); if (!d) return out;
        struct dirent *ent;
        while ((ent = readdir(d)) != nullptr) {
            if (ent->d_type != DT_DIR) continue;
            bool allDigits = true;
            for (char *p = ent->d_name; *p; ++p) if (!isdigit(*p)) { allDigits = false; break; }
            if (!allDigits) continue;
            pid_t pid = static_cast<pid_t>(atoi(ent->d_name));
            if (pid > 0) out.push_back(pid);
        }
        closedir(d); return out;
    }
    std::optional<QString> readExePath(pid_t pid) {
        QString link = QString("/proc/%1/exe").arg(pid); char buf[4096];
        ssize_t n = readlink(link.toUtf8().constData(), buf, sizeof(buf)-1); if (n < 0) return std::nullopt; buf[n]='\0'; return QString::fromUtf8(buf);
    }
    std::vector<MemoryRegion> parseMaps(pid_t pid) {
        std::vector<MemoryRegion> regions; QString mapsPath = QString("/proc/%1/maps").arg(pid); QFile f(mapsPath);
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return regions;
        QTextStream ts(&f);
        while (!ts.atEnd()) {
            QString line = ts.readLine(); QStringList parts = line.split(' ', Qt::SkipEmptyParts);
            if (parts.size() < 5) continue;
            QString addr = parts[0]; QString perms = parts[1]; QString pathname;
            if (parts.size() >= 6) pathname = parts.mid(5).join(' ');
            QStringList addrs = addr.split('-'); if (addrs.size() != 2) continue;
            bool ok1=false, ok2=false; uintptr_t start = static_cast<uintptr_t>(addrs[0].toULongLong(&ok1,16));
            uintptr_t end = static_cast<uintptr_t>(addrs[1].toULongLong(&ok2,16)); if (!ok1||!ok2) continue;
            regions.push_back({start,end,perms,pathname});
        }
        f.close(); return regions;
    }
    std::vector<QString> listOpenFiles(pid_t pid) {
        std::vector<QString> out; QString fdDir = QString("/proc/%1/fd").arg(pid); QDir d(fdDir);
        if (!d.exists()) return out; QFileInfoList entries = d.entryInfoList(QDir::NoDotAndDotDot | QDir::AllEntries);
        for (const QFileInfo &fi : entries) {
            QString path = fi.absoluteFilePath(); char buf[4096]; ssize_t n = readlink(path.toUtf8().constData(), buf, sizeof(buf)-1);
            if (n < 0) continue; buf[n]='\0'; out.push_back(QString::fromUtf8(buf));
        }
        return out;
    }
    std::optional<QByteArray> readMemoryRegion(pid_t pid, const MemoryRegion &mr, qint64 maxBytes) {
        if (!mr.perms.contains('r')) return std::nullopt;
        QString memPath = QString("/proc/%1/mem").arg(pid); int fd = open(memPath.toUtf8().constData(), O_RDONLY);
        if (fd < 0) return std::nullopt;
        uintptr_t regionSize = mr.end - mr.start; qint64 toRead = static_cast<qint64>(regionSize);
        if (toRead <= 0) { close(fd); return std::nullopt; }
        if (toRead > maxBytes) toRead = maxBytes;
        QByteArray buf; buf.resize(static_cast<int>(toRead));
        ssize_t n = pread(fd, buf.data(), toRead, static_cast<off_t>(mr.start));
        if (n <= 0) { close(fd); return std::nullopt; }
        buf.resize(static_cast<int>(n)); close(fd); return buf;
    }
};

// ------------------------------- ScannerDaemon --------------------------------

class ScannerDaemon {
public:
    ScannerDaemon(const QJsonObject &cfg)
        : cfg(cfg),
          socketPath(cfg.value("socket_path").toString("/tmp/clamrt.sock")),
          scanInterval(cfg.value("scan_interval_seconds").toInt(300)),
          memoryScanEnabled(cfg.value("memory_scan_enabled").toBool(false)),
          maxMemorySnapshotBytes(cfg.value("max_memory_snapshot_bytes").toInt(4*1024*1024)),
          maxFileScanSize(cfg.value("max_file_scan_size").toInt(200*1024*1024)),
          quarantineEnabled(cfg.value("quarantine_enabled").toBool(true))
    {
        // Force quarantine dir to /virus per user request; create if missing
        quarantineDir = cfg.value("quarantine_dir").toString("/virus");
        if (quarantineDir.isEmpty()) quarantineDir = "/virus";
        QDir().mkpath(quarantineDir);
        QJsonArray arr = cfg.value("exclusions").toArray();
        for (const QJsonValue &v : arr) if (v.isString()) exclusions.push_back(v.toString());
    }
    ~ScannerDaemon(){ stop(); }

    bool start(QString &errOut) {
        if (running) return true;
        QString err;
        if (!engine.init(err)) logAppend(QString("[%1] ClamAV init failed: %2").arg(nowIso(), err));
        server = std::make_unique<UnixSocketServer>(socketPath);
        bool ok = server->start([this](int clientFd){ this->onClientConnected(clientFd); }, errOut);
        if (!ok) { server.reset(); return false; }
        running = true;
        mainThread = std::thread([this](){ this->mainLoop(); });
        logAppend(QString("[%1] Daemon started, socket=%2").arg(nowIso(), socketPath));
        broadcastStatus("idle", "Daemon started");
        return true;
    }

    void stop() {
        if (!running) return;
        running = false;
        { std::lock_guard<std::mutex> lk(mutex); cond.notify_all(); }
        if (mainThread.joinable()) mainThread.join();
        if (server) { server->stop(); server.reset(); }
        std::lock_guard<std::mutex> lk(clientMutex);
        for (int fd : clients) ::close(fd);
        clients.clear();
        engine.cleanup();
        logAppend(QString("[%1] Daemon stopped").arg(nowIso()));
    }

    void requestScanNow() { std::lock_guard<std::mutex> lk(mutex); scanRequested = true; cond.notify_all(); }
    void pause() { paused = true; broadcastStatus("paused", "Scanning paused by user"); }
    void resume() { paused = false; broadcastStatus("idle", "Resumed"); requestScanNow(); }

private:
    QJsonObject cfg;
    QString socketPath;
    int scanInterval;
    bool memoryScanEnabled;
    int maxMemorySnapshotBytes;
    int maxFileScanSize;
    bool quarantineEnabled;
    QString quarantineDir;
    std::vector<QString> exclusions;

    ClamEngine engine;
    std::unique_ptr<UnixSocketServer> server;
    std::atomic<bool> running{false};
    std::atomic<bool> paused{false};
    std::thread mainThread;
    std::mutex mutex;
    std::condition_variable cond;
    bool scanRequested = false;

    std::mutex clientMutex;
    std::set<int> clients;

    // Quickscan control
    std::atomic<bool> quickscanRunning{false};
    std::thread quickscanThread;

    void onClientConnected(int clientFd) {
        int flags = fcntl(clientFd, F_GETFL, 0); fcntl(clientFd, F_SETFL, flags | O_NONBLOCK);
        { std::lock_guard<std::mutex> lk(clientMutex); clients.insert(clientFd); }
        logAppend(QString("[%1] Client connected fd=%2").arg(nowIso()).arg(clientFd));
        std::thread([this, clientFd](){
            char buf[4096]; QByteArray accum;
            while (running) {
                ssize_t n = ::recv(clientFd, buf, sizeof(buf)-1, 0);
                if (n > 0) {
                    buf[n] = '\0'; accum.append(buf, n);
                    while (true) {
                        int idx = accum.indexOf('\n'); if (idx < 0) break;
                        QByteArray line = accum.left(idx); accum = accum.mid(idx+1);
                        QJsonParseError err; QJsonDocument doc = QJsonDocument::fromJson(line, &err);
                        if (err.error == QJsonParseError::NoError && doc.isObject()) handleClientMessage(clientFd, doc.object());
                    }
                } else if (n == 0) break;
                else { if (errno==EAGAIN||errno==EWOULDBLOCK) { std::this_thread::sleep_for(std::chrono::milliseconds(100)); continue; } else break; }
            }
            ::close(clientFd); { std::lock_guard<std::mutex> lk(clientMutex); clients.erase(clientFd); }
            logAppend(QString("[%1] Client disconnected fd=%2").arg(nowIso()).arg(clientFd));
        }).detach();
    }

    void handleClientMessage(int /*fd*/, const QJsonObject &msg) {
        QString type = msg.value("type").toString();
        if (type == "command") {
            QString cmd = msg.value("cmd").toString();
            if (cmd == "scan_now") requestScanNow();
            else if (cmd == "pause") pause();
            else if (cmd == "resume") resume();
            else if (cmd == "update_sigs") std::thread([](){ ClamEngine::runFreshclamBackground(); }).detach();
            else if (cmd == "quick_scan") {
                // start quickscan if not running
                if (!quickscanRunning.exchange(true)) {
                    quickscanThread = std::thread([this](){ this->runQuickScan(); });
                }
            }
        }
    }

    void broadcastJson(const QJsonObject &obj) {
        QByteArray line = QJsonDocument(obj).toJson(QJsonDocument::Compact) + "\n";
        std::lock_guard<std::mutex> lk(clientMutex);
        for (int fd : clients) { ssize_t n = ::send(fd, line.constData(), line.size(), 0); (void)n; }
    }

    void broadcastStatus(const QString &state, const QString &summary) {
        QJsonObject o; o["type"] = "status"; o["state"] = state; o["timestamp"] = nowIso(); o["summary"] = summary;
        broadcastJson(o);
    }

    void broadcastInfection(int pid, const QString &path, const QString &virus) {
        QJsonObject o; o["type"] = "infection"; o["pid"] = pid; o["path"] = path; o["virus"] = virus; o["timestamp"] = nowIso();
        broadcastJson(o);
    }

    void broadcastProgress(const QString &phase, int percent, int estimatedSeconds, int remainingSeconds) {
        QJsonObject o; o["type"] = "progress"; o["phase"] = phase; o["percent"] = percent;
        o["estimated_seconds"] = estimatedSeconds; o["remaining_seconds"] = remainingSeconds; o["timestamp"] = nowIso();
        broadcastJson(o);
    }

    bool isExcluded(const QString &path) {
        for (const QString &ex : exclusions) { if (ex.isEmpty()) continue; if (path.startsWith(ex)) return true; if (path.contains(ex)) return true; }
        return false;
    }

    bool quarantineFile(const QString &path, QString &outNewPath) {
        if (!quarantineEnabled) return false;
        QFileInfo fi(path); if (!fi.exists()) return false;
        QString base = fi.fileName(); QString ts = QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss");
        QString dest = QDir(quarantineDir).filePath(QString("%1.%2").arg(base, ts));
        if (QFile::rename(path, dest)) { outNewPath = dest; return true; }
        if (QFile::copy(path, dest)) { QFile::remove(path); outNewPath = dest; return true; }
        return false;
    }

    std::optional<QByteArray> readFileLimited(const QString &path, qint64 maxBytes) {
        QFile f(path); if (!f.open(QIODevice::ReadOnly)) return std::nullopt; qint64 size = f.size(); qint64 toRead = size; if (toRead > maxBytes) toRead = maxBytes;
        QByteArray buf = f.read(static_cast<int>(toRead)); f.close(); return buf;
    }

    // QuickScan: memory-focused, sends progress updates and infections as they are found.
    void runQuickScan() {
        logAppend(QString("[%1] QuickScan started").arg(nowIso()));
        broadcastStatus("scanning", "QuickScan (memory) started");
        ProcessInspector inspector;

        // Build list of readable memory regions across processes (limited)
        struct RegionRef { pid_t pid; MemoryRegion mr; };
        std::vector<RegionRef> regions;
        std::vector<pid_t> pids = inspector.listPids();
        for (pid_t pid : pids) {
            if (pid == 0 || pid == getpid()) continue;
            auto maps = inspector.parseMaps(pid);
            for (const MemoryRegion &mr : maps) {
                if (!mr.perms.contains('r')) continue;
                if (!mr.pathname.isEmpty() && isExcluded(mr.pathname)) continue;
                regions.push_back({pid, mr});
            }
        }

        int total = static_cast<int>(regions.size());
        if (total == 0) {
            broadcastProgress("quickscan", 100, 0, 0);
            broadcastStatus("idle", "QuickScan complete: no regions");
            quickscanRunning = false;
            logAppend(QString("[%1] QuickScan: no regions found").arg(nowIso()));
            return;
        }

        // Estimate: assume average 0.05s per region (conservative). Compute estimated seconds.
        double avgPerRegion = 0.05; // seconds
        int estimatedSeconds = static_cast<int>(total * avgPerRegion);
        int processed = 0;
        bool anyInfected = false;

        for (size_t i = 0; i < regions.size() && running; ++i) {
            if (!quickscanRunning) break; // allow cancellation in future
            const RegionRef &r = regions[i];
            // read snapshot (limited)
            auto bufOpt = inspector.readMemoryRegion(r.pid, r.mr, maxMemorySnapshotBytes);
            if (!bufOpt) {
                processed++;
                int percent = static_cast<int>((processed * 100) / total);
                int remaining = std::max(0, estimatedSeconds - static_cast<int>(processed * avgPerRegion));
                broadcastProgress("quickscan", percent, estimatedSeconds, remaining);
                continue;
            }
            auto res = engine.scanBuffer(*bufOpt);
            if (res.first) {
                anyInfected = true;
                QString regionDesc = r.mr.pathname.isEmpty() ? QString("anonymous@0x%1-0x%2").arg(QString::number(r.mr.start,16)).arg(QString::number(r.mr.end,16)) : r.mr.pathname;
                QString detail = QString("PID %1 memory %2 -> %3").arg(r.pid).arg(regionDesc).arg(res.second);
                broadcastInfection(r.pid, regionDesc, res.second);
                logAppend(QString("[%1] QuickScan infection: %2").arg(nowIso(), detail));
            }
            processed++;
            int percent = static_cast<int>((processed * 100) / total);
            int remaining = std::max(0, estimatedSeconds - static_cast<int>(processed * avgPerRegion));
            broadcastProgress("quickscan", percent, estimatedSeconds, remaining);
        }

        if (anyInfected) broadcastStatus("infected", "QuickScan found threats");
        else broadcastStatus("idle", "QuickScan complete: no threats");
        logAppend(QString("[%1] QuickScan finished").arg(nowIso()));
        quickscanRunning = false;
    }

    void mainLoop() {
        logAppend(QString("[%1] ScannerDaemon main loop starting").arg(nowIso()));
        broadcastStatus("idle", "Daemon started");
        ProcessInspector inspector;
        while (running) {
            { std::unique_lock<std::mutex> lk(mutex); if (!scanRequested) cond.wait_for(lk, std::chrono::seconds(scanInterval)); scanRequested = false; }
            if (!running) break; if (paused) continue;
            broadcastStatus("scanning", "Background scan started"); logAppend(QString("[%1] Scan cycle started").arg(nowIso()));
            std::set<QString> scannedFiles; std::set<QString> scannedMemoryHashes;
            bool anyInfected = false; std::vector<QString> infectedDetails;
            std::vector<pid_t> pids = inspector.listPids();
            for (pid_t pid : pids) {
                if (!running) break; if (pid==0) continue; if (pid==getpid()) continue;
                std::optional<QString> exeOpt = inspector.readExePath(pid); QString exePath = exeOpt ? *exeOpt : QString();
                std::vector<QString> openFiles = inspector.listOpenFiles(pid);
                for (const QString &fpath : openFiles) {
                    if (!running) break; if (isExcluded(fpath)) continue; if (!fpath.startsWith("/")) continue; if (scannedFiles.count(fpath)) continue;
                    QFileInfo fi(fpath); if (!fi.exists() || !fi.isFile()) { scannedFiles.insert(fpath); continue; }
                    qint64 size = fi.size();
                    if (size > maxFileScanSize) {
                        auto bufOpt = readFileLimited(fpath, 1024*1024);
                        if (bufOpt) {
                            auto res = engine.scanBuffer(*bufOpt);
                            if (res.first) {
                                anyInfected = true; QString detail = QString("PID %1 openfile %2 -> %3").arg(pid).arg(fpath).arg(res.second);
                                infectedDetails.push_back(detail); broadcastInfection(pid, fpath, res.second); logAppend(QString("[%1] Infection: %2").arg(nowIso(), detail));
                                QString newPath; if (quarantineFile(fpath, newPath)) logAppend(QString("[%1] Quarantined %2 -> %3").arg(nowIso(), fpath, newPath));
                            }
                        }
                        scannedFiles.insert(fpath); continue;
                    }
                    auto res = engine.scanFilePath(fpath);
                    if (res.first) {
                        anyInfected = true; QString detail = QString("PID %1 openfile %2 -> %3").arg(pid).arg(fpath).arg(res.second);
                        infectedDetails.push_back(detail); broadcastInfection(pid, fpath, res.second); logAppend(QString("[%1] Infection: %2").arg(nowIso(), detail));
                        QString newPath; if (quarantineFile(fpath, newPath)) logAppend(QString("[%1] Quarantined %2 -> %3").arg(nowIso(), fpath, newPath));
                    }
                    scannedFiles.insert(fpath);
                }
                if (!running) break;
                auto maps = inspector.parseMaps(pid);
                for (const MemoryRegion &mr : maps) {
                    if (!running) break; if (mr.pathname.isEmpty()) continue; QString path = mr.pathname;
                    if (isExcluded(path)) continue; if (!path.startsWith("/")) continue; if (scannedFiles.count(path)) continue;
                    QFileInfo fi(path); if (!fi.exists() || !fi.isFile()) { scannedFiles.insert(path); continue; }
                    auto res = engine.scanFilePath(path);
                    if (res.first) {
                        anyInfected = true; QString detail = QString("PID %1 mapped %2 -> %3").arg(pid).arg(path).arg(res.second);
                        infectedDetails.push_back(detail); broadcastInfection(pid, path, res.second); logAppend(QString("[%1] Infection: %2").arg(nowIso(), detail));
                        QString newPath; if (quarantineFile(path, newPath)) logAppend(QString("[%1] Quarantined %2 -> %3").arg(nowIso(), path, newPath));
                    }
                    scannedFiles.insert(path);
                }
                if (!running) break;
                if (memoryScanEnabled) {
                    for (const MemoryRegion &mr : maps) {
                        if (!running) break; if (!mr.perms.contains('r')) continue; uintptr_t regionSize = mr.end - mr.start; if (regionSize==0) continue;
                        if (!mr.pathname.isEmpty() && isExcluded(mr.pathname)) continue;
                        auto bufOpt = inspector.readMemoryRegion(pid, mr, maxMemorySnapshotBytes);
                        if (!bufOpt) continue; QByteArray &buf = *bufOpt;
                        QByteArray sample = buf.left(64) + buf.right(64); QByteArray hash = QCryptographicHash::hash(sample, QCryptographicHash::Sha1);
                        QString memKey = QString("%1:%2").arg(buf.size()).arg(QString(hash.toHex()));
                        if (scannedMemoryHashes.count(memKey)) continue; scannedMemoryHashes.insert(memKey);
                        auto res = engine.scanBuffer(buf);
                        if (res.first) {
                            anyInfected = true; QString regionDesc = mr.pathname.isEmpty() ? QString("anonymous@0x%1-0x%2").arg(QString::number(mr.start,16)).arg(QString::number(mr.end,16)) : mr.pathname;
                            QString detail = QString("PID %1 memory %2 -> %3").arg(pid).arg(regionDesc).arg(res.second);
                            infectedDetails.push_back(detail); broadcastInfection(pid, regionDesc, res.second); logAppend(QString("[%1] Infection: %2").arg(nowIso(), detail));
                        }
                    }
                }
            } // end pids
            if (anyInfected) {
                broadcastStatus("infected", QString("Threats found: %1").arg(infectedDetails.size()));
                for (const QString &d : infectedDetails) logAppend(QString("[%1] %2").arg(nowIso(), d));
            } else {
                broadcastStatus("idle", "Scan complete: no threats found");
                logAppend(QString("[%1] Scan complete: no threats").arg(nowIso()));
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        } // end while
        logAppend(QString("[%1] ScannerDaemon main loop exiting").arg(nowIso()));
    }
};

// ----------------------------- QuickScanWindow (UI) --------------------------

class QuickScanWindow : public QWidget {
    Q_OBJECT
public:
    QuickScanWindow(QWidget *parent = nullptr) : QWidget(parent) {
        setWindowTitle("clamrt QuickScan");
        setWindowFlags(windowFlags() & ~Qt::WindowMinMaxButtonsHint);
        QVBoxLayout *l = new QVBoxLayout(this);
        statusLabel = new QLabel("Idle", this);
        progressBar = new QProgressBar(this);
        progressBar->setRange(0, 100);
        estimatedLabel = new QLabel("Estimated: --", this);
        remainingLabel = new QLabel("Remaining: --", this);
        QPushButton *closeBtn = new QPushButton("Close", this);
        connect(closeBtn, &QPushButton::clicked, this, &QuickScanWindow::close);
        l->addWidget(statusLabel);
        l->addWidget(progressBar);
        l->addWidget(estimatedLabel);
        l->addWidget(remainingLabel);
        l->addWidget(closeBtn);
        setLayout(l);
        resize(360, 140);
    }

public slots:
    void updateProgress(int percent, int estimatedSeconds, int remainingSeconds, const QString &phase) {
        progressBar->setValue(percent);
        statusLabel->setText(QString("%1 (%2%)").arg(phase).arg(percent));
        estimatedLabel->setText(QString("Estimated: %1 s").arg(estimatedSeconds));
        remainingLabel->setText(QString("Remaining: %1 s").arg(remainingSeconds));
    }

private:
    QLabel *statusLabel;
    QProgressBar *progressBar;
    QLabel *estimatedLabel;
    QLabel *remainingLabel;
};

// ----------------------------- TrayApp (client UI) ----------------------------

class TrayApp : public QObject {
    Q_OBJECT
public:
    TrayApp(const QJsonObject &cfg, QObject *parent = nullptr)
        : QObject(parent), cfg(cfg), client(new UnixSocketClient()), reconnectTimer(new QTimer(this)), quickWindow(nullptr)
    {
        socketPath = cfg.value("socket_path").toString("/tmp/clamrt.sock");
        setupTray();
        connect(reconnectTimer, &QTimer::timeout, this, &TrayApp::tryConnect);
        reconnectTimer->start(2000);
        tryConnect();

        groupFlushTimer = new QTimer(this);
        groupFlushTimer->setInterval(5000);
        connect(groupFlushTimer, &QTimer::timeout, this, &TrayApp::flushGroupedInfections);
        groupFlushTimer->start();
    }

    ~TrayApp() {
        if (client) { client->disconnect(); delete client; client = nullptr; }
        if (trayIcon) { trayIcon->hide(); delete trayIcon; trayIcon = nullptr; }
        if (quickWindow) delete quickWindow;
    }

private slots:
    void tryConnect() {
        if (client->isConnected()) {
            auto msgs = client->readAvailable();
            for (const QJsonObject &m : msgs) handleMessage(m);
            return;
        }
        QString err;
        if (client->connectTo(socketPath, err)) {
            logAppend(QString("[%1] Tray connected to daemon socket %2").arg(nowIso(), socketPath));
            trayIcon->showMessage("clamrt", "Connected to background scanner", QSystemTrayIcon::Information, 2000);
            QJsonObject cmd; cmd["type"] = "command"; cmd["cmd"] = "status_request"; client->sendJson(cmd);
        } else {
            static int attempts = 0;
            if ((attempts++ % 30) == 0) logAppend(QString("[%1] Tray failed to connect: %2").arg(nowIso(), err));
        }
    }

    void handleMessage(const QJsonObject &m) {
        QString type = m.value("type").toString();
        if (type == "status") {
            QString state = m.value("state").toString();
            QString summary = m.value("summary").toString();
            if (state == "scanning") { setTrayStateScanning(); showTransient("clamrt", "Background scan started", QSystemTrayIcon::Information, 1500); }
            else if (state == "idle") { setTrayStateClean(); showTransient("clamrt", summary.isEmpty() ? "Idle" : summary, QSystemTrayIcon::Information, 3000); }
            else if (state == "infected") { setTrayStateInfected(); showCritical("clamrt - Threat", summary.isEmpty() ? "Threat detected" : summary, 10000); }
            else if (state == "paused") { setTrayStatePaused(); showTransient("clamrt", "Scanning paused", QSystemTrayIcon::Information, 3000); }
        } else if (type == "infection") {
            int pid = m.value("pid").toInt();
            QString path = m.value("path").toString();
            QString virus = m.value("virus").toString();
            QString msg = QString("PID %1: %2 -> %3").arg(pid).arg(path).arg(virus);
            { QMutexLocker locker(&groupMutex); groupedInfections.push_back(msg); lastInfectionTime = QDateTime::currentDateTime(); }
            showCriticalRateLimited("clamrt - Infection", msg, 10000);
            logAppend(QString("[%1] Infection event: %2").arg(nowIso(), msg));
        } else if (type == "progress") {
            QString phase = m.value("phase").toString();
            int percent = m.value("percent").toInt();
            int estimated = m.value("estimated_seconds").toInt();
            int remaining = m.value("remaining_seconds").toInt();
            // Update quickscan window if visible
            if (quickWindow) quickWindow->updateProgress(percent, estimated, remaining, phase);
        }
    }

    void onPauseResume() {
        if (!client->isConnected()) { trayIcon->showMessage("clamrt", "Not connected to daemon", QSystemTrayIcon::Warning, 2000); return; }
        if (!paused) {
            QJsonObject cmd; cmd["type"] = "command"; cmd["cmd"] = "pause"; client->sendJson(cmd);
            pauseAction->setText("Resume scanning"); paused = true; trayIcon->showMessage("clamrt", "Scanning paused", QSystemTrayIcon::Information, 2000);
        } else {
            QJsonObject cmd; cmd["type"] = "command"; cmd["cmd"] = "resume"; client->sendJson(cmd);
            pauseAction->setText("Pause scanning"); paused = false; trayIcon->showMessage("clamrt", "Resuming scanning", QSystemTrayIcon::Information, 2000);
        }
    }

    void onScanNow() {
        if (!client->isConnected()) { trayIcon->showMessage("clamrt", "Not connected to daemon", QSystemTrayIcon::Warning, 2000); return; }
        QJsonObject cmd; cmd["type"] = "command"; cmd["cmd"] = "scan_now"; client->sendJson(cmd);
        trayIcon->showMessage("clamrt", "Manual scan requested", QSystemTrayIcon::Information, 2000);
    }

    void onUpdateSigs() {
        if (!client->isConnected()) { trayIcon->showMessage("clamrt", "Not connected to daemon", QSystemTrayIcon::Warning, 2000); return; }
        QJsonObject cmd; cmd["type"] = "command"; cmd["cmd"] = "update_sigs"; client->sendJson(cmd);
        trayIcon->showMessage("clamrt", "Updating signatures (daemon)", QSystemTrayIcon::Information, 2000);
    }

    void onQuickScan() {
        if (!client->isConnected()) { trayIcon->showMessage("clamrt", "Not connected to daemon", QSystemTrayIcon::Warning, 2000); return; }
        if (!quickWindow) quickWindow = new QuickScanWindow();
        quickWindow->show();
        quickWindow->raise();
        quickWindow->activateWindow();
        QJsonObject cmd; cmd["type"] = "command"; cmd["cmd"] = "quick_scan"; client->sendJson(cmd);
        trayIcon->showMessage("clamrt", "QuickScan requested (memory)", QSystemTrayIcon::Information, 2000);
    }

    void onOpenLog() { QProcess::startDetached("xdg-open", QStringList{logFilePath()}); }
    void onQuit() { qApp->quit(); }

    void flushGroupedInfections() {
        QMutexLocker locker(&groupMutex);
        if (groupedInfections.empty()) return;
        if (lastInfectionTime.msecsTo(QDateTime::currentDateTime()) < 5000) return;
        QStringList list;
        for (const QString &s : groupedInfections) list << s;
        int count = list.size();
        QString summary;
        if (count <= 3) summary = list.join("\n");
        else summary = QString("%1 threats: %2, %3, %4...").arg(count).arg(list.value(0)).arg(list.value(1)).arg(list.value(2));
        setTrayStateInfected();
        showCritical("clamrt - Threats detected", summary, 10000);
        groupedInfections.clear();
    }

    void onMessageClicked() { QProcess::startDetached("xdg-open", QStringList{logFilePath()}); }

private:
    QJsonObject cfg;
    QString socketPath;
    UnixSocketClient *client;
    QSystemTrayIcon *trayIcon = nullptr;
    QMenu *menu = nullptr;
    QAction *pauseAction = nullptr;
    QAction *scanNowAction = nullptr;
    QAction *updateAction = nullptr;
    QAction *quickAction = nullptr;
    QAction *openLogAction = nullptr;
    QAction *quitAction = nullptr;
    QTimer *reconnectTimer;
    QTimer *groupFlushTimer;
    bool paused = false;

    QuickScanWindow *quickWindow;

    QMutex groupMutex;
    std::vector<QString> groupedInfections;
    QDateTime lastInfectionTime;

    QMutex rateMutex;
    QDateTime lastCriticalShown;

    void setupTray() {
        trayIcon = new QSystemTrayIcon();
        QIcon idleIcon = QIcon::fromTheme("emblem-default");
        if (idleIcon.isNull()) { QPixmap p(64,64); p.fill(Qt::gray); idleIcon = QIcon(p); }
        trayIcon->setIcon(idleIcon);
        trayIcon->setToolTip("clamrt - background scanner");

        menu = new QMenu();
        pauseAction = new QAction("Pause scanning"); connect(pauseAction, &QAction::triggered, this, &TrayApp::onPauseResume); menu->addAction(pauseAction);
        scanNowAction = new QAction("Scan now"); connect(scanNowAction, &QAction::triggered, this, &TrayApp::onScanNow); menu->addAction(scanNowAction);
        updateAction = new QAction("Update signatures"); connect(updateAction, &QAction::triggered, this, &TrayApp::onUpdateSigs); menu->addAction(updateAction);
        quickAction = new QAction("QuickScan (memory)"); connect(quickAction, &QAction::triggered, this, &TrayApp::onQuickScan); menu->addAction(quickAction);
        openLogAction = new QAction("Open log"); connect(openLogAction, &QAction::triggered, this, &TrayApp::onOpenLog); menu->addAction(openLogAction);
        menu->addSeparator();
        quitAction = new QAction("Quit"); connect(quitAction, &QAction::triggered, this, &TrayApp::onQuit); menu->addAction(quitAction);

        trayIcon->setContextMenu(menu);
        connect(trayIcon, &QSystemTrayIcon::messageClicked, this, &TrayApp::onMessageClicked);
        trayIcon->show();
    }

    void setTrayStateClean() { trayIcon->setIcon(QIcon::fromTheme("emblem-default")); }
    void setTrayStateScanning() { trayIcon->setIcon(QIcon::fromTheme("system-run")); }
    void setTrayStateInfected() { trayIcon->setIcon(QIcon::fromTheme("dialog-warning")); }
    void setTrayStatePaused() { trayIcon->setIcon(QIcon::fromTheme("media-playback-pause")); }

    void showTransient(const QString &title, const QString &msg, QSystemTrayIcon::MessageIcon icon, int timeout) { trayIcon->showMessage(title, msg, icon, timeout); }
    void showCritical(const QString &title, const QString &msg, int timeout) { trayIcon->showMessage(title, msg, QSystemTrayIcon::Critical, timeout); }

    void showCriticalRateLimited(const QString &title, const QString &msg, int timeout) {
        QMutexLocker locker(&rateMutex);
        QDateTime now = QDateTime::currentDateTime();
        if (lastCriticalShown.isValid() && lastCriticalShown.secsTo(now) < 10) return;
        lastCriticalShown = now;
        trayIcon->showMessage(title, msg, QSystemTrayIcon::Critical, timeout);
    }
};

// ------------------------------- main --------------------------------------

int main(int argc, char *argv[]) {
    bool runDaemon = false;
    for (int i=1;i<argc;++i) {
        QString a = QString::fromUtf8(argv[i]);
        if (a == "--daemon") runDaemon = true;
        if (a == "--help" || a == "-h") { std::cout << "Usage: " << argv[0] << " [--daemon]\n"; return 0; }
    }

    QJsonObject cfg = loadConfig();

    if (runDaemon) {
        QString err;
        ScannerDaemon daemon(cfg);
        if (!daemon.start(err)) { std::cerr << "Failed to start daemon: " << err.toStdString() << "\n"; return 1; }
        logAppend(QString("[%1] Daemon running (pid=%2)").arg(nowIso()).arg(getpid()));
        // Keep process alive
        while (true) pause();
        daemon.stop();
        return 0;
    } else {
        QApplication app(argc, argv);
        app.setQuitOnLastWindowClosed(false);
        QString lockPath = QDir(appDataDir()).filePath("tray.lock");
        QFile lockFile(lockPath);
        if (lockFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) { QTextStream ts(&lockFile); ts << getpid() << "\n"; lockFile.close(); }
        TrayApp tray(cfg);
        return app.exec();
    }
}

#include "clamrt.moc"



