/********************************************************************************
** Form generated from reading UI file 'clamdmanager.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_CLAMDMANAGER_H
#define UI_CLAMDMANAGER_H

#include <QtCore/QLocale>
#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPlainTextEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_clamdManager
{
public:
    QGridLayout *gridLayout_16;
    QFrame *frame;
    QGridLayout *gridLayout_5;
    QTabWidget *tabWidget;
    QWidget *tab;
    QGridLayout *gridLayout_8;
    QFrame *clamdFrame;
    QGridLayout *gridLayout_7;
    QPlainTextEdit *clamdLogPlainTextEdit;
    QHBoxLayout *horizontalLayout;
    QLabel *clamdIconLabel;
    QLabel *clamdLabel;
    QSpacerItem *horizontalSpacer_2;
    QPushButton *startStopClamdPushButton;
    QWidget *tab_2;
    QVBoxLayout *verticalLayout_4;
    QFrame *headlineFrame;
    QHBoxLayout *horizontalLayout_4;
    QLabel *clamdIconLabel_2;
    QLabel *clamdLabel_2;
    QPushButton *restartClamdPushButton;
    QFrame *clamdSettingsFrame;
    QGridLayout *gridLayout_2;
    QSpacerItem *horizontalSpacer_3;
    QLabel *clamdLabel_3;
    QFrame *clamdSelectionFrame;
    QHBoxLayout *horizontalLayout_6;
    QScrollArea *scrollArea_2;
    QWidget *scrollAreaWidgetContents_2;
    QVBoxLayout *verticalLayout_2;
    QVBoxLayout *layout1;
    QSpacerItem *verticalSpacer;
    QCheckBox *startClamdOnStartupCheckBox;
    QFrame *clamonaccSettingsFrame;
    QGridLayout *gridLayout;
    QLabel *clamonaccLabel;
    QFrame *clamonaccSelectionFrame;
    QVBoxLayout *verticalLayout_3;
    QFrame *folderMonitoringFrame;
    QHBoxLayout *horizontalLayout_2;
    QLabel *folderIconLabel;
    QLabel *monitoringLabel;
    QComboBox *monitoringComboBox;
    QPushButton *monitoringAddButton;
    QPushButton *monitoringDelButton;
    QScrollArea *scrollArea;
    QWidget *scrollAreaWidgetContents;
    QVBoxLayout *verticalLayout;
    QVBoxLayout *layout2;
    QSpacerItem *verticalSpacer_2;
    QSpacerItem *horizontalSpacer;

    void setupUi(QWidget *clamdManager)
    {
        if (clamdManager->objectName().isEmpty())
            clamdManager->setObjectName(QString::fromUtf8("clamdManager"));
        clamdManager->resize(991, 675);
        clamdManager->setMinimumSize(QSize(0, 0));
        gridLayout_16 = new QGridLayout(clamdManager);
        gridLayout_16->setObjectName(QString::fromUtf8("gridLayout_16"));
        frame = new QFrame(clamdManager);
        frame->setObjectName(QString::fromUtf8("frame"));
        frame->setFrameShape(QFrame::StyledPanel);
        frame->setFrameShadow(QFrame::Raised);
        gridLayout_5 = new QGridLayout(frame);
        gridLayout_5->setObjectName(QString::fromUtf8("gridLayout_5"));
        tabWidget = new QTabWidget(frame);
        tabWidget->setObjectName(QString::fromUtf8("tabWidget"));
        tabWidget->setStyleSheet(QString::fromUtf8(""));
        tab = new QWidget();
        tab->setObjectName(QString::fromUtf8("tab"));
        gridLayout_8 = new QGridLayout(tab);
        gridLayout_8->setObjectName(QString::fromUtf8("gridLayout_8"));
        clamdFrame = new QFrame(tab);
        clamdFrame->setObjectName(QString::fromUtf8("clamdFrame"));
        clamdFrame->setStyleSheet(QString::fromUtf8("padding:5px;"));
        clamdFrame->setFrameShape(QFrame::StyledPanel);
        clamdFrame->setFrameShadow(QFrame::Raised);
        gridLayout_7 = new QGridLayout(clamdFrame);
        gridLayout_7->setObjectName(QString::fromUtf8("gridLayout_7"));
        clamdLogPlainTextEdit = new QPlainTextEdit(clamdFrame);
        clamdLogPlainTextEdit->setObjectName(QString::fromUtf8("clamdLogPlainTextEdit"));
        clamdLogPlainTextEdit->setStyleSheet(QString::fromUtf8(""));
        clamdLogPlainTextEdit->setReadOnly(true);

        gridLayout_7->addWidget(clamdLogPlainTextEdit, 2, 1, 1, 2);

        horizontalLayout = new QHBoxLayout();
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        clamdIconLabel = new QLabel(clamdFrame);
        clamdIconLabel->setObjectName(QString::fromUtf8("clamdIconLabel"));
        clamdIconLabel->setStyleSheet(QString::fromUtf8(""));
        clamdIconLabel->setPixmap(QPixmap(QString::fromUtf8(":/icons/icons/onaccess.png")));

        horizontalLayout->addWidget(clamdIconLabel);

        clamdLabel = new QLabel(clamdFrame);
        clamdLabel->setObjectName(QString::fromUtf8("clamdLabel"));
        clamdLabel->setStyleSheet(QString::fromUtf8("margin-left:10px;font-size:16px;font-weight:bold;"));

        horizontalLayout->addWidget(clamdLabel);

        horizontalSpacer_2 = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout->addItem(horizontalSpacer_2);


        gridLayout_7->addLayout(horizontalLayout, 0, 1, 1, 2);

        startStopClamdPushButton = new QPushButton(clamdFrame);
        startStopClamdPushButton->setObjectName(QString::fromUtf8("startStopClamdPushButton"));
        startStopClamdPushButton->setStyleSheet(QString::fromUtf8(""));
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/icons/icons/startclamd.png"), QSize(), QIcon::Normal, QIcon::Off);
        startStopClamdPushButton->setIcon(icon);
        startStopClamdPushButton->setIconSize(QSize(24, 24));

        gridLayout_7->addWidget(startStopClamdPushButton, 1, 1, 1, 2);


        gridLayout_8->addWidget(clamdFrame, 0, 0, 1, 1);

        QIcon icon1;
        icon1.addFile(QString::fromUtf8(":/icons/icons/crosshair.png"), QSize(), QIcon::Normal, QIcon::Off);
        tabWidget->addTab(tab, icon1, QString());
        tab_2 = new QWidget();
        tab_2->setObjectName(QString::fromUtf8("tab_2"));
        verticalLayout_4 = new QVBoxLayout(tab_2);
        verticalLayout_4->setObjectName(QString::fromUtf8("verticalLayout_4"));
        headlineFrame = new QFrame(tab_2);
        headlineFrame->setObjectName(QString::fromUtf8("headlineFrame"));
        headlineFrame->setMinimumSize(QSize(0, 0));
        headlineFrame->setFrameShape(QFrame::NoFrame);
        headlineFrame->setFrameShadow(QFrame::Raised);
        horizontalLayout_4 = new QHBoxLayout(headlineFrame);
        horizontalLayout_4->setObjectName(QString::fromUtf8("horizontalLayout_4"));
        clamdIconLabel_2 = new QLabel(headlineFrame);
        clamdIconLabel_2->setObjectName(QString::fromUtf8("clamdIconLabel_2"));
        clamdIconLabel_2->setMinimumSize(QSize(48, 48));
        clamdIconLabel_2->setMaximumSize(QSize(48, 48));
        clamdIconLabel_2->setPixmap(QPixmap(QString::fromUtf8(":/icons/icons/options.png")));
        clamdIconLabel_2->setScaledContents(true);

        horizontalLayout_4->addWidget(clamdIconLabel_2);

        clamdLabel_2 = new QLabel(headlineFrame);
        clamdLabel_2->setObjectName(QString::fromUtf8("clamdLabel_2"));
        clamdLabel_2->setMinimumSize(QSize(0, 36));
        clamdLabel_2->setMaximumSize(QSize(16777215, 36));
        clamdLabel_2->setStyleSheet(QString::fromUtf8("margin-left:10px;font-size:16px;font-weight:bold;"));

        horizontalLayout_4->addWidget(clamdLabel_2);

        restartClamdPushButton = new QPushButton(headlineFrame);
        restartClamdPushButton->setObjectName(QString::fromUtf8("restartClamdPushButton"));
        restartClamdPushButton->setEnabled(true);
        restartClamdPushButton->setMinimumSize(QSize(50, 36));
        restartClamdPushButton->setMaximumSize(QSize(50, 36));
        restartClamdPushButton->setAutoFillBackground(false);
        restartClamdPushButton->setStyleSheet(QString::fromUtf8(""));
        QIcon icon2;
        icon2.addFile(QString::fromUtf8(":/icons/icons/restart.png"), QSize(), QIcon::Normal, QIcon::Off);
        restartClamdPushButton->setIcon(icon2);
        restartClamdPushButton->setIconSize(QSize(22, 22));

        horizontalLayout_4->addWidget(restartClamdPushButton);


        verticalLayout_4->addWidget(headlineFrame);

        clamdSettingsFrame = new QFrame(tab_2);
        clamdSettingsFrame->setObjectName(QString::fromUtf8("clamdSettingsFrame"));
        QSizePolicy sizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(1);
        sizePolicy.setHeightForWidth(clamdSettingsFrame->sizePolicy().hasHeightForWidth());
        clamdSettingsFrame->setSizePolicy(sizePolicy);
        clamdSettingsFrame->setMinimumSize(QSize(0, 200));
        clamdSettingsFrame->setFrameShape(QFrame::Panel);
        clamdSettingsFrame->setFrameShadow(QFrame::Raised);
        gridLayout_2 = new QGridLayout(clamdSettingsFrame);
        gridLayout_2->setObjectName(QString::fromUtf8("gridLayout_2"));
        horizontalSpacer_3 = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout_2->addItem(horizontalSpacer_3, 0, 2, 1, 1);

        clamdLabel_3 = new QLabel(clamdSettingsFrame);
        clamdLabel_3->setObjectName(QString::fromUtf8("clamdLabel_3"));
        clamdLabel_3->setMinimumSize(QSize(180, 0));
        QFont font;
        font.setPointSize(12);
        clamdLabel_3->setFont(font);
        clamdLabel_3->setStyleSheet(QString::fromUtf8("padding:3"));
        clamdLabel_3->setFrameShape(QFrame::WinPanel);
        clamdLabel_3->setFrameShadow(QFrame::Raised);

        gridLayout_2->addWidget(clamdLabel_3, 0, 0, 1, 1);

        clamdSelectionFrame = new QFrame(clamdSettingsFrame);
        clamdSelectionFrame->setObjectName(QString::fromUtf8("clamdSelectionFrame"));
        horizontalLayout_6 = new QHBoxLayout(clamdSelectionFrame);
        horizontalLayout_6->setObjectName(QString::fromUtf8("horizontalLayout_6"));
        scrollArea_2 = new QScrollArea(clamdSelectionFrame);
        scrollArea_2->setObjectName(QString::fromUtf8("scrollArea_2"));
        scrollArea_2->setWidgetResizable(true);
        scrollAreaWidgetContents_2 = new QWidget();
        scrollAreaWidgetContents_2->setObjectName(QString::fromUtf8("scrollAreaWidgetContents_2"));
        scrollAreaWidgetContents_2->setGeometry(QRect(0, 0, 891, 179));
        verticalLayout_2 = new QVBoxLayout(scrollAreaWidgetContents_2);
        verticalLayout_2->setObjectName(QString::fromUtf8("verticalLayout_2"));
        layout1 = new QVBoxLayout();
        layout1->setObjectName(QString::fromUtf8("layout1"));
        layout1->setSizeConstraint(QLayout::SetMinimumSize);

        verticalLayout_2->addLayout(layout1);

        verticalSpacer = new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding);

        verticalLayout_2->addItem(verticalSpacer);

        scrollArea_2->setWidget(scrollAreaWidgetContents_2);

        horizontalLayout_6->addWidget(scrollArea_2);


        gridLayout_2->addWidget(clamdSelectionFrame, 1, 0, 1, 3);

        startClamdOnStartupCheckBox = new QCheckBox(clamdSettingsFrame);
        startClamdOnStartupCheckBox->setObjectName(QString::fromUtf8("startClamdOnStartupCheckBox"));
        startClamdOnStartupCheckBox->setMinimumSize(QSize(0, 0));

        gridLayout_2->addWidget(startClamdOnStartupCheckBox, 0, 1, 1, 1);


        verticalLayout_4->addWidget(clamdSettingsFrame);

        clamonaccSettingsFrame = new QFrame(tab_2);
        clamonaccSettingsFrame->setObjectName(QString::fromUtf8("clamonaccSettingsFrame"));
        sizePolicy.setHeightForWidth(clamonaccSettingsFrame->sizePolicy().hasHeightForWidth());
        clamonaccSettingsFrame->setSizePolicy(sizePolicy);
        clamonaccSettingsFrame->setMinimumSize(QSize(0, 0));
        clamonaccSettingsFrame->setFrameShape(QFrame::Panel);
        clamonaccSettingsFrame->setFrameShadow(QFrame::Raised);
        gridLayout = new QGridLayout(clamonaccSettingsFrame);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        clamonaccLabel = new QLabel(clamonaccSettingsFrame);
        clamonaccLabel->setObjectName(QString::fromUtf8("clamonaccLabel"));
        clamonaccLabel->setMinimumSize(QSize(180, 0));
        clamonaccLabel->setFont(font);
        clamonaccLabel->setStyleSheet(QString::fromUtf8("padding:3"));
        clamonaccLabel->setFrameShape(QFrame::WinPanel);
        clamonaccLabel->setFrameShadow(QFrame::Raised);

        gridLayout->addWidget(clamonaccLabel, 0, 0, 1, 1);

        clamonaccSelectionFrame = new QFrame(clamonaccSettingsFrame);
        clamonaccSelectionFrame->setObjectName(QString::fromUtf8("clamonaccSelectionFrame"));
        verticalLayout_3 = new QVBoxLayout(clamonaccSelectionFrame);
        verticalLayout_3->setObjectName(QString::fromUtf8("verticalLayout_3"));
        folderMonitoringFrame = new QFrame(clamonaccSelectionFrame);
        folderMonitoringFrame->setObjectName(QString::fromUtf8("folderMonitoringFrame"));
        folderMonitoringFrame->setAutoFillBackground(false);
        folderMonitoringFrame->setStyleSheet(QString::fromUtf8(""));
        folderMonitoringFrame->setFrameShape(QFrame::WinPanel);
        folderMonitoringFrame->setFrameShadow(QFrame::Raised);
        horizontalLayout_2 = new QHBoxLayout(folderMonitoringFrame);
        horizontalLayout_2->setObjectName(QString::fromUtf8("horizontalLayout_2"));
        folderIconLabel = new QLabel(folderMonitoringFrame);
        folderIconLabel->setObjectName(QString::fromUtf8("folderIconLabel"));
        folderIconLabel->setMaximumSize(QSize(40, 40));
        folderIconLabel->setStyleSheet(QString::fromUtf8(""));
        folderIconLabel->setPixmap(QPixmap(QString::fromUtf8(":/icons/icons/homefolder.png")));
        folderIconLabel->setScaledContents(true);

        horizontalLayout_2->addWidget(folderIconLabel);

        monitoringLabel = new QLabel(folderMonitoringFrame);
        monitoringLabel->setObjectName(QString::fromUtf8("monitoringLabel"));
        monitoringLabel->setMaximumSize(QSize(200, 16777215));
        monitoringLabel->setStyleSheet(QString::fromUtf8("font-weight:bold;"));
        monitoringLabel->setLocale(QLocale(QLocale::Portuguese, QLocale::Brazil));
        monitoringLabel->setFrameShape(QFrame::NoFrame);
        monitoringLabel->setFrameShadow(QFrame::Sunken);

        horizontalLayout_2->addWidget(monitoringLabel);

        monitoringComboBox = new QComboBox(folderMonitoringFrame);
        monitoringComboBox->setObjectName(QString::fromUtf8("monitoringComboBox"));

        horizontalLayout_2->addWidget(monitoringComboBox);

        monitoringAddButton = new QPushButton(folderMonitoringFrame);
        monitoringAddButton->setObjectName(QString::fromUtf8("monitoringAddButton"));
        monitoringAddButton->setMaximumSize(QSize(50, 16777215));
        monitoringAddButton->setStyleSheet(QString::fromUtf8(""));
        QIcon icon3;
        icon3.addFile(QString::fromUtf8(":/icons/icons/add.png"), QSize(), QIcon::Normal, QIcon::Off);
        monitoringAddButton->setIcon(icon3);
        monitoringAddButton->setIconSize(QSize(22, 22));

        horizontalLayout_2->addWidget(monitoringAddButton);

        monitoringDelButton = new QPushButton(folderMonitoringFrame);
        monitoringDelButton->setObjectName(QString::fromUtf8("monitoringDelButton"));
        monitoringDelButton->setMaximumSize(QSize(50, 16777215));
        QIcon icon4;
        icon4.addFile(QString::fromUtf8(":/icons/icons/trash-can.png"), QSize(), QIcon::Normal, QIcon::Off);
        monitoringDelButton->setIcon(icon4);
        monitoringDelButton->setIconSize(QSize(22, 22));

        horizontalLayout_2->addWidget(monitoringDelButton);


        verticalLayout_3->addWidget(folderMonitoringFrame);

        scrollArea = new QScrollArea(clamonaccSelectionFrame);
        scrollArea->setObjectName(QString::fromUtf8("scrollArea"));
        scrollArea->setWidgetResizable(true);
        scrollAreaWidgetContents = new QWidget();
        scrollAreaWidgetContents->setObjectName(QString::fromUtf8("scrollAreaWidgetContents"));
        scrollAreaWidgetContents->setGeometry(QRect(0, 0, 891, 110));
        verticalLayout = new QVBoxLayout(scrollAreaWidgetContents);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        layout2 = new QVBoxLayout();
        layout2->setObjectName(QString::fromUtf8("layout2"));

        verticalLayout->addLayout(layout2);

        verticalSpacer_2 = new QSpacerItem(20, 113, QSizePolicy::Minimum, QSizePolicy::Expanding);

        verticalLayout->addItem(verticalSpacer_2);

        scrollArea->setWidget(scrollAreaWidgetContents);

        verticalLayout_3->addWidget(scrollArea);


        gridLayout->addWidget(clamonaccSelectionFrame, 1, 0, 1, 2);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout->addItem(horizontalSpacer, 0, 1, 1, 1);


        verticalLayout_4->addWidget(clamonaccSettingsFrame);

        QIcon icon5;
        icon5.addFile(QString::fromUtf8(":/icons/icons/options.png"), QSize(), QIcon::Normal, QIcon::Off);
        tabWidget->addTab(tab_2, icon5, QString());

        gridLayout_5->addWidget(tabWidget, 0, 1, 1, 1);


        gridLayout_16->addWidget(frame, 0, 0, 1, 1);


        retranslateUi(clamdManager);
        QObject::connect(restartClamdPushButton, SIGNAL(clicked()), clamdManager, SLOT(slot_restartClamdButtonClicked()));
        QObject::connect(startStopClamdPushButton, SIGNAL(clicked()), clamdManager, SLOT(slot_clamdStartStopButtonClicked()));
        QObject::connect(startClamdOnStartupCheckBox, SIGNAL(clicked()), clamdManager, SLOT(slot_startClamdOnStartupCheckBoxClicked()));
        QObject::connect(monitoringDelButton, SIGNAL(clicked()), clamdManager, SLOT(slot_monitoringDelButtonClicked()));
        QObject::connect(monitoringAddButton, SIGNAL(clicked()), clamdManager, SLOT(slot_monitoringAddButtonClicked()));

        tabWidget->setCurrentIndex(0);


        QMetaObject::connectSlotsByName(clamdManager);
    } // setupUi

    void retranslateUi(QWidget *clamdManager)
    {
        clamdManager->setWindowTitle(QCoreApplication::translate("clamdManager", "Form", nullptr));
        clamdIconLabel->setText(QString());
        clamdLabel->setText(QCoreApplication::translate("clamdManager", "Clamd & Scan on Access", nullptr));
        startStopClamdPushButton->setText(QCoreApplication::translate("clamdManager", "  clamd not running - start clamd", nullptr));
        tabWidget->setTabText(tabWidget->indexOf(tab), QCoreApplication::translate("clamdManager", "Clamd && Scan on Access", nullptr));
        clamdIconLabel_2->setText(QString());
        clamdLabel_2->setText(QCoreApplication::translate("clamdManager", "Clamd & Scan on Access Settings", nullptr));
#if QT_CONFIG(tooltip)
        restartClamdPushButton->setToolTip(QCoreApplication::translate("clamdManager", "Clamd has to be restarted\n"
"for changes made to take effect.", nullptr));
#endif // QT_CONFIG(tooltip)
        restartClamdPushButton->setText(QString());
        clamdLabel_3->setText(QCoreApplication::translate("clamdManager", "Clamd Settings", nullptr));
        startClamdOnStartupCheckBox->setText(QCoreApplication::translate("clamdManager", "Start Clamd on Startup", nullptr));
        clamonaccLabel->setText(QCoreApplication::translate("clamdManager", "ClamonAcc Settings", nullptr));
        folderIconLabel->setText(QString());
        monitoringLabel->setText(QCoreApplication::translate("clamdManager", "Folder under monitoring", nullptr));
        monitoringAddButton->setText(QString());
        monitoringDelButton->setText(QString());
        tabWidget->setTabText(tabWidget->indexOf(tab_2), QCoreApplication::translate("clamdManager", "Clamd && Scan on Access Settings", nullptr));
    } // retranslateUi

};

namespace Ui {
    class clamdManager: public Ui_clamdManager {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_CLAMDMANAGER_H
