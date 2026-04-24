/********************************************************************************
** Form generated from reading UI file 'main_window.ui'
**
** Created by: Qt User Interface Compiler version 5.15.18
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_MAIN_WINDOW_H
#define UI_MAIN_WINDOW_H

#include <QtCore/QVariant>
#include <QtWidgets/QAction>
#include <QtWidgets/QApplication>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QMainWindow>
#include <QtWidgets/QMenu>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QStatusBar>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_MainWindow
{
public:
    QAction *about;
    QAction *aboutQt;
    QAction *preferences;
    QAction *quit;
    QWidget *widgetMain;
    QVBoxLayout *layoutMain;
    QTabWidget *tabs;
    QWidget *widget;
    QVBoxLayout *verticalLayout;
    QListWidget *remotes;
    QHBoxLayout *horizontalLayout;
    QPushButton *config;
    QPushButton *refresh;
    QSpacerItem *horizontalSpacer;
    QPushButton *open;
    QWidget *tab;
    QVBoxLayout *verticalLayout_2;
    QScrollArea *jobsArea;
    QWidget *scrollAreaWidgetContents;
    QVBoxLayout *verticalLayout_4;
    QVBoxLayout *jobs;
    QLabel *noJobsAvailable;
    QSpacerItem *verticalSpacer;
    QMenuBar *menuBar;
    QMenu *menuFile;
    QMenu *menuHelp;
    QStatusBar *statusBar;

    void setupUi(QMainWindow *MainWindow)
    {
        if (MainWindow->objectName().isEmpty())
            MainWindow->setObjectName(QString::fromUtf8("MainWindow"));
        MainWindow->resize(658, 411);
        about = new QAction(MainWindow);
        about->setObjectName(QString::fromUtf8("about"));
        about->setMenuRole(QAction::AboutRole);
        aboutQt = new QAction(MainWindow);
        aboutQt->setObjectName(QString::fromUtf8("aboutQt"));
        aboutQt->setMenuRole(QAction::AboutQtRole);
        preferences = new QAction(MainWindow);
        preferences->setObjectName(QString::fromUtf8("preferences"));
        preferences->setMenuRole(QAction::PreferencesRole);
        quit = new QAction(MainWindow);
        quit->setObjectName(QString::fromUtf8("quit"));
        quit->setMenuRole(QAction::QuitRole);
        widgetMain = new QWidget(MainWindow);
        widgetMain->setObjectName(QString::fromUtf8("widgetMain"));
        layoutMain = new QVBoxLayout(widgetMain);
        layoutMain->setSpacing(0);
        layoutMain->setObjectName(QString::fromUtf8("layoutMain"));
        layoutMain->setContentsMargins(0, 0, 0, 0);
        tabs = new QTabWidget(widgetMain);
        tabs->setObjectName(QString::fromUtf8("tabs"));
        tabs->setTabsClosable(true);
        widget = new QWidget();
        widget->setObjectName(QString::fromUtf8("widget"));
        verticalLayout = new QVBoxLayout(widget);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        remotes = new QListWidget(widget);
        remotes->setObjectName(QString::fromUtf8("remotes"));
        remotes->setEditTriggers(QAbstractItemView::NoEditTriggers);
        remotes->setSelectionBehavior(QAbstractItemView::SelectRows);

        verticalLayout->addWidget(remotes);

        horizontalLayout = new QHBoxLayout();
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        config = new QPushButton(widget);
        config->setObjectName(QString::fromUtf8("config"));
        QSizePolicy sizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(config->sizePolicy().hasHeightForWidth());
        config->setSizePolicy(sizePolicy);

        horizontalLayout->addWidget(config);

        refresh = new QPushButton(widget);
        refresh->setObjectName(QString::fromUtf8("refresh"));

        horizontalLayout->addWidget(refresh);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout->addItem(horizontalSpacer);

        open = new QPushButton(widget);
        open->setObjectName(QString::fromUtf8("open"));
        open->setEnabled(false);

        horizontalLayout->addWidget(open);


        verticalLayout->addLayout(horizontalLayout);

        tabs->addTab(widget, QString());
        tab = new QWidget();
        tab->setObjectName(QString::fromUtf8("tab"));
        verticalLayout_2 = new QVBoxLayout(tab);
        verticalLayout_2->setObjectName(QString::fromUtf8("verticalLayout_2"));
        jobsArea = new QScrollArea(tab);
        jobsArea->setObjectName(QString::fromUtf8("jobsArea"));
        jobsArea->setWidgetResizable(true);
        scrollAreaWidgetContents = new QWidget();
        scrollAreaWidgetContents->setObjectName(QString::fromUtf8("scrollAreaWidgetContents"));
        scrollAreaWidgetContents->setGeometry(QRect(0, 0, 628, 305));
        verticalLayout_4 = new QVBoxLayout(scrollAreaWidgetContents);
        verticalLayout_4->setObjectName(QString::fromUtf8("verticalLayout_4"));
        verticalLayout_4->setContentsMargins(0, 0, 0, 0);
        jobs = new QVBoxLayout();
        jobs->setObjectName(QString::fromUtf8("jobs"));
        noJobsAvailable = new QLabel(scrollAreaWidgetContents);
        noJobsAvailable->setObjectName(QString::fromUtf8("noJobsAvailable"));

        jobs->addWidget(noJobsAvailable);

        verticalSpacer = new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding);

        jobs->addItem(verticalSpacer);


        verticalLayout_4->addLayout(jobs);

        jobsArea->setWidget(scrollAreaWidgetContents);

        verticalLayout_2->addWidget(jobsArea);

        tabs->addTab(tab, QString());

        layoutMain->addWidget(tabs);

        MainWindow->setCentralWidget(widgetMain);
        menuBar = new QMenuBar(MainWindow);
        menuBar->setObjectName(QString::fromUtf8("menuBar"));
        menuBar->setGeometry(QRect(0, 0, 658, 22));
        menuFile = new QMenu(menuBar);
        menuFile->setObjectName(QString::fromUtf8("menuFile"));
        menuHelp = new QMenu(menuBar);
        menuHelp->setObjectName(QString::fromUtf8("menuHelp"));
        MainWindow->setMenuBar(menuBar);
        statusBar = new QStatusBar(MainWindow);
        statusBar->setObjectName(QString::fromUtf8("statusBar"));
        MainWindow->setStatusBar(statusBar);
        QWidget::setTabOrder(tabs, remotes);
        QWidget::setTabOrder(remotes, config);
        QWidget::setTabOrder(config, refresh);
        QWidget::setTabOrder(refresh, open);
        QWidget::setTabOrder(open, jobsArea);

        menuBar->addAction(menuFile->menuAction());
        menuBar->addAction(menuHelp->menuAction());
        menuFile->addAction(preferences);
        menuFile->addSeparator();
        menuFile->addAction(quit);
        menuHelp->addAction(about);
        menuHelp->addAction(aboutQt);

        retranslateUi(MainWindow);

        tabs->setCurrentIndex(0);


        QMetaObject::connectSlotsByName(MainWindow);
    } // setupUi

    void retranslateUi(QMainWindow *MainWindow)
    {
        MainWindow->setWindowTitle(QCoreApplication::translate("MainWindow", "Rclone Browser", nullptr));
        about->setText(QCoreApplication::translate("MainWindow", "&About", nullptr));
        aboutQt->setText(QCoreApplication::translate("MainWindow", "About &Qt", nullptr));
        preferences->setText(QCoreApplication::translate("MainWindow", "&Preferences...", nullptr));
        quit->setText(QCoreApplication::translate("MainWindow", "&Quit", nullptr));
#if QT_CONFIG(shortcut)
        quit->setShortcut(QCoreApplication::translate("MainWindow", "Ctrl+Q", nullptr));
#endif // QT_CONFIG(shortcut)
        config->setText(QCoreApplication::translate("MainWindow", "&Config...", nullptr));
        refresh->setText(QCoreApplication::translate("MainWindow", "Refresh", nullptr));
        open->setText(QCoreApplication::translate("MainWindow", "&Open", nullptr));
        tabs->setTabText(tabs->indexOf(widget), QCoreApplication::translate("MainWindow", "Remotes", nullptr));
        noJobsAvailable->setText(QCoreApplication::translate("MainWindow", "No jobs are available", nullptr));
        tabs->setTabText(tabs->indexOf(tab), QCoreApplication::translate("MainWindow", "Jobs", nullptr));
        menuFile->setTitle(QCoreApplication::translate("MainWindow", "&File", nullptr));
        menuHelp->setTitle(QCoreApplication::translate("MainWindow", "&Help", nullptr));
    } // retranslateUi

};

namespace Ui {
    class MainWindow: public Ui_MainWindow {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_MAIN_WINDOW_H
