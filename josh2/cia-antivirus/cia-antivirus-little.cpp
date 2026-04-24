/*
  cia-antivirus.cpp
  Single-file Qt5 + libclamav frontend (amalgamated)

  Features:
  - On first run (or if files_to_scan.txt missing) recursively enumerates filesystem from "/"
    into files_to_scan.txt (one path per line), skipping /dev, /proc, /sys.
  - Scanner thread reads files_to_scan.txt sequentially, scans first 64 KiB with libclamav,
    and atomically removes each processed line so scanning can be interrupted/resumed.
  - Tray icon with basic states (update required, scanning, paused, finished OK, finished infected).
  - Autostart registration (~/.config/autostart/cia-antivirus.desktop).
  - DB update via freshclam (QProcess) when DB older than 24h.
  - UI: progress bar + list of scanned files and statuses; infected results shown in HTML dialog
    with "Delete All" and "Cancel" buttons (Delete moves files to quarantine folder).
  - Simple heuristics flags enabled for scanning.
  - Note: This is a compact example. Add robust error handling, icons, logging, and packaging for production.

  Build:
    sudo apt install build-essential cmake qtbase5-dev libqt5widgets5 libclamav-dev
    g++ cia-antivirus.cpp -o cia-antivirus `pkg-config --cflags --libs Qt5Widgets` -lclamav -std=c++17

  License: This example uses libclamav (GPL). Respect licensing when distributing.
*/

#include <QApplication>
#include <QMainWindow>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QAction>
#include <QProgressBar>
#include <QListWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QThread>
#include <QMutex>
#include <QWaitCondition>
#include <QFile>
#include <QTextStream>
#include <QTemporaryFile>
#include <QDirIterator>
#include <QDir>
#include <QDateTime>
#include <QProcess>
#include <QMessageBox>
#include <QDesktopServices>
#include <QUrl>
#include <QFileInfo>
#include <QStandardPaths>
#include <QStyle>
#include <QIcon>
#include <QLabel>
#include <QDialog>
#include <QTextBrowser>
#include <QTimer>
#include <QDebug>

extern "C" {
#include <clamav.h>
}

static const QString LIST_FILE = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/files_to_scan.txt";
static const QString QUARANTINE_DIR = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/quarantine";
static const QString AUTOSTART_DESKTOP = QDir::homePath() + "/.config/autostart/cia-antivirus.desktop";

class Scanner : public QThread {
    Q_OBJECT
public:
    explicit Scanner(const QString &listFile, QObject *parent = nullptr)
        : QThread(parent), m_listFile(listFile) {}

    void run() override {
        // Initialize libclamav once per thread
        cl_init(CL_INIT_DEFAULT);
        struct cl_engine *engine = cl_engine_new();
        unsigned int sigs = 0;
        const char *dbdir = cl_retdbdir();
        int r = cl_load(dbdir, engine, &sigs, CL_DB_STDOPT);
        if (r != CL_SUCCESS) {
            emit errorOccurred(QString("Failed to load ClamAV DB: %1").arg(r));
            cl_engine_free(engine);
            return;
        }
        cl_engine_compile(engine);

        while (true) {
            {
                QMutexLocker locker(&m_mutex);
                if (m_stopRequested) break;
                while (m_pauseRequested && !m_stopRequested) {
                    m_pauseCond.wait(&m_mutex);
                }
                if (m_stopRequested) break;
            }

            QString path = readFirstLine();
            if (path.isEmpty()) {
                // nothing left
                emit finishedScanning();
                break;
            }

            emit fileScanned(path, "Scanning");
            QString virus;
            bool infected = scanBufferWithClam(path, virus, engine);
            if (infected) {
                emit fileScanned(path, "INFECTED: " + virus);
                emit infectedFound(path, virus);
            } else {
                emit fileScanned(path, "OK");
            }

            // update progress
            int remaining = countLines();
            emit progressUpdated(remaining);

            // remove first line atomically
            removeFirstLineAtomically();
        }

        cl_engine_free(engine);
    }

    void pause() {
        QMutexLocker locker(&m_mutex);
        m_pauseRequested = true;
    }
    void resume() {
        QMutexLocker locker(&m_mutex);
        m_pauseRequested = false;
        m_pauseCond.wakeAll();
    }
    void stop() {
        QMutexLocker locker(&m_mutex);
        m_stopRequested = true;
        m_pauseCond.wakeAll();
    }

signals:
    void fileScanned(const QString &path, const QString &status);
    void infectedFound(const QString &path, const QString &virusName);
    void progressUpdated(int remaining);
    void finishedScanning();
    void errorOccurred(const QString &msg);

private:
    QString m_listFile;
    bool m_pauseRequested = false;
    bool m_stopRequested = false;
    QWaitCondition m_pauseCond;
    QMutex m_mutex;

    QString readFirstLine() {
        QFile f(m_listFile);
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return QString();
        QTextStream in(&f);
        while (!in.atEnd()) {
            QString l = in.readLine().trimmed();
            if (!l.isEmpty()) {
                f.close();
                return l;
            }
        }
        f.close();
        return QString();
    }

    int countLines() {
        QFile f(m_listFile);
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return 0;
        QTextStream in(&f);
        int c = 0;
        while (!in.atEnd()) {
            QString l = in.readLine().trimmed();
            if (!l.isEmpty()) ++c;
        }
        f.close();
        return c;
    }

    void removeFirstLineAtomically() {
        QFile inFile(m_listFile);
        if (!inFile.open(QIODevice::ReadOnly | QIODevice::Text)) return;
        QTemporaryFile tmp;
        tmp.setAutoRemove(false);
        if (!tmp.open()) {
            inFile.close();
            return;
        }
        QTextStream in(&inFile);
        QTextStream out(&tmp);
        bool first = true;
        while (!in.atEnd()) {
            QString line = in.readLine();
            if (first) { first = false; continue; }
            out << line << "\n";
        }
        inFile.close();
        tmp.flush();
        tmp.close();
        QString tmpPath = tmp.fileName();
        QFile::remove(m_listFile + ".bak");
        QFile::rename(m_listFile, m_listFile + ".bak");
        QFile::remove(m_listFile);
        QFile::rename(tmpPath, m_listFile);
        QFile::remove(m_listFile + ".bak");
    }

    bool scanBufferWithClam(const QString &path, QString &virusName, struct cl_engine *engine) {
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly)) {
            return false;
        }
        QByteArray buf = f.read(65536); // first 64 KiB
        f.close();
        if (buf.isEmpty()) return false;

        const unsigned char *data = reinterpret_cast<const unsigned char*>(buf.constData());
        char *virname = nullptr;
        unsigned int virnum = 0;
        int scanres = cl_scanbuffer(data, (unsigned long)buf.size(), &virname, &virnum, engine, CL_SCAN_STDOPT | CL_SCAN_HEURISTIC);
        bool infected = false;
        if (scanres == CL_VIRUS) {
            infected = true;
            if (virname) {
                virusName = QString::fromUtf8(virname);
                free(virname);
            } else {
                virusName = "Unknown";
            }
        }
        return infected;
    }
};

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow() {
        setWindowTitle("CIA Antivirus");
        resize(800, 600);

        QWidget *central = new QWidget;
        QVBoxLayout *vlay = new QVBoxLayout;

        m_progress = new QProgressBar;
        m_progress->setRange(0, 100);
        m_progress->setValue(0);

        m_list = new QListWidget;

        QHBoxLayout *hl = new QHBoxLayout;
        m_startBtn = new QPushButton("Start Scan");
        m_pauseBtn = new QPushButton("Pause");
        m_updateBtn = new QPushButton("Update DB");
        m_quitBtn = new QPushButton("Quit");

        hl->addWidget(m_startBtn);
        hl->addWidget(m_pauseBtn);
        hl->addWidget(m_updateBtn);
        hl->addStretch();
        hl->addWidget(m_quitBtn);

        vlay->addWidget(m_progress);
        vlay->addWidget(m_list);
        vlay->addLayout(hl);
        central->setLayout(vlay);
        setCentralWidget(central);

        // Tray
        tray = new QSystemTrayIcon(this);
        QIcon icon = style()->standardIcon(QStyle::SP_ComputerIcon);
        tray->setIcon(icon);
        tray->setToolTip("CIA Antivirus");
        QMenu *trayMenu = new QMenu;
        QAction *showAct = trayMenu->addAction("Show");
        QAction *pauseAct = trayMenu->addAction("Pause/Resume");
        QAction *updateAct = trayMenu->addAction("Update DB");
        QAction *quitAct = trayMenu->addAction("Quit");
        tray->setContextMenu(trayMenu);
        tray->show();

        connect(showAct, &QAction::triggered, this, &MainWindow::showNormal);
        connect(quitAct, &QAction::triggered, qApp, &QApplication::quit);
        connect(pauseAct, &QAction::triggered, this, &MainWindow::togglePause);
        connect(updateAct, &QAction::triggered, this, &MainWindow::startUpdate);

        connect(tray, &QSystemTrayIcon::activated, this, &MainWindow::trayActivated);

        connect(m_startBtn, &QPushButton::clicked, this, &MainWindow::startScan);
        connect(m_pauseBtn, &QPushButton::clicked, this, &MainWindow::togglePause);
        connect(m_updateBtn, &QPushButton::clicked, this, &MainWindow::startUpdate);
        connect(m_quitBtn, &QPushButton::clicked, qApp, &QApplication::quit);

        // Ensure app data dir exists
        QDir().mkpath(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
        QDir().mkpath(QUARANTINE_DIR);

        // Autostart
        ensureAutostart();

        // If list missing, generate
        if (!QFile::exists(LIST_FILE) || QFile(LIST_FILE).size() == 0) {
            generateFileList("/");
        }

        // Setup scanner
        scanner = new Scanner(LIST_FILE, this);
        connect(scanner, &Scanner::fileScanned, this, &MainWindow::onFileScanned);
        connect(scanner, &Scanner::infectedFound, this, &MainWindow::onInfectedFound);
        connect(scanner, &Scanner::progressUpdated, this, &MainWindow::onProgressUpdated);
        connect(scanner, &Scanner::finishedScanning, this, &MainWindow::onFinishedScanning);
        connect(scanner, &Scanner::errorOccurred, this, &MainWindow::onScannerError);

        // Update check timer
        QTimer::singleShot(2000, this, &MainWindow::checkDbAgeAndMaybeUpdate);
    }

    ~MainWindow() {
        if (scanner && scanner->isRunning()) {
            scanner->stop();
            scanner->wait();
        }
    }

private slots:
    void startScan() {
        if (!scanner->isRunning()) {
            m_list->clear();
            m_progress->setValue(0);
            scanner->start();
            tray->setIcon(style()->standardIcon(QStyle::SP_DriveHDIcon));
        }
    }

    void togglePause() {
        if (!scanner->isRunning()) return;
        if (!m_paused) {
            scanner->pause();
            m_paused = true;
            m_pauseBtn->setText("Resume");
            tray->setIcon(style()->standardIcon(QStyle::SP_MediaPause));
        } else {
            scanner->resume();
            m_paused = false;
            m_pauseBtn->setText("Pause");
            tray->setIcon(style()->standardIcon(QStyle::SP_DriveHDIcon));
        }
    }

    void startUpdate() {
        // Run freshclam and show simple dialog with output
        QProcess *p = new QProcess(this);
        QString prog = "freshclam";
        QStringList args;
        QDialog *dlg = new QDialog(this);
        dlg->setWindowTitle("Updating ClamAV DB");
        QVBoxLayout *lay = new QVBoxLayout;
        QTextBrowser *out = new QTextBrowser;
        QPushButton *closeBtn = new QPushButton("Close");
        lay->addWidget(out);
        lay->addWidget(closeBtn);
        dlg->setLayout(lay);
        connect(closeBtn, &QPushButton::clicked, dlg, &QDialog::accept);
        connect(p, &QProcess::readyReadStandardOutput, [p, out]() {
            out->append(QString::fromLocal8Bit(p->readAllStandardOutput()));
        });
        connect(p, &QProcess::readyReadStandardError, [p, out]() {
            out->append(QString::fromLocal8Bit(p->readAllStandardError()));
        });
        connect(p, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), [dlg](int, QProcess::ExitStatus) {
            // leave dialog open for user to close
        });
        p->start(prog, args);
        dlg->exec();
        p->deleteLater();
    }

    void onFileScanned(const QString &path, const QString &status) {
        m_list->addItem(path + " — " + status);
        m_list->scrollToBottom();
    }

    void onInfectedFound(const QString &path, const QString &virus) {
        m_infected.append(qMakePair(path, virus));
    }

    void onProgressUpdated(int remaining) {
        int total = initialCount > 0 ? initialCount : remaining;
        int done = total - remaining;
        int pct = total > 0 ? (done * 100 / total) : 100;
        m_progress->setValue(pct);
    }

    void onFinishedScanning() {
        if (m_infected.isEmpty()) {
            tray->setIcon(style()->standardIcon(QStyle::SP_DialogApplyButton));
            QMessageBox::information(this, "Scan Complete", "No virus found!");
        } else {
            tray->setIcon(style()->standardIcon(QStyle::SP_MessageBoxCritical));
            showInfectedDialog();
        }
    }

    void onScannerError(const QString &msg) {
        QMessageBox::warning(this, "Scanner Error", msg);
    }

    void trayActivated(QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger) {
            // toggle pause/resume
            togglePause();
        }
    }

    void checkDbAgeAndMaybeUpdate() {
        // Check timestamp of signature files in cl_retdbdir()
        const char *dbdir = cl_retdbdir();
        if (!dbdir) return;
        QDir d(QString::fromUtf8(dbdir));
        if (!d.exists()) return;
        QFileInfoList files = d.entryInfoList(QDir::Files, QDir::Time);
        if (files.isEmpty()) return;
        QFileInfo newest = files.first();
        QDateTime then = newest.lastModified();
        if (then.secsTo(QDateTime::currentDateTime()) > 24*3600) {
            // ask user to update
            if (QMessageBox::question(this, "Update DB", "Virus DB older than 24h. Update now?") == QMessageBox::Yes) {
                startUpdate();
            }
        }
    }

private:
    QProgressBar *m_progress;
    QListWidget *m_list;
    QPushButton *m_startBtn;
    QPushButton *m_pauseBtn;
    QPushButton *m_updateBtn;
    QPushButton *m_quitBtn;
    QSystemTrayIcon *tray;
    Scanner *scanner = nullptr;
    bool m_paused = false;
    int initialCount = 0;
    QVector<QPair<QString, QString>> m_infected;

    void ensureAutostart() {
        QDir().mkpath(QFileInfo(AUTOSTART_DESKTOP).absolutePath());
        if (!QFile::exists(AUTOSTART_DESKTOP)) {
            QFile f(AUTOSTART_DESKTOP);
            if (f.open(QIODevice::WriteOnly | QIODevice::Text)) {
                QTextStream out(&f);
                out << "[Desktop Entry]\n";
                out << "Type=Application\n";
                out << "Name=CIA Antivirus\n";
                out << "Exec=" << QCoreApplication::applicationFilePath() << "\n";
                out << "X-GNOME-Autostart-enabled=true\n";
                f.close();
            }
        }
    }

    void generateFileList(const QString &startPath) {
        QFile f(LIST_FILE);
        QDir().mkpath(QFileInfo(LIST_FILE).absolutePath());
        if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) return;
        QTextStream out(&f);
        QDirIterator it(startPath, QDir::AllEntries | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
        QStringList skip = {"/dev", "/proc", "/sys"};
        while (it.hasNext()) {
            QString p = it.next();
            bool skipThis = false;
            for (const QString &s : skip) {
                if (p == s || p.startsWith(s + "/")) { skipThis = true; break; }
            }
            if (skipThis) {
                it.skipCurrentDirectory();
                continue;
            }
            QFileInfo fi(p);
            if (fi.isFile()) {
                out << p << "\n";
            }
        }
        f.close();
        initialCount = countLinesInFile(LIST_FILE);
    }

    int countLinesInFile(const QString &filePath) {
        QFile f(filePath);
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return 0;
        QTextStream in(&f);
        int c = 0;
        while (!in.atEnd()) {
            QString l = in.readLine().trimmed();
            if (!l.isEmpty()) ++c;
        }
        f.close();
        return c;
    }

    void showInfectedDialog() {
        QDialog dlg(this);
        dlg.setWindowTitle("Infected Files Found");
        QVBoxLayout *lay = new QVBoxLayout;
        QTextBrowser *tb = new QTextBrowser;
        for (auto &p : m_infected) {
            QString path = p.first;
            QString virus = p.second;
            QString vtUrl = QString("https://www.virustotal.com/gui/search/%1").arg(QUrl::toPercentEncoding(virus));
            tb->append(QString("<b>%1</b> — %2<br><a href=\"%3\">Details</a><hr>").arg(path.toHtmlEscaped(), virus.toHtmlEscaped(), vtUrl));
        }
        QHBoxLayout *hl = new QHBoxLayout;
        QPushButton *delBtn = new QPushButton("Delete All");
        QPushButton *cancelBtn = new QPushButton("Cancel");
        hl->addStretch();
        hl->addWidget(delBtn);
        hl->addWidget(cancelBtn);
        lay->addWidget(tb);
        lay->addLayout(hl);
        dlg.setLayout(lay);
        connect(cancelBtn, &QPushButton::clicked, &dlg, &QDialog::reject);
        connect(delBtn, &QPushButton::clicked, [&]() {
            // Move infected files to quarantine
            for (auto &p : m_infected) {
                QString path = p.first;
                QFileInfo fi(path);
                if (fi.exists() && fi.isFile()) {
                    QString dest = QUARANTINE_DIR + "/" + fi.fileName() + "." + QString::number(QDateTime::currentSecsSinceEpoch());
                    QFile::rename(path, dest);
                }
            }
            QMessageBox::information(this, "Deleted", "Infected files moved to quarantine.");
            dlg.accept();
        });
        dlg.exec();
    }
};

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);

    // Ensure libclamav initialized for cl_retdbdir() usage
    cl_init(CL_INIT_DEFAULT);

    MainWindow w;
    w.show();

    return a.exec();
}

#include "cia-antivirus.moc"

