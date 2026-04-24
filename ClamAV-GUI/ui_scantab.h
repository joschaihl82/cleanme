/********************************************************************************
** Form generated from reading UI file 'scantab.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_SCANTAB_H
#define UI_SCANTAB_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPlainTextEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QTreeView>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_scanTab
{
public:
    QGridLayout *gridLayout;
    QFrame *mainFrame;
    QGridLayout *gridLayout_2;
    QScrollArea *scrollArea;
    QWidget *scrollAreaWidgetContents;
    QVBoxLayout *verticalLayout;
    QFrame *deviceFrame;
    QVBoxLayout *verticalLayout_3;
    QFrame *pathFrame;
    QGridLayout *gridLayout_5;
    QPushButton *homePathButton;
    QPushButton *basePathButton;
    QLabel *pathLabel;
    QFrame *devicesFrame;
    QVBoxLayout *verticalLayout_2;
    QLabel *deviceLabel;
    QSpacerItem *verticalSpacer;
    QFrame *logStatusFrame;
    QGridLayout *gridLayout_3;
    QPlainTextEdit *logPlainTextEdit;
    QLabel *currentFileLabel;
    QLabel *logHeaderLabel;
    QGridLayout *gridLayout_4;
    QPushButton *stopScanButton;
    QComboBox *virusFoundComboBox;
    QPushButton *startScanButton;
    QSpacerItem *horizontalSpacer_2;
    QCheckBox *recursivCheckBox;
    QLabel *virusFoundLabel;
    QCheckBox *showHiddenDirsCheckBox;
    QTreeView *treeView;

    void setupUi(QWidget *scanTab)
    {
        if (scanTab->objectName().isEmpty())
            scanTab->setObjectName(QString::fromUtf8("scanTab"));
        scanTab->resize(941, 664);
        gridLayout = new QGridLayout(scanTab);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        mainFrame = new QFrame(scanTab);
        mainFrame->setObjectName(QString::fromUtf8("mainFrame"));
        mainFrame->setFrameShape(QFrame::Box);
        mainFrame->setFrameShadow(QFrame::Sunken);
        gridLayout_2 = new QGridLayout(mainFrame);
        gridLayout_2->setObjectName(QString::fromUtf8("gridLayout_2"));
        scrollArea = new QScrollArea(mainFrame);
        scrollArea->setObjectName(QString::fromUtf8("scrollArea"));
        QSizePolicy sizePolicy(QSizePolicy::Minimum, QSizePolicy::Expanding);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(scrollArea->sizePolicy().hasHeightForWidth());
        scrollArea->setSizePolicy(sizePolicy);
        scrollArea->setFrameShape(QFrame::Panel);
        scrollArea->setWidgetResizable(true);
        scrollAreaWidgetContents = new QWidget();
        scrollAreaWidgetContents->setObjectName(QString::fromUtf8("scrollAreaWidgetContents"));
        scrollAreaWidgetContents->setGeometry(QRect(0, 0, 168, 342));
        verticalLayout = new QVBoxLayout(scrollAreaWidgetContents);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        deviceFrame = new QFrame(scrollAreaWidgetContents);
        deviceFrame->setObjectName(QString::fromUtf8("deviceFrame"));
        QSizePolicy sizePolicy1(QSizePolicy::Preferred, QSizePolicy::Preferred);
        sizePolicy1.setHorizontalStretch(0);
        sizePolicy1.setVerticalStretch(20);
        sizePolicy1.setHeightForWidth(deviceFrame->sizePolicy().hasHeightForWidth());
        deviceFrame->setSizePolicy(sizePolicy1);
        deviceFrame->setMinimumSize(QSize(150, 0));
        deviceFrame->setMaximumSize(QSize(150, 16777215));
        deviceFrame->setFrameShape(QFrame::NoFrame);
        deviceFrame->setFrameShadow(QFrame::Sunken);
        verticalLayout_3 = new QVBoxLayout(deviceFrame);
        verticalLayout_3->setObjectName(QString::fromUtf8("verticalLayout_3"));
        pathFrame = new QFrame(deviceFrame);
        pathFrame->setObjectName(QString::fromUtf8("pathFrame"));
        pathFrame->setFrameShape(QFrame::NoFrame);
        pathFrame->setFrameShadow(QFrame::Plain);
        gridLayout_5 = new QGridLayout(pathFrame);
        gridLayout_5->setObjectName(QString::fromUtf8("gridLayout_5"));
        homePathButton = new QPushButton(pathFrame);
        homePathButton->setObjectName(QString::fromUtf8("homePathButton"));
        homePathButton->setLayoutDirection(Qt::LeftToRight);
        homePathButton->setStyleSheet(QString::fromUtf8("text-align:left"));
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/icons/icons/homefolder.png"), QSize(), QIcon::Normal, QIcon::Off);
        homePathButton->setIcon(icon);
        homePathButton->setIconSize(QSize(28, 28));
        homePathButton->setFlat(true);

        gridLayout_5->addWidget(homePathButton, 2, 0, 1, 1);

        basePathButton = new QPushButton(pathFrame);
        basePathButton->setObjectName(QString::fromUtf8("basePathButton"));
        basePathButton->setStyleSheet(QString::fromUtf8("text-align:left"));
        QIcon icon1;
        icon1.addFile(QString::fromUtf8(":/icons/icons/basefolder.png"), QSize(), QIcon::Normal, QIcon::Off);
        basePathButton->setIcon(icon1);
        basePathButton->setIconSize(QSize(28, 28));
        basePathButton->setFlat(true);

        gridLayout_5->addWidget(basePathButton, 1, 0, 1, 1);

        pathLabel = new QLabel(pathFrame);
        pathLabel->setObjectName(QString::fromUtf8("pathLabel"));
        pathLabel->setMaximumSize(QSize(16777215, 30));
        pathLabel->setStyleSheet(QString::fromUtf8(""));
        pathLabel->setFrameShape(QFrame::WinPanel);
        pathLabel->setFrameShadow(QFrame::Raised);

        gridLayout_5->addWidget(pathLabel, 0, 0, 1, 1);


        verticalLayout_3->addWidget(pathFrame);

        devicesFrame = new QFrame(deviceFrame);
        devicesFrame->setObjectName(QString::fromUtf8("devicesFrame"));
        devicesFrame->setFrameShape(QFrame::NoFrame);
        devicesFrame->setFrameShadow(QFrame::Raised);
        verticalLayout_2 = new QVBoxLayout(devicesFrame);
        verticalLayout_2->setObjectName(QString::fromUtf8("verticalLayout_2"));
        deviceLabel = new QLabel(devicesFrame);
        deviceLabel->setObjectName(QString::fromUtf8("deviceLabel"));
        deviceLabel->setMaximumSize(QSize(16777215, 30));
        deviceLabel->setStyleSheet(QString::fromUtf8(""));
        deviceLabel->setFrameShape(QFrame::WinPanel);
        deviceLabel->setFrameShadow(QFrame::Raised);

        verticalLayout_2->addWidget(deviceLabel);


        verticalLayout_3->addWidget(devicesFrame);

        verticalSpacer = new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding);

        verticalLayout_3->addItem(verticalSpacer);


        verticalLayout->addWidget(deviceFrame);

        scrollArea->setWidget(scrollAreaWidgetContents);

        gridLayout_2->addWidget(scrollArea, 1, 0, 2, 1);

        logStatusFrame = new QFrame(mainFrame);
        logStatusFrame->setObjectName(QString::fromUtf8("logStatusFrame"));
        QSizePolicy sizePolicy2(QSizePolicy::Preferred, QSizePolicy::Minimum);
        sizePolicy2.setHorizontalStretch(0);
        sizePolicy2.setVerticalStretch(0);
        sizePolicy2.setHeightForWidth(logStatusFrame->sizePolicy().hasHeightForWidth());
        logStatusFrame->setSizePolicy(sizePolicy2);
        logStatusFrame->setMinimumSize(QSize(0, 100));
        logStatusFrame->setFrameShape(QFrame::StyledPanel);
        logStatusFrame->setFrameShadow(QFrame::Raised);
        gridLayout_3 = new QGridLayout(logStatusFrame);
        gridLayout_3->setObjectName(QString::fromUtf8("gridLayout_3"));
        logPlainTextEdit = new QPlainTextEdit(logStatusFrame);
        logPlainTextEdit->setObjectName(QString::fromUtf8("logPlainTextEdit"));
        QSizePolicy sizePolicy3(QSizePolicy::Expanding, QSizePolicy::Expanding);
        sizePolicy3.setHorizontalStretch(0);
        sizePolicy3.setVerticalStretch(0);
        sizePolicy3.setHeightForWidth(logPlainTextEdit->sizePolicy().hasHeightForWidth());
        logPlainTextEdit->setSizePolicy(sizePolicy3);
        logPlainTextEdit->setStyleSheet(QString::fromUtf8(""));
        logPlainTextEdit->setReadOnly(true);
        logPlainTextEdit->setCenterOnScroll(false);

        gridLayout_3->addWidget(logPlainTextEdit, 1, 0, 1, 3);

        currentFileLabel = new QLabel(logStatusFrame);
        currentFileLabel->setObjectName(QString::fromUtf8("currentFileLabel"));
        QSizePolicy sizePolicy4(QSizePolicy::Preferred, QSizePolicy::Preferred);
        sizePolicy4.setHorizontalStretch(1);
        sizePolicy4.setVerticalStretch(0);
        sizePolicy4.setHeightForWidth(currentFileLabel->sizePolicy().hasHeightForWidth());
        currentFileLabel->setSizePolicy(sizePolicy4);
        currentFileLabel->setStyleSheet(QString::fromUtf8("padding:5px"));
        currentFileLabel->setFrameShape(QFrame::Panel);
        currentFileLabel->setFrameShadow(QFrame::Sunken);

        gridLayout_3->addWidget(currentFileLabel, 2, 0, 1, 3);

        logHeaderLabel = new QLabel(logStatusFrame);
        logHeaderLabel->setObjectName(QString::fromUtf8("logHeaderLabel"));
        sizePolicy4.setHeightForWidth(logHeaderLabel->sizePolicy().hasHeightForWidth());
        logHeaderLabel->setSizePolicy(sizePolicy4);
        logHeaderLabel->setStyleSheet(QString::fromUtf8("font-weight:bold"));

        gridLayout_3->addWidget(logHeaderLabel, 0, 0, 1, 2);


        gridLayout_2->addWidget(logStatusFrame, 3, 0, 1, 4);

        gridLayout_4 = new QGridLayout();
        gridLayout_4->setObjectName(QString::fromUtf8("gridLayout_4"));
        stopScanButton = new QPushButton(mainFrame);
        stopScanButton->setObjectName(QString::fromUtf8("stopScanButton"));
        stopScanButton->setEnabled(false);
        QIcon icon2;
        icon2.addFile(QString::fromUtf8(":/icons/icons/stop.png"), QSize(), QIcon::Normal, QIcon::Off);
        stopScanButton->setIcon(icon2);
        stopScanButton->setIconSize(QSize(24, 24));

        gridLayout_4->addWidget(stopScanButton, 1, 6, 1, 1);

        virusFoundComboBox = new QComboBox(mainFrame);
        QIcon icon3;
        icon3.addFile(QString::fromUtf8(":/icons/icons/includeexclude.png"), QSize(), QIcon::Normal, QIcon::Off);
        virusFoundComboBox->addItem(icon3, QString());
        QIcon icon4;
        icon4.addFile(QString::fromUtf8(":/icons/icons/trash-can.png"), QSize(), QIcon::Normal, QIcon::Off);
        virusFoundComboBox->addItem(icon4, QString());
        QIcon icon5;
        icon5.addFile(QString::fromUtf8(":/icons/icons/edit-cut.png"), QSize(), QIcon::Normal, QIcon::Off);
        virusFoundComboBox->addItem(icon5, QString());
        QIcon icon6;
        icon6.addFile(QString::fromUtf8(":/icons/icons/edit-copy.png"), QSize(), QIcon::Normal, QIcon::Off);
        virusFoundComboBox->addItem(icon6, QString());
        virusFoundComboBox->setObjectName(QString::fromUtf8("virusFoundComboBox"));

        gridLayout_4->addWidget(virusFoundComboBox, 0, 1, 1, 1);

        startScanButton = new QPushButton(mainFrame);
        startScanButton->setObjectName(QString::fromUtf8("startScanButton"));
        QIcon icon7;
        icon7.addFile(QString::fromUtf8(":/icons/icons/start.png"), QSize(), QIcon::Normal, QIcon::Off);
        startScanButton->setIcon(icon7);
        startScanButton->setIconSize(QSize(24, 24));

        gridLayout_4->addWidget(startScanButton, 1, 5, 1, 1);

        horizontalSpacer_2 = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout_4->addItem(horizontalSpacer_2, 0, 3, 1, 1);

        recursivCheckBox = new QCheckBox(mainFrame);
        recursivCheckBox->setObjectName(QString::fromUtf8("recursivCheckBox"));

        gridLayout_4->addWidget(recursivCheckBox, 1, 1, 1, 1);

        virusFoundLabel = new QLabel(mainFrame);
        virusFoundLabel->setObjectName(QString::fromUtf8("virusFoundLabel"));

        gridLayout_4->addWidget(virusFoundLabel, 0, 0, 1, 1);

        showHiddenDirsCheckBox = new QCheckBox(mainFrame);
        showHiddenDirsCheckBox->setObjectName(QString::fromUtf8("showHiddenDirsCheckBox"));

        gridLayout_4->addWidget(showHiddenDirsCheckBox, 1, 0, 1, 1);


        gridLayout_2->addLayout(gridLayout_4, 1, 1, 1, 1);

        treeView = new QTreeView(mainFrame);
        treeView->setObjectName(QString::fromUtf8("treeView"));
        treeView->setStyleSheet(QString::fromUtf8(""));
        treeView->setFrameShape(QFrame::Panel);
        treeView->header()->setVisible(false);

        gridLayout_2->addWidget(treeView, 2, 1, 1, 3);


        gridLayout->addWidget(mainFrame, 0, 0, 1, 4);


        retranslateUi(scanTab);
        QObject::connect(startScanButton, SIGNAL(clicked()), scanTab, SLOT(slot_scanButtonClicked()));
        QObject::connect(stopScanButton, SIGNAL(clicked()), scanTab, SLOT(slot_abortScan()));
        QObject::connect(recursivCheckBox, SIGNAL(clicked()), scanTab, SLOT(slot_recursivScanCheckBoxClicked()));
        QObject::connect(virusFoundComboBox, SIGNAL(activated(int)), scanTab, SLOT(slot_virusFoundComboBoxChanged()));
        QObject::connect(treeView, SIGNAL(clicked(QModelIndex)), scanTab, SLOT(slot_dirtreeSelectionChanged()));
        QObject::connect(basePathButton, SIGNAL(clicked()), scanTab, SLOT(slot_basePathButtonClicked()));
        QObject::connect(homePathButton, SIGNAL(clicked()), scanTab, SLOT(slot_homePathButtonClicked()));
        QObject::connect(showHiddenDirsCheckBox, SIGNAL(clicked()), scanTab, SLOT(slot_hiddenFoldersCheckBoxClicked()));

        QMetaObject::connectSlotsByName(scanTab);
    } // setupUi

    void retranslateUi(QWidget *scanTab)
    {
        scanTab->setWindowTitle(QCoreApplication::translate("scanTab", "Form", nullptr));
        homePathButton->setText(QCoreApplication::translate("scanTab", "Home", nullptr));
        basePathButton->setText(QCoreApplication::translate("scanTab", "Root", nullptr));
        pathLabel->setText(QCoreApplication::translate("scanTab", "Pathes", nullptr));
        deviceLabel->setText(QCoreApplication::translate("scanTab", "Devices", nullptr));
        currentFileLabel->setText(QCoreApplication::translate("scanTab", "Info: ", nullptr));
        logHeaderLabel->setText(QCoreApplication::translate("scanTab", "Status / Log-Messages", nullptr));
        stopScanButton->setText(QCoreApplication::translate("scanTab", "stop", nullptr));
        virusFoundComboBox->setItemText(0, QCoreApplication::translate("scanTab", "just report", nullptr));
        virusFoundComboBox->setItemText(1, QCoreApplication::translate("scanTab", "remove file (be careful)", nullptr));
        virusFoundComboBox->setItemText(2, QCoreApplication::translate("scanTab", "move file to qurantine folder", nullptr));
        virusFoundComboBox->setItemText(3, QCoreApplication::translate("scanTab", "copy file to quarantine folder", nullptr));

        startScanButton->setText(QCoreApplication::translate("scanTab", "start", nullptr));
        recursivCheckBox->setText(QCoreApplication::translate("scanTab", "scan recursive", nullptr));
        virusFoundLabel->setText(QCoreApplication::translate("scanTab", "When a virus is found", nullptr));
        showHiddenDirsCheckBox->setText(QCoreApplication::translate("scanTab", "show hidden folders", nullptr));
    } // retranslateUi

};

namespace Ui {
    class scanTab: public Ui_scanTab {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_SCANTAB_H
