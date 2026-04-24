// main.cpp - Screen recorder -> MJPEG AVI (nur Qt5), 30 FPS, tray start/stop, 5s countdown
#include <QApplication>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QAction>
#include <QTimer>
#include <QScreen>
#include <QDateTime>
#include <QDir>
#include <QStandardPaths>
#include <QPixmap>
#include <QPainter>
#include <QFile>
#include <QBuffer>
#include <QDataStream>
#include <QMutex>
#include <QMutexLocker>
#include <QDebug>
#include <QFileInfo>

// Simple tray icon generator
static QIcon iconFromText(const QString &text, const QSize &size = QSize(64,64))
{
    QPixmap pix(size);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(40,40,40,230));
    p.drawEllipse(pix.rect().adjusted(2,2,-2,-2));
    p.setPen(Qt::white);
    QFont f = p.font();
    f.setBold(true);
    f.setPointSize(size.height()/2);
    p.setFont(f);
    p.drawText(pix.rect(), Qt::AlignCenter, text);
    p.end();
    return QIcon(pix);
}

// Simple MJPEG AVI writer (not fully feature-complete, but compatible with players)
class AviWriter : public QObject {
    Q_OBJECT
public:
    AviWriter(QObject *parent = nullptr) : QObject(parent), m_file(nullptr), m_width(0), m_height(0), m_frameCount(0) {}

    ~AviWriter() { close(); }

    bool open(const QString &filePath, int width, int height, int fps = 30) {
        close();
        m_file = new QFile(filePath);
        if (!m_file->open(QIODevice::WriteOnly)) {
            delete m_file; m_file = nullptr;
            return false;
        }
        m_width = width; m_height = height; m_fps = fps; m_frameCount = 0;
        // write placeholder RIFF header, we'll patch sizes on close
        QDataStream out(m_file);
        out.setByteOrder(QDataStream::LittleEndian);

        // RIFF header
        out.writeRawData("RIFF", 4);
        out << quint32(0); // placeholder riff size
        out.writeRawData("AVI ", 4);

        // LIST hdrl
        out.writeRawData("LIST",4);
        out << quint32(0); // list size placeholder
        out.writeRawData("hdrl",4);

        // avih chunk (56 bytes)
        out.writeRawData("avih",4);
        out << quint32(56); // avih chunk size
        quint32 microsecPerFrame = (m_fps>0) ? (1000000 / m_fps) : 33333;
        out << quint32(microsecPerFrame); // dwMicroSecPerFrame
        out << quint32(0); // dwMaxBytesPerSec (we'll leave 0)
        out << quint32(0); // dwPaddingGranularity
        out << quint32(0x10); // dwFlags (hasIndex)
        out << quint32(0); // dwTotalFrames (placeholder)
        out << quint32(0); // dwInitialFrames
        out << quint32(1); // dwStreams
        out << quint32(0); // dwSuggestedBufferSize
        out << quint32(m_width); // dwWidth
        out << quint32(m_height); // dwHeight
        // reserved 4*4
        out << quint32(0) << quint32(0) << quint32(0) << quint32(0);

        // LIST strl
        quint32 strlPos = m_file->pos();
        out.writeRawData("LIST",4);
        out << quint32(0); // strl size placeholder
        out.writeRawData("strl",4);

        // strh (stream header)
        out.writeRawData("strh",4);
        out << quint32(56); // strh size
        out.writeRawData("vids",4); // fccType
        out.writeRawData("MJPG",4); // fccHandler
        out << quint32(0); // dwFlags
        out << quint16(0) << quint16(0); // wPriority, wLanguage (packed as 32bits)
        out << quint32(0); // dwInitialFrames
        out << quint32(1); // dwScale
        out << quint32(m_fps); // dwRate (rate/scale = samples/second)
        out << quint32(0); // dwStart
        out << quint32(0); // dwLength placeholder (frames)
        out << quint32(0); // dwSuggestedBufferSize
        out << quint32(-1); // dwQuality (-1 = default)
        out << quint32(0); // dwSampleSize
        out << quint16(0) << quint16(0); // rcFrame left, top
        out << quint16(m_width) << quint16(m_height); // rcFrame right, bottom

        // strf (bitmapinfoheader)
        out.writeRawData("strf",4);
        out << quint32(40); // BITMAPINFOHEADER size
        out << quint32(40); // biSize
        out << qint32(m_width); // biWidth
        out << qint32(m_height); // biHeight
        out << quint16(1); // biPlanes
        out << quint16(24); // biBitCount (24 for RGB)
        out << quint32(0); // biCompression (0 for BI_RGB, but we claim MJPEG via stream handler)
        out << quint32(0); // biSizeImage
        out << qint32(0) << qint32(0); // biXPelsPerMeter, biYPelsPerMeter
        out << quint32(0) << quint32(0); // biClrUsed, biClrImportant

        // end of strl: we need to patch strl size and hdrl size later; save positions
        m_posAfterHeader = m_file->pos();

        // prepare movi LIST header
        out.writeRawData("LIST",4);
        out << quint32(0); // movi list size placeholder
        out.writeRawData("movi",4);

        // keep track of movi start
        m_moviListPos = m_file->pos() - 4; // points to the size field of movi list

        // Prepare simple index vector; we'll write idx1 chunk on close
        return true;
    }

    bool writeJpegFrame(const QByteArray &jpegData) {
        if (!m_file) return false;
        QMutexLocker locker(&m_mutex);
        QDataStream out(m_file);
        out.setByteOrder(QDataStream::LittleEndian);

        // Each frame chunk: "00dc" chunk (video frame)
        out.writeRawData("00dc",4);
        quint32 sz = quint32(jpegData.size());
        out << sz;
        qint64 posData = m_file->pos();
        // write jpeg bytes
        qint64 written = m_file->write(jpegData);
        // pad to WORD alignment
        if ((sz & 1) == 1) {
            char pad = 0;
            m_file->write(&pad,1);
        }
        // record index entry (simple idx1)
        IndexEntry ie;
        ie.chunkId[0] = '0'; ie.chunkId[1] = '0'; ie.chunkId[2] = 'd'; ie.chunkId[3] = 'c';
        ie.flags = 0x10; // AVIIF_KEYFRAME
        ie.offset = quint32(posData - m_moviListPos - 4); // relative to start of movi data (after 'movi' size)
        ie.size = sz;
        m_index.append(ie);

        m_frameCount++;
        return true;
    }

    void close() {
        if (!m_file) return;
        QMutexLocker locker(&m_mutex);
        QDataStream out(m_file);
        out.setByteOrder(QDataStream::LittleEndian);

        // Write idx1 chunk
        qint64 idxPos = m_file->pos();
        out.writeRawData("idx1",4);
        out << quint32(m_index.size() * 16);
        for (const IndexEntry &ie : qAsConst(m_index)) {
            out.writeRawData(ie.chunkId,4);
            out << quint32(ie.flags);
            out << quint32(ie.offset);
            out << quint32(ie.size);
        }

        qint64 fileEnd = m_file->pos();

        // Patch sizes:
        // RIFF size = file size - 8
        m_file->seek(4);
        out << quint32(quint32(fileEnd - 8));

        // hdrl list size: it starts at byte 12 (RIFF 12) then "LIST" then size at offset 12
        // In our layout hdrl list size field is at pos 12 (4 bytes from start + 4 + 4)
        // but because we didn't track precise offsets for nested lists simply patch by searching is simpler.
        // For robustness, we will patch total frames and stream length in avih/strh fields.

        // Patch dwTotalFrames at avih (offset 56 bytes after start of avih data)
        // avih starts at offset 20 (RIFF(12) + LIST(8)), but to avoid brittle offsets we search for "avih"
        m_file->seek(0);
        QByteArray all = m_file->readAll();
        int avihPos = all.indexOf("avih");
        if (avihPos >= 0) {
            // dwTotalFrames is at avihPos + 8 + 16 (skip id+size + 4 fields: microsec, maxbytes, padding, flags) => offset + 8 + 16 = +24
            int dwTotalFramesPos = avihPos + 8 + 16;
            quint32 frames = quint32(m_frameCount);
            // write into file
            m_file->seek(dwTotalFramesPos);
            out << frames;
        }

        // Patch strh dwLength (find "strh")
        int strhPos = all.indexOf("strh");
        if (strhPos >= 0) {
            int dwLengthPos = strhPos + 8 + 16; // similar offset where dwLength resides in strh (after dwScale/dwRate)
            m_file->seek(dwLengthPos);
            out << quint32(m_frameCount);
        }

        m_file->close();
        delete m_file;
        m_file = nullptr;
    }

    QString filePath() const { return m_path; }
    int frames() const { return m_frameCount; }

private:
    struct IndexEntry { char chunkId[4]; quint32 flags; quint32 offset; quint32 size; };
    QList<IndexEntry> m_index;
    QFile *m_file;
    QString m_path;
    int m_width, m_height, m_fps;
    qint64 m_posAfterHeader;
    qint64 m_moviListPos;
    int m_frameCount;
    QMutex m_mutex;
};

// Recorder using AviWriter
class ScreenRecorder : public QObject {
    Q_OBJECT
public:
    ScreenRecorder(QObject *parent=nullptr) : QObject(parent), m_timer(new QTimer(this)), m_recording(false) {
        m_fps = 30;
        m_intervalMs = 1000 / m_fps;
        m_timer->setInterval(m_intervalMs);
        connect(m_timer, &QTimer::timeout, this, &ScreenRecorder::captureFrame);
    }

    bool isRecording() const { return m_recording; }
    QString outputFile() const { return m_outFile; }
    QString outputDir() const { return m_outDir; }

public slots:
    void prepareOutput() {
        QString base = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
        if (base.isEmpty()) base = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
        if (base.isEmpty()) base = QDir::homePath();
        m_outDir = QDir(base).filePath(QString("ScreenRecord_%1").arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss")));
        QDir().mkpath(m_outDir);
        m_outFile = QDir(m_outDir).filePath(QString("record_%1.avi").arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss")));
    }

    bool start() {
        if (m_recording) return false;
        QScreen *screen = QGuiApplication::primaryScreen();
        if (!screen) return false;
        QSize s = screen->size();
        m_width = s.width();
        m_height = s.height();
        if (!m_writer.open(m_outFile, m_width, m_height, m_fps)) return false;
        m_frameCount = 0;
        m_recording = true;
        m_timer->start();
        emit started(m_outDir, m_outFile);
        return true;
    }

    void stop() {
        if (!m_recording) return;
        m_timer->stop();
        m_writer.close();
        m_recording = false;
        emit stopped(m_outDir, m_outFile, m_frameCount);
    }

signals:
    void started(const QString &outDir, const QString &outFile);
    void stopped(const QString &outDir, const QString &outFile, int frames);

private slots:
    void captureFrame() {
        if (!m_recording) return;
        QScreen *screen = QGuiApplication::primaryScreen();
        if (!screen) { stop(); return; }
        QPixmap pix = screen->grabWindow(0);
        // convert to JPEG in memory
        QByteArray buf;
        QBuffer buffer(&buf);
        buffer.open(QIODevice::WriteOnly);
        pix.toImage().save(&buffer, "JPG", 85); // quality 0-100
        buffer.close();
        // write JPEG chunk into AVI (mjpeg)
        if (m_writer.writeJpegFrame(buf)) {
            m_frameCount++;
        }
    }

private:
    QTimer *m_timer;
    int m_intervalMs;
    int m_fps;
    int m_width, m_height;
    bool m_recording;
    AviWriter m_writer;
    QString m_outDir;
    QString m_outFile;
    int m_frameCount;
};

// Main application with tray and 5s countdown
int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setQuitOnLastWindowClosed(false);

    ScreenRecorder recorder;

    QSystemTrayIcon tray;
    QAction actToggle("Start Aufnahme", &tray);
    QAction actQuit("Beenden", &tray);
    QMenu menu;
    menu.addAction(&actToggle);
    menu.addSeparator();
    menu.addAction(&actQuit);

    tray.setContextMenu(&menu);
    tray.setIcon(iconFromText("o"));
    tray.show();

    QTimer countdownTimer;
    countdownTimer.setInterval(1000);
    int countdownInit = 5;
    int countdownRemaining = 0;

    QObject::connect(&actToggle, &QAction::triggered, [&](){
        if (!recorder.isRecording()) {
            recorder.prepareOutput();
            QString outDir = recorder.outputDir();
            QString previewFile = QFileInfo(recorder.outputFile()).fileName();
            countdownRemaining = countdownInit;
            tray.setToolTip(QString("Start in %1 s\nOrdner: %2\nDatei: %3").arg(countdownRemaining).arg(outDir).arg(previewFile));
            tray.showMessage("Screen Recorder", QString("Aufnahme startet in %1 s\nOrdner: %2\nDatei: %3").arg(countdownRemaining).arg(outDir).arg(previewFile), QSystemTrayIcon::Information, 2500);

            QObject::connect(&countdownTimer, &QTimer::timeout, [&](){
                countdownRemaining--;
                if (countdownRemaining > 0) {
                    tray.setToolTip(QString("Start in %1 s\nOrdner: %2\nDatei: %3").arg(countdownRemaining).arg(recorder.outputDir()).arg(QFileInfo(recorder.outputFile()).fileName()));
                    tray.showMessage("Screen Recorder", QString("Start in %1 s").arg(countdownRemaining), QSystemTrayIcon::Information, 900);
                } else {
                    countdownTimer.stop();
                    bool ok = recorder.start();
                    if (!ok) {
                        tray.showMessage("Screen Recorder", "Fehler beim Starten der Aufnahme", QSystemTrayIcon::Critical);
                        tray.setIcon(iconFromText("o"));
                    } else {
                        tray.setIcon(iconFromText("||"));
                        actToggle.setText("Stoppen");
                        tray.showMessage("Screen Recorder", QString("Aufnahme gestartet\n%1").arg(recorder.outputFile()), QSystemTrayIcon::Information, 3000);
                    }
                }
            });
            countdownTimer.start();
        } else {
            countdownTimer.stop();
            recorder.stop();
            tray.setIcon(iconFromText("o"));
            actToggle.setText("Start Aufnahme");
            tray.setToolTip("Bereit");
        }
    });

    QObject::connect(&actQuit, &QAction::triggered, [&](){
        if (recorder.isRecording()) recorder.stop();
        tray.hide();
        QApplication::quit();
    });

    QObject::connect(&tray, &QSystemTrayIcon::activated, [&](QSystemTrayIcon::ActivationReason reason){
        if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
            actToggle.trigger();
        }
    });

    QObject::connect(&recorder, &ScreenRecorder::started, [&](const QString &dir, const QString &file){
        Q_UNUSED(dir); Q_UNUSED(file);
    });

    QObject::connect(&recorder, &ScreenRecorder::stopped, [&](const QString &dir, const QString &file, int frames){
        tray.showMessage("Screen Recorder", QString("Aufnahme beendet\nDatei: %1\nFrames: %2").arg(file).arg(frames), QSystemTrayIcon::Information, 4000);
        Q_UNUSED(dir);
    });

    return a.exec();
}

#include "main.moc"
