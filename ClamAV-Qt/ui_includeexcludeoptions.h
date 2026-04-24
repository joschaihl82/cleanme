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
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QRadioButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_includeExcludeOptions
{
public:
    QGridLayout *gridLayout_3;
    QScrollArea *scrollArea;
    QWidget *scrollAreaWidgetContents;
    QGridLayout *gridLayout_4;
    QCheckBox *dontScanFileNameCheckBox;
    QLineEdit *dontScanFileNameLineEdit;
    QCheckBox *dontScanDirCheckBox;
    QLineEdit *dontScanDirLineEdit;
    QCheckBox *onlyScanFileNameCheckBox;
    QLineEdit *onlyScanFileNameLineEdit;
    QCheckBox *onlyScanDirCheckBox;
    QLineEdit *onlyScanDirLineEdit;
    QFrame *frame;
    QGridLayout *gridLayout_2;
    QCheckBox *enablePUACheckBox;
    QFrame *PUAFrame;
    QGridLayout *gridLayout;
    QRadioButton *skipPUAPackedRadioButton;
    QRadioButton *loadPUAPackedRadioButon;
    QRadioButton *skipPUAPWToolRadioButton;
    QRadioButton *loadPUAPWToolRadioButton;
    QRadioButton *skipPUANetToolRadioButton;
    QRadioButton *loadPUANetToolRadioButton;
    QRadioButton *skipPUAP2PRadioButton;
    QRadioButton *loadPUAP2PRadioButton;
    QRadioButton *skipPUAIRCRadioButton;
    QRadioButton *loadPUAIRCRadioButton;
    QRadioButton *skipPUARATRadioButton;
    QRadioButton *loadPUARATRadioButton;
    QRadioButton *skipPUANetToolSpyRadioButton;
    QRadioButton *loadPUANetToolSpyRadioButton;
    QRadioButton *skipPUAServerRadioButton;
    QRadioButton *loadPUAServerRadioButton;
    QRadioButton *skipPUAScriptRadioButton;
    QRadioButton *loadPUAScriptRadioButton;

    void setupUi(QWidget *includeExcludeOptions)
    {
        if (includeExcludeOptions->objectName().isEmpty())
            includeExcludeOptions->setObjectName(QString::fromUtf8("includeExcludeOptions"));
        includeExcludeOptions->resize(669, 480);
        gridLayout_3 = new QGridLayout(includeExcludeOptions);
        gridLayout_3->setObjectName(QString::fromUtf8("gridLayout_3"));
        scrollArea = new QScrollArea(includeExcludeOptions);
        scrollArea->setObjectName(QString::fromUtf8("scrollArea"));
        scrollArea->setWidgetResizable(true);
        scrollAreaWidgetContents = new QWidget();
        scrollAreaWidgetContents->setObjectName(QString::fromUtf8("scrollAreaWidgetContents"));
        scrollAreaWidgetContents->setGeometry(QRect(0, 0, 635, 480));
        gridLayout_4 = new QGridLayout(scrollAreaWidgetContents);
        gridLayout_4->setObjectName(QString::fromUtf8("gridLayout_4"));
        dontScanFileNameCheckBox = new QCheckBox(scrollAreaWidgetContents);
        dontScanFileNameCheckBox->setObjectName(QString::fromUtf8("dontScanFileNameCheckBox"));

        gridLayout_4->addWidget(dontScanFileNameCheckBox, 0, 0, 1, 1);

        dontScanFileNameLineEdit = new QLineEdit(scrollAreaWidgetContents);
        dontScanFileNameLineEdit->setObjectName(QString::fromUtf8("dontScanFileNameLineEdit"));

        gridLayout_4->addWidget(dontScanFileNameLineEdit, 0, 1, 1, 1);

        dontScanDirCheckBox = new QCheckBox(scrollAreaWidgetContents);
        dontScanDirCheckBox->setObjectName(QString::fromUtf8("dontScanDirCheckBox"));

        gridLayout_4->addWidget(dontScanDirCheckBox, 1, 0, 1, 1);

        dontScanDirLineEdit = new QLineEdit(scrollAreaWidgetContents);
        dontScanDirLineEdit->setObjectName(QString::fromUtf8("dontScanDirLineEdit"));

        gridLayout_4->addWidget(dontScanDirLineEdit, 1, 1, 1, 1);

        onlyScanFileNameCheckBox = new QCheckBox(scrollAreaWidgetContents);
        onlyScanFileNameCheckBox->setObjectName(QString::fromUtf8("onlyScanFileNameCheckBox"));

        gridLayout_4->addWidget(onlyScanFileNameCheckBox, 2, 0, 1, 1);

        onlyScanFileNameLineEdit = new QLineEdit(scrollAreaWidgetContents);
        onlyScanFileNameLineEdit->setObjectName(QString::fromUtf8("onlyScanFileNameLineEdit"));

        gridLayout_4->addWidget(onlyScanFileNameLineEdit, 2, 1, 1, 1);

        onlyScanDirCheckBox = new QCheckBox(scrollAreaWidgetContents);
        onlyScanDirCheckBox->setObjectName(QString::fromUtf8("onlyScanDirCheckBox"));

        gridLayout_4->addWidget(onlyScanDirCheckBox, 3, 0, 1, 1);

        onlyScanDirLineEdit = new QLineEdit(scrollAreaWidgetContents);
        onlyScanDirLineEdit->setObjectName(QString::fromUtf8("onlyScanDirLineEdit"));

        gridLayout_4->addWidget(onlyScanDirLineEdit, 3, 1, 1, 1);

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
        skipPUAPackedRadioButton = new QRadioButton(PUAFrame);
        skipPUAPackedRadioButton->setObjectName(QString::fromUtf8("skipPUAPackedRadioButton"));
        skipPUAPackedRadioButton->setChecked(false);

        gridLayout->addWidget(skipPUAPackedRadioButton, 0, 0, 1, 1);

        loadPUAPackedRadioButon = new QRadioButton(PUAFrame);
        loadPUAPackedRadioButon->setObjectName(QString::fromUtf8("loadPUAPackedRadioButon"));

        gridLayout->addWidget(loadPUAPackedRadioButon, 0, 1, 1, 1);

        skipPUAPWToolRadioButton = new QRadioButton(PUAFrame);
        skipPUAPWToolRadioButton->setObjectName(QString::fromUtf8("skipPUAPWToolRadioButton"));
        skipPUAPWToolRadioButton->setChecked(false);

        gridLayout->addWidget(skipPUAPWToolRadioButton, 1, 0, 1, 1);

        loadPUAPWToolRadioButton = new QRadioButton(PUAFrame);
        loadPUAPWToolRadioButton->setObjectName(QString::fromUtf8("loadPUAPWToolRadioButton"));

        gridLayout->addWidget(loadPUAPWToolRadioButton, 1, 1, 1, 1);

        skipPUANetToolRadioButton = new QRadioButton(PUAFrame);
        skipPUANetToolRadioButton->setObjectName(QString::fromUtf8("skipPUANetToolRadioButton"));
        skipPUANetToolRadioButton->setChecked(false);

        gridLayout->addWidget(skipPUANetToolRadioButton, 2, 0, 1, 1);

        loadPUANetToolRadioButton = new QRadioButton(PUAFrame);
        loadPUANetToolRadioButton->setObjectName(QString::fromUtf8("loadPUANetToolRadioButton"));
        loadPUANetToolRadioButton->setChecked(false);

        gridLayout->addWidget(loadPUANetToolRadioButton, 2, 1, 1, 1);

        skipPUAP2PRadioButton = new QRadioButton(PUAFrame);
        skipPUAP2PRadioButton->setObjectName(QString::fromUtf8("skipPUAP2PRadioButton"));
        skipPUAP2PRadioButton->setChecked(false);

        gridLayout->addWidget(skipPUAP2PRadioButton, 3, 0, 1, 1);

        loadPUAP2PRadioButton = new QRadioButton(PUAFrame);
        loadPUAP2PRadioButton->setObjectName(QString::fromUtf8("loadPUAP2PRadioButton"));

        gridLayout->addWidget(loadPUAP2PRadioButton, 3, 1, 1, 1);

        skipPUAIRCRadioButton = new QRadioButton(PUAFrame);
        skipPUAIRCRadioButton->setObjectName(QString::fromUtf8("skipPUAIRCRadioButton"));
        skipPUAIRCRadioButton->setChecked(false);

        gridLayout->addWidget(skipPUAIRCRadioButton, 4, 0, 1, 1);

        loadPUAIRCRadioButton = new QRadioButton(PUAFrame);
        loadPUAIRCRadioButton->setObjectName(QString::fromUtf8("loadPUAIRCRadioButton"));

        gridLayout->addWidget(loadPUAIRCRadioButton, 4, 1, 1, 1);

        skipPUARATRadioButton = new QRadioButton(PUAFrame);
        skipPUARATRadioButton->setObjectName(QString::fromUtf8("skipPUARATRadioButton"));
        skipPUARATRadioButton->setChecked(false);

        gridLayout->addWidget(skipPUARATRadioButton, 5, 0, 1, 1);

        loadPUARATRadioButton = new QRadioButton(PUAFrame);
        loadPUARATRadioButton->setObjectName(QString::fromUtf8("loadPUARATRadioButton"));

        gridLayout->addWidget(loadPUARATRadioButton, 5, 1, 1, 1);

        skipPUANetToolSpyRadioButton = new QRadioButton(PUAFrame);
        skipPUANetToolSpyRadioButton->setObjectName(QString::fromUtf8("skipPUANetToolSpyRadioButton"));
        skipPUANetToolSpyRadioButton->setChecked(false);

        gridLayout->addWidget(skipPUANetToolSpyRadioButton, 6, 0, 1, 1);

        loadPUANetToolSpyRadioButton = new QRadioButton(PUAFrame);
        loadPUANetToolSpyRadioButton->setObjectName(QString::fromUtf8("loadPUANetToolSpyRadioButton"));

        gridLayout->addWidget(loadPUANetToolSpyRadioButton, 6, 1, 1, 1);

        skipPUAServerRadioButton = new QRadioButton(PUAFrame);
        skipPUAServerRadioButton->setObjectName(QString::fromUtf8("skipPUAServerRadioButton"));
        skipPUAServerRadioButton->setChecked(false);

        gridLayout->addWidget(skipPUAServerRadioButton, 7, 0, 1, 1);

        loadPUAServerRadioButton = new QRadioButton(PUAFrame);
        loadPUAServerRadioButton->setObjectName(QString::fromUtf8("loadPUAServerRadioButton"));

        gridLayout->addWidget(loadPUAServerRadioButton, 7, 1, 1, 1);

        skipPUAScriptRadioButton = new QRadioButton(PUAFrame);
        skipPUAScriptRadioButton->setObjectName(QString::fromUtf8("skipPUAScriptRadioButton"));
        skipPUAScriptRadioButton->setChecked(true);

        gridLayout->addWidget(skipPUAScriptRadioButton, 8, 0, 1, 1);

        loadPUAScriptRadioButton = new QRadioButton(PUAFrame);
        loadPUAScriptRadioButton->setObjectName(QString::fromUtf8("loadPUAScriptRadioButton"));

        gridLayout->addWidget(loadPUAScriptRadioButton, 8, 1, 1, 1);


        gridLayout_2->addWidget(PUAFrame, 1, 0, 1, 1);


        gridLayout_4->addWidget(frame, 4, 0, 1, 2);

        scrollArea->setWidget(scrollAreaWidgetContents);

        gridLayout_3->addWidget(scrollArea, 0, 0, 1, 1);


        retranslateUi(includeExcludeOptions);
        QObject::connect(enablePUACheckBox, SIGNAL(clicked()), includeExcludeOptions, SLOT(slot_enablePUACheckBoxClicked()));

        QMetaObject::connectSlotsByName(includeExcludeOptions);
    } // setupUi

    void retranslateUi(QWidget *includeExcludeOptions)
    {
        includeExcludeOptions->setWindowTitle(QCoreApplication::translate("includeExcludeOptions", "Form", nullptr));
        dontScanFileNameCheckBox->setText(QCoreApplication::translate("includeExcludeOptions", "Don't scan file names matching REGEX", nullptr));
        dontScanDirCheckBox->setText(QCoreApplication::translate("includeExcludeOptions", "Don't scan directories matching REGEX", nullptr));
        onlyScanFileNameCheckBox->setText(QCoreApplication::translate("includeExcludeOptions", "Only scan file names matching REGEX", nullptr));
        onlyScanDirCheckBox->setText(QCoreApplication::translate("includeExcludeOptions", "Only scan directories matching REGEX", nullptr));
        enablePUACheckBox->setText(QCoreApplication::translate("includeExcludeOptions", "Use Signatures for Potentially Unwanted Applications", nullptr));
        skipPUAPackedRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Skip PUA sigs of category Packed", nullptr));
        loadPUAPackedRadioButon->setText(QCoreApplication::translate("includeExcludeOptions", "Load PUA sigs of category Packed", nullptr));
        skipPUAPWToolRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Skip PUA sigs of category PWTool", nullptr));
        loadPUAPWToolRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Load PUA sigs of category PWTool", nullptr));
        skipPUANetToolRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Skip PUA sigs of category NetTool", nullptr));
        loadPUANetToolRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Load PUA sigs of category NetTool", nullptr));
        skipPUAP2PRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Skip PUA sigs of category P2P", nullptr));
        loadPUAP2PRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Load PUA sigs of category P2P", nullptr));
        skipPUAIRCRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Skip PUA sigs of category IRC", nullptr));
        loadPUAIRCRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Load PUA sigs of category IRC", nullptr));
        skipPUARATRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Skip PUA sigs of category RAT", nullptr));
        loadPUARATRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Load PUA sigs of category RAT", nullptr));
        skipPUANetToolSpyRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Skip PUA sigs of category NetToolSpy", nullptr));
        loadPUANetToolSpyRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Load PUA sigs of category NetToolSpy", nullptr));
        skipPUAServerRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Skip PUA sigs of category Server", nullptr));
        loadPUAServerRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Load PUA sigs of category Server", nullptr));
        skipPUAScriptRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Skip PUA sigs of category Script", nullptr));
        loadPUAScriptRadioButton->setText(QCoreApplication::translate("includeExcludeOptions", "Load PUA sigs of category Script", nullptr));
    } // retranslateUi

};

namespace Ui {
    class includeExcludeOptions: public Ui_includeExcludeOptions {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_INCLUDEEXCLUDEOPTIONS_H
