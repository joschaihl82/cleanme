/********************************************************************************
** Form generated from reading UI file 'preferences_dialog.ui'
**
** Created by: Qt User Interface Compiler version 5.15.18
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_PREFERENCES_DIALOG_H
#define UI_PREFERENCES_DIALOG_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QDialog>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_PreferencesDialog
{
public:
    QVBoxLayout *verticalLayout;
    QTabWidget *tabWidget;
    QWidget *tab_4;
    QVBoxLayout *verticalLayout_5;
    QGroupBox *groupBox_2;
    QGridLayout *gridLayout_3;
    QToolButton *rcloneBrowse;
    QLabel *label;
    QLabel *label_12;
    QToolButton *defaultUploadDirBrowse;
    QLineEdit *rclone;
    QLabel *mountLabel;
    QLineEdit *defaultDownloadOptions;
    QLineEdit *defaultDownloadDir;
    QLabel *label_1;
    QToolButton *rcloneConfBrowse;
    QLineEdit *rcloneConf;
    QLabel *label_11;
    QLabel *label_2;
    QLineEdit *mount;
    QLineEdit *defaultUploadOptions;
    QLineEdit *defaultUploadDir;
    QLabel *label_d;
    QLabel *label_10;
    QToolButton *defaultDownloadDirBrowse;
    QLineEdit *defaultRcloneOptions;
    QLabel *label_u;
    QLineEdit *stream;
    QSpacerItem *verticalSpacer1;
    QGroupBox *groupBox_4;
    QVBoxLayout *verticalLayout_4;
    QCheckBox *checkRcloneBrowserUpdates;
    QCheckBox *checkRcloneUpdates;
    QSpacerItem *verticalSpacer_General;
    QWidget *tab_2;
    QVBoxLayout *verticalLayout_2;
    QGroupBox *groupBox_3;
    QGridLayout *gridLayout_4;
    QCheckBox *alwaysShowInTray;
    QCheckBox *closeToTray;
    QCheckBox *notifyFinishedTransfers;
    QSpacerItem *verticalSpacer2;
    QGroupBox *groupBox;
    QGridLayout *gridLayout;
    QCheckBox *showFileIcons;
    QCheckBox *rowColors;
    QCheckBox *showHidden;
    QLabel *info;
    QLabel *darkMode_info;
    QCheckBox *showFolderIcons;
    QCheckBox *darkMode;
    QSpacerItem *verticalSpacer3;
    QGroupBox *groupBox_5;
    QHBoxLayout *horizontalLayout;
    QCheckBox *cb_small;
    QCheckBox *cb_medium;
    QCheckBox *cb_large;
    QSpacerItem *horizontalSpacer;
    QSpacerItem *verticalSpacer_Interface;
    QWidget *tab;
    QVBoxLayout *verticalLayout_3;
    QGroupBox *groupBox_6;
    QGridLayout *gridLayout_2;
    QCheckBox *useProxy;
    QCheckBox *useSystemSettings;
    QSpacerItem *verticalSpacer4;
    QGroupBox *groupBox_8;
    QGridLayout *gridLayout_5;
    QLineEdit *no_proxy;
    QLineEdit *http_proxy;
    QLabel *label_3;
    QLabel *info_2;
    QLabel *label_5;
    QLineEdit *https_proxy;
    QLabel *label_4;
    QLabel *info_4;
    QSpacerItem *verticalSpacer_Proxy;
    QDialogButtonBox *buttonBox;

    void setupUi(QDialog *PreferencesDialog)
    {
        if (PreferencesDialog->objectName().isEmpty())
            PreferencesDialog->setObjectName(QString::fromUtf8("PreferencesDialog"));
        PreferencesDialog->resize(751, 537);
        QSizePolicy sizePolicy(QSizePolicy::Preferred, QSizePolicy::MinimumExpanding);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(PreferencesDialog->sizePolicy().hasHeightForWidth());
        PreferencesDialog->setSizePolicy(sizePolicy);
        verticalLayout = new QVBoxLayout(PreferencesDialog);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        tabWidget = new QTabWidget(PreferencesDialog);
        tabWidget->setObjectName(QString::fromUtf8("tabWidget"));
        QSizePolicy sizePolicy1(QSizePolicy::Expanding, QSizePolicy::MinimumExpanding);
        sizePolicy1.setHorizontalStretch(0);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(tabWidget->sizePolicy().hasHeightForWidth());
        tabWidget->setSizePolicy(sizePolicy1);
        tab_4 = new QWidget();
        tab_4->setObjectName(QString::fromUtf8("tab_4"));
        verticalLayout_5 = new QVBoxLayout(tab_4);
        verticalLayout_5->setObjectName(QString::fromUtf8("verticalLayout_5"));
        groupBox_2 = new QGroupBox(tab_4);
        groupBox_2->setObjectName(QString::fromUtf8("groupBox_2"));
        groupBox_2->setFlat(false);
        groupBox_2->setCheckable(false);
        gridLayout_3 = new QGridLayout(groupBox_2);
        gridLayout_3->setObjectName(QString::fromUtf8("gridLayout_3"));
        gridLayout_3->setHorizontalSpacing(-1);
        gridLayout_3->setContentsMargins(-1, -1, -1, 12);
        rcloneBrowse = new QToolButton(groupBox_2);
        rcloneBrowse->setObjectName(QString::fromUtf8("rcloneBrowse"));

        gridLayout_3->addWidget(rcloneBrowse, 0, 2, 1, 1);

        label = new QLabel(groupBox_2);
        label->setObjectName(QString::fromUtf8("label"));

        gridLayout_3->addWidget(label, 4, 0, 1, 1);

        label_12 = new QLabel(groupBox_2);
        label_12->setObjectName(QString::fromUtf8("label_12"));

        gridLayout_3->addWidget(label_12, 14, 0, 1, 1);

        defaultUploadDirBrowse = new QToolButton(groupBox_2);
        defaultUploadDirBrowse->setObjectName(QString::fromUtf8("defaultUploadDirBrowse"));

        gridLayout_3->addWidget(defaultUploadDirBrowse, 11, 2, 1, 1);

        rclone = new QLineEdit(groupBox_2);
        rclone->setObjectName(QString::fromUtf8("rclone"));

        gridLayout_3->addWidget(rclone, 0, 1, 1, 1);

        mountLabel = new QLabel(groupBox_2);
        mountLabel->setObjectName(QString::fromUtf8("mountLabel"));

        gridLayout_3->addWidget(mountLabel, 7, 0, 1, 1);

        defaultDownloadOptions = new QLineEdit(groupBox_2);
        defaultDownloadOptions->setObjectName(QString::fromUtf8("defaultDownloadOptions"));

        gridLayout_3->addWidget(defaultDownloadOptions, 12, 1, 1, 1);

        defaultDownloadDir = new QLineEdit(groupBox_2);
        defaultDownloadDir->setObjectName(QString::fromUtf8("defaultDownloadDir"));

        gridLayout_3->addWidget(defaultDownloadDir, 9, 1, 1, 1);

        label_1 = new QLabel(groupBox_2);
        label_1->setObjectName(QString::fromUtf8("label_1"));

        gridLayout_3->addWidget(label_1, 0, 0, 1, 1);

        rcloneConfBrowse = new QToolButton(groupBox_2);
        rcloneConfBrowse->setObjectName(QString::fromUtf8("rcloneConfBrowse"));

        gridLayout_3->addWidget(rcloneConfBrowse, 4, 2, 1, 1);

        rcloneConf = new QLineEdit(groupBox_2);
        rcloneConf->setObjectName(QString::fromUtf8("rcloneConf"));

        gridLayout_3->addWidget(rcloneConf, 4, 1, 1, 1);

        label_11 = new QLabel(groupBox_2);
        label_11->setObjectName(QString::fromUtf8("label_11"));

        gridLayout_3->addWidget(label_11, 13, 0, 1, 1);

        label_2 = new QLabel(groupBox_2);
        label_2->setObjectName(QString::fromUtf8("label_2"));

        gridLayout_3->addWidget(label_2, 6, 0, 1, 1);

        mount = new QLineEdit(groupBox_2);
        mount->setObjectName(QString::fromUtf8("mount"));

        gridLayout_3->addWidget(mount, 7, 1, 1, 1);

        defaultUploadOptions = new QLineEdit(groupBox_2);
        defaultUploadOptions->setObjectName(QString::fromUtf8("defaultUploadOptions"));

        gridLayout_3->addWidget(defaultUploadOptions, 13, 1, 1, 1);

        defaultUploadDir = new QLineEdit(groupBox_2);
        defaultUploadDir->setObjectName(QString::fromUtf8("defaultUploadDir"));

        gridLayout_3->addWidget(defaultUploadDir, 11, 1, 1, 1);

        label_d = new QLabel(groupBox_2);
        label_d->setObjectName(QString::fromUtf8("label_d"));

        gridLayout_3->addWidget(label_d, 9, 0, 1, 1);

        label_10 = new QLabel(groupBox_2);
        label_10->setObjectName(QString::fromUtf8("label_10"));

        gridLayout_3->addWidget(label_10, 12, 0, 1, 1);

        defaultDownloadDirBrowse = new QToolButton(groupBox_2);
        defaultDownloadDirBrowse->setObjectName(QString::fromUtf8("defaultDownloadDirBrowse"));

        gridLayout_3->addWidget(defaultDownloadDirBrowse, 9, 2, 1, 1);

        defaultRcloneOptions = new QLineEdit(groupBox_2);
        defaultRcloneOptions->setObjectName(QString::fromUtf8("defaultRcloneOptions"));

        gridLayout_3->addWidget(defaultRcloneOptions, 14, 1, 1, 1);

        label_u = new QLabel(groupBox_2);
        label_u->setObjectName(QString::fromUtf8("label_u"));

        gridLayout_3->addWidget(label_u, 11, 0, 1, 1);

        stream = new QLineEdit(groupBox_2);
        stream->setObjectName(QString::fromUtf8("stream"));

        gridLayout_3->addWidget(stream, 6, 1, 1, 1);

        label_u->raise();
        label_d->raise();
        label_11->raise();
        label_12->raise();
        label_2->raise();
        mountLabel->raise();
        label_10->raise();
        label->raise();
        label_1->raise();
        defaultUploadOptions->raise();
        defaultRcloneOptions->raise();
        defaultDownloadOptions->raise();
        defaultUploadDir->raise();
        defaultDownloadDirBrowse->raise();
        defaultUploadDirBrowse->raise();
        mount->raise();
        stream->raise();
        rcloneConf->raise();
        rclone->raise();
        rcloneBrowse->raise();
        rcloneConfBrowse->raise();
        defaultDownloadDir->raise();

        verticalLayout_5->addWidget(groupBox_2);

        verticalSpacer1 = new QSpacerItem(0, 10, QSizePolicy::Minimum, QSizePolicy::Fixed);

        verticalLayout_5->addItem(verticalSpacer1);

        groupBox_4 = new QGroupBox(tab_4);
        groupBox_4->setObjectName(QString::fromUtf8("groupBox_4"));
        QSizePolicy sizePolicy2(QSizePolicy::Preferred, QSizePolicy::Fixed);
        sizePolicy2.setHorizontalStretch(0);
        sizePolicy2.setVerticalStretch(0);
        sizePolicy2.setHeightForWidth(groupBox_4->sizePolicy().hasHeightForWidth());
        groupBox_4->setSizePolicy(sizePolicy2);
        groupBox_4->setFlat(false);
        verticalLayout_4 = new QVBoxLayout(groupBox_4);
        verticalLayout_4->setObjectName(QString::fromUtf8("verticalLayout_4"));
        verticalLayout_4->setContentsMargins(12, 12, -1, -1);
        checkRcloneBrowserUpdates = new QCheckBox(groupBox_4);
        checkRcloneBrowserUpdates->setObjectName(QString::fromUtf8("checkRcloneBrowserUpdates"));

        verticalLayout_4->addWidget(checkRcloneBrowserUpdates);

        checkRcloneUpdates = new QCheckBox(groupBox_4);
        checkRcloneUpdates->setObjectName(QString::fromUtf8("checkRcloneUpdates"));

        verticalLayout_4->addWidget(checkRcloneUpdates);


        verticalLayout_5->addWidget(groupBox_4);

        verticalSpacer_General = new QSpacerItem(20, 0, QSizePolicy::Minimum, QSizePolicy::Expanding);

        verticalLayout_5->addItem(verticalSpacer_General);

        tabWidget->addTab(tab_4, QString());
        tab_2 = new QWidget();
        tab_2->setObjectName(QString::fromUtf8("tab_2"));
        verticalLayout_2 = new QVBoxLayout(tab_2);
        verticalLayout_2->setObjectName(QString::fromUtf8("verticalLayout_2"));
        groupBox_3 = new QGroupBox(tab_2);
        groupBox_3->setObjectName(QString::fromUtf8("groupBox_3"));
        gridLayout_4 = new QGridLayout(groupBox_3);
        gridLayout_4->setObjectName(QString::fromUtf8("gridLayout_4"));
        alwaysShowInTray = new QCheckBox(groupBox_3);
        alwaysShowInTray->setObjectName(QString::fromUtf8("alwaysShowInTray"));

        gridLayout_4->addWidget(alwaysShowInTray, 0, 0, 1, 1);

        closeToTray = new QCheckBox(groupBox_3);
        closeToTray->setObjectName(QString::fromUtf8("closeToTray"));

        gridLayout_4->addWidget(closeToTray, 1, 0, 1, 1);

        notifyFinishedTransfers = new QCheckBox(groupBox_3);
        notifyFinishedTransfers->setObjectName(QString::fromUtf8("notifyFinishedTransfers"));

        gridLayout_4->addWidget(notifyFinishedTransfers, 2, 0, 1, 1);


        verticalLayout_2->addWidget(groupBox_3);

        verticalSpacer2 = new QSpacerItem(0, 10, QSizePolicy::Minimum, QSizePolicy::Fixed);

        verticalLayout_2->addItem(verticalSpacer2);

        groupBox = new QGroupBox(tab_2);
        groupBox->setObjectName(QString::fromUtf8("groupBox"));
        gridLayout = new QGridLayout(groupBox);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        showFileIcons = new QCheckBox(groupBox);
        showFileIcons->setObjectName(QString::fromUtf8("showFileIcons"));
        QSizePolicy sizePolicy3(QSizePolicy::Fixed, QSizePolicy::Fixed);
        sizePolicy3.setHorizontalStretch(0);
        sizePolicy3.setVerticalStretch(0);
        sizePolicy3.setHeightForWidth(showFileIcons->sizePolicy().hasHeightForWidth());
        showFileIcons->setSizePolicy(sizePolicy3);

        gridLayout->addWidget(showFileIcons, 1, 0, 1, 2);

        rowColors = new QCheckBox(groupBox);
        rowColors->setObjectName(QString::fromUtf8("rowColors"));

        gridLayout->addWidget(rowColors, 3, 0, 1, 2);

        showHidden = new QCheckBox(groupBox);
        showHidden->setObjectName(QString::fromUtf8("showHidden"));

        gridLayout->addWidget(showHidden, 4, 0, 1, 1);

        info = new QLabel(groupBox);
        info->setObjectName(QString::fromUtf8("info"));

        gridLayout->addWidget(info, 5, 0, 1, 3);

        darkMode_info = new QLabel(groupBox);
        darkMode_info->setObjectName(QString::fromUtf8("darkMode_info"));

        gridLayout->addWidget(darkMode_info, 7, 0, 1, 3);

        showFolderIcons = new QCheckBox(groupBox);
        showFolderIcons->setObjectName(QString::fromUtf8("showFolderIcons"));
        sizePolicy3.setHeightForWidth(showFolderIcons->sizePolicy().hasHeightForWidth());
        showFolderIcons->setSizePolicy(sizePolicy3);

        gridLayout->addWidget(showFolderIcons, 0, 0, 1, 2);

        darkMode = new QCheckBox(groupBox);
        darkMode->setObjectName(QString::fromUtf8("darkMode"));

        gridLayout->addWidget(darkMode, 6, 0, 1, 1);


        verticalLayout_2->addWidget(groupBox);

        verticalSpacer3 = new QSpacerItem(0, 10, QSizePolicy::Minimum, QSizePolicy::Fixed);

        verticalLayout_2->addItem(verticalSpacer3);

        groupBox_5 = new QGroupBox(tab_2);
        groupBox_5->setObjectName(QString::fromUtf8("groupBox_5"));
        groupBox_5->setEnabled(true);
        sizePolicy2.setHeightForWidth(groupBox_5->sizePolicy().hasHeightForWidth());
        groupBox_5->setSizePolicy(sizePolicy2);
        horizontalLayout = new QHBoxLayout(groupBox_5);
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        cb_small = new QCheckBox(groupBox_5);
        cb_small->setObjectName(QString::fromUtf8("cb_small"));
        cb_small->setAutoExclusive(true);
        cb_small->setTristate(false);

        horizontalLayout->addWidget(cb_small);

        cb_medium = new QCheckBox(groupBox_5);
        cb_medium->setObjectName(QString::fromUtf8("cb_medium"));
        cb_medium->setChecked(true);
        cb_medium->setAutoExclusive(true);

        horizontalLayout->addWidget(cb_medium);

        cb_large = new QCheckBox(groupBox_5);
        cb_large->setObjectName(QString::fromUtf8("cb_large"));
        cb_large->setAutoExclusive(true);

        horizontalLayout->addWidget(cb_large);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout->addItem(horizontalSpacer);


        verticalLayout_2->addWidget(groupBox_5);

        verticalSpacer_Interface = new QSpacerItem(20, 0, QSizePolicy::Minimum, QSizePolicy::Expanding);

        verticalLayout_2->addItem(verticalSpacer_Interface);

        tabWidget->addTab(tab_2, QString());
        tab = new QWidget();
        tab->setObjectName(QString::fromUtf8("tab"));
        verticalLayout_3 = new QVBoxLayout(tab);
        verticalLayout_3->setObjectName(QString::fromUtf8("verticalLayout_3"));
        groupBox_6 = new QGroupBox(tab);
        groupBox_6->setObjectName(QString::fromUtf8("groupBox_6"));
        gridLayout_2 = new QGridLayout(groupBox_6);
        gridLayout_2->setObjectName(QString::fromUtf8("gridLayout_2"));
        useProxy = new QCheckBox(groupBox_6);
        useProxy->setObjectName(QString::fromUtf8("useProxy"));
        useProxy->setAutoExclusive(true);

        gridLayout_2->addWidget(useProxy, 2, 0, 1, 1);

        useSystemSettings = new QCheckBox(groupBox_6);
        useSystemSettings->setObjectName(QString::fromUtf8("useSystemSettings"));
        sizePolicy3.setHeightForWidth(useSystemSettings->sizePolicy().hasHeightForWidth());
        useSystemSettings->setSizePolicy(sizePolicy3);
        useSystemSettings->setChecked(true);
        useSystemSettings->setAutoExclusive(true);

        gridLayout_2->addWidget(useSystemSettings, 0, 0, 1, 2);


        verticalLayout_3->addWidget(groupBox_6);

        verticalSpacer4 = new QSpacerItem(0, 10, QSizePolicy::Minimum, QSizePolicy::Fixed);

        verticalLayout_3->addItem(verticalSpacer4);

        groupBox_8 = new QGroupBox(tab);
        groupBox_8->setObjectName(QString::fromUtf8("groupBox_8"));
        gridLayout_5 = new QGridLayout(groupBox_8);
        gridLayout_5->setObjectName(QString::fromUtf8("gridLayout_5"));
        no_proxy = new QLineEdit(groupBox_8);
        no_proxy->setObjectName(QString::fromUtf8("no_proxy"));

        gridLayout_5->addWidget(no_proxy, 2, 1, 1, 1);

        http_proxy = new QLineEdit(groupBox_8);
        http_proxy->setObjectName(QString::fromUtf8("http_proxy"));

        gridLayout_5->addWidget(http_proxy, 0, 1, 1, 1);

        label_3 = new QLabel(groupBox_8);
        label_3->setObjectName(QString::fromUtf8("label_3"));

        gridLayout_5->addWidget(label_3, 0, 0, 1, 1);

        info_2 = new QLabel(groupBox_8);
        info_2->setObjectName(QString::fromUtf8("info_2"));

        gridLayout_5->addWidget(info_2, 3, 1, 1, 1);

        label_5 = new QLabel(groupBox_8);
        label_5->setObjectName(QString::fromUtf8("label_5"));

        gridLayout_5->addWidget(label_5, 2, 0, 1, 1);

        https_proxy = new QLineEdit(groupBox_8);
        https_proxy->setObjectName(QString::fromUtf8("https_proxy"));

        gridLayout_5->addWidget(https_proxy, 1, 1, 1, 1);

        label_4 = new QLabel(groupBox_8);
        label_4->setObjectName(QString::fromUtf8("label_4"));

        gridLayout_5->addWidget(label_4, 1, 0, 1, 1);


        verticalLayout_3->addWidget(groupBox_8);

        info_4 = new QLabel(tab);
        info_4->setObjectName(QString::fromUtf8("info_4"));

        verticalLayout_3->addWidget(info_4);

        verticalSpacer_Proxy = new QSpacerItem(20, 0, QSizePolicy::Minimum, QSizePolicy::Expanding);

        verticalLayout_3->addItem(verticalSpacer_Proxy);

        tabWidget->addTab(tab, QString());

        verticalLayout->addWidget(tabWidget);

        buttonBox = new QDialogButtonBox(PreferencesDialog);
        buttonBox->setObjectName(QString::fromUtf8("buttonBox"));
        buttonBox->setOrientation(Qt::Horizontal);
        buttonBox->setStandardButtons(QDialogButtonBox::Cancel|QDialogButtonBox::Ok);

        verticalLayout->addWidget(buttonBox);

#if QT_CONFIG(shortcut)
        label->setBuddy(rcloneConf);
        label_12->setBuddy(defaultRcloneOptions);
        mountLabel->setBuddy(mount);
        label_1->setBuddy(rclone);
        label_11->setBuddy(defaultUploadOptions);
        label_2->setBuddy(stream);
        label_d->setBuddy(defaultDownloadDir);
        label_10->setBuddy(defaultDownloadOptions);
        label_u->setBuddy(defaultUploadDir);
        label_3->setBuddy(http_proxy);
        label_5->setBuddy(no_proxy);
        label_4->setBuddy(https_proxy);
#endif // QT_CONFIG(shortcut)
        QWidget::setTabOrder(rclone, rcloneBrowse);
        QWidget::setTabOrder(rcloneBrowse, rcloneConf);
        QWidget::setTabOrder(rcloneConf, rcloneConfBrowse);
        QWidget::setTabOrder(rcloneConfBrowse, stream);
        QWidget::setTabOrder(stream, mount);
        QWidget::setTabOrder(mount, defaultDownloadDir);
        QWidget::setTabOrder(defaultDownloadDir, defaultDownloadDirBrowse);
        QWidget::setTabOrder(defaultDownloadDirBrowse, defaultUploadDir);
        QWidget::setTabOrder(defaultUploadDir, defaultUploadDirBrowse);
        QWidget::setTabOrder(defaultUploadDirBrowse, defaultDownloadOptions);
        QWidget::setTabOrder(defaultDownloadOptions, defaultUploadOptions);
        QWidget::setTabOrder(defaultUploadOptions, defaultRcloneOptions);
        QWidget::setTabOrder(defaultRcloneOptions, checkRcloneBrowserUpdates);
        QWidget::setTabOrder(checkRcloneBrowserUpdates, checkRcloneUpdates);
        QWidget::setTabOrder(checkRcloneUpdates, tabWidget);
        QWidget::setTabOrder(tabWidget, alwaysShowInTray);
        QWidget::setTabOrder(alwaysShowInTray, closeToTray);
        QWidget::setTabOrder(closeToTray, notifyFinishedTransfers);
        QWidget::setTabOrder(notifyFinishedTransfers, showFolderIcons);
        QWidget::setTabOrder(showFolderIcons, showFileIcons);
        QWidget::setTabOrder(showFileIcons, rowColors);
        QWidget::setTabOrder(rowColors, showHidden);
        QWidget::setTabOrder(showHidden, darkMode);
        QWidget::setTabOrder(darkMode, cb_small);
        QWidget::setTabOrder(cb_small, cb_medium);
        QWidget::setTabOrder(cb_medium, cb_large);
        QWidget::setTabOrder(cb_large, useSystemSettings);
        QWidget::setTabOrder(useSystemSettings, useProxy);
        QWidget::setTabOrder(useProxy, http_proxy);
        QWidget::setTabOrder(http_proxy, https_proxy);
        QWidget::setTabOrder(https_proxy, no_proxy);

        retranslateUi(PreferencesDialog);
        QObject::connect(buttonBox, SIGNAL(accepted()), PreferencesDialog, SLOT(accept()));
        QObject::connect(buttonBox, SIGNAL(rejected()), PreferencesDialog, SLOT(reject()));

        tabWidget->setCurrentIndex(0);


        QMetaObject::connectSlotsByName(PreferencesDialog);
    } // setupUi

    void retranslateUi(QDialog *PreferencesDialog)
    {
        PreferencesDialog->setWindowTitle(QCoreApplication::translate("PreferencesDialog", "Preferences", nullptr));
        groupBox_2->setTitle(QCoreApplication::translate("PreferencesDialog", "Settings", nullptr));
        rcloneBrowse->setText(QCoreApplication::translate("PreferencesDialog", "...", nullptr));
        label->setText(QCoreApplication::translate("PreferencesDialog", "rclone.conf location:", nullptr));
        label_12->setText(QCoreApplication::translate("PreferencesDialog", "Default rclone options:", nullptr));
        defaultUploadDirBrowse->setText(QCoreApplication::translate("PreferencesDialog", "...", nullptr));
#if QT_CONFIG(tooltip)
        rclone->setToolTip(QCoreApplication::translate("PreferencesDialog", "<html><head/><body><p>rclone executable file location</p></body></html>", nullptr));
#endif // QT_CONFIG(tooltip)
        mountLabel->setText(QCoreApplication::translate("PreferencesDialog", "Mount options:", nullptr));
#if QT_CONFIG(tooltip)
        defaultDownloadOptions->setToolTip(QCoreApplication::translate("PreferencesDialog", "<html><head/><body><p>extra rclone options used for downloads</p></body></html>", nullptr));
#endif // QT_CONFIG(tooltip)
#if QT_CONFIG(tooltip)
        defaultDownloadDir->setToolTip(QCoreApplication::translate("PreferencesDialog", "<html><head/><body><p>default download folder used for transfers</p></body></html>", nullptr));
#endif // QT_CONFIG(tooltip)
        label_1->setText(QCoreApplication::translate("PreferencesDialog", "rclone location:", nullptr));
        rcloneConfBrowse->setText(QCoreApplication::translate("PreferencesDialog", "...", nullptr));
#if QT_CONFIG(tooltip)
        rcloneConf->setToolTip(QCoreApplication::translate("PreferencesDialog", "<html><head/><body><p>rclone configuration file locaction. if empty default location defined by rclone is used</p></body></html>", nullptr));
#endif // QT_CONFIG(tooltip)
        label_11->setText(QCoreApplication::translate("PreferencesDialog", "Default upload options:", nullptr));
        label_2->setText(QCoreApplication::translate("PreferencesDialog", "Stream command:", nullptr));
#if QT_CONFIG(tooltip)
        mount->setToolTip(QCoreApplication::translate("PreferencesDialog", "<html><head/><body><p>options used by rclone for remotes mounting</p></body></html>", nullptr));
#endif // QT_CONFIG(tooltip)
#if QT_CONFIG(tooltip)
        defaultUploadOptions->setToolTip(QCoreApplication::translate("PreferencesDialog", "<html><head/><body><p>extra rclone options used for uploads</p></body></html>", nullptr));
#endif // QT_CONFIG(tooltip)
#if QT_CONFIG(tooltip)
        defaultUploadDir->setToolTip(QCoreApplication::translate("PreferencesDialog", "<html><head/><body><p>default upload folder used for transfers</p></body></html>", nullptr));
#endif // QT_CONFIG(tooltip)
        label_d->setText(QCoreApplication::translate("PreferencesDialog", "Default download folder:", nullptr));
        label_10->setText(QCoreApplication::translate("PreferencesDialog", "Default download options:", nullptr));
        defaultDownloadDirBrowse->setText(QCoreApplication::translate("PreferencesDialog", "...", nullptr));
#if QT_CONFIG(tooltip)
        defaultRcloneOptions->setToolTip(QCoreApplication::translate("PreferencesDialog", "<html><head/><body><p>extra rclone options used for all operations</p></body></html>", nullptr));
#endif // QT_CONFIG(tooltip)
        label_u->setText(QCoreApplication::translate("PreferencesDialog", "Default upload folder:", nullptr));
#if QT_CONFIG(tooltip)
        stream->setToolTip(QCoreApplication::translate("PreferencesDialog", "<html><head/><body><p>location of audio/video player</p></body></html>", nullptr));
#endif // QT_CONFIG(tooltip)
        groupBox_4->setTitle(QCoreApplication::translate("PreferencesDialog", "Updates notifications", nullptr));
#if QT_CONFIG(tooltip)
        checkRcloneBrowserUpdates->setToolTip(QCoreApplication::translate("PreferencesDialog", "<html><head/><body><p>check daily for Rclone Browser availability</p></body></html>", nullptr));
#endif // QT_CONFIG(tooltip)
        checkRcloneBrowserUpdates->setText(QCoreApplication::translate("PreferencesDialog", "Check for Rclone Browser updates", nullptr));
#if QT_CONFIG(tooltip)
        checkRcloneUpdates->setToolTip(QCoreApplication::translate("PreferencesDialog", "<html><head/><body><p>check daily for rclone availability</p></body></html>", nullptr));
#endif // QT_CONFIG(tooltip)
        checkRcloneUpdates->setText(QCoreApplication::translate("PreferencesDialog", "Check for rclone updates", nullptr));
        tabWidget->setTabText(tabWidget->indexOf(tab_4), QCoreApplication::translate("PreferencesDialog", "General", nullptr));
        groupBox_3->setTitle(QCoreApplication::translate("PreferencesDialog", "System Tray", nullptr));
        alwaysShowInTray->setText(QCoreApplication::translate("PreferencesDialog", "Always show in system tray", nullptr));
        closeToTray->setText(QCoreApplication::translate("PreferencesDialog", "Close to system tray", nullptr));
        notifyFinishedTransfers->setText(QCoreApplication::translate("PreferencesDialog", "Notify about finished transfers", nullptr));
        groupBox->setTitle(QCoreApplication::translate("PreferencesDialog", "User Interface", nullptr));
        showFileIcons->setText(QCoreApplication::translate("PreferencesDialog", "Show file icons", nullptr));
        rowColors->setText(QCoreApplication::translate("PreferencesDialog", "Alternating row colours", nullptr));
        showHidden->setText(QCoreApplication::translate("PreferencesDialog", "Show hidden files and folders", nullptr));
        info->setText(QCoreApplication::translate("PreferencesDialog", "Changing above options will require reopening remote tabs.", nullptr));
        darkMode_info->setText(QCoreApplication::translate("PreferencesDialog", "Changing this option will require restarting the app.", nullptr));
        showFolderIcons->setText(QCoreApplication::translate("PreferencesDialog", "Show folder icons", nullptr));
        darkMode->setText(QCoreApplication::translate("PreferencesDialog", "Enable dark mode", nullptr));
        groupBox_5->setTitle(QCoreApplication::translate("PreferencesDialog", "Remotes icons size", nullptr));
        cb_small->setText(QCoreApplication::translate("PreferencesDialog", "Small", nullptr));
        cb_medium->setText(QCoreApplication::translate("PreferencesDialog", "Medium", nullptr));
        cb_large->setText(QCoreApplication::translate("PreferencesDialog", "Large", nullptr));
        tabWidget->setTabText(tabWidget->indexOf(tab_2), QCoreApplication::translate("PreferencesDialog", "Interface", nullptr));
        groupBox_6->setTitle(QCoreApplication::translate("PreferencesDialog", "Connection settings", nullptr));
#if QT_CONFIG(tooltip)
        useProxy->setToolTip(QCoreApplication::translate("PreferencesDialog", "<html><head/><body><p>rclone will use proxy defined below to access Internet</p></body></html>", nullptr));
#endif // QT_CONFIG(tooltip)
        useProxy->setText(QCoreApplication::translate("PreferencesDialog", "Use manual proxy configuration", nullptr));
#if QT_CONFIG(tooltip)
        useSystemSettings->setToolTip(QCoreApplication::translate("PreferencesDialog", "<html><head/><body><p>rclone will use OS defined internet access</p></body></html>", nullptr));
#endif // QT_CONFIG(tooltip)
        useSystemSettings->setText(QCoreApplication::translate("PreferencesDialog", "Use system settings", nullptr));
        groupBox_8->setTitle(QCoreApplication::translate("PreferencesDialog", "Manual proxy configuration", nullptr));
#if QT_CONFIG(tooltip)
        no_proxy->setToolTip(QCoreApplication::translate("PreferencesDialog", "e.g. localhost,127.0.0.0/8,cs.aliyuncs.com", nullptr));
#endif // QT_CONFIG(tooltip)
#if QT_CONFIG(tooltip)
        http_proxy->setToolTip(QCoreApplication::translate("PreferencesDialog", "e.g. http://127.0.0.1:1087", nullptr));
#endif // QT_CONFIG(tooltip)
        label_3->setText(QCoreApplication::translate("PreferencesDialog", "http_proxy:", nullptr));
        info_2->setText(QCoreApplication::translate("PreferencesDialog", "<html><head/><body><p><br/></p></body></html>", nullptr));
        label_5->setText(QCoreApplication::translate("PreferencesDialog", "no_proxy:", nullptr));
#if QT_CONFIG(tooltip)
        https_proxy->setToolTip(QCoreApplication::translate("PreferencesDialog", "e.g. https://127.0.0.1:1087", nullptr));
#endif // QT_CONFIG(tooltip)
        label_4->setText(QCoreApplication::translate("PreferencesDialog", "https_proxy:", nullptr));
        info_4->setText(QCoreApplication::translate("PreferencesDialog", "For proxy settings changes to take effect Rclone Browser has to be restarted.", nullptr));
        tabWidget->setTabText(tabWidget->indexOf(tab), QCoreApplication::translate("PreferencesDialog", "Proxy", nullptr));
    } // retranslateUi

};

namespace Ui {
    class PreferencesDialog: public Ui_PreferencesDialog {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_PREFERENCES_DIALOG_H
