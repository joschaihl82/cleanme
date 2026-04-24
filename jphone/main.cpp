// jphone.cpp
// Single-file Qt5 application: UI + SIP module + ALSA worker + VoIP mock
// Build: moc jphone.cpp -o moc_jphone.cpp
//        g++ jphone.cpp moc_jphone.cpp -o jphone `pkg-config --cflags --libs Qt5Widgets Qt5Network` -lasound -std=c++17
//
// Note: If you use CMake or qmake, let them run moc automatically.

#include <QtWidgets/QApplication>
#include <QtWidgets/QMainWindow>
#include <QtWidgets/QWidget>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QLabel>
#include <QtWidgets/QBoxLayout>
#include <QtCore/QString>
#include <QtCore/QTimer>
#include <QtCore/QThread>
#include <QtCore/QDebug>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QMessageBox>
#include <QtCore/QCoreApplication>
#include <QtWidgets/QPlainTextEdit>
#include <QtWidgets/QSlider>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QFormLayout>
#include <QtCore/QMutex>
#include <QtCore/QAtomicInt>
#include <QtCore/QDateTime>
#include <QtWidgets/QSystemTrayIcon>
#include <QtWidgets/QMenu>
#include <QtWidgets/QAction>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QDialog>
#include <QtGui/QIcon>
#include <QtWidgets/QStyle>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QTextEdit>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkRequest>
#include <QtNetwork/QNetworkReply>
#include <QtNetwork/QNetworkDatagram>
#include <QtCore/QUrl>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonObject>
#include <QtNetwork/QHostAddress>
#include <QtNetwork/QUdpSocket>
#include <QtNetwork/QTcpServer>
#include <QtNetwork/QTcpSocket>
#include <QtCore/QRandomGenerator>
#include <QtCore/QMutexLocker>
#include <QtCore/QMap>
#include <QtCore/QTimer>
#include <QtWidgets/QInputDialog>

#include <alsa/asoundlib.h>

#include <iostream>
#include <fstream>
#include <vector>
#include <cstring>
#include <cstdint>
#include <memory>
#include <cmath>

// -------------------- constants and WAV helper --------------------

namespace constants {
    const unsigned int sampleRate = 8000;      // standard telephone quality
    const unsigned int channels = 1;           // mono
    const unsigned int bufferSize = 4096;      // bytes per buffer chunk
    const snd_pcm_format_t format = SND_PCM_FORMAT_S16_LE; // 16-bit little-endian signed
}

struct WavHeader {
    char riff[4] = {'R','I','F','F'};
    uint32_t overall_size = 0; // file size - 8
    char wave[4] = {'W','A','V','E'};
    char fmt_chunk_marker[4] = {'f','m','t',' '};
    uint32_t length_of_fmt = 16;
    uint16_t format_type = 1; // PCM
    uint16_t channels = 1;
    uint32_t sample_rate = constants::sampleRate;
    uint32_t byterate = constants::sampleRate * constants::channels * 2;
    uint16_t block_align = constants::channels * 2;
    uint16_t bits_per_sample = 16;
    char data_chunk_header[4] = {'d','a','t','a'};
    uint32_t data_size = 0;
};

static void writeWavHeader(std::ofstream &ofs, uint32_t dataBytes) {
    WavHeader h;
    h.channels = constants::channels;
    h.sample_rate = constants::sampleRate;
    h.byterate = constants::sampleRate * constants::channels * 2;
    h.block_align = constants::channels * 2;
    h.data_size = dataBytes;
    h.overall_size = 36 + h.data_size;
    ofs.seekp(0);
    ofs.write(reinterpret_cast<const char*>(&h), sizeof(h));
}

// -------------------- AlsaAudioWorker --------------------

class AlsaAudioWorker : public QObject
{
    Q_OBJECT

public:
    explicit AlsaAudioWorker(QObject *parent = nullptr)
        : QObject(parent),
          m_isRecording(0),
          m_volumePercent(100),
          m_autogainEnabled(false),
          m_autogainTargetRms(1000.0),
          m_autogainGain(1.0)
    {}

public slots:
    void handleStartPlayback(const QString &fileName)
    {
        emit logMessage(QStringLiteral("Playback requested: %1").arg(fileName));
        snd_pcm_t *playbackHandle = nullptr;
        std::ifstream file(fileName.toStdString(), std::ios::binary);
        if (!file.is_open()) {
            emit audioError(QStringLiteral("Could not open audio file for playback."));
            return;
        }

        // detect WAV header
        WavHeader header;
        file.read(reinterpret_cast<char*>(&header), sizeof(header));
        if (file.gcount() == sizeof(header) &&
            header.riff[0]=='R' && header.riff[1]=='I' && header.riff[2]=='F' && header.riff[3]=='F' &&
            header.wave[0]=='W' && header.wave[1]=='A' && header.wave[2]=='V' && header.wave[3]=='E') {
            emit logMessage(QStringLiteral("WAV file detected: sample_rate=%1 channels=%2 bits=%3")
                            .arg(header.sample_rate).arg(header.channels).arg(header.bits_per_sample));
        } else {
            file.clear();
            file.seekg(0);
        }

        if (snd_pcm_open(&playbackHandle, "default", SND_PCM_STREAM_PLAYBACK, 0) < 0) {
            emit audioError(QStringLiteral("Could not open playback device."));
            return;
        }

        if (setHwParams(playbackHandle, SND_PCM_STREAM_PLAYBACK) < 0) {
            emit audioError(QStringLiteral("Failed to set playback hardware parameters."));
            snd_pcm_close(playbackHandle);
            return;
        }

        std::vector<char> buffer(constants::bufferSize);
        emit logMessage(QStringLiteral("Starting playback loop."));
        qDebug() << "starting playback:" << fileName;

        while (file) {
            file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
            std::streamsize bytesRead = file.gcount();
            if (bytesRead <= 0) break;

            // apply simple volume scaling in-place (16-bit signed)
            if (m_volumePercent.loadRelaxed() != 100) {
                int vol = m_volumePercent.loadRelaxed();
                int16_t *samples = reinterpret_cast<int16_t*>(buffer.data());
                int sampleCount = static_cast<int>(bytesRead / 2);
                for (int i = 0; i < sampleCount; ++i) {
                    int v = static_cast<int>(samples[i]) * vol / 100;
                    if (v > INT16_MAX) v = INT16_MAX;
                    if (v < INT16_MIN) v = INT16_MIN;
                    samples[i] = static_cast<int16_t>(v);
                }
            }

            int frames = static_cast<int>(bytesRead / (constants::channels * 2));
            const char *dataPtr = buffer.data();
            int framesWrittenTotal = 0;

            while (framesWrittenTotal < frames) {
                int result = snd_pcm_writei(playbackHandle,
                                           dataPtr + framesWrittenTotal * constants::channels * 2,
                                           frames - framesWrittenTotal);
                if (result < 0) {
                    if (result == -EPIPE) {
                        snd_pcm_prepare(playbackHandle);
                        emit logMessage(QStringLiteral("Playback underrun, attempting recovery."));
                        continue;
                    } else {
                        emit audioError(QString("Playback error: %1").arg(snd_strerror(result)));
                        goto playback_cleanup;
                    }
                }
                framesWrittenTotal += result;
            }
        }

    playback_cleanup:
        snd_pcm_drain(playbackHandle);
        snd_pcm_close(playbackHandle);
        emit playbackFinished();
        emit logMessage(QStringLiteral("Playback finished."));
    }

    void handleStartRecording(const QString &fileName)
    {
        emit logMessage(QStringLiteral("Recording requested: %1").arg(fileName));
        snd_pcm_t *captureHandle = nullptr;
        std::ofstream file(fileName.toStdString(), std::ios::binary);
        if (!file.is_open()) {
            emit audioError(QStringLiteral("Could not open audio file for recording output."));
            return;
        }

        // write placeholder WAV header (will be updated on finish)
        WavHeader placeholder;
        file.write(reinterpret_cast<const char*>(&placeholder), sizeof(placeholder));
        if (!file) {
            emit audioError(QStringLiteral("Failed to write WAV header placeholder."));
            return;
        }

        if (snd_pcm_open(&captureHandle, "default", SND_PCM_STREAM_CAPTURE, 0) < 0) {
            emit audioError(QStringLiteral("Could not open capture device."));
            return;
        }

        if (setHwParams(captureHandle, SND_PCM_STREAM_CAPTURE) < 0) {
            emit audioError(QStringLiteral("Failed to set capture hardware parameters."));
            snd_pcm_close(captureHandle);
            return;
        }

        std::vector<char> buffer(constants::bufferSize);
        emit logMessage(QStringLiteral("Starting recording loop."));
        emit recordingStarted();

        m_isRecording.storeRelaxed(1);
        uint32_t totalBytesWritten = 0;

        const double smoothing = 0.1;

        while (m_isRecording.loadRelaxed()) {
            int frames = constants::bufferSize / (constants::channels * 2);
            int result = snd_pcm_readi(captureHandle, buffer.data(), frames);

            if (result < 0) {
                if (result == -EPIPE) {
                    snd_pcm_prepare(captureHandle);
                    emit logMessage(QStringLiteral("Capture overrun, attempting recovery."));
                    continue;
                } else {
                    emit audioError(QString("Capture error: %1").arg(snd_strerror(result)));
                    break;
                }
            } else if (result > 0) {
                std::streamsize bytesToWrite = static_cast<std::streamsize>(result * constants::channels * 2);

                // Autogain
                if (m_autogainEnabled.load()) {
                    int16_t *samples = reinterpret_cast<int16_t*>(buffer.data());
                    int sampleCount = static_cast<int>(result * constants::channels);
                    double sumSquares = 0.0;
                    for (int i = 0; i < sampleCount; ++i) {
                        double s = static_cast<double>(samples[i]);
                        sumSquares += s * s;
                    }
                    double rms = (sampleCount > 0) ? std::sqrt(sumSquares / sampleCount) : 0.0;
                    double target = m_autogainTargetRms.load();
                    double gain = 1.0;
                    if (rms > 1e-6) gain = target / rms;
                    if (gain > 10.0) gain = 10.0;
                    if (gain < 0.1) gain = 0.1;
                    m_autogainGain = (1.0 - smoothing) * m_autogainGain + smoothing * gain;

                    for (int i = 0; i < sampleCount; ++i) {
                        int v = static_cast<int>(std::round(samples[i] * m_autogainGain));
                        if (v > INT16_MAX) v = INT16_MAX;
                        if (v < INT16_MIN) v = INT16_MIN;
                        samples[i] = static_cast<int16_t>(v);
                    }
                }

                file.write(buffer.data(), bytesToWrite);
                if (!file) {
                    emit audioError(QStringLiteral("Failed to write to output file during recording."));
                    break;
                }
                totalBytesWritten += static_cast<uint32_t>(bytesToWrite);
            } else {
                QThread::msleep(10);
            }
        }

        snd_pcm_close(captureHandle);

        file.flush();
        writeWavHeader(file, totalBytesWritten);
        file.close();

        emit recordingFinished(fileName);
        emit logMessage(QStringLiteral("Recording finished and saved to: %1").arg(fileName));
    }

    void handleStopRecording()
    {
        emit logMessage(QStringLiteral("Stop recording requested."));
        m_isRecording.storeRelaxed(0);
    }

    void setVolumePercent(int percent)
    {
        if (percent < 0) percent = 0;
        if (percent > 200) percent = 200;
        m_volumePercent.storeRelaxed(percent);
        emit logMessage(QStringLiteral("Volume set to %1%").arg(percent));
    }

    void setAutogainEnabled(bool enabled)
    {
        m_autogainEnabled.store(enabled);
        emit logMessage(QStringLiteral("Autogain %1").arg(enabled ? QStringLiteral("enabled") : QStringLiteral("disabled")));
    }

    void setAutogainTarget(double targetRms)
    {
        if (targetRms <= 0.0) targetRms = 1000.0;
        m_autogainTargetRms.store(targetRms);
        emit logMessage(QStringLiteral("Autogain target RMS set to %1").arg(targetRms));
    }

signals:
    void playbackFinished();
    void recordingStarted();
    void recordingFinished(const QString &fileName);
    void audioError(const QString &message);
    void logMessage(const QString &message);

private:
    QAtomicInt m_isRecording;
    QAtomicInt m_volumePercent;
    std::atomic<bool> m_autogainEnabled;
    std::atomic<double> m_autogainTargetRms;
    std::atomic<double> m_autogainGain;

    int setHwParams(snd_pcm_t *handle, snd_pcm_stream_t /*stream*/)
    {
        snd_pcm_hw_params_t *params;
        unsigned int rate = constants::sampleRate;
        int dir = 0;

        snd_pcm_hw_params_alloca(&params);
        if (snd_pcm_hw_params_any(handle, params) < 0) return -1;

        if (snd_pcm_hw_params_set_access(handle, params, SND_PCM_ACCESS_RW_INTERLEAVED) < 0) return -1;
        if (snd_pcm_hw_params_set_format(handle, params, constants::format) < 0) return -1;
        if (snd_pcm_hw_params_set_channels(handle, params, constants::channels) < 0) return -1;
        if (snd_pcm_hw_params_set_rate_near(handle, params, &rate, &dir) < 0) return -1;

        snd_pcm_uframes_t period_frames = constants::bufferSize / (constants::channels * 2);
        if (snd_pcm_hw_params_set_period_size_near(handle, params, &period_frames, &dir) < 0) return -1;

        snd_pcm_uframes_t buffer_frames = period_frames * 4;
        // Correct API: snd_pcm_hw_params_set_buffer_size_near(pcm, params, frames*)
        if (snd_pcm_hw_params_set_buffer_size_near(handle, params, &buffer_frames) < 0) return -1;

        return snd_pcm_hw_params(handle, params);
    }
};

// -------------------- VoipCore (mock) --------------------

class VoipCore : public QObject
{
    Q_OBJECT

public:
    enum CallState {
        Idle,
        Connecting,
        Established,
        Closed
    };

    explicit VoipCore(QObject *parent = nullptr) : QObject(parent), m_state(Idle) {}

public slots:
    void handleMakeCall(const QString &remoteParty)
    {
        if (m_state != Idle) return;

        m_state = Connecting;
        emit callStateChanged(Connecting, QStringLiteral("Dialing %1").arg(remoteParty));
        emit logMessage(QStringLiteral("Making call to %1").arg(remoteParty));

        QThread::msleep(1200);

        m_state = Established;
        emit callStateChanged(Established, QStringLiteral("Call established with %1").arg(remoteParty));
        emit logMessage(QStringLiteral("Call established with %1").arg(remoteParty));
    }

    void handleHangup()
    {
        if (m_state == Idle || m_state == Closed) return;

        m_state = Closed;
        emit callStateChanged(Closed, QStringLiteral("Call terminated."));
        emit logMessage(QStringLiteral("Call terminated by user."));

        QThread::msleep(400);

        m_state = Idle;
        emit callStateChanged(Idle, QStringLiteral("Ready."));
        emit logMessage(QStringLiteral("VoIP core returned to idle."));
    }

    void handleSendDtmf(const QString &digits)
    {
        if (m_state != Established) {
            emit logMessage(QStringLiteral("Cannot send DTMF: call not established."));
            return;
        }
        emit logMessage(QStringLiteral("Sending DTMF digits: %1").arg(digits));
        QThread::msleep(200);
        emit dtmfSent(digits);
    }

signals:
    void callStateChanged(int newState, const QString &message);
    void logMessage(const QString &message);
    void dtmfSent(const QString &digits);

private:
    CallState m_state;
};

// -------------------- SIP module (compact) --------------------

class Sip : public QObject
{
    Q_OBJECT
public:
    explicit Sip(QObject *parent = nullptr)
        : QObject(parent),
          m_udp(new QUdpSocket(this)),
          m_tcpServer(new QTcpServer(this)),
          m_cseq(1),
          m_localPort(5060),
          m_outboundProxyPort(0),
          m_outboundProxyTcp(false)
    {
        connect(m_udp, &QUdpSocket::readyRead, this, &Sip::onUdpReadyRead);
        connect(m_tcpServer, &QTcpServer::newConnection, this, &Sip::onTcpNewConnection);
    }

    void setLocalUri(const QString &uri) { m_localUri = normalizeUri(uri); }
    void setLocalAddress(const QHostAddress &addr, quint16 port) { m_localAddress = addr; m_localPort = port; }
    void setOutboundProxy(const QHostAddress &proxy, quint16 port, bool useTcp = false) { m_outboundProxy = proxy; m_outboundProxyPort = port; m_outboundProxyTcp = useTcp; }
    void setUserAgent(const QString &ua) { m_userAgent = ua; }

    bool start()
    {
        bool ok = true;
        if (!m_udp->bind(m_localAddress, m_localPort, QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint)) {
            emit sipError(QStringLiteral("Failed to bind UDP socket to %1:%2").arg(m_localAddress.toString()).arg(m_localPort));
            ok = false;
        } else {
            emit sipLog(QStringLiteral("UDP bound to %1:%2").arg(m_localAddress.toString()).arg(m_localPort));
        }

        if (!m_tcpServer->listen(m_localAddress, m_localPort)) {
            emit sipLog(QStringLiteral("TCP server failed to listen on %1:%2").arg(m_localAddress.toString()).arg(m_localPort));
        } else {
            emit sipLog(QStringLiteral("TCP server listening on %1:%2").arg(m_localAddress.toString()).arg(m_localPort));
        }

        return ok;
    }

    void stop()
    {
        for (QTcpSocket *s : m_tcpClients) {
            s->disconnectFromHost();
            s->deleteLater();
        }
        m_tcpClients.clear();
        if (m_udp) m_udp->close();
        if (m_tcpServer) m_tcpServer->close();
        emit sipLog(QStringLiteral("SIP stopped"));
    }

public slots:
    void registerToServer(const QString &domain, quint16 port, const QString &username, const QString &password = QString())
    {
        m_username = username;
        m_password = password;
        quint32 cseq = nextCSeq();
        QString req = buildRegister(domain, port, username, cseq);
        QByteArray raw = req.toUtf8();
        QString callId = headerValue(parseMessage(raw), QStringLiteral("Call-ID"));
        Transaction *t = new Transaction();
        t->id = callId;
        t->method = QStringLiteral("REGISTER");
        t->targetHost = m_outboundProxy.isNull() ? domain : m_outboundProxy.toString();
        t->targetPort = m_outboundProxyPort ? m_outboundProxyPort : port;
        t->useTcp = m_outboundProxyTcp;
        t->rawRequest = raw;
        startTransaction(t);
    }

    void unregister() { emit sipLog(QStringLiteral("Unregister not implemented")); }

    void makeCall(const QString &targetUri)
    {
        QString tUri = normalizeUri(targetUri);
        QString callId = makeCallId();
        quint32 cseq = nextCSeq();
        quint16 rtpPort = 40000 + (QRandomGenerator::global()->bounded(1000));
        QString sdp = makeSdpOffer(m_localAddress.toString(), rtpPort);
        QString req = buildInvite(tUri, callId, cseq, sdp);
        QByteArray raw = req.toUtf8();
        Transaction *t = new Transaction();
        t->id = callId;
        t->method = QStringLiteral("INVITE");
        QString host = tUri.section('@', 1).section(':', 0, 0).section(';', 0, 0);
        t->targetHost = host;
        t->targetPort = 5060;
        t->useTcp = m_outboundProxyTcp;
        t->rawRequest = raw;
        startTransaction(t);
        emit sipLog(QStringLiteral("Outgoing INVITE to %1 callId=%2").arg(tUri, callId));
    }

    void hangup(const QString &callId)
    {
        quint32 cseq = nextCSeq();
        QString targetUri = m_localUri;
        QString req = buildBye(targetUri, callId, cseq);
        QByteArray raw = req.toUtf8();
        if (!m_outboundProxy.isNull()) {
            m_udp->writeDatagram(raw, m_outboundProxy, m_outboundProxyPort ? m_outboundProxyPort : 5060);
        } else {
            emit sipLog(QStringLiteral("Cannot send BYE: remote not known for call %1").arg(callId));
        }
    }

    void sendMessage(const QString &targetUri, const QString &text)
    {
        QString tUri = normalizeUri(targetUri);
        QString callId = makeCallId();
        quint32 cseq = nextCSeq();
        QString req = buildMessage(tUri, callId, cseq, text);
        QByteArray raw = req.toUtf8();
        QString host = tUri.section('@', 1).section(':', 0, 0).section(';', 0, 0);
        quint16 port = 5060;
        m_udp->writeDatagram(raw, QHostAddress(host), port);
        emit sipLog(QStringLiteral("Sent MESSAGE to %1").arg(tUri));
    }

    void sendOptions(const QString &targetUri)
    {
        QString tUri = normalizeUri(targetUri);
        QString callId = makeCallId();
        quint32 cseq = nextCSeq();
        QString req = buildOptions(tUri, callId, cseq);
        QByteArray raw = req.toUtf8();
        QString host = tUri.section('@', 1).section(':', 0, 0).section(';', 0, 0);
        quint16 port = 5060;
        m_udp->writeDatagram(raw, QHostAddress(host), port);
        emit sipLog(QStringLiteral("Sent OPTIONS to %1").arg(tUri));
    }

signals:
    void registrationSucceeded();
    void registrationFailed(const QString &reason);
    void incomingInvite(const QString &from, const QString &callId, const QString &sdp);
    void incomingMessage(const QString &from, const QString &body);
    void incomingResponse(int code, const QString &reason, const QString &callId, const QString &raw);
    void callEstablished(const QString &callId, const QString &remoteUri, const QString &sdp);
    void callEnded(const QString &callId);
    void sipLog(const QString &text);
    void sipError(const QString &text);

private slots:
    void onUdpReadyRead()
    {
        while (m_udp->hasPendingDatagrams()) {
            QNetworkDatagram dg = m_udp->receiveDatagram();
            QByteArray data = dg.data();
            SipMessage msg = parseMessage(data);
            emit sipLog(QStringLiteral("UDP recv from %1:%2 -> %3").arg(dg.senderAddress().toString()).arg(dg.senderPort()).arg(msg.startLine));
            if (msg.startLine.startsWith(QStringLiteral("SIP/2.0"))) {
                QString codeStr = msg.startLine.section(' ', 1, 1);
                int code = codeStr.toInt();
                QString reason = msg.startLine.section(' ', 2);
                QString callId = headerValue(msg, QStringLiteral("Call-ID"));
                emit incomingResponse(code, reason, callId, QString::fromUtf8(data));
                if (code >= 200 && code < 300 && headerValue(msg, QStringLiteral("CSeq")).contains(QStringLiteral("REGISTER"))) {
                    m_registered = true;
                    emit registrationSucceeded();
                }
            } else {
                QString method = msg.startLine.section(' ', 0, 0);
                if (method == QStringLiteral("INVITE")) {
                    QString from = headerValue(msg, QStringLiteral("From"));
                    QString callId = headerValue(msg, QStringLiteral("Call-ID"));
                    QString sdp = msg.body;
                    emit incomingInvite(from, callId, sdp);
                } else if (method == QStringLiteral("MESSAGE")) {
                    QString from = headerValue(msg, QStringLiteral("From"));
                    QString body = msg.body;
                    emit incomingMessage(from, body);
                } else if (method == QStringLiteral("BYE")) {
                    QString callId = headerValue(msg, QStringLiteral("Call-ID"));
                    emit callEnded(callId);
                } else if (method == QStringLiteral("OPTIONS")) {
                    QString resp = buildStartLineResponse(200, QStringLiteral("OK")) + "\r\n";
                    resp += QStringLiteral("Content-Length: 0\r\n\r\n");
                    m_udp->writeDatagram(resp.toUtf8(), dg.senderAddress(), dg.senderPort());
                } else {
                    emit sipLog(QStringLiteral("Unhandled SIP request: %1").arg(method));
                }
            }
        }
    }

    void onTcpNewConnection()
    {
        while (m_tcpServer->hasPendingConnections()) {
            QTcpSocket *s = m_tcpServer->nextPendingConnection();
            m_tcpClients.append(s);
            connect(s, &QTcpSocket::readyRead, this, &Sip::onTcpReadyRead);
            connect(s, &QTcpSocket::disconnected, this, &Sip::onTcpDisconnected);
            emit sipLog(QStringLiteral("New TCP connection from %1:%2").arg(s->peerAddress().toString()).arg(s->peerPort()));
        }
    }

    void onTcpReadyRead()
    {
        QTcpSocket *s = qobject_cast<QTcpSocket*>(sender());
        if (!s) return;
        QByteArray data = s->readAll();
        SipMessage msg = parseMessage(data);
        emit sipLog(QStringLiteral("TCP recv from %1:%2 -> %3").arg(s->peerAddress().toString()).arg(s->peerPort()).arg(msg.startLine));
        if (msg.startLine.startsWith(QStringLiteral("SIP/2.0"))) {
            QString codeStr = msg.startLine.section(' ', 1, 1);
            int code = codeStr.toInt();
            QString reason = msg.startLine.section(' ', 2);
            QString callId = headerValue(msg, QStringLiteral("Call-ID"));
            emit incomingResponse(code, reason, callId, QString::fromUtf8(data));
            if (code >= 200 && code < 300 && headerValue(msg, QStringLiteral("CSeq")).contains(QStringLiteral("REGISTER"))) {
                m_registered = true;
                emit registrationSucceeded();
            }
        } else {
            QString method = msg.startLine.section(' ', 0, 0);
            if (method == QStringLiteral("INVITE")) {
                QString from = headerValue(msg, QStringLiteral("From"));
                QString callId = headerValue(msg, QStringLiteral("Call-ID"));
                QString sdp = msg.body;
                emit incomingInvite(from, callId, sdp);
            } else if (method == QStringLiteral("MESSAGE")) {
                QString from = headerValue(msg, QStringLiteral("From"));
                QString body = msg.body;
                emit incomingMessage(from, body);
            } else if (method == QStringLiteral("BYE")) {
                QString callId = headerValue(msg, QStringLiteral("Call-ID"));
                emit callEnded(callId);
            } else {
                emit sipLog(QStringLiteral("Unhandled TCP SIP request: %1").arg(method));
            }
        }
    }

    void onTcpDisconnected()
    {
        QTcpSocket *s = qobject_cast<QTcpSocket*>(sender());
        if (!s) return;
        m_tcpClients.removeAll(s);
        s->deleteLater();
        emit sipLog(QStringLiteral("TCP client disconnected"));
    }

    void onRetransmitTimeout()
    {
        QList<QString> keys = m_transactions.keys();
        for (const QString &k : keys) {
            Transaction *t = m_transactions.value(k);
            if (!t) continue;
            t->retransmitCount++;
            if (t->retransmitCount > 6) {
                emit sipError(QStringLiteral("Transaction %1 timed out").arg(t->id));
                stopTransaction(t);
                continue;
            }
            int interval = 500 * (1 << qMin(t->retransmitCount, 6));
            if (t->timer) t->timer->setInterval(interval);
            if (t->useTcp) {
                QTcpSocket s;
                s.connectToHost(t->targetHost, t->targetPort);
                if (s.waitForConnected(300)) {
                    s.write(t->rawRequest);
                    s.flush();
                    s.disconnectFromHost();
                }
            } else {
                m_udp->writeDatagram(t->rawRequest, QHostAddress(t->targetHost), t->targetPort);
            }
            emit sipLog(QStringLiteral("Retransmit %1 attempt %2").arg(t->id).arg(t->retransmitCount));
        }
    }

private:
    // helpers and parsing
    static QString normalizeUri(const QString &uri) {
        if (!uri.startsWith(QStringLiteral("sip:"), Qt::CaseInsensitive)) {
            return QStringLiteral("sip:%1").arg(uri);
        }
        return uri;
    }

    QString makeBranch() const {
        quint32 r = QRandomGenerator::global()->generate();
        return QStringLiteral("z9hG4bK-%1").arg(r, 8, 16, QChar('0'));
    }

    QString makeCallId() const {
        quint64 r1 = QRandomGenerator::global()->generate64();
        return QStringLiteral("%1@%2").arg(QString::number(r1), m_localAddress.toString());
    }

    quint32 nextCSeq() { return m_cseq++; }

    QString buildRequestLine(const QString &method, const QString &uri) const {
        return QStringLiteral("%1 %2 SIP/2.0").arg(method, uri);
    }

    QString buildStartLineResponse(int code, const QString &reason) const {
        return QStringLiteral("SIP/2.0 %1 %2").arg(code).arg(reason);
    }

    QString buildRegister(const QString &domain, quint16 port, const QString &username, quint32 cseq) {
        Q_UNUSED(username);
        QString uri = QStringLiteral("sip:%1:%2").arg(domain).arg(port);
        QString callId = makeCallId();
        QString from = QStringLiteral("<%1>").arg(m_localUri);
        QString to = from;
        QString contact = QStringLiteral("<%1>").arg(m_localUri);
        QStringList lines;
        lines << buildRequestLine(QStringLiteral("REGISTER"), uri);
        lines << QStringLiteral("Via: SIP/2.0/UDP %1:%2;branch=%3").arg(m_localAddress.toString()).arg(m_localPort).arg(makeBranch());
        lines << QStringLiteral("Max-Forwards: 70");
        lines << QStringLiteral("From: %1;tag=%2").arg(from).arg(QRandomGenerator::global()->generate());
        lines << QStringLiteral("To: %1").arg(to);
        lines << QStringLiteral("Call-ID: %1").arg(callId);
        lines << QStringLiteral("CSeq: %1 REGISTER").arg(cseq);
        lines << QStringLiteral("Contact: %1").arg(contact);
        lines << QStringLiteral("Expires: 3600");
        lines << QStringLiteral("User-Agent: %1").arg(m_userAgent);
        lines << QStringLiteral("Content-Length: 0");
        return lines.join("\r\n") + "\r\n\r\n";
    }

    QString makeSdpOffer(const QString &localIp, quint16 rtpPort) const {
        QString sdp;
        sdp += QStringLiteral("v=0\r\n");
        sdp += QStringLiteral("o=- %1 %2 IN IP4 %3\r\n").arg(QRandomGenerator::global()->generate()).arg(1).arg(localIp);
        sdp += QStringLiteral("s=Testphone\r\n");
        sdp += QStringLiteral("c=IN IP4 %1\r\n").arg(localIp);
        sdp += QStringLiteral("t=0 0\r\n");
        sdp += QStringLiteral("m=audio %1 RTP/AVP 0\r\n").arg(rtpPort);
        sdp += QStringLiteral("a=rtpmap:0 PCMU/8000\r\n");
        return sdp;
    }

    QString buildInvite(const QString &targetUri, const QString &callId, quint32 cseq, const QString &sdp) {
        QString from = QStringLiteral("<%1>").arg(m_localUri);
        QString to = QStringLiteral("<%1>").arg(targetUri);
        QString contact = QStringLiteral("<%1>").arg(m_localUri);
        QStringList lines;
        lines << buildRequestLine(QStringLiteral("INVITE"), targetUri);
        lines << QStringLiteral("Via: SIP/2.0/UDP %1:%2;branch=%3").arg(m_localAddress.toString()).arg(m_localPort).arg(makeBranch());
        lines << QStringLiteral("Max-Forwards: 70");
        lines << QStringLiteral("From: %1;tag=%2").arg(from).arg(QRandomGenerator::global()->generate());
        lines << QStringLiteral("To: %1").arg(to);
        lines << QStringLiteral("Call-ID: %1").arg(callId);
        lines << QStringLiteral("CSeq: %1 INVITE").arg(cseq);
        lines << QStringLiteral("Contact: %1").arg(contact);
        lines << QStringLiteral("User-Agent: %1").arg(m_userAgent);
        lines << QStringLiteral("Content-Type: application/sdp");
        lines << QStringLiteral("Content-Length: %1").arg(sdp.toUtf8().size());
        QString req = lines.join("\r\n") + "\r\n\r\n" + sdp;
        return req;
    }

    QString buildBye(const QString &targetUri, const QString &callId, quint32 cseq) {
        QString from = QStringLiteral("<%1>").arg(m_localUri);
        QString to = QStringLiteral("<%1>").arg(targetUri);
        QString contact = QStringLiteral("<%1>").arg(m_localUri);
        QStringList lines;
        lines << buildRequestLine(QStringLiteral("BYE"), targetUri);
        lines << QStringLiteral("Via: SIP/2.0/UDP %1:%2;branch=%3").arg(m_localAddress.toString()).arg(m_localPort).arg(makeBranch());
        lines << QStringLiteral("Max-Forwards: 70");
        lines << QStringLiteral("From: %1;tag=%2").arg(from).arg(QRandomGenerator::global()->generate());
        lines << QStringLiteral("To: %1").arg(to);
        lines << QStringLiteral("Call-ID: %1").arg(callId);
        lines << QStringLiteral("CSeq: %1 BYE").arg(cseq);
        lines << QStringLiteral("Contact: %1").arg(contact);
        lines << QStringLiteral("User-Agent: %1").arg(m_userAgent);
        lines << QStringLiteral("Content-Length: 0");
        return lines.join("\r\n") + "\r\n\r\n";
    }

    QString buildMessage(const QString &targetUri, const QString &callId, quint32 cseq, const QString &text) {
        QString from = QStringLiteral("<%1>").arg(m_localUri);
        QString to = QStringLiteral("<%1>").arg(targetUri);
        QString contact = QStringLiteral("<%1>").arg(m_localUri);
        QByteArray body = text.toUtf8();
        QStringList lines;
        lines << buildRequestLine(QStringLiteral("MESSAGE"), targetUri);
        lines << QStringLiteral("Via: SIP/2.0/UDP %1:%2;branch=%3").arg(m_localAddress.toString()).arg(m_localPort).arg(makeBranch());
        lines << QStringLiteral("Max-Forwards: 70");
        lines << QStringLiteral("From: %1;tag=%2").arg(from).arg(QRandomGenerator::global()->generate());
        lines << QStringLiteral("To: %1").arg(to);
        lines << QStringLiteral("Call-ID: %1").arg(callId);
        lines << QStringLiteral("CSeq: %1 MESSAGE").arg(cseq);
        lines << QStringLiteral("Contact: %1").arg(contact);
        lines << QStringLiteral("User-Agent: %1").arg(m_userAgent);
        lines << QStringLiteral("Content-Type: text/plain");
        lines << QStringLiteral("Content-Length: %1").arg(body.size());
        QString req = lines.join("\r\n") + "\r\n\r\n" + QString::fromUtf8(body);
        return req;
    }

    QString buildOptions(const QString &targetUri, const QString &callId, quint32 cseq) {
        QString from = QStringLiteral("<%1>").arg(m_localUri);
        QString to = QStringLiteral("<%1>").arg(targetUri);
        QString contact = QStringLiteral("<%1>").arg(m_localUri);
        QStringList lines;
        lines << buildRequestLine(QStringLiteral("OPTIONS"), targetUri);
        lines << QStringLiteral("Via: SIP/2.0/UDP %1:%2;branch=%3").arg(m_localAddress.toString()).arg(m_localPort).arg(makeBranch());
        lines << QStringLiteral("Max-Forwards: 70");
        lines << QStringLiteral("From: %1;tag=%2").arg(from).arg(QRandomGenerator::global()->generate());
        lines << QStringLiteral("To: %1").arg(to);
        lines << QStringLiteral("Call-ID: %1").arg(callId);
        lines << QStringLiteral("CSeq: %1 OPTIONS").arg(cseq);
        lines << QStringLiteral("Contact: %1").arg(contact);
        lines << QStringLiteral("User-Agent: %1").arg(m_userAgent);
        lines << QStringLiteral("Content-Length: 0");
        return lines.join("\r\n") + "\r\n\r\n";
    }

    struct SipMessage {
        QString startLine;
        QMap<QString, QString> headers;
        QString body;
    };

    static QString headerValue(const SipMessage &msg, const QString &name) {
        return msg.headers.value(name, QString());
    }

    static SipMessage parseMessage(const QByteArray &data) {
        SipMessage msg;
        QList<QByteArray> parts = data.split('\n');
        if (!parts.isEmpty()) {
            msg.startLine = QString::fromUtf8(parts.first()).trimmed();
            int i = 1;
            for (; i < parts.size(); ++i) {
                QByteArray line = parts.at(i).trimmed();
                if (line.isEmpty()) { ++i; break; }
                int colon = line.indexOf(':');
                if (colon > 0) {
                    QString name = QString::fromUtf8(line.left(colon)).trimmed();
                    QString value = QString::fromUtf8(line.mid(colon + 1)).trimmed();
                    msg.headers.insert(name, value);
                }
            }
            QByteArray body;
            for (; i < parts.size(); ++i) body += parts.at(i) + '\n';
            msg.body = QString::fromUtf8(body).trimmed();
        }
        return msg;
    }

    // Minimal Transaction placeholder
    struct Transaction {
        QString id;
        QString method;
        QString targetHost;
        quint16 targetPort;
        bool useTcp = false;
        QByteArray rawRequest;
        int retransmitCount = 0;
        QTimer *timer = nullptr;
    };

    void startTransaction(Transaction *t) {
        if (!t) return;
        t->timer = new QTimer(this);
        connect(t->timer, &QTimer::timeout, this, &Sip::onRetransmitTimeout);
        t->timer->start(500);
        m_transactions.insert(t->id, t);
        if (t->useTcp) {
            QTcpSocket s;
            s.connectToHost(t->targetHost, t->targetPort);
            if (s.waitForConnected(300)) {
                s.write(t->rawRequest);
                s.flush();
                s.disconnectFromHost();
            }
        } else {
            m_udp->writeDatagram(t->rawRequest, QHostAddress(t->targetHost), t->targetPort);
        }
    }

    void stopTransaction(Transaction *t) {
        if (!t) return;
        if (t->timer) {
            t->timer->stop();
            t->timer->deleteLater();
            t->timer = nullptr;
        }
        m_transactions.remove(t->id);
        delete t;
    }

    QUdpSocket *m_udp;
    QTcpServer *m_tcpServer;
    QList<QTcpSocket*> m_tcpClients;
    QMap<QString, Transaction*> m_transactions;
    quint32 m_cseq;
    QHostAddress m_localAddress;
    quint16 m_localPort;
    QHostAddress m_outboundProxy;
    quint16 m_outboundProxyPort;
    bool m_outboundProxyTcp;
    QString m_localUri;
    QString m_userAgent;
    QString m_username;
    QString m_password;
    bool m_registered = false;
};

// -------------------- MainWindow and main() --------------------

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(Sip *sip, VoipCore *voip, AlsaAudioWorker *alsaWorker, QWidget *parent = nullptr)
        : QMainWindow(parent), m_sip(sip), m_voip(voip), m_alsa(alsaWorker)
    {
        setWindowTitle(QStringLiteral("jPhone - Qt VoIP Test"));
        resize(900, 600);

        QWidget *central = new QWidget(this);
        setCentralWidget(central);

        // Left: controls
        QVBoxLayout *leftLayout = new QVBoxLayout;
        leftLayout->setSpacing(8);

        // SIP / Call controls
        QGroupBox *callBox = new QGroupBox(QStringLiteral("Call Controls"));
        QVBoxLayout *callBoxLayout = new QVBoxLayout;
        m_remoteEdit = new QLineEdit(QStringLiteral("sip:alice@example.com"));
        m_callBtn = new QPushButton(QStringLiteral("Call"));
        m_hangupBtn = new QPushButton(QStringLiteral("Hangup"));
        m_sendMsgBtn = new QPushButton(QStringLiteral("Send MESSAGE"));
        callBoxLayout->addWidget(new QLabel(QStringLiteral("Remote URI")));
        callBoxLayout->addWidget(m_remoteEdit);
        callBoxLayout->addWidget(m_callBtn);
        callBoxLayout->addWidget(m_hangupBtn);
        callBoxLayout->addWidget(m_sendMsgBtn);
        callBox->setLayout(callBoxLayout);
        leftLayout->addWidget(callBox);

        // Recording controls
        QGroupBox *recBox = new QGroupBox(QStringLiteral("Audio Controls"));
        QVBoxLayout *recBoxLayout = new QVBoxLayout;
        m_recordBtn = new QPushButton(QStringLiteral("Record"));
        m_stopRecBtn = new QPushButton(QStringLiteral("Stop Recording"));
        m_playBtn = new QPushButton(QStringLiteral("Play File"));
        m_choosePlayBtn = new QPushButton(QStringLiteral("Choose File to Play"));
        m_volumeSlider = new QSlider(Qt::Horizontal);
        m_volumeSlider->setRange(0, 200);
        m_volumeSlider->setValue(100);
        recBoxLayout->addWidget(m_recordBtn);
        recBoxLayout->addWidget(m_stopRecBtn);
        recBoxLayout->addWidget(m_choosePlayBtn);
        recBoxLayout->addWidget(m_playBtn);
        recBoxLayout->addWidget(new QLabel(QStringLiteral("Volume")));
        recBoxLayout->addWidget(m_volumeSlider);
        recBox->setLayout(recBoxLayout);
        leftLayout->addWidget(recBox);

        // SIP register / options
        QGroupBox *sipBox = new QGroupBox(QStringLiteral("SIP"));
        QVBoxLayout *sipBoxLayout = new QVBoxLayout;
        m_registerBtn = new QPushButton(QStringLiteral("Register"));
        m_optionsBtn = new QPushButton(QStringLiteral("Send OPTIONS"));
        sipBoxLayout->addWidget(m_registerBtn);
        sipBoxLayout->addWidget(m_optionsBtn);
        sipBox->setLayout(sipBoxLayout);
        leftLayout->addWidget(sipBox);

        leftLayout->addStretch();

        // Right: log
        QVBoxLayout *rightLayout = new QVBoxLayout;
        m_log = new QPlainTextEdit;
        m_log->setReadOnly(true);
        rightLayout->addWidget(new QLabel(QStringLiteral("Log")));
        rightLayout->addWidget(m_log);

        // Layout combine
        QHBoxLayout *mainLayout = new QHBoxLayout;
        QWidget *leftWidget = new QWidget;
        leftWidget->setLayout(leftLayout);
        QWidget *rightWidget = new QWidget;
        rightWidget->setLayout(rightLayout);
        mainLayout->addWidget(leftWidget, 0);
        mainLayout->addWidget(rightWidget, 1);

        central->setLayout(mainLayout);

        // Connections: GUI -> components
        connect(m_callBtn, &QPushButton::clicked, this, &MainWindow::onCallClicked);
        connect(m_hangupBtn, &QPushButton::clicked, this, &MainWindow::onHangupClicked);
        connect(m_sendMsgBtn, &QPushButton::clicked, this, &MainWindow::onSendMessageClicked);
        connect(m_recordBtn, &QPushButton::clicked, this, &MainWindow::onRecordClicked);
        connect(m_stopRecBtn, &QPushButton::clicked, this, &MainWindow::onStopRecordClicked);
        connect(m_choosePlayBtn, &QPushButton::clicked, this, &MainWindow::onChoosePlayFileClicked);
        connect(m_playBtn, &QPushButton::clicked, this, &MainWindow::onPlayClicked);
        connect(m_volumeSlider, &QSlider::valueChanged, this, &MainWindow::onVolumeChanged);
        connect(m_registerBtn, &QPushButton::clicked, this, &MainWindow::onRegisterClicked);
        connect(m_optionsBtn, &QPushButton::clicked, this, &MainWindow::onOptionsClicked);

        // Components -> GUI log
        connect(m_sip, &Sip::sipLog, this, &MainWindow::appendLog);
        connect(m_sip, &Sip::sipError, this, &MainWindow::appendLog);
        connect(m_sip, &Sip::incomingInvite, this, &MainWindow::onIncomingInvite);
        connect(m_sip, &Sip::incomingMessage, this, &MainWindow::appendLog);
        connect(m_sip, &Sip::incomingResponse, this, &MainWindow::onIncomingResponse);
        connect(m_voip, &VoipCore::logMessage, this, &MainWindow::appendLog);
        connect(m_voip, &VoipCore::callStateChanged, this, &MainWindow::onVoipCallStateChanged);
        connect(m_voip, &VoipCore::dtmfSent, this, &MainWindow::appendLog);

        // ALSA worker signals (cross-thread)
        connect(m_alsa, &AlsaAudioWorker::logMessage, this, &MainWindow::appendLog);
        connect(m_alsa, &AlsaAudioWorker::audioError, this, &MainWindow::appendLog);
        connect(m_alsa, &AlsaAudioWorker::recordingStarted, this, [this](){ appendLog(QStringLiteral("Recording started (worker).")); });
        connect(m_alsa, &AlsaAudioWorker::recordingFinished, this, [this](const QString &fn){ appendLog(QStringLiteral("Recording finished: %1").arg(fn)); });

        // default play file
        m_playFilePath = QStringLiteral("recorded.wav");
    }

public slots:
    void appendLog(const QString &text) {
        QString ts = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
        m_log->appendPlainText(QStringLiteral("[%1] %2").arg(ts, text));
    }

    void onCallClicked() {
        QString uri = m_remoteEdit->text().trimmed();
        if (uri.isEmpty()) {
            appendLog(QStringLiteral("Remote URI empty."));
            return;
        }
        appendLog(QStringLiteral("GUI: Making call to %1").arg(uri));
        // Send SIP INVITE and also notify VoipCore mock
        m_sip->makeCall(uri);
        m_voip->handleMakeCall(uri);
    }

    void onHangupClicked() {
        appendLog(QStringLiteral("GUI: Hangup requested."));
        m_voip->handleHangup();
        // For SIP hangup you'd call m_sip->hangup(callId) if you tracked callId
    }

    void onSendMessageClicked() {
        QString uri = m_remoteEdit->text().trimmed();
        bool ok;
        QString text = QInputDialog::getText(this, QStringLiteral("Send MESSAGE"), QStringLiteral("Message text:"), QLineEdit::Normal, QString(), &ok);
        if (!ok || text.isEmpty()) return;
        appendLog(QStringLiteral("GUI: Sending MESSAGE to %1: %2").arg(uri, text));
        m_sip->sendMessage(uri, text);
    }

    void onRecordClicked() {
        QString fileName = QFileDialog::getSaveFileName(this, QStringLiteral("Save recording as"), QStringLiteral("recorded.wav"), QStringLiteral("WAV files (*.wav);;All files (*)"));
        if (fileName.isEmpty()) return;
        appendLog(QStringLiteral("GUI: Start recording -> %1").arg(fileName));
        QMetaObject::invokeMethod(m_alsa, "handleStartRecording", Qt::QueuedConnection, Q_ARG(QString, fileName));
        m_playFilePath = fileName;
    }

    void onStopRecordClicked() {
        appendLog(QStringLiteral("GUI: Stop recording requested"));
        QMetaObject::invokeMethod(m_alsa, "handleStopRecording", Qt::QueuedConnection);
    }

    void onChoosePlayFileClicked() {
        QString fileName = QFileDialog::getOpenFileName(this, QStringLiteral("Open audio file"), QString(), QStringLiteral("WAV files (*.wav);;All files (*)"));
        if (fileName.isEmpty()) return;
        m_playFilePath = fileName;
        appendLog(QStringLiteral("GUI: Selected file to play: %1").arg(fileName));
    }

    void onPlayClicked() {
        if (m_playFilePath.isEmpty()) {
            appendLog(QStringLiteral("No file selected for playback."));
            return;
        }
        appendLog(QStringLiteral("GUI: Play file -> %1").arg(m_playFilePath));
        QMetaObject::invokeMethod(m_alsa, "handleStartPlayback", Qt::QueuedConnection, Q_ARG(QString, m_playFilePath));
    }

    void onVolumeChanged(int v) {
        QMetaObject::invokeMethod(m_alsa, "setVolumePercent", Qt::QueuedConnection, Q_ARG(int, v));
    }

    void onRegisterClicked() {
        bool ok;
        QString domain = QInputDialog::getText(this, QStringLiteral("SIP Register"), QStringLiteral("SIP domain (host)"), QLineEdit::Normal, QStringLiteral("example.com"), &ok);
        if (!ok || domain.isEmpty()) return;
        QString user = QInputDialog::getText(this, QStringLiteral("SIP Register"), QStringLiteral("Username (user part)"), QLineEdit::Normal, QStringLiteral("user"), &ok);
        if (!ok || user.isEmpty()) return;
        quint16 port = 5060;
        appendLog(QStringLiteral("GUI: Registering %1@%2:%3").arg(user, domain).arg(QString::number(port)));
        m_sip->registerToServer(domain, port, user);
    }

    void onOptionsClicked() {
        QString uri = m_remoteEdit->text().trimmed();
        if (uri.isEmpty()) return;
        appendLog(QStringLiteral("GUI: Sending OPTIONS to %1").arg(uri));
        m_sip->sendOptions(uri);
    }

    void onIncomingInvite(const QString &from, const QString &callId, const QString &sdp) {
        Q_UNUSED(sdp);
        appendLog(QStringLiteral("Incoming INVITE from %1 callId=%2").arg(from, callId));
        // For the mock, accept automatically by notifying VoipCore
        m_voip->handleMakeCall(from);
        // In a real implementation you'd parse SDP and start media
    }

    void onIncomingResponse(int code, const QString &reason, const QString &callId, const QString &raw) {
        Q_UNUSED(raw);
        appendLog(QStringLiteral("SIP response %1 %2 (callId=%3)").arg(QString::number(code), reason, callId));
    }

    void onVoipCallStateChanged(int newState, const QString &message) {
        appendLog(QStringLiteral("VoIP state %1: %2").arg(QString::number(newState), message));
    }

private:
    Sip *m_sip;
    VoipCore *m_voip;
    AlsaAudioWorker *m_alsa;

    QLineEdit *m_remoteEdit;
    QPushButton *m_callBtn;
    QPushButton *m_hangupBtn;
    QPushButton *m_sendMsgBtn;
    QPushButton *m_recordBtn;
    QPushButton *m_stopRecBtn;
    QPushButton *m_playBtn;
    QPushButton *m_choosePlayBtn;
    QSlider *m_volumeSlider;
    QPushButton *m_registerBtn;
    QPushButton *m_optionsBtn;
    QPlainTextEdit *m_log;

    QString m_playFilePath;
};

// main
int main(int argc, char **argv)
{
    QApplication app(argc, argv);

    // Create SIP, VoipCore and ALSA worker
    Sip *sip = new Sip;
    VoipCore *voip = new VoipCore;
    AlsaAudioWorker *alsaWorker = new AlsaAudioWorker;

    // Configure SIP local address and UA
    sip->setLocalAddress(QHostAddress::Any, 5060);
    sip->setLocalUri(QStringLiteral("sip:local@localhost"));
    sip->setUserAgent(QStringLiteral("jPhone/1.0"));
    sip->start();

    // Move ALSA worker to its own thread
    QThread *alsaThread = new QThread;
    alsaWorker->moveToThread(alsaThread);
    QObject::connect(alsaThread, &QThread::finished, alsaWorker, &QObject::deleteLater);
    alsaThread->start();

    // Create main window and wire everything
    MainWindow *w = new MainWindow(sip, voip, alsaWorker);
    w->show();

    // Forward SIP logs to VoipCore log (optional)
    QObject::connect(sip, &Sip::sipLog, voip, &VoipCore::logMessage);
    QObject::connect(sip, &Sip::sipError, w, &MainWindow::appendLog);

    // When SIP reports callEstablished, notify VoipCore (if you implement callEstablished emission)
    QObject::connect(sip, &Sip::callEstablished, voip, [voip](const QString & /*callId*/, const QString &remoteUri, const QString &sdp){
        Q_UNUSED(sdp);
        voip->handleMakeCall(remoteUri);
    });

    // Clean shutdown: stop threads and sockets
    QObject::connect(&app, &QCoreApplication::aboutToQuit, [&](){
        // Stop ALSA recording if running
        QMetaObject::invokeMethod(alsaWorker, "handleStopRecording", Qt::QueuedConnection);
        alsaThread->quit();
        if (!alsaThread->wait(2000)) {
            alsaThread->terminate();
            alsaThread->wait();
        }
        sip->stop();
        sip->deleteLater();
        voip->deleteLater();
        w->deleteLater();
    });

    int ret = app.exec();

    // ensure thread cleanup if not already
    if (alsaThread->isRunning()) {
        alsaThread->quit();
        alsaThread->wait();
    }
    delete alsaThread;

    return ret;
}

#include "main.moc"
