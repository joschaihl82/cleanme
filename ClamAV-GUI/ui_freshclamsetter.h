/********************************************************************************
** Form generated from reading UI file 'freshclamsetter.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_FRESHCLAMSETTER_H
#define UI_FRESHCLAMSETTER_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPlainTextEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QTextEdit>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_freshclamsetter
{
public:
    QGridLayout *gridLayout_7;
    QTabWidget *tabWidget;
    QWidget *tab;
    QGridLayout *gridLayout_6;
    QGridLayout *gridLayout_4;
    QGroupBox *updateSettingsGroupBox;
    QGridLayout *gridLayout_2;
    QPushButton *updateNowButton;
    QGroupBox *logMessageGroupBox;
    QGridLayout *gridLayout_3;
    QPlainTextEdit *logPlainText;
    QPushButton *clearLogButton;
    QVBoxLayout *verticalLayout;
    QGroupBox *deamonSettingsGroupBox;
    QGridLayout *gridLayout;
    QPushButton *startStopDeamonButton;
    QGroupBox *deamonGroupBox;
    QGridLayout *gridLayout_5;
    QPlainTextEdit *deamonLogText;
    QPushButton *deamonClearLogButton;
    QGroupBox *groupBox;
    QGridLayout *gridLayout_8;
    QTextEdit *updateInfoText;
    QWidget *tab_2;
    QGridLayout *gridLayout_9;
    QFrame *frame;
    QGridLayout *gridLayout_12;
    QFrame *frame_3;
    QGridLayout *gridLayout_11;
    QLabel *freshclamLogoIconLabel;
    QLabel *freshclamLogoTextLabel;
    QLabel *freshclamLocationLabel;
    QLineEdit *freshclamLocationLineEdit;
    QFrame *line_2;
    QLabel *httpProxyServerLabel;
    QLineEdit *httpProxyServerLineEdit;
    QLabel *pidFileLabel;
    QLabel *pidFilePathLabel;
    QPushButton *pidFileSelectPushButton;
    QLineEdit *httpProxyPortLineEdit;
    QLabel *databaseOwnerLabel;
    QLineEdit *databaseOwnerLineEdit;
    QLineEdit *httpProxyUsernameLineEdit;
    QLabel *databaseMirrorLabel;
    QLineEdit *databaseMirrorLineEdit;
    QLineEdit *httpProxyPasswordLineEdit;
    QLabel *logSysLogLabel;
    QComboBox *logSysLogComboBox;
    QLineEdit *onUpdateExecuteLineEdit;
    QPushButton *onUpdateExecutePushButton;
    QLabel *logFacilityLabel;
    QComboBox *logFacilityComboBox;
    QLineEdit *onErrorExecuteLineEdit;
    QPushButton *onErrorExecutePushButton;
    QLabel *logRotateLabel;
    QComboBox *logRotateComboBox;
    QLineEdit *onOutdatedExecuteLineEdit;
    QPushButton *onOutdatedExecutePushButton;
    QLabel *logTimeLabel;
    QComboBox *logTimeComboBox;
    QLabel *logVerboseLabel;
    QComboBox *logVerboseComboBox;
    QLabel *freshclamImageLabel;
    QLabel *freshclamLabel;
    QLabel *databaseDirectoryLabel;
    QLabel *databaseDirectoryPathLabel;
    QGridLayout *gridLayout_10;
    QLabel *databaseTypeLabel;
    QComboBox *databaseTypeComboBox;
    QLabel *autoStartDaemonLabel;
    QCheckBox *autoStartDaemonCheckBox;
    QLabel *checkPerDayLabel1;
    QSpinBox *checkPerDaySpinBox;
    QLabel *checkPerDayLabel2;
    QLabel *runasrootLabel;
    QCheckBox *runasrootCheckBox;
    QLabel *httpProxyPortLabel;
    QLabel *httpProxyUsernameLabel;
    QLabel *httpProxyPasswordLabel;
    QLabel *onUpdateExecuteLabel;
    QLabel *onErrorExecuteLabel;
    QLabel *onOutdatedExecuteLabel;
    QFrame *line;
    QSpacerItem *horizontalSpacer;
    QSpacerItem *verticalSpacer;

    void setupUi(QWidget *freshclamsetter)
    {
        if (freshclamsetter->objectName().isEmpty())
            freshclamsetter->setObjectName(QString::fromUtf8("freshclamsetter"));
        freshclamsetter->resize(970, 651);
        gridLayout_7 = new QGridLayout(freshclamsetter);
        gridLayout_7->setObjectName(QString::fromUtf8("gridLayout_7"));
        tabWidget = new QTabWidget(freshclamsetter);
        tabWidget->setObjectName(QString::fromUtf8("tabWidget"));
        tab = new QWidget();
        tab->setObjectName(QString::fromUtf8("tab"));
        gridLayout_6 = new QGridLayout(tab);
        gridLayout_6->setObjectName(QString::fromUtf8("gridLayout_6"));
        gridLayout_4 = new QGridLayout();
        gridLayout_4->setObjectName(QString::fromUtf8("gridLayout_4"));
        updateSettingsGroupBox = new QGroupBox(tab);
        updateSettingsGroupBox->setObjectName(QString::fromUtf8("updateSettingsGroupBox"));
        gridLayout_2 = new QGridLayout(updateSettingsGroupBox);
        gridLayout_2->setObjectName(QString::fromUtf8("gridLayout_2"));
        updateNowButton = new QPushButton(updateSettingsGroupBox);
        updateNowButton->setObjectName(QString::fromUtf8("updateNowButton"));
        updateNowButton->setStyleSheet(QString::fromUtf8("background:green"));
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/icons/icons/start.png"), QSize(), QIcon::Normal, QIcon::Off);
        updateNowButton->setIcon(icon);
        updateNowButton->setIconSize(QSize(22, 22));

        gridLayout_2->addWidget(updateNowButton, 0, 0, 1, 2);


        gridLayout_4->addWidget(updateSettingsGroupBox, 0, 0, 1, 1);

        logMessageGroupBox = new QGroupBox(tab);
        logMessageGroupBox->setObjectName(QString::fromUtf8("logMessageGroupBox"));
        gridLayout_3 = new QGridLayout(logMessageGroupBox);
        gridLayout_3->setObjectName(QString::fromUtf8("gridLayout_3"));
        logPlainText = new QPlainTextEdit(logMessageGroupBox);
        logPlainText->setObjectName(QString::fromUtf8("logPlainText"));
        logPlainText->setLineWrapMode(QPlainTextEdit::NoWrap);
        logPlainText->setReadOnly(true);

        gridLayout_3->addWidget(logPlainText, 0, 0, 1, 1);

        clearLogButton = new QPushButton(logMessageGroupBox);
        clearLogButton->setObjectName(QString::fromUtf8("clearLogButton"));
        QIcon icon1;
        icon1.addFile(QString::fromUtf8(":/icons/icons/trash-can.png"), QSize(), QIcon::Normal, QIcon::Off);
        clearLogButton->setIcon(icon1);
        clearLogButton->setIconSize(QSize(22, 22));

        gridLayout_3->addWidget(clearLogButton, 1, 0, 1, 1);


        gridLayout_4->addWidget(logMessageGroupBox, 1, 0, 1, 1);


        gridLayout_6->addLayout(gridLayout_4, 0, 0, 1, 1);

        verticalLayout = new QVBoxLayout();
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        deamonSettingsGroupBox = new QGroupBox(tab);
        deamonSettingsGroupBox->setObjectName(QString::fromUtf8("deamonSettingsGroupBox"));
        gridLayout = new QGridLayout(deamonSettingsGroupBox);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        startStopDeamonButton = new QPushButton(deamonSettingsGroupBox);
        startStopDeamonButton->setObjectName(QString::fromUtf8("startStopDeamonButton"));
        startStopDeamonButton->setStyleSheet(QString::fromUtf8("background:red"));
        QIcon icon2;
        icon2.addFile(QString::fromUtf8(":/icons/icons/freshclam.png"), QSize(), QIcon::Normal, QIcon::Off);
        startStopDeamonButton->setIcon(icon2);
        startStopDeamonButton->setIconSize(QSize(22, 22));

        gridLayout->addWidget(startStopDeamonButton, 0, 0, 1, 2);


        verticalLayout->addWidget(deamonSettingsGroupBox);

        deamonGroupBox = new QGroupBox(tab);
        deamonGroupBox->setObjectName(QString::fromUtf8("deamonGroupBox"));
        gridLayout_5 = new QGridLayout(deamonGroupBox);
        gridLayout_5->setObjectName(QString::fromUtf8("gridLayout_5"));
        deamonLogText = new QPlainTextEdit(deamonGroupBox);
        deamonLogText->setObjectName(QString::fromUtf8("deamonLogText"));
        deamonLogText->setLineWrapMode(QPlainTextEdit::NoWrap);
        deamonLogText->setReadOnly(true);

        gridLayout_5->addWidget(deamonLogText, 0, 0, 1, 1);

        deamonClearLogButton = new QPushButton(deamonGroupBox);
        deamonClearLogButton->setObjectName(QString::fromUtf8("deamonClearLogButton"));
        deamonClearLogButton->setIcon(icon1);
        deamonClearLogButton->setIconSize(QSize(22, 22));

        gridLayout_5->addWidget(deamonClearLogButton, 1, 0, 1, 1);


        verticalLayout->addWidget(deamonGroupBox);


        gridLayout_6->addLayout(verticalLayout, 0, 1, 1, 1);

        groupBox = new QGroupBox(tab);
        groupBox->setObjectName(QString::fromUtf8("groupBox"));
        groupBox->setMaximumSize(QSize(16777215, 150));
        groupBox->setStyleSheet(QString::fromUtf8(""));
        gridLayout_8 = new QGridLayout(groupBox);
        gridLayout_8->setObjectName(QString::fromUtf8("gridLayout_8"));
        updateInfoText = new QTextEdit(groupBox);
        updateInfoText->setObjectName(QString::fromUtf8("updateInfoText"));
        updateInfoText->setMaximumSize(QSize(16777215, 16777215));
        updateInfoText->setReadOnly(true);

        gridLayout_8->addWidget(updateInfoText, 0, 0, 1, 1);


        gridLayout_6->addWidget(groupBox, 1, 0, 1, 2);

        tabWidget->addTab(tab, icon2, QString());
        tab_2 = new QWidget();
        tab_2->setObjectName(QString::fromUtf8("tab_2"));
        gridLayout_9 = new QGridLayout(tab_2);
        gridLayout_9->setObjectName(QString::fromUtf8("gridLayout_9"));
        frame = new QFrame(tab_2);
        frame->setObjectName(QString::fromUtf8("frame"));
        frame->setStyleSheet(QString::fromUtf8(""));
        frame->setFrameShape(QFrame::StyledPanel);
        frame->setFrameShadow(QFrame::Raised);
        gridLayout_12 = new QGridLayout(frame);
        gridLayout_12->setObjectName(QString::fromUtf8("gridLayout_12"));
        frame_3 = new QFrame(frame);
        frame_3->setObjectName(QString::fromUtf8("frame_3"));
        frame_3->setFrameShape(QFrame::StyledPanel);
        frame_3->setFrameShadow(QFrame::Raised);
        gridLayout_11 = new QGridLayout(frame_3);
        gridLayout_11->setObjectName(QString::fromUtf8("gridLayout_11"));
        freshclamLogoIconLabel = new QLabel(frame_3);
        freshclamLogoIconLabel->setObjectName(QString::fromUtf8("freshclamLogoIconLabel"));
        freshclamLogoIconLabel->setStyleSheet(QString::fromUtf8("margin-right:10px;"));
        freshclamLogoIconLabel->setPixmap(QPixmap(QString::fromUtf8(":/icons/icons/options.png")));

        gridLayout_11->addWidget(freshclamLogoIconLabel, 0, 0, 1, 1);

        freshclamLogoTextLabel = new QLabel(frame_3);
        freshclamLogoTextLabel->setObjectName(QString::fromUtf8("freshclamLogoTextLabel"));
        freshclamLogoTextLabel->setStyleSheet(QString::fromUtf8("font-size:16px;font-weight:bold"));

        gridLayout_11->addWidget(freshclamLogoTextLabel, 0, 1, 1, 1);

        freshclamLocationLabel = new QLabel(frame_3);
        freshclamLocationLabel->setObjectName(QString::fromUtf8("freshclamLocationLabel"));

        gridLayout_11->addWidget(freshclamLocationLabel, 1, 0, 1, 1);

        freshclamLocationLineEdit = new QLineEdit(frame_3);
        freshclamLocationLineEdit->setObjectName(QString::fromUtf8("freshclamLocationLineEdit"));
        freshclamLocationLineEdit->setEnabled(true);
        freshclamLocationLineEdit->setStyleSheet(QString::fromUtf8(""));
        freshclamLocationLineEdit->setReadOnly(false);

        gridLayout_11->addWidget(freshclamLocationLineEdit, 1, 1, 1, 1);

        line_2 = new QFrame(frame_3);
        line_2->setObjectName(QString::fromUtf8("line_2"));
        line_2->setStyleSheet(QString::fromUtf8(""));
        line_2->setFrameShape(QFrame::VLine);
        line_2->setFrameShadow(QFrame::Sunken);

        gridLayout_11->addWidget(line_2, 1, 3, 10, 1);

        httpProxyServerLabel = new QLabel(frame_3);
        httpProxyServerLabel->setObjectName(QString::fromUtf8("httpProxyServerLabel"));
        httpProxyServerLabel->setStyleSheet(QString::fromUtf8("margin-left:5px;"));

        gridLayout_11->addWidget(httpProxyServerLabel, 1, 4, 1, 3);

        httpProxyServerLineEdit = new QLineEdit(frame_3);
        httpProxyServerLineEdit->setObjectName(QString::fromUtf8("httpProxyServerLineEdit"));
        httpProxyServerLineEdit->setMinimumSize(QSize(150, 0));

        gridLayout_11->addWidget(httpProxyServerLineEdit, 1, 7, 1, 1);

        pidFileLabel = new QLabel(frame_3);
        pidFileLabel->setObjectName(QString::fromUtf8("pidFileLabel"));

        gridLayout_11->addWidget(pidFileLabel, 2, 0, 1, 1);

        pidFilePathLabel = new QLabel(frame_3);
        pidFilePathLabel->setObjectName(QString::fromUtf8("pidFilePathLabel"));
        pidFilePathLabel->setMinimumSize(QSize(170, 0));
        pidFilePathLabel->setStyleSheet(QString::fromUtf8(""));
        pidFilePathLabel->setFrameShape(QFrame::Panel);

        gridLayout_11->addWidget(pidFilePathLabel, 2, 1, 1, 1);

        pidFileSelectPushButton = new QPushButton(frame_3);
        pidFileSelectPushButton->setObjectName(QString::fromUtf8("pidFileSelectPushButton"));
        pidFileSelectPushButton->setMinimumSize(QSize(50, 0));
        pidFileSelectPushButton->setMaximumSize(QSize(50, 16777215));
        pidFileSelectPushButton->setStyleSheet(QString::fromUtf8(""));

        gridLayout_11->addWidget(pidFileSelectPushButton, 2, 2, 1, 1);

        httpProxyPortLineEdit = new QLineEdit(frame_3);
        httpProxyPortLineEdit->setObjectName(QString::fromUtf8("httpProxyPortLineEdit"));

        gridLayout_11->addWidget(httpProxyPortLineEdit, 2, 7, 1, 1);

        databaseOwnerLabel = new QLabel(frame_3);
        databaseOwnerLabel->setObjectName(QString::fromUtf8("databaseOwnerLabel"));

        gridLayout_11->addWidget(databaseOwnerLabel, 3, 0, 2, 1);

        databaseOwnerLineEdit = new QLineEdit(frame_3);
        databaseOwnerLineEdit->setObjectName(QString::fromUtf8("databaseOwnerLineEdit"));
        databaseOwnerLineEdit->setStyleSheet(QString::fromUtf8(""));

        gridLayout_11->addWidget(databaseOwnerLineEdit, 3, 1, 2, 1);

        httpProxyUsernameLineEdit = new QLineEdit(frame_3);
        httpProxyUsernameLineEdit->setObjectName(QString::fromUtf8("httpProxyUsernameLineEdit"));

        gridLayout_11->addWidget(httpProxyUsernameLineEdit, 4, 7, 1, 1);

        databaseMirrorLabel = new QLabel(frame_3);
        databaseMirrorLabel->setObjectName(QString::fromUtf8("databaseMirrorLabel"));

        gridLayout_11->addWidget(databaseMirrorLabel, 5, 0, 1, 1);

        databaseMirrorLineEdit = new QLineEdit(frame_3);
        databaseMirrorLineEdit->setObjectName(QString::fromUtf8("databaseMirrorLineEdit"));
        databaseMirrorLineEdit->setStyleSheet(QString::fromUtf8(""));

        gridLayout_11->addWidget(databaseMirrorLineEdit, 5, 1, 1, 1);

        httpProxyPasswordLineEdit = new QLineEdit(frame_3);
        httpProxyPasswordLineEdit->setObjectName(QString::fromUtf8("httpProxyPasswordLineEdit"));
        httpProxyPasswordLineEdit->setEchoMode(QLineEdit::Password);

        gridLayout_11->addWidget(httpProxyPasswordLineEdit, 5, 7, 1, 1);

        logSysLogLabel = new QLabel(frame_3);
        logSysLogLabel->setObjectName(QString::fromUtf8("logSysLogLabel"));

        gridLayout_11->addWidget(logSysLogLabel, 6, 0, 1, 1);

        logSysLogComboBox = new QComboBox(frame_3);
        logSysLogComboBox->addItem(QString());
        logSysLogComboBox->addItem(QString());
        logSysLogComboBox->setObjectName(QString::fromUtf8("logSysLogComboBox"));

        gridLayout_11->addWidget(logSysLogComboBox, 6, 1, 1, 1);

        onUpdateExecuteLineEdit = new QLineEdit(frame_3);
        onUpdateExecuteLineEdit->setObjectName(QString::fromUtf8("onUpdateExecuteLineEdit"));

        gridLayout_11->addWidget(onUpdateExecuteLineEdit, 6, 7, 1, 1);

        onUpdateExecutePushButton = new QPushButton(frame_3);
        onUpdateExecutePushButton->setObjectName(QString::fromUtf8("onUpdateExecutePushButton"));
        onUpdateExecutePushButton->setMinimumSize(QSize(50, 0));
        onUpdateExecutePushButton->setMaximumSize(QSize(50, 16777215));

        gridLayout_11->addWidget(onUpdateExecutePushButton, 6, 8, 1, 1);

        logFacilityLabel = new QLabel(frame_3);
        logFacilityLabel->setObjectName(QString::fromUtf8("logFacilityLabel"));

        gridLayout_11->addWidget(logFacilityLabel, 7, 0, 1, 1);

        logFacilityComboBox = new QComboBox(frame_3);
        logFacilityComboBox->addItem(QString());
        logFacilityComboBox->addItem(QString());
        logFacilityComboBox->setObjectName(QString::fromUtf8("logFacilityComboBox"));

        gridLayout_11->addWidget(logFacilityComboBox, 7, 1, 1, 1);

        onErrorExecuteLineEdit = new QLineEdit(frame_3);
        onErrorExecuteLineEdit->setObjectName(QString::fromUtf8("onErrorExecuteLineEdit"));

        gridLayout_11->addWidget(onErrorExecuteLineEdit, 7, 7, 1, 1);

        onErrorExecutePushButton = new QPushButton(frame_3);
        onErrorExecutePushButton->setObjectName(QString::fromUtf8("onErrorExecutePushButton"));
        onErrorExecutePushButton->setMinimumSize(QSize(50, 0));
        onErrorExecutePushButton->setMaximumSize(QSize(50, 16777215));

        gridLayout_11->addWidget(onErrorExecutePushButton, 7, 8, 1, 1);

        logRotateLabel = new QLabel(frame_3);
        logRotateLabel->setObjectName(QString::fromUtf8("logRotateLabel"));

        gridLayout_11->addWidget(logRotateLabel, 8, 0, 1, 1);

        logRotateComboBox = new QComboBox(frame_3);
        logRotateComboBox->addItem(QString());
        logRotateComboBox->addItem(QString());
        logRotateComboBox->setObjectName(QString::fromUtf8("logRotateComboBox"));

        gridLayout_11->addWidget(logRotateComboBox, 8, 1, 1, 1);

        onOutdatedExecuteLineEdit = new QLineEdit(frame_3);
        onOutdatedExecuteLineEdit->setObjectName(QString::fromUtf8("onOutdatedExecuteLineEdit"));

        gridLayout_11->addWidget(onOutdatedExecuteLineEdit, 8, 7, 1, 1);

        onOutdatedExecutePushButton = new QPushButton(frame_3);
        onOutdatedExecutePushButton->setObjectName(QString::fromUtf8("onOutdatedExecutePushButton"));
        onOutdatedExecutePushButton->setMinimumSize(QSize(50, 0));
        onOutdatedExecutePushButton->setMaximumSize(QSize(50, 16777215));

        gridLayout_11->addWidget(onOutdatedExecutePushButton, 8, 8, 1, 1);

        logTimeLabel = new QLabel(frame_3);
        logTimeLabel->setObjectName(QString::fromUtf8("logTimeLabel"));

        gridLayout_11->addWidget(logTimeLabel, 9, 0, 1, 1);

        logTimeComboBox = new QComboBox(frame_3);
        logTimeComboBox->addItem(QString());
        logTimeComboBox->addItem(QString());
        logTimeComboBox->setObjectName(QString::fromUtf8("logTimeComboBox"));

        gridLayout_11->addWidget(logTimeComboBox, 9, 1, 1, 1);

        logVerboseLabel = new QLabel(frame_3);
        logVerboseLabel->setObjectName(QString::fromUtf8("logVerboseLabel"));

        gridLayout_11->addWidget(logVerboseLabel, 10, 0, 1, 1);

        logVerboseComboBox = new QComboBox(frame_3);
        logVerboseComboBox->addItem(QString());
        logVerboseComboBox->addItem(QString());
        logVerboseComboBox->setObjectName(QString::fromUtf8("logVerboseComboBox"));

        gridLayout_11->addWidget(logVerboseComboBox, 10, 1, 1, 1);

        freshclamImageLabel = new QLabel(frame_3);
        freshclamImageLabel->setObjectName(QString::fromUtf8("freshclamImageLabel"));
        freshclamImageLabel->setStyleSheet(QString::fromUtf8(""));
        freshclamImageLabel->setPixmap(QPixmap(QString::fromUtf8(":/icons/icons/freshclam.png")));

        gridLayout_11->addWidget(freshclamImageLabel, 12, 0, 1, 1);

        freshclamLabel = new QLabel(frame_3);
        freshclamLabel->setObjectName(QString::fromUtf8("freshclamLabel"));
        QSizePolicy sizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(freshclamLabel->sizePolicy().hasHeightForWidth());
        freshclamLabel->setSizePolicy(sizePolicy);
        freshclamLabel->setLayoutDirection(Qt::LeftToRight);
        freshclamLabel->setStyleSheet(QString::fromUtf8("font-size:16px;font-weight:bold"));
        freshclamLabel->setTextFormat(Qt::RichText);

        gridLayout_11->addWidget(freshclamLabel, 12, 1, 1, 1);

        databaseDirectoryLabel = new QLabel(frame_3);
        databaseDirectoryLabel->setObjectName(QString::fromUtf8("databaseDirectoryLabel"));
        QSizePolicy sizePolicy1(QSizePolicy::Minimum, QSizePolicy::Preferred);
        sizePolicy1.setHorizontalStretch(0);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(databaseDirectoryLabel->sizePolicy().hasHeightForWidth());
        databaseDirectoryLabel->setSizePolicy(sizePolicy1);

        gridLayout_11->addWidget(databaseDirectoryLabel, 13, 0, 1, 1);

        databaseDirectoryPathLabel = new QLabel(frame_3);
        databaseDirectoryPathLabel->setObjectName(QString::fromUtf8("databaseDirectoryPathLabel"));
        databaseDirectoryPathLabel->setStyleSheet(QString::fromUtf8(""));
        databaseDirectoryPathLabel->setFrameShape(QFrame::Panel);

        gridLayout_11->addWidget(databaseDirectoryPathLabel, 13, 1, 1, 1);

        gridLayout_10 = new QGridLayout();
        gridLayout_10->setObjectName(QString::fromUtf8("gridLayout_10"));
        databaseTypeLabel = new QLabel(frame_3);
        databaseTypeLabel->setObjectName(QString::fromUtf8("databaseTypeLabel"));

        gridLayout_10->addWidget(databaseTypeLabel, 0, 0, 1, 1);

        databaseTypeComboBox = new QComboBox(frame_3);
        databaseTypeComboBox->addItem(QString());
        databaseTypeComboBox->addItem(QString());
        databaseTypeComboBox->addItem(QString());
        databaseTypeComboBox->addItem(QString());
        databaseTypeComboBox->setObjectName(QString::fromUtf8("databaseTypeComboBox"));

        gridLayout_10->addWidget(databaseTypeComboBox, 0, 1, 1, 1);

        autoStartDaemonLabel = new QLabel(frame_3);
        autoStartDaemonLabel->setObjectName(QString::fromUtf8("autoStartDaemonLabel"));

        gridLayout_10->addWidget(autoStartDaemonLabel, 0, 3, 1, 1);

        autoStartDaemonCheckBox = new QCheckBox(frame_3);
        autoStartDaemonCheckBox->setObjectName(QString::fromUtf8("autoStartDaemonCheckBox"));

        gridLayout_10->addWidget(autoStartDaemonCheckBox, 0, 4, 1, 1);

        checkPerDayLabel1 = new QLabel(frame_3);
        checkPerDayLabel1->setObjectName(QString::fromUtf8("checkPerDayLabel1"));

        gridLayout_10->addWidget(checkPerDayLabel1, 1, 0, 1, 1);

        checkPerDaySpinBox = new QSpinBox(frame_3);
        checkPerDaySpinBox->setObjectName(QString::fromUtf8("checkPerDaySpinBox"));
        checkPerDaySpinBox->setMinimum(1);
        checkPerDaySpinBox->setMaximum(96);

        gridLayout_10->addWidget(checkPerDaySpinBox, 1, 1, 1, 1);

        checkPerDayLabel2 = new QLabel(frame_3);
        checkPerDayLabel2->setObjectName(QString::fromUtf8("checkPerDayLabel2"));

        gridLayout_10->addWidget(checkPerDayLabel2, 1, 2, 1, 1);

        runasrootLabel = new QLabel(frame_3);
        runasrootLabel->setObjectName(QString::fromUtf8("runasrootLabel"));

        gridLayout_10->addWidget(runasrootLabel, 1, 3, 1, 1);

        runasrootCheckBox = new QCheckBox(frame_3);
        runasrootCheckBox->setObjectName(QString::fromUtf8("runasrootCheckBox"));
        runasrootCheckBox->setStyleSheet(QString::fromUtf8("margin-top:10px;"));

        gridLayout_10->addWidget(runasrootCheckBox, 1, 4, 1, 1);


        gridLayout_11->addLayout(gridLayout_10, 14, 0, 1, 7);

        httpProxyPortLabel = new QLabel(frame_3);
        httpProxyPortLabel->setObjectName(QString::fromUtf8("httpProxyPortLabel"));
        httpProxyPortLabel->setStyleSheet(QString::fromUtf8("margin-left:5px;"));

        gridLayout_11->addWidget(httpProxyPortLabel, 2, 4, 1, 3);

        httpProxyUsernameLabel = new QLabel(frame_3);
        httpProxyUsernameLabel->setObjectName(QString::fromUtf8("httpProxyUsernameLabel"));
        httpProxyUsernameLabel->setStyleSheet(QString::fromUtf8("margin-left:5px;"));

        gridLayout_11->addWidget(httpProxyUsernameLabel, 4, 4, 1, 3);

        httpProxyPasswordLabel = new QLabel(frame_3);
        httpProxyPasswordLabel->setObjectName(QString::fromUtf8("httpProxyPasswordLabel"));
        httpProxyPasswordLabel->setStyleSheet(QString::fromUtf8("margin-left:5px;"));

        gridLayout_11->addWidget(httpProxyPasswordLabel, 5, 4, 1, 3);

        onUpdateExecuteLabel = new QLabel(frame_3);
        onUpdateExecuteLabel->setObjectName(QString::fromUtf8("onUpdateExecuteLabel"));
        onUpdateExecuteLabel->setStyleSheet(QString::fromUtf8("margin-left:5px;"));

        gridLayout_11->addWidget(onUpdateExecuteLabel, 6, 4, 1, 3);

        onErrorExecuteLabel = new QLabel(frame_3);
        onErrorExecuteLabel->setObjectName(QString::fromUtf8("onErrorExecuteLabel"));
        onErrorExecuteLabel->setStyleSheet(QString::fromUtf8("margin-left:5px;"));

        gridLayout_11->addWidget(onErrorExecuteLabel, 7, 4, 1, 3);

        onOutdatedExecuteLabel = new QLabel(frame_3);
        onOutdatedExecuteLabel->setObjectName(QString::fromUtf8("onOutdatedExecuteLabel"));
        onOutdatedExecuteLabel->setStyleSheet(QString::fromUtf8("margin-left:5px;"));

        gridLayout_11->addWidget(onOutdatedExecuteLabel, 8, 4, 1, 3);

        line = new QFrame(frame_3);
        line->setObjectName(QString::fromUtf8("line"));
        line->setFrameShape(QFrame::HLine);
        line->setFrameShadow(QFrame::Sunken);

        gridLayout_11->addWidget(line, 11, 0, 1, 9);


        gridLayout_12->addWidget(frame_3, 0, 0, 1, 1);

        horizontalSpacer = new QSpacerItem(378, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout_12->addItem(horizontalSpacer, 0, 1, 1, 1);

        verticalSpacer = new QSpacerItem(20, 61, QSizePolicy::Minimum, QSizePolicy::Expanding);

        gridLayout_12->addItem(verticalSpacer, 1, 0, 1, 1);


        gridLayout_9->addWidget(frame, 0, 0, 1, 1);

        QIcon icon3;
        icon3.addFile(QString::fromUtf8(":/icons/icons/options.png"), QSize(), QIcon::Normal, QIcon::Off);
        tabWidget->addTab(tab_2, icon3, QString());

        gridLayout_7->addWidget(tabWidget, 0, 0, 1, 1);


        retranslateUi(freshclamsetter);
        QObject::connect(updateNowButton, SIGNAL(clicked()), freshclamsetter, SLOT(slot_updateNowButtonClicked()));
        QObject::connect(startStopDeamonButton, SIGNAL(clicked()), freshclamsetter, SLOT(slot_startStopDeamonButtonClicked()));
        QObject::connect(clearLogButton, SIGNAL(clicked()), freshclamsetter, SLOT(slot_clearLogButtonClicked()));
        QObject::connect(deamonClearLogButton, SIGNAL(clicked()), freshclamsetter, SLOT(slot_clearDeamonLogButtonClicked()));
        QObject::connect(autoStartDaemonCheckBox, SIGNAL(clicked()), freshclamsetter, SLOT(slot_autoStartDaemon()));
        QObject::connect(runasrootCheckBox, SIGNAL(clicked()), freshclamsetter, SLOT(slot_runasrootCheckBoxChanged()));
        QObject::connect(checkPerDaySpinBox, SIGNAL(valueChanged(int)), freshclamsetter, SLOT(slot_writeFreshclamSettings()));
        QObject::connect(databaseTypeComboBox, SIGNAL(activated(int)), freshclamsetter, SLOT(slot_writeFreshclamSettings()));
        QObject::connect(logVerboseComboBox, SIGNAL(activated(int)), freshclamsetter, SLOT(slot_writeFreshclamSettings()));
        QObject::connect(logTimeComboBox, SIGNAL(activated(int)), freshclamsetter, SLOT(slot_writeFreshclamSettings()));
        QObject::connect(logRotateComboBox, SIGNAL(activated(int)), freshclamsetter, SLOT(slot_writeFreshclamSettings()));
        QObject::connect(logFacilityComboBox, SIGNAL(activated(int)), freshclamsetter, SLOT(slot_writeFreshclamSettings()));
        QObject::connect(logSysLogComboBox, SIGNAL(activated(int)), freshclamsetter, SLOT(slot_writeFreshclamSettings()));
        QObject::connect(databaseMirrorLineEdit, SIGNAL(textChanged(QString)), freshclamsetter, SLOT(slot_writeFreshclamSettings()));
        QObject::connect(databaseOwnerLineEdit, SIGNAL(textChanged(QString)), freshclamsetter, SLOT(slot_writeFreshclamSettings()));
        QObject::connect(pidFileSelectPushButton, SIGNAL(clicked()), freshclamsetter, SLOT(slot_pidFileSelectButtonClicked()));
        QObject::connect(httpProxyServerLineEdit, SIGNAL(textChanged(QString)), freshclamsetter, SLOT(slot_writeFreshclamSettings()));
        QObject::connect(httpProxyUsernameLineEdit, SIGNAL(textChanged(QString)), freshclamsetter, SLOT(slot_writeFreshclamSettings()));
        QObject::connect(httpProxyPasswordLineEdit, SIGNAL(textChanged(QString)), freshclamsetter, SLOT(slot_writeFreshclamSettings()));
        QObject::connect(onUpdateExecuteLineEdit, SIGNAL(textChanged(QString)), freshclamsetter, SLOT(slot_writeFreshclamSettings()));
        QObject::connect(onErrorExecuteLineEdit, SIGNAL(textChanged(QString)), freshclamsetter, SLOT(slot_writeFreshclamSettings()));
        QObject::connect(onOutdatedExecuteLineEdit, SIGNAL(textChanged(QString)), freshclamsetter, SLOT(slot_writeFreshclamSettings()));
        QObject::connect(onUpdateExecutePushButton, SIGNAL(clicked()), freshclamsetter, SLOT(slot_onUpdateExecuteButtonClicked()));
        QObject::connect(onErrorExecutePushButton, SIGNAL(clicked()), freshclamsetter, SLOT(slot_onErrorExecuteButtonClicked()));
        QObject::connect(onOutdatedExecutePushButton, SIGNAL(clicked()), freshclamsetter, SLOT(slot_onOutdatedExecuteButtonClicked()));
        QObject::connect(httpProxyPortLineEdit, SIGNAL(textChanged(QString)), freshclamsetter, SLOT(slot_writeFreshclamSettings()));

        tabWidget->setCurrentIndex(0);


        QMetaObject::connectSlotsByName(freshclamsetter);
    } // setupUi

    void retranslateUi(QWidget *freshclamsetter)
    {
        freshclamsetter->setWindowTitle(QCoreApplication::translate("freshclamsetter", "Form", nullptr));
        updateSettingsGroupBox->setTitle(QString());
        updateNowButton->setText(QCoreApplication::translate("freshclamsetter", "Update now!", nullptr));
        logMessageGroupBox->setTitle(QCoreApplication::translate("freshclamsetter", "Freshclam Log-Messages", nullptr));
        clearLogButton->setText(QCoreApplication::translate("freshclamsetter", "Clear Log", nullptr));
        deamonSettingsGroupBox->setTitle(QString());
        startStopDeamonButton->setText(QCoreApplication::translate("freshclamsetter", "Deamon not running - start deamon", nullptr));
#if QT_CONFIG(shortcut)
        startStopDeamonButton->setShortcut(QCoreApplication::translate("freshclamsetter", "Ctrl+S, Ctrl+W", nullptr));
#endif // QT_CONFIG(shortcut)
        deamonGroupBox->setTitle(QCoreApplication::translate("freshclamsetter", "Deamon Log-Messages", nullptr));
        deamonClearLogButton->setText(QCoreApplication::translate("freshclamsetter", "Clear Log", nullptr));
#if QT_CONFIG(shortcut)
        deamonClearLogButton->setShortcut(QCoreApplication::translate("freshclamsetter", "Ctrl+S, Ctrl+W", nullptr));
#endif // QT_CONFIG(shortcut)
        groupBox->setTitle(QCoreApplication::translate("freshclamsetter", "Update Info", nullptr));
        updateInfoText->setHtml(QCoreApplication::translate("freshclamsetter", "<!DOCTYPE HTML PUBLIC \"-//W3C//DTD HTML 4.0//EN\" \"http://www.w3.org/TR/REC-html40/strict.dtd\">\n"
"<html><head><meta name=\"qrichtext\" content=\"1\" /><meta charset=\"utf-8\" /><style type=\"text/css\">\n"
"p, li { white-space: pre-wrap; }\n"
"hr { height: 1px; border-width: 0; }\n"
"li.unchecked::marker { content: \"\\2610\"; }\n"
"li.checked::marker { content: \"\\2612\"; }\n"
"</style></head><body style=\" font-family:'Noto Sans'; font-size:10pt; font-weight:400; font-style:normal;\">\n"
"<p style=\"-qt-paragraph-type:empty; margin-top:0px; margin-bottom:0px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px; font-family:'Sans Serif'; font-size:9pt;\"><br /></p></body></html>", nullptr));
        tabWidget->setTabText(tabWidget->indexOf(tab), QCoreApplication::translate("freshclamsetter", "Freshclam", nullptr));
        freshclamLogoIconLabel->setText(QString());
        freshclamLogoTextLabel->setText(QCoreApplication::translate("freshclamsetter", "Freshclam Settings", nullptr));
#if QT_CONFIG(tooltip)
        freshclamLocationLabel->setToolTip(QCoreApplication::translate("freshclamsetter", "autodecteced location of the freshclam binary", nullptr));
#endif // QT_CONFIG(tooltip)
        freshclamLocationLabel->setText(QCoreApplication::translate("freshclamsetter", "freshclam (Info)", nullptr));
        freshclamLocationLineEdit->setText(QCoreApplication::translate("freshclamsetter", "not found", nullptr));
        httpProxyServerLabel->setText(QCoreApplication::translate("freshclamsetter", "HTTPProxyServer", nullptr));
#if QT_CONFIG(tooltip)
        pidFileLabel->setToolTip(QCoreApplication::translate("freshclamsetter", "This option allows you to save the process identifier of the daemon to a file specified in the argument.", nullptr));
#endif // QT_CONFIG(tooltip)
        pidFileLabel->setText(QCoreApplication::translate("freshclamsetter", "PID-File:", nullptr));
        pidFilePathLabel->setText(QCoreApplication::translate("freshclamsetter", "/tmp/freshclam.pid", nullptr));
        pidFileSelectPushButton->setText(QCoreApplication::translate("freshclamsetter", "...", nullptr));
#if QT_CONFIG(tooltip)
        databaseOwnerLabel->setToolTip(QCoreApplication::translate("freshclamsetter", "When started by root, drop privileges to a specified user. The user will be determined by the application and must match the owner of the database directory", nullptr));
#endif // QT_CONFIG(tooltip)
        databaseOwnerLabel->setText(QCoreApplication::translate("freshclamsetter", "DatabaseOwner:", nullptr));
        httpProxyUsernameLineEdit->setText(QString());
#if QT_CONFIG(tooltip)
        databaseMirrorLabel->setToolTip(QCoreApplication::translate("freshclamsetter", "DatabaseMirror specifies to which mirror(s) freshclam should connect.\n"
"You should have at least one entries: database.clamav.net. \n"
"Now that CloudFlare is being used as our Content Delivery Network (CDN),  this  one  domain\n"
"name works world-wide to direct freshclam to the closest geographic endpoint.\n"
"Default: database.clamav.net\n"
"", nullptr));
#endif // QT_CONFIG(tooltip)
        databaseMirrorLabel->setText(QCoreApplication::translate("freshclamsetter", "DatabaseMirror:", nullptr));
        databaseMirrorLineEdit->setText(QCoreApplication::translate("freshclamsetter", "database.clamav.net", nullptr));
#if QT_CONFIG(tooltip)
        logSysLogLabel->setToolTip(QCoreApplication::translate("freshclamsetter", "Enable logging to Syslog. May be used in combination with UpdateLogFile.", nullptr));
#endif // QT_CONFIG(tooltip)
        logSysLogLabel->setText(QCoreApplication::translate("freshclamsetter", "LogSysLog:", nullptr));
        logSysLogComboBox->setItemText(0, QCoreApplication::translate("freshclamsetter", "no", nullptr));
        logSysLogComboBox->setItemText(1, QCoreApplication::translate("freshclamsetter", "yes", nullptr));

        onUpdateExecutePushButton->setText(QCoreApplication::translate("freshclamsetter", "...", nullptr));
#if QT_CONFIG(tooltip)
        logFacilityLabel->setToolTip(QCoreApplication::translate("freshclamsetter", "Specify the type of syslog messages - please refer to 'man syslog' for facility names.\n"
"              Default: LOG_LOCAL6", nullptr));
#endif // QT_CONFIG(tooltip)
        logFacilityLabel->setText(QCoreApplication::translate("freshclamsetter", "LogFacility:", nullptr));
        logFacilityComboBox->setItemText(0, QCoreApplication::translate("freshclamsetter", "LOG_LOCAL6", nullptr));
        logFacilityComboBox->setItemText(1, QCoreApplication::translate("freshclamsetter", "LOG_MAIL", nullptr));

        onErrorExecutePushButton->setText(QCoreApplication::translate("freshclamsetter", "...", nullptr));
#if QT_CONFIG(tooltip)
        logRotateLabel->setToolTip(QCoreApplication::translate("freshclamsetter", "Rotate log file. Requires LogFileMaxSize option set prior to this option.", nullptr));
#endif // QT_CONFIG(tooltip)
        logRotateLabel->setText(QCoreApplication::translate("freshclamsetter", "LogRotate:", nullptr));
        logRotateComboBox->setItemText(0, QCoreApplication::translate("freshclamsetter", "yes", nullptr));
        logRotateComboBox->setItemText(1, QCoreApplication::translate("freshclamsetter", "no", nullptr));

        onOutdatedExecutePushButton->setText(QCoreApplication::translate("freshclamsetter", "...", nullptr));
#if QT_CONFIG(tooltip)
        logTimeLabel->setToolTip(QCoreApplication::translate("freshclamsetter", "Log time with each message.", nullptr));
#endif // QT_CONFIG(tooltip)
        logTimeLabel->setText(QCoreApplication::translate("freshclamsetter", "LogTime:", nullptr));
        logTimeComboBox->setItemText(0, QCoreApplication::translate("freshclamsetter", "yes", nullptr));
        logTimeComboBox->setItemText(1, QCoreApplication::translate("freshclamsetter", "no", nullptr));

#if QT_CONFIG(tooltip)
        logVerboseLabel->setToolTip(QCoreApplication::translate("freshclamsetter", "Enable verbose logging.", nullptr));
#endif // QT_CONFIG(tooltip)
        logVerboseLabel->setText(QCoreApplication::translate("freshclamsetter", "LogVerbose", nullptr));
        logVerboseComboBox->setItemText(0, QCoreApplication::translate("freshclamsetter", "yes", nullptr));
        logVerboseComboBox->setItemText(1, QCoreApplication::translate("freshclamsetter", "no", nullptr));

        freshclamImageLabel->setText(QString());
        freshclamLabel->setText(QCoreApplication::translate("freshclamsetter", "FreshClam Daemon", nullptr));
#if QT_CONFIG(tooltip)
        databaseDirectoryLabel->setToolTip(QCoreApplication::translate("freshclamsetter", "Path to a directory containing database files.", nullptr));
#endif // QT_CONFIG(tooltip)
        databaseDirectoryLabel->setText(QCoreApplication::translate("freshclamsetter", "DatabaseDirectory", nullptr));
        databaseDirectoryPathLabel->setText(QString());
#if QT_CONFIG(tooltip)
        databaseTypeLabel->setToolTip(QCoreApplication::translate("freshclamsetter", "Which database to update\n"
"Default: all", nullptr));
#endif // QT_CONFIG(tooltip)
        databaseTypeLabel->setText(QCoreApplication::translate("freshclamsetter", "Update Database", nullptr));
        databaseTypeComboBox->setItemText(0, QCoreApplication::translate("freshclamsetter", "All", nullptr));
        databaseTypeComboBox->setItemText(1, QCoreApplication::translate("freshclamsetter", "main", nullptr));
        databaseTypeComboBox->setItemText(2, QCoreApplication::translate("freshclamsetter", "daily", nullptr));
        databaseTypeComboBox->setItemText(3, QCoreApplication::translate("freshclamsetter", "bytecode", nullptr));

        autoStartDaemonLabel->setText(QCoreApplication::translate("freshclamsetter", "Start daemon automatically\n"
"at program start", nullptr));
        autoStartDaemonCheckBox->setText(QString());
#if QT_CONFIG(tooltip)
        checkPerDayLabel1->setToolTip(QCoreApplication::translate("freshclamsetter", "Number of database checks per day.", nullptr));
#endif // QT_CONFIG(tooltip)
        checkPerDayLabel1->setText(QCoreApplication::translate("freshclamsetter", "Check for Updates", nullptr));
        checkPerDayLabel2->setText(QCoreApplication::translate("freshclamsetter", "times per days", nullptr));
        runasrootLabel->setText(QCoreApplication::translate("freshclamsetter", "Execute Daemon and\n"
"manual update as root", nullptr));
        runasrootCheckBox->setText(QString());
        httpProxyPortLabel->setText(QCoreApplication::translate("freshclamsetter", "HTTPProxy Port", nullptr));
        httpProxyUsernameLabel->setText(QCoreApplication::translate("freshclamsetter", "HTTPProxyUsername", nullptr));
        httpProxyPasswordLabel->setText(QCoreApplication::translate("freshclamsetter", "HTTPProxyPassword", nullptr));
        onUpdateExecuteLabel->setText(QCoreApplication::translate("freshclamsetter", "OnUpdateExecute", nullptr));
        onErrorExecuteLabel->setText(QCoreApplication::translate("freshclamsetter", "OnErrorExecute", nullptr));
        onOutdatedExecuteLabel->setText(QCoreApplication::translate("freshclamsetter", "OnOutdatedExecute", nullptr));
        tabWidget->setTabText(tabWidget->indexOf(tab_2), QCoreApplication::translate("freshclamsetter", "Freshclam Settings", nullptr));
    } // retranslateUi

};

namespace Ui {
    class freshclamsetter: public Ui_freshclamsetter {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_FRESHCLAMSETTER_H
