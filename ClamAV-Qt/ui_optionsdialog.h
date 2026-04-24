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
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_optionsDialog
{
public:
    QGridLayout *gridLayout_5;
    QLabel *versionLabel;
    QFrame *frame;
    QGridLayout *gridLayout_4;
    QGroupBox *groupBox;
    QGridLayout *gridLayout_2;
    QListWidget *availableOptionsList;
    QSpacerItem *verticalSpacer_2;
    QPushButton *removeButton;
    QGroupBox *groupBox_2;
    QGridLayout *gridLayout_3;
    QListWidget *selectedOptionsList;
    QPushButton *addButton;
    QSpacerItem *verticalSpacer;
    QTabWidget *tabWidget;
    QWidget *pathTab;
    QGridLayout *gridLayout;
    QScrollArea *scrollArea;
    QWidget *scrollAreaWidgetContents;
    QGridLayout *gridLayout_7;
    QCheckBox *loadVirusDatabaseCheckBox;
    QLineEdit *loadVirusDatabaseLineEdit;
    QPushButton *selectLVDButton;
    QCheckBox *scanReportToFileCheckBox;
    QLineEdit *scanReportToFileLineEdit;
    QPushButton *viewButton;
    QPushButton *selectSCRFButton;
    QCheckBox *scanFilesFromFileCheckBox;
    QLineEdit *scanFilesFromFileLineEdit;
    QPushButton *selectSFFButton;
    QCheckBox *tempFileCheckBox;
    QLineEdit *tempFilesLineEdit;
    QPushButton *selectTFButton;
    QCheckBox *moveDirectoryCheckBox;
    QLineEdit *moveDirectoryLineEdit;
    QPushButton *selectMDButton;
    QCheckBox *copyDirectoryCheckBox;
    QLineEdit *copyDirectoryLineEdit;
    QPushButton *selectCFButton;
    QCheckBox *followDirectorySymlinksCheckBox;
    QComboBox *followDirectorySymlinksComboBox;
    QCheckBox *followFileSymlinksCheckBox;
    QComboBox *followFileSymlinksComboBox;

    void setupUi(QWidget *optionsDialog)
    {
        if (optionsDialog->objectName().isEmpty())
            optionsDialog->setObjectName(QString::fromUtf8("optionsDialog"));
        optionsDialog->resize(746, 491);
        optionsDialog->setWindowOpacity(1.000000000000000);
        gridLayout_5 = new QGridLayout(optionsDialog);
        gridLayout_5->setObjectName(QString::fromUtf8("gridLayout_5"));
        versionLabel = new QLabel(optionsDialog);
        versionLabel->setObjectName(QString::fromUtf8("versionLabel"));

        gridLayout_5->addWidget(versionLabel, 0, 0, 1, 1);

        frame = new QFrame(optionsDialog);
        frame->setObjectName(QString::fromUtf8("frame"));
        frame->setFrameShape(QFrame::StyledPanel);
        frame->setFrameShadow(QFrame::Raised);
        gridLayout_4 = new QGridLayout(frame);
        gridLayout_4->setObjectName(QString::fromUtf8("gridLayout_4"));
        groupBox = new QGroupBox(frame);
        groupBox->setObjectName(QString::fromUtf8("groupBox"));
        gridLayout_2 = new QGridLayout(groupBox);
        gridLayout_2->setObjectName(QString::fromUtf8("gridLayout_2"));
        availableOptionsList = new QListWidget(groupBox);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        QBrush brush(QColor(255, 255, 255, 255));
        brush.setStyle(Qt::NoBrush);
        QListWidgetItem *__qlistwidgetitem = new QListWidgetItem(availableOptionsList);
        __qlistwidgetitem->setBackground(brush);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        new QListWidgetItem(availableOptionsList);
        availableOptionsList->setObjectName(QString::fromUtf8("availableOptionsList"));
        availableOptionsList->setSortingEnabled(false);

        gridLayout_2->addWidget(availableOptionsList, 0, 0, 1, 1);


        gridLayout_4->addWidget(groupBox, 0, 0, 6, 1);

        verticalSpacer_2 = new QSpacerItem(20, 118, QSizePolicy::Minimum, QSizePolicy::Expanding);

        gridLayout_4->addItem(verticalSpacer_2, 5, 1, 1, 1);

        removeButton = new QPushButton(frame);
        removeButton->setObjectName(QString::fromUtf8("removeButton"));

        gridLayout_4->addWidget(removeButton, 3, 1, 1, 2);

        groupBox_2 = new QGroupBox(frame);
        groupBox_2->setObjectName(QString::fromUtf8("groupBox_2"));
        gridLayout_3 = new QGridLayout(groupBox_2);
        gridLayout_3->setObjectName(QString::fromUtf8("gridLayout_3"));
        selectedOptionsList = new QListWidget(groupBox_2);
        selectedOptionsList->setObjectName(QString::fromUtf8("selectedOptionsList"));
        selectedOptionsList->setSortingEnabled(false);

        gridLayout_3->addWidget(selectedOptionsList, 0, 0, 1, 1);


        gridLayout_4->addWidget(groupBox_2, 0, 3, 6, 1);

        addButton = new QPushButton(frame);
        addButton->setObjectName(QString::fromUtf8("addButton"));

        gridLayout_4->addWidget(addButton, 2, 1, 1, 2);

        verticalSpacer = new QSpacerItem(20, 118, QSizePolicy::Minimum, QSizePolicy::Expanding);

        gridLayout_4->addItem(verticalSpacer, 1, 1, 1, 1);


        gridLayout_5->addWidget(frame, 1, 0, 1, 1);

        tabWidget = new QTabWidget(optionsDialog);
        tabWidget->setObjectName(QString::fromUtf8("tabWidget"));
        tabWidget->setIconSize(QSize(22, 22));
        pathTab = new QWidget();
        pathTab->setObjectName(QString::fromUtf8("pathTab"));
        gridLayout = new QGridLayout(pathTab);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        scrollArea = new QScrollArea(pathTab);
        scrollArea->setObjectName(QString::fromUtf8("scrollArea"));
        scrollArea->setWidgetResizable(true);
        scrollAreaWidgetContents = new QWidget();
        scrollAreaWidgetContents->setObjectName(QString::fromUtf8("scrollAreaWidgetContents"));
        scrollAreaWidgetContents->setGeometry(QRect(0, 0, 690, 270));
        gridLayout_7 = new QGridLayout(scrollAreaWidgetContents);
        gridLayout_7->setObjectName(QString::fromUtf8("gridLayout_7"));
        loadVirusDatabaseCheckBox = new QCheckBox(scrollAreaWidgetContents);
        loadVirusDatabaseCheckBox->setObjectName(QString::fromUtf8("loadVirusDatabaseCheckBox"));

        gridLayout_7->addWidget(loadVirusDatabaseCheckBox, 0, 0, 1, 1);

        loadVirusDatabaseLineEdit = new QLineEdit(scrollAreaWidgetContents);
        loadVirusDatabaseLineEdit->setObjectName(QString::fromUtf8("loadVirusDatabaseLineEdit"));
        loadVirusDatabaseLineEdit->setStyleSheet(QString::fromUtf8("background:white;"));
        loadVirusDatabaseLineEdit->setReadOnly(true);

        gridLayout_7->addWidget(loadVirusDatabaseLineEdit, 0, 1, 1, 2);

        selectLVDButton = new QPushButton(scrollAreaWidgetContents);
        selectLVDButton->setObjectName(QString::fromUtf8("selectLVDButton"));
        selectLVDButton->setAutoFillBackground(false);
        selectLVDButton->setStyleSheet(QString::fromUtf8("background:lightgrey;"));

        gridLayout_7->addWidget(selectLVDButton, 0, 3, 1, 1);

        scanReportToFileCheckBox = new QCheckBox(scrollAreaWidgetContents);
        scanReportToFileCheckBox->setObjectName(QString::fromUtf8("scanReportToFileCheckBox"));

        gridLayout_7->addWidget(scanReportToFileCheckBox, 1, 0, 1, 1);

        scanReportToFileLineEdit = new QLineEdit(scrollAreaWidgetContents);
        scanReportToFileLineEdit->setObjectName(QString::fromUtf8("scanReportToFileLineEdit"));
        scanReportToFileLineEdit->setStyleSheet(QString::fromUtf8("background:white;"));
        scanReportToFileLineEdit->setReadOnly(true);

        gridLayout_7->addWidget(scanReportToFileLineEdit, 1, 1, 1, 1);

        viewButton = new QPushButton(scrollAreaWidgetContents);
        viewButton->setObjectName(QString::fromUtf8("viewButton"));
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/icons/icons/magnifierglass.png"), QSize(), QIcon::Normal, QIcon::Off);
        viewButton->setIcon(icon);
        viewButton->setIconSize(QSize(22, 22));

        gridLayout_7->addWidget(viewButton, 1, 2, 1, 1);

        selectSCRFButton = new QPushButton(scrollAreaWidgetContents);
        selectSCRFButton->setObjectName(QString::fromUtf8("selectSCRFButton"));
        selectSCRFButton->setStyleSheet(QString::fromUtf8("background:lightgrey;"));

        gridLayout_7->addWidget(selectSCRFButton, 1, 3, 1, 1);

        scanFilesFromFileCheckBox = new QCheckBox(scrollAreaWidgetContents);
        scanFilesFromFileCheckBox->setObjectName(QString::fromUtf8("scanFilesFromFileCheckBox"));

        gridLayout_7->addWidget(scanFilesFromFileCheckBox, 2, 0, 1, 1);

        scanFilesFromFileLineEdit = new QLineEdit(scrollAreaWidgetContents);
        scanFilesFromFileLineEdit->setObjectName(QString::fromUtf8("scanFilesFromFileLineEdit"));

        gridLayout_7->addWidget(scanFilesFromFileLineEdit, 2, 1, 1, 2);

        selectSFFButton = new QPushButton(scrollAreaWidgetContents);
        selectSFFButton->setObjectName(QString::fromUtf8("selectSFFButton"));

        gridLayout_7->addWidget(selectSFFButton, 2, 3, 1, 1);

        tempFileCheckBox = new QCheckBox(scrollAreaWidgetContents);
        tempFileCheckBox->setObjectName(QString::fromUtf8("tempFileCheckBox"));

        gridLayout_7->addWidget(tempFileCheckBox, 3, 0, 1, 1);

        tempFilesLineEdit = new QLineEdit(scrollAreaWidgetContents);
        tempFilesLineEdit->setObjectName(QString::fromUtf8("tempFilesLineEdit"));
        tempFilesLineEdit->setStyleSheet(QString::fromUtf8("background:white;"));
        tempFilesLineEdit->setReadOnly(true);

        gridLayout_7->addWidget(tempFilesLineEdit, 3, 1, 1, 2);

        selectTFButton = new QPushButton(scrollAreaWidgetContents);
        selectTFButton->setObjectName(QString::fromUtf8("selectTFButton"));
        selectTFButton->setStyleSheet(QString::fromUtf8("background:lightgrey;"));

        gridLayout_7->addWidget(selectTFButton, 3, 3, 1, 1);

        moveDirectoryCheckBox = new QCheckBox(scrollAreaWidgetContents);
        moveDirectoryCheckBox->setObjectName(QString::fromUtf8("moveDirectoryCheckBox"));

        gridLayout_7->addWidget(moveDirectoryCheckBox, 4, 0, 1, 1);

        moveDirectoryLineEdit = new QLineEdit(scrollAreaWidgetContents);
        moveDirectoryLineEdit->setObjectName(QString::fromUtf8("moveDirectoryLineEdit"));
        moveDirectoryLineEdit->setStyleSheet(QString::fromUtf8("background:white;"));
        moveDirectoryLineEdit->setReadOnly(true);

        gridLayout_7->addWidget(moveDirectoryLineEdit, 4, 1, 1, 2);

        selectMDButton = new QPushButton(scrollAreaWidgetContents);
        selectMDButton->setObjectName(QString::fromUtf8("selectMDButton"));
        selectMDButton->setStyleSheet(QString::fromUtf8("background:lightgrey;"));

        gridLayout_7->addWidget(selectMDButton, 4, 3, 1, 1);

        copyDirectoryCheckBox = new QCheckBox(scrollAreaWidgetContents);
        copyDirectoryCheckBox->setObjectName(QString::fromUtf8("copyDirectoryCheckBox"));

        gridLayout_7->addWidget(copyDirectoryCheckBox, 5, 0, 1, 1);

        copyDirectoryLineEdit = new QLineEdit(scrollAreaWidgetContents);
        copyDirectoryLineEdit->setObjectName(QString::fromUtf8("copyDirectoryLineEdit"));
        copyDirectoryLineEdit->setStyleSheet(QString::fromUtf8("background:white;"));
        copyDirectoryLineEdit->setReadOnly(true);

        gridLayout_7->addWidget(copyDirectoryLineEdit, 5, 1, 1, 2);

        selectCFButton = new QPushButton(scrollAreaWidgetContents);
        selectCFButton->setObjectName(QString::fromUtf8("selectCFButton"));
        selectCFButton->setStyleSheet(QString::fromUtf8("background:lightgrey;"));

        gridLayout_7->addWidget(selectCFButton, 5, 3, 1, 1);

        followDirectorySymlinksCheckBox = new QCheckBox(scrollAreaWidgetContents);
        followDirectorySymlinksCheckBox->setObjectName(QString::fromUtf8("followDirectorySymlinksCheckBox"));

        gridLayout_7->addWidget(followDirectorySymlinksCheckBox, 6, 0, 1, 1);

        followDirectorySymlinksComboBox = new QComboBox(scrollAreaWidgetContents);
        followDirectorySymlinksComboBox->addItem(QString());
        followDirectorySymlinksComboBox->addItem(QString());
        followDirectorySymlinksComboBox->addItem(QString());
        followDirectorySymlinksComboBox->setObjectName(QString::fromUtf8("followDirectorySymlinksComboBox"));

        gridLayout_7->addWidget(followDirectorySymlinksComboBox, 6, 1, 1, 1);

        followFileSymlinksCheckBox = new QCheckBox(scrollAreaWidgetContents);
        followFileSymlinksCheckBox->setObjectName(QString::fromUtf8("followFileSymlinksCheckBox"));

        gridLayout_7->addWidget(followFileSymlinksCheckBox, 7, 0, 1, 1);

        followFileSymlinksComboBox = new QComboBox(scrollAreaWidgetContents);
        followFileSymlinksComboBox->addItem(QString());
        followFileSymlinksComboBox->addItem(QString());
        followFileSymlinksComboBox->addItem(QString());
        followFileSymlinksComboBox->setObjectName(QString::fromUtf8("followFileSymlinksComboBox"));

        gridLayout_7->addWidget(followFileSymlinksComboBox, 7, 1, 1, 1);

        scrollArea->setWidget(scrollAreaWidgetContents);

        gridLayout->addWidget(scrollArea, 0, 0, 1, 1);

        QIcon icon1;
        icon1.addFile(QString::fromUtf8(":/icons/icons/directories.png"), QSize(), QIcon::Normal, QIcon::Off);
        tabWidget->addTab(pathTab, icon1, QString());

        gridLayout_5->addWidget(tabWidget, 2, 0, 1, 1);


        retranslateUi(optionsDialog);
        QObject::connect(addButton, SIGNAL(clicked()), optionsDialog, SLOT(slot_addButtonClicked()));
        QObject::connect(removeButton, SIGNAL(clicked()), optionsDialog, SLOT(slot_removeButtonClicked()));
        QObject::connect(availableOptionsList, SIGNAL(itemDoubleClicked(QListWidgetItem*)), optionsDialog, SLOT(slot_addButtonClicked()));
        QObject::connect(selectedOptionsList, SIGNAL(itemDoubleClicked(QListWidgetItem*)), optionsDialog, SLOT(slot_removeButtonClicked()));
        QObject::connect(selectSCRFButton, SIGNAL(clicked()), optionsDialog, SLOT(slot_selectSRTFButtonClicked()));
        QObject::connect(selectSFFButton, SIGNAL(clicked()), optionsDialog, SLOT(slot_selectSFFButtonClicked()));
        QObject::connect(selectTFButton, SIGNAL(clicked()), optionsDialog, SLOT(slot_selectTDButtonClicked()));
        QObject::connect(selectMDButton, SIGNAL(clicked()), optionsDialog, SLOT(slot_selectMDButtonClicked()));
        QObject::connect(selectCFButton, SIGNAL(clicked()), optionsDialog, SLOT(slot_selectCDButtonClicked()));
        QObject::connect(viewButton, SIGNAL(clicked()), optionsDialog, SLOT(slot_logViewerButtonClicked()));
        QObject::connect(selectLVDButton, SIGNAL(clicked()), optionsDialog, SLOT(slot_selectLVDButtonClicked()));

        tabWidget->setCurrentIndex(0);


        QMetaObject::connectSlotsByName(optionsDialog);
    } // setupUi

    void retranslateUi(QWidget *optionsDialog)
    {
        optionsDialog->setWindowTitle(QCoreApplication::translate("optionsDialog", "Form", nullptr));
        versionLabel->setText(QCoreApplication::translate("optionsDialog", "ClamAV Version : ", nullptr));
        groupBox->setTitle(QCoreApplication::translate("optionsDialog", "Available Options", nullptr));

        const bool __sortingEnabled = availableOptionsList->isSortingEnabled();
        availableOptionsList->setSortingEnabled(false);
        QListWidgetItem *___qlistwidgetitem = availableOptionsList->item(0);
        ___qlistwidgetitem->setText(QCoreApplication::translate("optionsDialog", "--algorithmic-detection=no", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem->setToolTip(QCoreApplication::translate("optionsDialog", "deactivate algorithmic detection", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem1 = availableOptionsList->item(1);
        ___qlistwidgetitem1->setText(QCoreApplication::translate("optionsDialog", "--allmatch=yes", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem1->setToolTip(QCoreApplication::translate("optionsDialog", "Continue scanning within file after finding a match", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem2 = availableOptionsList->item(2);
        ___qlistwidgetitem2->setText(QCoreApplication::translate("optionsDialog", "--archive-verbose", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem2->setToolTip(QCoreApplication::translate("optionsDialog", "Show filenames inside scanned archives", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem3 = availableOptionsList->item(3);
        ___qlistwidgetitem3->setText(QCoreApplication::translate("optionsDialog", "--bell", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem3->setToolTip(QCoreApplication::translate("optionsDialog", "Sound bell on virus detection", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem4 = availableOptionsList->item(4);
        ___qlistwidgetitem4->setText(QCoreApplication::translate("optionsDialog", "--block-encrypted=yes", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem4->setToolTip(QCoreApplication::translate("optionsDialog", "Block encrypted archives", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem5 = availableOptionsList->item(5);
        ___qlistwidgetitem5->setText(QCoreApplication::translate("optionsDialog", "--bytecode-statistics=yes", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem5->setToolTip(QCoreApplication::translate("optionsDialog", "Collect and print bytecode statistics", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem6 = availableOptionsList->item(6);
        ___qlistwidgetitem6->setText(QCoreApplication::translate("optionsDialog", "--bytecode-unsigned=yes", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem6->setToolTip(QCoreApplication::translate("optionsDialog", "Load unsigned bytecode", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem7 = availableOptionsList->item(7);
        ___qlistwidgetitem7->setText(QCoreApplication::translate("optionsDialog", "--bytecode=no", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem7->setToolTip(QCoreApplication::translate("optionsDialog", "Don't load bytecode from the database", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem8 = availableOptionsList->item(8);
        ___qlistwidgetitem8->setText(QCoreApplication::translate("optionsDialog", "--cross-fs=no", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem8->setToolTip(QCoreApplication::translate("optionsDialog", "Do not scan files and directories on other filesystems", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem9 = availableOptionsList->item(9);
        ___qlistwidgetitem9->setText(QCoreApplication::translate("optionsDialog", "--debug", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem9->setToolTip(QCoreApplication::translate("optionsDialog", "Enable libclamav's debug messages", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem10 = availableOptionsList->item(10);
        ___qlistwidgetitem10->setText(QCoreApplication::translate("optionsDialog", "--detect-broken=yes", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem10->setToolTip(QCoreApplication::translate("optionsDialog", "Try to detect broken executable files", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem11 = availableOptionsList->item(11);
        ___qlistwidgetitem11->setText(QCoreApplication::translate("optionsDialog", "--detect-pua=yes", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem11->setToolTip(QCoreApplication::translate("optionsDialog", "Detect Possibly Unwanted Applications", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem12 = availableOptionsList->item(12);
        ___qlistwidgetitem12->setText(QCoreApplication::translate("optionsDialog", "--detect-structured=yes", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem12->setToolTip(QCoreApplication::translate("optionsDialog", "Detect structured data (SSN, Credit Card)", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem13 = availableOptionsList->item(13);
        ___qlistwidgetitem13->setText(QCoreApplication::translate("optionsDialog", "--disable-pe-stats", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem13->setToolTip(QCoreApplication::translate("optionsDialog", "Disable submission of individual PE sections in stats submissions", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem14 = availableOptionsList->item(14);
        ___qlistwidgetitem14->setText(QCoreApplication::translate("optionsDialog", "--dumpcerts", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem14->setToolTip(QCoreApplication::translate("optionsDialog", "Dump authenticode certificate chain in PE files", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem15 = availableOptionsList->item(15);
        ___qlistwidgetitem15->setText(QCoreApplication::translate("optionsDialog", "--enable-stats", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem15->setToolTip(QCoreApplication::translate("optionsDialog", "Enable statistical reporting of malware", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem16 = availableOptionsList->item(16);
        ___qlistwidgetitem16->setText(QCoreApplication::translate("optionsDialog", "--heuristic-scan-precedence=yes", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem16->setToolTip(QCoreApplication::translate("optionsDialog", "Stop scanning as soon as a heuristic match is found", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem17 = availableOptionsList->item(17);
        ___qlistwidgetitem17->setText(QCoreApplication::translate("optionsDialog", "--infected", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem17->setToolTip(QCoreApplication::translate("optionsDialog", "Only print infected files", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem18 = availableOptionsList->item(18);
        ___qlistwidgetitem18->setText(QCoreApplication::translate("optionsDialog", "--leave-temps=yes", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem18->setToolTip(QCoreApplication::translate("optionsDialog", "Do not remove temporary files", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem19 = availableOptionsList->item(19);
        ___qlistwidgetitem19->setText(QCoreApplication::translate("optionsDialog", "--no-summary", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem19->setToolTip(QCoreApplication::translate("optionsDialog", "Disable summary at end of scanning", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem20 = availableOptionsList->item(20);
        ___qlistwidgetitem20->setText(QCoreApplication::translate("optionsDialog", "--nocerts", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem20->setToolTip(QCoreApplication::translate("optionsDialog", "Disable authenticode certificate chain verification in PE files", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem21 = availableOptionsList->item(21);
        ___qlistwidgetitem21->setText(QCoreApplication::translate("optionsDialog", "--official-db-only=yes", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem21->setToolTip(QCoreApplication::translate("optionsDialog", "Only load official signatures", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem22 = availableOptionsList->item(22);
        ___qlistwidgetitem22->setText(QCoreApplication::translate("optionsDialog", "--partition-intersection=yes", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem22->setToolTip(QCoreApplication::translate("optionsDialog", "Detect partition intersections in raw disk images using heuristics.", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem23 = availableOptionsList->item(23);
        ___qlistwidgetitem23->setText(QCoreApplication::translate("optionsDialog", "--phishing-cloak=yes", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem23->setToolTip(QCoreApplication::translate("optionsDialog", "Always block cloaked URLs (phishing module)", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem24 = availableOptionsList->item(24);
        ___qlistwidgetitem24->setText(QCoreApplication::translate("optionsDialog", "--phishing-scan-urls=no", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem24->setToolTip(QCoreApplication::translate("optionsDialog", "deactivate URL-based phishing detection", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem25 = availableOptionsList->item(25);
        ___qlistwidgetitem25->setText(QCoreApplication::translate("optionsDialog", "--phishing-sigs=no", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem25->setToolTip(QCoreApplication::translate("optionsDialog", "Deactivate signature-based phishing detection", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem26 = availableOptionsList->item(26);
        ___qlistwidgetitem26->setText(QCoreApplication::translate("optionsDialog", "--phishing-ssl=yes", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem26->setToolTip(QCoreApplication::translate("optionsDialog", "Always block SSL mismatches in URLs (phishing module)", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem27 = availableOptionsList->item(27);
        ___qlistwidgetitem27->setText(QCoreApplication::translate("optionsDialog", "--quiet", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem27->setToolTip(QCoreApplication::translate("optionsDialog", "Only output error messages", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem28 = availableOptionsList->item(28);
        ___qlistwidgetitem28->setText(QCoreApplication::translate("optionsDialog", "--remove=yes", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem28->setToolTip(QCoreApplication::translate("optionsDialog", "Remove infected files. Be careful!", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem29 = availableOptionsList->item(29);
        ___qlistwidgetitem29->setText(QCoreApplication::translate("optionsDialog", "--scan-archive=no", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem29->setToolTip(QCoreApplication::translate("optionsDialog", "Don't Scan archive files", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem30 = availableOptionsList->item(30);
        ___qlistwidgetitem30->setText(QCoreApplication::translate("optionsDialog", "--scan-elf=no", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem30->setToolTip(QCoreApplication::translate("optionsDialog", "don't scan ELF files", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem31 = availableOptionsList->item(31);
        ___qlistwidgetitem31->setText(QCoreApplication::translate("optionsDialog", "--scan-html=no", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem31->setToolTip(QCoreApplication::translate("optionsDialog", "don't scan HTML files", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem32 = availableOptionsList->item(32);
        ___qlistwidgetitem32->setText(QCoreApplication::translate("optionsDialog", "--scan-mail=no", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem32->setToolTip(QCoreApplication::translate("optionsDialog", "don't scan mail files", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem33 = availableOptionsList->item(33);
        ___qlistwidgetitem33->setText(QCoreApplication::translate("optionsDialog", "--scan-ole2=no", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem33->setToolTip(QCoreApplication::translate("optionsDialog", "don't scan OLE2 containers", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem34 = availableOptionsList->item(34);
        ___qlistwidgetitem34->setText(QCoreApplication::translate("optionsDialog", "--scan-pdf=no", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem34->setToolTip(QCoreApplication::translate("optionsDialog", "don't scan PDF files", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem35 = availableOptionsList->item(35);
        ___qlistwidgetitem35->setText(QCoreApplication::translate("optionsDialog", "--scan-pe=no", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem35->setToolTip(QCoreApplication::translate("optionsDialog", "don't scan PE files", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem36 = availableOptionsList->item(36);
        ___qlistwidgetitem36->setText(QCoreApplication::translate("optionsDialog", "--scan-swf=no", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem36->setToolTip(QCoreApplication::translate("optionsDialog", "don't scan SWF files", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem37 = availableOptionsList->item(37);
        ___qlistwidgetitem37->setText(QCoreApplication::translate("optionsDialog", "--stdout", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem37->setToolTip(QCoreApplication::translate("optionsDialog", "Write to stdout instead of stderr", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem38 = availableOptionsList->item(38);
        ___qlistwidgetitem38->setText(QCoreApplication::translate("optionsDialog", "--suppress-ok-results", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem38->setToolTip(QCoreApplication::translate("optionsDialog", "Skip printing OK files", nullptr));
#endif // QT_CONFIG(tooltip)
        QListWidgetItem *___qlistwidgetitem39 = availableOptionsList->item(39);
        ___qlistwidgetitem39->setText(QCoreApplication::translate("optionsDialog", "--verbose", nullptr));
#if QT_CONFIG(tooltip)
        ___qlistwidgetitem39->setToolTip(QCoreApplication::translate("optionsDialog", "Be verbose", nullptr));
#endif // QT_CONFIG(tooltip)
        availableOptionsList->setSortingEnabled(__sortingEnabled);

        removeButton->setText(QCoreApplication::translate("optionsDialog", "<------", nullptr));
        groupBox_2->setTitle(QCoreApplication::translate("optionsDialog", "Selected Options", nullptr));
        addButton->setText(QCoreApplication::translate("optionsDialog", "----->", nullptr));
        loadVirusDatabaseCheckBox->setText(QCoreApplication::translate("optionsDialog", "Load all supported db files from DIR", nullptr));
        selectLVDButton->setText(QCoreApplication::translate("optionsDialog", "...", nullptr));
        scanReportToFileCheckBox->setText(QCoreApplication::translate("optionsDialog", "Save scan report to FILE", nullptr));
        viewButton->setText(QString());
        selectSCRFButton->setText(QCoreApplication::translate("optionsDialog", "...", nullptr));
        scanFilesFromFileCheckBox->setText(QCoreApplication::translate("optionsDialog", "Scan files from file", nullptr));
        selectSFFButton->setText(QCoreApplication::translate("optionsDialog", "...", nullptr));
        tempFileCheckBox->setText(QCoreApplication::translate("optionsDialog", "Create temporary files in DIRECTORY", nullptr));
        selectTFButton->setText(QCoreApplication::translate("optionsDialog", "...", nullptr));
        moveDirectoryCheckBox->setText(QCoreApplication::translate("optionsDialog", "Move infected files into DIRECTORY", nullptr));
        selectMDButton->setText(QCoreApplication::translate("optionsDialog", "...", nullptr));
        copyDirectoryCheckBox->setText(QCoreApplication::translate("optionsDialog", "Copy infected files into DIRECTORY", nullptr));
        selectCFButton->setText(QCoreApplication::translate("optionsDialog", "...", nullptr));
        followDirectorySymlinksCheckBox->setText(QCoreApplication::translate("optionsDialog", "Follow directory symlinks", nullptr));
        followDirectorySymlinksComboBox->setItemText(0, QCoreApplication::translate("optionsDialog", "never", nullptr));
        followDirectorySymlinksComboBox->setItemText(1, QCoreApplication::translate("optionsDialog", "direct", nullptr));
        followDirectorySymlinksComboBox->setItemText(2, QCoreApplication::translate("optionsDialog", "always", nullptr));

        followFileSymlinksCheckBox->setText(QCoreApplication::translate("optionsDialog", "Follow file symlinks", nullptr));
        followFileSymlinksComboBox->setItemText(0, QCoreApplication::translate("optionsDialog", "never", nullptr));
        followFileSymlinksComboBox->setItemText(1, QCoreApplication::translate("optionsDialog", "direct", nullptr));
        followFileSymlinksComboBox->setItemText(2, QCoreApplication::translate("optionsDialog", "always", nullptr));

        tabWidget->setTabText(tabWidget->indexOf(pathTab), QCoreApplication::translate("optionsDialog", "Tab 1", nullptr));
    } // retranslateUi

};

namespace Ui {
    class optionsDialog: public Ui_optionsDialog {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_OPTIONSDIALOG_H
