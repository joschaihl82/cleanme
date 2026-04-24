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
#include <unistd.h>   // fork()
#include <stdlib.h>   // exit()
#include <sys/types.h>
#include <sys/stat.h>
#include <signal.h>

std::atomic<bool> running(true);

QPixmap makeClockPixmap(const QString &timeStr, int iconSize) {
    QPixmap pixmap(iconSize, iconSize);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setPen(Qt::black);

    // Bold monospaced font for sharper rendering
    QFont font("DejaVu Sans Mono", iconSize, QFont::Bold);

    // Shrink font until it fits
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

    int trayHeight = 38; // your measured tray slot height
    qDebug() << "Tray icon slot height set to:" << trayHeight << "px";

    // Manual loop with 10 ms sleep
    while (running) {
        QDateTime now = QDateTime::currentDateTime();

        QString fullStr = now.toString("HH:mm:ss.zzz");
        QString msStr   = now.toString("zzz");

        QPixmap pixmap = makeClockPixmap(msStr, trayHeight);
        trayIcon.setIcon(QIcon(pixmap));
        trayIcon.setToolTip(fullStr);

        app.processEvents();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    return 0;
}

int main(int argc, char *argv[]) {
    pid_t pid = fork();
    if (pid < 0) {
        // fork failed
        perror("fork");
        exit(EXIT_FAILURE);
    }
    if (pid > 0) {
        // parent exits immediately
        exit(EXIT_SUCCESS);
    }

    // child continues
    // detach from terminal
    setsid();

    // optionally change working dir and reset file permissions
    chdir("/");
    umask(0);

    // run the Qt tray clock
    return runClockApp(argc, argv);
}

