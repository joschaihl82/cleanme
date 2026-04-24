#include <QApplication>
#include <QSystemTrayIcon>
#include <QDateTime>
#include <QMenu>
#include <QAction>
#include <QIcon>
#include <QPixmap>
#include <QPainter>
#include <QFontMetrics>
#include <QStyle>
#include <thread>
#include <chrono>
#include <atomic>
#include <QDebug>
#include <unistd.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <signal.h>
#include <fstream>

std::atomic<bool> running(true);

const char* PIDFILE = "/tmp/trayclock.pid";

void writePidFile() {
    std::ofstream out(PIDFILE);
    if (out) {
        out << getpid();
    }
}

void killOldInstance() {
    std::ifstream in(PIDFILE);
    pid_t oldPid;
    if (in >> oldPid) {
        if (oldPid > 0) {
            if (kill(oldPid, SIGTERM) == 0) {
                qDebug() << "Alte Instanz beendet:" << oldPid;
            }
        }
    }
}

QPixmap makeClockPixmap(const QString &timeStr, int iconSize) {
    QPixmap pixmap(iconSize, iconSize);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setPen(Qt::black);

    QFont font("DejaVu Sans Mono", iconSize, QFont::Bold);
    int fontSize = iconSize;
    while (fontSize > 1) {
        font.setPointSize(fontSize);
        QFontMetrics fm(font);
        QRect rect = fm.boundingRect(timeStr);
        if (rect.width() <= iconSize && rect.height() <= iconSize) {
            break;
        }
        fontSize--;
    }
    font.setPointSize(fontSize);
    painter.setFont(font);
    painter.drawText(pixmap.rect(), Qt::AlignCenter, timeStr);
    painter.end();

    return pixmap;
}

int runClockApp(int argc, char *argv[]) {
    QApplication app(argc, argv);

    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        return -1;
    }

    QSystemTrayIcon trayIcon;
    QMenu menu;
    QAction quitAction("Quit", &menu);
    QObject::connect(&quitAction, &QAction::triggered, [&]() {
        running = false;
        app.quit();
    });
    menu.addAction(&quitAction);
    trayIcon.setContextMenu(&menu);
    trayIcon.show();

    int trayHeight = 38; // gemessene Tray-Höhe

    while (running) {
        QDateTime now = QDateTime::currentDateTime();
        QString fullStr = now.toString("HH:mm:ss.zzz");

        int ms = now.time().msec();
        QString ms2 = QString("%1").arg(ms / 10, 2, 10, QChar('0')); // zwei Stellen

        QPixmap pixmap = makeClockPixmap(ms2, trayHeight);
        trayIcon.setIcon(QIcon(pixmap));
        trayIcon.setToolTip(fullStr);

        app.processEvents();
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    return 0;
}

int main(int argc, char *argv[]) {
    // Alte Instanz beenden, falls vorhanden
    killOldInstance();

    // Fork für Hintergrundbetrieb
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        exit(EXIT_FAILURE);
    }
    if (pid > 0) {
        exit(EXIT_SUCCESS); // Elternprozess beendet sich
    }

    setsid();
    chdir("/");
    umask(0);

    // Neue PID-Datei schreiben
    writePidFile();

    return runClockApp(argc, argv);
}

