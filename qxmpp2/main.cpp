// main.cpp
// Xmpp VoIP client scaffold with improved UI/layout/usability
// Build with Qt6 (Widgets, Network), QXmpp, and -lasound. Enable AUTOMOC.

#include <QApplication>
#include <QMainWindow>
#include <QDialog>
#include <QDockWidget>
#include <QToolBar>
#include <QAction>
#include <QMenuBar>
#include <QStatusBar>
#include <QSplitter>
#include <QListWidget>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QPlainTextEdit>
#include <QTextEdit>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QComboBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QInputDialog>
#include <QMessageBox>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QTimer>
#include <QStyle>
#include <QIcon>
#include <QActionGroup>
#include <QShortcut>
#include <QKeySequence>
#include <QMenu>
#include <QSortFilterProxyModel>
#include <QListView>
#include <QStandardItemModel>
#include <QStandardItem>
#include <QSizePolicy>
#include <QDebug>
#include <QDir>
#include <QSettings>
#include <QRandomGenerator>
#include <QMetaType>
#include <QThread>
#include <QMutex>
#include <QStandardPaths>
#include <QtWidgets/QStackedWidget>

#include <memory>
#include <thread>
#include <atomic>
#include <vector>
#include <cmath>
#include <mutex>
#include <sstream>

// qxmpp includes
#include <QXmppClient.h>
#include <QXmppConfiguration.h>
#include <QXmppRosterManager.h>
#include <QXmppPresence.h>
#include <QXmppMessage.h>
#include <QXmppRosterIq.h>

// alsa
#include <alsa/asoundlib.h>

// -----------------------------------------------------------------------------
// Utilities
// -----------------------------------------------------------------------------
static QString nowString() {
    return QDateTime::currentDateTime().toString(Qt::ISODate);
}

static QString appDataPath() {
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
}

static void ensureDirExists(const QString &path) {
    QDir d(path);
    if (!d.exists()) d.mkpath(".");
}

// -----------------------------------------------------------------------------
// Logger
// -----------------------------------------------------------------------------
class Logger : public QObject {
    Q_OBJECT
public:
    explicit Logger(QObject *parent = nullptr) : QObject(parent) {
        ensureDirExists(appDataPath());
        QString logFile = appDataPath() + "/xmpp_voip.log";
        m_file.setFileName(logFile);
        m_file.open(QIODevice::Append | QIODevice::Text);
    }
    ~Logger() override {
        if (m_file.isOpen()) m_file.close();
    }
    void log(const QString &msg) {
        QString line = QString("[%1] %2").arg(nowString(), msg);
        emit newLog(line);
        if (m_file.isOpen()) {
            QTextStream ts(&m_file);
            ts << line << "\n";
            ts.flush();
        }
        qDebug().noquote() << line;
    }
signals:
    void newLog(const QString &line);
private:
    QFile m_file;
};

// -----------------------------------------------------------------------------
// SettingsManager
// -----------------------------------------------------------------------------
class SettingsManager {
public:
    SettingsManager() : m_settings("ExampleOrg", "XmppVoipExpanded") {}
    void setValue(const QString &k, const QVariant &v) { m_settings.setValue(k, v); }
    QVariant value(const QString &k, const QVariant &def = QVariant()) { return m_settings.value(k, def); }
    void sync() { m_settings.sync(); }
private:
    QSettings m_settings;
};

// -----------------------------------------------------------------------------
// ToneGenerator
// -----------------------------------------------------------------------------
class ToneGenerator {
public:
    ToneGenerator(int sampleRate = 8000) : m_sampleRate(sampleRate) {}
    QByteArray sineTone(int ms, double freq, double amplitude = 3000.0) {
        int samples = (m_sampleRate * ms) / 1000;
        QByteArray ba;
        ba.resize(samples * 2);
        qint16 *ptr = reinterpret_cast<qint16 *>(ba.data());
        for (int i = 0; i < samples; ++i) {
            double t = static_cast<double>(i) / m_sampleRate;
            double v = sin(2.0 * M_PI * freq * t) * amplitude;
            ptr[i] = static_cast<qint16>(v);
        }
        return ba;
    }
    QByteArray silence(int ms) {
        int samples = (m_sampleRate * ms) / 1000;
        QByteArray ba;
        ba.resize(samples * 2);
        memset(ba.data(), 0, ba.size());
        return ba;
    }
    QByteArray waitingPattern() {
        QByteArray out;
        out.append(sineTone(1000, 440.0, 4000.0));
        out.append(silence(3000));
        return out;
    }
    QByteArray busyPattern() {
        QByteArray out;
        out.append(sineTone(500, 480.0, 3500.0));
        out.append(sineTone(500, 620.0, 3500.0));
        return out;
    }
    QByteArray wrongNumberPattern() {
        QByteArray out;
        out.append(sineTone(200, 600.0, 4000.0));
        out.append(silence(100));
        out.append(sineTone(200, 600.0, 4000.0));
        return out;
    }
    QByteArray ringPattern() {
        QByteArray out;
        out.append(sineTone(200, 440.0, 4000.0));
        out.append(silence(200));
        out.append(sineTone(200, 440.0, 4000.0));
        out.append(silence(2000));
        return out;
    }
private:
    int m_sampleRate;
};

// -----------------------------------------------------------------------------
// G.711 μ-law (PCMU) Encoder/Decoder
// -----------------------------------------------------------------------------
static const int G711_BIAS = 0x84; // 132
static const int G711_CLIP = 32635;

static inline unsigned char linear2ulawSample(int pcmVal) {
    int mask;
    int seg;
    unsigned char uval;
    if (pcmVal < 0) {
        pcmVal = -pcmVal;
        mask = 0x7F;
    } else {
        mask = 0xFF;
    }
    if (pcmVal > G711_CLIP) pcmVal = G711_CLIP;
    pcmVal += G711_BIAS;
    int value = pcmVal;
    seg = 0;
    for (int v = value >> 7; v; v >>= 1) seg++;
    if (seg >= 8) seg = 7;
    uval = (unsigned char)((seg << 4) | ((pcmVal >> (seg + 3)) & 0x0F));
    uval ^= mask;
    return uval;
}

static inline int ulaw2linearSample(unsigned char uVal) {
    uVal = ~uVal;
    int sign = (uVal & 0x80);
    int seg = (uVal & 0x70) >> 4;
    int quant = uVal & 0x0F;
    int t = ((quant << 3) + G711_BIAS) << (seg ? (seg - 1) : 0);
    if (seg > 0) t = ((quant << 3) + G711_BIAS) << (seg - 1);
    return sign ? -t : t;
}

static QByteArray pcm16ToG711u(const QByteArray &pcm16le) {
    int samples = pcm16le.size() / 2;
    QByteArray out;
    out.resize(samples);
    const qint16 *in = reinterpret_cast<const qint16 *>(pcm16le.constData());
    for (int i = 0; i < samples; ++i) {
        int sample = static_cast<int>(in[i]);
        out[i] = static_cast<char>(linear2ulawSample(sample));
    }
    return out;
}

static QByteArray g711uToPcm16(const QByteArray &g711) {
    int samples = g711.size();
    QByteArray out;
    out.resize(samples * 2);
    qint16 *ptr = reinterpret_cast<qint16 *>(out.data());
    for (int i = 0; i < samples; ++i) {
        unsigned char u = static_cast<unsigned char>(g711.at(i));
        int s = ulaw2linearSample(u);
        if (s > 32767) s = 32767;
        if (s < -32768) s = -32768;
        ptr[i] = static_cast<qint16>(s);
    }
    return out;
}

// -----------------------------------------------------------------------------
// AlsaAudioEngine (fixed queued invoke signature to avoid stack-smash)
// -----------------------------------------------------------------------------
class AlsaAudioEngine : public QObject {
    Q_OBJECT
public:
    AlsaAudioEngine(QObject *parent = nullptr)
        : QObject(parent),
          m_deviceName("default"),
          m_sampleRate(8000),
          m_channels(1),
          m_captureHandle(nullptr),
          m_playbackHandle(nullptr),
          m_running(false),
          m_agcEnabled(true),
          m_agcTargetRms(1000.0),
          m_agcGain(1.0),
          m_agcAttack(0.02),
          m_agcRelease(0.1),
          m_muted(false)
    {}

    ~AlsaAudioEngine() override { stop(); }

    static QStringList availableDevices() {
        QStringList list;
        list << "default";
        void **hints = nullptr;
        if (snd_device_name_hint(-1, "pcm", &hints) == 0 && hints) {
            for (void **n = hints; *n != nullptr; ++n) {
                char *name = snd_device_name_get_hint(*n, "NAME");
                if (name) {
                    QString s = QString::fromLocal8Bit(name);
                    if (!list.contains(s)) list << s;
                    free(name);
                }
            }
            snd_device_name_free_hint(hints);
        }
        return list;
    }

    void setDeviceName(const QString &dev) { std::lock_guard<std::mutex> lock(m_mutex); m_deviceName = dev.toStdString(); }
    QString deviceName() const { std::lock_guard<std::mutex> lock(m_mutex); return QString::fromStdString(m_deviceName); }
    void setSampleRate(unsigned int rate) { std::lock_guard<std::mutex> lock(m_mutex); m_sampleRate = rate; }
    unsigned int sampleRate() const { std::lock_guard<std::mutex> lock(m_mutex); return m_sampleRate; }
    void setChannels(unsigned int ch) { std::lock_guard<std::mutex> lock(m_mutex); m_channels = ch; }
    unsigned int channels() const { std::lock_guard<std::mutex> lock(m_mutex); return m_channels; }
    void setAgcEnabled(bool on) { m_agcEnabled = on; }
    void setAgcTargetRms(double v) { m_agcTargetRms = v; }
    void setAgcAttack(double v) { m_agcAttack = v; }
    void setAgcRelease(double v) { m_agcRelease = v; }
    void setMuted(bool m) { m_muted = m; }

    bool init() { return initCapture() && initPlayback(); }

    bool initCapture() {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_captureHandle) return true;
        int err;
        snd_pcm_hw_params_t *params = nullptr;
        snd_pcm_t *handle = nullptr;
        if ((err = snd_pcm_open(&handle, m_deviceName.c_str(), SND_PCM_STREAM_CAPTURE, 0)) < 0) {
            qWarning() << "ALSA capture open error:" << snd_strerror(err);
            return false;
        }
        snd_pcm_hw_params_malloc(&params);
        snd_pcm_hw_params_any(handle, params);
        snd_pcm_hw_params_set_access(handle, params, SND_PCM_ACCESS_RW_INTERLEAVED);
        snd_pcm_hw_params_set_format(handle, params, SND_PCM_FORMAT_S16_LE);
        snd_pcm_hw_params_set_channels(handle, params, m_channels);
        unsigned int rate = m_sampleRate;
        snd_pcm_hw_params_set_rate_near(handle, params, &rate, 0);
        snd_pcm_hw_params(handle, params);
        snd_pcm_hw_params_free(params);
        snd_pcm_prepare(handle);
        m_captureHandle = handle;
        return true;
    }

    bool initPlayback() {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_playbackHandle) return true;
        int err;
        snd_pcm_hw_params_t *params = nullptr;
        snd_pcm_t *handle = nullptr;
        if ((err = snd_pcm_open(&handle, m_deviceName.c_str(), SND_PCM_STREAM_PLAYBACK, 0)) < 0) {
            qWarning() << "ALSA playback open error:" << snd_strerror(err);
            return false;
        }
        snd_pcm_hw_params_malloc(&params);
        snd_pcm_hw_params_any(handle, params);
        snd_pcm_hw_params_set_access(handle, params, SND_PCM_ACCESS_RW_INTERLEAVED);
        snd_pcm_hw_params_set_format(handle, params, SND_PCM_FORMAT_S16_LE);
        snd_pcm_hw_params_set_channels(handle, params, m_channels);
        unsigned int rate = m_sampleRate;
        snd_pcm_hw_params_set_rate_near(handle, params, &rate, 0);
        snd_pcm_hw_params(handle, params);
        snd_pcm_hw_params_free(params);
        snd_pcm_prepare(handle);
        m_playbackHandle = handle;
        return true;
    }

    void start() {
        if (m_running.load()) return;
        if (!init()) {
            qWarning() << "AlsaAudioEngine: init failed";
            return;
        }
        m_running.store(true);
        m_thread = std::thread([this]() { this->captureLoop(); });
    }

    void stop() {
        if (!m_running.load()) return;
        m_running.store(false);
        if (m_thread.joinable()) m_thread.join();
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_captureHandle) { snd_pcm_close(m_captureHandle); m_captureHandle = nullptr; }
        if (m_playbackHandle) { snd_pcm_close(m_playbackHandle); m_playbackHandle = nullptr; }
    }

    ssize_t writePlayback(const char *data, size_t bytes) {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (!m_playbackHandle) return -1;
        snd_pcm_sframes_t frames = snd_pcm_writei(m_playbackHandle, data, bytes / (2 * m_channels));
        if (frames < 0) frames = snd_pcm_recover(m_playbackHandle, frames, 0);
        if (frames < 0) {
            qWarning() << "ALSA write error:" << snd_strerror(frames);
            return -1;
        }
        return frames * (2 * m_channels);
    }

    void playPcm(const QByteArray &pcm) {
        if (m_muted) return;
        writePlayback(pcm.constData(), static_cast<size_t>(pcm.size()));
    }

signals:
    void frameCaptured(const QByteArray &pcm);

private:
    void captureLoop() {
        const size_t bufferBytes = 3200;
        std::vector<char> buffer(bufferBytes);
        while (m_running.load()) {
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                if (!m_captureHandle) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(50));
                    continue;
                }
            }
            snd_pcm_sframes_t frames = snd_pcm_readi(m_captureHandle, buffer.data(), bufferBytes / (2 * m_channels));
            if (frames < 0) {
                frames = snd_pcm_recover(m_captureHandle, frames, 0);
            }
            if (frames < 0) {
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
                continue;
            }
            size_t bytes = static_cast<size_t>(frames) * 2 * m_channels;
            QByteArray pcm(buffer.data(), static_cast<int>(bytes));
            if (m_agcEnabled) pcm = applyAgc(pcm);
            // Use queued invoke with exact type Q_ARG(QByteArray, pcm)
            QMetaObject::invokeMethod(this, "emitFrameCaptured", Qt::QueuedConnection, Q_ARG(QByteArray, pcm));
        }
    }

    // IMPORTANT: slot signature must match Q_ARG type exactly for queued connections.
    Q_SLOT void emitFrameCaptured(QByteArray pcm) { emit frameCaptured(pcm); }

    QByteArray applyAgc(const QByteArray &pcm) {
        if (pcm.isEmpty()) return pcm;
        int samples = pcm.size() / 2;
        const qint16 *in = reinterpret_cast<const qint16 *>(pcm.constData());
        QByteArray out;
        out.resize(pcm.size());
        qint16 *outPtr = reinterpret_cast<qint16 *>(out.data());
        double sum = 0.0;
        for (int i = 0; i < samples; ++i) {
            double s = static_cast<double>(in[i]);
            sum += s * s;
        }
        double rms = (samples > 0) ? sqrt(sum / samples) : 0.0;
        double desiredGain = 1.0;
        if (rms > 1e-6) desiredGain = m_agcTargetRms / rms;
        if (desiredGain > 10.0) desiredGain = 10.0;
        if (desiredGain < 0.1) desiredGain = 0.1;
        if (desiredGain > m_agcGain) {
            m_agcGain += (desiredGain - m_agcGain) * m_agcAttack;
        } else {
            m_agcGain += (desiredGain - m_agcGain) * m_agcRelease;
        }
        for (int i = 0; i < samples; ++i) {
            double v = static_cast<double>(in[i]) * m_agcGain;
            if (v > 32767.0) v = 32767.0;
            if (v < -32768.0) v = -32768.0;
            outPtr[i] = static_cast<qint16>(v);
        }
        return out;
    }

    std::string m_deviceName;
    unsigned int m_sampleRate;
    unsigned int m_channels;
    snd_pcm_t *m_captureHandle;
    snd_pcm_t *m_playbackHandle;
    std::thread m_thread;
    std::atomic<bool> m_running;
    mutable std::mutex m_mutex;

    std::atomic<bool> m_agcEnabled;
    double m_agcTargetRms;
    double m_agcGain;
    double m_agcAttack;
    double m_agcRelease;

    std::atomic<bool> m_muted;
};

// -----------------------------------------------------------------------------
// CallManager
// -----------------------------------------------------------------------------
class CallManager : public QObject {
    Q_OBJECT
public:
    CallManager(AlsaAudioEngine *audio, Logger *logger, QObject *parent = nullptr)
        : QObject(parent), m_audio(audio), m_logger(logger), m_active(false), m_tonePlaying(false),
          m_toneGen(8000), m_mockRemote(false)
    {
        if (m_audio) connect(m_audio, &AlsaAudioEngine::frameCaptured, this, &CallManager::onLocalFrame);
    }

    ~CallManager() override { stopCall(); }

    void startCall(const QString &peerJid) {
        if (m_active) return;
        m_peer = peerJid;
        if (m_logger) m_logger->log(QString("Starting call to %1").arg(peerJid));
        if (m_audio) m_audio->start();
        m_active = true;
        playRingback();
        emit callStarted(peerJid);
    }

    void stopCall() {
        if (!m_active) return;
        stopTone();
        if (m_audio) m_audio->stop();
        if (m_logger) m_logger->log(QString("Stopped call with %1").arg(m_peer));
        emit callEnded(m_peer);
        m_active = false;
        m_peer.clear();
    }

    void hangup() { stopCall(); }

    void setMockRemote(bool on) { m_mockRemote = on; }

signals:
    void callStarted(const QString &jid);
    void callEnded(const QString &jid);
    void remoteFrame(const QByteArray &pcmEncoded);

private slots:
    void onLocalFrame(const QByteArray &pcm16le) {
        if (!m_active) return;
        QByteArray g711 = pcm16ToG711u(pcm16le);
        if (m_mockRemote) {
            QByteArray payload = g711;
            QTimer::singleShot(30 + QRandomGenerator::global()->bounded(40), this, [this, payload]() {
                QByteArray pcmOut = g711uToPcm16(payload);
                if (m_audio) m_audio->playPcm(pcmOut);
                emit remoteFrame(payload);
            });
        } else {
            if (!m_tonePlaying && m_audio) {
                QByteArray pcmOut = g711uToPcm16(g711);
                m_audio->playPcm(pcmOut);
            }
        }
    }

private:
    void playRingback() {
        stopTone();
        m_tonePlaying = true;
        m_toneTimer = std::make_unique<QTimer>();
        connect(m_toneTimer.get(), &QTimer::timeout, this, [this]() {
            QByteArray p = m_toneGen.waitingPattern();
            if (m_audio) m_audio->playPcm(p);
        });
        if (m_audio) m_audio->playPcm(m_toneGen.waitingPattern());
        m_toneTimer->start(4000);
    }
    void stopTone() {
        m_tonePlaying = false;
        if (m_toneTimer) {
            m_toneTimer->stop();
            m_toneTimer.reset();
        }
    }

    AlsaAudioEngine *m_audio;
    Logger *m_logger;
    bool m_active;
    QString m_peer;
    bool m_tonePlaying;
    std::unique_ptr<QTimer> m_toneTimer;
    ToneGenerator m_toneGen;
    bool m_mockRemote;
};

// -----------------------------------------------------------------------------
// XmppController
// -----------------------------------------------------------------------------
class XmppController : public QObject {
    Q_OBJECT
public:
    XmppController(Logger *logger, QObject *parent = nullptr)
        : QObject(parent), m_logger(logger), m_client(new QXmppClient()), m_rosterMgr(nullptr)
    {
        connect(m_client.get(), &QXmppClient::connected, this, &XmppController::onConnected);
        connect(m_client.get(), &QXmppClient::disconnected, this, &XmppController::onDisconnected);
        connect(m_client.get(), &QXmppClient::error, this, &XmppController::onError);
        connect(m_client.get(), &QXmppClient::messageReceived, this, &XmppController::onMessageReceived);
        m_rosterMgr = m_client->findExtension<QXmppRosterManager>();
        if (m_rosterMgr) {
            connect(m_rosterMgr, &QXmppRosterManager::rosterReceived, this, &XmppController::onRosterReceived);
            connect(m_rosterMgr, &QXmppRosterManager::presenceChanged, this, &XmppController::onPresenceChanged);
        }
    }

    ~XmppController() override {
        if (m_client->isConnected()) m_client->disconnectFromServer();
    }

    void connectToServer(const QString &jid, const QString &password, const QString &host = QString(), int port = 5222) {
        QXmppConfiguration cfg;
        cfg.setJid(jid);
        cfg.setPassword(password);
        if (!host.isEmpty()) cfg.setHost(host);
        cfg.setPort(port);
        if (m_logger) m_logger->log(QString("Connecting to XMPP: %1").arg(jid));
        m_client->connectToServer(cfg);
    }

    void disconnectFromServer() {
        if (m_client->isConnected()) {
            m_client->disconnectFromServer();
            if (m_logger) m_logger->log("Disconnecting from XMPP");
        }
    }

    bool isConnected() const { return m_client->isConnected(); }
    QString currentJid() const { return m_client->configuration().jid(); }

    // Return list of roster JIDs (local cache)
    QStringList rosterJids() const {
        return m_localRoster;
    }

    void addRosterItem(const QString &jid) {
        if (!m_localRoster.contains(jid)) m_localRoster << jid;
        if (m_rosterMgr) m_rosterMgr->addItem(jid);
        emit rosterUpdated();
    }

    void removeRosterItem(const QString &jid) {
        m_localRoster.removeAll(jid);
        if (m_rosterMgr) m_rosterMgr->removeItem(jid);
        emit rosterUpdated();
    }

    void sendMessage(const QString &to, const QString &body) {
        QXmppMessage msg;
        msg.setTo(to);
        msg.setBody(body);
        m_client->sendPacket(msg);
        if (m_logger) m_logger->log(QString("Sent message to %1: %2").arg(to, body));
    }

    // Return presence object for a bare JID (resource empty)
    QXmppPresence presenceObject(const QString &jid) const {
        if (m_rosterMgr) {
            return m_rosterMgr->getPresence(jid, QString());
        }
        return QXmppPresence();
    }

    // Convenience method returning Type
    QXmppPresence::Type presence(const QString &jid) const {
        return presenceObject(jid).type();
    }

signals:
    void connected();
    void disconnected();
    void rosterUpdated();
    void presenceUpdated(const QString &jid, const QString &resource);
    void messageReceived(const QString &from, const QString &body);

private slots:
    void onConnected() { if (m_logger) m_logger->log("XMPP connected"); emit connected(); }
    void onDisconnected() { if (m_logger) m_logger->log("XMPP disconnected"); emit disconnected(); }
    void onError(QXmppClient::Error err) { Q_UNUSED(err); if (m_logger) m_logger->log("XMPP error occurred"); }
    void onRosterReceived() {
        if (m_logger) m_logger->log("Roster received");
        // Many QXmpp versions differ in roster accessors; keep a local cache.
        // If your QXmpp version exposes roster items via QXmppRosterManager,
        // you can populate m_localRoster here by adapting to that API.
        emit rosterUpdated();
    }
    void onPresenceChanged(const QString &jid, const QString &resource) {
        if (m_logger) m_logger->log(QString("Presence changed: %1 (%2)").arg(jid, resource));
        emit presenceUpdated(jid, resource);
        emit rosterUpdated();
    }
    void onMessageReceived(const QXmppMessage &msg) {
        QString from = msg.from();
        QString body = msg.body();
        if (m_logger) m_logger->log(QString("Message received from %1: %2").arg(from, body));
        emit messageReceived(from, body);
    }

private:
    Logger *m_logger;
    std::unique_ptr<QXmppClient> m_client;
    QXmppRosterManager *m_rosterMgr;
    QStringList m_localRoster;
};

// -----------------------------------------------------------------------------
// SetupWindow - separate setup dialog with multiple server comboboxes
// -----------------------------------------------------------------------------
class SetupWindow : public QDialog {
    Q_OBJECT
public:
    explicit SetupWindow(SettingsManager *settings, QWidget *parent = nullptr)
        : QDialog(parent), m_settings(settings)
    {
        setWindowTitle("Setup - Servers and Preferences");
        setModal(true);
        resize(520, 360);

        auto *mainLayout = new QVBoxLayout(this);
        auto *form = new QFormLayout();

        // Domain list
        m_domainCombo = new QComboBox(this);
        const QStringList domains = {
            "01337.io","01337.ru","0day.im","0day.la","0nl1ne.at","4nuts.de","5222.de","07f.de",
            "aegir.tech","agilim.de","anoxinon.me","aszlig.net","bitquell.de","blah.im","boese-ban.de",
            "chat.sum7.eu","chatpointcharly.de","chatterboxtown.us","ch3kr.net","climm.org","coniuncte.de",
            "conversations.im","crab.im","cypherpunks.it","deshalbfrei.org","dismail.de","draugr.de",
            "egbers.info","fnord.im","freifunk.im","fritz-elfert.de","hell.la","hookipa.net",
            "hot-chilli.eu","hot-chilli.net","im.hot-chilli.eu","im.hot-chilli.net","ignite-realtime.org",
            "jab.im","jabb3r.de","jabb3r.org","jabber-br.org","jabber-hosting.de","jabber.de",
            "jabber.hot-chilli.eu","jabber.hot-chilli.net","jabber.tcpreset.net","jabber.today","jabber.uk",
            "jabbers.one","jabberwiki.de","jabbxi.de","jabjab.de","laberzentrale.de","magicbroccoli.de",
            "monocles.de","nixnet.services","pimux.de","rows.im","schwatzi.de","steinzimmer.de",
            "trashserver.net","ybgood.de","yax.im","xmpp.de","xmpp-hosting.de","xmpp.is","zom.im",
            "jabber.calyxinstitute.org","chat.between-us.online","jabber.fischeremail.de",
            "jabber.juze-cr.de","jabber.luks.uni-hannover.de","jabber.strato.de","jabber-germany.de",
            "chat.diginex.eu","jabber.ccc.de","jabber.metal-crew.de","jabber.fritz-elfert.de",
            "jabber.nerdica.net","jabber.windfluechter.org","xmpp.social","ubuntu-jabber.net",
            "verdammung.org","xabber.de","planetjabber.de","jabberforum.de","pad7.de","bangpath.net",
            "nerdculture.de","nerdwind.de","jabber.hot-chilli.im","openim.de","openim.eu","xmpp.online",
            "jabber.lisp.de","jabber.schuetz-net.de","jabber.debin.net","jabber.systemli.org","tchncs.de",
            "wiuwiu.de","bommboo.de","worlio.com","jabber.jitsi.net","jabber.kjs.net","xmpp.tk",
            "xmpp.zone","xmpp.earth","xmpp.eco.br","xmpp.party","xmpp.sh"
        };
        m_domainCombo->addItems(domains);

        // Three server comboboxes (primary/secondary/tertiary)
        m_serverPrimary = new QComboBox(this);
        m_serverSecondary = new QComboBox(this);
        m_serverTertiary = new QComboBox(this);
        m_serverPrimary->setEditable(true);
        m_serverSecondary->setEditable(true);
        m_serverTertiary->setEditable(true);

        // Prefill server comboboxes with host:5222 entries
        QStringList serverEntries;
        for (const QString &d : domains) {
            serverEntries << QString("%1:5222").arg(d);
            serverEntries << d;
        }
        serverEntries.removeDuplicates();
        m_serverPrimary->addItems(serverEntries);
        m_serverSecondary->addItems(serverEntries);
        m_serverTertiary->addItems(serverEntries);

        // Port spinbox (global default)
        m_portSpin = new QSpinBox(this);
        m_portSpin->setRange(1, 65535);
        m_portSpin->setValue(5222);

        // Additional options
        m_mockMode = new QCheckBox("Enable mock mode (no network)", this);
        m_agcCheck = new QCheckBox("Enable AGC (audio gain control)", this);

        form->addRow("Default Domain:", m_domainCombo);
        form->addRow("Primary Server:", m_serverPrimary);
        form->addRow("Secondary Server:", m_serverSecondary);
        form->addRow("Tertiary Server:", m_serverTertiary);
        form->addRow("Default Port:", m_portSpin);
        form->addRow(m_mockMode);
        form->addRow(m_agcCheck);

        mainLayout->addLayout(form);

        auto *btnRow = new QHBoxLayout();
        btnRow->addStretch();
        auto *saveBtn = new QPushButton("Save", this);
        auto *cancelBtn = new QPushButton("Cancel", this);
        btnRow->addWidget(saveBtn);
        btnRow->addWidget(cancelBtn);
        mainLayout->addLayout(btnRow);

        connect(saveBtn, &QPushButton::clicked, this, &SetupWindow::onSave);
        connect(cancelBtn, &QPushButton::clicked, this, &SetupWindow::reject);

        loadSettings();
    }

    QString primaryServer() const { return m_serverPrimary->currentText().trimmed(); }
    QString secondaryServer() const { return m_serverSecondary->currentText().trimmed(); }
    QString tertiaryServer() const { return m_serverTertiary->currentText().trimmed(); }
    int defaultPort() const { return m_portSpin->value(); }
    QString defaultDomain() const { return m_domainCombo->currentText().trimmed(); }
    bool mockModeEnabled() const { return m_mockMode->isChecked(); }
    bool agcEnabled() const { return m_agcCheck->isChecked(); }

private slots:
    void onSave() {
        auto norm = [this](const QString &s)->QString {
            QString t = s.trimmed();
            if (t.isEmpty()) return QString();
            if (!t.contains(':')) t = t + ":" + QString::number(m_portSpin->value());
            return t;
        };
        m_settings->setValue("server/primary", norm(primaryServer()));
        m_settings->setValue("server/secondary", norm(secondaryServer()));
        m_settings->setValue("server/tertiary", norm(tertiaryServer()));
        m_settings->setValue("server/port", m_portSpin->value());
        m_settings->setValue("server/defaultDomain", defaultDomain());
        m_settings->setValue("audio/mockMode", mockModeEnabled());
        m_settings->setValue("audio/agc", agcEnabled());
        m_settings->sync();
        accept();
    }

    void loadSettings() {
        QString p = m_settings->value("server/primary", "").toString();
        QString s = m_settings->value("server/secondary", "").toString();
        QString t = m_settings->value("server/tertiary", "").toString();
        int port = m_settings->value("server/port", 5222).toInt();
        QString defDom = m_settings->value("server/defaultDomain", "").toString();
        bool mock = m_settings->value("audio/mockMode", false).toBool();
        bool agc = m_settings->value("audio/agc", true).toBool();

        if (!p.isEmpty()) m_serverPrimary->setCurrentText(p);
        if (!s.isEmpty()) m_serverSecondary->setCurrentText(s);
        if (!t.isEmpty()) m_serverTertiary->setCurrentText(t);
        m_portSpin->setValue(port);
        if (!defDom.isEmpty()) {
            int idx = m_domainCombo->findText(defDom);
            if (idx >= 0) m_domainCombo->setCurrentIndex(idx);
        }
        m_mockMode->setChecked(mock);
        m_agcCheck->setChecked(agc);
    }

private:
    SettingsManager *m_settings;
    QComboBox *m_domainCombo;
    QComboBox *m_serverPrimary;
    QComboBox *m_serverSecondary;
    QComboBox *m_serverTertiary;
    QSpinBox *m_portSpin;
    QCheckBox *m_mockMode;
    QCheckBox *m_agcCheck;
};

// -----------------------------------------------------------------------------
// RegistrationWindow
// -----------------------------------------------------------------------------
class RegistrationWindow : public QDialog {
    Q_OBJECT
public:
    RegistrationWindow(SettingsManager *settings, QWidget *parent = nullptr)
        : QDialog(parent), m_settings(settings)
    {
        setWindowTitle("Register New Account");
        setModal(true);
        auto *layout = new QVBoxLayout(this);
        auto *form = new QFormLayout();

        m_usernameEdit = new QLineEdit(this);
        m_domainCombo = new QComboBox(this);
        const QStringList domains = {
            "01337.io","01337.ru","0day.im","0day.la","0nl1ne.at","4nuts.de","5222.de","07f.de",
            "aegir.tech","agilim.de","anoxinon.me","aszlig.net","bitquell.de","blah.im","boese-ban.de",
            "chat.sum7.eu","chatpointcharly.de","chatterboxtown.us","ch3kr.net","climm.org","coniuncte.de",
            "conversations.im","crab.im","cypherpunks.it","deshalbfrei.org","dismail.de","draugr.de",
            "egbers.info","fnord.im","freifunk.im","fritz-elfert.de","hell.la","hookipa.net",
            "hot-chilli.eu","hot-chilli.net","im.hot-chilli.eu","im.hot-chilli.net","ignite-realtime.org",
            "jab.im","jabb3r.de","jabb3r.org","jabber-br.org","jabber-hosting.de","jabber.de",
            "jabber.hot-chilli.eu","jabber.hot-chilli.net","jabber.tcpreset.net","jabber.today","jabber.uk",
            "jabbers.one","jabberwiki.de","jabbxi.de","jabjab.de","laberzentrale.de","magicbroccoli.de",
            "monocles.de","nixnet.services","pimux.de","rows.im","schwatzi.de","steinzimmer.de",
            "trashserver.net","ybgood.de","yax.im","xmpp.de","xmpp-hosting.de","xmpp.is","zom.im",
            "jabber.calyxinstitute.org","chat.between-us.online","jabber.fischeremail.de",
            "jabber.juze-cr.de","jabber.luks.uni-hannover.de","jabber.strato.de","jabber-germany.de",
            "chat.diginex.eu","jabber.ccc.de","jabber.metal-crew.de","jabber.fritz-elfert.de",
            "jabber.nerdica.net","jabber.windfluechter.org","xmpp.social","ubuntu-jabber.net",
            "verdammung.org","xabber.de","planetjabber.de","jabberforum.de","pad7.de","bangpath.net",
            "nerdculture.de","nerdwind.de","jabber.hot-chilli.im","openim.de","openim.eu","xmpp.online",
            "jabber.lisp.de","jabber.schuetz-net.de","jabber.debin.net","jabber.systemli.org","tchncs.de",
            "wiuwiu.de","bommboo.de","worlio.com","jabber.jitsi.net","jabber.kjs.net","xmpp.tk",
            "xmpp.zone","xmpp.earth","xmpp.eco.br","xmpp.party","xmpp.sh"
        };
        m_domainCombo->addItems(domains);

        m_passwordEdit = new QLineEdit(this);
        m_passwordEdit->setEchoMode(QLineEdit::Password);

        m_serverCombo = new QComboBox(this);
        m_serverCombo->setEditable(true);
        QStringList serverEntries;
        for (const QString &d : domains) {
            serverEntries << QString("%1:5222").arg(d);
            serverEntries << d;
        }
        serverEntries.removeDuplicates();
        m_serverCombo->addItems(serverEntries);

        m_serverEdit = new QLineEdit(this);
        m_serverEdit->setPlaceholderText("Optional: host or host:port");

        form->addRow("Username:", m_usernameEdit);
        form->addRow("Domain:", m_domainCombo);
        form->addRow("Password:", m_passwordEdit);
        form->addRow("Server (choose):", m_serverCombo);
        form->addRow("Server (optional):", m_serverEdit);

        layout->addLayout(form);

        auto *btnLayout = new QHBoxLayout();
        auto *registerBtn = new QPushButton("Register", this);
        auto *cancelBtn = new QPushButton("Cancel", this);
        btnLayout->addStretch();
        btnLayout->addWidget(registerBtn);
        btnLayout->addWidget(cancelBtn);
        layout->addLayout(btnLayout);

        connect(registerBtn, &QPushButton::clicked, this, &RegistrationWindow::onRegisterClicked);
        connect(cancelBtn, &QPushButton::clicked, this, &RegistrationWindow::reject);

        // prefill from settings if available
        QString defDom = m_settings->value("server/defaultDomain", "").toString();
        if (!defDom.isEmpty()) {
            int idx = m_domainCombo->findText(defDom);
            if (idx >= 0) m_domainCombo->setCurrentIndex(idx);
        }
        QString p = m_settings->value("server/primary", "").toString();
        if (!p.isEmpty()) m_serverCombo->setCurrentText(p);
    }

private slots:
    void onRegisterClicked() {
        QString username = m_usernameEdit->text().trimmed();
        QString domain = m_domainCombo->currentText().trimmed();
        QString pw = m_passwordEdit->text();
        QString server = m_serverEdit->text().trimmed();
        if (server.isEmpty()) server = m_serverCombo->currentText().trimmed();
        if (username.isEmpty() || domain.isEmpty() || pw.isEmpty()) {
            QMessageBox::warning(this, "Missing Fields", "Please enter username, domain and password.");
            return;
        }
        if (!server.isEmpty() && !server.contains(':')) server = server + ":5222";
        QString jid = QString("%1@%2").arg(username).arg(domain);
        QMessageBox::information(this, "Registration", QString("Registration requested for %1 on %2").arg(jid, server.isEmpty() ? QString("default:5222") : server));
        accept();
    }

private:
    SettingsManager *m_settings;
    QLineEdit *m_usernameEdit;
    QComboBox *m_domainCombo;
    QLineEdit *m_passwordEdit;
    QComboBox *m_serverCombo;
    QLineEdit *m_serverEdit;
};

// -----------------------------------------------------------------------------
// ChatWindow (per-contact chat)
// -----------------------------------------------------------------------------
class ChatWindow : public QWidget {
    Q_OBJECT
public:
    ChatWindow(const QString &jid, XmppController *controller, Logger *logger, QWidget *parent = nullptr)
        : QWidget(parent), m_jid(jid), m_controller(controller), m_logger(logger)
    {
        auto *layout = new QVBoxLayout(this);
        layout->setContentsMargins(6,6,6,6);
        layout->setSpacing(6);

        auto *title = new QLabel(QString("<b>%1</b>").arg(jid), this);
        title->setTextInteractionFlags(Qt::TextSelectableByMouse);
        layout->addWidget(title);

        m_history = new QTextEdit(this);
        m_history->setReadOnly(true);
        m_history->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        layout->addWidget(m_history, 1);

        auto *h = new QHBoxLayout();
        m_input = new QLineEdit(this);
        m_input->setPlaceholderText("Type a message and press Enter or Send");
        auto *sendBtn = new QPushButton(style()->standardIcon(QStyle::SP_ArrowRight), "Send", this);
        sendBtn->setToolTip("Send message (Ctrl+Enter)");
        h->addWidget(m_input, 1);
        h->addWidget(sendBtn);
        layout->addLayout(h);

        connect(sendBtn, &QPushButton::clicked, this, &ChatWindow::onSendClicked);
        connect(m_input, &QLineEdit::returnPressed, this, &ChatWindow::onSendClicked);
        connect(m_controller, &XmppController::messageReceived, this, &ChatWindow::onMessageReceived);
    }

    void appendMessage(const QString &from, const QString &body) {
        QString line = QString("[%1] <b>%2</b>: %3").arg(nowString(), from, body.toHtmlEscaped());
        m_history->append(line);
    }

private slots:
    void onSendClicked() {
        QString text = m_input->text().trimmed();
        if (text.isEmpty()) return;
        m_controller->sendMessage(m_jid, text);
        appendMessage("Me", text);
        m_input->clear();
    }

    void onMessageReceived(const QString &from, const QString &body) {
        if (!from.startsWith(m_jid)) return;
        appendMessage(from, body);
    }

private:
    QString m_jid;
    XmppController *m_controller;
    Logger *m_logger;
    QTextEdit *m_history;
    QLineEdit *m_input;
};

// -----------------------------------------------------------------------------
// MainWindow - improved layout and usability
// -----------------------------------------------------------------------------
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(QWidget *parent = nullptr)
        : QMainWindow(parent),
          m_logger(new Logger(this)),
          m_audio(new AlsaAudioEngine(this)),
          m_callMgr(new CallManager(m_audio, m_logger, this)),
          m_xmpp(new XmppController(m_logger, this)),
          m_setupWin(nullptr)
    {
        setWindowTitle("Xmpp VoIP Expanded");
        resize(1000, 700);
        setWindowIcon(style()->standardIcon(QStyle::SP_ComputerIcon));

        // Menu and toolbar
        createActions();
        createMenus();
        createToolBar();

        // Central splitter: chat area (right) and optional inspector (right side)
        auto *centralWidget = new QWidget(this);
        auto *centralLayout = new QVBoxLayout(centralWidget);
        centralLayout->setContentsMargins(0,0,0,0);
        centralLayout->setSpacing(0);

        m_splitter = new QSplitter(Qt::Horizontal, this);

        // Left: chat area (stacked chats)
        m_chatStack = new QStackedWidget(this);
        auto *chatContainer = new QWidget(this);
        auto *chatLayout = new QVBoxLayout(chatContainer);
        chatLayout->setContentsMargins(6,6,6,6);
        chatLayout->setSpacing(6);

        // Search bar above contact/chat area
        auto *searchLayout = new QHBoxLayout();
        m_searchEdit = new QLineEdit(this);
        m_searchEdit->setPlaceholderText("Search contacts...");
        m_searchEdit->setClearButtonEnabled(true);
        searchLayout->addWidget(new QLabel("Search:", this));
        searchLayout->addWidget(m_searchEdit, 1);
        chatLayout->addLayout(searchLayout);

        // Chat stack area
        m_chatStack->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        chatLayout->addWidget(m_chatStack, 1);

        // Log area (collapsible via menu)
        m_logView = new QPlainTextEdit(this);
        m_logView->setReadOnly(true);
        m_logView->setMaximumHeight(160);
        chatLayout->addWidget(m_logView);

        m_splitter->addWidget(chatContainer);

        // Right: inspector placeholder (could show contact details)
        m_inspector = new QWidget(this);
        auto *insLayout = new QVBoxLayout(m_inspector);
        insLayout->addWidget(new QLabel("<i>Inspector</i>", this));
        insLayout->addStretch();
        m_splitter->addWidget(m_inspector);
        m_splitter->setStretchFactor(0, 3);
        m_splitter->setStretchFactor(1, 1);

        centralLayout->addWidget(m_splitter);
        setCentralWidget(centralWidget);

        // Dock: contacts (compact, detachable)
        m_contactsDock = new QDockWidget("Contacts", this);
        m_contactsDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
        m_contactsDock->setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable);
        m_contactsWidget = new QWidget(this);
        auto *dockLayout = new QVBoxLayout(m_contactsWidget);
        dockLayout->setContentsMargins(6,6,6,6);
        dockLayout->setSpacing(6);

        m_contactList = new QListWidget(this);
        m_contactList->setIconSize(QSize(28,28));
        m_contactList->setSelectionMode(QAbstractItemView::SingleSelection);
        m_contactList->setUniformItemSizes(true);
        m_contactList->setSpacing(4);
        m_contactList->setMinimumWidth(220);
        m_contactList->setMaximumWidth(320);

        // Quick action buttons under contacts
        auto *btnRow = new QHBoxLayout();
        auto *addBtn = new QPushButton(style()->standardIcon(QStyle::SP_FileDialogNewFolder), "", this);
        addBtn->setToolTip("Add contact");
        auto *removeBtn = new QPushButton(style()->standardIcon(QStyle::SP_TrashIcon), "", this);
        removeBtn->setToolTip("Remove selected contact");
        btnRow->addWidget(addBtn);
        btnRow->addWidget(removeBtn);
        btnRow->addStretch();

        dockLayout->addWidget(m_contactList, 1);
        dockLayout->addLayout(btnRow);
        m_contactsWidget->setLayout(dockLayout);
        m_contactsDock->setWidget(m_contactsWidget);
        addDockWidget(Qt::LeftDockWidgetArea, m_contactsDock);

        // Status bar
        m_status = statusBar();
        m_connLabel = new QLabel("Disconnected", this);
        m_status->addPermanentWidget(m_connLabel);
        m_status->showMessage("Ready");

        // Connections
        connect(m_logger, &Logger::newLog, this, &MainWindow::onNewLog);
        connect(m_connectAction, &QAction::triggered, this, &MainWindow::onConnectClicked);
        connect(m_disconnectAction, &QAction::triggered, this, &MainWindow::onDisconnectClicked);
        connect(addBtn, &QPushButton::clicked, this, &MainWindow::onAddContactClicked);
        connect(removeBtn, &QPushButton::clicked, this, &MainWindow::onRemoveContactClicked);
        connect(m_contactList, &QListWidget::itemDoubleClicked, this, &MainWindow::onContactActivated);
        connect(m_xmpp, &XmppController::rosterUpdated, this, &MainWindow::refreshContacts);
        connect(m_xmpp, &XmppController::messageReceived, this, &MainWindow::onMessageReceived);
        connect(m_searchEdit, &QLineEdit::textChanged, this, &MainWindow::filterContacts);

        // sample roster
        m_xmpp->addRosterItem("alice@example.org");
        m_xmpp->addRosterItem("bob@example.org");
        refreshContacts();

        // keyboard shortcuts
        new QShortcut(QKeySequence("Ctrl+K"), this, SLOT(focusSearch()));
    }

    ~MainWindow() override {
        m_xmpp->disconnectFromServer();
    }

private slots:
    void onNewLog(const QString &line) {
        m_logView->appendPlainText(line);
    }

    void onConnectClicked() {
        if (!m_xmpp->isConnected()) {
            bool ok;
            QString jid = QInputDialog::getText(this, "Connect", "JID:", QLineEdit::Normal, QString(), &ok);
            if (!ok || jid.isEmpty()) return;
            QString pw = QInputDialog::getText(this, "Connect", "Password:", QLineEdit::Password, QString(), &ok);
            if (!ok) return;
            QString host = m_settingsMgr.value("server/primary", "").toString();
            int port = m_settingsMgr.value("server/port", 5222).toInt();
            QString hostOnly;
            int hostPort = port;
            if (!host.isEmpty()) {
                if (host.contains(':')) {
                    QStringList parts = host.split(':');
                    hostOnly = parts.value(0);
                    hostPort = parts.value(1).toInt();
                } else {
                    hostOnly = host;
                }
            }
            m_xmpp->connectToServer(jid, pw, hostOnly, hostPort);
            m_connLabel->setText("Connecting...");
        } else {
            m_xmpp->disconnectFromServer();
            m_connLabel->setText("Disconnecting...");
        }
    }

    void onDisconnectClicked() {
        if (m_xmpp->isConnected()) {
            m_xmpp->disconnectFromServer();
            m_connLabel->setText("Disconnecting...");
        }
    }

    void onAddContactClicked() {
        bool ok;
        QString jid = QInputDialog::getText(this, "Add Contact", "Contact JID:", QLineEdit::Normal, QString(), &ok);
        if (!ok || jid.isEmpty()) return;
        m_xmpp->addRosterItem(jid);
    }

    void onRemoveContactClicked() {
        auto *it = m_contactList->currentItem();
        if (!it) return;
        QString jid = it->text();
        if (QMessageBox::question(this, "Remove Contact", QString("Remove %1 from your roster?").arg(jid)) == QMessageBox::Yes) {
            m_xmpp->removeRosterItem(jid);
        }
    }

    void onContactActivated(QListWidgetItem *item) {
        if (!item) return;
        QString jid = item->text();
        openChatFor(jid);
    }

    void onMessageReceived(const QString &from, const QString &body) {
        QString bare = from.split('/').first();
        openChatFor(bare);
        for (int i = 0; i < m_chatStack->count(); ++i) {
            ChatWindow *cw = qobject_cast<ChatWindow *>(m_chatStack->widget(i));
            if (cw && cw->objectName() == bare) {
                cw->appendMessage(from, body);
                break;
            }
        }
    }

    void refreshContacts() {
        QString filter = m_searchEdit->text().trimmed();
        m_contactList->clear();
        for (const QString &jid : m_xmpp->rosterJids()) {
            if (!filter.isEmpty() && !jid.contains(filter, Qt::CaseInsensitive)) continue;
            QListWidgetItem *it = new QListWidgetItem(jid, m_contactList);
            it->setSizeHint(QSize(220, 28));
            QIcon icon = style()->standardIcon(QStyle::SP_FileIcon);
            QXmppPresence pres = m_xmpp->presenceObject(jid);
            if (pres.type() == QXmppPresence::Available) {
                // use availableStatusType() which returns QXmppPresence::AvailableStatusType
                auto avail = pres.availableStatusType();
                if (avail == QXmppPresence::Away || avail == QXmppPresence::XA) {
                    icon = style()->standardIcon(QStyle::SP_MessageBoxInformation);
                } else {
                    icon = style()->standardIcon(QStyle::SP_DialogApplyButton);
                }
            } else {
                icon = style()->standardIcon(QStyle::SP_MessageBoxWarning);
            }
            it->setIcon(icon);
        }
    }

    void filterContacts(const QString &) { refreshContacts(); }

    void openSetupDialog() {
        if (!m_setupWin) m_setupWin = new SetupWindow(&m_settingsMgr, this);
        if (m_setupWin->exec() == QDialog::Accepted) {
            bool mock = m_settingsMgr.value("audio/mockMode", false).toBool();
            bool agc = m_settingsMgr.value("audio/agc", true).toBool();
            m_callMgr->setMockRemote(mock);
            m_audio->setAgcEnabled(agc);
            refreshContacts();
        }
    }

    void openRegistrationDialog() {
        RegistrationWindow dlg(&m_settingsMgr, this);
        dlg.exec();
    }

    void openChatFor(const QString &jid) {
        for (int i = 0; i < m_chatStack->count(); ++i) {
            ChatWindow *cw = qobject_cast<ChatWindow *>(m_chatStack->widget(i));
            if (cw && cw->objectName() == jid) {
                m_chatStack->setCurrentWidget(cw);
                return;
            }
        }
        ChatWindow *cw = new ChatWindow(jid, m_xmpp, m_logger, this);
        cw->setObjectName(jid);
        m_chatStack->addWidget(cw);
        m_chatStack->setCurrentWidget(cw);
    }

    void focusSearch() { m_searchEdit->setFocus(); m_searchEdit->selectAll(); }

private:
    void createActions() {
        m_connectAction = new QAction(style()->standardIcon(QStyle::SP_DialogYesButton), "Connect", this);
        m_connectAction->setShortcut(QKeySequence("Ctrl+N"));
        m_connectAction->setToolTip("Connect to XMPP server (Ctrl+N)");

        m_disconnectAction = new QAction(style()->standardIcon(QStyle::SP_DialogNoButton), "Disconnect", this);
        m_disconnectAction->setToolTip("Disconnect from server");

        m_settingsAction = new QAction(style()->standardIcon(QStyle::SP_FileDialogDetailedView), "Settings", this);
        m_settingsAction->setToolTip("Open setup (servers, audio)");
        connect(m_settingsAction, &QAction::triggered, this, &MainWindow::openSetupDialog);

        m_registerAction = new QAction(style()->standardIcon(QStyle::SP_FileDialogNewFolder), "Register", this);
        m_registerAction->setToolTip("Register a new account");
        connect(m_registerAction, &QAction::triggered, this, &MainWindow::openRegistrationDialog);

        m_quitAction = new QAction("Quit", this);
        m_quitAction->setShortcut(QKeySequence::Quit);
        connect(m_quitAction, &QAction::triggered, qApp, &QApplication::quit);
    }

    void createMenus() {
        auto *fileMenu = menuBar()->addMenu("&File");
        fileMenu->addAction(m_connectAction);
        fileMenu->addAction(m_disconnectAction);
        fileMenu->addSeparator();
        fileMenu->addAction(m_registerAction);
        fileMenu->addAction(m_settingsAction);
        fileMenu->addSeparator();
        fileMenu->addAction(m_quitAction);
    }

    void createToolBar() {
        auto *tb = addToolBar("Main");
        tb->addAction(m_connectAction);
        tb->addAction(m_disconnectAction);
        tb->addSeparator();
        tb->addAction(m_registerAction);
        tb->addAction(m_settingsAction);
    }

    // members
    Logger *m_logger;
    AlsaAudioEngine *m_audio;
    CallManager *m_callMgr;
    XmppController *m_xmpp;
    SettingsManager m_settingsMgr;

    // UI
    QSplitter *m_splitter;
    QStackedWidget *m_chatStack;
    QPlainTextEdit *m_logView;
    QWidget *m_inspector;
    QDockWidget *m_contactsDock;
    QWidget *m_contactsWidget;
    QListWidget *m_contactList;
    QLineEdit *m_searchEdit;
    QStatusBar *m_status;
    QLabel *m_connLabel;

    // actions
    QAction *m_connectAction = nullptr;
    QAction *m_disconnectAction = nullptr;
    QAction *m_settingsAction = nullptr;
    QAction *m_registerAction = nullptr;
    QAction *m_quitAction = nullptr;

    // dialogs
    SetupWindow *m_setupWin;
};

// -----------------------------------------------------------------------------
// main
// -----------------------------------------------------------------------------
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("XmppVoipExpanded");
    QApplication::setOrganizationName("ExampleOrg");

    // Register metatype for queued signal/slot usage (safe practice)
    qRegisterMetaType<QByteArray>("QByteArray");

    MainWindow w;
    w.show();

    return app.exec();
}

#include "main.moc"

