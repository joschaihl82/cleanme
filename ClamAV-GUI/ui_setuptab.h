/********************************************************************************
** Form generated from reading UI file 'setuptab.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_SETUPTAB_H
#define UI_SETUPTAB_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_setupTab
{
public:
    QGridLayout *gridLayout_10;
    QFrame *mainframe;
    QGridLayout *gridLayout_11;
    QFrame *wrapperFrame;
    QGridLayout *gridLayout_9;
    QFrame *freshclamSettingsFrame;
    QGridLayout *gridLayout_8;
    QFrame *freshclamFrame;
    QGridLayout *gridLayout;
    QLabel *freshclamPathLabel;
    QLabel *freshclamStatusLabel;
    QLabel *freshclamActivityLabel;
    QLabel *freshclamStatus;
    QPushButton *freshclamPushButton;
    QLabel *freshclamPID;
    QLabel *freshclamPIDLabel;
    QLabel *freshclamPath;
    QFrame *frame;
    QVBoxLayout *verticalLayout_3;
    QHBoxLayout *horizontalLayout;
    QLabel *label;
    QLabel *label_2;
    QLabel *label_3;
    QComboBox *clamdscanComboBox;
    QFrame *clamdFrame;
    QGridLayout *gridLayout_5;
    QLabel *clamdPID;
    QLabel *clamdPathLabel;
    QLabel *clamdStatusLabel;
    QLabel *clamdActivityLabel;
    QLabel *clamdStatus;
    QLabel *clamdPIDLabel;
    QPushButton *clamdPushButton;
    QLabel *clamdPath;
    QFrame *databaseFrame;
    QGridLayout *gridLayout_7;
    QLabel *databaseDailyFile;
    QLabel *databaseBytecodeFile;
    QLabel *databaseMainFile;
    QLabel *databaseDailyFileLabel;
    QLabel *databasePathLabel;
    QLabel *databaseMainFileLabel;
    QHBoxLayout *databaseHeaderLayout;
    QLabel *databaseHeaderIconLabel;
    QLabel *databaseHeaderLabel;
    QLabel *databaseBytecodeFileLabel;
    QLabel *databasePath;
    QLabel *databaseLastUpdateLabel;
    QLabel *databaseLastUpdate;
    QFrame *clamonaccFrame;
    QGridLayout *gridLayout_6;
    QLabel *clamonaccPIDLabel;
    QLabel *clamonaccStatusLabel;
    QLabel *clamonaccStatus;
    QLabel *clamonaccActivityLabel;
    QPushButton *clamonaccPushButton;
    QLabel *clamonaccPID;
    QLabel *clamonaccPath;
    QLabel *clamonaccPathLabel;
    QFrame *setupFrame;
    QVBoxLayout *verticalLayout_2;
    QFrame *languageFrame;
    QGridLayout *gridLayout_3;
    QGridLayout *gridLayout_2;
    QLabel *languageLabel;
    QLabel *languageImageLabel;
    QComboBox *languageSelectComboBox;
    QFrame *windowstateFrame;
    QGridLayout *gridLayout_4;
    QLabel *windowStateIconFrame;
    QLabel *windowStateLabel;
    QComboBox *windowStateComboBox;
    QSpacerItem *verticalSpacer_3;
    QFrame *frame_2;
    QVBoxLayout *verticalLayout;
    QCheckBox *logHighlighterCheckBox;
    QFrame *clamavSysteStatusHeaderFrame;
    QHBoxLayout *horizontalLayout_5;
    QLabel *clamavSystemStatusHeaderIconLabel;
    QLabel *clamavSystemStatusHeaderLabel;
    QSpacerItem *horizontalSpacer;
    QSpacerItem *verticalSpacer;

    void setupUi(QWidget *setupTab)
    {
        if (setupTab->objectName().isEmpty())
            setupTab->setObjectName(QString::fromUtf8("setupTab"));
        setupTab->resize(968, 700);
        setupTab->setMinimumSize(QSize(0, 0));
        setupTab->setAutoFillBackground(false);
        setupTab->setStyleSheet(QString::fromUtf8(""));
        gridLayout_10 = new QGridLayout(setupTab);
        gridLayout_10->setObjectName(QString::fromUtf8("gridLayout_10"));
        mainframe = new QFrame(setupTab);
        mainframe->setObjectName(QString::fromUtf8("mainframe"));
        mainframe->setFrameShape(QFrame::StyledPanel);
        mainframe->setFrameShadow(QFrame::Raised);
        gridLayout_11 = new QGridLayout(mainframe);
        gridLayout_11->setObjectName(QString::fromUtf8("gridLayout_11"));
        wrapperFrame = new QFrame(mainframe);
        wrapperFrame->setObjectName(QString::fromUtf8("wrapperFrame"));
        wrapperFrame->setFrameShape(QFrame::WinPanel);
        wrapperFrame->setFrameShadow(QFrame::Raised);
        gridLayout_9 = new QGridLayout(wrapperFrame);
        gridLayout_9->setObjectName(QString::fromUtf8("gridLayout_9"));
        freshclamSettingsFrame = new QFrame(wrapperFrame);
        freshclamSettingsFrame->setObjectName(QString::fromUtf8("freshclamSettingsFrame"));
        freshclamSettingsFrame->setStyleSheet(QString::fromUtf8(""));
        freshclamSettingsFrame->setFrameShape(QFrame::WinPanel);
        freshclamSettingsFrame->setFrameShadow(QFrame::Raised);
        gridLayout_8 = new QGridLayout(freshclamSettingsFrame);
        gridLayout_8->setObjectName(QString::fromUtf8("gridLayout_8"));
        freshclamFrame = new QFrame(freshclamSettingsFrame);
        freshclamFrame->setObjectName(QString::fromUtf8("freshclamFrame"));
        freshclamFrame->setFrameShape(QFrame::WinPanel);
        freshclamFrame->setFrameShadow(QFrame::Raised);
        gridLayout = new QGridLayout(freshclamFrame);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        freshclamPathLabel = new QLabel(freshclamFrame);
        freshclamPathLabel->setObjectName(QString::fromUtf8("freshclamPathLabel"));
        QSizePolicy sizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(freshclamPathLabel->sizePolicy().hasHeightForWidth());
        freshclamPathLabel->setSizePolicy(sizePolicy);
        freshclamPathLabel->setMinimumSize(QSize(0, 0));
        freshclamPathLabel->setMaximumSize(QSize(100, 16777215));
        freshclamPathLabel->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);

        gridLayout->addWidget(freshclamPathLabel, 1, 0, 1, 1);

        freshclamStatusLabel = new QLabel(freshclamFrame);
        freshclamStatusLabel->setObjectName(QString::fromUtf8("freshclamStatusLabel"));
        sizePolicy.setHeightForWidth(freshclamStatusLabel->sizePolicy().hasHeightForWidth());
        freshclamStatusLabel->setSizePolicy(sizePolicy);
        freshclamStatusLabel->setMinimumSize(QSize(0, 0));
        freshclamStatusLabel->setMaximumSize(QSize(100, 16777215));
        freshclamStatusLabel->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);

        gridLayout->addWidget(freshclamStatusLabel, 2, 0, 1, 1);

        freshclamActivityLabel = new QLabel(freshclamFrame);
        freshclamActivityLabel->setObjectName(QString::fromUtf8("freshclamActivityLabel"));
        freshclamActivityLabel->setMinimumSize(QSize(40, 20));
        freshclamActivityLabel->setMaximumSize(QSize(40, 20));
        freshclamActivityLabel->setPixmap(QPixmap(QString::fromUtf8(":/icons/icons/gifs/activity.gif")));
        freshclamActivityLabel->setScaledContents(true);

        gridLayout->addWidget(freshclamActivityLabel, 2, 3, 1, 1);

        freshclamStatus = new QLabel(freshclamFrame);
        freshclamStatus->setObjectName(QString::fromUtf8("freshclamStatus"));
        QSizePolicy sizePolicy1(QSizePolicy::MinimumExpanding, QSizePolicy::Preferred);
        sizePolicy1.setHorizontalStretch(0);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(freshclamStatus->sizePolicy().hasHeightForWidth());
        freshclamStatus->setSizePolicy(sizePolicy1);
        freshclamStatus->setStyleSheet(QString::fromUtf8("padding:3px;"));
        freshclamStatus->setFrameShape(QFrame::Panel);
        freshclamStatus->setFrameShadow(QFrame::Sunken);

        gridLayout->addWidget(freshclamStatus, 2, 1, 1, 2);

        freshclamPushButton = new QPushButton(freshclamFrame);
        freshclamPushButton->setObjectName(QString::fromUtf8("freshclamPushButton"));
        freshclamPushButton->setStyleSheet(QString::fromUtf8("font-size:16px;font-weight:bold;"));
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/icons/icons/freshclam.png"), QSize(), QIcon::Normal, QIcon::Off);
        freshclamPushButton->setIcon(icon);
        freshclamPushButton->setIconSize(QSize(32, 32));

        gridLayout->addWidget(freshclamPushButton, 0, 0, 1, 4);

        freshclamPID = new QLabel(freshclamFrame);
        freshclamPID->setObjectName(QString::fromUtf8("freshclamPID"));
        sizePolicy1.setHeightForWidth(freshclamPID->sizePolicy().hasHeightForWidth());
        freshclamPID->setSizePolicy(sizePolicy1);
        freshclamPID->setStyleSheet(QString::fromUtf8("padding:3px;"));
        freshclamPID->setFrameShape(QFrame::Panel);
        freshclamPID->setFrameShadow(QFrame::Sunken);

        gridLayout->addWidget(freshclamPID, 3, 1, 1, 3);

        freshclamPIDLabel = new QLabel(freshclamFrame);
        freshclamPIDLabel->setObjectName(QString::fromUtf8("freshclamPIDLabel"));
        sizePolicy.setHeightForWidth(freshclamPIDLabel->sizePolicy().hasHeightForWidth());
        freshclamPIDLabel->setSizePolicy(sizePolicy);
        freshclamPIDLabel->setMinimumSize(QSize(0, 0));
        freshclamPIDLabel->setMaximumSize(QSize(100, 16777215));
        freshclamPIDLabel->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);

        gridLayout->addWidget(freshclamPIDLabel, 3, 0, 1, 1);

        freshclamPath = new QLabel(freshclamFrame);
        freshclamPath->setObjectName(QString::fromUtf8("freshclamPath"));
        sizePolicy1.setHeightForWidth(freshclamPath->sizePolicy().hasHeightForWidth());
        freshclamPath->setSizePolicy(sizePolicy1);
        freshclamPath->setStyleSheet(QString::fromUtf8("padding:3px;"));
        freshclamPath->setFrameShape(QFrame::Panel);
        freshclamPath->setFrameShadow(QFrame::Sunken);

        gridLayout->addWidget(freshclamPath, 1, 1, 1, 3);


        gridLayout_8->addWidget(freshclamFrame, 0, 0, 1, 1);

        frame = new QFrame(freshclamSettingsFrame);
        frame->setObjectName(QString::fromUtf8("frame"));
        frame->setMinimumSize(QSize(0, 50));
        frame->setFrameShape(QFrame::WinPanel);
        frame->setFrameShadow(QFrame::Raised);
        verticalLayout_3 = new QVBoxLayout(frame);
        verticalLayout_3->setObjectName(QString::fromUtf8("verticalLayout_3"));
        horizontalLayout = new QHBoxLayout();
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        label = new QLabel(frame);
        label->setObjectName(QString::fromUtf8("label"));
        QSizePolicy sizePolicy2(QSizePolicy::Maximum, QSizePolicy::Minimum);
        sizePolicy2.setHorizontalStretch(0);
        sizePolicy2.setVerticalStretch(0);
        sizePolicy2.setHeightForWidth(label->sizePolicy().hasHeightForWidth());
        label->setSizePolicy(sizePolicy2);
        label->setMinimumSize(QSize(0, 0));
        label->setStyleSheet(QString::fromUtf8("width:16px;height:16px"));
        label->setPixmap(QPixmap(QString::fromUtf8(":/icons/icons/multithread.png")));
        label->setScaledContents(false);

        horizontalLayout->addWidget(label);

        label_2 = new QLabel(frame);
        label_2->setObjectName(QString::fromUtf8("label_2"));
        QSizePolicy sizePolicy3(QSizePolicy::Preferred, QSizePolicy::Preferred);
        sizePolicy3.setHorizontalStretch(0);
        sizePolicy3.setVerticalStretch(0);
        sizePolicy3.setHeightForWidth(label_2->sizePolicy().hasHeightForWidth());
        label_2->setSizePolicy(sizePolicy3);
        label_2->setStyleSheet(QString::fromUtf8("font-size:16px;font-weight:bold;"));
        label_2->setScaledContents(false);

        horizontalLayout->addWidget(label_2);


        verticalLayout_3->addLayout(horizontalLayout);

        label_3 = new QLabel(frame);
        label_3->setObjectName(QString::fromUtf8("label_3"));

        verticalLayout_3->addWidget(label_3);

        clamdscanComboBox = new QComboBox(frame);
        clamdscanComboBox->addItem(QString());
        clamdscanComboBox->addItem(QString());
        clamdscanComboBox->addItem(QString());
        clamdscanComboBox->addItem(QString());
        clamdscanComboBox->addItem(QString());
        clamdscanComboBox->setObjectName(QString::fromUtf8("clamdscanComboBox"));

        verticalLayout_3->addWidget(clamdscanComboBox);


        gridLayout_8->addWidget(frame, 0, 1, 1, 1);

        clamdFrame = new QFrame(freshclamSettingsFrame);
        clamdFrame->setObjectName(QString::fromUtf8("clamdFrame"));
        clamdFrame->setFrameShape(QFrame::WinPanel);
        clamdFrame->setFrameShadow(QFrame::Raised);
        gridLayout_5 = new QGridLayout(clamdFrame);
        gridLayout_5->setObjectName(QString::fromUtf8("gridLayout_5"));
        clamdPID = new QLabel(clamdFrame);
        clamdPID->setObjectName(QString::fromUtf8("clamdPID"));
        sizePolicy1.setHeightForWidth(clamdPID->sizePolicy().hasHeightForWidth());
        clamdPID->setSizePolicy(sizePolicy1);
        clamdPID->setStyleSheet(QString::fromUtf8("padding:3px;"));
        clamdPID->setFrameShape(QFrame::Panel);
        clamdPID->setFrameShadow(QFrame::Sunken);

        gridLayout_5->addWidget(clamdPID, 3, 1, 1, 2);

        clamdPathLabel = new QLabel(clamdFrame);
        clamdPathLabel->setObjectName(QString::fromUtf8("clamdPathLabel"));
        sizePolicy.setHeightForWidth(clamdPathLabel->sizePolicy().hasHeightForWidth());
        clamdPathLabel->setSizePolicy(sizePolicy);
        clamdPathLabel->setMinimumSize(QSize(0, 0));
        clamdPathLabel->setMaximumSize(QSize(100, 16777215));
        clamdPathLabel->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);

        gridLayout_5->addWidget(clamdPathLabel, 1, 0, 1, 1);

        clamdStatusLabel = new QLabel(clamdFrame);
        clamdStatusLabel->setObjectName(QString::fromUtf8("clamdStatusLabel"));
        sizePolicy.setHeightForWidth(clamdStatusLabel->sizePolicy().hasHeightForWidth());
        clamdStatusLabel->setSizePolicy(sizePolicy);
        clamdStatusLabel->setMinimumSize(QSize(0, 0));
        clamdStatusLabel->setMaximumSize(QSize(100, 16777215));
        clamdStatusLabel->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);

        gridLayout_5->addWidget(clamdStatusLabel, 2, 0, 1, 1);

        clamdActivityLabel = new QLabel(clamdFrame);
        clamdActivityLabel->setObjectName(QString::fromUtf8("clamdActivityLabel"));
        clamdActivityLabel->setMinimumSize(QSize(40, 20));
        clamdActivityLabel->setMaximumSize(QSize(40, 20));
        clamdActivityLabel->setPixmap(QPixmap(QString::fromUtf8(":/icons/icons/gifs/activity.gif")));
        clamdActivityLabel->setScaledContents(true);

        gridLayout_5->addWidget(clamdActivityLabel, 2, 2, 1, 1);

        clamdStatus = new QLabel(clamdFrame);
        clamdStatus->setObjectName(QString::fromUtf8("clamdStatus"));
        sizePolicy1.setHeightForWidth(clamdStatus->sizePolicy().hasHeightForWidth());
        clamdStatus->setSizePolicy(sizePolicy1);
        clamdStatus->setStyleSheet(QString::fromUtf8("padding:3px;"));
        clamdStatus->setFrameShape(QFrame::Panel);
        clamdStatus->setFrameShadow(QFrame::Sunken);

        gridLayout_5->addWidget(clamdStatus, 2, 1, 1, 1);

        clamdPIDLabel = new QLabel(clamdFrame);
        clamdPIDLabel->setObjectName(QString::fromUtf8("clamdPIDLabel"));
        sizePolicy.setHeightForWidth(clamdPIDLabel->sizePolicy().hasHeightForWidth());
        clamdPIDLabel->setSizePolicy(sizePolicy);
        clamdPIDLabel->setMinimumSize(QSize(0, 0));
        clamdPIDLabel->setMaximumSize(QSize(100, 16777215));
        clamdPIDLabel->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);

        gridLayout_5->addWidget(clamdPIDLabel, 3, 0, 1, 1);

        clamdPushButton = new QPushButton(clamdFrame);
        clamdPushButton->setObjectName(QString::fromUtf8("clamdPushButton"));
        clamdPushButton->setStyleSheet(QString::fromUtf8("font-size:16px;font-weight:bold;"));
        QIcon icon1;
        icon1.addFile(QString::fromUtf8(":/icons/icons/crosshair.png"), QSize(), QIcon::Normal, QIcon::Off);
        clamdPushButton->setIcon(icon1);
        clamdPushButton->setIconSize(QSize(32, 32));

        gridLayout_5->addWidget(clamdPushButton, 0, 0, 1, 3);

        clamdPath = new QLabel(clamdFrame);
        clamdPath->setObjectName(QString::fromUtf8("clamdPath"));
        sizePolicy1.setHeightForWidth(clamdPath->sizePolicy().hasHeightForWidth());
        clamdPath->setSizePolicy(sizePolicy1);
        clamdPath->setStyleSheet(QString::fromUtf8("padding:3px;"));
        clamdPath->setFrameShape(QFrame::Panel);
        clamdPath->setFrameShadow(QFrame::Sunken);

        gridLayout_5->addWidget(clamdPath, 1, 1, 1, 2);


        gridLayout_8->addWidget(clamdFrame, 1, 0, 1, 1);

        databaseFrame = new QFrame(freshclamSettingsFrame);
        databaseFrame->setObjectName(QString::fromUtf8("databaseFrame"));
        databaseFrame->setFrameShape(QFrame::WinPanel);
        databaseFrame->setFrameShadow(QFrame::Raised);
        gridLayout_7 = new QGridLayout(databaseFrame);
        gridLayout_7->setObjectName(QString::fromUtf8("gridLayout_7"));
        databaseDailyFile = new QLabel(databaseFrame);
        databaseDailyFile->setObjectName(QString::fromUtf8("databaseDailyFile"));
        sizePolicy1.setHeightForWidth(databaseDailyFile->sizePolicy().hasHeightForWidth());
        databaseDailyFile->setSizePolicy(sizePolicy1);
        databaseDailyFile->setMaximumSize(QSize(16777215, 16777215));
        databaseDailyFile->setStyleSheet(QString::fromUtf8("padding:3px;"));
        databaseDailyFile->setFrameShape(QFrame::Panel);
        databaseDailyFile->setFrameShadow(QFrame::Sunken);

        gridLayout_7->addWidget(databaseDailyFile, 4, 1, 1, 1);

        databaseBytecodeFile = new QLabel(databaseFrame);
        databaseBytecodeFile->setObjectName(QString::fromUtf8("databaseBytecodeFile"));
        sizePolicy1.setHeightForWidth(databaseBytecodeFile->sizePolicy().hasHeightForWidth());
        databaseBytecodeFile->setSizePolicy(sizePolicy1);
        databaseBytecodeFile->setMaximumSize(QSize(16777215, 16777215));
        databaseBytecodeFile->setStyleSheet(QString::fromUtf8("padding:3px;"));
        databaseBytecodeFile->setFrameShape(QFrame::Panel);
        databaseBytecodeFile->setFrameShadow(QFrame::Sunken);

        gridLayout_7->addWidget(databaseBytecodeFile, 5, 1, 1, 1);

        databaseMainFile = new QLabel(databaseFrame);
        databaseMainFile->setObjectName(QString::fromUtf8("databaseMainFile"));
        sizePolicy1.setHeightForWidth(databaseMainFile->sizePolicy().hasHeightForWidth());
        databaseMainFile->setSizePolicy(sizePolicy1);
        databaseMainFile->setMaximumSize(QSize(16777215, 16777215));
        databaseMainFile->setStyleSheet(QString::fromUtf8("padding:3px;"));
        databaseMainFile->setFrameShape(QFrame::Panel);
        databaseMainFile->setFrameShadow(QFrame::Sunken);

        gridLayout_7->addWidget(databaseMainFile, 3, 1, 1, 1);

        databaseDailyFileLabel = new QLabel(databaseFrame);
        databaseDailyFileLabel->setObjectName(QString::fromUtf8("databaseDailyFileLabel"));
        QSizePolicy sizePolicy4(QSizePolicy::Minimum, QSizePolicy::Preferred);
        sizePolicy4.setHorizontalStretch(0);
        sizePolicy4.setVerticalStretch(0);
        sizePolicy4.setHeightForWidth(databaseDailyFileLabel->sizePolicy().hasHeightForWidth());
        databaseDailyFileLabel->setSizePolicy(sizePolicy4);
        databaseDailyFileLabel->setMinimumSize(QSize(100, 0));
        databaseDailyFileLabel->setMaximumSize(QSize(16777215, 16777215));
        databaseDailyFileLabel->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);

        gridLayout_7->addWidget(databaseDailyFileLabel, 4, 0, 1, 1);

        databasePathLabel = new QLabel(databaseFrame);
        databasePathLabel->setObjectName(QString::fromUtf8("databasePathLabel"));
        sizePolicy4.setHeightForWidth(databasePathLabel->sizePolicy().hasHeightForWidth());
        databasePathLabel->setSizePolicy(sizePolicy4);
        databasePathLabel->setMinimumSize(QSize(0, 0));
        databasePathLabel->setMaximumSize(QSize(16777215, 16777215));
        databasePathLabel->setFrameShape(QFrame::NoFrame);
        databasePathLabel->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);

        gridLayout_7->addWidget(databasePathLabel, 1, 0, 1, 1);

        databaseMainFileLabel = new QLabel(databaseFrame);
        databaseMainFileLabel->setObjectName(QString::fromUtf8("databaseMainFileLabel"));
        sizePolicy4.setHeightForWidth(databaseMainFileLabel->sizePolicy().hasHeightForWidth());
        databaseMainFileLabel->setSizePolicy(sizePolicy4);
        databaseMainFileLabel->setMinimumSize(QSize(100, 0));
        databaseMainFileLabel->setMaximumSize(QSize(16777215, 16777215));
        databaseMainFileLabel->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);

        gridLayout_7->addWidget(databaseMainFileLabel, 3, 0, 1, 1);

        databaseHeaderLayout = new QHBoxLayout();
        databaseHeaderLayout->setObjectName(QString::fromUtf8("databaseHeaderLayout"));
        databaseHeaderIconLabel = new QLabel(databaseFrame);
        databaseHeaderIconLabel->setObjectName(QString::fromUtf8("databaseHeaderIconLabel"));
        databaseHeaderIconLabel->setMaximumSize(QSize(32, 32));
        databaseHeaderIconLabel->setPixmap(QPixmap(QString::fromUtf8(":/icons/icons/scanlimits.png")));
        databaseHeaderIconLabel->setScaledContents(true);

        databaseHeaderLayout->addWidget(databaseHeaderIconLabel);

        databaseHeaderLabel = new QLabel(databaseFrame);
        databaseHeaderLabel->setObjectName(QString::fromUtf8("databaseHeaderLabel"));
        databaseHeaderLabel->setStyleSheet(QString::fromUtf8("font-size:16px;font-weight:bold"));

        databaseHeaderLayout->addWidget(databaseHeaderLabel);


        gridLayout_7->addLayout(databaseHeaderLayout, 0, 0, 1, 2);

        databaseBytecodeFileLabel = new QLabel(databaseFrame);
        databaseBytecodeFileLabel->setObjectName(QString::fromUtf8("databaseBytecodeFileLabel"));
        sizePolicy4.setHeightForWidth(databaseBytecodeFileLabel->sizePolicy().hasHeightForWidth());
        databaseBytecodeFileLabel->setSizePolicy(sizePolicy4);
        databaseBytecodeFileLabel->setMinimumSize(QSize(100, 0));
        databaseBytecodeFileLabel->setMaximumSize(QSize(16777215, 16777215));
        databaseBytecodeFileLabel->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);

        gridLayout_7->addWidget(databaseBytecodeFileLabel, 5, 0, 1, 1);

        databasePath = new QLabel(databaseFrame);
        databasePath->setObjectName(QString::fromUtf8("databasePath"));
        sizePolicy1.setHeightForWidth(databasePath->sizePolicy().hasHeightForWidth());
        databasePath->setSizePolicy(sizePolicy1);
        databasePath->setMaximumSize(QSize(16777215, 16777215));
        databasePath->setStyleSheet(QString::fromUtf8("padding:3px;"));
        databasePath->setFrameShape(QFrame::Panel);
        databasePath->setFrameShadow(QFrame::Sunken);

        gridLayout_7->addWidget(databasePath, 1, 1, 1, 1);

        databaseLastUpdateLabel = new QLabel(databaseFrame);
        databaseLastUpdateLabel->setObjectName(QString::fromUtf8("databaseLastUpdateLabel"));
        sizePolicy4.setHeightForWidth(databaseLastUpdateLabel->sizePolicy().hasHeightForWidth());
        databaseLastUpdateLabel->setSizePolicy(sizePolicy4);
        databaseLastUpdateLabel->setMinimumSize(QSize(100, 0));
        databaseLastUpdateLabel->setMaximumSize(QSize(16777215, 16777215));
        databaseLastUpdateLabel->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);

        gridLayout_7->addWidget(databaseLastUpdateLabel, 2, 0, 1, 1);

        databaseLastUpdate = new QLabel(databaseFrame);
        databaseLastUpdate->setObjectName(QString::fromUtf8("databaseLastUpdate"));
        sizePolicy1.setHeightForWidth(databaseLastUpdate->sizePolicy().hasHeightForWidth());
        databaseLastUpdate->setSizePolicy(sizePolicy1);
        databaseLastUpdate->setMaximumSize(QSize(16777215, 16777215));
        databaseLastUpdate->setStyleSheet(QString::fromUtf8("padding:3px;"));
        databaseLastUpdate->setFrameShape(QFrame::Panel);
        databaseLastUpdate->setFrameShadow(QFrame::Sunken);

        gridLayout_7->addWidget(databaseLastUpdate, 2, 1, 1, 1);


        gridLayout_8->addWidget(databaseFrame, 1, 1, 2, 1);

        clamonaccFrame = new QFrame(freshclamSettingsFrame);
        clamonaccFrame->setObjectName(QString::fromUtf8("clamonaccFrame"));
        clamonaccFrame->setFrameShape(QFrame::WinPanel);
        clamonaccFrame->setFrameShadow(QFrame::Raised);
        gridLayout_6 = new QGridLayout(clamonaccFrame);
        gridLayout_6->setObjectName(QString::fromUtf8("gridLayout_6"));
        clamonaccPIDLabel = new QLabel(clamonaccFrame);
        clamonaccPIDLabel->setObjectName(QString::fromUtf8("clamonaccPIDLabel"));
        sizePolicy.setHeightForWidth(clamonaccPIDLabel->sizePolicy().hasHeightForWidth());
        clamonaccPIDLabel->setSizePolicy(sizePolicy);
        clamonaccPIDLabel->setMinimumSize(QSize(0, 0));
        clamonaccPIDLabel->setMaximumSize(QSize(100, 16777215));
        clamonaccPIDLabel->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);

        gridLayout_6->addWidget(clamonaccPIDLabel, 3, 0, 1, 1);

        clamonaccStatusLabel = new QLabel(clamonaccFrame);
        clamonaccStatusLabel->setObjectName(QString::fromUtf8("clamonaccStatusLabel"));
        sizePolicy.setHeightForWidth(clamonaccStatusLabel->sizePolicy().hasHeightForWidth());
        clamonaccStatusLabel->setSizePolicy(sizePolicy);
        clamonaccStatusLabel->setMinimumSize(QSize(0, 0));
        clamonaccStatusLabel->setMaximumSize(QSize(100, 16777215));
        clamonaccStatusLabel->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);

        gridLayout_6->addWidget(clamonaccStatusLabel, 2, 0, 1, 1);

        clamonaccStatus = new QLabel(clamonaccFrame);
        clamonaccStatus->setObjectName(QString::fromUtf8("clamonaccStatus"));
        sizePolicy1.setHeightForWidth(clamonaccStatus->sizePolicy().hasHeightForWidth());
        clamonaccStatus->setSizePolicy(sizePolicy1);
        clamonaccStatus->setMaximumSize(QSize(16777215, 16777215));
        clamonaccStatus->setStyleSheet(QString::fromUtf8("padding:3px;"));
        clamonaccStatus->setFrameShape(QFrame::Panel);
        clamonaccStatus->setFrameShadow(QFrame::Sunken);

        gridLayout_6->addWidget(clamonaccStatus, 2, 1, 1, 1);

        clamonaccActivityLabel = new QLabel(clamonaccFrame);
        clamonaccActivityLabel->setObjectName(QString::fromUtf8("clamonaccActivityLabel"));
        clamonaccActivityLabel->setMinimumSize(QSize(40, 20));
        clamonaccActivityLabel->setMaximumSize(QSize(40, 20));
        clamonaccActivityLabel->setPixmap(QPixmap(QString::fromUtf8(":/icons/icons/gifs/activity.gif")));
        clamonaccActivityLabel->setScaledContents(true);

        gridLayout_6->addWidget(clamonaccActivityLabel, 2, 2, 1, 1);

        clamonaccPushButton = new QPushButton(clamonaccFrame);
        clamonaccPushButton->setObjectName(QString::fromUtf8("clamonaccPushButton"));
        clamonaccPushButton->setStyleSheet(QString::fromUtf8("font-size:16px;font-weight:bold"));
        QIcon icon2;
        icon2.addFile(QString::fromUtf8(":/icons/icons/onaccess.png"), QSize(), QIcon::Normal, QIcon::Off);
        clamonaccPushButton->setIcon(icon2);
        clamonaccPushButton->setIconSize(QSize(32, 32));

        gridLayout_6->addWidget(clamonaccPushButton, 0, 0, 1, 3);

        clamonaccPID = new QLabel(clamonaccFrame);
        clamonaccPID->setObjectName(QString::fromUtf8("clamonaccPID"));
        sizePolicy1.setHeightForWidth(clamonaccPID->sizePolicy().hasHeightForWidth());
        clamonaccPID->setSizePolicy(sizePolicy1);
        clamonaccPID->setMaximumSize(QSize(16777215, 16777215));
        clamonaccPID->setStyleSheet(QString::fromUtf8("padding:3px;"));
        clamonaccPID->setFrameShape(QFrame::Panel);
        clamonaccPID->setFrameShadow(QFrame::Sunken);

        gridLayout_6->addWidget(clamonaccPID, 3, 1, 1, 2);

        clamonaccPath = new QLabel(clamonaccFrame);
        clamonaccPath->setObjectName(QString::fromUtf8("clamonaccPath"));
        sizePolicy1.setHeightForWidth(clamonaccPath->sizePolicy().hasHeightForWidth());
        clamonaccPath->setSizePolicy(sizePolicy1);
        clamonaccPath->setMaximumSize(QSize(16777215, 16777215));
        clamonaccPath->setStyleSheet(QString::fromUtf8("padding:3px;"));
        clamonaccPath->setFrameShape(QFrame::Panel);
        clamonaccPath->setFrameShadow(QFrame::Sunken);

        gridLayout_6->addWidget(clamonaccPath, 1, 1, 1, 2);

        clamonaccPathLabel = new QLabel(clamonaccFrame);
        clamonaccPathLabel->setObjectName(QString::fromUtf8("clamonaccPathLabel"));
        sizePolicy.setHeightForWidth(clamonaccPathLabel->sizePolicy().hasHeightForWidth());
        clamonaccPathLabel->setSizePolicy(sizePolicy);
        clamonaccPathLabel->setMinimumSize(QSize(0, 0));
        clamonaccPathLabel->setMaximumSize(QSize(100, 16777215));
        clamonaccPathLabel->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);

        gridLayout_6->addWidget(clamonaccPathLabel, 1, 0, 1, 1);


        gridLayout_8->addWidget(clamonaccFrame, 2, 0, 1, 1);


        gridLayout_9->addWidget(freshclamSettingsFrame, 1, 0, 1, 1);

        setupFrame = new QFrame(wrapperFrame);
        setupFrame->setObjectName(QString::fromUtf8("setupFrame"));
        setupFrame->setFrameShape(QFrame::WinPanel);
        setupFrame->setFrameShadow(QFrame::Raised);
        verticalLayout_2 = new QVBoxLayout(setupFrame);
        verticalLayout_2->setObjectName(QString::fromUtf8("verticalLayout_2"));
        languageFrame = new QFrame(setupFrame);
        languageFrame->setObjectName(QString::fromUtf8("languageFrame"));
        languageFrame->setStyleSheet(QString::fromUtf8(""));
        languageFrame->setFrameShape(QFrame::WinPanel);
        languageFrame->setFrameShadow(QFrame::Raised);
        gridLayout_3 = new QGridLayout(languageFrame);
        gridLayout_3->setObjectName(QString::fromUtf8("gridLayout_3"));
        gridLayout_2 = new QGridLayout();
        gridLayout_2->setObjectName(QString::fromUtf8("gridLayout_2"));
        languageLabel = new QLabel(languageFrame);
        languageLabel->setObjectName(QString::fromUtf8("languageLabel"));
        languageLabel->setStyleSheet(QString::fromUtf8("font-size:16px;font-weight:bold;padding-left:10px;"));

        gridLayout_2->addWidget(languageLabel, 0, 1, 1, 2);

        languageImageLabel = new QLabel(languageFrame);
        languageImageLabel->setObjectName(QString::fromUtf8("languageImageLabel"));
        languageImageLabel->setMaximumSize(QSize(100, 50));
        languageImageLabel->setPixmap(QPixmap(QString::fromUtf8(":/icons/icons/languagelabel.xpm")));
        languageImageLabel->setScaledContents(true);

        gridLayout_2->addWidget(languageImageLabel, 0, 0, 1, 1);

        languageSelectComboBox = new QComboBox(languageFrame);
        QIcon icon3;
        icon3.addFile(QString::fromUtf8(":/icons/icons/dansk.png"), QSize(), QIcon::Normal, QIcon::Off);
        languageSelectComboBox->addItem(icon3, QString());
        QIcon icon4;
        icon4.addFile(QString::fromUtf8(":/icons/icons/germany.png"), QSize(), QIcon::Normal, QIcon::Off);
        languageSelectComboBox->addItem(icon4, QString());
        QIcon icon5;
        icon5.addFile(QString::fromUtf8(":/icons/icons/GB.png"), QSize(), QIcon::Normal, QIcon::Off);
        languageSelectComboBox->addItem(icon5, QString());
        QIcon icon6;
        icon6.addFile(QString::fromUtf8(":/icons/icons/ireland.png"), QSize(), QIcon::Normal, QIcon::Off);
        languageSelectComboBox->addItem(icon6, QString());
        QIcon icon7;
        icon7.addFile(QString::fromUtf8(":/icons/icons/us.png"), QSize(), QIcon::Normal, QIcon::Off);
        languageSelectComboBox->addItem(icon7, QString());
        QIcon icon8;
        icon8.addFile(QString::fromUtf8(":/icons/icons/australia.png"), QSize(), QIcon::Normal, QIcon::Off);
        languageSelectComboBox->addItem(icon8, QString());
        QIcon icon9;
        icon9.addFile(QString::fromUtf8(":/icons/icons/newzealand.png"), QSize(), QIcon::Normal, QIcon::Off);
        languageSelectComboBox->addItem(icon9, QString());
        QIcon icon10;
        icon10.addFile(QString::fromUtf8(":/icons/icons/spain.png"), QSize(), QIcon::Normal, QIcon::Off);
        languageSelectComboBox->addItem(icon10, QString());
        QIcon icon11;
        icon11.addFile(QString::fromUtf8(":/icons/icons/france.png"), QSize(), QIcon::Normal, QIcon::Off);
        languageSelectComboBox->addItem(icon11, QString());
        QIcon icon12;
        icon12.addFile(QString::fromUtf8(":/icons/icons/italy.png"), QSize(), QIcon::Normal, QIcon::Off);
        languageSelectComboBox->addItem(icon12, QString());
        QIcon icon13;
        icon13.addFile(QString::fromUtf8(":/icons/icons/angola.png"), QSize(), QIcon::Normal, QIcon::Off);
        languageSelectComboBox->addItem(icon13, QString());
        QIcon icon14;
        icon14.addFile(QString::fromUtf8(":/icons/icons/Brasil.png"), QSize(), QIcon::Normal, QIcon::Off);
        languageSelectComboBox->addItem(icon14, QString());
        QIcon icon15;
        icon15.addFile(QString::fromUtf8(":/icons/icons/caboverde.png"), QSize(), QIcon::Normal, QIcon::Off);
        languageSelectComboBox->addItem(icon15, QString());
        QIcon icon16;
        icon16.addFile(QString::fromUtf8(":/icons/icons/mozambique.png"), QSize(), QIcon::Normal, QIcon::Off);
        languageSelectComboBox->addItem(icon16, QString());
        QIcon icon17;
        icon17.addFile(QString::fromUtf8(":/icons/icons/macau.png"), QSize(), QIcon::Normal, QIcon::Off);
        languageSelectComboBox->addItem(icon17, QString());
        QIcon icon18;
        icon18.addFile(QString::fromUtf8(":/icons/icons/Portugal.png"), QSize(), QIcon::Normal, QIcon::Off);
        languageSelectComboBox->addItem(icon18, QString());
        QIcon icon19;
        icon19.addFile(QString::fromUtf8(":/icons/icons/saotome.png"), QSize(), QIcon::Normal, QIcon::Off);
        languageSelectComboBox->addItem(icon19, QString());
        QIcon icon20;
        icon20.addFile(QString::fromUtf8(":/icons/icons/timorleste.png"), QSize(), QIcon::Normal, QIcon::Off);
        languageSelectComboBox->addItem(icon20, QString());
        QIcon icon21;
        icon21.addFile(QString::fromUtf8(":/icons/icons/ukraine.png"), QSize(), QIcon::Normal, QIcon::Off);
        languageSelectComboBox->addItem(icon21, QString());
        languageSelectComboBox->setObjectName(QString::fromUtf8("languageSelectComboBox"));
        languageSelectComboBox->setAutoFillBackground(true);
        languageSelectComboBox->setStyleSheet(QString::fromUtf8("margin-top:10px;"));

        gridLayout_2->addWidget(languageSelectComboBox, 1, 0, 1, 3);


        gridLayout_3->addLayout(gridLayout_2, 0, 1, 1, 1);


        verticalLayout_2->addWidget(languageFrame);

        windowstateFrame = new QFrame(setupFrame);
        windowstateFrame->setObjectName(QString::fromUtf8("windowstateFrame"));
        windowstateFrame->setStyleSheet(QString::fromUtf8(""));
        windowstateFrame->setFrameShape(QFrame::WinPanel);
        windowstateFrame->setFrameShadow(QFrame::Raised);
        gridLayout_4 = new QGridLayout(windowstateFrame);
        gridLayout_4->setObjectName(QString::fromUtf8("gridLayout_4"));
        windowStateIconFrame = new QLabel(windowstateFrame);
        windowStateIconFrame->setObjectName(QString::fromUtf8("windowStateIconFrame"));
        sizePolicy3.setHeightForWidth(windowStateIconFrame->sizePolicy().hasHeightForWidth());
        windowStateIconFrame->setSizePolicy(sizePolicy3);
        windowStateIconFrame->setStyleSheet(QString::fromUtf8("margin-right:10px;"));
        windowStateIconFrame->setPixmap(QPixmap(QString::fromUtf8(":/icons/icons/expand-button.png")));

        gridLayout_4->addWidget(windowStateIconFrame, 1, 0, 1, 1);

        windowStateLabel = new QLabel(windowstateFrame);
        windowStateLabel->setObjectName(QString::fromUtf8("windowStateLabel"));
        sizePolicy3.setHeightForWidth(windowStateLabel->sizePolicy().hasHeightForWidth());
        windowStateLabel->setSizePolicy(sizePolicy3);
        windowStateLabel->setStyleSheet(QString::fromUtf8("font-size:16px;font-weight:bold;"));

        gridLayout_4->addWidget(windowStateLabel, 1, 1, 1, 1);

        windowStateComboBox = new QComboBox(windowstateFrame);
        windowStateComboBox->addItem(QString());
        windowStateComboBox->addItem(QString());
        windowStateComboBox->setObjectName(QString::fromUtf8("windowStateComboBox"));

        gridLayout_4->addWidget(windowStateComboBox, 2, 0, 1, 3);


        verticalLayout_2->addWidget(windowstateFrame);

        verticalSpacer_3 = new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding);

        verticalLayout_2->addItem(verticalSpacer_3);

        frame_2 = new QFrame(setupFrame);
        frame_2->setObjectName(QString::fromUtf8("frame_2"));
        frame_2->setMinimumSize(QSize(0, 0));
        frame_2->setFrameShape(QFrame::WinPanel);
        frame_2->setFrameShadow(QFrame::Raised);
        verticalLayout = new QVBoxLayout(frame_2);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        logHighlighterCheckBox = new QCheckBox(frame_2);
        logHighlighterCheckBox->setObjectName(QString::fromUtf8("logHighlighterCheckBox"));

        verticalLayout->addWidget(logHighlighterCheckBox);


        verticalLayout_2->addWidget(frame_2);


        gridLayout_9->addWidget(setupFrame, 1, 1, 1, 1);

        clamavSysteStatusHeaderFrame = new QFrame(wrapperFrame);
        clamavSysteStatusHeaderFrame->setObjectName(QString::fromUtf8("clamavSysteStatusHeaderFrame"));
        clamavSysteStatusHeaderFrame->setFrameShape(QFrame::WinPanel);
        clamavSysteStatusHeaderFrame->setFrameShadow(QFrame::Raised);
        horizontalLayout_5 = new QHBoxLayout(clamavSysteStatusHeaderFrame);
        horizontalLayout_5->setObjectName(QString::fromUtf8("horizontalLayout_5"));
        clamavSystemStatusHeaderIconLabel = new QLabel(clamavSysteStatusHeaderFrame);
        clamavSystemStatusHeaderIconLabel->setObjectName(QString::fromUtf8("clamavSystemStatusHeaderIconLabel"));
        clamavSystemStatusHeaderIconLabel->setMaximumSize(QSize(34, 34));
        clamavSystemStatusHeaderIconLabel->setStyleSheet(QString::fromUtf8("Font-size:16px;"));
        clamavSystemStatusHeaderIconLabel->setPixmap(QPixmap(QString::fromUtf8(":/icons/icons/systemstatus.png")));
        clamavSystemStatusHeaderIconLabel->setScaledContents(true);

        horizontalLayout_5->addWidget(clamavSystemStatusHeaderIconLabel);

        clamavSystemStatusHeaderLabel = new QLabel(clamavSysteStatusHeaderFrame);
        clamavSystemStatusHeaderLabel->setObjectName(QString::fromUtf8("clamavSystemStatusHeaderLabel"));
        clamavSystemStatusHeaderLabel->setStyleSheet(QString::fromUtf8("font-size:16px;"));

        horizontalLayout_5->addWidget(clamavSystemStatusHeaderLabel);


        gridLayout_9->addWidget(clamavSysteStatusHeaderFrame, 0, 0, 1, 2);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout_9->addItem(horizontalSpacer, 0, 2, 2, 1);


        gridLayout_11->addWidget(wrapperFrame, 0, 0, 1, 1);

        verticalSpacer = new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding);

        gridLayout_11->addItem(verticalSpacer, 1, 0, 1, 1);


        gridLayout_10->addWidget(mainframe, 0, 0, 1, 1);


        retranslateUi(setupTab);
        QObject::connect(languageSelectComboBox, SIGNAL(activated(int)), setupTab, SLOT(slot_selectedLanguageChanged()));
        QObject::connect(windowStateComboBox, SIGNAL(activated(int)), setupTab, SLOT(slot_basicSettingsChanged()));
        QObject::connect(freshclamPushButton, SIGNAL(clicked()), setupTab, SLOT(slot_freshclamButtonClicked()));
        QObject::connect(clamdPushButton, SIGNAL(clicked()), setupTab, SLOT(slot_clamdButtonClicked()));
        QObject::connect(clamonaccPushButton, SIGNAL(clicked()), setupTab, SLOT(slot_clamonaccButtonClicked()));
        QObject::connect(clamdscanComboBox, SIGNAL(activated(int)), setupTab, SLOT(slot_clamdscanComboBoxClicked()));
        QObject::connect(logHighlighterCheckBox, SIGNAL(clicked()), setupTab, SLOT(slot_logHightlighterCheckBoxClicked()));

        QMetaObject::connectSlotsByName(setupTab);
    } // setupUi

    void retranslateUi(QWidget *setupTab)
    {
        setupTab->setWindowTitle(QCoreApplication::translate("setupTab", "Form", nullptr));
        freshclamPathLabel->setText(QCoreApplication::translate("setupTab", "Path: ", nullptr));
        freshclamStatusLabel->setText(QCoreApplication::translate("setupTab", "Status: ", nullptr));
        freshclamActivityLabel->setText(QString());
        freshclamStatus->setText(QCoreApplication::translate("setupTab", "n/a", nullptr));
        freshclamPushButton->setText(QCoreApplication::translate("setupTab", "  Freshclam", nullptr));
        freshclamPID->setText(QCoreApplication::translate("setupTab", "n/a", nullptr));
        freshclamPIDLabel->setText(QCoreApplication::translate("setupTab", "PID: ", nullptr));
        freshclamPath->setText(QCoreApplication::translate("setupTab", "n/a", nullptr));
        label->setText(QString());
        label_2->setText(QCoreApplication::translate("setupTab", "ClamdScan", nullptr));
        label_3->setText(QCoreApplication::translate("setupTab", "use ClamdScan with multithreading ...", nullptr));
        clamdscanComboBox->setItemText(0, QCoreApplication::translate("setupTab", "Never, even if available.", nullptr));
        clamdscanComboBox->setItemText(1, QCoreApplication::translate("setupTab", "Always, if available.", nullptr));
        clamdscanComboBox->setItemText(2, QCoreApplication::translate("setupTab", "For scheduled scan, if available.", nullptr));
        clamdscanComboBox->setItemText(3, QCoreApplication::translate("setupTab", "For direct scan, if available.", nullptr));
        clamdscanComboBox->setItemText(4, QCoreApplication::translate("setupTab", "Ask for permission, if available.", nullptr));

        clamdPID->setText(QCoreApplication::translate("setupTab", "n/a", nullptr));
        clamdPathLabel->setText(QCoreApplication::translate("setupTab", "Path: ", nullptr));
        clamdStatusLabel->setText(QCoreApplication::translate("setupTab", "Status: ", nullptr));
        clamdActivityLabel->setText(QString());
        clamdStatus->setText(QCoreApplication::translate("setupTab", "n/a", nullptr));
        clamdPIDLabel->setText(QCoreApplication::translate("setupTab", "PID: ", nullptr));
        clamdPushButton->setText(QCoreApplication::translate("setupTab", "  Clamd", nullptr));
        clamdPath->setText(QCoreApplication::translate("setupTab", "n/a", nullptr));
        databaseDailyFile->setText(QCoreApplication::translate("setupTab", "n/a", nullptr));
        databaseBytecodeFile->setText(QCoreApplication::translate("setupTab", "n/a", nullptr));
        databaseMainFile->setText(QCoreApplication::translate("setupTab", "n/a", nullptr));
        databaseDailyFileLabel->setText(QCoreApplication::translate("setupTab", "Daily File: ", nullptr));
        databasePathLabel->setText(QCoreApplication::translate("setupTab", "Path: ", nullptr));
        databaseMainFileLabel->setText(QCoreApplication::translate("setupTab", "Main File: ", nullptr));
        databaseHeaderIconLabel->setText(QString());
        databaseHeaderLabel->setText(QCoreApplication::translate("setupTab", "Database", nullptr));
        databaseBytecodeFileLabel->setText(QCoreApplication::translate("setupTab", "Bytecode File: ", nullptr));
        databasePath->setText(QCoreApplication::translate("setupTab", "n/a", nullptr));
        databaseLastUpdateLabel->setText(QCoreApplication::translate("setupTab", "Last updated: ", nullptr));
        databaseLastUpdate->setText(QCoreApplication::translate("setupTab", "n/a", nullptr));
        clamonaccPIDLabel->setText(QCoreApplication::translate("setupTab", "PID: ", nullptr));
        clamonaccStatusLabel->setText(QCoreApplication::translate("setupTab", "Status: ", nullptr));
        clamonaccStatus->setText(QCoreApplication::translate("setupTab", "n/a", nullptr));
        clamonaccActivityLabel->setText(QString());
        clamonaccPushButton->setText(QCoreApplication::translate("setupTab", "  Clamonacc", nullptr));
        clamonaccPID->setText(QCoreApplication::translate("setupTab", "n/a", nullptr));
        clamonaccPath->setText(QCoreApplication::translate("setupTab", "n/a", nullptr));
        clamonaccPathLabel->setText(QCoreApplication::translate("setupTab", "Path: ", nullptr));
        languageLabel->setText(QCoreApplication::translate("setupTab", "Language", nullptr));
        languageImageLabel->setText(QString());
        languageSelectComboBox->setItemText(0, QCoreApplication::translate("setupTab", "[da_DK] Denmark", nullptr));
        languageSelectComboBox->setItemText(1, QCoreApplication::translate("setupTab", "[de_DE] Germany", nullptr));
        languageSelectComboBox->setItemText(2, QCoreApplication::translate("setupTab", "[en_GB] Great Britain", nullptr));
        languageSelectComboBox->setItemText(3, QCoreApplication::translate("setupTab", "[en_IE] Ireland", nullptr));
        languageSelectComboBox->setItemText(4, QCoreApplication::translate("setupTab", "[en_US] United States", nullptr));
        languageSelectComboBox->setItemText(5, QCoreApplication::translate("setupTab", "[en_AU] Australia", nullptr));
        languageSelectComboBox->setItemText(6, QCoreApplication::translate("setupTab", "[en_NZ] New Zealand", nullptr));
        languageSelectComboBox->setItemText(7, QCoreApplication::translate("setupTab", "[es_ES] Spain", nullptr));
        languageSelectComboBox->setItemText(8, QCoreApplication::translate("setupTab", "[fr_FR] France", nullptr));
        languageSelectComboBox->setItemText(9, QCoreApplication::translate("setupTab", "[it_IT] Italy", nullptr));
        languageSelectComboBox->setItemText(10, QCoreApplication::translate("setupTab", "[pt_AO] Angola", nullptr));
        languageSelectComboBox->setItemText(11, QCoreApplication::translate("setupTab", "[pt_BR] Brasil", nullptr));
        languageSelectComboBox->setItemText(12, QCoreApplication::translate("setupTab", "[pt_CV] Cabo Verde", nullptr));
        languageSelectComboBox->setItemText(13, QCoreApplication::translate("setupTab", "[pt_MZ] Mozambique", nullptr));
        languageSelectComboBox->setItemText(14, QCoreApplication::translate("setupTab", "[pt_MO] Macau", nullptr));
        languageSelectComboBox->setItemText(15, QCoreApplication::translate("setupTab", "[pt_PT] Portugal", nullptr));
        languageSelectComboBox->setItemText(16, QCoreApplication::translate("setupTab", "[pt_ST] S\303\243o Tom\303\251", nullptr));
        languageSelectComboBox->setItemText(17, QCoreApplication::translate("setupTab", "[pt_TL] Timor Leste", nullptr));
        languageSelectComboBox->setItemText(18, QCoreApplication::translate("setupTab", "[uk_UA] Ukraine", nullptr));

#if QT_CONFIG(tooltip)
        languageSelectComboBox->setToolTip(QString());
#endif // QT_CONFIG(tooltip)
        windowStateIconFrame->setText(QString());
        windowStateLabel->setText(QCoreApplication::translate("setupTab", "Window State on Startup", nullptr));
        windowStateComboBox->setItemText(0, QCoreApplication::translate("setupTab", "Show Window maximized", nullptr));
        windowStateComboBox->setItemText(1, QCoreApplication::translate("setupTab", "Show Tray Icon only", nullptr));

#if QT_CONFIG(tooltip)
        frame_2->setToolTip(QString());
#endif // QT_CONFIG(tooltip)
#if QT_CONFIG(tooltip)
        logHighlighterCheckBox->setToolTip(QCoreApplication::translate("setupTab", "<html><head/><body><p>For people with color blindness. Removes all the fancy color stuff from the log files and indicators.</p></body></html>", nullptr));
#endif // QT_CONFIG(tooltip)
        logHighlighterCheckBox->setText(QCoreApplication::translate("setupTab", "Switch the application to monochrome mode.", nullptr));
        clamavSystemStatusHeaderIconLabel->setText(QString());
        clamavSystemStatusHeaderLabel->setText(QCoreApplication::translate("setupTab", "ClamAV System Status", nullptr));
    } // retranslateUi

};

namespace Ui {
    class setupTab: public Ui_setupTab {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_SETUPTAB_H
