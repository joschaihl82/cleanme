#include <QApplication>
#include <QMainWindow>
#include <QToolBar>
#include <QLineEdit>
#include <QAction>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QCryptographicHash>
#include <QMimeDatabase>
#include <QEventLoop>
#include <QQueue>
#include <QSet>
#include <QSplitter>
#include <QListWidget>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QStatusBar>
#include <QShortcut>
#include <QKeySequence>
#include <QCompleter>
#include <QStringListModel>
#include <QMenu>
#include <QClipboard>
#include <QInputDialog>
#include <QTextStream>
#include <QDateTime>
#include <QTimer>
#include <QByteArray>
#include <QStandardPaths>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QMouseEvent>
#include <QDialog>
#include <QTextEdit>
#include <QProgressBar>
#include <QDialogButtonBox>
#include <QProcess>
#include <QElapsedTimer>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QNetworkProxy>
#include <QMap>
#include <QUrl>
#include <QBuffer>
#include <QIODevice>
#include <QRegularExpression>
#include <QWebEngineView>
#include <QWebEnginePage>
#include <QWebEngineProfile>
#include <QWebEngineUrlScheme>
#include <QWebEngineUrlSchemeHandler>
#include <QWebEngineUrlRequestJob>
#include <QWebEngineDownloadItem>
#include <QWebEngineSettings>
#include <QTabWidget>

static QString appDataDir() {
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (base.isEmpty()) base = QDir::homePath() + "/.offline_browser";
    QDir().mkpath(base);
    return base;
}
static QString cacheMirrorDir() { QString d = appDataDir() + "/mirror"; QDir().mkpath(d); return d; }
static QString cacheMetaDir()  { QString d = appDataDir() + "/meta";   QDir().mkpath(d); return d; }
static QString storageDir()     { QString d = appDataDir() + "/storage";QDir().mkpath(d); return d; }
static QString historyFile()    { return appDataDir() + "/history.txt"; }
static QString bookmarksFile()  { return appDataDir() + "/bookmarks.json"; }
static QString sessionFile()    { return appDataDir() + "/session.json"; }
static QString downloadsDir()   { QString d = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation); if (d.isEmpty()) d = appDataDir() + "/downloads"; QDir().mkpath(d); return d; }
static QString torConfigFile()  { return appDataDir() + "/tor_status.json"; }

struct CacheStats {
    qint64 hits = 0;
    qint64 misses = 0;
    qint64 writes = 0;
    void reset() { hits = misses = writes = 0; }
};

class CacheIndex {
public:
    CacheIndex() { load(); }
    ~CacheIndex() { save(); }
    struct Entry {
        QString etag;
        QString lastModified;
        QString mime;
        qint64  size = 0;
        QDateTime cachedAt;
    };
    void set(const QUrl& url, const Entry& e) {
        index[url.toString()] = e;
        dirty = true;
    }
    bool get(const QUrl& url, Entry* out) const {
        auto it = index.constFind(url.toString());
        if (it == index.constEnd()) return false;
        if (out) *out = it.value();
        return true;
    }
    void save() {
        if (!dirty) return;
        QJsonObject root;
        for (auto it = index.cbegin(); it != index.cend(); ++it) {
            const Entry& e = it.value();
            QJsonObject o;
            o["etag"] = e.etag;
            o["lastModified"] = e.lastModified;
            o["mime"] = e.mime;
            o["size"] = static_cast<double>(e.size);
            o["cachedAt"] = e.cachedAt.toUTC().toString(Qt::ISODate);
            root[it.key()] = o;
        }
        QFile f(cacheMetaDir() + "/cache_index.json");
        if (f.open(QIODevice::WriteOnly)) {
            f.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
            f.close();
            dirty = false;
        }
    }
    void load() {
        QFile f(cacheMetaDir() + "/cache_index.json");
        if (!f.exists() || !f.open(QIODevice::ReadOnly)) return;
        QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
        f.close();
        if (!doc.isObject()) return;
        QJsonObject root = doc.object();
        for (auto it = root.begin(); it != root.end(); ++it) {
            QJsonObject o = it.value().toObject();
            Entry e;
            e.etag = o["etag"].toString();
            e.lastModified = o["lastModified"].toString();
            e.mime = o["mime"].toString();
            e.size = static_cast<qint64>(o["size"].toDouble());
            e.cachedAt = QDateTime::fromString(o["cachedAt"].toString(), Qt::ISODate);
            index[it.key()] = e;
        }
        dirty = false;
    }
private:
    QMap<QString, Entry> index;
    bool dirty = false;
};

class TorStatusDialog : public QDialog {
    Q_OBJECT
public:
    explicit TorStatusDialog(QWidget* parent = nullptr) : QDialog(parent) {
        setWindowTitle("Tor-Status");
        setModal(true);
        resize(600, 400);
        auto* layout = new QVBoxLayout(this);
        logView = new QTextEdit(this);
        logView->setReadOnly(true);
        progress = new QProgressBar(this);
        progress->setRange(0, 0);
        statusLabel = new QLabel("Starte Tor...", this);
        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        layout->addWidget(statusLabel);
        layout->addWidget(progress);
        layout->addWidget(logView);
        layout->addWidget(buttons);
    }
    void appendLog(const QString& line) { logView->append(line); }
    void setConnected(bool ok) {
        if (ok) {
            statusLabel->setText("Tor verbunden (SOCKS5 127.0.0.1:9050).");
            progress->setRange(0,1);
            progress->setValue(1);
        } else {
            statusLabel->setText("Tor nicht verbunden.");
            progress->setRange(0,1);
            progress->setValue(0);
        }
    }
private:
    QTextEdit* logView = nullptr;
    QProgressBar* progress = nullptr;
    QLabel* statusLabel = nullptr;
};

class TorController : public QObject {
    Q_OBJECT
public:
    explicit TorController(QObject* parent = nullptr) : QObject(parent) { loadState(); }
    ~TorController() override {
        saveState();
        if (process && process->state() != QProcess::NotRunning) {
            process->kill();
            process->waitForFinished(1000);
        }
    }
    void setStatusDialog(TorStatusDialog* dlg) { statusDlg = dlg; }
    bool isRunning() const { return process && process->state() != QProcess::NotRunning; }
    bool socksReady() const { return connected; }
    QNetworkProxy socksProxy() const { return QNetworkProxy(QNetworkProxy::Socks5Proxy, "127.0.0.1", 9050); }
public slots:
    void startTor() {
        if (isRunning()) { if (statusDlg) statusDlg->appendLog("Tor läuft bereits."); return; }
        connected = false;
        ensureProcess();
        if (!process) return;
        statusLog("Starte Tor-Prozess...");
#ifdef Q_OS_WIN
        QString torCmd = "tor.exe";
#else
        QString torCmd = "tor";
#endif
        QStringList args;
        process->setProgram(torCmd);
        process->setArguments(args);
        process->setProcessChannelMode(QProcess::MergedChannels);
        process->start();
        if (!process->waitForStarted(5000)) { statusLog("Tor konnte nicht gestartet werden."); if (statusDlg) statusDlg->setConnected(false); return; }
        statusLog("Tor gestartet. Warte auf SOCKS-Listener...");
        connect(process, &QProcess::readyReadStandardOutput, this, &TorController::onReadyRead);
        connect(process, &QProcess::readyReadStandardError, this, &TorController::onReadyRead);
        connect(process, QOverload<int,QProcess::ExitStatus>::of(&QProcess::finished), this, &TorController::onExited);
        QTimer::singleShot(1000, this, &TorController::checkSocks);
    }
    void stopTor() {
        if (!isRunning()) { statusLog("Tor ist nicht gestartet."); return; }
        statusLog("Beende Tor...");
        process->terminate();
        if (!process->waitForFinished(5000)) process->kill();
        connected = false;
        if (statusDlg) statusDlg->setConnected(false);
    }
private slots:
    void onReadyRead() {
        QString out = QString::fromUtf8(process->readAll());
        for (const QString& line : out.split('\n')) {
            if (line.trimmed().isEmpty()) continue;
            statusLog(line.trimmed());
            if (line.contains("Bootstrapped", Qt::CaseInsensitive) && line.contains("100%")) {
                connected = true;
                if (statusDlg) statusDlg->setConnected(true);
            }
        }
    }
    void onExited(int code, QProcess::ExitStatus st) {
        Q_UNUSED(code); Q_UNUSED(st);
        statusLog("Tor-Prozess beendet.");
        connected = false;
        if (statusDlg) statusDlg->setConnected(false);
    }
    void checkSocks() {
        if (!isRunning()) return;
        if (!connected) QTimer::singleShot(1500, this, &TorController::checkSocks);
    }
private:
    QProcess* process = nullptr;
    TorStatusDialog* statusDlg = nullptr;
    bool connected = false;
    bool autostart = false;
    void ensureProcess() { if (!process) process = new QProcess(this); }
    void statusLog(const QString& line) { if (statusDlg) statusDlg->appendLog(line); }
    void loadState() {
        QFile f(torConfigFile());
        if (!f.exists() || !f.open(QIODevice::ReadOnly)) return;
        QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
        f.close();
        if (!doc.isObject()) return;
        QJsonObject o = doc.object();
        autostart = o["autostart"].toBool(false);
    }
    void saveState() const {
        QJsonObject o;
        o["autostart"] = autostart;
        QFile f(torConfigFile());
        if (f.open(QIODevice::WriteOnly)) {
            f.write(QJsonDocument(o).toJson(QJsonDocument::Compact));
            f.close();
        }
    }
};

class CacheHandler : public QWebEngineUrlSchemeHandler {
    Q_OBJECT
public:
    explicit CacheHandler(QObject *parent = nullptr) : QWebEngineUrlSchemeHandler(parent) { basePath = cacheMirrorDir(); }
    void setForceOffline(bool on) { forceOffline = on; }
    bool forceOfflineMode() const { return forceOffline; }
    void setUseSocksProxy(bool on) { useSocks = on; }
    void setSocksProxy(const QNetworkProxy& p) { socks = p; }
    void requestStarted(QWebEngineUrlRequestJob *job) override {
        const QUrl req = job->requestUrl();
        const QByteArray enc = QByteArray::fromPercentEncoding(req.path().toUtf8());
        const QUrl original(QString::fromUtf8(enc));
        QString mime;
        QByteArray data = loadCached(original, &mime);
        if (!data.isEmpty()) {
            stats.hits++;
            auto* buf = new QBuffer(job);
            buf->setData(data);
            buf->open(QIODevice::ReadOnly);
            job->reply(mime.toUtf8(), buf);
            return;
        }
        stats.misses++;
        if (!forceOffline) {
            auto *nam = new QNetworkAccessManager(job);
            if (useSocks) nam->setProxy(socks);
            QNetworkRequest reqNet(original);
            CacheIndex::Entry idx;
            if (index.get(original, &idx)) {
                if (!idx.etag.isEmpty()) reqNet.setRawHeader("If-None-Match", idx.etag.toUtf8());
                if (!idx.lastModified.isEmpty()) reqNet.setRawHeader("If-Modified-Since", idx.lastModified.toUtf8());
            }
            auto *reply = nam->get(reqNet);
            QObject::connect(reply, &QNetworkReply::finished, [this, reply, job, original]() {
                int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
                if (code == 304) {
                    QString mime;
                    QByteArray data = loadCached(original, &mime);
                    if (!data.isEmpty()) {
                        auto* buf = new QBuffer(job);
                        buf->setData(data);
                        buf->open(QIODevice::ReadOnly);
                        job->reply(mime.toUtf8(), buf);
                        reply->deleteLater();
                        return;
                    }
                }
                QByteArray payload = reply->readAll();
                QString mime = reply->header(QNetworkRequest::ContentTypeHeader).toString();
                QByteArray etag = reply->rawHeader("ETag");
                QByteArray lastMod = reply->rawHeader("Last-Modified");
                if (!payload.isEmpty()) {
                    storeCached(original, payload, mime.isEmpty() ? "application/octet-stream" : mime,
                                QString::fromUtf8(etag), QString::fromUtf8(lastMod));
                    stats.writes++;
                }
                auto* buf = new QBuffer(job);
                buf->setData(payload);
                buf->open(QIODevice::ReadOnly);
                job->reply(mime.isEmpty() ? "application/octet-stream" : mime.toUtf8(), buf);
                reply->deleteLater();
            });
        } else {
            static const QByteArray k404 = "<html><body><h3>Offline: Ressource nicht im Cache</h3></body></html>";
            auto* buf404 = new QBuffer(job);
            buf404->setData(k404);
            buf404->open(QIODevice::ReadOnly);
            job->reply("text/html", buf404);
        }
    }
    bool hasCached(const QUrl &original) const { return QFile::exists(pathFor(original)); }
    QByteArray loadCached(const QUrl &original, QString *mimeOut = nullptr) const {
        QFile f(pathFor(original));
        if (!f.open(QIODevice::ReadOnly)) return {};
        QByteArray data = f.readAll();
        if (mimeOut) {
            QFile m(pathFor(original) + ".mime");
            if (m.open(QIODevice::ReadOnly)) {
                *mimeOut = QString::fromUtf8(m.readAll());
                m.close();
            } else {
                QMimeDatabase db;
                *mimeOut = db.mimeTypeForData(data).name();
            }
        }
        return data;
    }
    void storeCached(const QUrl &original, const QByteArray &data, const QString &mime,
                     const QString& etag = QString(), const QString& lastModified = QString()) {
        QFile f(pathFor(original));
        if (f.open(QIODevice::WriteOnly)) {
            f.write(data);
            f.close();
        }
        QFile m(pathFor(original) + ".mime");
        if (m.open(QIODevice::WriteOnly)) {
            m.write(mime.toUtf8());
            m.close();
        }
        CacheIndex::Entry e;
        e.etag = etag;
        e.lastModified = lastModified;
        e.mime = mime;
        e.size = data.size();
        e.cachedAt = QDateTime::currentDateTimeUtc();
        index.set(original, e);
        index.save();
    }
    QString pathFor(const QUrl &url) const {
        const QByteArray key = QCryptographicHash::hash(url.toString().toUtf8(), QCryptographicHash::Sha256).toHex();
        return basePath + "/" + QString::fromUtf8(key);
    }
    const CacheStats& getStats() const { return stats; }
    void resetStats() { stats.reset(); }
private:
    QString basePath;
    bool forceOffline = false;
    bool useSocks = false;
    QNetworkProxy socks;
    CacheStats stats;
    CacheIndex index;
};

class DownloadManagerWidget : public QWidget {
    Q_OBJECT
public:
    explicit DownloadManagerWidget(QWidget* parent = nullptr) {
        layout = new QVBoxLayout(this);
        layout->setContentsMargins(2,2,2,2);
        layout->setSpacing(6);
        setMinimumWidth(150);
        nam = new QNetworkAccessManager(this);
    }
    void attachProfile(QWebEngineProfile* profile) {
        Q_UNUSED(profile);
    }
    void addDownload(const QUrl& url) {
        QString fileName = QFileInfo(url.path()).fileName();
        if (fileName.isEmpty()) fileName = QString::fromUtf8(QCryptographicHash::hash(url.toString().toUtf8(), QCryptographicHash::Sha1).toHex()).left(12);
        QWidget* row = new QWidget(this);
        auto* h = new QHBoxLayout(row);
        h->setContentsMargins(0,0,0,0);
        QLabel* lbl = new QLabel(fileName, row);
        QProgressBar* bar = new QProgressBar(row);
        bar->setRange(0, 100);
        bar->setValue(0);
        QLabel* eta = new QLabel("--:--", row);
        QPushButton* cancel = new QPushButton("Cancel", row);
        h->addWidget(lbl, 2);
        h->addWidget(bar, 3);
        h->addWidget(eta, 1);
        h->addWidget(cancel, 0);
        layout->addWidget(row);
        QFile* outFile = new QFile(downloadsDir() + "/" + fileName, this);
        if (!outFile->open(QIODevice::WriteOnly)) {
            lbl->setText(fileName + " (failed to open)");
            return;
        }
        QNetworkRequest req(url);
        QNetworkReply* rep = nam->get(req);
        DownloadEntry entry;
        entry.reply = rep;
        entry.progressBar = bar;
        entry.label = lbl;
        entry.etaLabel = eta;
        entry.file = outFile;
        entry.startTime.start();
        entries.insert(rep, entry);
        connect(rep, &QNetworkReply::downloadProgress, this, &DownloadManagerWidget::onProgress);
        connect(rep, &QNetworkReply::readyRead, this, [this, rep](){
            auto it = entries.find(rep);
            if (it != entries.end()) {
                it->file->write(rep->readAll());
            }
        });
        connect(rep, &QNetworkReply::finished, this, &DownloadManagerWidget::onFinished);
        connect(cancel, &QPushButton::clicked, this, [this, rep, row](){
            if (rep && rep->isRunning()) rep->abort();
            cleanupEntry(rep);
            row->deleteLater();
        });
    }
    void scanHtmlAndDownload(const QByteArray& html, const QUrl& base) {
        QString s = QString::fromUtf8(html);
        QRegularExpression re(R"((?:href|src)\s*=\s*["']([^"']+\.(?:mp4|flv|webm|mkv))["'])", QRegularExpression::CaseInsensitiveOption);
        auto it = re.globalMatch(s);
        QSet<QString> seen;
        while (it.hasNext()) {
            auto m = it.next();
            QString cap = m.captured(1).trimmed();
            QUrl u = base.resolved(QUrl(cap));
            if (!u.isValid()) continue;
            QString key = u.toString();
            if (seen.contains(key)) continue;
            seen.insert(key);
            addDownload(u);
        }
    }
private slots:
    void onProgress(qint64 received, qint64 total) {
        QNetworkReply* rep = qobject_cast<QNetworkReply*>(sender());
        if (!rep) return;
        auto it = entries.find(rep);
        if (it == entries.end()) return;
        if (total > 0) {
            int pct = int((100.0 * received) / total);
            it->progressBar->setValue(pct);
            qint64 elapsed = it->startTime.elapsed();
            double remainingMs = (received > 0) ? elapsed * double(total - received) / double(received) : 0.0;
            qint64 rem = static_cast<qint64>(remainingMs);
            int mins = int(rem / 60000);
            int secs = int((rem % 60000) / 1000);
            it->etaLabel->setText(QString("%1:%2").arg(mins,2,10,QLatin1Char('0')).arg(secs,2,10,QLatin1Char('0')));
        } else {
            it->progressBar->setValue(0);
            it->etaLabel->setText("--:--");
        }
    }
    void onFinished() {
        QNetworkReply* rep = qobject_cast<QNetworkReply*>(sender());
        if (!rep) return;
        auto it = entries.find(rep);
        if (it == entries.end()) { rep->deleteLater(); return; }
        if (rep->error() == QNetworkReply::NoError) {
            it->progressBar->setValue(100);
            it->etaLabel->setText("00:00");
        } else {
            it->label->setText(it->label->text() + " (failed)");
        }
        it->file->flush();
        it->file->close();
        rep->deleteLater();
        entries.remove(rep);
    }
private:
    struct DownloadEntry {
        QNetworkReply* reply = nullptr;
        QProgressBar* progressBar = nullptr;
        QLabel* label = nullptr;
        QLabel* etaLabel = nullptr;
        QFile* file = nullptr;
        QElapsedTimer startTime;
    };
    QVBoxLayout* layout = nullptr;
    QNetworkAccessManager* nam = nullptr;
    QHash<QNetworkReply*, DownloadEntry> entries;
    void cleanupEntry(QNetworkReply* rep) {
        auto it = entries.find(rep);
        if (it != entries.end()) {
            if (it->file) {
                it->file->flush();
                it->file->close();
            }
            if (rep) rep->deleteLater();
            entries.remove(rep);
        }
    }
};

class OfflinePackager {
public:
    explicit OfflinePackager(CacheHandler *handler) : handler(handler) {}
    void setUseSocksProxy(bool on) { useSocks = on; }
    void setSocksProxy(const QNetworkProxy& p) { socks = p; }
    void mirrorSite(const QUrl &start, int depth) {
        if (!start.isValid() || start.scheme().isEmpty()) return;
        QQueue<QPair<QUrl,int>> q;
        QSet<QString> visited;
        q.enqueue({start, 0});
        while (!q.isEmpty()) {
            auto item = q.dequeue();
            QUrl u = item.first;
            int d = item.second;
            if (visited.contains(u.toString())) continue;
            visited.insert(u.toString());
            fetchAndCache(u);
            if (d < depth) {
                QByteArray html = handler->loadCached(u);
                auto links = extractLinks(html, u);
                for (const auto &l : links) q.enqueue({l, d+1});
            }
        }
    }
private:
    CacheHandler *handler;
    bool useSocks = false;
    QNetworkProxy socks;
    void fetchAndCache(const QUrl &url) {
        if (handler->hasCached(url)) return;
        QNetworkAccessManager nam;
        if (useSocks) nam.setProxy(socks);
        QNetworkRequest req(url);
        QEventLoop loop;
        QNetworkReply *rep = nam.get(req);
        QObject::connect(rep, &QNetworkReply::finished, &loop, &QEventLoop::quit);
        loop.exec();
        QByteArray data = rep->readAll();
        QVariant ct = rep->header(QNetworkRequest::ContentTypeHeader);
        QString mime = ct.isValid() ? ct.toString() : QString();
        QByteArray etag = rep->rawHeader("ETag");
        QByteArray lastMod = rep->rawHeader("Last-Modified");
        if (!data.isEmpty())
            handler->storeCached(url, data, mime.isEmpty() ? "text/html" : mime,
                                 QString::fromUtf8(etag), QString::fromUtf8(lastMod));
        rep->deleteLater();
    }
    QList<QUrl> extractLinks(const QByteArray &html, const QUrl &base) {
        QList<QUrl> out;
        QString s = QString::fromUtf8(html);
        QRegularExpression re(R"((href|src)\s*=\s*["']([^"']+)["'])", QRegularExpression::CaseInsensitiveOption);
        auto it = re.globalMatch(s);
        while (it.hasNext()) {
            auto m = it.next();
            QUrl u = base.resolved(QUrl(m.captured(2)));
            if (u.scheme().startsWith("http")) out.push_back(u);
        }
        return out;
    }
};

class BookmarkModel : public QObject {
    Q_OBJECT
public:
    explicit BookmarkModel(QObject* parent = nullptr) : QObject(parent) { load(); }
    ~BookmarkModel() override { save(); }
    void attach(QTreeWidget* tree) {
        treeWidget = tree;
        treeWidget->setHeaderHidden(true);
        rebuildTree();
    }
    void addBookmark(const QString& url, const QString& title = QString(), QTreeWidgetItem* parentFolder = nullptr) {
        Item it;
        it.type = "bookmark";
        it.title = title.isEmpty() ? url : title;
        it.url = url;
        it.children = {};
        root.children.push_back(it);
        rebuildTree();
        save();
    }
    void addFolder(const QString& name, QTreeWidgetItem* parentFolder = nullptr) {
        Item it;
        it.type = "folder";
        it.title = name;
        root.children.push_back(it);
        rebuildTree();
        save();
    }
    void removeItem(QTreeWidgetItem* item) {
        if (!item) return;
        QStringList path;
        QTreeWidgetItem* cur = item;
        while (cur) {
            path.prepend(cur->data(0, Qt::DisplayRole).toString());
            cur = cur->parent();
        }
        removeByPath(root, path);
        rebuildTree();
        save();
    }
    void renameItem(QTreeWidgetItem* item, const QString& newName) {
        if (!item) return;
        QStringList path;
        QTreeWidgetItem* cur = item;
        while (cur) {
            path.prepend(cur->data(0, Qt::DisplayRole).toString());
            cur = cur->parent();
        }
        renameByPath(root, path, newName);
        rebuildTree();
        save();
    }
    QStringList allUrlsFlat() const {
        QStringList out;
        collectUrls(root, out);
        return out;
    }
    void save() const {
        QFile f(bookmarksFile());
        if (f.open(QIODevice::WriteOnly)) {
            f.write(QJsonDocument(serialize(root)).toJson(QJsonDocument::Indented));
            f.close();
        }
    }
    void load() {
        QFile f(bookmarksFile());
        if (!f.exists() || !f.open(QIODevice::ReadOnly)) return;
        QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
        f.close();
        if (!doc.isObject()) return;
        root = deserialize(doc.object());
    }
    struct Item {
        QString type;
        QString title;
        QString url;
        QList<Item> children;
    };
private:
    Item root;
    QTreeWidget* treeWidget = nullptr;
    static QJsonObject serialize(const Item& it) {
        QJsonObject o;
        o["type"] = it.type;
        o["title"] = it.title;
        o["url"] = it.url;
        QJsonArray arr;
        for (const auto& ch : it.children) arr.append(serialize(ch));
        o["children"] = arr;
        return o;
    }
    static Item deserialize(const QJsonObject& o) {
        Item it;
        it.type = o["type"].toString();
        it.title = o["title"].toString();
        it.url = o["url"].toString();
        QJsonArray arr = o["children"].toArray();
        for (const auto& v : arr) it.children.push_back(deserialize(v.toObject()));
        return it;
    }
    void rebuildTree() {
        if (!treeWidget) return;
        treeWidget->clear();
        for (const auto& ch : root.children) addItemToTree(nullptr, ch);
    }
    void addItemToTree(QTreeWidgetItem* parent, const Item& it) {
        QTreeWidgetItem* node = new QTreeWidgetItem();
        node->setText(0, it.title);
        node->setData(0, Qt::UserRole, it.type);
        node->setData(0, Qt::UserRole + 1, it.url);
        if (parent) parent->addChild(node);
        else treeWidget->addTopLevelItem(node);
        if (it.type == "folder") {
            for (const auto& ch : it.children) addItemToTree(node, ch);
        }
    }
    static void collectUrls(const Item& it, QStringList& out) {
        if (it.type == "bookmark" && !it.url.isEmpty()) out << it.url;
        for (const auto& ch : it.children) collectUrls(ch, out);
    }
    static bool removeByPath(Item& it, const QStringList& path, int depth = 0) {
        if (depth >= path.size()) return false;
        if (depth == path.size() - 1) {
            for (int i = 0; i < it.children.size(); ++i) {
                if (it.children[i].title == path[depth]) { it.children.removeAt(i); return true; }
            }
            return false;
        } else {
            for (auto& ch : it.children) {
                if (ch.title == path[depth]) return removeByPath(ch, path, depth + 1);
            }
            return false;
        }
    }
    static bool renameByPath(Item& it, const QStringList& path, const QString& newName, int depth = 0) {
        if (depth >= path.size()) return false;
        if (depth == path.size() - 1) {
            for (auto& ch : it.children) {
                if (ch.title == path[depth]) { ch.title = newName; return true; }
            }
            return false;
        } else {
            for (auto& ch : it.children) {
                if (ch.title == path[depth]) return renameByPath(ch, path, newName, depth + 1);
            }
            return false;
        }
    }
};

class SessionManager {
public:
    struct TabState { QString url; };
    void save(const QList<TabState>& tabs, int activeIndex) {
        QJsonObject root;
        QJsonArray arr;
        for (const auto& t : tabs) { QJsonObject o; o["url"] = t.url; arr.append(o); }
        root["tabs"] = arr;
        root["active"] = activeIndex;
        QFile f(sessionFile());
        if (f.open(QIODevice::WriteOnly)) {
            f.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
            f.close();
        }
    }
    bool load(QList<TabState>& tabs, int& activeIndex) {
        QFile f(sessionFile());
        if (!f.exists() || !f.open(QIODevice::ReadOnly)) return false;
        QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
        f.close();
        if (!doc.isObject()) return false;
        QJsonObject root = doc.object();
        QJsonArray arr = root["tabs"].toArray();
        for (const auto& v : arr) {
            TabState t; t.url = v.toObject()["url"].toString();
            if (!t.url.isEmpty()) tabs.push_back(t);
        }
        activeIndex = root["active"].toInt(0);
        return !tabs.isEmpty();
    }
};

class AutocompleteModel : public QStringListModel {
public:
    void rebuild(const QStringList& history, const QStringList& bookmarks) {
        QSet<QString> set;
        for (const auto& h : history) set.insert(h);
        for (const auto& b : bookmarks) set.insert(b);
        set.remove(QString());
        set.remove("about:blank");
        set.remove("mycache://");
        QStringList list = set.values();
        std::sort(list.begin(), list.end());
        setStringList(list);
    }
};

class BrowserTab : public QWidget {
    Q_OBJECT
public:
    explicit BrowserTab(QWebEngineProfile* profile, QWidget* parent = nullptr) : QWidget(parent) {
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0,0,0,0);
        view = new QWebEngineView(this);
        view->setPage(new QWebEnginePage(profile, view));
        layout->addWidget(view);
        connect(view, &QWebEngineView::titleChanged, this, &BrowserTab::titleChanged);
        connect(view, &QWebEngineView::urlChanged, this, &BrowserTab::urlChanged);
    }
    void load(const QUrl& url) { view->load(url); }
    QUrl currentUrl() const { return view->url(); }
    QWebEngineView* webView() const { return view; }
signals:
    void titleChanged(const QString&);
    void urlChanged(const QUrl&);
private:
    QWebEngineView* view = nullptr;
};

class BrowserWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit BrowserWindow(QWidget *parent = nullptr)
        : QMainWindow(parent)
        , addressBar(new QLineEdit(this))
        , profile(new QWebEngineProfile("offline_profile", this))
        , cacheHandler(new CacheHandler(this))
        , packager(new OfflinePackager(cacheHandler))
        , historyList(new QListWidget(this))
        , bookmarksTree(new QTreeWidget(this))
        , bookmarkModel(new BookmarkModel(this))
        , downloadManagerWidget(new DownloadManagerWidget(this))
        , tabs(new QTabWidget(this))
        , torDialog(new TorStatusDialog(this))
        , torController(new TorController(this))
        , globalProgress(new QProgressBar(this))
        , etaLabel(new QLabel(this))
    {
        setWindowTitle("Offline Browser");
        setupProfile();
        setupUI();
        setupConnections();
        torController->setStatusDialog(torDialog);
        restoreSessionOrDefault();
        statsTimer = new QTimer(this);
        statsTimer->setInterval(1500);
        connect(statsTimer, &QTimer::timeout, this, [this](){
            const auto& st = cacheHandler->getStats();
            statusBar()->showMessage(QString("Cache: hits=%1, misses=%2, writes=%3").arg(st.hits).arg(st.misses).arg(st.writes));
        });
        statsTimer->start();
    }
    ~BrowserWindow() override {
        savePersistentLists();
        saveSession();
    }
private:
    QLineEdit* addressBar;
    QWebEngineProfile* profile;
    CacheHandler* cacheHandler;
    OfflinePackager* packager;
    QTimer* statsTimer = nullptr;
    QListWidget* historyList;
    QTreeWidget* bookmarksTree;
    BookmarkModel* bookmarkModel;
    DownloadManagerWidget* downloadManagerWidget;
    QTabWidget* tabs;
    SessionManager sessionManager;
    AutocompleteModel* autocompleteModel = new AutocompleteModel();
    QCompleter* completer = nullptr;
    TorStatusDialog* torDialog;
    TorController* torController;
    QAction* torAct = nullptr;
    QProgressBar* globalProgress;
    QLabel* etaLabel;
    QElapsedTimer loadTimer;
    bool loading = false;
    void setupProfile() {
        profile->setCachePath(appDataDir() + "/cache");
        profile->setPersistentStoragePath(storageDir());
        profile->setHttpCacheType(QWebEngineProfile::DiskHttpCache);
        profile->settings()->setAttribute(QWebEngineSettings::PluginsEnabled, true);
        profile->settings()->setAttribute(QWebEngineSettings::JavascriptEnabled, true);
        QWebEngineUrlScheme scheme("mycache");
        scheme.setFlags(QWebEngineUrlScheme::LocalScheme | QWebEngineUrlScheme::SecureScheme | QWebEngineUrlScheme::LocalAccessAllowed);
        QWebEngineUrlScheme::registerScheme(scheme);
        profile->installUrlSchemeHandler("mycache", cacheHandler);
        downloadManagerWidget->attachProfile(profile);
    }
    void setupUI() {
        auto* tb = addToolBar("Navigation");
        auto* goAct = new QAction("Go", this);
        auto* offlineAct = new QAction("Force Offline", this);
        offlineAct->setCheckable(true);
        auto* pkgAct = new QAction("Package", this);
        auto* addBmAct = new QAction("Bookmark +", this);
        auto* newTabAct = new QAction("New Tab", this);
        auto* closeTabAct = new QAction("Close Tab", this);
        auto* reloadAct = new QAction("Reload", this);
        torAct = new QAction("Tor", this);
        torAct->setCheckable(true);
        tb->addWidget(addressBar);
        tb->addAction(goAct);
        tb->addAction(offlineAct);
        tb->addAction(pkgAct);
        tb->addAction(addBmAct);
        tb->addAction(newTabAct);
        tb->addAction(closeTabAct);
        tb->addAction(reloadAct);
        tb->addAction(torAct);
        new QShortcut(QKeySequence("Ctrl+L"), this, [this](){ addressBar->setFocus(); addressBar->selectAll(); });
        new QShortcut(QKeySequence("Ctrl+T"), this, [this](){ addTab(QUrl("https://example.com")); });
        new QShortcut(QKeySequence("Ctrl+W"), this, [this](){ closeCurrentTab(); });
        new QShortcut(QKeySequence("Ctrl+R"), this, [this](){ if (currentTab()) currentTab()->webView()->reload(); });
        QWidget* historyPane = new QWidget(this);
        auto* historyLayout = new QVBoxLayout(historyPane);
        historyLayout->setContentsMargins(4,4,4,4);
        auto* historyLabel = new QLabel("History", historyPane);
        historyLayout->addWidget(historyLabel);
        historyLayout->addWidget(historyList);
        historyLayout->addWidget(downloadManagerWidget);
        historyPane->setMinimumWidth(150);
        historyPane->setMaximumWidth(300);
        historyPane->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
        QWidget* bookmarkPane = new QWidget(this);
        auto* bookmarkLayout = new QVBoxLayout(bookmarkPane);
        bookmarkLayout->setContentsMargins(4,4,4,4);
        auto* bookmarkLabel = new QLabel("Bookmarks", bookmarkPane);
        auto* bmSearch = new QLineEdit(bookmarkPane);
        bmSearch->setPlaceholderText("Search bookmarks...");
        bookmarkLayout->addWidget(bookmarkLabel);
        bookmarkLayout->addWidget(bmSearch);
        bookmarkLayout->addWidget(bookmarksTree);
        bookmarkPane->setMinimumWidth(150);
        bookmarkModel->attach(bookmarksTree);
        bookmarksTree->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(bookmarksTree, &QTreeWidget::customContextMenuRequested, this, &BrowserWindow::onBookmarksContextMenu);
        connect(bmSearch, &QLineEdit::textChanged, this, &BrowserWindow::filterBookmarks);
        tabs->setTabsClosable(true);
        tabs->setMovable(true);
        connect(tabs, &QTabWidget::tabCloseRequested, this, &BrowserWindow::removeTab);
        connect(tabs, &QTabWidget::currentChanged, this, &BrowserWindow::onTabChanged);
        QSplitter* splitter = new QSplitter(Qt::Horizontal, this);
        splitter->addWidget(historyPane);
        splitter->addWidget(tabs);
        splitter->addWidget(bookmarkPane);
        QList<int> sizes; sizes << 200 << 900 << 250;
        splitter->setSizes(sizes);
        splitter->setStretchFactor(1, 1);
        splitter->setCollapsible(0, false);
        splitter->setCollapsible(1, false);
        splitter->setCollapsible(2, false);
        setCentralWidget(splitter);
        globalProgress->setRange(0, 100);
        globalProgress->setValue(0);
        etaLabel->setText("ETA --:--");
        statusBar()->addPermanentWidget(globalProgress, 1);
        statusBar()->addPermanentWidget(etaLabel, 0);
        statusBar()->showMessage("Ready");
        connect(goAct, &QAction::triggered, this, &BrowserWindow::loadAddressBarUrl);
        connect(offlineAct, &QAction::toggled, this, &BrowserWindow::toggleForceOffline);
        connect(pkgAct, &QAction::triggered, this, &BrowserWindow::packageCurrentSite);
        connect(addBmAct, &QAction::triggered, this, &BrowserWindow::addBookmarkFromCurrent);
        connect(newTabAct, &QAction::triggered, this, [this](){ addTab(currentTab() ? currentTab()->currentUrl() : QUrl("https://example.com")); });
        connect(closeTabAct, &QAction::triggered, this, &BrowserWindow::closeCurrentTab);
        connect(historyList, &QListWidget::itemActivated, this, &BrowserWindow::openHistoryItem);
        completer = new QCompleter(autocompleteModel, this);
        completer->setCaseSensitivity(Qt::CaseInsensitive);
        addressBar->setCompleter(completer);
        connect(torAct, &QAction::toggled, this, [this](bool on){
            torDialog->show();
            torDialog->raise();
            torDialog->activateWindow();
            if (on) {
                torDialog->appendLog("Tor-Start angefordert.");
                torDialog->setConnected(false);
                torController->startTor();
                QTimer::singleShot(3000, this, &BrowserWindow::applyTorProxyIfReady);
            } else {
                torDialog->appendLog("Tor-Stopp angefordert.");
                torController->stopTor();
                disableTorProxy();
            }
        });
    }
    void setupConnections() {
        connect(tabs, &QTabWidget::currentChanged, this, [this](int){
            auto* t = currentTab();
            if (!t) return;
            addressBar->setText(t->currentUrl().toString());
        });
    }
    void restoreSessionOrDefault() {
        QList<SessionManager::TabState> tabsData;
        int active = 0;
        if (sessionManager.load(tabsData, active)) {
            for (const auto& t : tabsData) addTab(QUrl(t.url));
            tabs->setCurrentIndex(qBound(0, active, tabs->count()-1));
        } else {
            addTab(QUrl("https://example.com"));
        }
        loadPersistentLists();
        rebuildAutocomplete();
    }
    void addTab(const QUrl& url) {
        auto* tab = new BrowserTab(profile, this);
        int idx = tabs->addTab(tab, "Loading...");
        tabs->setCurrentIndex(idx);
        tab->load(url);
        connect(tab, &BrowserTab::titleChanged, this, [this, tab](const QString& title){
            int i = tabs->indexOf(tab);
            if (i >= 0) tabs->setTabText(i, title.isEmpty() ? "..." : title);
        });
        connect(tab, &BrowserTab::urlChanged, this, [this](const QUrl& u){
            addressBar->setText(u.toString());
            appendHistory(u.toString());
            rebuildAutocomplete();
        });
        auto* view = tab->webView();
        connect(view, &QWebEngineView::loadStarted, this, [this](){
            loading = true;
            loadTimer.restart();
            globalProgress->setValue(0);
            etaLabel->setText("ETA --:--");
        });
        connect(view, &QWebEngineView::loadProgress, this, [this](int p){
            globalProgress->setValue(p);
            if (p <= 0) { etaLabel->setText("ETA --:--"); return; }
            qint64 elapsedMs = loadTimer.elapsed();
            double remainingMs = elapsedMs * (100.0 - p) / p;
            qint64 rem = static_cast<qint64>(remainingMs);
            int mins = int(rem / 60000);
            int secs = int((rem % 60000) / 1000);
            etaLabel->setText(QString("ETA %1:%2").arg(mins, 2, 10, QLatin1Char('0')).arg(secs, 2, 10, QLatin1Char('0')));
        });
        connect(view, &QWebEngineView::loadFinished, this, [this, view](bool ok){
            globalProgress->setValue(100);
            etaLabel->setText("ETA 00:00");
            loading = false;
            QTimer::singleShot(1000, this, [this](){
                if (!loading) { globalProgress->setValue(0); etaLabel->setText("ETA --:--"); }
            });
            if (ok) {
                view->page()->toHtml([this, view](const QString& html){
                    downloadManagerWidget->scanHtmlAndDownload(html.toUtf8(), view->url());
                });
            }
        });
        tabs->setTabToolTip(idx, url.toString());
    }
    void removeTab(int index) {
        QWidget* w = tabs->widget(index);
        if (!w) return;
        tabs->removeTab(index);
        w->deleteLater();
        if (tabs->count() == 0) addTab(QUrl("https://example.com"));
    }
    void closeCurrentTab() { removeTab(tabs->currentIndex()); }
    BrowserTab* currentTab() const { return qobject_cast<BrowserTab*>(tabs->currentWidget()); }
    void loadAddressBarUrl() {
        QUrl url = QUrl::fromUserInput(addressBar->text());
        if (!url.isValid()) return;
        auto* tab = currentTab();
        if (!tab) return;
        tab->load(url);
    }
    void toggleForceOffline(bool on) {
        cacheHandler->setForceOffline(on);
        auto* tab = currentTab();
        if (tab) tab->webView()->reload();
        if (on && tab) {
            tab->webView()->page()->runJavaScript(R"JS(
(function(){
  function encode(u){ return 'mycache://' + encodeURIComponent(new URL(u, document.baseURI).toString()); }
  document.querySelectorAll('a[href]').forEach(function(a){ a.href = encode(a.href); });
  document.querySelectorAll('img[src]').forEach(function(i){ i.src = encode(i.src); });
  document.querySelectorAll('link[href]').forEach(function(l){ l.href = encode(l.href); });
  document.querySelectorAll('script[src]').forEach(function(s){ s.src = encode(s.src); });
})();
)JS");
        }
    }
    void packageCurrentSite() {
        auto* tab = currentTab();
        if (!tab) return;
        const QUrl url = tab->currentUrl();
        packager->mirrorSite(url, 2);
        statusBar()->showMessage("Packaged: " + url.toString(), 3000);
    }
    void addBookmarkFromCurrent() {
        auto* tab = currentTab();
        if (!tab) return;
        QString url = tab->currentUrl().toString();
        QString title = QInputDialog::getText(this, "Bookmark title", "Title:", QLineEdit::Normal, tab->webView()->title());
        if (title.isEmpty()) title = url;
        bookmarkModel->addBookmark(url, title);
        rebuildAutocomplete();
    }
    void onBookmarksContextMenu(const QPoint& pos) {
        QTreeWidgetItem* item = bookmarksTree->itemAt(pos);
        QMenu menu;
        QAction* addFolder = menu.addAction("Add folder");
        QAction* addBookmark = menu.addAction("Add bookmark");
        QAction* rename = menu.addAction("Rename");
        QAction* remove = menu.addAction("Remove");
        QAction* copyUrl = menu.addAction("Copy URL");
        QAction* open = menu.addAction("Open in current tab");
        QAction* chosen = menu.exec(bookmarksTree->viewport()->mapToGlobal(pos));
        if (!chosen) return;
        if (chosen == addFolder) {
            QString name = QInputDialog::getText(this, "Add folder", "Folder name:");
            if (!name.isEmpty()) bookmarkModel->addFolder(name);
        } else if (chosen == addBookmark) {
            QString url = QInputDialog::getText(this, "Add bookmark", "URL:");
            if (url.isEmpty()) return;
            QString title = QInputDialog::getText(this, "Bookmark title", "Title:", QLineEdit::Normal, url);
            bookmarkModel->addBookmark(url, title);
            rebuildAutocomplete();
        } else if (chosen == rename && item) {
            QString newName = QInputDialog::getText(this, "Rename", "New name:", QLineEdit::Normal, item->text(0));
            if (!newName.isEmpty()) bookmarkModel->renameItem(item, newName);
            rebuildAutocomplete();
        } else if (chosen == remove && item) {
            bookmarkModel->removeItem(item);
            rebuildAutocomplete();
        } else if (chosen == copyUrl && item) {
            QString type = item->data(0, Qt::UserRole).toString();
            if (type == "bookmark") qApp->clipboard()->setText(item->data(0, Qt::UserRole + 1).toString());
        } else if (chosen == open && item) {
            QString type = item->data(0, Qt::UserRole).toString();
            if (type == "bookmark") {
                QString url = item->data(0, Qt::UserRole + 1).toString();
                auto* tab = currentTab(); if (tab) tab->load(QUrl(url));
            }
        }
    }
    void filterBookmarks(const QString& text) {
        for (int i = 0; i < bookmarksTree->topLevelItemCount(); ++i) {
            auto* item = bookmarksTree->topLevelItem(i);
            filterItem(item, text);
        }
    }
    bool filterItem(QTreeWidgetItem* item, const QString& text) {
        bool selfMatch = item->text(0).contains(text, Qt::CaseInsensitive)
                         || item->data(0, Qt::UserRole + 1).toString().contains(text, Qt::CaseInsensitive);
        bool childMatch = false;
        for (int i = 0; i < item->childCount(); ++i) childMatch |= filterItem(item->child(i), text);
        bool show = selfMatch || childMatch || text.isEmpty();
        item->setHidden(!show);
        return show;
    }
    void onTabChanged(int idx) {
        auto* tab = qobject_cast<BrowserTab*>(tabs->widget(idx));
        if (!tab) return;
        addressBar->setText(tab->currentUrl().toString());
    }
    void openHistoryItem(QListWidgetItem* item) {
        if (!item) return;
        auto* tab = currentTab();
        if (!tab) return;
        tab->load(QUrl(item->text()));
    }
    void appendHistory(const QString& u) {
        if (u.isEmpty()) return;
        if (historyList->count() == 0 || historyList->item(historyList->count()-1)->text() != u) {
            historyList->addItem(u);
            QFile hf(historyFile());
            if (hf.open(QIODevice::Append | QIODevice::Text)) { QTextStream ts(&hf); ts << u << "\n"; }
        }
    }
    void loadPersistentLists() {
        QFile hf(historyFile());
        if (hf.exists() && hf.open(QIODevice::ReadOnly | QIODevice::Text)) {
            while (!hf.atEnd()) {
                QString line = QString::fromUtf8(hf.readLine()).trimmed();
                if (!line.isEmpty()) historyList->addItem(line);
            }
            hf.close();
        }
    }
    void savePersistentLists() const {}
    void rebuildAutocomplete() {
        QStringList hist;
        for (int i = 0; i < historyList->count(); ++i) hist << historyList->item(i)->text();
        QStringList bms = bookmarkModel->allUrlsFlat();
        autocompleteModel->rebuild(hist, bms);
    }
    void saveSession() {
        QList<SessionManager::TabState> tabsData;
        for (int i = 0; i < tabs->count(); ++i) {
            auto* t = qobject_cast<BrowserTab*>(tabs->widget(i));
            if (!t) continue;
            SessionManager::TabState st; st.url = t->currentUrl().toString();
            tabsData.push_back(st);
        }
        sessionManager.save(tabsData, tabs->currentIndex());
    }
    void applyTorProxyIfReady() {
        const bool ready = torController->socksReady();
        torDialog->appendLog(ready ? "SOCKS bereit. Setze Proxy für Cache/Packaging." : "SOCKS noch nicht bereit.");
        if (ready) {
            QNetworkProxy p = torController->socksProxy();
            cacheHandler->setUseSocksProxy(true);
            cacheHandler->setSocksProxy(p);
            packager->setUseSocksProxy(true);
            packager->setSocksProxy(p);
            torDialog->setConnected(true);
            statusBar()->showMessage("Tor-Proxy aktiv (Cache/Packaging).", 3000);
        } else {
            QTimer::singleShot(2000, this, &BrowserWindow::applyTorProxyIfReady);
        }
    }
    void disableTorProxy() {
        cacheHandler->setUseSocksProxy(false);
        packager->setUseSocksProxy(false);
        statusBar()->showMessage("Tor-Proxy deaktiviert.", 3000);
    }
};

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    BrowserWindow w;
    w.resize(1300, 850);
    w.show();
    return app.exec();
}

#include "main.moc"
