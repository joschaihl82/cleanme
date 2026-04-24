// main.cpp
// Qt6 single-file POP3/SMTP mail client with stylish HTML GridView, mail preview,
// sortable columns, and live filter EditField. Two static accounts are preconfigured.
// This single-file amalgamation includes storage, POP3/SMTP workers, UI, and fixes.
// Build with Qt6 (Widgets, Network, Sql). Ensure your .pro includes: QT += widgets network sql
//
// WARNING: This prototype stores passwords in memory/SQLite for demonstration only.
// Replace with platform keychain or secure storage for production use.

#include <QApplication>
#include <QtWidgets>
#include <QtNetwork>
#include <QtSql>
#include <QThread>
#include <QDateTime>
#include <QStandardPaths>
#include <QRegularExpression>

    // ----------------------------- Utilities -----------------------------------

    // Accept both QString and QByteArray for convenience
    static QByteArray base64Encode(const QString &in) { return in.toUtf8().toBase64(); }
static QByteArray base64Encode(const QByteArray &in) { return in.toBase64(); }

static QString safe(const QString &s) { return s.toHtmlEscaped(); }
static QString nowIso() { return QDateTime::currentDateTimeUtc().toString(Qt::ISODate); }
static QString sanitizeFileName(const QString &name) {
    QString s = name;
    s.replace(QRegularExpression(R"([\\/:*?"<>|])"), "_");
    return s;
}

// ----------------------------- Storage -------------------------------------
// SQLite-backed storage for messages, attachments, and send queue.
// Uses a single connection named "mail_connection".

class Storage : public QObject {
    Q_OBJECT
public:
    Storage(const QString &dbPath = QString()) {
        QString path = dbPath.isEmpty()
                           ? QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/mail.db"
                           : dbPath;
        QDir().mkpath(QFileInfo(path).absolutePath());
        db = QSqlDatabase::addDatabase("QSQLITE", "mail_connection");
        db.setDatabaseName(path);
        if (!db.open()) {
            qWarning() << "Failed to open DB:" << db.lastError().text();
        }
        QSqlQuery q(db);
        q.exec(R"(
            CREATE TABLE IF NOT EXISTS messages (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                account TEXT,
                uid TEXT,
                sender TEXT,
                recipients TEXT,
                subject TEXT,
                date TEXT,
                body TEXT,
                is_html INTEGER DEFAULT 0,
                flags TEXT,
                received_at TEXT
            )
        )");
        q.exec("CREATE UNIQUE INDEX IF NOT EXISTS idx_account_uid ON messages(account, uid)");
        q.exec(R"(
            CREATE TABLE IF NOT EXISTS attachments (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                message_id INTEGER,
                filename TEXT,
                path TEXT
            )
        )");
        q.exec(R"(
            CREATE TABLE IF NOT EXISTS send_queue (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                account TEXT,
                from_addr TEXT,
                to_addrs TEXT,
                subject TEXT,
                body TEXT,
                is_html INTEGER DEFAULT 0,
                attempts INTEGER DEFAULT 0,
                last_attempt TEXT
            )
        )");
        // FTS5 for search (if available)
        q.exec("CREATE VIRTUAL TABLE IF NOT EXISTS messages_fts USING fts5(subject, body, content='messages', content_rowid='id')");
        q.exec(R"(
            CREATE TRIGGER IF NOT EXISTS messages_ai AFTER INSERT ON messages BEGIN
                INSERT INTO messages_fts(rowid, subject, body) VALUES (new.id, new.subject, new.body);
            END;
        )");
        q.exec(R"(
            CREATE TRIGGER IF NOT EXISTS messages_ad AFTER DELETE ON messages BEGIN
                DELETE FROM messages_fts WHERE rowid = old.id;
            END;
        )");
        q.exec(R"(
            CREATE TRIGGER IF NOT EXISTS messages_au AFTER UPDATE ON messages BEGIN
                UPDATE messages_fts SET subject = new.subject, body = new.body WHERE rowid = new.id;
            END;
        )");
    }

    bool saveMessage(const QString &account, const QString &uid,
                     const QString &sender, const QString &recipients,
                     const QString &subject, const QString &date, const QString &body,
                     bool isHtml = false, const QString &flags = QString()) {
        QSqlQuery q(db);
        q.prepare(R"(
            INSERT OR IGNORE INTO messages (account, uid, sender, recipients, subject, date, body, is_html, flags, received_at)
            VALUES (:account,:uid,:sender,:recipients,:subject,:date,:body,:is_html,:flags,:received_at)
        )");
        q.bindValue(":account", account);
        q.bindValue(":uid", uid);
        q.bindValue(":sender", sender);
        q.bindValue(":recipients", recipients);
        q.bindValue(":subject", subject);
        q.bindValue(":date", date);
        q.bindValue(":body", body);
        q.bindValue(":is_html", isHtml ? 1 : 0);
        q.bindValue(":flags", flags);
        q.bindValue(":received_at", nowIso());
        if (!q.exec()) {
            qWarning() << "DB insert failed:" << q.lastError().text();
            return false;
        }
        return true;
    }

    QList<QVariantMap> loadMessages(const QString &account, int limit = 1000) {
        QList<QVariantMap> out;
        QSqlQuery q(db);
        q.prepare(R"(
            SELECT id, uid, sender, recipients, subject, date, body, is_html, flags
            FROM messages WHERE account=:account ORDER BY id DESC LIMIT :limit
        )");
        q.bindValue(":account", account);
        q.bindValue(":limit", limit);
        if (!q.exec()) return out;
        while (q.next()) {
            QVariantMap m;
            m["id"] = q.value(0);
            m["uid"] = q.value(1);
            m["sender"] = q.value(2);
            m["recipients"] = q.value(3);
            m["subject"] = q.value(4);
            m["date"] = q.value(5);
            m["body"] = q.value(6);
            m["is_html"] = q.value(7);
            m["flags"] = q.value(8);
            out.append(m);
        }
        return out;
    }

    bool saveAttachment(int messageId, const QString &filename, const QString &path) {
        QSqlQuery q(db);
        q.prepare("INSERT INTO attachments (message_id, filename, path) VALUES (:mid, :fn, :p)");
        q.bindValue(":mid", messageId);
        q.bindValue(":fn", filename);
        q.bindValue(":p", path);
        if (!q.exec()) {
            qWarning() << "Attachment insert failed:" << q.lastError().text();
            return false;
        }
        return true;
    }

    QList<QVariantMap> attachmentsForMessage(int messageId) {
        QList<QVariantMap> out;
        QSqlQuery q(db);
        q.prepare("SELECT id, filename, path FROM attachments WHERE message_id=:mid");
        q.bindValue(":mid", messageId);
        if (!q.exec()) return out;
        while (q.next()) {
            QVariantMap m;
            m["id"] = q.value(0);
            m["filename"] = q.value(1);
            m["path"] = q.value(2);
            out.append(m);
        }
        return out;
    }

    bool enqueueSend(const QString &account, const QString &from, const QStringList &to, const QString &subject, const QString &body, bool isHtml=false) {
        QSqlQuery q(db);
        q.prepare(R"(
            INSERT INTO send_queue (account, from_addr, to_addrs, subject, body, is_html)
            VALUES (:acc,:from,:to,:sub,:body,:is_html)
        )");
        q.bindValue(":acc", account);
        q.bindValue(":from", from);
        q.bindValue(":to", to.join(","));
        q.bindValue(":sub", subject);
        q.bindValue(":body", body);
        q.bindValue(":is_html", isHtml ? 1 : 0);
        if (!q.exec()) {
            qWarning() << "Enqueue failed:" << q.lastError().text();
            return false;
        }
        return true;
    }

    QList<QVariantMap> loadSendQueue(const QString &account) {
        QList<QVariantMap> out;
        QSqlQuery q(db);
        q.prepare(R"(
            SELECT id, from_addr, to_addrs, subject, body, is_html, attempts, last_attempt
            FROM send_queue WHERE account=:acc ORDER BY id ASC
        )");
        q.bindValue(":acc", account);
        if (!q.exec()) return out;
        while (q.next()) {
            QVariantMap m;
            m["id"] = q.value(0);
            m["from"] = q.value(1);
            m["to"] = q.value(2);
            m["subject"] = q.value(3);
            m["body"] = q.value(4);
            m["is_html"] = q.value(5);
            m["attempts"] = q.value(6);
            m["last_attempt"] = q.value(7);
            out.append(m);
        }
        return out;
    }

    bool removeFromQueue(int id) {
        QSqlQuery q(db);
        q.prepare("DELETE FROM send_queue WHERE id=:id");
        q.bindValue(":id", id);
        return q.exec();
    }

    bool incrementQueueAttempt(int id) {
        QSqlQuery q(db);
        q.prepare("UPDATE send_queue SET attempts = attempts + 1, last_attempt = :t WHERE id=:id");
        q.bindValue(":t", nowIso());
        q.bindValue(":id", id);
        return q.exec();
    }

    QList<QVariantMap> searchMessages(const QString &account, const QString &query, int limit = 200) {
        QList<QVariantMap> out;
        if (query.trimmed().isEmpty()) return loadMessages(account, limit);
        QSqlQuery q(db);
        q.prepare(R"(
            SELECT m.id, m.uid, m.sender, m.subject, m.date, m.body, m.is_html
            FROM messages m JOIN messages_fts f ON f.rowid = m.id
            WHERE m.account = :acc AND messages_fts MATCH :q
            ORDER BY m.id DESC LIMIT :limit
        )");
        q.bindValue(":acc", account);
        q.bindValue(":q", query);
        q.bindValue(":limit", limit);
        if (!q.exec()) {
            // fallback
            QSqlQuery q2(db);
            q2.prepare(R"(
                SELECT id, uid, sender, subject, date, body, is_html FROM messages
                WHERE account=:acc AND (sender LIKE :p OR subject LIKE :p OR body LIKE :p)
                ORDER BY id DESC LIMIT :limit
            )");
            q2.bindValue(":acc", account);
            q2.bindValue(":p", "%" + query + "%");
            q2.bindValue(":limit", limit);
            if (!q2.exec()) return out;
            while (q2.next()) {
                QVariantMap m;
                m["id"] = q2.value(0);
                m["uid"] = q2.value(1);
                m["sender"] = q2.value(2);
                m["subject"] = q2.value(3);
                m["date"] = q2.value(4);
                m["body"] = q2.value(5);
                m["is_html"] = q2.value(6);
                out.append(m);
            }
            return out;
        }
        while (q.next()) {
            QVariantMap m;
            m["id"] = q.value(0);
            m["uid"] = q.value(1);
            m["sender"] = q.value(2);
            m["subject"] = q.value(3);
            m["date"] = q.value(4);
            m["body"] = q.value(5);
            m["is_html"] = q.value(6);
            out.append(m);
        }
        return out;
    }

private:
    QSqlDatabase db;
};

// ----------------------------- Account -------------------------------------

struct AccountConfig {
    QString name;
    QString popHost;
    quint16 popPort = 995;
    bool popUseTls = true;
    QString smtpHost;
    quint16 smtpPort = 465;
    bool smtpUseTls = true;
    QString username;
    QString password; // Replace with secure storage in production
    bool deleteFromServer = false;
    int autoSyncIntervalSec = 0;
    int retryBaseMs = 2000;
};

// ----------------------------- POP3 Worker ---------------------------------
// Performs POP3 sync for a single account in a worker thread.
// Minimal POP3 implementation: USER/PASS, UIDL, RETR, optional DELE.
// Uses QSslSocket for TLS connections.

class Pop3Worker : public QObject {
    Q_OBJECT
public:
    Pop3Worker(const AccountConfig &cfg, Storage *storage, const QString &attachmentsDir)
        : cfg(cfg), storage(storage), attachmentsDir(attachmentsDir) {}

public slots:
    void start() {
        int attempt = 0;
        const int maxAttempts = 3;
        while (attempt < maxAttempts) {
            if (performSync()) {
                emit finished(cfg.name + ": POP3 sync complete");
                return;
            }
            attempt++;
            int backoff = cfg.retryBaseMs * (1 << attempt);
            emit status(cfg.name + ": retrying POP3 in " + QString::number(backoff) + " ms");
            QThread::msleep(backoff);
        }
        emit error(cfg.name + ": POP3 sync failed after retries");
    }

signals:
    void status(const QString &);
    void error(const QString &);
    void finished(const QString &);

private:
    AccountConfig cfg;
    Storage *storage;
    QString attachmentsDir;

    bool performSync() {
        emit status(cfg.name + ": connecting to POP3...");
        QSslSocket socket;
        socket.setPeerVerifyMode(QSslSocket::VerifyNone);
        socket.connectToHostEncrypted(cfg.popHost, cfg.popPort);
        if (!socket.waitForConnected(15000)) {
            emit error(cfg.name + ": POP3 connect failed: " + socket.errorString());
            return false;
        }
        QString greet = readLine(&socket);
        if (!greet.startsWith("+OK")) {
            emit error(cfg.name + ": POP3 server did not greet properly: " + greet);
            socket.disconnectFromHost();
            return false;
        }
        if (!sendCmd(&socket, "USER " + cfg.username) || !readOk(&socket)) {
            emit error(cfg.name + ": POP3 USER failed");
            socket.disconnectFromHost();
            return false;
        }
        if (!sendCmd(&socket, "PASS " + cfg.password) || !readOk(&socket)) {
            emit error(cfg.name + ": POP3 PASS failed");
            socket.disconnectFromHost();
            return false;
        }
        if (!sendCmd(&socket, "UIDL") || !readOk(&socket)) {
            emit error(cfg.name + ": POP3 UIDL failed");
            socket.disconnectFromHost();
            return false;
        }
        QStringList uidLines;
        while (true) {
            QString l = readLine(&socket);
            if (l == ".") break;
            uidLines << l;
        }
        QList<QVariantMap> existing = storage->loadMessages(cfg.name, 10000);
        QSet<QString> existingUids;
        for (auto &m : existing) existingUids.insert(m["uid"].toString());

        for (const QString &line : uidLines) {
            QStringList parts = line.split(' ', Qt::SkipEmptyParts);
            if (parts.size() < 2) continue;
            QString msgNum = parts[0];
            QString uid = parts[1];
            if (existingUids.contains(uid)) continue;
            emit status(cfg.name + ": downloading message " + msgNum);
            if (!sendCmd(&socket, "RETR " + msgNum) || !readOk(&socket)) {
                emit error(cfg.name + ": RETR failed for " + msgNum);
                continue;
            }
            QByteArray raw;
            while (true) {
                if (!socket.waitForReadyRead(15000)) break;
                QByteArray line = socket.readLine();
                if (line.isEmpty()) continue;
                if (line == ".\r\n") break;
                if (line.startsWith("..")) line.remove(0,1);
                raw += line;
            }
            QString body = QString::fromUtf8(raw);
            QString headers, bodyPart;
            int idx = body.indexOf("\r\n\r\n");
            if (idx != -1) {
                headers = body.left(idx);
                bodyPart = body.mid(idx + 4);
            } else {
                headers = body;
                bodyPart = QString();
            }
            QString from = extractHeader(headers, "From");
            QString subject = extractHeader(headers, "Subject");
            QString date = extractHeader(headers, "Date");
            bool isHtml = bodyPart.contains("<html", Qt::CaseInsensitive);
            storage->saveMessage(cfg.name, uid, from, QString(), subject, date, body, isHtml);
            extractAndSaveAttachments(body, uid);
            if (cfg.deleteFromServer) {
                sendCmd(&socket, "DELE " + msgNum);
                readLine(&socket);
            }
        }
        sendCmd(&socket, "QUIT");
        readLine(&socket);
        socket.disconnectFromHost();
        return true;
    }

    bool sendCmd(QSslSocket *s, const QString &cmd) {
        QByteArray out = (cmd + "\r\n").toUtf8();
        qint64 written = s->write(out);
        if (written != out.size()) return false;
        if (!s->waitForBytesWritten(5000)) return false;
        return true;
    }

    QString readLine(QSslSocket *s) {
        if (!s->waitForReadyRead(15000)) return QString();
        QByteArray line = s->readLine();
        return QString::fromUtf8(line).trimmed();
    }

    bool readOk(QSslSocket *s) {
        QString l = readLine(s);
        return l.startsWith("+OK");
    }

    static QString extractHeader(const QString &raw, const QString &name) {
        QRegularExpression rx("^" + QRegularExpression::escape(name) + ":\\s*(.*)$",
                              QRegularExpression::MultilineOption | QRegularExpression::CaseInsensitiveOption);
        QRegularExpressionMatch m = rx.match(raw);
        if (m.hasMatch()) return m.captured(1).trimmed();
        return QString();
    }

    void extractAndSaveAttachments(const QString &rawMessage, const QString &uid) {
        QRegularExpression rx(R"(Content-Disposition:\s*attachment;.*filename="?([^\";\r\n]+)?"?.*?\r\n(?:.*\r\n)*?Content-Transfer-Encoding:\s*base64\r\n([\s\S]*?)(?:\r\n--|\r\n$))",
                              QRegularExpression::CaseInsensitiveOption);
        QRegularExpressionMatchIterator it = rx.globalMatch(rawMessage);
        while (it.hasNext()) {
            QRegularExpressionMatch m = it.next();
            QString filename = m.captured(1).trimmed();
            QString b64 = m.captured(2).trimmed();
            QByteArray data = QByteArray::fromBase64(b64.toUtf8());
            QString dir = attachmentsDir;
            QDir().mkpath(dir);
            QString fname = sanitizeFileName(uid + "_" + filename);
            QString path = dir + "/" + fname;
            QFile f(path);
            if (f.open(QIODevice::WriteOnly)) {
                f.write(data);
                f.close();
                QSqlQuery q(QSqlDatabase::database("mail_connection"));
                q.prepare("SELECT id FROM messages WHERE account=:acc AND uid=:uid");
                q.bindValue(":acc", cfg.name);
                q.bindValue(":uid", uid);
                if (q.exec() && q.next()) {
                    int mid = q.value(0).toInt();
                    storage->saveAttachment(mid, filename, path);
                }
            }
        }
    }
};

// ----------------------------- SMTP Worker ---------------------------------
// Sends queued messages or immediate sends using SMTP AUTH LOGIN and TLS.

class SmtpWorker : public QObject {
    Q_OBJECT
public:
    SmtpWorker(const AccountConfig &cfg, Storage *storage)
        : cfg(cfg), storage(storage) {}

public slots:
    void sendQueued() {
        QList<QVariantMap> queue = storage->loadSendQueue(cfg.name);
        for (auto &item : queue) {
            int id = item["id"].toInt();
            QString from = item["from"].toString();
            QStringList to = item["to"].toString().split(',', Qt::SkipEmptyParts);
            QString subject = item["subject"].toString();
            QString body = item["body"].toString();
            bool isHtml = item["is_html"].toInt() != 0;
            int attempts = item["attempts"].toInt();
            if (attempts > 5) {
                emit error(cfg.name + ": dropping message id " + QString::number(id) + " after too many attempts");
                storage->removeFromQueue(id);
                continue;
            }
            emit status(cfg.name + ": sending queued message id " + QString::number(id));
            bool ok = sendMailInternal(from, to, subject, body, isHtml);
            storage->incrementQueueAttempt(id);
            if (ok) {
                storage->removeFromQueue(id);
                emit finished(cfg.name + ": queued message sent id " + QString::number(id));
            } else {
                emit error(cfg.name + ": failed to send queued message id " + QString::number(id));
            }
        }
    }

    void sendMail(const QString &from, const QStringList &to, const QString &subject, const QString &body, bool isHtml=false) {
        emit status(cfg.name + ": sending message...");
        bool ok = sendMailInternal(from, to, subject, body, isHtml);
        if (ok) emit finished(cfg.name + ": message sent");
        else emit error(cfg.name + ": message send failed");
    }

signals:
    void status(const QString &);
    void error(const QString &);
    void finished(const QString &);

private:
    AccountConfig cfg;
    Storage *storage;

    bool sendMailInternal(const QString &from, const QStringList &to, const QString &subject, const QString &body, bool isHtml) {
        QSslSocket socket;
        socket.setPeerVerifyMode(QSslSocket::VerifyNone);
        socket.connectToHostEncrypted(cfg.smtpHost, cfg.smtpPort);
        if (!socket.waitForConnected(15000)) {
            emit error(cfg.name + ": SMTP connect failed: " + socket.errorString());
            return false;
        }
        QString greet = readLine(&socket);
        if (!greet.startsWith("220")) {
            emit error(cfg.name + ": SMTP greeting failed: " + greet);
            socket.disconnectFromHost();
            return false;
        }
        if (!sendCmd(&socket, "EHLO localhost") || !readStartsWith(&socket, "250")) {
            emit error(cfg.name + ": SMTP EHLO failed");
            socket.disconnectFromHost();
            return false;
        }
        if (!sendCmd(&socket, "AUTH LOGIN") || !readStartsWith(&socket, "334")) {
            emit error(cfg.name + ": SMTP AUTH not accepted");
            socket.disconnectFromHost();
            return false;
        }
        // Use base64Encode overload that accepts QString
        if (!sendCmd(&socket, QString::fromUtf8(base64Encode(cfg.username))) || !readStartsWith(&socket, "334")) {
            emit error(cfg.name + ": SMTP username failed");
            socket.disconnectFromHost();
            return false;
        }
        if (!sendCmd(&socket, QString::fromUtf8(base64Encode(cfg.password))) || !readStartsWith(&socket, "235")) {
            emit error(cfg.name + ": SMTP auth failed");
            socket.disconnectFromHost();
            return false;
        }
        if (!sendCmd(&socket, "MAIL FROM:<" + from + ">") || !readStartsWith(&socket, "250")) {
            emit error(cfg.name + ": MAIL FROM failed");
            socket.disconnectFromHost();
            return false;
        }
        for (const QString &rcpt : to) {
            if (!sendCmd(&socket, "RCPT TO:<" + rcpt.trimmed() + ">") || !readStartsWith(&socket, "250")) {
                emit error(cfg.name + ": RCPT TO failed for " + rcpt);
                socket.disconnectFromHost();
                return false;
            }
        }
        if (!sendCmd(&socket, "DATA") || !readStartsWith(&socket, "354")) {
            emit error(cfg.name + ": DATA command failed");
            socket.disconnectFromHost();
            return false;
        }
        QString mime;
        mime += "From: " + from + "\r\n";
        mime += "To: " + to.join(", ") + "\r\n";
        mime += "Subject: " + subject + "\r\n";
        mime += "Date: " + QDateTime::currentDateTimeUtc().toString(Qt::RFC2822Date) + "\r\n";
        mime += "MIME-Version: 1.0\r\n";
        if (isHtml) mime += "Content-Type: text/html; charset=utf-8\r\n\r\n" + body;
        else mime += "Content-Type: text/plain; charset=utf-8\r\n\r\n" + body;
        mime += "\r\n.\r\n";
        if (!sendRaw(&socket, mime) || !readStartsWith(&socket, "250")) {
            emit error(cfg.name + ": sending message failed");
            socket.disconnectFromHost();
            return false;
        }
        sendCmd(&socket, "QUIT");
        readLine(&socket);
        socket.disconnectFromHost();
        return true;
    }

    bool sendCmd(QSslSocket *s, const QString &cmd) {
        QByteArray out = (cmd + "\r\n").toUtf8();
        qint64 written = s->write(out);
        if (written != out.size()) return false;
        if (!s->waitForBytesWritten(5000)) return false;
        return true;
    }

    bool sendRaw(QSslSocket *s, const QString &data) {
        QByteArray out = data.toUtf8();
        qint64 written = s->write(out);
        if (written != out.size()) return false;
        if (!s->waitForBytesWritten(15000)) return false;
        return true;
    }

    QString readLine(QSslSocket *s) {
        if (!s->waitForReadyRead(15000)) return QString();
        QByteArray line = s->readLine();
        return QString::fromUtf8(line).trimmed();
    }

    bool readStartsWith(QSslSocket *s, const QString &prefix) {
        QString l = readLine(s);
        return l.startsWith(prefix);
    }
};

// ----------------------------- Mail Table Model -----------------------------

struct MailRow {
    qint64 id;
    QString uid;
    QString sender;
    QString subject;
    QString date;
    QString body;
    bool isHtml;
};

class MailTableModel : public QAbstractTableModel {
    Q_OBJECT
public:
    enum Columns { ColSender = 0, ColSubject, ColDate, ColPreviewHtml, ColCount };
    MailTableModel(Storage *storage, const QString &account, QObject *parent = nullptr)
        : QAbstractTableModel(parent), storage(storage), account(account) {
        reload();
    }

    int rowCount(const QModelIndex & = QModelIndex()) const override { return rows.size(); }
    int columnCount(const QModelIndex & = QModelIndex()) const override { return ColCount; }

    QVariant data(const QModelIndex &index, int role) const override {
        if (!index.isValid()) return {};
        const MailRow &r = rows.at(index.row());
        if (role == Qt::DisplayRole) {
            switch (index.column()) {
            case ColSender: return r.sender;
            case ColSubject: return r.subject;
            case ColDate: return r.date;
            case ColPreviewHtml: {
                QString snippet;
                snippet += "<div class='header'><div class='from'>" + safe(r.sender) + "</div>";
                snippet += "<div class='subject'>" + safe(r.subject) + "</div>";
                snippet += "<div class='meta'>" + safe(r.date) + "</div></div>";
                snippet += "<div class='content'>" + (r.isHtml ? r.body : safe(r.body).replace("\n", "<br/>")) + "</div>";
                return snippet;
            }
            default: return {};
            }
        }
        if (role == Qt::UserRole) { // full HTML for preview pane
            return r.isHtml ? r.body : ("<pre style='font-family:monospace;'>" + safe(r.body) + "</pre>");
        }
        if (role == Qt::UserRole + 1) return r.isHtml;
        if (role == Qt::UserRole + 2) return r.id;
        return {};
    }

    QVariant headerData(int section, Qt::Orientation orientation, int role) const override {
        if (orientation != Qt::Horizontal || role != Qt::DisplayRole) return {};
        switch (section) {
        case ColSender: return "Sender";
        case ColSubject: return "Subject";
        case ColDate: return "Date";
        case ColPreviewHtml: return "Preview";
        default: return {};
        }
    }

    void reload() {
        beginResetModel();
        rows.clear();
        QList<QVariantMap> msgs = storage->loadMessages(account);
        for (auto &m : msgs) {
            MailRow r;
            r.id = m["id"].toLongLong();
            r.uid = m["uid"].toString();
            r.sender = m["sender"].toString();
            r.subject = m["subject"].toString();
            r.date = m["date"].toString();
            r.body = m["body"].toString();
            r.isHtml = m["is_html"].toInt() != 0;
            rows.append(r);
        }
        endResetModel();
    }

    void search(const QString &q) {
        beginResetModel();
        rows.clear();
        QList<QVariantMap> msgs = storage->searchMessages(account, q);
        for (auto &m : msgs) {
            MailRow r;
            r.id = m["id"].toLongLong();
            r.uid = m["uid"].toString();
            r.sender = m["sender"].toString();
            r.subject = m["subject"].toString();
            r.date = m["date"].toString();
            r.body = m["body"].toString();
            r.isHtml = m["is_html"].toInt() != 0;
            rows.append(r);
        }
        endResetModel();
    }

private:
    Storage *storage;
    QString account;
    QVector<MailRow> rows;
};

// ----------------------------- HTML Delegate --------------------------------

class HtmlPreviewDelegate : public QStyledItemDelegate {
    Q_OBJECT
public:
    HtmlPreviewDelegate(QObject *parent = nullptr) : QStyledItemDelegate(parent) {}

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override {
        painter->save();
        QColor bg = option.state & QStyle::State_Selected ? QColor("#d6eaff") : QColor("#ffffff");
        painter->fillRect(option.rect, bg);
        painter->setPen(QPen(QColor("#e6e6e6")));
        painter->drawRect(option.rect.adjusted(0,0,-1,-1));
        if (index.column() == MailTableModel::ColPreviewHtml) {
            QString html = index.data(Qt::DisplayRole).toString();
            QTextDocument doc;
            QString css = R"(
                <style>
                  body { font-family: 'Segoe UI', Roboto, Arial; font-size:12px; color:#333; margin:0; }
                  .header { margin-bottom:6px; }
                  .from { color:#2b6fbf; font-weight:700; }
                  .subject { font-weight:600; margin-top:2px; color:#111; }
                  .meta { color:#888; font-size:11px; margin-top:4px; }
                  .content { color:#444; margin-top:8px; font-size:12px; }
                </style>
            )";
            doc.setHtml(css + html);
            doc.setTextWidth(option.rect.width() - 12);
            painter->translate(option.rect.topLeft() + QPoint(6,6));
            doc.drawContents(painter);
        } else {
            QStyleOptionViewItem opt(option);
            initStyleOption(&opt, index);
            opt.backgroundBrush = QBrush(bg);
            opt.displayAlignment = Qt::AlignVCenter | Qt::AlignLeft;
            QStyledItemDelegate::paint(painter, opt, index);
        }
        painter->restore();
    }

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override {
        if (index.column() == MailTableModel::ColPreviewHtml) {
            QTextDocument doc;
            QString html = index.data(Qt::DisplayRole).toString();
            QString css = "<style>body{font-family:Segoe UI, Roboto, Arial; font-size:12px;}</style>";
            doc.setHtml(css + html);
            doc.setTextWidth(400);
            return QSize(doc.idealWidth() + 12, qMin(160, int(doc.size().height()) + 12));
        }
        return QStyledItemDelegate::sizeHint(option, index);
    }
};

// ----------------------------- Filter Proxy --------------------------------

class MailFilterProxy : public QSortFilterProxyModel {
    Q_OBJECT
public:
    MailFilterProxy(QObject *parent = nullptr) : QSortFilterProxyModel(parent) {
        setFilterCaseSensitivity(Qt::CaseInsensitive);
    }

    bool filterAcceptsRow(int source_row, const QModelIndex &source_parent) const override {
        if (filterRegExp().isEmpty()) return true;
        QModelIndex idxSender = sourceModel()->index(source_row, MailTableModel::ColSender, source_parent);
        QModelIndex idxSubject = sourceModel()->index(source_row, MailTableModel::ColSubject, source_parent);
        QModelIndex idxPreview = sourceModel()->index(source_row, MailTableModel::ColPreviewHtml, source_parent);
        QString s = idxSender.data(Qt::DisplayRole).toString();
        QString sub = idxSubject.data(Qt::DisplayRole).toString();
        QString prev = idxPreview.data(Qt::DisplayRole).toString();
        QRegularExpression re(filterRegExp().pattern(), QRegularExpression::CaseInsensitiveOption);
        return s.contains(re) || sub.contains(re) || prev.contains(re);
    }
};

// ----------------------------- Main Window ----------------------------------

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(Storage *storage, const QMap<QString, AccountConfig> &accounts, QWidget *parent = nullptr)
        : QMainWindow(parent), storage(storage), accounts(accounts) {
        setWindowTitle("Qt6 Mail - GridView with Preview");
        resize(1200, 800);

        filterEdit = new QLineEdit;
        filterEdit->setPlaceholderText("Filter by sender, subject, or content...");
        filterEdit->setClearButtonEnabled(true);
        filterEdit->setFixedHeight(34);
        filterEdit->setStyleSheet("QLineEdit { padding:6px; font-size:13px; border-radius:6px; border:1px solid #ccc; }");

        accountsList = new QListWidget;
        accountsList->setFixedWidth(260);

        table = new QTableView;
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setSelectionMode(QAbstractItemView::SingleSelection);
        table->verticalHeader()->setVisible(false);
        table->setShowGrid(false);
        table->setSortingEnabled(true);
        table->horizontalHeader()->setHighlightSections(false);
        table->setStyleSheet(R"(
            QTableView { background: #f7f9fb; border: none; font-family: 'Segoe UI', Roboto, Arial; font-size: 13px; }
            QHeaderView::section { background: #ffffff; padding: 8px; border: 1px solid #e6e6e6; font-weight: 600; }
        )");

        preview = new QTextBrowser;
        preview->setOpenExternalLinks(true);
        preview->setStyleSheet("QTextBrowser { background: #ffffff; border: 1px solid #e6e6e6; padding:12px; }");

        // Compose area (simple)
        composeTo = new QLineEdit;
        composeSubject = new QLineEdit;
        composeBody = new QTextEdit;
        QPushButton *sendBtn = new QPushButton("Send");
        QPushButton *queueBtn = new QPushButton("Queue");

        QWidget *composeWidget = new QWidget;
        QVBoxLayout *compLayout = new QVBoxLayout(composeWidget);
        compLayout->addWidget(new QLabel("To (comma separated):"));
        compLayout->addWidget(composeTo);
        compLayout->addWidget(new QLabel("Subject:"));
        compLayout->addWidget(composeSubject);
        compLayout->addWidget(new QLabel("Body:"));
        compLayout->addWidget(composeBody);
        QHBoxLayout *compBtns = new QHBoxLayout;
        compBtns->addWidget(sendBtn);
        compBtns->addWidget(queueBtn);
        compLayout->addLayout(compBtns);

        // Status log
        statusLog = new QTextEdit;
        statusLog->setReadOnly(true);
        statusLog->setFixedHeight(140);

        // Layout
        QSplitter *split = new QSplitter;
        QWidget *leftWidget = new QWidget;
        QVBoxLayout *leftLayout = new QVBoxLayout(leftWidget);
        leftLayout->setContentsMargins(0,0,0,0);
        leftLayout->addWidget(filterEdit);
        leftLayout->addWidget(table);
        split->addWidget(leftWidget);
        split->addWidget(preview);
        split->addWidget(composeWidget);
        split->setStretchFactor(0, 3);
        split->setStretchFactor(1, 2);
        split->setStretchFactor(2, 2);

        QWidget *main = new QWidget;
        QHBoxLayout *outer = new QHBoxLayout(main);
        outer->addWidget(accountsList);
        outer->addWidget(split);
        outer->setStretch(0, 0);
        outer->setStretch(1, 1);

        QVBoxLayout *root = new QVBoxLayout;
        root->addWidget(main);
        root->addWidget(new QLabel("Status:"));
        root->addWidget(statusLog);

        QWidget *container = new QWidget;
        container->setLayout(root);
        setCentralWidget(container);

        // Menu actions
        QAction *syncAllAct = new QAction("Sync All", this);
        QAction *syncSelAct = new QAction("Sync Selected", this);
        QAction *sendQueueAct = new QAction("Send Queue", this);
        menuBar()->addAction(syncAllAct);
        menuBar()->addAction(syncSelAct);
        menuBar()->addAction(sendQueueAct);

        connect(syncAllAct, &QAction::triggered, this, &MainWindow::onSyncAll);
        connect(syncSelAct, &QAction::triggered, this, &MainWindow::onSyncSelected);
        connect(sendQueueAct, &QAction::triggered, this, &MainWindow::onSendQueue);
        connect(filterEdit, &QLineEdit::textChanged, this, &MainWindow::onFilterChanged);
        connect(accountsList, &QListWidget::currentTextChanged, this, &MainWindow::onAccountChanged);
        connect(table->selectionModel(), &QItemSelectionModel::currentRowChanged, this, &MainWindow::onRowChanged);
        connect(sendBtn, &QPushButton::clicked, this, &MainWindow::onSendClicked);
        connect(queueBtn, &QPushButton::clicked, this, &MainWindow::onQueueClicked);

        // Populate accounts list from provided configs
        for (auto it = accounts.constBegin(); it != accounts.constEnd(); ++it) {
            accountsList->addItem(it.key());
        }
        if (!accounts.isEmpty()) {
            accountsList->setCurrentRow(0);
            setupModelForAccount(accountsList->currentItem()->text());
        }
    }

private slots:
    void onFilterChanged(const QString &text) {
        if (!proxy) return;
        QRegExp rx(text, Qt::CaseInsensitive, QRegExp::FixedString);
        proxy->setFilterRegExp(rx);
    }

    void onAccountChanged(const QString &name) {
        setupModelForAccount(name);
    }

    void onRowChanged(const QModelIndex &current, const QModelIndex &) {
        if (!current.isValid()) {
            preview->clear();
            return;
        }
        QModelIndex src = proxy->mapToSource(current);
        QVariant htmlVar = model->data(model->index(src.row(), MailTableModel::ColPreviewHtml), Qt::UserRole);
        QString html = htmlVar.toString();
        QString css = R"(
            <style>
              body { font-family: 'Segoe UI', Roboto, Arial; color:#222; margin:0; padding:0; }
              .header { border-bottom:1px solid #eee; padding-bottom:8px; margin-bottom:12px; }
              .from { color:#2b6fbf; font-weight:700; }
              .subject { font-size:18px; margin-top:6px; color:#111; }
              .meta { color:#888; font-size:12px; margin-top:6px; }
              .content { margin-top:14px; line-height:1.45; color:#333; }
            </style>
        )";
        preview->setHtml(css + html);
    }

    void onSyncAll() {
        for (const QString &name : accounts.keys()) startPop3ForAccount(name);
    }

    void onSyncSelected() {
        QListWidgetItem *it = accountsList->currentItem();
        if (!it) return;
        startPop3ForAccount(it->text());
    }

    void onSendQueue() {
        QListWidgetItem *it = accountsList->currentItem();
        if (!it) {
            appendStatus("Select an account to send queued messages from.");
            return;
        }
        QString name = it->text();
        if (!accounts.contains(name)) return;
        AccountConfig cfg = accounts[name];
        SmtpWorker *w = new SmtpWorker(cfg, storage);
        QThread *t = new QThread;
        w->moveToThread(t);
        connect(t, &QThread::started, w, &SmtpWorker::sendQueued);
        connect(w, &SmtpWorker::status, this, &MainWindow::appendStatus);
        connect(w, &SmtpWorker::error, this, &MainWindow::appendStatus);
        connect(w, &SmtpWorker::finished, this, &MainWindow::appendStatus);
        connect(w, &SmtpWorker::finished, this, [=](){ w->deleteLater(); t->quit(); t->wait(); t->deleteLater(); });
        t->start();
    }

    void onSendClicked() {
        QListWidgetItem *it = accountsList->currentItem();
        if (!it) { appendStatus("Select an account to send from."); return; }
        QString name = it->text();
        if (!accounts.contains(name)) return;
        AccountConfig cfg = accounts[name];
        QString from = cfg.username;
        QStringList to = composeTo->text().split(',', Qt::SkipEmptyParts);
        QString subj = composeSubject->text();
        QString body = composeBody->toPlainText();
        SmtpWorker *w = new SmtpWorker(cfg, storage);
        QThread *t = new QThread;
        w->moveToThread(t);
        connect(t, &QThread::started, this, [=](){ w->sendMail(from, to, subj, body, false); });
        connect(w, &SmtpWorker::status, this, &MainWindow::appendStatus);
        connect(w, &SmtpWorker::error, this, &MainWindow::appendStatus);
        connect(w, &SmtpWorker::finished, this, [=](const QString &s){ appendStatus(s); w->deleteLater(); t->quit(); t->wait(); t->deleteLater(); });
        t->start();
    }

    void onQueueClicked() {
        QListWidgetItem *it = accountsList->currentItem();
        if (!it) { appendStatus("Select an account to queue from."); return; }
        QString name = it->text();
        if (!accounts.contains(name)) return;
        QString from = accounts[name].username;
        QStringList to = composeTo->text().split(',', Qt::SkipEmptyParts);
        QString subj = composeSubject->text();
        QString body = composeBody->toPlainText();
        storage->enqueueSend(name, from, to, subj, body, false);
        appendStatus(name + ": message queued for sending");
    }

    void appendStatus(const QString &s) {
        statusLog->append(QString("[%1] %2").arg(QDateTime::currentDateTime().toString(), s));
    }

    void setupModelForAccount(const QString &name) {
        if (!accounts.contains(name)) return;
        if (models.contains(name)) {
            model = models[name];
        } else {
            MailTableModel *m = new MailTableModel(storage, name, this);
            models[name] = m;
            model = m;
        }
        if (proxy) {
            // delete previous proxy safely
            proxy->deleteLater();
            proxy = nullptr;
        }
        proxy = new MailFilterProxy(this);
        proxy->setSourceModel(model);
        table->setModel(proxy);
        HtmlPreviewDelegate *delegate = new HtmlPreviewDelegate(this);
        table->setItemDelegateForColumn(MailTableModel::ColPreviewHtml, delegate);
        table->setColumnWidth(MailTableModel::ColSender, 260);
        table->setColumnWidth(MailTableModel::ColSubject, 360);
        table->setColumnWidth(MailTableModel::ColDate, 160);
        table->horizontalHeader()->setSectionResizeMode(MailTableModel::ColPreviewHtml, QHeaderView::Stretch);
        if (proxy->rowCount() > 0) {
            table->selectRow(0);
            QModelIndex idx = proxy->index(0, 0);
            onRowChanged(idx, QModelIndex());
        } else {
            preview->clear();
        }
    }

    void startPop3ForAccount(const QString &name) {
        if (!accounts.contains(name)) return;
        AccountConfig cfg = accounts[name];
        QString attachDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/" + name + "/attachments";
        Pop3Worker *w = new Pop3Worker(cfg, storage, attachDir);
        QThread *t = new QThread;
        w->moveToThread(t);
        connect(t, &QThread::started, w, &Pop3Worker::start);
        connect(w, &Pop3Worker::status, this, &MainWindow::appendStatus);
        connect(w, &Pop3Worker::error, this, &MainWindow::appendStatus);
        connect(w, &Pop3Worker::finished, this, [=](const QString &s){
            appendStatus(s);
            if (models.contains(name)) models[name]->reload();
            w->deleteLater();
            t->quit();
            t->wait();
            t->deleteLater();
        });
        t->start();
    }

private:
    Storage *storage;
    QMap<QString, AccountConfig> accounts;

    QListWidget *accountsList;
    QLineEdit *filterEdit;
    QTableView *table;
    QTextBrowser *preview;
    QLineEdit *composeTo;
    QLineEdit *composeSubject;
    QTextEdit *composeBody;
    QTextEdit *statusLog;

    QMap<QString, MailTableModel*> models;
    MailTableModel *model = nullptr;
    MailFilterProxy *proxy = nullptr;
};

// ----------------------------- main ----------------------------------------

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QApplication::setStyle("fusion");

    if (!QSqlDatabase::isDriverAvailable("QSQLITE")) {
        QMessageBox::critical(nullptr, "Error", "QSQLITE driver not available");
        return 1;
    }

    // Initialize storage
    QString dbPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/mail.db";
    Storage storage(dbPath);

    // Two static accounts (emails provided). Passwords intentionally empty.
    // Set cfg.password securely before using network features.
    QMap<QString, AccountConfig> accounts;

    AccountConfig outlook;
    outlook.name = "outlook";
    outlook.popHost = "pop-mail.outlook.com";
    outlook.popPort = 995;
    outlook.popUseTls = true;
    outlook.smtpHost = "smtp-mail.outlook.com";
    outlook.smtpPort = 465;
    outlook.smtpUseTls = true;
    outlook.username = "josh.ricky.junior@outlook.com";
    outlook.password = ""; // <<-- set password here or use secure retrieval
    outlook.deleteFromServer = false;
    accounts.insert(outlook.name, outlook);

    AccountConfig gmail;
    gmail.name = "gmail";
    gmail.popHost = "pop.gmail.com";
    gmail.popPort = 995;
    gmail.popUseTls = true;
    gmail.smtpHost = "smtp.gmail.com";
    gmail.smtpPort = 465;
    gmail.smtpUseTls = true;
    gmail.username = "josh.ricky.junior@gmail.com";
    gmail.password = ""; // <<-- set password here or use OAuth2/app password
    gmail.deleteFromServer = false;
    accounts.insert(gmail.name, gmail);

    MainWindow w(&storage, accounts);
    w.show();
    return app.exec();
}

#include "main.moc"
