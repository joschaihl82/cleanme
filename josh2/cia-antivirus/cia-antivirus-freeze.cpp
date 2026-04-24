// cia-antivirus.cpp
// Qt6 frontend that calls clamscan via pkexec (-f LISTFILE) and parses its output in real time.
// UI kept alive with a 20 ms timer to ensure smooth scrolling/resizing while scanning.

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
#include <QProcess>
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

#include <signal.h>
#include <sys/types.h>
#include <unistd.h>

static const QString APP_NAME = "cia-antivirus";
static const QString LIST_FILE = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/files_to_scan.txt";
static const QString QUARANTINE_DIR = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/quarantine";
static const QString AUTOSTART_DESKTOP = QDir::homePath() + "/.config/autostart/cia-antivirus.desktop";

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow() {
        setWindowTitle("CIA Antivirus (clamscan via pkexec)");
        resize(900, 600);

        QWidget *central = new QWidget;
        QVBoxLayout *vlay = new QVBoxLayout;

        // Top: status + progress
        QHBoxLayout *top = new QHBoxLayout;
        m_statusLabel = new QLabel("Idle");
        m_progress = new QProgressBar;
        m_progress->setRange(0, 100);
        m_progress->setValue(0);
        top->addWidget(new QLabel("<b>Status:</b>"));
        top->addWidget(m_statusLabel);
        top->addStretch();
        top->addWidget(m_progress);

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
        m_startBtn = new QPushButton("Start Scan (pkexec)");
        m_pauseBtn = new QPushButton("Pause");
        m_stopBtn = new QPushButton("Stop");
        m_updateBtn = new QPushButton("Update DB (freshclam)");
        m_quarantineBtn = new QPushButton("Open Quarantine");
        m_exportBtn = new QPushButton("Export Results");
        m_quitBtn = new QPushButton("Quit");
        bottom->addWidget(m_startBtn);
        bottom->addWidget(m_pauseBtn);
        bottom->addWidget(m_stopBtn);
        bottom->addWidget(m_updateBtn);
        bottom->addWidget(m_quarantineBtn);
        bottom->addWidget(m_exportBtn);
        bottom->addStretch();
        bottom->addWidget(m_quitBtn);

        vlay->addLayout(top);
        vlay->addLayout(middle);
        vlay->addLayout(bottom);
        central->setLayout(vlay);
        setCentralWidget(central);

        // Tray
        tray = new QSystemTrayIcon(this);
        tray->setIcon(style()->standardIcon(QStyle::SP_ComputerIcon));
        tray->setToolTip("CIA Antivirus (clamscan via pkexec)");
        QMenu *trayMenu = new QMenu;
        trayMenu->addAction("Show", this, &MainWindow::showNormal);
        trayMenu->addAction("Pause/Resume", this, &MainWindow::togglePause);
        trayMenu->addAction("Update DB", this, &MainWindow::startUpdate);
        trayMenu->addAction("Quit", qApp, &QApplication::quit);
        tray->setContextMenu(trayMenu);
        tray->show();

        // Connections
        connect(m_startBtn, &QPushButton::clicked, this, &MainWindow::startScan);
        connect(m_pauseBtn, &QPushButton::clicked, this, &MainWindow::togglePause);
        connect(m_stopBtn, &QPushButton::clicked, this, &MainWindow::stopScan);
        connect(m_updateBtn, &QPushButton::clicked, this, &MainWindow::startUpdate);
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

        // Prepare process
        m_proc = new QProcess(this);
        connect(m_proc, &QProcess::readyReadStandardOutput, this, &MainWindow::onClamscanOutput);
        connect(m_proc, &QProcess::readyReadStandardError, this, &MainWindow::onClamscanOutput);
        connect(m_proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                this, &MainWindow::onClamscanFinished);

        // UI keep-alive timer: refresh UI every 20 ms to ensure smooth scrolling/resizing
        m_uiTimer = new QTimer(this);
        m_uiTimer->setInterval(20); // 20 ms
        connect(m_uiTimer, &QTimer::timeout, this, &MainWindow::onUiTick);
        m_uiTimer->start();

        // If list missing, generate
        if (!QFile::exists(LIST_FILE) || QFile(LIST_FILE).size() == 0) {
            QTimer::singleShot(100, this, [this](){ generateFileList("/"); updateCounts(); });
        } else {
            updateCounts();
        }
    }

    ~MainWindow() {
        if (m_proc->state() != QProcess::NotRunning) {
            m_proc->kill();
            m_proc->waitForFinished(2000);
        }
    }

private slots:
    void startScan() {
        if (m_proc->state() != QProcess::NotRunning) {
            QMessageBox::information(this, "Scan", "Scan is already running.");
            return;
        }

        // Ensure list exists and count
        initialCount = countLinesInFile(LIST_FILE);
        if (initialCount == 0) {
            QMessageBox::information(this, "Scan", "No files to scan (list empty).");
            return;
        }
        m_done = 0;
        m_list->clear();
        m_progress->setValue(0);
        m_statusLabel->setText("Starting clamscan via pkexec...");

        // Start clamscan via pkexec so PolicyKit handles authentication
        QString program = "pkexec";
        QStringList args;
        args << "clamscan" << "-f" << LIST_FILE << "--no-summary";

        m_proc->start(program, args);
        if (!m_proc->waitForStarted(5000)) {
            QMessageBox::warning(this, "Error", "Failed to start pkexec/clamscan. Ist pkexec und clamscan installiert?");
            m_statusLabel->setText("Error starting clamscan");
            return;
        }
        m_statusLabel->setText("Scanning (clamscan running as root via pkexec)");
        tray->setIcon(style()->standardIcon(QStyle::SP_DriveHDIcon));
        m_paused = false;
        m_pauseBtn->setText("Pause");
    }

    void togglePause() {
        if (m_proc->state() == QProcess::NotRunning) return;
        qint64 pid = m_proc->processId();
        if (pid <= 0) return;
        pid_t p = static_cast<pid_t>(pid);
        if (!m_paused) {
            // send SIGSTOP
            if (kill(p, SIGSTOP) == 0) {
                m_paused = true;
                m_pauseBtn->setText("Resume");
                m_statusLabel->setText("Paused");
                tray->setIcon(style()->standardIcon(QStyle::SP_MediaPause));
            } else {
                QMessageBox::warning(this, "Pause", "Failed to pause process (permission?).");
            }
        } else {
            // send SIGCONT
            if (kill(p, SIGCONT) == 0) {
                m_paused = false;
                m_pauseBtn->setText("Pause");
                m_statusLabel->setText("Scanning");
                tray->setIcon(style()->standardIcon(QStyle::SP_DriveHDIcon));
            } else {
                QMessageBox::warning(this, "Resume", "Failed to resume process (permission?).");
            }
        }
    }

    void stopScan() {
        if (m_proc->state() == QProcess::NotRunning) return;
        m_proc->kill();
        m_proc->waitForFinished(2000);
        m_statusLabel->setText("Stopped");
        tray->setIcon(style()->standardIcon(QStyle::SP_ComputerIcon));
    }

    void startUpdate() {
        // freshclam usually needs root; use pkexec to run it so Polkit prompts for auth
        QProcess p;
        QString prog = "pkexec";
        QStringList args;
        args << "freshclam";
        p.start(prog, args);
        if (!p.waitForStarted(3000)) {
            QMessageBox::warning(this, "Update", "Failed to start pkexec/freshclam. Ist pkexec und freshclam installiert?");
            return;
        }
        QDialog dlg(this);
        dlg.setWindowTitle("Updating ClamAV DB");
        dlg.resize(700, 400);
        QVBoxLayout *lay = new QVBoxLayout;
        QTextBrowser *out = new QTextBrowser;
        QPushButton *closeBtn = new QPushButton("Close");
        lay->addWidget(out);
        lay->addWidget(closeBtn);
        dlg.setLayout(lay);
        connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
        connect(&p, &QProcess::readyReadStandardOutput, [&p, out]() {
            out->append(QString::fromLocal8Bit(p.readAllStandardOutput()));
        });
        connect(&p, &QProcess::readyReadStandardError, [&p, out]() {
            out->append(QString::fromLocal8Bit(p.readAllStandardError()));
        });
        p.waitForFinished(-1);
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

    // Parse clamscan output lines in real time
    void onClamscanOutput() {
        QByteArray out = m_proc->readAllStandardOutput();
        QByteArray err = m_proc->readAllStandardError();
        if (!out.isEmpty()) parseClamscanText(QString::fromLocal8Bit(out));
        if (!err.isEmpty()) parseClamscanText(QString::fromLocal8Bit(err));
    }

    void onClamscanFinished(int exitCode, QProcess::ExitStatus status) {
        Q_UNUSED(exitCode);
        Q_UNUSED(status);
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

    // Parse textual output from clamscan line by line
    void parseClamscanText(const QString &text) {
        QStringList lines = text.split('\n', Qt::SkipEmptyParts);
        for (QString line : lines) {
            line = line.trimmed();
            if (line.isEmpty()) continue;

            int colon = line.indexOf(':');
            if (colon > 0) {
                QString path = line.left(colon).trimmed();
                QString rest = line.mid(colon + 1).trimmed();
                if (rest.endsWith("FOUND", Qt::CaseInsensitive)) {
                    QString virus = rest;
                    virus = virus.left(virus.length() - QString("FOUND").length()).trimmed();
                    recordScanned(path, QString("INFECTED: %1").arg(virus));
                    m_infected.append(qMakePair(path, virus));
                } else if (rest.endsWith("OK", Qt::CaseInsensitive)) {
                    recordScanned(path, "OK");
                } else {
                    recordScanned(path, rest);
                }
            } else {
                // ignore summary or other lines
            }
        }
    }

    void recordScanned(const QString &path, const QString &status) {
        QString entry = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss") + " — " + path + " — " + status;
        m_list->addItem(entry);
        m_list->scrollToBottom();
        m_done++;
        if (initialCount > 0) {
            int pct = qMin(100, (m_done * 100) / initialCount);
            m_progress->setValue(pct);
        }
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
        initialCount = countLinesInFile(LIST_FILE);
        // estimate label not shown in this simplified UI; could be added
    }

    // UI tick called every 20 ms to keep UI responsive and repaint widgets
    void onUiTick() {
        // Minimal, safe UI refresh: repaint list viewport and progress bar
        if (m_list) {
            m_list->viewport()->update();
        }
        if (m_progress) {
            m_progress->update();
        }
        // Process pending events briefly to keep UI responsive
        QCoreApplication::processEvents(QEventLoop::AllEvents, 5);
    }

private:
    QLabel *m_statusLabel;
    QProgressBar *m_progress;
    QListWidget *m_list;
    QLineEdit *m_filter;
    QPushButton *m_startBtn;
    QPushButton *m_pauseBtn;
    QPushButton *m_stopBtn;
    QPushButton *m_updateBtn;
    QPushButton *m_quarantineBtn;
    QPushButton *m_exportBtn;
    QPushButton *m_quitBtn;
    QSystemTrayIcon *tray;
    QProcess *m_proc;
    QTimer *m_uiTimer;
    bool m_paused = false;
    int initialCount = 0;
    int m_done = 0;
    QVector<QPair<QString, QString>> m_infected;
};

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);
    MainWindow w;
    w.show();
    return a.exec();
}

#include "cia-antivirus.moc"

