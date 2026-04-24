// cia-antivirus.cpp
// Qt6 frontend: start clamscan via pkexec (fork/exec), redirect child's stdout/stderr to a pipe,
// monitor output with QSocketNotifier and parse each new line in real time.
// UI refreshed every 20 ms to remain responsive.
// clamscan and freshclam are started via pkexec so PolicyKit handles authentication.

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
#include <QSocketNotifier>

#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>

static const QString APP_NAME = "cia-antivirus";
static const QString LIST_FILE = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/files_to_scan.txt";
static const QString QUARANTINE_DIR = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/quarantine";
static const QString AUTOSTART_DESKTOP = QDir::homePath() + "/.config/autostart/cia-antivirus.desktop";

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    void startUpdate() { startUpdatePkexec(); }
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
        m_updateBtn = new QPushButton("Update DB (pkexec freshclam)");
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
        connect(m_startBtn, &QPushButton::clicked, this, &MainWindow::startScanForkPkexec);
        connect(m_pauseBtn, &QPushButton::clicked, this, &MainWindow::togglePause);
        connect(m_stopBtn, &QPushButton::clicked, this, &MainWindow::stopScanFork);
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

        // UI keep-alive timer: refresh UI every 20 ms to ensure smooth scrolling/resizing
        m_uiTimer = new QTimer(this);
        m_uiTimer->setInterval(20); // 20 ms
        connect(m_uiTimer, &QTimer::timeout, this, &MainWindow::onUiTick);
        m_uiTimer->start();

        // Initialize child process state
        m_childPid = -1;
        m_pipeFd = -1;
        m_notifier = nullptr;
        m_readBuffer.clear();

        // If list missing, generate
        if (!QFile::exists(LIST_FILE) || QFile(LIST_FILE).size() == 0) {
            QTimer::singleShot(100, this, [this](){ generateFileList("/"); updateCounts(); });
        } else {
            updateCounts();
        }
    }

    ~MainWindow() {
        stopScanFork();
    }

private slots:
    // Start clamscan via pkexec (fork/exec) and redirect child's stdout/stderr to a pipe
    void startScanForkPkexec() {
        if (m_childPid > 0) {
            QMessageBox::information(this, "Scan", "Scan is already running.");
            return;
        }

        initialCount = countLinesInFile(LIST_FILE);
        if (initialCount == 0) {
            QMessageBox::information(this, "Scan", "No files to scan (list empty).");
            return;
        }
        m_done = 0;
        m_list->clear();
        m_progress->setValue(0);
        m_statusLabel->setText("Starting clamscan via pkexec (fork/exec)...");

        int pipefd[2];
        if (::pipe(pipefd) == -1) {
            QMessageBox::warning(this, "Error", QString("pipe() failed: %1").arg(strerror(errno)));
            return;
        }

        pid_t pid = ::fork();
        if (pid < 0) {
            // fork failed
            ::close(pipefd[0]);
            ::close(pipefd[1]);
            QMessageBox::warning(this, "Error", QString("fork() failed: %1").arg(strerror(errno)));
            return;
        }

        if (pid == 0) {
            // Child process
            // Redirect stdout and stderr to pipe write end
            ::close(pipefd[0]); // close read end in child
            if (::dup2(pipefd[1], STDOUT_FILENO) == -1) _exit(127);
            if (::dup2(pipefd[1], STDERR_FILENO) == -1) _exit(127);
            // Close write end after dup
            ::close(pipefd[1]);

            // Build argv for pkexec: pkexec clamscan -f LIST_FILE --no-summary
            QByteArray baList = LIST_FILE.toLocal8Bit();
            const char *argv[] = {
                "pkexec",
                "clamscan",
                "-f",
                baList.constData(),
                "--no-summary",
                nullptr
            };
            // Execute pkexec which will prompt for authentication and then run clamscan as root
            ::execvp("pkexec", const_cast<char* const*>(argv));
            // If execvp returns, error occurred
            _exit(127);
        }

        // Parent process
        ::close(pipefd[1]); // close write end in parent
        m_pipeFd = pipefd[0];
        // Set non-blocking to avoid blocking reads
        int flags = ::fcntl(m_pipeFd, F_GETFL, 0);
        if (flags != -1) ::fcntl(m_pipeFd, F_SETFL, flags | O_NONBLOCK);

        m_childPid = pid;
        m_statusLabel->setText(QString("Scanning (pkexec pid %1)").arg((int)m_childPid));
        tray->setIcon(style()->standardIcon(QStyle::SP_DriveHDIcon));
        m_paused = false;
        m_pauseBtn->setText("Pause");

        // Create QSocketNotifier to watch for data on the pipe
        if (m_notifier) {
            delete m_notifier;
            m_notifier = nullptr;
        }
        m_notifier = new QSocketNotifier(m_pipeFd, QSocketNotifier::Read, this);
        connect(m_notifier, &QSocketNotifier::activated, this, &MainWindow::onChildReadable);
    }

    // Read available bytes from child pipe, buffer lines, parse complete lines
    void onChildReadable(int fd) {
        Q_UNUSED(fd);
        if (m_pipeFd < 0) return;
        char buf[4096];
        while (true) {
            ssize_t n = ::read(m_pipeFd, buf, sizeof(buf));
            if (n > 0) {
                m_readBuffer.append(QByteArray(buf, (int)n));
                // Extract complete lines
                int idx;
                while ((idx = m_readBuffer.indexOf('\n')) != -1) {
                    QByteArray line = m_readBuffer.left(idx);
                    m_readBuffer.remove(0, idx + 1);
                    QString s = QString::fromLocal8Bit(line).trimmed();
                    if (!s.isEmpty()) parseClamscanLine(s);
                }
            } else if (n == 0) {
                // EOF: child closed pipe
                cleanupChildPipe();
                // Reap child
                int status = 0;
                pid_t w = ::waitpid(m_childPid, &status, 0);
                Q_UNUSED(w);
                onClamscanFinished(status);
                break;
            } else {
                if (errno == EAGAIN || errno == EWOULDBLOCK) {
                    // no more data
                    break;
                } else if (errno == EINTR) {
                    continue;
                } else {
                    // read error
                    qWarning() << "read() error:" << strerror(errno);
                    break;
                }
            }
        }
    }

    // Stop scan: kill child if running, cleanup pipe and notifier
    void stopScanFork() {
        if (m_childPid > 0) {
            ::kill(m_childPid, SIGTERM);
            // wait a short time, then SIGKILL if still alive
            int status = 0;
            pid_t w = ::waitpid(m_childPid, &status, WNOHANG);
            if (w == 0) {
                // still running
                sleep(1);
                ::kill(m_childPid, SIGKILL);
                ::waitpid(m_childPid, &status, 0);
            }
            m_childPid = -1;
        }
        cleanupChildPipe();
        m_statusLabel->setText("Stopped");
        tray->setIcon(style()->standardIcon(QStyle::SP_ComputerIcon));
    }

    // Pause/resume by sending SIGSTOP/SIGCONT to child (works if same user or permitted)
    void togglePause() {
        if (m_childPid <= 0) return;
        pid_t p = static_cast<pid_t>(m_childPid);
        if (!m_paused) {
            if (::kill(p, SIGSTOP) == 0) {
                m_paused = true;
                m_pauseBtn->setText("Resume");
                m_statusLabel->setText("Paused");
                tray->setIcon(style()->standardIcon(QStyle::SP_MediaPause));
            } else {
                QMessageBox::warning(this, "Pause", "Failed to pause process (permission?).");
            }
        } else {
            if (::kill(p, SIGCONT) == 0) {
                m_paused = false;
                m_pauseBtn->setText("Pause");
                m_statusLabel->setText("Scanning");
                tray->setIcon(style()->standardIcon(QStyle::SP_DriveHDIcon));
            } else {
                QMessageBox::warning(this, "Resume", "Failed to resume process (permission?).");
            }
        }
    }

    // Called when child process finished (status from waitpid)
    void onClamscanFinished(int status) {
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
        m_childPid = -1;
    }

    // Clean up pipe and notifier
    void cleanupChildPipe() {
        if (m_notifier) {
            disconnect(m_notifier, &QSocketNotifier::activated, this, &MainWindow::onChildReadable);
            delete m_notifier;
            m_notifier = nullptr;
        }
        if (m_pipeFd >= 0) {
            ::close(m_pipeFd);
            m_pipeFd = -1;
        }
        m_readBuffer.clear();
    }

    // Parse a single clamscan output line (already trimmed)
    void parseClamscanLine(const QString &line) {
        // Reuse previous parsing logic: "/path: OK" or "/path: <name> FOUND"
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
            // ignore other lines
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

    // Start freshclam via pkexec (fork/exec) and show output in dialog
    void startUpdatePkexec() {
        int pipefd[2];
        if (::pipe(pipefd) == -1) {
            QMessageBox::warning(this, "Update", QString("pipe() failed: %1").arg(strerror(errno)));
            return;
        }
        pid_t pid = ::fork();
        if (pid < 0) {
            ::close(pipefd[0]); ::close(pipefd[1]);
            QMessageBox::warning(this, "Update", QString("fork() failed: %1").arg(strerror(errno)));
            return;
        }
        if (pid == 0) {
            // child
            ::close(pipefd[0]);
            ::dup2(pipefd[1], STDOUT_FILENO);
            ::dup2(pipefd[1], STDERR_FILENO);
            ::close(pipefd[1]);
            // pkexec freshclam
            const char *argv[] = {"pkexec", "freshclam", nullptr};
            ::execvp("pkexec", const_cast<char* const*>(argv));
            _exit(127);
        }
        // parent
        ::close(pipefd[1]);
        // read output
        QDialog dlg(this);
        dlg.setWindowTitle("Updating ClamAV DB (pkexec freshclam)");
        dlg.resize(700, 400);
        QVBoxLayout *lay = new QVBoxLayout;
        QTextBrowser *out = new QTextBrowser;
        QPushButton *closeBtn = new QPushButton("Close");
        lay->addWidget(out);
        lay->addWidget(closeBtn);
        dlg.setLayout(lay);
        connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);

        int fd = pipefd[0];
        // set non-blocking
        int flags = ::fcntl(fd, F_GETFL, 0);
        if (flags != -1) ::fcntl(fd, F_SETFL, flags | O_NONBLOCK);
        while (true) {
            char tmp[4096];
            ssize_t n = ::read(fd, tmp, sizeof(tmp));
            if (n > 0) {
                out->append(QString::fromLocal8Bit(tmp, (int)n));
                QCoreApplication::processEvents();
            } else if (n == 0) {
                break;
            } else {
                if (errno == EAGAIN || errno == EWOULDBLOCK) {
                    // check if child finished
                    int status = 0;
                    pid_t w = ::waitpid(pid, &status, WNOHANG);
                    if (w == 0) {
                        // still running
                        QCoreApplication::processEvents();
                        usleep(10000);
                        continue;
                    } else {
                        // child finished, try to read remaining
                        continue;
                    }
                } else if (errno == EINTR) {
                    continue;
                } else {
                    break;
                }
            }
        }
        ::close(fd);
        ::waitpid(pid, nullptr, 0);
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
        initialCount = countLinesInFile(LIST_FILE);
    }

    // UI tick called every 20 ms to keep UI responsive and repaint widgets
    void onUiTick() {
        if (m_list) m_list->viewport()->update();
        if (m_progress) m_progress->update();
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
    QTimer *m_uiTimer;

    // Child process handling
    pid_t m_childPid;
    int m_pipeFd;
    QSocketNotifier *m_notifier;
    QByteArray m_readBuffer;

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

