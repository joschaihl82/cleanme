/********************************************************************************
** Form generated from reading UI file 'includeexcludeoptions.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_INCLUDEEXCLUDEOPTIONS_H
#define UI_INCLUDEEXCLUDEOPTIONS_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QRadioButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_includeExcludeOptions
{
public:
    QGridLayout *gridLayout_3;
    QScrollArea *scrollArea;
    QWidget *scrollAreaWidgetContents;
    QGridLayout *gridLayout_4;
    QFrame *frame;
    QGridLayout *gridLayout_2;
    QCheckBox *enablePUACheckBox;
    QFrame *PUAFrame;
    QGridLayout *gridLayout;
    QRadioButton *loadPUAToolRadioButton;
    QRadioButton *loadPUAAndrRadioButton;
    QRadioButton *loadPUANetToolRadioButton;
    QRadioButton *loadPUAIRCRadioButton;
    QRadioButton *loadPUAPWToolRadioButton;
    QRadioButton *loadPUAScriptRadioButton;
    QRadioButton *loadPUARATRadioButton;
    QRadioButton *loadPUAP2PRadioButton;
    QRadioButton *loadPUAUnixRadioButton;
    QRadioButton *loadPUANetToolSpyRadioButton;
    QRadioButton *loadPUAPackedRadioButon;
    QRadioButton *loadPUAJavaRadioButton;
    QRadioButton *loadPUAOsxRadioButton;
    QRadioButton *loadPUAWinRadioButton;
    QRadioButton *loadPUAServerRadioButton;
    QSpacerItem *verticalSpacer;
    QFrame *frame02;
    QHBoxLayout *horizontalLayout_2;
    QCheckBox *dontScanDirCheckBox;
    QLineEdit *dontScanDirLineEdit;
    QFrame *frame01;
    QHBoxLayout *horizontalLayout;
    QCheckBox *dontScanFileNameCheckBox;
    QLineEdit *dontScanFileNameLineEdit;
    QFrame *frame04;
    QHBoxLayout *horizontalLayout_4;
    QCheckBox *onlyScanDirCheckBox;
    QLineEdit *onlyScanDirLineEdit;
    QFrame *frame03;
    QHBoxLayout *horizontalLayout_3;
    QCheckBox *onlyScanFileNameCheckBox;
    QLineEdit *onlyScanFileNameLineEdit;

    void setupUi(QWidget *includeExcludeOptions)
    {
        if (includeExcludeOptions->objectName().isEmpty())
            includeExcludeOptions->setObjectName(QString::fromUtf8("includeExcludeOptions"));
        includeExcludeOptions->resize(781, 674);
        gridLayout_3 = new QGridLayout(includeExcludeOptions);
        gridLayout_3->setObjectName(QString::fromUtf8("gridLayout_3"));
        scrollArea = new QScrollArea(includeExcludeOptions);
        scrollArea->setObjectName(QString::fromUtf8("scrollArea"));
        scrollArea->setWidgetResizable(true);
        scrollAreaWidgetContents = new QWidget();
        scrollAreaWidgetContents->setObjectName(QString::fromUtf8("scrollAreaWidgetContents"));
        scrollAreaWidgetContents->setGeometry(QRect(0, 0, 761, 654));
        gridLayout_4 = new QGridLayout(scrollAreaWidgetContents);
        gridLayout_4->setObjectName(QString::fromUtf8("gridLayout_4"));
        frame = new QFrame(scrollAreaWidgetContents);
        frame->setObjectName(QString::fromUtf8("frame"));
        frame->setFrameShape(QFrame::Panel);
        frame->setFrameShadow(QFrame::Sunken);
        gridLayout_2 = new QGridLayout(frame);
        gridLayout_2->setObjectName(QString::fromUtf8("gridLayout_2"));
        enablePUACheckBox = new QCheckBox(frame);
        enablePUACheckBox->setObjectName(QString::fromUtf8("enablePUACheckBox"));

        gridLayout_2->addWidget(enablePUACheckBox, 0, 0, 1, 1);

        PUAFrame = new QFrame(frame);
        PUAFrame->setObjectName(QString::fromUtf8("PUAFrame"));
        PUAFrame->setEnabled(false);
        PUAFrame->setFrameShape(QFrame::StyledPanel);
        PUAFrame->setFrameShadow(QFrame::Raised);
        gridLayout = new QGridLayout(PUAFrame);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        loadPUAToolRadioButton = new QRadioButton(PUAFrame);
        loadPUAToolRadioButton->setObjectName(QString::fromUtf8("loadPUAToolRadioButton"));
        loadPUAToolRadioButton->setAutoExclusive(false);

        gridLayout->addWidget(loadPUAToolRadioButton, 5, 1, 1, 1);

        loadPUAAndrRadioButton = new QRadioButton(PUAFrame);
        loadPUAAndrRadioButton->setObjectName(QString::fromUtf8("loadPUAAndrRadioButton"));
        loadPUAAndrRadioButton->setAutoExclusive(false);

        gridLayout->addWidget(loadPUAAndrRadioButton, 2, 1, 1, 1);

        loadPUANetToolRadioButton = new QRadioButton(PUAFrame);
        loadPUANetToolRadioButton->setObjectName(QString::fromUtf8("loadPUANetToolRadioButton"));
        loadPUANetToolRadioButton->setChecked(false);
        loadPUANetToolRadioButton->setAutoExclusive(false);

        gridLayout->addWidget(loadPUANetToolRadioButton, 3, 0, 1, 1);

        loadPUAIRCRadioButton = new QRadioButton(PUAFrame);
        loadPUAIRCRadioButton->setObjectName(QString::fromUtf8("loadPUAIRCRadioButton"));
        loadPUAIRCRadioButton->setAutoExclusive(false);

        gridLayout->addWidget(loadPUAIRCRadioButton, 5, 0, 1, 1);

        loadPUAPWToolRadioButton = new QRadioButton(PUAFrame);
        loadPUAPWToolRadioButton->setObjectName(QString::fromUtf8("loadPUAPWToolRadioButton"));
        loadPUAPWToolRadioButton->setAutoExclusive(false);

        gridLayout->addWidget(loadPUAPWToolRadioButton, 2, 0, 1, 1);

        loadPUAScriptRadioButton = new QRadioButton(PUAFrame);
        loadPUAScriptRadioButton->setObjectName(QString::fromUtf8("loadPUAScriptRadioButton"));
        loadPUAScriptRadioButton->setAutoExclusive(false);

        gridLayout->addWidget(loadPUAScriptRadioButton, 0, 1, 1, 1);

        loadPUARATRadioButton = new QRadioButton(PUAFrame);
        loadPUARATRadioButton->setObjectName(QString::fromUtf8("loadPUARATRadioButton"));
        loadPUARATRadioButton->setAutoExclusive(false);

        gridLayout->addWidget(loadPUARATRadioButton, 6, 0, 1, 1);

        loadPUAP2PRadioButton = new QRadioButton(PUAFrame);
        loadPUAP2PRadioButton->setObjectName(QString::fromUtf8("loadPUAP2PRadioButton"));
        loadPUAP2PRadioButton->setAutoExclusive(false);

        gridLayout->addWidget(loadPUAP2PRadioButton, 4, 0, 1, 1);

        loadPUAUnixRadioButton = new QRadioButton(PUAFrame);
        loadPUAUnixRadioButton->setObjectName(QString::fromUtf8("loadPUAUnixRadioButton"));
        loadPUAUnixRadioButton->setAutoExclusive(false);

        gridLayout->addWidget(loadPUAUnixRadioButton, 6, 1, 1, 1);

        loadPUANetToolSpyRadioButton = new QRadioButton(PUAFrame);
        loadPUANetToolSpyRadioButton->setObjectName(QString::fromUtf8("loadPUANetToolSpyRadioButton"));
        loadPUANetToolSpyRadioButton->setAutoExclusive(false);

        gridLayout->addWidget(loadPUANetToolSpyRadioButton, 7, 0, 1, 1);

        loadPUAPackedRadioButon = new QRadioButton(PUAFrame);
        loadPUAPackedRadioButon->setObjectName(QString::fromUtf8("loadPUAPackedRadioButon"));
        loadPUAPackedRadioButon->setAutoExclusive(false);

        gridLayout->addWidget(loadPUAPackedRadioButon, 0, 0, 1, 1);

        loadPUAJavaRadioButton = new QRadioButton(PUAFrame);
        loadPUAJavaRadioButton->setObjectName(QString::fromUtf8("loadPUAJavaRadioButton"));
        loadPUAJavaRadioButton->setAutoExclusive(false);

        gridLayout->addWidget(loadPUAJavaRadioButton, 3, 1, 1, 1);

        loadPUAOsxRadioButton = new QRadioButton(PUAFrame);
        loadPUAOsxRadioButton->setObjectName(QString::fromUtf8("loadPUAOsxRadioButton"));
        loadPUAOsxRadioButton->setAutoExclusive(false);

        gridLayout->addWidget(loadPUAOsxRadioButton, 4, 1, 1, 1);

        loadPUAWinRadioButton = new QRadioButton(PUAFrame);
        loadPUAWinRadioButton->setObjectName(QString::fromUtf8("loadPUAWinRadioButton"));
        loadPUAWinRadioButton->setAutoExclusive(false);

        gridLayout->addWidget(loadPUAWinRadioButton, 7, 1, 1, 1);

        loadPUAServerRadioButton = new QRadioButton(PUAFrame);
        loadPUAServerRadioButton->setObjectName(QString::fromUtf8("loadPUAServerRadioButton"));
        loadPUAServerRadioButton->setAutoExclusive(false);

        gridLayout->addWidget(loadPUAServerRadioButton, 8, 0, 1, 1);

        verticalSpacer = new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding);

        gridLayout->addItem(verticalSpacer, 9, 0, 1, 2);


        gridLayout_2->addWidget(PUAFrame, 1, 0, 1, 1);


        gridLayout_4->addWidget(frame, 4, 0, 1, 2);

        frame02 = new QFrame(scrollAreaWidgetContents);
        frame02->setObjectName(QString::fromUtf8("frame02"));
        frame02->setMinimumSize(QSize(0, 0));
        frame02->setFrameShape(QFrame::NoFrame);
        frame02->setFrameShadow(QFrame::Raised);
        horizontalLayout_2 = new QHBoxLayout(frame02);
        horizontalLayout_2->setObjectName(QString::fromUtf8("horizontalLayout_2"));
        horizontalLayout_2->setContentsMargins(-1, 2, -1, 2);
        dontScanDirCheckBox = new QCheckBox(frame02);
        dontScanDirCheckBox->setObjectName(QString::fromUtf8("dontScanDirCheckBox"));

        horizontalLayout_2->addWidget(dontScanDirCheckBox);

        dontScanDirLineEdit = new QLineEdit(frame02);
        dontScanDirLineEdit->setObjectName(QString::fromUtf8("dontScanDirLineEdit"));

        horizontalLayout_2->addWidget(dontScanDirLineEdit);


        gridLayout_4->addWidget(frame02, 1, 0, 1, 2);

        frame01 = new QFrame(scrollAreaWidgetContents);
        frame01->setObjectName(QString::fromUtf8("frame01"));
        frame01->setMinimumSize(QSize(0, 0));
        frame01->setFrameShape(QFrame::NoFrame);
        frame01->setFrameShadow(QFrame::Raised);
        horizontalLayout = new QHBoxLayout(frame01);
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        horizontalLayout->setContentsMargins(-1, 2, -1, 2);
        dontScanFileNameCheckBox = new QCheckBox(frame01);
        dontScanFileNameCheckBox->setObjectName(QString::fromUtf8("dontScanFileNameCheckBox"));

        horizontalLayout->addWidget(dontScanFileNameCheckBox);

        dontScanFileNameLineEdit = new QLineEdit(frame01);
        dontScanFileNameLineEdit->setObjectName(QString::fromUtf8("dontScanFileNameLineEdit"));

        horizontalLayout->addWidget(dontScanFileNameLineEdit);


        gridLayout_4->addWidget(frame01, 0, 0, 1, 2);

        frame04 = new QFrame(scrollAreaWidgetContents);
        frame04->setObjectName(QString::fromUtf8("frame04"));
        frame04->setMinimumSize(QSize(0, 0));
        frame04->setFrameShape(QFrame::NoFrame);
        frame04->setFrameShadow(QFrame::Raised);
        horizontalLayout_4 = new QHBoxLayout(frame04);
        horizontalLayout_4->setObjectName(QString::fromUtf8("horizontalLayout_4"));
        horizontalLayout_4->setContentsMargins(-1, 2, -1, 2);
        onlyScanDirCheckBox = new QCheckBox(frame04);
        onlyScanDirCheckBox->setObjectName(QString::fromUtf8("onlyScanDirCheckBox"));

        horizontalLayout_4->addWidget(onlyScanDirCheckBox);

        onlyScanDirLineEdit = new QLineEdit(frame04);
        onlyScanDirLineEdit->setObjectName(QString::fromUtf8("onlyScanDirLineEdit"));

        horizontalLayout_4->addWidget(onlyScanDirLineEdit);


        gridLayout_4->addWidget(frame04, 3, 0, 1, 2);

        frame03 = new QFrame(scrollAreaWidgetContents);
        frame03->setObjectName(QString::fromUtf8("frame03"));
        frame03->setMinimumSize(QSize(0, 0));
        frame03->setFrameShape(QFrame::NoFrame);
        frame03->setFrameShadow(QFrame::Raised);
        horizontalLayout_3 = new QHBoxLayout(frame03);
        horizontalLayout_3->setObjectName(QString::fromUtf8("horizontalLayout_3"));
        horizontalLayout_3->setContentsMargins(-1, 2, -1, 2);
        onlyScanFileNameCheckBox = new QCheckBox(frame03);
        onlyScanFileNameCheckBox->setObjectName(QString::fromUtf8("onlyScanFileNameCheckBox"));

        horizontalLayout_3->addWidget(onlyScanFileNameCheckBox);

        onlyScanFileNameLineEdit = new QLineEdit(frame03);
        onlyScanFileNameLineEdit->setObjectName(QString::fromUtf8("onlyScanFileNameLineEdit"));

        horizontalLayout_3->addWidget(onlyScanFileNameLineEdit);


        gridLayout_4->addWidget(frame03, 2, 0, 1, 2);

        scrollArea->setWidget(scrollAreaWidgetContents);

        gridLayout_3->addWidget(scrollArea, 0, 0, 1, 1);


        retranslateUi(includeExcludeOptions);
        QObject::connect(enablePUACheckBox, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_enablePUACheckBoxClicked()));
        QObject::connect(dontScanFileNameLineEdit, SIGNAL(textChanged(QString)), includeExcludeOptions, SLOT(slot_writeSettings()));
        QObject::connect(dontScanDirLineEdit, SIGNAL(textChanged(QString)), includeExcludeOptions, SLOT(slot_writeSettings()));
        QObject::connect(onlyScanFileNameLineEdit, SIGNAL(textChanged(QString)), includeExcludeOptions, SLOT(slot_writeSettings()));
        QObject::connect(onlyScanDirLineEdit, SIGNAL(textChanged(QString)), includeExcludeOptions, SLOT(slot_writeSettings()));
        QObject::connect(loadPUAPackedRadioButon, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_writeSettings()));
        QObject::connect(loadPUAPWToolRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_writeSettings()));
        QObject::connect(loadPUANetToolRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_writeSettings()));
        QObject::connect(loadPUAP2PRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_writeSettings()));
        QObject::connect(loadPUAIRCRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_writeSettings()));
        QObject::connect(loadPUARATRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_writeSettings()));
        QObject::connect(loadPUANetToolSpyRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_writeSettings()));
        QObject::connect(loadPUAServerRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_writeSettings()));
        QObject::connect(loadPUAScriptRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_writeSettings()));
        QObject::connect(loadPUAAndrRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_writeSettings()));
        QObject::connect(loadPUAJavaRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_writeSettings()));
        QObject::connect(loadPUAOsxRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_writeSettings()));
        QObject::connect(loadPUAToolRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_writeSettings()));
        QObject::connect(loadPUAUnixRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_writeSettings()));
        QObject::connect(loadPUAWinRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_writeSettings()));
        QObject::connect(dontScanFileNameCheckBox, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_highlightSettings()));
        QObject::connect(dontScanFileNameCheckBox, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_writeSettings()));
        QObject::connect(dontScanDirCheckBox, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_writeSettings()));
        QObject::connect(dontScanDirCheckBox, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_highlightSettings()));
        QObject::connect(onlyScanFileNameCheckBox, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_writeSettings()));
        QObject::connect(onlyScanFileNameCheckBox, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_highlightSettings()));
        QObject::connect(onlyScanDirCheckBox, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_writeSettings()));
        QObject::connect(onlyScanDirCheckBox, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_highlightSettings()));
        QObject::connect(loadPUAPackedRadioButon, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_highlightSettings()));
        QObject::connect(loadPUAPWToolRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_highlightSettings()));
        QObject::connect(loadPUANetToolRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_highlightSettings()));
        QObject::connect(loadPUAP2PRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_highlightSettings()));
        QObject::connect(loadPUAIRCRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_highlightSettings()));
        QObject::connect(loadPUARATRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_highlightSettings()));
        QObject::connect(loadPUANetToolSpyRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_highlightSettings()));
        QObject::connect(loadPUAServerRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_highlightSettings()));
        QObject::connect(loadPUAScriptRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_highlightSettings()));
        QObject::connect(loadPUAAndrRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_highlightSettings()));
        QObject::connect(loadPUAJavaRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_highlightSettings()));
        QObject::connect(loadPUAOsxRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_highlightSettings()));
        QObject::connect(loadPUAToolRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_highlightSettings()));
        QObject::connect(loadPUAUnixRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_highlightSettings()));
        QObject::connect(loadPUAWinRadioButton, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_highlightSettings()));

        QMetaObject::connectSlotsByName(includeExcludeOptions);
    } // setupUi

    void retranslateUi(QWidget *includeExcludeOptions)
    {
        includeExcludeOptions->setWindowTitle(QCoreApplication::translate("includeExcludeOptions", "Form", nullptr));
        enablePUACheckBox->setText(QCoreApplication::translate("includeExcludeOptions", "Use Signatures for Potentially Unwanted Applications", nullptr));
        loadPUAToolRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Load PUA sigs of category Tool", nullptr));
        loadPUAAndrRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Load PUA sigs of category Andr", nullptr));
        loadPUANetToolRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Load PUA sigs of category NetTool", nullptr));
        loadPUAIRCRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Load PUA sigs of category IRC", nullptr));
        loadPUAPWToolRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Load PUA sigs of category PWTool", nullptr));
        loadPUAScriptRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Load PUA sigs of category Script", nullptr));
        loadPUARATRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Load PUA sigs of category RAT", nullptr));
        loadPUAP2PRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Load PUA sigs of category P2P", nullptr));
        loadPUAUnixRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Load PUA sigs of category Unix", nullptr));
        loadPUANetToolSpyRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Load PUA sigs of category NetToolSpy", nullptr));
        loadPUAPackedRadioButon->setText(QCoreApplication::translate("includeExcludeOptions", "Load PUA sigs of category Packed", nullptr));
        loadPUAJavaRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Load PUA sigs of category Java", nullptr));
        loadPUAOsxRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Load PUA sigs of category Osx", nullptr));
        loadPUAWinRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Load PUA sigs of category Win", nullptr));
        loadPUAServerRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Load PUA sigs of category Server", nullptr));
        dontScanDirCheckBox->setText(QCoreApplication::translate("includeExcludeOptions", "Don't scan directories matching REGEX", nullptr));
        dontScanFileNameCheckBox->setText(QCoreApplication::translate("includeExcludeOptions", "Don't scan file names matching REGEX", nullptr));
        onlyScanDirCheckBox->setText(QCoreApplication::translate("includeExcludeOptions", "Only scan directories matching REGEX", nullptr));
        onlyScanFileNameCheckBox->setText(QCoreApplication::translate("includeExcludeOptions", "Only scan file names matching REGEX", nullptr));
    } // retranslateUi

};

namespace Ui {
    class includeExcludeOptions: public Ui_includeExcludeOptions {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_INCLUDEEXCLUDEOPTIONS_H
