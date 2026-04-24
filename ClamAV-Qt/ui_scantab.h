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
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPlainTextEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QTreeView>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_scanTab
{
public:
    QGridLayout *gridLayout;
    QFrame *mainFrame;
    QGridLayout *gridLayout_2;
    QPushButton *startScanButton;
    QFrame *deviceFrame;
    QGridLayout *gridLayout_3;
    QFrame *devicesFrame;
    QGridLayout *gridLayout_4;
    QLabel *deviceLabel;
    QFrame *pathFrame;
    QGridLayout *gridLayout_5;
    QPushButton *homePathButton;
    QLabel *pathLabel;
    QPushButton *basePathButton;
    QSpacerItem *verticalSpacer;
    QHBoxLayout *horizontalLayout;
    QLabel *virusFoundLabel;
    QComboBox *virusFoundComboBox;
    QCheckBox *recursivCheckBox;
    QSpacerItem *horizontalSpacer_2;
    QPushButton *stopScanButton;
    QTreeView *treeView;
    QFrame *logStatusFrame;
    QGridLayout *gridLayout_6;
    QLabel *logHeaderLabel;
    QPlainTextEdit *logPlainTextEdit;
    QLabel *currentFileLabel;

    void setupUi(QWidget *scanTab)
    {
        if (scanTab->objectName().isEmpty())
            scanTab->setObjectName(QString::fromUtf8("scanTab"));
        scanTab->resize(764, 478);
        gridLayout = new QGridLayout(scanTab);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        mainFrame = new QFrame(scanTab);
        mainFrame->setObjectName(QString::fromUtf8("mainFrame"));
        mainFrame->setFrameShape(QFrame::Box);
        mainFrame->setFrameShadow(QFrame::Sunken);
        gridLayout_2 = new QGridLayout(mainFrame);
        gridLayout_2->setObjectName(QString::fromUtf8("gridLayout_2"));
        startScanButton = new QPushButton(mainFrame);
        startScanButton->setObjectName(QString::fromUtf8("startScanButton"));
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/icons/icons/start.png"), QSize(), QIcon::Normal, QIcon::Off);
        startScanButton->setIcon(icon);
        startScanButton->setIconSize(QSize(24, 24));

        gridLayout_2->addWidget(startScanButton, 0, 2, 1, 1);

        deviceFrame = new QFrame(mainFrame);
        deviceFrame->setObjectName(QString::fromUtf8("deviceFrame"));
        deviceFrame->setMinimumSize(QSize(150, 0));
        deviceFrame->setMaximumSize(QSize(150, 16777215));
        deviceFrame->setFrameShape(QFrame::Panel);
        deviceFrame->setFrameShadow(QFrame::Sunken);
        gridLayout_3 = new QGridLayout(deviceFrame);
        gridLayout_3->setObjectName(QString::fromUtf8("gridLayout_3"));
        devicesFrame = new QFrame(deviceFrame);
        devicesFrame->setObjectName(QString::fromUtf8("devicesFrame"));
        devicesFrame->setFrameShape(QFrame::NoFrame);
        devicesFrame->setFrameShadow(QFrame::Raised);
        gridLayout_4 = new QGridLayout(devicesFrame);
        gridLayout_4->setObjectName(QString::fromUtf8("gridLayout_4"));
        deviceLabel = new QLabel(devicesFrame);
        deviceLabel->setObjectName(QString::fromUtf8("deviceLabel"));
        deviceLabel->setMaximumSize(QSize(16777215, 30));
        deviceLabel->setStyleSheet(QString::fromUtf8("background:#c0c0c0;padding:2px;"));

        gridLayout_4->addWidget(deviceLabel, 0, 0, 1, 1);


        gridLayout_3->addWidget(devicesFrame, 1, 0, 1, 1);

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
        QIcon icon1;
        icon1.addFile(QString::fromUtf8(":/icons/icons/homefolder.png"), QSize(), QIcon::Normal, QIcon::Off);
        homePathButton->setIcon(icon1);
        homePathButton->setIconSize(QSize(28, 28));
        homePathButton->setFlat(true);

        gridLayout_5->addWidget(homePathButton, 2, 0, 1, 1);

        pathLabel = new QLabel(pathFrame);
        pathLabel->setObjectName(QString::fromUtf8("pathLabel"));
        pathLabel->setMaximumSize(QSize(16777215, 30));
        pathLabel->setStyleSheet(QString::fromUtf8("background:#c0c0c0;padding:2px;"));

        gridLayout_5->addWidget(pathLabel, 0, 0, 1, 1);

        basePathButton = new QPushButton(pathFrame);
        basePathButton->setObjectName(QString::fromUtf8("basePathButton"));
        basePathButton->setStyleSheet(QString::fromUtf8("text-align:left"));
        QIcon icon2;
        icon2.addFile(QString::fromUtf8(":/icons/icons/basefolder.png"), QSize(), QIcon::Normal, QIcon::Off);
        basePathButton->setIcon(icon2);
        basePathButton->setIconSize(QSize(28, 28));
        basePathButton->setFlat(true);

        gridLayout_5->addWidget(basePathButton, 1, 0, 1, 1);


        gridLayout_3->addWidget(pathFrame, 0, 0, 1, 1);

        verticalSpacer = new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding);

        gridLayout_3->addItem(verticalSpacer, 2, 0, 1, 1);


        gridLayout_2->addWidget(deviceFrame, 0, 0, 2, 1);

        horizontalLayout = new QHBoxLayout();
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        virusFoundLabel = new QLabel(mainFrame);
        virusFoundLabel->setObjectName(QString::fromUtf8("virusFoundLabel"));

        horizontalLayout->addWidget(virusFoundLabel);

        virusFoundComboBox = new QComboBox(mainFrame);
        virusFoundComboBox->addItem(QString());
        virusFoundComboBox->addItem(QString());
        virusFoundComboBox->addItem(QString());
        virusFoundComboBox->addItem(QString());
        virusFoundComboBox->setObjectName(QString::fromUtf8("virusFoundComboBox"));

        horizontalLayout->addWidget(virusFoundComboBox);

        recursivCheckBox = new QCheckBox(mainFrame);
        recursivCheckBox->setObjectName(QString::fromUtf8("recursivCheckBox"));

        horizontalLayout->addWidget(recursivCheckBox);

        horizontalSpacer_2 = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout->addItem(horizontalSpacer_2);


        gridLayout_2->addLayout(horizontalLayout, 0, 1, 1, 1);

        stopScanButton = new QPushButton(mainFrame);
        stopScanButton->setObjectName(QString::fromUtf8("stopScanButton"));
        stopScanButton->setEnabled(false);
        QIcon icon3;
        icon3.addFile(QString::fromUtf8(":/icons/icons/stop.png"), QSize(), QIcon::Normal, QIcon::Off);
        stopScanButton->setIcon(icon3);
        stopScanButton->setIconSize(QSize(24, 24));

        gridLayout_2->addWidget(stopScanButton, 0, 3, 1, 1);

        treeView = new QTreeView(mainFrame);
        treeView->setObjectName(QString::fromUtf8("treeView"));
        treeView->setStyleSheet(QString::fromUtf8(""));
        treeView->setFrameShape(QFrame::Panel);
        treeView->header()->setVisible(false);

        gridLayout_2->addWidget(treeView, 1, 1, 1, 3);

        logStatusFrame = new QFrame(mainFrame);
        logStatusFrame->setObjectName(QString::fromUtf8("logStatusFrame"));
        logStatusFrame->setMinimumSize(QSize(0, 100));
        logStatusFrame->setFrameShape(QFrame::StyledPanel);
        logStatusFrame->setFrameShadow(QFrame::Raised);
        gridLayout_6 = new QGridLayout(logStatusFrame);
        gridLayout_6->setObjectName(QString::fromUtf8("gridLayout_6"));
        logHeaderLabel = new QLabel(logStatusFrame);
        logHeaderLabel->setObjectName(QString::fromUtf8("logHeaderLabel"));

        gridLayout_6->addWidget(logHeaderLabel, 0, 0, 1, 1);

        logPlainTextEdit = new QPlainTextEdit(logStatusFrame);
        logPlainTextEdit->setObjectName(QString::fromUtf8("logPlainTextEdit"));
        logPlainTextEdit->setStyleSheet(QString::fromUtf8(""));
        logPlainTextEdit->setReadOnly(true);
        logPlainTextEdit->setCenterOnScroll(false);

        gridLayout_6->addWidget(logPlainTextEdit, 1, 0, 1, 2);

        currentFileLabel = new QLabel(logStatusFrame);
        currentFileLabel->setObjectName(QString::fromUtf8("currentFileLabel"));
        currentFileLabel->setStyleSheet(QString::fromUtf8("padding:5px"));
        currentFileLabel->setFrameShape(QFrame::Panel);
        currentFileLabel->setFrameShadow(QFrame::Sunken);

        gridLayout_6->addWidget(currentFileLabel, 2, 0, 1, 2);


        gridLayout_2->addWidget(logStatusFrame, 2, 0, 1, 4);


        gridLayout->addWidget(mainFrame, 0, 0, 1, 4);


        retranslateUi(scanTab);
        QObject::connect(startScanButton, SIGNAL(clicked()), scanTab, SLOT(slot_scanButtonClicked()));
        QObject::connect(stopScanButton, SIGNAL(clicked()), scanTab, SLOT(slot_abortScan()));
        QObject::connect(basePathButton, SIGNAL(clicked()), scanTab, SLOT(slot_basePathButtonClicked()));
        QObject::connect(homePathButton, SIGNAL(clicked()), scanTab, SLOT(slot_homePathButtonClicked()));
        QObject::connect(recursivCheckBox, SIGNAL(clicked()), scanTab, SLOT(slot_recursivScanCheckBoxClicked()));
        QObject::connect(virusFoundComboBox, SIGNAL(activated(int)), scanTab, SLOT(slot_virusFoundComboBoxChanged()));
        QObject::connect(treeView, SIGNAL(clicked(QModelIndex)), scanTab, SLOT(slot_dirtreeSelectionChanged()));

        QMetaObject::connectSlotsByName(scanTab);
    } // setupUi

    void retranslateUi(QWidget *scanTab)
    {
        scanTab->setWindowTitle(QCoreApplication::translate("scanTab", "Form", nullptr));
        startScanButton->setText(QCoreApplication::translate("scanTab", "start", nullptr));
        deviceLabel->setText(QCoreApplication::translate("scanTab", "Devices", nullptr));
        homePathButton->setText(QCoreApplication::translate("scanTab", "Home", nullptr));
        pathLabel->setText(QCoreApplication::translate("scanTab", "Pathes", nullptr));
        basePathButton->setText(QCoreApplication::translate("scanTab", "Root", nullptr));
        virusFoundLabel->setText(QCoreApplication::translate("scanTab", "When a virus is found", nullptr));
        virusFoundComboBox->setItemText(0, QCoreApplication::translate("scanTab", "just report", nullptr));
        virusFoundComboBox->setItemText(1, QCoreApplication::translate("scanTab", "remove file (be careful)", nullptr));
        virusFoundComboBox->setItemText(2, QCoreApplication::translate("scanTab", "move file to qurantine folder", nullptr));
        virusFoundComboBox->setItemText(3, QCoreApplication::translate("scanTab", "copy file to quarantine folder", nullptr));

        recursivCheckBox->setText(QCoreApplication::translate("scanTab", "scan recursive", nullptr));
        stopScanButton->setText(QCoreApplication::translate("scanTab", "stop", nullptr));
        logHeaderLabel->setText(QCoreApplication::translate("scanTab", "Status / Log-Messages", nullptr));
        currentFileLabel->setText(QCoreApplication::translate("scanTab", "Info: ", nullptr));
    } // retranslateUi

};

namespace Ui {
    class scanTab: public Ui_scanTab {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_SCANTAB_H
