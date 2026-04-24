/********************************************************************************
** Form generated from reading UI file 'optionsdialog.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_OPTIONSDIALOG_H
#define UI_OPTIONSDIALOG_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_optionsDialog
{
public:
    QGridLayout *gridLayout_5;
    QTabWidget *tabWidget;
    QWidget *tab;
    QVBoxLayout *verticalLayout_3;
    QGroupBox *groupBox;
    QVBoxLayout *verticalLayout;
    QScrollArea *scrollArea_2;
    QWidget *scrollAreaWidgetContents_2;
    QGridLayout *gridLayout_2;
    QVBoxLayout *optionLayout;
    QVBoxLayout *optionLayout_2;
    QWidget *pathTab;
    QGridLayout *gridLayout;
    QScrollArea *scrollArea;
    QWidget *scrollAreaWidgetContents;
    QGridLayout *gridLayout_7;
    QSpacerItem *verticalSpacer;
    QFrame *scanFileFrame;
    QHBoxLayout *horizontalLayout_3;
    QCheckBox *scanFilesFromFileCheckBox;
    QLineEdit *scanFilesFromFileLineEdit;
    QPushButton *selectSFFButton;
    QFrame *copyFrame;
    QHBoxLayout *horizontalLayout_6;
    QCheckBox *copyDirectoryCheckBox;
    QLineEdit *copyDirectoryLineEdit;
    QPushButton *selectCFButton;
    QFrame *scanReportFrame;
    QHBoxLayout *horizontalLayout_2;
    QCheckBox *scanReportToFileCheckBox;
    QLineEdit *scanReportToFileLineEdit;
    QPushButton *viewButton;
    QPushButton *selectSCRFButton;
    QFrame *moveFrame;
    QHBoxLayout *horizontalLayout_5;
    QCheckBox *moveDirectoryCheckBox;
    QLineEdit *moveDirectoryLineEdit;
    QPushButton *selectMDButton;
    QFrame *databaseFrame;
    QHBoxLayout *horizontalLayout;
    QCheckBox *loadVirusDatabaseCheckBox;
    QLineEdit *loadVirusDatabaseLineEdit;
    QPushButton *selectLVDButton;
    QFrame *tempFileFrame;
    QHBoxLayout *horizontalLayout_4;
    QCheckBox *tempFileCheckBox;
    QLineEdit *tempFilesLineEdit;
    QPushButton *selectTFButton;
    QFrame *followFileLinksFrame;
    QHBoxLayout *horizontalLayout_8;
    QCheckBox *followFileSymlinksCheckBox;
    QSpacerItem *horizontalSpacer_2;
    QComboBox *followFileSymlinksComboBox;
    QFrame *followDirLinksFrame;
    QHBoxLayout *horizontalLayout_7;
    QCheckBox *followDirectorySymlinksCheckBox;
    QSpacerItem *horizontalSpacer;
    QComboBox *followDirectorySymlinksComboBox;
    QLabel *versionLabel;

    void setupUi(QWidget *optionsDialog)
    {
        if (optionsDialog->objectName().isEmpty())
            optionsDialog->setObjectName(QString::fromUtf8("optionsDialog"));
        optionsDialog->resize(937, 690);
        optionsDialog->setWindowOpacity(1.000000000000000);
        gridLayout_5 = new QGridLayout(optionsDialog);
        gridLayout_5->setObjectName(QString::fromUtf8("gridLayout_5"));
        tabWidget = new QTabWidget(optionsDialog);
        tabWidget->setObjectName(QString::fromUtf8("tabWidget"));
        tabWidget->setIconSize(QSize(22, 22));
        tab = new QWidget();
        tab->setObjectName(QString::fromUtf8("tab"));
        verticalLayout_3 = new QVBoxLayout(tab);
        verticalLayout_3->setObjectName(QString::fromUtf8("verticalLayout_3"));
        groupBox = new QGroupBox(tab);
        groupBox->setObjectName(QString::fromUtf8("groupBox"));
        verticalLayout = new QVBoxLayout(groupBox);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        scrollArea_2 = new QScrollArea(groupBox);
        scrollArea_2->setObjectName(QString::fromUtf8("scrollArea_2"));
        scrollArea_2->setWidgetResizable(true);
        scrollAreaWidgetContents_2 = new QWidget();
        scrollAreaWidgetContents_2->setObjectName(QString::fromUtf8("scrollAreaWidgetContents_2"));
        scrollAreaWidgetContents_2->setGeometry(QRect(0, 0, 871, 547));
        gridLayout_2 = new QGridLayout(scrollAreaWidgetContents_2);
        gridLayout_2->setObjectName(QString::fromUtf8("gridLayout_2"));
        optionLayout = new QVBoxLayout();
        optionLayout->setSpacing(6);
        optionLayout->setObjectName(QString::fromUtf8("optionLayout"));
        optionLayout->setContentsMargins(-1, 2, -1, 2);

        gridLayout_2->addLayout(optionLayout, 0, 0, 1, 1);

        optionLayout_2 = new QVBoxLayout();
        optionLayout_2->setSpacing(6);
        optionLayout_2->setObjectName(QString::fromUtf8("optionLayout_2"));

        gridLayout_2->addLayout(optionLayout_2, 0, 1, 1, 1);

        scrollArea_2->setWidget(scrollAreaWidgetContents_2);

        verticalLayout->addWidget(scrollArea_2);


        verticalLayout_3->addWidget(groupBox);

        QIcon icon(QIcon::fromTheme(QString::fromUtf8("contact-new")));
        tabWidget->addTab(tab, icon, QString());
        pathTab = new QWidget();
        pathTab->setObjectName(QString::fromUtf8("pathTab"));
        gridLayout = new QGridLayout(pathTab);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        scrollArea = new QScrollArea(pathTab);
        scrollArea->setObjectName(QString::fromUtf8("scrollArea"));
        scrollArea->setWidgetResizable(true);
        scrollAreaWidgetContents = new QWidget();
        scrollAreaWidgetContents->setObjectName(QString::fromUtf8("scrollAreaWidgetContents"));
        scrollAreaWidgetContents->setGeometry(QRect(0, 0, 895, 592));
        gridLayout_7 = new QGridLayout(scrollAreaWidgetContents);
        gridLayout_7->setObjectName(QString::fromUtf8("gridLayout_7"));
        verticalSpacer = new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding);

        gridLayout_7->addItem(verticalSpacer, 8, 0, 1, 2);

        scanFileFrame = new QFrame(scrollAreaWidgetContents);
        scanFileFrame->setObjectName(QString::fromUtf8("scanFileFrame"));
        scanFileFrame->setFrameShape(QFrame::NoFrame);
        scanFileFrame->setFrameShadow(QFrame::Raised);
        horizontalLayout_3 = new QHBoxLayout(scanFileFrame);
        horizontalLayout_3->setObjectName(QString::fromUtf8("horizontalLayout_3"));
        horizontalLayout_3->setContentsMargins(-1, 1, -1, 1);
        scanFilesFromFileCheckBox = new QCheckBox(scanFileFrame);
        scanFilesFromFileCheckBox->setObjectName(QString::fromUtf8("scanFilesFromFileCheckBox"));

        horizontalLayout_3->addWidget(scanFilesFromFileCheckBox);

        scanFilesFromFileLineEdit = new QLineEdit(scanFileFrame);
        scanFilesFromFileLineEdit->setObjectName(QString::fromUtf8("scanFilesFromFileLineEdit"));

        horizontalLayout_3->addWidget(scanFilesFromFileLineEdit);

        selectSFFButton = new QPushButton(scanFileFrame);
        selectSFFButton->setObjectName(QString::fromUtf8("selectSFFButton"));

        horizontalLayout_3->addWidget(selectSFFButton);


        gridLayout_7->addWidget(scanFileFrame, 2, 0, 1, 2);

        copyFrame = new QFrame(scrollAreaWidgetContents);
        copyFrame->setObjectName(QString::fromUtf8("copyFrame"));
        copyFrame->setFrameShape(QFrame::NoFrame);
        copyFrame->setFrameShadow(QFrame::Raised);
        horizontalLayout_6 = new QHBoxLayout(copyFrame);
        horizontalLayout_6->setObjectName(QString::fromUtf8("horizontalLayout_6"));
        horizontalLayout_6->setContentsMargins(-1, 1, -1, 1);
        copyDirectoryCheckBox = new QCheckBox(copyFrame);
        copyDirectoryCheckBox->setObjectName(QString::fromUtf8("copyDirectoryCheckBox"));

        horizontalLayout_6->addWidget(copyDirectoryCheckBox);

        copyDirectoryLineEdit = new QLineEdit(copyFrame);
        copyDirectoryLineEdit->setObjectName(QString::fromUtf8("copyDirectoryLineEdit"));
        copyDirectoryLineEdit->setStyleSheet(QString::fromUtf8(""));
        copyDirectoryLineEdit->setReadOnly(true);

        horizontalLayout_6->addWidget(copyDirectoryLineEdit);

        selectCFButton = new QPushButton(copyFrame);
        selectCFButton->setObjectName(QString::fromUtf8("selectCFButton"));
        selectCFButton->setStyleSheet(QString::fromUtf8(""));

        horizontalLayout_6->addWidget(selectCFButton);


        gridLayout_7->addWidget(copyFrame, 5, 0, 1, 2);

        scanReportFrame = new QFrame(scrollAreaWidgetContents);
        scanReportFrame->setObjectName(QString::fromUtf8("scanReportFrame"));
        scanReportFrame->setFrameShape(QFrame::NoFrame);
        scanReportFrame->setFrameShadow(QFrame::Raised);
        horizontalLayout_2 = new QHBoxLayout(scanReportFrame);
        horizontalLayout_2->setObjectName(QString::fromUtf8("horizontalLayout_2"));
        horizontalLayout_2->setContentsMargins(-1, 1, -1, 1);
        scanReportToFileCheckBox = new QCheckBox(scanReportFrame);
        scanReportToFileCheckBox->setObjectName(QString::fromUtf8("scanReportToFileCheckBox"));

        horizontalLayout_2->addWidget(scanReportToFileCheckBox);

        scanReportToFileLineEdit = new QLineEdit(scanReportFrame);
        scanReportToFileLineEdit->setObjectName(QString::fromUtf8("scanReportToFileLineEdit"));
        scanReportToFileLineEdit->setStyleSheet(QString::fromUtf8(""));
        scanReportToFileLineEdit->setReadOnly(true);

        horizontalLayout_2->addWidget(scanReportToFileLineEdit);

        viewButton = new QPushButton(scanReportFrame);
        viewButton->setObjectName(QString::fromUtf8("viewButton"));
        QIcon icon1;
        icon1.addFile(QString::fromUtf8(":/icons/icons/magnifierglass.png"), QSize(), QIcon::Normal, QIcon::Off);
        viewButton->setIcon(icon1);
        viewButton->setIconSize(QSize(22, 22));

        horizontalLayout_2->addWidget(viewButton);

        selectSCRFButton = new QPushButton(scanReportFrame);
        selectSCRFButton->setObjectName(QString::fromUtf8("selectSCRFButton"));
        selectSCRFButton->setStyleSheet(QString::fromUtf8(""));

        horizontalLayout_2->addWidget(selectSCRFButton);


        gridLayout_7->addWidget(scanReportFrame, 1, 0, 1, 2);

        moveFrame = new QFrame(scrollAreaWidgetContents);
        moveFrame->setObjectName(QString::fromUtf8("moveFrame"));
        moveFrame->setFrameShape(QFrame::NoFrame);
        moveFrame->setFrameShadow(QFrame::Raised);
        horizontalLayout_5 = new QHBoxLayout(moveFrame);
        horizontalLayout_5->setObjectName(QString::fromUtf8("horizontalLayout_5"));
        horizontalLayout_5->setContentsMargins(-1, 1, -1, 1);
        moveDirectoryCheckBox = new QCheckBox(moveFrame);
        moveDirectoryCheckBox->setObjectName(QString::fromUtf8("moveDirectoryCheckBox"));

        horizontalLayout_5->addWidget(moveDirectoryCheckBox);

        moveDirectoryLineEdit = new QLineEdit(moveFrame);
        moveDirectoryLineEdit->setObjectName(QString::fromUtf8("moveDirectoryLineEdit"));
        moveDirectoryLineEdit->setStyleSheet(QString::fromUtf8(""));
        moveDirectoryLineEdit->setReadOnly(true);

        horizontalLayout_5->addWidget(moveDirectoryLineEdit);

        selectMDButton = new QPushButton(moveFrame);
        selectMDButton->setObjectName(QString::fromUtf8("selectMDButton"));
        selectMDButton->setStyleSheet(QString::fromUtf8(""));

        horizontalLayout_5->addWidget(selectMDButton);


        gridLayout_7->addWidget(moveFrame, 4, 0, 1, 2);

        databaseFrame = new QFrame(scrollAreaWidgetContents);
        databaseFrame->setObjectName(QString::fromUtf8("databaseFrame"));
        databaseFrame->setFrameShape(QFrame::NoFrame);
        databaseFrame->setFrameShadow(QFrame::Raised);
        horizontalLayout = new QHBoxLayout(databaseFrame);
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        horizontalLayout->setContentsMargins(-1, 1, -1, 1);
        loadVirusDatabaseCheckBox = new QCheckBox(databaseFrame);
        loadVirusDatabaseCheckBox->setObjectName(QString::fromUtf8("loadVirusDatabaseCheckBox"));

        horizontalLayout->addWidget(loadVirusDatabaseCheckBox);

        loadVirusDatabaseLineEdit = new QLineEdit(databaseFrame);
        loadVirusDatabaseLineEdit->setObjectName(QString::fromUtf8("loadVirusDatabaseLineEdit"));
        loadVirusDatabaseLineEdit->setStyleSheet(QString::fromUtf8(""));
        loadVirusDatabaseLineEdit->setReadOnly(true);

        horizontalLayout->addWidget(loadVirusDatabaseLineEdit);

        selectLVDButton = new QPushButton(databaseFrame);
        selectLVDButton->setObjectName(QString::fromUtf8("selectLVDButton"));
        selectLVDButton->setAutoFillBackground(false);
        selectLVDButton->setStyleSheet(QString::fromUtf8(""));

        horizontalLayout->addWidget(selectLVDButton);


        gridLayout_7->addWidget(databaseFrame, 0, 0, 1, 2);

        tempFileFrame = new QFrame(scrollAreaWidgetContents);
        tempFileFrame->setObjectName(QString::fromUtf8("tempFileFrame"));
        tempFileFrame->setFrameShape(QFrame::NoFrame);
        tempFileFrame->setFrameShadow(QFrame::Raised);
        horizontalLayout_4 = new QHBoxLayout(tempFileFrame);
        horizontalLayout_4->setObjectName(QString::fromUtf8("horizontalLayout_4"));
        horizontalLayout_4->setContentsMargins(-1, 1, -1, 1);
        tempFileCheckBox = new QCheckBox(tempFileFrame);
        tempFileCheckBox->setObjectName(QString::fromUtf8("tempFileCheckBox"));

        horizontalLayout_4->addWidget(tempFileCheckBox);

        tempFilesLineEdit = new QLineEdit(tempFileFrame);
        tempFilesLineEdit->setObjectName(QString::fromUtf8("tempFilesLineEdit"));
        tempFilesLineEdit->setStyleSheet(QString::fromUtf8(""));
        tempFilesLineEdit->setReadOnly(true);

        horizontalLayout_4->addWidget(tempFilesLineEdit);

        selectTFButton = new QPushButton(tempFileFrame);
        selectTFButton->setObjectName(QString::fromUtf8("selectTFButton"));
        selectTFButton->setStyleSheet(QString::fromUtf8(""));

        horizontalLayout_4->addWidget(selectTFButton);


        gridLayout_7->addWidget(tempFileFrame, 3, 0, 1, 2);

        followFileLinksFrame = new QFrame(scrollAreaWidgetContents);
        followFileLinksFrame->setObjectName(QString::fromUtf8("followFileLinksFrame"));
        followFileLinksFrame->setFrameShape(QFrame::NoFrame);
        followFileLinksFrame->setFrameShadow(QFrame::Raised);
        horizontalLayout_8 = new QHBoxLayout(followFileLinksFrame);
        horizontalLayout_8->setObjectName(QString::fromUtf8("horizontalLayout_8"));
        horizontalLayout_8->setContentsMargins(-1, 1, -1, 1);
        followFileSymlinksCheckBox = new QCheckBox(followFileLinksFrame);
        followFileSymlinksCheckBox->setObjectName(QString::fromUtf8("followFileSymlinksCheckBox"));

        horizontalLayout_8->addWidget(followFileSymlinksCheckBox);

        horizontalSpacer_2 = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_8->addItem(horizontalSpacer_2);

        followFileSymlinksComboBox = new QComboBox(followFileLinksFrame);
        followFileSymlinksComboBox->addItem(QString());
        followFileSymlinksComboBox->addItem(QString());
        followFileSymlinksComboBox->addItem(QString());
        followFileSymlinksComboBox->setObjectName(QString::fromUtf8("followFileSymlinksComboBox"));

        horizontalLayout_8->addWidget(followFileSymlinksComboBox);


        gridLayout_7->addWidget(followFileLinksFrame, 7, 0, 1, 2);

        followDirLinksFrame = new QFrame(scrollAreaWidgetContents);
        followDirLinksFrame->setObjectName(QString::fromUtf8("followDirLinksFrame"));
        followDirLinksFrame->setFrameShape(QFrame::NoFrame);
        followDirLinksFrame->setFrameShadow(QFrame::Raised);
        horizontalLayout_7 = new QHBoxLayout(followDirLinksFrame);
        horizontalLayout_7->setObjectName(QString::fromUtf8("horizontalLayout_7"));
        horizontalLayout_7->setContentsMargins(-1, 1, -1, 1);
        followDirectorySymlinksCheckBox = new QCheckBox(followDirLinksFrame);
        followDirectorySymlinksCheckBox->setObjectName(QString::fromUtf8("followDirectorySymlinksCheckBox"));

        horizontalLayout_7->addWidget(followDirectorySymlinksCheckBox);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_7->addItem(horizontalSpacer);

        followDirectorySymlinksComboBox = new QComboBox(followDirLinksFrame);
        followDirectorySymlinksComboBox->addItem(QString());
        followDirectorySymlinksComboBox->addItem(QString());
        followDirectorySymlinksComboBox->addItem(QString());
        followDirectorySymlinksComboBox->setObjectName(QString::fromUtf8("followDirectorySymlinksComboBox"));
        QSizePolicy sizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(followDirectorySymlinksComboBox->sizePolicy().hasHeightForWidth());
        followDirectorySymlinksComboBox->setSizePolicy(sizePolicy);

        horizontalLayout_7->addWidget(followDirectorySymlinksComboBox);


        gridLayout_7->addWidget(followDirLinksFrame, 6, 0, 1, 2);

        scrollArea->setWidget(scrollAreaWidgetContents);

        gridLayout->addWidget(scrollArea, 0, 0, 1, 1);

        QIcon icon2;
        icon2.addFile(QString::fromUtf8(":/icons/icons/directories.png"), QSize(), QIcon::Normal, QIcon::Off);
        tabWidget->addTab(pathTab, icon2, QString());

        gridLayout_5->addWidget(tabWidget, 1, 0, 1, 1);

        versionLabel = new QLabel(optionsDialog);
        versionLabel->setObjectName(QString::fromUtf8("versionLabel"));

        gridLayout_5->addWidget(versionLabel, 0, 0, 1, 1);


        retranslateUi(optionsDialog);
        QObject::connect(selectSCRFButton, SIGNAL(clicked()), optionsDialog, SLOT(slot_selectSRTFButtonClicked()));
        QObject::connect(selectSFFButton, SIGNAL(clicked()), optionsDialog, SLOT(slot_selectSFFButtonClicked()));
        QObject::connect(selectTFButton, SIGNAL(clicked()), optionsDialog, SLOT(slot_selectTDButtonClicked()));
        QObject::connect(selectMDButton, SIGNAL(clicked()), optionsDialog, SLOT(slot_selectMDButtonClicked()));
        QObject::connect(selectCFButton, SIGNAL(clicked()), optionsDialog, SLOT(slot_selectCDButtonClicked()));
        QObject::connect(viewButton, SIGNAL(clicked()), optionsDialog, SLOT(slot_logViewerButtonClicked()));
        QObject::connect(selectLVDButton, SIGNAL(clicked()), optionsDialog, SLOT(slot_selectLVDButtonClicked()));
        QObject::connect(loadVirusDatabaseCheckBox, SIGNAL(clicked()), optionsDialog, SLOT(writeDirectories()));
        QObject::connect(scanReportToFileCheckBox, SIGNAL(clicked()), optionsDialog, SLOT(writeDirectories()));
        QObject::connect(scanFilesFromFileCheckBox, SIGNAL(clicked()), optionsDialog, SLOT(writeDirectories()));
        QObject::connect(tempFileCheckBox, SIGNAL(clicked()), optionsDialog, SLOT(writeDirectories()));
        QObject::connect(moveDirectoryCheckBox, SIGNAL(clicked()), optionsDialog, SLOT(writeDirectories()));
        QObject::connect(copyDirectoryCheckBox, SIGNAL(clicked()), optionsDialog, SLOT(writeDirectories()));
        QObject::connect(followDirectorySymlinksCheckBox, SIGNAL(clicked()), optionsDialog, SLOT(writeDirectories()));
        QObject::connect(followFileSymlinksCheckBox, SIGNAL(clicked()), optionsDialog, SLOT(writeDirectories()));
        QObject::connect(followDirectorySymlinksComboBox, SIGNAL(activated(int)), optionsDialog, SLOT(writeDirectories()));
        QObject::connect(followFileSymlinksComboBox, SIGNAL(activated(int)), optionsDialog, SLOT(writeDirectories()));

        tabWidget->setCurrentIndex(0);


        QMetaObject::connectSlotsByName(optionsDialog);
    } // setupUi

    void retranslateUi(QWidget *optionsDialog)
    {
        optionsDialog->setWindowTitle(QCoreApplication::translate("optionsDialog", "Form", nullptr));
        groupBox->setTitle(QCoreApplication::translate("optionsDialog", "Available Options", nullptr));
        tabWidget->setTabText(tabWidget->indexOf(tab), QCoreApplication::translate("optionsDialog", "Options", nullptr));
        scanFilesFromFileCheckBox->setText(QCoreApplication::translate("optionsDialog", "Scan files from file", nullptr));
        selectSFFButton->setText(QCoreApplication::translate("optionsDialog", "...", nullptr));
        copyDirectoryCheckBox->setText(QCoreApplication::translate("optionsDialog", "Copy infected files into DIRECTORY", nullptr));
        selectCFButton->setText(QCoreApplication::translate("optionsDialog", "...", nullptr));
        scanReportToFileCheckBox->setText(QCoreApplication::translate("optionsDialog", "Save scan report to FILE", nullptr));
        viewButton->setText(QString());
        selectSCRFButton->setText(QCoreApplication::translate("optionsDialog", "...", nullptr));
        moveDirectoryCheckBox->setText(QCoreApplication::translate("optionsDialog", "Move infected files into DIRECTORY", nullptr));
        selectMDButton->setText(QCoreApplication::translate("optionsDialog", "...", nullptr));
        loadVirusDatabaseCheckBox->setText(QCoreApplication::translate("optionsDialog", "Use the antivirus database from DIR", nullptr));
        selectLVDButton->setText(QCoreApplication::translate("optionsDialog", "...", nullptr));
        tempFileCheckBox->setText(QCoreApplication::translate("optionsDialog", "Create temporary files in DIRECTORY", nullptr));
        selectTFButton->setText(QCoreApplication::translate("optionsDialog", "...", nullptr));
        followFileSymlinksCheckBox->setText(QCoreApplication::translate("optionsDialog", "Follow file symlinks", nullptr));
        followFileSymlinksComboBox->setItemText(0, QCoreApplication::translate("optionsDialog", "never", nullptr));
        followFileSymlinksComboBox->setItemText(1, QCoreApplication::translate("optionsDialog", "direct", nullptr));
        followFileSymlinksComboBox->setItemText(2, QCoreApplication::translate("optionsDialog", "always", nullptr));

        followDirectorySymlinksCheckBox->setText(QCoreApplication::translate("optionsDialog", "Follow directory symlinks", nullptr));
        followDirectorySymlinksComboBox->setItemText(0, QCoreApplication::translate("optionsDialog", "never", nullptr));
        followDirectorySymlinksComboBox->setItemText(1, QCoreApplication::translate("optionsDialog", "direct", nullptr));
        followDirectorySymlinksComboBox->setItemText(2, QCoreApplication::translate("optionsDialog", "always", nullptr));

        tabWidget->setTabText(tabWidget->indexOf(pathTab), QCoreApplication::translate("optionsDialog", "Tab 1", nullptr));
        versionLabel->setText(QCoreApplication::translate("optionsDialog", "ClamAV Version : ", nullptr));
    } // retranslateUi

};

namespace Ui {
    class optionsDialog: public Ui_optionsDialog {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_OPTIONSDIALOG_H
