// cia-antivirus.cpp
// Qt6 single-file application using libclamav to scan files.
// - Uses libclamav's cl_scanbuffer when available to scan only the first 64 KiB of each file
// - Falls back to cl_scanfile when cl_scanbuffer is not available
// - Scanning loop runs in a background QThread (ScannerThread)
// - UI remains responsive; per-file updates include remaining files and percentage with 7 decimals
// - Progress bar spans full window width
//
// Build example:
// g++ cia-antivirus.cpp -o cia-antivirus `pkg-config --cflags --libs Qt6Widgets` -std=c++17 -pthread -lclamav
//
// Requirements: Qt6, libclamav-dev (headers & library), freshclam/pkexec if you keep update button.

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
#include <QFile>
#include <QTextStream>
#include <QDirIterator>
#include <QDir>
#include <QDateTime>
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
#include <QFileDialog>
#include <QLineEdit>
#include <QThread>
#include <QProcess>
#include <QMetaObject>

#include <atomic>
#include <vector>
#include <memory>
#include <cstdlib> // free()

extern "C" {
#include <clamav.h>
}

static const QString APP_NAME = "cia-antivirus";
static const QString LIST_FILE = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/files_to_scan.txt";
static const QString QUARANTINE_DIR = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/quarantine";
static const QString AUTOSTART_DESKTOP = QDir::homePath() + "/.config/autostart/cia-antivirus.desktop";

//
// ScannerThread: uses libclamav to scan files.
// - Prefer cl_scanbuffer (first 64 KiB) when available
// - Fallback to cl_scanfile when cl_scanbuffer is not available
//
class ScannerThread : public QThread {
    Q_OBJECT
public:
    explicit ScannerThread(const QStringList &files, QObject *parent = nullptr)
        : QThread(parent), m_files(files), m_abort(false) {}

    void requestAbort() { m_abort.store(true); }

signals:
    // Emitted for each scanned file: path, status string, remaining count, percent (double)
    void fileScanned(const QString &path, const QString &status, int remaining, double percent);
    void finishedScanning();

protected:
    void run() override {
        // Initialize libclamav
        if (cl_init(CL_INIT_DEFAULT) != CL_SUCCESS) {
            emit fileScanned(QString(), QString("libclamav init failed"), 0, 0.0);
            emit finishedScanning();
            return;
        }

        struct cl_engine *engine = cl_engine_new();
        if (!engine) {
            emit fileScanned(QString(), QString("cl_engine_new failed"), 0, 0.0);
            emit finishedScanning();
            return;
        }

        // Load signatures (NULL uses libclamav defaults)
        const char *dbdir = nullptr;
        unsigned int sigs = 0;
#if defined(CL_DB_STDOPT)
        unsigned int dboptions = CL_DB_STDOPT;
#else
        unsigned int dboptions = 0;
#endif

        cl_error_t load_res = cl_load(dbdir, engine, &sigs, dboptions);
        if (load_res != CL_SUCCESS || sigs == 0) {
            cl_engine_free(engine);
            emit fileScanned(QString(), QString("cl_load failed: DB missing or unreadable (code %1)").arg(static_cast<int>(load_res)), 0, 0.0);
            emit finishedScanning();
            return;
        }

        if (cl_engine_compile(engine) != CL_SUCCESS) {
            cl_engine_free(engine);
            emit fileScanned(QString(), QString("cl_engine_compile failed"), 0, 0.0);
            emit finishedScanning();
            return;
        }

        const int total = m_files.size();
        int done = 0;
        const size_t MAX_SCAN_BYTES = 64 * 1024; // 64 KiB

        for (int i = 0; i < m_files.size(); ++i) {
            if (m_abort.load()) break;

            QString path = m_files.at(i);
            const char *virname = nullptr;
            unsigned long scanned = 0;
            cl_error_t res = CL_CLEAN;

            // Try cl_scanbuffer if available; otherwise fallback to cl_scanfile.
            // We detect availability via preprocessor symbols commonly provided by build systems.
#if defined(HAVE_CL_SCANBUFFER) || defined(CL_SCANBUFFER) || defined(HAVE_CL_SCANBUFFER_PROTO)
            // Use cl_scanbuffer: read up to 64 KiB and scan that buffer
            QFile file(path);
            if (!file.open(QIODevice::ReadOnly)) {
                done++;
                int remainingErr = qMax(0, total - done);
                double percentErr = (total > 0) ? (static_cast<double>(done) * 100.0) / static_cast<double>(total) : 0.0;
                emit fileScanned(path, QString("OPEN_ERROR"), remainingErr, percentErr);
                continue;
            }

            QByteArray chunk = file.read(static_cast<qint64>(MAX_SCAN_BYTES));
            file.close();

            const unsigned char *buf = reinterpret_cast<const unsigned char*>(chunk.constData());
            res = cl_scanbuffer(buf,
                                static_cast<unsigned long>(chunk.size()),
                                &virname,
                                &scanned,
                                engine,
                                nullptr);
#else
            // Fallback: cl_scanfile (scans entire file)
            res = cl_scanfile(path.toLocal8Bit().constData(),
                              &virname,
                              &scanned,
                              engine,
                              nullptr);
#endif

            done++;
            int remaining = qMax(0, total - done);
            double percent = (total > 0) ? (static_cast<double>(done) * 100.0) / static_cast<double>(total) : 0.0;

            if (res == CL_VIRUS) {
                QString v = virname ? QString::fromUtf8(virname) : QStringLiteral("UNKNOWN");
                if (virname) free((void*)virname);
                emit fileScanned(path, QString("INFECTED: %1").arg(v), remaining, percent);
            } else if (res == CL_CLEAN) {
                if (virname) free((void*)virname);
                emit fileScanned(path, QString("OK"), remaining, percent);
            } else {
                if (virname) free((void*)virname);
                emit fileScanned(path, QString("SCAN_ERROR (code %1)").arg(static_cast<int>(res)), remaining, percent);
            }
        }

        cl_engine_free(engine);
        emit finishedScanning();
    }

private:
    QStringList m_files;
    std::atomic<bool> m_abort;
};

//
// MainWindow: GUI and orchestration
//
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow() {
        setWindowTitle("CIA Antivirus (libclamav)");
        resize(1000, 700);

        QWidget *central = new QWidget;
        QVBoxLayout *vlay = new QVBoxLayout;

        // Top row: status and estimate label
        QHBoxLayout *top = new QHBoxLayout;
        m_statusLabel = new QLabel("Idle");
        m_estimateLabel = new QLabel("Remaining: 0");
        top->addWidget(new QLabel("<b>Status:</b>"));
        top->addWidget(m_statusLabel);
        top->addStretch();
        top->addWidget(m_estimateLabel);

        // Progress bar full width
        m_progress = new QProgressBar;
        m_progress->setRange(0, 100);
        m_progress->setValue(0);
        m_progress->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        m_progress->setTextVisible(true);
        m_progress->setFormat("0.0000000%");

        // Middle: list and filter
        QHBoxLayout *middle = new QHBoxLayout;
        m_list = new QListWidget;
        m_list->setSelectionMode(QAbstractItemView::ExtendedSelection);
        QVBoxLayout *col = new QVBoxLayout;
        col->addWidget(new QLabel("<b>Filter</b>"));
        m_filter = new QLineEdit;
        m_filter->setPlaceholderText("Filter by substring");
        col->addWidget(m_filter);
        QPushButton *applyFilter = new QPushButton("Apply Filter");
        QPushButton *clearFilter = new QPushButton("Clear Filter");
        col->addWidget(applyFilter);
        col->addWidget(clearFilter);
        col->addStretch();
        middle->addWidget(m_list, 4);
        middle->addLayout(col, 1);

        // Bottom: controls
        QHBoxLayout *bottom = new QHBoxLayout;
        m_startBtn = new QPushButton("Start Scan (libclamav)");
        m_abortBtn = new QPushButton("Abort");
        m_updateBtn = new QPushButton("Update DB (freshclam via pkexec)");
        m_quarantineBtn = new QPushButton("Open Quarantine");
        m_exportBtn = new QPushButton("Export Results");
        m_quitBtn = new QPushButton("Quit");
        bottom->addWidget(m_startBtn);
        bottom->addWidget(m_abortBtn);
        bottom->addWidget(m_updateBtn);
        bottom->addWidget(m_quarantineBtn);
        bottom->addWidget(m_exportBtn);
        bottom->addStretch();
        bottom->addWidget(m_quitBtn);

        vlay->addLayout(top);
        vlay->addWidget(m_progress);
        vlay->addLayout(middle);
        vlay->addLayout(bottom);
        central->setLayout(vlay);
        setCentralWidget(central);

        // Tray
        tray = new QSystemTrayIcon(this);
        tray->setIcon(style()->standardIcon(QStyle::SP_ComputerIcon));
        tray->setToolTip("CIA Antivirus (libclamav)");
        QMenu *trayMenu = new QMenu;
        trayMenu->addAction("Show", this, &MainWindow::showNormal);
        trayMenu->addAction("Abort/Stop", this, &MainWindow::abortScan);
        trayMenu->addAction("Update DB", this, &MainWindow::startUpdatePkexec);
        trayMenu->addAction("Quit", qApp, &QApplication::quit);
        tray->setContextMenu(trayMenu);
        tray->show();

        // Connections
        connect(m_startBtn, &QPushButton::clicked, this, &MainWindow::startScanWithLibClamAV);
        connect(m_abortBtn, &QPushButton::clicked, this, &MainWindow::abortScan);
        connect(m_updateBtn, &QPushButton::clicked, this, &MainWindow::startUpdatePkexec);
        connect(m_quarantineBtn, &QPushButton::clicked, this, &MainWindow::openQuarantine);
        connect(m_exportBtn, &QPushButton::clicked, this, &MainWindow::exportResults);
        connect(m_quitBtn, &QPushButton::clicked, qApp, &QApplication::quit);
        connect(applyFilter, &QPushButton::clicked, this, &MainWindow::applyFilter);
        connect(clearFilter, &QPushButton::clicked, this, &MainWindow::clearFilter);
        connect(m_filter, &QLineEdit::returnPressed, this, &MainWindow::applyFilter);

        // Ensure dirs
        QDir().mkpath(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
        QDir().mkpath(QUARANTINE_DIR);

        ensureAutostart();

        // UI keep-alive timer: refresh UI every 20 ms
        m_uiTimer = new QTimer(this);
        m_uiTimer->setInterval(20);
        connect(m_uiTimer, &QTimer::timeout, this, &MainWindow::onUiTick);
        m_uiTimer->start();

        // state
        m_scanner = nullptr;
        m_initialCount = 0;
        m_done = 0;
    }

    ~MainWindow() override {
        abortScan();
    }

private slots:
    void startScanWithLibClamAV() {
        if (m_scanner) {
            QMessageBox::information(this, "Scan", "Scan already running.");
            return;
        }

        // Build file list from LIST_FILE
        QStringList files;
        QFile f(LIST_FILE);
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QMessageBox::warning(this, "Scan", "Cannot open file list. Generate or provide " + LIST_FILE);
            return;
        }
        QTextStream in(&f);
        while (!in.atEnd()) {
            QString line = in.readLine().trimmed();
            if (!line.isEmpty()) files.append(line);
        }
        f.close();

        if (files.isEmpty()) {
            QMessageBox::information(this, "Scan", "No files to scan (list empty).");
            return;
        }

        m_initialCount = files.size();
        m_done = 0;
        m_list->clear();
        updateEstimateLabel();
        m_progress->setValue(0);
        m_progress->setFormat(QString::number(0.0, 'f', 7) + "%");
        m_statusLabel->setText("Scanning (libclamav)...");
        tray->setIcon(style()->standardIcon(QStyle::SP_DriveHDIcon));

        // Create scanner thread
        m_scanner = new ScannerThread(files);
        connect(m_scanner, &ScannerThread::fileScanned, this, &MainWindow::onFileScanned, Qt::QueuedConnection);
        connect(m_scanner, &ScannerThread::finishedScanning, this, &MainWindow::onScanFinished, Qt::QueuedConnection);
        m_scanner->start();
    }

    void abortScan() {
        if (m_scanner) {
            m_scanner->requestAbort();
            m_scanner->quit();
            m_scanner->wait(2000);
            delete m_scanner;
            m_scanner = nullptr;
        }
        m_statusLabel->setText("Idle");
        tray->setIcon(style()->standardIcon(QStyle::SP_ComputerIcon));
    }

    void onFileScanned(const QString &path, const QString &status, int remaining, double percent) {
        QString percentStr = QString::number(percent, 'f', 7);
        m_estimateLabel->setText(QString("Remaining: %1").arg(remaining));
        int pctInt = static_cast<int>(qBound(0.0, percent, 100.0));
        m_progress->setValue(pctInt);
        m_progress->setFormat(percentStr + "%");

        QString entry = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss")
                        + " — " + path + " — " + status
                        + QString(" — Remaining: %1").arg(remaining)
                        + QString(" — %1%").arg(percentStr);
        m_list->addItem(entry);
        m_list->scrollToBottom();

        // track done count
        m_done = m_initialCount - remaining;

        // record infected for dialog
        if (status.startsWith("INFECTED:", Qt::CaseInsensitive)) {
            QString virus = status.mid(QString("INFECTED:").length()).trimmed();
            m_infected.append(qMakePair(path, virus));
        }
    }

    void onScanFinished() {
        if (m_scanner) {
            m_scanner->quit();
            m_scanner->wait();
            delete m_scanner;
            m_scanner = nullptr;
        }
        updateCounts();
        if (m_infected.isEmpty()) {
            tray->setIcon(style()->standardIcon(QStyle::SP_DialogApplyButton));
            QMessageBox::information(this, "Scan Complete", "No virus found!");
            m_statusLabel->setText("Finished: No virus found");
        } else {
            tray->setIcon(style()->standardIcon(QStyle::SP_MessageBoxCritical));
            m_statusLabel->setText("Finished: Infections found");
            showInfectedDialog();
        }
    }

    // Start freshclam via pkexec to update DB (keeps previous behavior)
    void startUpdatePkexec() {
        QProcess *p = new QProcess(this);
        QString prog = "pkexec";
        QStringList args;
        args << "freshclam";
        p->start(prog, args);
        if (!p->waitForStarted(3000)) {
            QMessageBox::warning(this, "Update", "Failed to start pkexec/freshclam. Is pkexec and freshclam installed?");
            p->deleteLater();
            return;
        }
        // Show output in dialog
        QDialog dlg(this);
        dlg.setWindowTitle("Updating ClamAV DB (freshclam)");
        dlg.resize(700, 400);
        QVBoxLayout *lay = new QVBoxLayout;
        QTextBrowser *out = new QTextBrowser;
        QPushButton *closeBtn = new QPushButton("Close");
        lay->addWidget(out);
        lay->addWidget(closeBtn);
        dlg.setLayout(lay);
        connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
        connect(p, &QProcess::readyReadStandardOutput, [p, out]() {
            out->append(QString::fromLocal8Bit(p->readAllStandardOutput()));
        });
        connect(p, &QProcess::readyReadStandardError, [p, out]() {
            out->append(QString::fromLocal8Bit(p->readAllStandardError()));
        });
        connect(p, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), p, &QProcess::deleteLater);
        dlg.exec();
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
        for (int i = 0; i < m_list->count(); ++i) ts << m_list->item(i)->text() << "\n";
        out.close();
        QMessageBox::information(this, "Export", "Results exported.");
    }

    void applyFilter() {
        QString f = m_filter->text().trimmed();
        for (int i = 0; i < m_list->count(); ++i) {
            QListWidgetItem *it = m_list->item(i);
            it->setHidden(!it->text().contains(f, Qt::CaseInsensitive));
        }
    }

    void clearFilter() {
        m_filter->clear();
        applyFilter();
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
            for (auto &p : m_infected) {
                QString path = p.first;
                QFileInfo fi(path);
                if (fi.exists() && fi.isFile()) {
                    QString dest = QUARANTINE_DIR + "/" + fi.fileName() + "." + QString::number(QDateTime::currentSecsSinceEpoch());
                    if (!QFile::rename(path, dest)) {
                        if (QFile::copy(path, dest)) QFile::remove(path);
                    }
                }
            }
            QMessageBox::information(this, "Quarantine", "Infected files moved to quarantine.");
            dlg.accept();
        });
        dlg.exec();
    }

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
        QStringList skip = {"/dev", "/proc", "/sys"};
        QDirIterator it(startPath, QDir::AllEntries | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            QString p = it.next();
            bool skipThis = false;
            for (const QString &s : skip) {
                if (p == s || p.startsWith(s + "/")) { skipThis = true; break; }
            }
            if (skipThis) continue;
            QFileInfo fi(p);
            if (fi.isFile()) out << p << "\n";
        }
        f.close();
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

    void updateCounts() {
        m_initialCount = countLinesInFile(LIST_FILE);
        updateEstimateLabel();
    }

    void updateEstimateLabel() {
        int remaining = qMax(0, m_initialCount - m_done);
        m_estimateLabel->setText(QString("Remaining: %1").arg(remaining));
    }

    // UI tick called every 20 ms to keep UI responsive and repaint widgets
    void onUiTick() {
        if (m_list) m_list->viewport()->update();
        if (m_progress) m_progress->update();
        QCoreApplication::processEvents(QEventLoop::AllEvents, 5);
    }

private:
    QLabel *m_statusLabel;
    QLabel *m_estimateLabel;
    QProgressBar *m_progress;
    QListWidget *m_list;
    QLineEdit *m_filter;
    QPushButton *m_startBtn;
    QPushButton *m_abortBtn;
    QPushButton *m_updateBtn;
    QPushButton *m_quarantineBtn;
    QPushButton *m_exportBtn;
    QPushButton *m_quitBtn;
    QSystemTrayIcon *tray;
    QTimer *m_uiTimer;

    // Scanner thread
    ScannerThread *m_scanner = nullptr;

    // counts
    int m_initialCount = 0;
    int m_done = 0;

    // infected list (keeps track for dialog)
    QVector<QPair<QString, QString>> m_infected;
};

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);
    MainWindow w;
    w.show();
    return a.exec();
}

#include "cia-antivirus.moc"

