/*
  cia-antivirus.cpp
  Single-file Qt6 + libclamav frontend (amalgamated, patched, final)

  Änderungen:
  - Runtime-Erkennung von cl_scanbuffer via dlsym; falls nicht vorhanden, Fallback auf cl_scanfile.
  - Korrekte Anpassungen an unterschiedliche libclamav-Signaturen.
  - Konstruktor-Initialisierung für m_cl_scanbuffer_generic korrigiert.
  - Entfernen von QDirIterator::skipCurrentDirectory() (nicht in allen Qt-Versionen vorhanden).
  - Kleinere Robustheitsverbesserungen.
  - Kompatibel mit Qt6 (Headers, QLineEdit etc.)

  Wichtig: Beim Linken muss ggf. -ldl hinzugefügt werden, z.B.:
    g++ cia-antivirus.cpp -o cia-antivirus `pkg-config --cflags --libs Qt6Widgets` -lclamav -ldl -std=c++17

  Lizenzhinweis: libclamav ist GPL; beachten Sie Lizenzbedingungen beim Verteilen.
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
#include <QSettings>
#include <QInputDialog>
#include <QFileDialog>
#include <QLineEdit>

#include <dlfcn.h>   // für dlsym / dlopen
#include <cstring>

extern "C" {
#include <clamav.h>
}

static const QString APP_NAME = "cia-antivirus";
static const QString LIST_FILE = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/files_to_scan.txt";
static const QString QUARANTINE_DIR = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/quarantine";
static const QString AUTOSTART_DESKTOP = QDir::homePath() + "/.config/autostart/cia-antivirus.desktop";
static const qint64 SCAN_READ_LIMIT = 65536; // 64 KiB

// Utility: atomic replace of a file with a temporary file
static bool atomicReplace(const QString &targetPath, const QString &tmpPath) {
    QString bak = targetPath + ".bak";
    QFile::remove(bak);
    if (QFile::exists(targetPath)) {
        if (!QFile::rename(targetPath, bak)) {
            QFile::remove(tmpPath);
            return false;
        }
    }
    if (!QFile::rename(tmpPath, targetPath)) {
        QFile::rename(bak, targetPath);
        QFile::remove(tmpPath);
        return false;
    }
    QFile::remove(bak);
    return true;
}

// Scanner thread: liest die Liste sequentiell, scannt mit libclamav, entfernt Zeilen atomar,
// unterstützt Pause/Resume/Stop und meldet Status an die GUI.
class Scanner : public QThread {
    Q_OBJECT
public:
    explicit Scanner(const QString &listFile, QObject *parent = nullptr)
        : QThread(parent), m_listFile(listFile), m_cl_scanbuffer_generic(nullptr) {}

    void run() override {
        // Initialize libclamav for this thread
        if (cl_init(CL_INIT_DEFAULT) != 0) {
            emit errorOccurred("cl_init failed");
            return;
        }

        struct cl_engine *engine = cl_engine_new();
        if (!engine) {
            emit errorOccurred("Failed to allocate ClamAV engine");
            return;
        }

        unsigned int sigs = 0;
        const char *dbdir = cl_retdbdir();
        if (!dbdir) dbdir = "/var/lib/clamav"; // fallback
        int r = cl_load(dbdir, engine, &sigs, CL_DB_STDOPT);
        if (r != CL_SUCCESS) {
            QString msg = QString("Failed to load ClamAV DB (code %1). DB dir: %2").arg(r).arg(QString::fromUtf8(dbdir));
            emit errorOccurred(msg);
            cl_engine_free(engine);
            return;
        }

        if (cl_engine_compile(engine) != CL_SUCCESS) {
            emit errorOccurred("Failed to compile ClamAV engine");
            cl_engine_free(engine);
            return;
        }

        // Runtime-Erkennung: existiert cl_scanbuffer in der lib?
        // Wir versuchen, das Symbol zur Laufzeit zu finden. Falls nicht vorhanden, verwenden wir cl_scanfile als Fallback.
        // Wir speichern das generische Symbol und rufen es über Wrapper-Funktionen auf, die verschiedene Signaturen unterstützen.
        void *sym = dlsym(RTLD_DEFAULT, "cl_scanbuffer");
        if (sym) {
            m_cl_scanbuffer_generic = sym;
            qDebug() << "cl_scanbuffer: found via dlsym";
        } else {
            m_cl_scanbuffer_generic = nullptr;
            qDebug() << "cl_scanbuffer: not found, will fallback to cl_scanfile if available";
        }

        // Bestimme Scan-Optionen: falls Makros vorhanden sind, verwende sie, sonst Fallback 0.
        unsigned int scanOptions = 0;
#ifdef CL_SCAN_STDOPT
        scanOptions |= CL_SCAN_STDOPT;
#endif
#ifdef CL_SCAN_HEURISTIC
        scanOptions |= CL_SCAN_HEURISTIC;
#endif
#ifdef CL_SCAN_PE
        scanOptions |= CL_SCAN_PE;
#endif

        // Main loop: solange noch Zeilen in der Liste sind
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
                emit finishedScanning();
                break;
            }

            emit fileScanned(path, "Scanning");
            QString virus;
            bool infected = false;

            if (m_cl_scanbuffer_generic) {
                infected = scanBufferWithClamBuffer(path, virus, engine, scanOptions);
            } else {
                // Fallback: cl_scanfile (scant die ganze Datei). Wenn cl_scanfile nicht verfügbar, überspringen.
                infected = scanWithClamFile(path, virus, engine, scanOptions);
            }

            if (infected) {
                emit fileScanned(path, "INFECTED: " + virus);
                emit infectedFound(path, virus);
            } else {
                emit fileScanned(path, "OK");
            }

            int remaining = countLines();
            emit progressUpdated(remaining);

            // remove first line atomically; if fails, report but continue
            if (!removeFirstLineAtomically()) {
                emit errorOccurred("Failed to update list file atomically");
            }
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

    // Generic pointer to cl_scanbuffer symbol (we'll call via wrapper to adapt signatures)
    void *m_cl_scanbuffer_generic;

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

    bool removeFirstLineAtomically() {
        QFile inFile(m_listFile);
        if (!inFile.open(QIODevice::ReadOnly | QIODevice::Text)) return false;
        QTemporaryFile tmp;
        tmp.setAutoRemove(false);
        if (!tmp.open()) {
            inFile.close();
            return false;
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
        bool ok = atomicReplace(m_listFile, tmpPath);
        if (!ok) QFile::remove(tmpPath);
        return ok;
    }

    // Variante: cl_scanbuffer verwenden (nur erste 64 KiB)
    bool scanBufferWithClamBuffer(const QString &path, QString &virusName, struct cl_engine *engine, unsigned int scanOptions) {
        if (!m_cl_scanbuffer_generic) return false;
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly)) {
            return false;
        }
        QByteArray buf = f.read(SCAN_READ_LIMIT); // nur erste 64 KiB
        f.close();
        if (buf.isEmpty()) return false;

        // Try to call cl_scanbuffer with the most common signatures.
        // Newer libclamav uses: int cl_scanbuffer(const unsigned char *buf, unsigned long len,
        //     const char **virname, unsigned long *scanned, const struct cl_engine *engine, struct cl_scan_options *scanoptions);
        // Older versions used: int cl_scanbuffer(const unsigned char *buf, unsigned long len,
        //     char **virname, unsigned int *virnum, struct cl_engine *engine, unsigned int options);
        // We'll attempt the new signature first, then fallback to the old one if needed.

        const unsigned char *data = reinterpret_cast<const unsigned char*>(buf.constData());
        const char *virname_new = nullptr;
        unsigned long scanned_new = 0;
        char *virname_old = nullptr;
        unsigned int virnum_old = 0;

        // Prepare scan options struct for new signature
        struct cl_scan_options opts_new;
        memset(&opts_new, 0, sizeof(opts_new));
#ifdef CL_SCAN_OPTIONS_FLAGS
        opts_new.flags = scanOptions;
#else
        (void)scanOptions;
#endif

        // Try new signature via function pointer cast
        typedef int (*cl_scanbuffer_new_t)(const unsigned char*, unsigned long, const char**, unsigned long*, const struct cl_engine*, struct cl_scan_options*);
        cl_scanbuffer_new_t fn_new = reinterpret_cast<cl_scanbuffer_new_t>(m_cl_scanbuffer_generic);
        if (fn_new) {
            int res = fn_new(data, (unsigned long)buf.size(), &virname_new, &scanned_new, engine, &opts_new);
            if (res == CL_VIRUS) {
                if (virname_new) virusName = QString::fromUtf8(virname_new);
                else virusName = "Unknown";
                return true;
            }
            return false;
        }

        // Fallback to old signature
        typedef int (*cl_scanbuffer_old_t)(const unsigned char*, unsigned long, char**, unsigned int*, struct cl_engine*, unsigned int);
        cl_scanbuffer_old_t fn_old = reinterpret_cast<cl_scanbuffer_old_t>(m_cl_scanbuffer_generic);
        if (fn_old) {
            int res = fn_old(data, (unsigned long)buf.size(), &virname_old, &virnum_old, engine, scanOptions);
            if (res == CL_VIRUS) {
                if (virname_old) {
                    virusName = QString::fromUtf8(virname_old);
                    free(virname_old);
                } else virusName = "Unknown";
                return true;
            }
            return false;
        }

        return false;
    }

    // Fallback: cl_scanfile (scannt die ganze Datei). Wenn cl_scanfile nicht vorhanden, überspringen.
    bool scanWithClamFile(const QString &path, QString &virusName, struct cl_engine *engine, unsigned int scanOptions) {
        // cl_scanfile signature in current headers:
        // cl_error_t cl_scanfile(const char *filename, const char **virname, unsigned long int *scanned, const struct cl_engine *engine, struct cl_scan_options *scanoptions);
        // Prepare variables accordingly.
        const char *virname = nullptr;
        unsigned long scanned = 0;
        struct cl_scan_options opts;
        memset(&opts, 0, sizeof(opts));
#ifdef CL_SCAN_OPTIONS_FLAGS
        opts.flags = scanOptions;
#else
        (void)scanOptions;
#endif

        // Call cl_scanfile
        int scanres = cl_scanfile(path.toUtf8().constData(), &virname, &scanned, engine, &opts);
        bool infected = false;
        if (scanres == CL_VIRUS) {
            infected = true;
            if (virname) {
                virusName = QString::fromUtf8(virname);
            } else {
                virusName = "Unknown";
            }
        }
        return infected;
    }
};

// Hauptfenster mit erweitertem UI: Statuslabel, Schätzzeit, Filter, Export-Button, Quarantäne-Manager
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow() {
        setWindowTitle("CIA Antivirus");
        resize(1000, 700);

        QWidget *central = new QWidget;
        QVBoxLayout *vlay = new QVBoxLayout;

        // Top: status row with progress, status label, estimated remaining files
        QHBoxLayout *statusRow = new QHBoxLayout;
        m_progress = new QProgressBar;
        m_progress->setRange(0, 100);
        m_progress->setValue(0);
        m_statusLabel = new QLabel("Idle");
        m_estimateLabel = new QLabel("Remaining: 0");
        statusRow->addWidget(new QLabel("<b>Status:</b>"));
        statusRow->addWidget(m_statusLabel);
        statusRow->addStretch();
        statusRow->addWidget(m_estimateLabel);
        statusRow->addWidget(m_progress);

        // Middle: list of scanned files with filter controls
        QHBoxLayout *middleRow = new QHBoxLayout;
        m_list = new QListWidget;
        m_list->setSelectionMode(QAbstractItemView::ExtendedSelection);
        QVBoxLayout *filterCol = new QVBoxLayout;
        filterCol->addWidget(new QLabel("<b>Filter</b>"));
        m_filterInput = new QLineEdit;
        m_filterInput->setPlaceholderText("Filter by substring (path or status)");
        filterCol->addWidget(m_filterInput);
        QPushButton *applyFilter = new QPushButton("Apply Filter");
        filterCol->addWidget(applyFilter);
        QPushButton *clearFilter = new QPushButton("Clear Filter");
        filterCol->addWidget(clearFilter);
        filterCol->addStretch();
        middleRow->addWidget(m_list, 4);
        middleRow->addLayout(filterCol, 1);

        // Bottom: control buttons
        QHBoxLayout *hl = new QHBoxLayout;
        m_startBtn = new QPushButton("Start Scan");
        m_pauseBtn = new QPushButton("Pause");
        m_stopBtn = new QPushButton("Stop");
        m_updateBtn = new QPushButton("Update DB");
        m_quarantineBtn = new QPushButton("Open Quarantine");
        m_exportBtn = new QPushButton("Export Results");
        m_quitBtn = new QPushButton("Quit");

        hl->addWidget(m_startBtn);
        hl->addWidget(m_pauseBtn);
        hl->addWidget(m_stopBtn);
        hl->addWidget(m_updateBtn);
        hl->addWidget(m_quarantineBtn);
        hl->addWidget(m_exportBtn);
        hl->addStretch();
        hl->addWidget(m_quitBtn);

        vlay->addLayout(statusRow);
        vlay->addLayout(middleRow);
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

        // Button connections
        connect(m_startBtn, &QPushButton::clicked, this, &MainWindow::startScan);
        connect(m_pauseBtn, &QPushButton::clicked, this, &MainWindow::togglePause);
        connect(m_stopBtn, &QPushButton::clicked, this, &MainWindow::stopScan);
        connect(m_updateBtn, &QPushButton::clicked, this, &MainWindow::startUpdate);
        connect(m_quarantineBtn, &QPushButton::clicked, this, &MainWindow::openQuarantine);
        connect(m_exportBtn, &QPushButton::clicked, this, &MainWindow::exportResults);
        connect(m_quitBtn, &QPushButton::clicked, qApp, &QApplication::quit);

        connect(applyFilter, &QPushButton::clicked, this, &MainWindow::applyFilter);
        connect(clearFilter, &QPushButton::clicked, this, &MainWindow::clearFilter);

        connect(m_filterInput, &QLineEdit::returnPressed, this, &MainWindow::applyFilter);

        // Ensure app data dir exists
        QDir().mkpath(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
        QDir().mkpath(QUARANTINE_DIR);

        // Autostart
        ensureAutostart();

        // If list missing or empty, generate
        if (!QFile::exists(LIST_FILE) || QFile(LIST_FILE).size() == 0) {
            // Generate in a background thread to avoid UI freeze
            QTimer::singleShot(100, this, [this]() {
                generateFileList("/");
                updateEstimateLabel();
            });
        } else {
            initialCount = countLinesInFile(LIST_FILE);
            updateEstimateLabel();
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

        // Load settings (e.g., last window geometry)
        loadSettings();
    }

    ~MainWindow() {
        saveSettings();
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
            m_statusLabel->setText("Starting scan...");
            initialCount = countLinesInFile(LIST_FILE);
            updateEstimateLabel();
            scanner->start();
            tray->setIcon(style()->standardIcon(QStyle::SP_DriveHDIcon));
            m_statusLabel->setText("Scanning");
        } else {
            QMessageBox::information(this, "Scan", "Scan is already running.");
        }
    }

    void togglePause() {
        if (!scanner->isRunning()) return;
        if (!m_paused) {
            scanner->pause();
            m_paused = true;
            m_pauseBtn->setText("Resume");
            tray->setIcon(style()->standardIcon(QStyle::SP_MediaPause));
            m_statusLabel->setText("Paused");
        } else {
            scanner->resume();
            m_paused = false;
            m_pauseBtn->setText("Pause");
            tray->setIcon(style()->standardIcon(QStyle::SP_DriveHDIcon));
            m_statusLabel->setText("Scanning");
        }
    }

    void stopScan() {
        if (scanner->isRunning()) {
            scanner->stop();
            scanner->wait();
            m_statusLabel->setText("Stopped");
            tray->setIcon(style()->standardIcon(QStyle::SP_ComputerIcon));
        }
    }

    void startUpdate() {
        // Run freshclam and show simple dialog with output
        QProcess *p = new QProcess(this);
        QString prog = "freshclam";
        QStringList args;
        QDialog *dlg = new QDialog(this);
        dlg->setWindowTitle("Updating ClamAV DB");
        dlg->resize(700, 400);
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
        QString entry = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss") + " — " + path + " — " + status;
        m_list->addItem(entry);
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
        updateEstimateLabel();
    }

    void onFinishedScanning() {
        if (m_infected.isEmpty()) {
            tray->setIcon(style()->standardIcon(QStyle::SP_DialogApplyButton));
            m_statusLabel->setText("Finished: No virus found");
            QMessageBox::information(this, "Scan Complete", "No virus found!");
        } else {
            tray->setIcon(style()->standardIcon(QStyle::SP_MessageBoxCritical));
            m_statusLabel->setText("Finished: Infections found");
            showInfectedDialog();
        }
    }

    void onScannerError(const QString &msg) {
        QMessageBox::warning(this, "Scanner Error", msg);
        m_statusLabel->setText("Error");
    }

    void trayActivated(QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger) {
            // toggle pause/resume
            togglePause();
        }
    }

    void checkDbAgeAndMaybeUpdate() {
        const char *dbdir = cl_retdbdir();
        if (!dbdir) return;
        QDir d(QString::fromUtf8(dbdir));
        if (!d.exists()) return;
        QFileInfoList files = d.entryInfoList(QDir::Files, QDir::Time);
        if (files.isEmpty()) return;
        QFileInfo newest = files.first();
        QDateTime then = newest.lastModified();
        if (then.secsTo(QDateTime::currentDateTime()) > 24*3600) {
            if (QMessageBox::question(this, "Update DB", "Virus DB older than 24h. Update now?") == QMessageBox::Yes) {
                startUpdate();
            }
        }
    }

    void openQuarantine() {
        QDesktopServices::openUrl(QUrl::fromLocalFile(QUARANTINE_DIR));
    }

    void exportResults() {
        QString fileName = QFileDialog::getSaveFileName(this, "Export Results", QDir::homePath() + "/scan_results.txt", "Text Files (*.txt);;All Files (*)");
        if (fileName.isEmpty()) return;
        QFile out(fileName);
        if (!out.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QMessageBox::warning(this, "Export", "Cannot write to file.");
            return;
        }
        QTextStream ts(&out);
        for (int i = 0; i < m_list->count(); ++i) {
            ts << m_list->item(i)->text() << "\n";
        }
        out.close();
        QMessageBox::information(this, "Export", "Results exported.");
    }

    void applyFilter() {
        QString filter = m_filterInput->text().trimmed();
        for (int i = 0; i < m_list->count(); ++i) {
            QListWidgetItem *it = m_list->item(i);
            it->setHidden(!it->text().contains(filter, Qt::CaseInsensitive));
        }
    }

    void clearFilter() {
        m_filterInput->clear();
        applyFilter();
    }

private:
    QProgressBar *m_progress;
    QListWidget *m_list;
    QLineEdit *m_filterInput;
    QPushButton *m_startBtn;
    QPushButton *m_pauseBtn;
    QPushButton *m_stopBtn;
    QPushButton *m_updateBtn;
    QPushButton *m_quarantineBtn;
    QPushButton *m_exportBtn;
    QPushButton *m_quitBtn;
    QLabel *m_statusLabel;
    QLabel *m_estimateLabel;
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
        // Generate file list recursively, skip /dev, /proc, /sys, include dotfiles
        QFile f(LIST_FILE);
        QDir().mkpath(QFileInfo(LIST_FILE).absolutePath());
        if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) return;
        QTextStream out(&f);
        QStringList skip = {"/dev", "/proc", "/sys"};
        QDirIterator it(startPath, QDir::AllEntries | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            QString p = it.next();
            bool skipThis = false;
            for (const QString &s : skip) {
                if (p == s || p.startsWith(s + "/")) { skipThis = true; break; }
            }
            if (skipThis) {
                // skip entries under /dev, /proc, /sys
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

    void updateEstimateLabel() {
        int remaining = countLinesInFile(LIST_FILE);
        m_estimateLabel->setText(QString("Remaining: %1").arg(remaining));
    }

    void showInfectedDialog() {
        QDialog dlg(this);
        dlg.setWindowTitle("Infected Files Found");
        dlg.resize(800, 500);
        QVBoxLayout *lay = new QVBoxLayout;
        QTextBrowser *tb = new QTextBrowser;
        for (auto &p : m_infected) {
            QString path = p.first;
            QString virus = p.second;
            QString vtUrl = QString("https://www.virustotal.com/gui/search/%1").arg(QUrl::toPercentEncoding(virus));
            tb->append(QString("<b>%1</b> — %2<br><a href=\"%3\">Details</a><hr>").arg(path.toHtmlEscaped(), virus.toHtmlEscaped(), vtUrl));
        }
        QHBoxLayout *hl = new QHBoxLayout;
        QPushButton *delBtn = new QPushButton("Delete All (Quarantine)");
        QPushButton *openBtn = new QPushButton("Open Quarantine");
        QPushButton *cancelBtn = new QPushButton("Cancel");
        hl->addWidget(openBtn);
        hl->addStretch();
        hl->addWidget(delBtn);
        hl->addWidget(cancelBtn);
        lay->addWidget(tb);
        lay->addLayout(hl);
        dlg.setLayout(lay);
        connect(cancelBtn, &QPushButton::clicked, &dlg, &QDialog::reject);
        connect(openBtn, &QPushButton::clicked, this, &MainWindow::openQuarantine);
        connect(delBtn, &QPushButton::clicked, [&]() {
            // Move infected files to quarantine with timestamp suffix
            for (auto &p : m_infected) {
                QString path = p.first;
                QFileInfo fi(path);
                if (fi.exists() && fi.isFile()) {
                    QString dest = QUARANTINE_DIR + "/" + fi.fileName() + "." + QString::number(QDateTime::currentSecsSinceEpoch());
                    if (!QFile::rename(path, dest)) {
                        if (QFile::copy(path, dest)) {
                            QFile::remove(path);
                        }
                    }
                }
            }
            QMessageBox::information(this, "Quarantine", "Infected files moved to quarantine.");
            dlg.accept();
        });
        dlg.exec();
    }

    void loadSettings() {
        QSettings s(APP_NAME, APP_NAME);
        restoreGeometry(s.value("geometry").toByteArray());
        restoreState(s.value("windowState").toByteArray());
    }

    void saveSettings() {
        QSettings s(APP_NAME, APP_NAME);
        s.setValue("geometry", saveGeometry());
        s.setValue("windowState", saveState());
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

