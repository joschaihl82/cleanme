// main.cpp
// Fixed version: Qt6 + QXmpp + ALSA prototype (G.711 µ-law) with Mixer and AGC.
// Fixes applied for: RtpPacket header byte assignment, std::min type mismatches, QXmppMessage construction.
//
// Build requirements: Qt6 (Core, Widgets, Network), QXmpp, ALSA dev libs.

#include <QApplication>
#include <QMainWindow>
#include <QDialog>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLineEdit>
#include <QLabel>
#include <QTextEdit>
#include <QTimer>
#include <QComboBox>
#include <QCheckBox>
#include <QSettings>
#include <QJsonDocument>
#include <QJsonObject>
#include <QHostAddress>
#include <QUdpSocket>
#include <QRandomGenerator>
#include <QDebug>
#include <QMutex>
#include <QThread>
#include <QScrollBar>
#include <cmath>
#include <atomic>
#include <deque>
#include <algorithm>

#include <alsa/asoundlib.h>

#include <QXmppClient.h>
#include <QXmppConfiguration.h>
#include <QXmppMessage.h>

// --------------------------- G.711 µ-law helpers ---------------------------
static unsigned char linear2ulaw(int pcm_val) {
    const int BIAS = 0x84;
    int mask;
    int seg;
    unsigned char uval;
    if (pcm_val < 0) { pcm_val = BIAS - pcm_val; mask = 0x7F; }
    else { pcm_val += BIAS; mask = 0xFF; }
    if (pcm_val > 32635) pcm_val = 32635;
    seg = 0;
    for (int value = pcm_val >> 7; value; value >>= 1) seg++;
    uval = (seg << 4) | ((pcm_val >> (seg + 3)) & 0x0F);
    return uval ^ mask;
}
static int ulaw2linear(unsigned char u_val) {
    u_val = ~u_val;
    int t = ((u_val & 0x0F) << 3) + 0x84;
    t <<= ((unsigned)u_val & 0x70) >> 4;
    return (u_val & 0x80) ? (0x84 - t) : (t - 0x84);
}

// --------------------------- RTP packet (minimal) ---------------------------
struct RtpPacket {
    quint16 seq;
    quint32 ts;
    quint32 ssrc;
    QByteArray payload;
    QByteArray toBytes(uint8_t payloadType=0, bool marker=false) const {
        QByteArray b;
        b.resize(12 + payload.size());
        // Use unsigned char pointer to avoid signed char overflow warnings
        unsigned char* ptr = reinterpret_cast<unsigned char*>(b.data());
        ptr[0] = 0x80u;
        ptr[1] = static_cast<unsigned char>((marker?0x80u:0x00u) | (payloadType & 0x7Fu));
        ptr[2] = static_cast<unsigned char>((seq >> 8) & 0xFF);
        ptr[3] = static_cast<unsigned char>(seq & 0xFF);
        ptr[4] = static_cast<unsigned char>((ts >> 24) & 0xFF);
        ptr[5] = static_cast<unsigned char>((ts >> 16) & 0xFF);
        ptr[6] = static_cast<unsigned char>((ts >> 8) & 0xFF);
        ptr[7] = static_cast<unsigned char>(ts & 0xFF);
        ptr[8] = static_cast<unsigned char>((ssrc >> 24) & 0xFF);
        ptr[9] = static_cast<unsigned char>((ssrc >> 16) & 0xFF);
        ptr[10] = static_cast<unsigned char>((ssrc >> 8) & 0xFF);
        ptr[11] = static_cast<unsigned char>(ssrc & 0xFF);
        // copy payload bytes
        if (!payload.isEmpty()) {
            memcpy(b.data() + 12, payload.constData(), static_cast<size_t>(payload.size()));
        }
        return b;
    }
};

// --------------------------- AlsaAudio (single playback/capture manager) ---------------------------
class AlsaAudio : public QObject {
    Q_OBJECT
public:
    AlsaAudio(QObject* parent = nullptr) : QObject(parent) {}
    ~AlsaAudio() { closeAll(); }

    bool open() {
        QMutexLocker locker(&m_mutex);
        if (cap && play) return true;
        int err;
        if (!cap) {
            if ((err = snd_pcm_open(&cap, "default", SND_PCM_STREAM_CAPTURE, 0)) < 0) {
                qWarning() << "ALSA capture open failed:" << snd_strerror(err);
                cap = nullptr;
                return false;
            }
            snd_pcm_set_params(cap, SND_PCM_FORMAT_S16_LE, SND_PCM_ACCESS_RW_INTERLEAVED, 1, 8000, 1, 500000);
        }
        if (!play) {
            if ((err = snd_pcm_open(&play, "default", SND_PCM_STREAM_PLAYBACK, 0)) < 0) {
                qWarning() << "ALSA playback open failed:" << snd_strerror(err);
                if (cap) { snd_pcm_close(cap); cap = nullptr; }
                play = nullptr;
                return false;
            }
            snd_pcm_set_params(play, SND_PCM_FORMAT_S16_LE, SND_PCM_ACCESS_RW_INTERLEAVED, 1, 8000, 1, 500000);
        }
        return true;
    }

    int readSamples(char* buf, int frames) {
        QMutexLocker locker(&m_mutex);
        if (!cap) return -1;
        int r = snd_pcm_readi(cap, buf, frames);
        if (r == -EPIPE) { snd_pcm_prepare(cap); return 0; }
        return r;
    }

    int writeSamples(const char* buf, int frames) {
        QMutexLocker locker(&m_mutex);
        if (!play) return -1;
        int r = snd_pcm_writei(play, buf, frames);
        if (r == -EPIPE) { snd_pcm_prepare(play); return 0; }
        return r;
    }

    bool playBuffer(const int16_t* samples, int frames) {
        QMutexLocker locker(&m_mutex);
        if (!play) {
            int err;
            if ((err = snd_pcm_open(&play, "default", SND_PCM_STREAM_PLAYBACK, 0)) < 0) {
                qWarning() << "ALSA playback open failed for playBuffer:" << snd_strerror(err);
                play = nullptr;
                return false;
            }
            snd_pcm_set_params(play, SND_PCM_FORMAT_S16_LE, SND_PCM_ACCESS_RW_INTERLEAVED, 1, 8000, 1, 500000);
        }
        int written = 0;
        while (written < frames) {
            int r = snd_pcm_writei(play, samples + written, frames - written);
            if (r == -EPIPE) { snd_pcm_prepare(play); continue; }
            if (r < 0) { qWarning() << "ALSA write error in playBuffer:" << snd_strerror(r); return false; }
            written += r;
        }
        return true;
    }

    void closeAll() {
        QMutexLocker locker(&m_mutex);
        if (cap) { snd_pcm_close(cap); cap = nullptr; }
        if (play) { snd_pcm_drain(play); snd_pcm_close(play); play = nullptr; }
    }

private:
    snd_pcm_t *cap = nullptr;
    snd_pcm_t *play = nullptr;
    QMutex m_mutex;
};

// --------------------------- Mixer + AGC ---------------------------
class AudioMixer : public QObject {
    Q_OBJECT
public:
    AudioMixer(AlsaAudio* audio, int frameSizeFrames = 160, QObject* parent = nullptr)
        : QObject(parent), m_audio(audio), m_frameFrames(frameSizeFrames)
    {
        m_toneBuffer.resize(m_frameFrames);
        m_remoteBuffer.resize(m_frameFrames);
        m_localBuffer.resize(m_frameFrames);
        m_timer = new QTimer(this);
        connect(m_timer, &QTimer::timeout, this, &AudioMixer::mixTick);
        m_timer->start(20);
        m_targetRms = 3000.0;
        m_agcSmooth = 0.1;
        m_maxGain = 10.0;
        m_minGain = 0.1;
        m_currentGain = 1.0;
    }

    ~AudioMixer() { stop(); }

    void stop() {
        if (m_timer) {
            m_timer->stop();
            delete m_timer;
            m_timer = nullptr;
        }
    }

    void pushRemoteFrame(const QByteArray& pcm16le) {
        QMutexLocker locker(&m_mutex);
        int availableFrames = static_cast<int>(pcm16le.size() / 2);
        int frames = std::min(m_frameFrames, availableFrames);
        const int16_t* src = reinterpret_cast<const int16_t*>(pcm16le.constData());
        for (int i = 0; i < frames; ++i) m_remoteBuffer[i] = src[i];
        if (frames < m_frameFrames) for (int i = frames; i < m_frameFrames; ++i) m_remoteBuffer[i] = 0;
        m_haveRemote = true;
    }

    void pushToneFrame(const int16_t* toneFrame) {
        QMutexLocker locker(&m_mutex);
        for (int i = 0; i < m_frameFrames; ++i) m_toneBuffer[i] = toneFrame[i];
        m_haveTone = true;
    }

    void pushLocalMonitorFrame(const QByteArray& pcm16le) {
        QMutexLocker locker(&m_mutex);
        int availableFrames = static_cast<int>(pcm16le.size() / 2);
        int frames = std::min(m_frameFrames, availableFrames);
        const int16_t* src = reinterpret_cast<const int16_t*>(pcm16le.constData());
        for (int i = 0; i < frames; ++i) m_localBuffer[i] = src[i];
        if (frames < m_frameFrames) for (int i = frames; i < m_frameFrames; ++i) m_localBuffer[i] = 0;
        m_haveLocal = true;
    }

    void setTargetRms(double target) { m_targetRms = target; }
    void setAgcSmooth(double s) { m_agcSmooth = s; }
    void setGainLimits(double minG, double maxG) { m_minGain = minG; m_maxGain = maxG; }

private slots:
    void mixTick() {
        QVector<int32_t> mix(m_frameFrames);
        {
            QMutexLocker locker(&m_mutex);
            if (m_haveRemote) for (int i = 0; i < m_frameFrames; ++i) mix[i] += m_remoteBuffer[i];
            if (m_haveTone) for (int i = 0; i < m_frameFrames; ++i) mix[i] += m_toneBuffer[i];
            if (m_haveLocal) for (int i = 0; i < m_frameFrames; ++i) mix[i] += m_localBuffer[i];
            m_haveRemote = m_haveTone = m_haveLocal = false;
        }

        double sumSq = 0.0;
        for (int i = 0; i < m_frameFrames; ++i) {
            double v = double(mix[i]);
            sumSq += v * v;
        }
        double rms = sqrt(sumSq / m_frameFrames);
        double desiredGain = 1.0;
        if (rms > 1e-6) desiredGain = m_targetRms / rms;
        desiredGain = std::clamp(desiredGain, m_minGain, m_maxGain);
        m_currentGain = m_currentGain * (1.0 - m_agcSmooth) + desiredGain * m_agcSmooth;

        static QVector<int16_t> outBuf;
        outBuf.resize(m_frameFrames);
        for (int i = 0; i < m_frameFrames; ++i) {
            double v = double(mix[i]) * m_currentGain;
            if (v > 32767.0) v = 32767.0;
            if (v < -32768.0) v = -32768.0;
            outBuf[i] = static_cast<int16_t>(v);
        }

        if (m_audio) m_audio->playBuffer(outBuf.constData(), m_frameFrames);
    }

private:
    AlsaAudio* m_audio = nullptr;
    int m_frameFrames;
    QTimer* m_timer = nullptr;
    QVector<int16_t> m_toneBuffer;
    QVector<int16_t> m_remoteBuffer;
    QVector<int16_t> m_localBuffer;
    bool m_haveRemote = false;
    bool m_haveTone = false;
    bool m_haveLocal = false;
    QMutex m_mutex;

    double m_targetRms;
    double m_agcSmooth;
    double m_maxGain;
    double m_minGain;
    double m_currentGain;
};

// --------------------------- TonePlayer (generates tones and pushes frames to Mixer) ---------------------------
class TonePlayer : public QObject {
    Q_OBJECT
public:
    TonePlayer(AudioMixer* mixer, int frameFrames = 160, QObject* parent = nullptr)
        : QObject(parent), m_mixer(mixer), m_frameFrames(frameFrames)
    {}

    ~TonePlayer() { stop(); }

    bool playTonePattern(const QVector<double>& freqs, int toneMs, int silenceMs, bool loop = true, double amplitude = 0.6) {
        stop();
        m_running = true;
        m_thread = QThread::create([=]() { toneThread(freqs, toneMs, silenceMs, amplitude, loop); });
        m_thread->start();
        return true;
    }

    void stop() {
        m_running = false;
        if (m_thread) {
            m_thread->quit();
            m_thread->wait();
            delete m_thread;
            m_thread = nullptr;
        }
    }

private:
    AudioMixer* m_mixer = nullptr;
    int m_frameFrames;
    QThread* m_thread = nullptr;
    std::atomic<bool> m_running{false};

    void toneThread(QVector<double> freqs, int toneMs, int silenceMs, double amplitude, bool loop) {
        const int sampleRate = 8000;
        const int toneFrames = std::max(1, (toneMs * sampleRate) / 1000);
        const int silenceFrames = std::max(0, (silenceMs * sampleRate) / 1000);

        QVector<int16_t> toneBuf(toneFrames);
        QVector<int16_t> frameBuf(m_frameFrames);

        for (int i = 0; i < toneFrames; ++i) {
            double t = double(i) / sampleRate;
            double sample = 0.0;
            for (double f : freqs) sample += sin(2.0 * M_PI * f * t);
            sample /= freqs.size();
            sample *= amplitude * 32767.0;
            sample = std::clamp(sample, -32768.0, 32767.0);
            toneBuf[i] = static_cast<int16_t>(sample);
        }

        do {
            if (!m_running) break;
            int pos = 0;
            while (pos < toneFrames && m_running) {
                int take = std::min(m_frameFrames, toneFrames - pos);
                for (int i = 0; i < take; ++i) frameBuf[i] = toneBuf[pos + i];
                if (take < m_frameFrames) for (int i = take; i < m_frameFrames; ++i) frameBuf[i] = 0;
                if (m_mixer) m_mixer->pushToneFrame(frameBuf.constData());
                QThread::msleep((m_frameFrames * 1000) / sampleRate);
                pos += take;
            }
            if (!m_running) break;
            int silenceLeft = silenceFrames;
            while (silenceLeft > 0 && m_running) {
                int take = std::min(m_frameFrames, silenceLeft);
                for (int i = 0; i < take; ++i) frameBuf[i] = 0;
                if (take < m_frameFrames) for (int i = take; i < m_frameFrames; ++i) frameBuf[i] = 0;
                if (m_mixer) m_mixer->pushToneFrame(frameBuf.constData());
                QThread::msleep((m_frameFrames * 1000) / sampleRate);
                silenceLeft -= take;
            }
        } while (loop && m_running);
    }
};

// --------------------------- RTP session (UDP) ---------------------------
class RtpSession : public QObject {
    Q_OBJECT
public:
    QUdpSocket sock;
    QHostAddress remoteAddr;
    quint16 remotePort = 0;
    quint16 seq = 0;
    quint32 ts = 0;
    quint32 ssrc = QRandomGenerator::global()->generate();
    RtpSession(QObject* p=nullptr):QObject(p) {
        //sock.bind(QHostAddress::AnyIPv4, 0);
        connect(&sock, &QUdpSocket::readyRead, this, &RtpSession::onRead);
    }
    quint16 localPort() const { return sock.localPort(); }
    void setRemote(const QHostAddress &addr, quint16 port){ remoteAddr=addr; remotePort=port; }
    void sendPayload(const QByteArray &pcm16le) {
        if (!remotePort) return;
        QByteArray payload; payload.resize(pcm16le.size()/2);
        const int16_t* samples = reinterpret_cast<const int16_t*>(pcm16le.constData());
        int n = pcm16le.size()/2;
        for (int i=0;i<n;i++) payload[i] = static_cast<char>(linear2ulaw(samples[i]));
        RtpPacket p; p.seq = seq++; p.ts = ts; p.ssrc = ssrc; p.payload = payload;
        ts += payload.size();
        sock.writeDatagram(p.toBytes(0), remoteAddr, remotePort);
    }
signals:
    void receivedPcm(const QByteArray &pcm16le);
private slots:
    void onRead() {
        while (sock.hasPendingDatagrams()) {
            QByteArray dat; dat.resize(sock.pendingDatagramSize());
            QHostAddress from; quint16 port;
            sock.readDatagram(dat.data(), dat.size(), &from, &port);
            if (dat.size() <= 12) continue;
            QByteArray payload = dat.mid(12);
            QByteArray pcm; pcm.resize(payload.size()*2);
            int16_t* out = reinterpret_cast<int16_t*>(pcm.data());
            for (int i=0;i<payload.size();++i) out[i] = static_cast<int16_t>(ulaw2linear(static_cast<unsigned char>(payload[i])));
            emit receivedPcm(pcm);
        }
    }
};

// --------------------------- LoginWindow (improved UX) ---------------------------
class LoginWindow : public QDialog {
    Q_OBJECT
public:
    explicit LoginWindow(QWidget *parent = nullptr) : QDialog(parent) {
        setWindowTitle("Sign in");
        auto *layout = new QVBoxLayout(this);

        layout->addWidget(new QLabel("Username or full JID (user or user@domain)"));
        userEdit = new QLineEdit;
        layout->addWidget(userEdit);

        layout->addWidget(new QLabel("Domain (optional if you entered full JID)"));
        domainCombo = new QComboBox;
        domainCombo->setEditable(true);
        domainCombo->addItems(QStringList{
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
        });
        layout->addWidget(domainCombo);

        layout->addWidget(new QLabel("Password"));
        passEdit = new QLineEdit;
        passEdit->setEchoMode(QLineEdit::Password);
        layout->addWidget(passEdit);

        saveCheck = new QCheckBox("Save account (password not stored in this demo)");
        layout->addWidget(saveCheck);

        statusLabel = new QLabel;
        statusLabel->setStyleSheet("color: red;");
        layout->addWidget(statusLabel);

        auto *btnLayout = new QHBoxLayout;
        auto *loginBtn = new QPushButton("Sign in");
        auto *cancelBtn = new QPushButton("Cancel");
        btnLayout->addWidget(loginBtn);
        btnLayout->addWidget(cancelBtn);
        layout->addLayout(btnLayout);

        connect(loginBtn, &QPushButton::clicked, this, &LoginWindow::onLogin);
        connect(cancelBtn, &QPushButton::clicked, this, &LoginWindow::reject);

        setModal(true);
        setFixedSize(520, 260);
        loadSettings();
    }

signals:
    void loginRequested(const QString &jid, const QString &password);

private slots:
    void onLogin() {
        QString user = userEdit->text().trimmed();
        QString domain = domainCombo->currentText().trimmed();
        if (user.isEmpty()) {
            statusLabel->setText("Please enter a username or full JID.");
            return;
        }
        QString jid;
        if (user.contains('@')) jid = user;
        else {
            if (domain.isEmpty()) {
                statusLabel->setText("Please select or enter a domain.");
                return;
            }
            jid = user + "@" + domain;
        }
        statusLabel->clear();
        if (saveCheck->isChecked()) saveSettings(jid, domain, user);
        else clearSavedSettings();
        emit loginRequested(jid, passEdit->text());
        accept();
    }

private:
    QLineEdit *userEdit;
    QComboBox *domainCombo;
    QLineEdit *passEdit;
    QCheckBox *saveCheck;
    QLabel *statusLabel;

    void saveSettings(const QString &jid, const QString &domain, const QString &user) {
        QSettings s("ExampleOrg", "MessengerDemo");
        s.setValue("saved/jid", jid);
        s.setValue("saved/domain", domain);
        s.setValue("saved/user", user);
        s.setValue("saved/saveEnabled", true);
        qDebug() << "Saved account for" << jid;
    }
    void clearSavedSettings() {
        QSettings s("ExampleOrg", "MessengerDemo");
        s.remove("saved/jid");
        s.remove("saved/domain");
        s.remove("saved/user");
        s.setValue("saved/saveEnabled", false);
        qDebug() << "Cleared saved account";
    }
    void loadSettings() {
        QSettings s("ExampleOrg", "MessengerDemo");
        bool enabled = s.value("saved/saveEnabled", false).toBool();
        if (!enabled) return;
        QString jid = s.value("saved/jid").toString();
        QString domain = s.value("saved/domain").toString();
        QString user = s.value("saved/user").toString();
        if (!user.isEmpty()) userEdit->setText(user);
        if (!domain.isEmpty()) {
            int idx = domainCombo->findText(domain);
            if (idx >= 0) domainCombo->setCurrentIndex(idx);
            else domainCombo->addItem(domain);
        }
        saveCheck->setChecked(true);
    }
};

// --------------------------- Conversation UI (auto-scroll, safer parsing) ---------------------------
class ConversationWindow : public QWidget {
    Q_OBJECT
public:
    ConversationWindow(QXmppClient* client, QWidget* p=nullptr):QWidget(p), xmpp(client) {
        auto *l = new QVBoxLayout(this);
        history = new QTextEdit; history->setReadOnly(true);
        l->addWidget(history);
        auto *h = new QHBoxLayout;
        input = new QLineEdit; h->addWidget(input);
        auto *send = new QPushButton("Send"); h->addWidget(send);
        l->addLayout(h);
        connect(send,&QPushButton::clicked,this,&ConversationWindow::onSend);
        connect(xmpp, &QXmppClient::messageReceived, this, &ConversationWindow::onXmppMessage);
    }
public slots:
    void onSend() {
        QString txt = input->text(); if (txt.isEmpty()) return;
        history->append(QString("<b>You:</b> %1").arg(txt.toHtmlEscaped()));
        QString peer = peerJid.isEmpty() ? QStringLiteral("peer@127.0.0.1") : peerJid;
        QXmppMessage msg;
        msg.setType(QXmppMessage::Chat);
        msg.setTo(peer);
        msg.setBody(txt);
        xmpp->sendPacket(msg);
        input->clear();
        QScrollBar *sb = history->verticalScrollBar();
        sb->setValue(sb->maximum());
    }
    void onXmppMessage(const QXmppMessage &msg) {
        if (msg.body().isEmpty()) return;
        QJsonParseError err;
        QJsonDocument doc = QJsonDocument::fromJson(msg.body().toUtf8(), &err);
        if (err.error == QJsonParseError::NoError && doc.isObject()) {
            QJsonObject o = doc.object();
            QString t = o.value("type").toString();
            if (t == "call-offer") {
                QString from = msg.from();
                int port = o.value("port").toInt();
                emit incomingCallOffer(from, port);
                return;
            } else if (t == "call-answer") {
                QString from = msg.from();
                int port = o.value("port").toInt();
                emit incomingCallAnswer(from, port);
                return;
            }
        }
        history->append(QString("<b>%1:</b> %2").arg(msg.from().toHtmlEscaped(), msg.body().toHtmlEscaped()));
        QScrollBar *sb = history->verticalScrollBar();
        sb->setValue(sb->maximum());
    }
    void setPeer(const QString &jid) { peerJid = jid; }
signals:
    void incomingCallOffer(const QString &from, int port);
    void incomingCallAnswer(const QString &from, int port);
private:
    QTextEdit *history;
    QLineEdit *input;
    QXmppClient* xmpp;
    QString peerJid;
};

// --------------------------- Call UI + logic (uses Mixer and TonePlayer) ---------------------------
class CallWindow : public QWidget {
    Q_OBJECT
public:
    CallWindow(QXmppClient* client, RtpSession* rtp, AlsaAudio* audio, AudioMixer* mixer, TonePlayer* tones, QWidget* p=nullptr)
        : QWidget(p), xmpp(client), rtp(rtp), audio(audio), mixer(mixer), tonePlayer(tones)
    {
        auto *l = new QVBoxLayout(this);
        l->addWidget(new QLabel("Call (G.711 µ-law over RTP)"));
        auto *h = new QHBoxLayout;
        startBtn = new QPushButton("Start Call");
        endBtn = new QPushButton("End Call");
        endBtn->setEnabled(false);
        h->addWidget(startBtn); h->addWidget(endBtn);
        l->addLayout(h);

        auto *simLayout = new QHBoxLayout;
        auto *btnRingback = new QPushButton("Ringback");
        auto *btnRingtone = new QPushButton("Ringtone");
        auto *btnBusy = new QPushButton("Busy");
        auto *btnNotAvail = new QPushButton("NotAvail");
        auto *btnStopTone = new QPushButton("StopTone");
        simLayout->addWidget(btnRingback);
        simLayout->addWidget(btnRingtone);
        simLayout->addWidget(btnBusy);
        simLayout->addWidget(btnNotAvail);
        simLayout->addWidget(btnStopTone);
        l->addLayout(simLayout);

        connect(startBtn, &QPushButton::clicked, this, &CallWindow::startCallInitiate);
        connect(endBtn, &QPushButton::clicked, this, &CallWindow::endCall);
        connect(rtp, &RtpSession::receivedPcm, this, &CallWindow::onRemotePcm);

        connect(btnRingback, &QPushButton::clicked, this, &CallWindow::playRingback);
        connect(btnRingtone, &QPushButton::clicked, this, &CallWindow::playRingtone);
        connect(btnBusy, &QPushButton::clicked, this, &CallWindow::playBusyTone);
        connect(btnNotAvail, &QPushButton::clicked, this, &CallWindow::playNotAvailableTone);
        connect(btnStopTone, &QPushButton::clicked, this, &CallWindow::stopTone);
    }

    void setPeerJid(const QString &jid) { peerJid = jid; startBtn->setEnabled(!peerJid.isEmpty()); }

public slots:
    void startCallInitiate() {
        if (peerJid.isEmpty()) {
            qWarning() << "No peer selected";
            return;
        }
        if (!audio->open()) { qWarning() << "ALSA open failed"; return; }
        quint16 localPort = rtp->localPort();
        QJsonObject offer;
        offer["type"] = "call-offer";
        offer["port"] = static_cast<int>(localPort);
        QJsonDocument doc(offer);
        QXmppMessage msg;
        msg.setType(QXmppMessage::Chat);
        msg.setTo(peerJid);
        msg.setBody(QString::fromUtf8(doc.toJson(QJsonDocument::Compact)));
        xmpp->sendPacket(msg);
        startBtn->setEnabled(false);
        endBtn->setEnabled(true);
        playRingback();
        startAudioLoop();
    }

    void onRemoteAnswered(const QString &from, int port) {
        Q_UNUSED(from);
        rtp->setRemote(QHostAddress::LocalHost, static_cast<quint16>(port));
        qDebug() << "Remote answered, set remote to" << rtp->remoteAddr.toString() << ":" << rtp->remotePort;
        stopTone();
    }

    void onIncomingOffer(const QString &from, int port) {
        Q_UNUSED(from);
        rtp->setRemote(QHostAddress::LocalHost, static_cast<quint16>(port));
        QJsonObject answer;
        answer["type"] = "call-answer";
        answer["port"] = static_cast<int>(rtp->localPort());
        QJsonDocument doc(answer);
        QXmppMessage msg;
        msg.setType(QXmppMessage::Chat);
        msg.setTo(from);
        msg.setBody(QString::fromUtf8(doc.toJson(QJsonDocument::Compact)));
        xmpp->sendPacket(msg);
        startBtn->setEnabled(false);
        endBtn->setEnabled(true);
        playRingtone();
        startAudioLoop();
    }

    void startAudioLoop() {
        if (running) return;
        running = true;
        captureTimer = new QTimer(this);
        connect(captureTimer, &QTimer::timeout, this, &CallWindow::captureTick);
        captureTimer->start(20);
    }

    void captureTick() {
        if (!running) return;
        char buf[320];
        int frames = 160;
        int r = audio->readSamples(buf, frames);
        if (r > 0) {
            QByteArray pcm(buf, r*2);
            rtp->sendPayload(pcm);
        }
    }

    void onRemotePcm(const QByteArray &pcm) {
        mixer->pushRemoteFrame(pcm);
    }

    void endCall() {
        running = false;
        if (captureTimer) { captureTimer->stop(); captureTimer->deleteLater(); captureTimer=nullptr; }
        audio->closeAll();
        startBtn->setEnabled(!peerJid.isEmpty());
        endBtn->setEnabled(false);
        stopTone();
    }

    void playRingback() { tonePlayer->playTonePattern({440.0}, 1000, 0, true, 0.4); }
    void playRingtone() { tonePlayer->playTonePattern({440.0}, 1000, 2000, true, 0.6); }
    void playBusyTone() { tonePlayer->playTonePattern({480.0, 620.0}, 500, 500, true, 0.45); }
    void playNotAvailableTone() { tonePlayer->playTonePattern({400.0, 450.0}, 300, 300, true, 0.45); }
    void stopTone() { tonePlayer->stop(); }

private:
    QXmppClient* xmpp;
    RtpSession* rtp;
    AlsaAudio* audio;
    AudioMixer* mixer;
    TonePlayer* tonePlayer;
    QString peerJid;
    QPushButton *startBtn;
    QPushButton *endBtn;
    QTimer *captureTimer = nullptr;
    bool running = false;
};

// --------------------------- Main application ---------------------------
int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("MessengerDemo");

    LoginWindow login;
    QString jid, password;
    QObject::connect(&login, &LoginWindow::loginRequested, [&](const QString &j, const QString &p){
        jid = j; password = p;
        qDebug() << "Login requested for" << jid;
    });
    if (login.exec() != QDialog::Accepted) return 0;

    QXmppClient xmpp;
    QXmppConfiguration cfg;
    cfg.setJid(jid);
    cfg.setPassword(password);
    xmpp.connectToServer(cfg);

    QObject::connect(&xmpp, &QXmppClient::connected, [](){ qDebug() << "XMPP connected"; });
    QObject::connect(&xmpp, &QXmppClient::disconnected, [](){ qDebug() << "XMPP disconnected"; });
    QObject::connect(&xmpp, &QXmppClient::error, [](QXmppClient::Error e){ qWarning() << "XMPP error" << e; });

    RtpSession rtp;
    AlsaAudio audio;
    AudioMixer mixer(&audio, 160);
    TonePlayer tonePlayer(&mixer, 160);

    mixer.setTargetRms(3000.0);
    mixer.setAgcSmooth(0.12);
    mixer.setGainLimits(0.2, 6.0);

    QMainWindow mainw;
    QWidget *central = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(central);

    ConversationWindow conv(&xmpp);
    CallWindow call(&xmpp, &rtp, &audio, &mixer, &tonePlayer);

    QString demoPeer = QStringLiteral("peer@127.0.0.1");
    conv.setPeer(demoPeer);
    call.setPeerJid(demoPeer);

    layout->addWidget(&conv);
    layout->addWidget(&call);
    mainw.setCentralWidget(central);
    mainw.resize(900, 700);
    mainw.show();

    QObject::connect(&conv, &ConversationWindow::incomingCallOffer, &call, [&](const QString &from, int port){
        qDebug() << "Incoming offer from" << from << "port" << port;
        call.onIncomingOffer(from, port);
    });
    QObject::connect(&conv, &ConversationWindow::incomingCallAnswer, &call, [&](const QString &from, int port){
        qDebug() << "Incoming answer from" << from << "port" << port;
        call.onRemoteAnswered(from, port);
    });

    QObject::connect(&rtp, &RtpSession::receivedPcm, [&](const QByteArray &pcm){
        mixer.pushRemoteFrame(pcm);
    });

    QObject::connect(&xmpp, &QXmppClient::connected, [&xmpp](){
        QXmppMessage presenceMsg;
        presenceMsg.setType(QXmppMessage::Chat);
        presenceMsg.setTo(QStringLiteral("peer@127.0.0.1"));
        presenceMsg.setBody(QStringLiteral("Hello from demo client"));
        xmpp.sendPacket(presenceMsg);
    });

    QObject::connect(&app, &QCoreApplication::aboutToQuit, [&](){
        tonePlayer.stop();
        mixer.stop();
        audio.closeAll();
    });

    return app.exec();
}

#include "main.moc"

