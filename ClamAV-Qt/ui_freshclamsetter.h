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
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPlainTextEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QTextEdit>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_freshclamsetter
{
public:
    QGridLayout *gridLayout_6;
    QGroupBox *deamonSettingsGroupBox;
    QGridLayout *gridLayout;
    QCheckBox *enableStatsCheckBox;
    QLabel *checkForUpdatesLabel;
    QSpinBox *updatesPerDaySpinBox;
    QLabel *timesPerDayLabel;
    QPushButton *startStopDeamonButton;
    QLineEdit *statsIDLineEdit;
    QLabel *withStatsLabel;
    QGroupBox *deamonGroupBox;
    QGridLayout *gridLayout_5;
    QPlainTextEdit *deamonLogText;
    QPushButton *deamonClearLogButton;
    QGridLayout *gridLayout_4;
    QGroupBox *updateSettingsGroupBox;
    QGridLayout *gridLayout_2;
    QComboBox *dataBaseComboBox;
    QPushButton *selectDataBaseDirectoryButton;
    QLineEdit *dataBaseDirectoryLineEdit;
    QLabel *dataBaseDirectoryLabel;
    QLabel *updateDateBaseLabel;
    QPushButton *updateNowButton;
    QGroupBox *logMessageGroupBox;
    QGridLayout *gridLayout_3;
    QPlainTextEdit *logPlainText;
    QPushButton *clearLogButton;
    QGroupBox *groupBox;
    QGridLayout *gridLayout_8;
    QTextEdit *updateInfoText;

    void setupUi(QWidget *freshclamsetter)
    {
        if (freshclamsetter->objectName().isEmpty())
            freshclamsetter->setObjectName(QString::fromUtf8("freshclamsetter"));
        freshclamsetter->resize(681, 425);
        gridLayout_6 = new QGridLayout(freshclamsetter);
        gridLayout_6->setObjectName(QString::fromUtf8("gridLayout_6"));
        deamonSettingsGroupBox = new QGroupBox(freshclamsetter);
        deamonSettingsGroupBox->setObjectName(QString::fromUtf8("deamonSettingsGroupBox"));
        gridLayout = new QGridLayout(deamonSettingsGroupBox);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        enableStatsCheckBox = new QCheckBox(deamonSettingsGroupBox);
        enableStatsCheckBox->setObjectName(QString::fromUtf8("enableStatsCheckBox"));

        gridLayout->addWidget(enableStatsCheckBox, 1, 0, 1, 1);

        checkForUpdatesLabel = new QLabel(deamonSettingsGroupBox);
        checkForUpdatesLabel->setObjectName(QString::fromUtf8("checkForUpdatesLabel"));

        gridLayout->addWidget(checkForUpdatesLabel, 0, 0, 1, 2);

        updatesPerDaySpinBox = new QSpinBox(deamonSettingsGroupBox);
        updatesPerDaySpinBox->setObjectName(QString::fromUtf8("updatesPerDaySpinBox"));
        updatesPerDaySpinBox->setMinimum(1);
        updatesPerDaySpinBox->setMaximum(50);

        gridLayout->addWidget(updatesPerDaySpinBox, 0, 2, 1, 1);

        timesPerDayLabel = new QLabel(deamonSettingsGroupBox);
        timesPerDayLabel->setObjectName(QString::fromUtf8("timesPerDayLabel"));

        gridLayout->addWidget(timesPerDayLabel, 0, 3, 1, 1);

        startStopDeamonButton = new QPushButton(deamonSettingsGroupBox);
        startStopDeamonButton->setObjectName(QString::fromUtf8("startStopDeamonButton"));
        startStopDeamonButton->setStyleSheet(QString::fromUtf8("background:red"));
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/icons/icons/freshclam.png"), QSize(), QIcon::Normal, QIcon::Off);
        startStopDeamonButton->setIcon(icon);
        startStopDeamonButton->setIconSize(QSize(22, 22));

        gridLayout->addWidget(startStopDeamonButton, 2, 0, 1, 4);

        statsIDLineEdit = new QLineEdit(deamonSettingsGroupBox);
        statsIDLineEdit->setObjectName(QString::fromUtf8("statsIDLineEdit"));

        gridLayout->addWidget(statsIDLineEdit, 1, 3, 1, 1);

        withStatsLabel = new QLabel(deamonSettingsGroupBox);
        withStatsLabel->setObjectName(QString::fromUtf8("withStatsLabel"));

        gridLayout->addWidget(withStatsLabel, 1, 1, 1, 2);


        gridLayout_6->addWidget(deamonSettingsGroupBox, 0, 1, 1, 2);

        deamonGroupBox = new QGroupBox(freshclamsetter);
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
        QIcon icon1;
        icon1.addFile(QString::fromUtf8(":/icons/icons/trash-can.png"), QSize(), QIcon::Normal, QIcon::Off);
        deamonClearLogButton->setIcon(icon1);
        deamonClearLogButton->setIconSize(QSize(22, 22));

        gridLayout_5->addWidget(deamonClearLogButton, 1, 0, 1, 1);


        gridLayout_6->addWidget(deamonGroupBox, 1, 2, 1, 1);

        gridLayout_4 = new QGridLayout();
        gridLayout_4->setObjectName(QString::fromUtf8("gridLayout_4"));
        updateSettingsGroupBox = new QGroupBox(freshclamsetter);
        updateSettingsGroupBox->setObjectName(QString::fromUtf8("updateSettingsGroupBox"));
        gridLayout_2 = new QGridLayout(updateSettingsGroupBox);
        gridLayout_2->setObjectName(QString::fromUtf8("gridLayout_2"));
        dataBaseComboBox = new QComboBox(updateSettingsGroupBox);
        dataBaseComboBox->addItem(QString());
        dataBaseComboBox->addItem(QString());
        dataBaseComboBox->addItem(QString());
        dataBaseComboBox->addItem(QString());
        dataBaseComboBox->setObjectName(QString::fromUtf8("dataBaseComboBox"));

        gridLayout_2->addWidget(dataBaseComboBox, 1, 1, 1, 2);

        selectDataBaseDirectoryButton = new QPushButton(updateSettingsGroupBox);
        selectDataBaseDirectoryButton->setObjectName(QString::fromUtf8("selectDataBaseDirectoryButton"));

        gridLayout_2->addWidget(selectDataBaseDirectoryButton, 0, 2, 1, 1);

        dataBaseDirectoryLineEdit = new QLineEdit(updateSettingsGroupBox);
        dataBaseDirectoryLineEdit->setObjectName(QString::fromUtf8("dataBaseDirectoryLineEdit"));
        dataBaseDirectoryLineEdit->setReadOnly(true);

        gridLayout_2->addWidget(dataBaseDirectoryLineEdit, 0, 1, 1, 1);

        dataBaseDirectoryLabel = new QLabel(updateSettingsGroupBox);
        dataBaseDirectoryLabel->setObjectName(QString::fromUtf8("dataBaseDirectoryLabel"));

        gridLayout_2->addWidget(dataBaseDirectoryLabel, 0, 0, 1, 1);

        updateDateBaseLabel = new QLabel(updateSettingsGroupBox);
        updateDateBaseLabel->setObjectName(QString::fromUtf8("updateDateBaseLabel"));

        gridLayout_2->addWidget(updateDateBaseLabel, 1, 0, 1, 1);

        updateNowButton = new QPushButton(updateSettingsGroupBox);
        updateNowButton->setObjectName(QString::fromUtf8("updateNowButton"));
        updateNowButton->setStyleSheet(QString::fromUtf8("background:green"));
        QIcon icon2;
        icon2.addFile(QString::fromUtf8(":/icons/icons/start.png"), QSize(), QIcon::Normal, QIcon::Off);
        updateNowButton->setIcon(icon2);
        updateNowButton->setIconSize(QSize(22, 22));

        gridLayout_2->addWidget(updateNowButton, 2, 0, 1, 3);


        gridLayout_4->addWidget(updateSettingsGroupBox, 0, 0, 1, 1);

        logMessageGroupBox = new QGroupBox(freshclamsetter);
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
        clearLogButton->setIcon(icon1);
        clearLogButton->setIconSize(QSize(22, 22));

        gridLayout_3->addWidget(clearLogButton, 1, 0, 1, 1);


        gridLayout_4->addWidget(logMessageGroupBox, 1, 0, 1, 1);


        gridLayout_6->addLayout(gridLayout_4, 0, 0, 2, 1);

        groupBox = new QGroupBox(freshclamsetter);
        groupBox->setObjectName(QString::fromUtf8("groupBox"));
        groupBox->setMaximumSize(QSize(16777215, 150));
        groupBox->setStyleSheet(QString::fromUtf8("background:#aa3"));
        gridLayout_8 = new QGridLayout(groupBox);
        gridLayout_8->setObjectName(QString::fromUtf8("gridLayout_8"));
        updateInfoText = new QTextEdit(groupBox);
        updateInfoText->setObjectName(QString::fromUtf8("updateInfoText"));
        updateInfoText->setMaximumSize(QSize(16777215, 16777215));
        updateInfoText->setReadOnly(true);

        gridLayout_8->addWidget(updateInfoText, 0, 0, 1, 1);


        gridLayout_6->addWidget(groupBox, 2, 0, 1, 3);


        retranslateUi(freshclamsetter);
        QObject::connect(selectDataBaseDirectoryButton, SIGNAL(clicked()), freshclamsetter, SLOT(slot_selectDataBaseDirectoryButtonClicked()));
        QObject::connect(dataBaseComboBox, SIGNAL(activated(int)), freshclamsetter, SLOT(slot_dataBaseComboBoxActivated()));
        QObject::connect(updateNowButton, SIGNAL(clicked()), freshclamsetter, SLOT(slot_updateNowButtonClicked()));
        QObject::connect(startStopDeamonButton, SIGNAL(clicked()), freshclamsetter, SLOT(slot_startStopDeamonButtonClicked()));
        QObject::connect(updatesPerDaySpinBox, SIGNAL(editingFinished()), freshclamsetter, SLOT(slot_updatesPerDaySpinBoxActivated()));
        QObject::connect(statsIDLineEdit, SIGNAL(editingFinished()), freshclamsetter, SLOT(slot_statsIdLineEditActivated()));
        QObject::connect(enableStatsCheckBox, SIGNAL(clicked()), freshclamsetter, SLOT(slot_enableStatsCheckBoxActivated()));
        QObject::connect(clearLogButton, SIGNAL(clicked()), freshclamsetter, SLOT(slot_clearLogButtonClicked()));
        QObject::connect(deamonClearLogButton, SIGNAL(clicked()), freshclamsetter, SLOT(slot_clearDeamonLogButtonClicked()));

        QMetaObject::connectSlotsByName(freshclamsetter);
    } // setupUi

    void retranslateUi(QWidget *freshclamsetter)
    {
        freshclamsetter->setWindowTitle(QCoreApplication::translate("freshclamsetter", "Form", nullptr));
        deamonSettingsGroupBox->setTitle(QCoreApplication::translate("freshclamsetter", "Deamon Settings", nullptr));
        enableStatsCheckBox->setText(QCoreApplication::translate("freshclamsetter", "Enable Stats", nullptr));
        checkForUpdatesLabel->setText(QCoreApplication::translate("freshclamsetter", "Check for Updates ", nullptr));
        timesPerDayLabel->setText(QCoreApplication::translate("freshclamsetter", "times per day", nullptr));
        startStopDeamonButton->setText(QCoreApplication::translate("freshclamsetter", "Deamon not running - start deamon", nullptr));
#if QT_CONFIG(shortcut)
        startStopDeamonButton->setShortcut(QCoreApplication::translate("freshclamsetter", "Ctrl+S, Ctrl+W", nullptr));
#endif // QT_CONFIG(shortcut)
        statsIDLineEdit->setText(QCoreApplication::translate("freshclamsetter", "0", nullptr));
        withStatsLabel->setText(QCoreApplication::translate("freshclamsetter", "with stats id", nullptr));
        deamonGroupBox->setTitle(QCoreApplication::translate("freshclamsetter", "Deamon Log-Messages", nullptr));
        deamonClearLogButton->setText(QCoreApplication::translate("freshclamsetter", "Clear Log", nullptr));
#if QT_CONFIG(shortcut)
        deamonClearLogButton->setShortcut(QCoreApplication::translate("freshclamsetter", "Ctrl+S, Ctrl+W", nullptr));
#endif // QT_CONFIG(shortcut)
        updateSettingsGroupBox->setTitle(QCoreApplication::translate("freshclamsetter", "Update Settings", nullptr));
        dataBaseComboBox->setItemText(0, QCoreApplication::translate("freshclamsetter", "All", nullptr));
        dataBaseComboBox->setItemText(1, QCoreApplication::translate("freshclamsetter", "main", nullptr));
        dataBaseComboBox->setItemText(2, QCoreApplication::translate("freshclamsetter", "daily", nullptr));
        dataBaseComboBox->setItemText(3, QCoreApplication::translate("freshclamsetter", "bytecode", nullptr));

        selectDataBaseDirectoryButton->setText(QCoreApplication::translate("freshclamsetter", "...", nullptr));
        dataBaseDirectoryLabel->setText(QCoreApplication::translate("freshclamsetter", "Database Directory", nullptr));
        updateDateBaseLabel->setText(QCoreApplication::translate("freshclamsetter", "Update Database", nullptr));
        updateNowButton->setText(QCoreApplication::translate("freshclamsetter", "Update now!", nullptr));
        logMessageGroupBox->setTitle(QCoreApplication::translate("freshclamsetter", "Freshclam Log-Messages", nullptr));
        clearLogButton->setText(QCoreApplication::translate("freshclamsetter", "Clear Log", nullptr));
        groupBox->setTitle(QCoreApplication::translate("freshclamsetter", "Update Info", nullptr));
        updateInfoText->setHtml(QCoreApplication::translate("freshclamsetter", "<!DOCTYPE HTML PUBLIC \"-//W3C//DTD HTML 4.0//EN\" \"http://www.w3.org/TR/REC-html40/strict.dtd\">\n"
"<html><head><meta name=\"qrichtext\" content=\"1\" /><style type=\"text/css\">\n"
"p, li { white-space: pre-wrap; }\n"
"</style></head><body style=\" font-family:'Sans Serif'; font-size:9pt; font-weight:400; font-style:normal;\">\n"
"<p style=\"-qt-paragraph-type:empty; margin-top:0px; margin-bottom:0px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\"><br /></p></body></html>", nullptr));
    } // retranslateUi

};

namespace Ui {
    class freshclamsetter: public Ui_freshclamsetter {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_FRESHCLAMSETTER_H
