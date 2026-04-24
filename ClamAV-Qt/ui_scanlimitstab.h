/********************************************************************************
** Form generated from reading UI file 'scanlimitstab.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_SCANLIMITSTAB_H
#define UI_SCANLIMITSTAB_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_scanLimitsTab
{
public:
    QGridLayout *gridLayout;
    QScrollArea *scrollArea;
    QWidget *scrollAreaWidgetContents;
    QGridLayout *gridLayout_2;
    QCheckBox *filesLargerThanThisCheckBox;
    QSpinBox *filesLargerThanThisSpinBox;
    QComboBox *filesLargerThanThisComboBox;
    QCheckBox *maxAmountForContainerCheckBox;
    QSpinBox *maxAmountForContainerSpinBox;
    QComboBox *maxAmountForContainerComboBox;
    QCheckBox *maxNumberForContainerCheckBox;
    QSpinBox *maxNumberForContainerSpinBox;
    QComboBox *maxNumberForContainerComboBox;
    QCheckBox *maxArchiveRecursionForContainerCheckBox;
    QSpinBox *maxArchiveRecursionForContainerSpinBox;
    QComboBox *maxArchiveRecursionForContainerComboBox;
    QCheckBox *maxDirRecursionLevelCheckBox;
    QSpinBox *maxDirRecursionLevelSpinBox;
    QComboBox *maxDirRecursionLevelComboBox;
    QCheckBox *maxSizeFileForPECheckBox;
    QSpinBox *maxSizeFileForPESpinBox;
    QComboBox *maxSizeFileForPEComboBox;
    QCheckBox *maxSizeHTMLFileToNormalizeCheckBox;
    QSpinBox *maxSizeHTMLFileToNormalizeSpinBox;
    QComboBox *maxSizeHTMLFileToNormalizeComboBox;
    QCheckBox *maxSizeOfNormalizedHTMLFileCheckBox;
    QSpinBox *maxSizeOfNormalizedHTMLFileSpinBox;
    QComboBox *maxSizeOfNormalizedHTMLFileComboBox;
    QCheckBox *maxSizeOfScriptFileToNormalizeCheckBox;
    QSpinBox *maxSizeOfScriptFileToNormalizeSpinBox;
    QComboBox *maxSizeOfScriptFileToNormalizeComboBox;
    QCheckBox *maxSizeZipToTypeReanalzeCheckBox;
    QSpinBox *maxSizeZipToTypeReanalzeSpinBox;
    QComboBox *maxSizeZipToTypeReanalzeComboBox;
    QCheckBox *maxNumberOfPartitionsInDiskImageCheckBox;
    QSpinBox *maxNumberOfPartitionsInDiskImageSpinBox;
    QComboBox *maxNumberOfPartitionsInDiskImageComboBox;
    QCheckBox *maxNumberOfIconsInPEFileCheckBox;
    QSpinBox *maxNumberOfIconsInPEFileSpinBox;
    QComboBox *maxNumberOfIconsInPEFileComboBox;
    QCheckBox *numberOfSecondsToWaitForResponseCheckBox;
    QSpinBox *numberOfSecondsToWaitForResponseSpinBox;

    void setupUi(QWidget *scanLimitsTab)
    {
        if (scanLimitsTab->objectName().isEmpty())
            scanLimitsTab->setObjectName(QString::fromUtf8("scanLimitsTab"));
        scanLimitsTab->resize(677, 441);
        gridLayout = new QGridLayout(scanLimitsTab);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        scrollArea = new QScrollArea(scanLimitsTab);
        scrollArea->setObjectName(QString::fromUtf8("scrollArea"));
        scrollArea->setWidgetResizable(true);
        scrollAreaWidgetContents = new QWidget();
        scrollAreaWidgetContents->setObjectName(QString::fromUtf8("scrollAreaWidgetContents"));
        scrollAreaWidgetContents->setGeometry(QRect(-20, 0, 663, 441));
        gridLayout_2 = new QGridLayout(scrollAreaWidgetContents);
        gridLayout_2->setObjectName(QString::fromUtf8("gridLayout_2"));
        filesLargerThanThisCheckBox = new QCheckBox(scrollAreaWidgetContents);
        filesLargerThanThisCheckBox->setObjectName(QString::fromUtf8("filesLargerThanThisCheckBox"));

        gridLayout_2->addWidget(filesLargerThanThisCheckBox, 0, 0, 1, 1);

        filesLargerThanThisSpinBox = new QSpinBox(scrollAreaWidgetContents);
        filesLargerThanThisSpinBox->setObjectName(QString::fromUtf8("filesLargerThanThisSpinBox"));
        QSizePolicy sizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(filesLargerThanThisSpinBox->sizePolicy().hasHeightForWidth());
        filesLargerThanThisSpinBox->setSizePolicy(sizePolicy);
        filesLargerThanThisSpinBox->setMinimumSize(QSize(70, 0));
        filesLargerThanThisSpinBox->setMaximumSize(QSize(16777215, 70));
        filesLargerThanThisSpinBox->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        filesLargerThanThisSpinBox->setMinimum(1);
        filesLargerThanThisSpinBox->setMaximum(999);

        gridLayout_2->addWidget(filesLargerThanThisSpinBox, 0, 1, 1, 1);

        filesLargerThanThisComboBox = new QComboBox(scrollAreaWidgetContents);
        filesLargerThanThisComboBox->addItem(QString());
        filesLargerThanThisComboBox->addItem(QString());
        filesLargerThanThisComboBox->addItem(QString());
        filesLargerThanThisComboBox->addItem(QString());
        filesLargerThanThisComboBox->setObjectName(QString::fromUtf8("filesLargerThanThisComboBox"));
        sizePolicy.setHeightForWidth(filesLargerThanThisComboBox->sizePolicy().hasHeightForWidth());
        filesLargerThanThisComboBox->setSizePolicy(sizePolicy);
        filesLargerThanThisComboBox->setMinimumSize(QSize(70, 0));
        filesLargerThanThisComboBox->setMaximumSize(QSize(70, 16777215));

        gridLayout_2->addWidget(filesLargerThanThisComboBox, 0, 2, 1, 1);

        maxAmountForContainerCheckBox = new QCheckBox(scrollAreaWidgetContents);
        maxAmountForContainerCheckBox->setObjectName(QString::fromUtf8("maxAmountForContainerCheckBox"));

        gridLayout_2->addWidget(maxAmountForContainerCheckBox, 1, 0, 1, 1);

        maxAmountForContainerSpinBox = new QSpinBox(scrollAreaWidgetContents);
        maxAmountForContainerSpinBox->setObjectName(QString::fromUtf8("maxAmountForContainerSpinBox"));
        maxAmountForContainerSpinBox->setMinimumSize(QSize(0, 0));
        maxAmountForContainerSpinBox->setMaximumSize(QSize(16777215, 16777215));
        maxAmountForContainerSpinBox->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        maxAmountForContainerSpinBox->setMinimum(1);
        maxAmountForContainerSpinBox->setMaximum(999);

        gridLayout_2->addWidget(maxAmountForContainerSpinBox, 1, 1, 1, 1);

        maxAmountForContainerComboBox = new QComboBox(scrollAreaWidgetContents);
        maxAmountForContainerComboBox->addItem(QString());
        maxAmountForContainerComboBox->addItem(QString());
        maxAmountForContainerComboBox->addItem(QString());
        maxAmountForContainerComboBox->addItem(QString());
        maxAmountForContainerComboBox->setObjectName(QString::fromUtf8("maxAmountForContainerComboBox"));

        gridLayout_2->addWidget(maxAmountForContainerComboBox, 1, 2, 1, 1);

        maxNumberForContainerCheckBox = new QCheckBox(scrollAreaWidgetContents);
        maxNumberForContainerCheckBox->setObjectName(QString::fromUtf8("maxNumberForContainerCheckBox"));

        gridLayout_2->addWidget(maxNumberForContainerCheckBox, 2, 0, 1, 1);

        maxNumberForContainerSpinBox = new QSpinBox(scrollAreaWidgetContents);
        maxNumberForContainerSpinBox->setObjectName(QString::fromUtf8("maxNumberForContainerSpinBox"));
        maxNumberForContainerSpinBox->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        maxNumberForContainerSpinBox->setMinimum(1);
        maxNumberForContainerSpinBox->setMaximum(999);

        gridLayout_2->addWidget(maxNumberForContainerSpinBox, 2, 1, 1, 1);

        maxNumberForContainerComboBox = new QComboBox(scrollAreaWidgetContents);
        maxNumberForContainerComboBox->addItem(QString());
        maxNumberForContainerComboBox->addItem(QString());
        maxNumberForContainerComboBox->addItem(QString());
        maxNumberForContainerComboBox->addItem(QString());
        maxNumberForContainerComboBox->setObjectName(QString::fromUtf8("maxNumberForContainerComboBox"));

        gridLayout_2->addWidget(maxNumberForContainerComboBox, 2, 2, 1, 1);

        maxArchiveRecursionForContainerCheckBox = new QCheckBox(scrollAreaWidgetContents);
        maxArchiveRecursionForContainerCheckBox->setObjectName(QString::fromUtf8("maxArchiveRecursionForContainerCheckBox"));

        gridLayout_2->addWidget(maxArchiveRecursionForContainerCheckBox, 3, 0, 1, 1);

        maxArchiveRecursionForContainerSpinBox = new QSpinBox(scrollAreaWidgetContents);
        maxArchiveRecursionForContainerSpinBox->setObjectName(QString::fromUtf8("maxArchiveRecursionForContainerSpinBox"));
        maxArchiveRecursionForContainerSpinBox->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        maxArchiveRecursionForContainerSpinBox->setMinimum(1);
        maxArchiveRecursionForContainerSpinBox->setMaximum(999);

        gridLayout_2->addWidget(maxArchiveRecursionForContainerSpinBox, 3, 1, 1, 1);

        maxArchiveRecursionForContainerComboBox = new QComboBox(scrollAreaWidgetContents);
        maxArchiveRecursionForContainerComboBox->addItem(QString());
        maxArchiveRecursionForContainerComboBox->addItem(QString());
        maxArchiveRecursionForContainerComboBox->addItem(QString());
        maxArchiveRecursionForContainerComboBox->addItem(QString());
        maxArchiveRecursionForContainerComboBox->setObjectName(QString::fromUtf8("maxArchiveRecursionForContainerComboBox"));

        gridLayout_2->addWidget(maxArchiveRecursionForContainerComboBox, 3, 2, 1, 1);

        maxDirRecursionLevelCheckBox = new QCheckBox(scrollAreaWidgetContents);
        maxDirRecursionLevelCheckBox->setObjectName(QString::fromUtf8("maxDirRecursionLevelCheckBox"));

        gridLayout_2->addWidget(maxDirRecursionLevelCheckBox, 4, 0, 1, 1);

        maxDirRecursionLevelSpinBox = new QSpinBox(scrollAreaWidgetContents);
        maxDirRecursionLevelSpinBox->setObjectName(QString::fromUtf8("maxDirRecursionLevelSpinBox"));
        maxDirRecursionLevelSpinBox->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        maxDirRecursionLevelSpinBox->setMinimum(1);
        maxDirRecursionLevelSpinBox->setMaximum(999);

        gridLayout_2->addWidget(maxDirRecursionLevelSpinBox, 4, 1, 1, 1);

        maxDirRecursionLevelComboBox = new QComboBox(scrollAreaWidgetContents);
        maxDirRecursionLevelComboBox->addItem(QString());
        maxDirRecursionLevelComboBox->addItem(QString());
        maxDirRecursionLevelComboBox->addItem(QString());
        maxDirRecursionLevelComboBox->addItem(QString());
        maxDirRecursionLevelComboBox->setObjectName(QString::fromUtf8("maxDirRecursionLevelComboBox"));

        gridLayout_2->addWidget(maxDirRecursionLevelComboBox, 4, 2, 1, 1);

        maxSizeFileForPECheckBox = new QCheckBox(scrollAreaWidgetContents);
        maxSizeFileForPECheckBox->setObjectName(QString::fromUtf8("maxSizeFileForPECheckBox"));

        gridLayout_2->addWidget(maxSizeFileForPECheckBox, 5, 0, 1, 1);

        maxSizeFileForPESpinBox = new QSpinBox(scrollAreaWidgetContents);
        maxSizeFileForPESpinBox->setObjectName(QString::fromUtf8("maxSizeFileForPESpinBox"));
        maxSizeFileForPESpinBox->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        maxSizeFileForPESpinBox->setMinimum(1);
        maxSizeFileForPESpinBox->setMaximum(999);

        gridLayout_2->addWidget(maxSizeFileForPESpinBox, 5, 1, 1, 1);

        maxSizeFileForPEComboBox = new QComboBox(scrollAreaWidgetContents);
        maxSizeFileForPEComboBox->addItem(QString());
        maxSizeFileForPEComboBox->addItem(QString());
        maxSizeFileForPEComboBox->addItem(QString());
        maxSizeFileForPEComboBox->addItem(QString());
        maxSizeFileForPEComboBox->setObjectName(QString::fromUtf8("maxSizeFileForPEComboBox"));

        gridLayout_2->addWidget(maxSizeFileForPEComboBox, 5, 2, 1, 1);

        maxSizeHTMLFileToNormalizeCheckBox = new QCheckBox(scrollAreaWidgetContents);
        maxSizeHTMLFileToNormalizeCheckBox->setObjectName(QString::fromUtf8("maxSizeHTMLFileToNormalizeCheckBox"));

        gridLayout_2->addWidget(maxSizeHTMLFileToNormalizeCheckBox, 6, 0, 1, 1);

        maxSizeHTMLFileToNormalizeSpinBox = new QSpinBox(scrollAreaWidgetContents);
        maxSizeHTMLFileToNormalizeSpinBox->setObjectName(QString::fromUtf8("maxSizeHTMLFileToNormalizeSpinBox"));
        maxSizeHTMLFileToNormalizeSpinBox->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        maxSizeHTMLFileToNormalizeSpinBox->setMinimum(1);
        maxSizeHTMLFileToNormalizeSpinBox->setMaximum(999);

        gridLayout_2->addWidget(maxSizeHTMLFileToNormalizeSpinBox, 6, 1, 1, 1);

        maxSizeHTMLFileToNormalizeComboBox = new QComboBox(scrollAreaWidgetContents);
        maxSizeHTMLFileToNormalizeComboBox->addItem(QString());
        maxSizeHTMLFileToNormalizeComboBox->addItem(QString());
        maxSizeHTMLFileToNormalizeComboBox->addItem(QString());
        maxSizeHTMLFileToNormalizeComboBox->addItem(QString());
        maxSizeHTMLFileToNormalizeComboBox->setObjectName(QString::fromUtf8("maxSizeHTMLFileToNormalizeComboBox"));

        gridLayout_2->addWidget(maxSizeHTMLFileToNormalizeComboBox, 6, 2, 1, 1);

        maxSizeOfNormalizedHTMLFileCheckBox = new QCheckBox(scrollAreaWidgetContents);
        maxSizeOfNormalizedHTMLFileCheckBox->setObjectName(QString::fromUtf8("maxSizeOfNormalizedHTMLFileCheckBox"));

        gridLayout_2->addWidget(maxSizeOfNormalizedHTMLFileCheckBox, 7, 0, 1, 1);

        maxSizeOfNormalizedHTMLFileSpinBox = new QSpinBox(scrollAreaWidgetContents);
        maxSizeOfNormalizedHTMLFileSpinBox->setObjectName(QString::fromUtf8("maxSizeOfNormalizedHTMLFileSpinBox"));
        maxSizeOfNormalizedHTMLFileSpinBox->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        maxSizeOfNormalizedHTMLFileSpinBox->setMinimum(1);
        maxSizeOfNormalizedHTMLFileSpinBox->setMaximum(999);

        gridLayout_2->addWidget(maxSizeOfNormalizedHTMLFileSpinBox, 7, 1, 1, 1);

        maxSizeOfNormalizedHTMLFileComboBox = new QComboBox(scrollAreaWidgetContents);
        maxSizeOfNormalizedHTMLFileComboBox->addItem(QString());
        maxSizeOfNormalizedHTMLFileComboBox->addItem(QString());
        maxSizeOfNormalizedHTMLFileComboBox->addItem(QString());
        maxSizeOfNormalizedHTMLFileComboBox->addItem(QString());
        maxSizeOfNormalizedHTMLFileComboBox->setObjectName(QString::fromUtf8("maxSizeOfNormalizedHTMLFileComboBox"));

        gridLayout_2->addWidget(maxSizeOfNormalizedHTMLFileComboBox, 7, 2, 1, 1);

        maxSizeOfScriptFileToNormalizeCheckBox = new QCheckBox(scrollAreaWidgetContents);
        maxSizeOfScriptFileToNormalizeCheckBox->setObjectName(QString::fromUtf8("maxSizeOfScriptFileToNormalizeCheckBox"));

        gridLayout_2->addWidget(maxSizeOfScriptFileToNormalizeCheckBox, 8, 0, 1, 1);

        maxSizeOfScriptFileToNormalizeSpinBox = new QSpinBox(scrollAreaWidgetContents);
        maxSizeOfScriptFileToNormalizeSpinBox->setObjectName(QString::fromUtf8("maxSizeOfScriptFileToNormalizeSpinBox"));
        maxSizeOfScriptFileToNormalizeSpinBox->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        maxSizeOfScriptFileToNormalizeSpinBox->setMinimum(1);
        maxSizeOfScriptFileToNormalizeSpinBox->setMaximum(999);

        gridLayout_2->addWidget(maxSizeOfScriptFileToNormalizeSpinBox, 8, 1, 1, 1);

        maxSizeOfScriptFileToNormalizeComboBox = new QComboBox(scrollAreaWidgetContents);
        maxSizeOfScriptFileToNormalizeComboBox->addItem(QString());
        maxSizeOfScriptFileToNormalizeComboBox->addItem(QString());
        maxSizeOfScriptFileToNormalizeComboBox->addItem(QString());
        maxSizeOfScriptFileToNormalizeComboBox->addItem(QString());
        maxSizeOfScriptFileToNormalizeComboBox->setObjectName(QString::fromUtf8("maxSizeOfScriptFileToNormalizeComboBox"));

        gridLayout_2->addWidget(maxSizeOfScriptFileToNormalizeComboBox, 8, 2, 1, 1);

        maxSizeZipToTypeReanalzeCheckBox = new QCheckBox(scrollAreaWidgetContents);
        maxSizeZipToTypeReanalzeCheckBox->setObjectName(QString::fromUtf8("maxSizeZipToTypeReanalzeCheckBox"));

        gridLayout_2->addWidget(maxSizeZipToTypeReanalzeCheckBox, 9, 0, 1, 1);

        maxSizeZipToTypeReanalzeSpinBox = new QSpinBox(scrollAreaWidgetContents);
        maxSizeZipToTypeReanalzeSpinBox->setObjectName(QString::fromUtf8("maxSizeZipToTypeReanalzeSpinBox"));
        maxSizeZipToTypeReanalzeSpinBox->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        maxSizeZipToTypeReanalzeSpinBox->setMinimum(1);
        maxSizeZipToTypeReanalzeSpinBox->setMaximum(999);

        gridLayout_2->addWidget(maxSizeZipToTypeReanalzeSpinBox, 9, 1, 1, 1);

        maxSizeZipToTypeReanalzeComboBox = new QComboBox(scrollAreaWidgetContents);
        maxSizeZipToTypeReanalzeComboBox->addItem(QString());
        maxSizeZipToTypeReanalzeComboBox->addItem(QString());
        maxSizeZipToTypeReanalzeComboBox->addItem(QString());
        maxSizeZipToTypeReanalzeComboBox->addItem(QString());
        maxSizeZipToTypeReanalzeComboBox->setObjectName(QString::fromUtf8("maxSizeZipToTypeReanalzeComboBox"));

        gridLayout_2->addWidget(maxSizeZipToTypeReanalzeComboBox, 9, 2, 1, 1);

        maxNumberOfPartitionsInDiskImageCheckBox = new QCheckBox(scrollAreaWidgetContents);
        maxNumberOfPartitionsInDiskImageCheckBox->setObjectName(QString::fromUtf8("maxNumberOfPartitionsInDiskImageCheckBox"));

        gridLayout_2->addWidget(maxNumberOfPartitionsInDiskImageCheckBox, 10, 0, 1, 1);

        maxNumberOfPartitionsInDiskImageSpinBox = new QSpinBox(scrollAreaWidgetContents);
        maxNumberOfPartitionsInDiskImageSpinBox->setObjectName(QString::fromUtf8("maxNumberOfPartitionsInDiskImageSpinBox"));
        maxNumberOfPartitionsInDiskImageSpinBox->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        maxNumberOfPartitionsInDiskImageSpinBox->setMinimum(1);
        maxNumberOfPartitionsInDiskImageSpinBox->setMaximum(999);

        gridLayout_2->addWidget(maxNumberOfPartitionsInDiskImageSpinBox, 10, 1, 1, 1);

        maxNumberOfPartitionsInDiskImageComboBox = new QComboBox(scrollAreaWidgetContents);
        maxNumberOfPartitionsInDiskImageComboBox->addItem(QString());
        maxNumberOfPartitionsInDiskImageComboBox->addItem(QString());
        maxNumberOfPartitionsInDiskImageComboBox->addItem(QString());
        maxNumberOfPartitionsInDiskImageComboBox->addItem(QString());
        maxNumberOfPartitionsInDiskImageComboBox->setObjectName(QString::fromUtf8("maxNumberOfPartitionsInDiskImageComboBox"));

        gridLayout_2->addWidget(maxNumberOfPartitionsInDiskImageComboBox, 10, 2, 1, 1);

        maxNumberOfIconsInPEFileCheckBox = new QCheckBox(scrollAreaWidgetContents);
        maxNumberOfIconsInPEFileCheckBox->setObjectName(QString::fromUtf8("maxNumberOfIconsInPEFileCheckBox"));

        gridLayout_2->addWidget(maxNumberOfIconsInPEFileCheckBox, 11, 0, 1, 1);

        maxNumberOfIconsInPEFileSpinBox = new QSpinBox(scrollAreaWidgetContents);
        maxNumberOfIconsInPEFileSpinBox->setObjectName(QString::fromUtf8("maxNumberOfIconsInPEFileSpinBox"));
        maxNumberOfIconsInPEFileSpinBox->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        maxNumberOfIconsInPEFileSpinBox->setMinimum(1);
        maxNumberOfIconsInPEFileSpinBox->setMaximum(999);

        gridLayout_2->addWidget(maxNumberOfIconsInPEFileSpinBox, 11, 1, 1, 1);

        maxNumberOfIconsInPEFileComboBox = new QComboBox(scrollAreaWidgetContents);
        maxNumberOfIconsInPEFileComboBox->addItem(QString());
        maxNumberOfIconsInPEFileComboBox->addItem(QString());
        maxNumberOfIconsInPEFileComboBox->addItem(QString());
        maxNumberOfIconsInPEFileComboBox->addItem(QString());
        maxNumberOfIconsInPEFileComboBox->setObjectName(QString::fromUtf8("maxNumberOfIconsInPEFileComboBox"));

        gridLayout_2->addWidget(maxNumberOfIconsInPEFileComboBox, 11, 2, 1, 1);

        numberOfSecondsToWaitForResponseCheckBox = new QCheckBox(scrollAreaWidgetContents);
        numberOfSecondsToWaitForResponseCheckBox->setObjectName(QString::fromUtf8("numberOfSecondsToWaitForResponseCheckBox"));

        gridLayout_2->addWidget(numberOfSecondsToWaitForResponseCheckBox, 12, 0, 1, 1);

        numberOfSecondsToWaitForResponseSpinBox = new QSpinBox(scrollAreaWidgetContents);
        numberOfSecondsToWaitForResponseSpinBox->setObjectName(QString::fromUtf8("numberOfSecondsToWaitForResponseSpinBox"));
        numberOfSecondsToWaitForResponseSpinBox->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        numberOfSecondsToWaitForResponseSpinBox->setMinimum(1);
        numberOfSecondsToWaitForResponseSpinBox->setMaximum(999);

        gridLayout_2->addWidget(numberOfSecondsToWaitForResponseSpinBox, 12, 1, 1, 1);

        scrollArea->setWidget(scrollAreaWidgetContents);

        gridLayout->addWidget(scrollArea, 0, 0, 1, 1);


        retranslateUi(scanLimitsTab);

        QMetaObject::connectSlotsByName(scanLimitsTab);
    } // setupUi

    void retranslateUi(QWidget *scanLimitsTab)
    {
        scanLimitsTab->setWindowTitle(QCoreApplication::translate("scanLimitsTab", "Form", nullptr));
        filesLargerThanThisCheckBox->setText(QCoreApplication::translate("scanLimitsTab", "Files larger than this will be skipped and assumed clean", nullptr));
        filesLargerThanThisComboBox->setItemText(0, QString());
        filesLargerThanThisComboBox->setItemText(1, QCoreApplication::translate("scanLimitsTab", "K", nullptr));
        filesLargerThanThisComboBox->setItemText(2, QCoreApplication::translate("scanLimitsTab", "M", nullptr));
        filesLargerThanThisComboBox->setItemText(3, QCoreApplication::translate("scanLimitsTab", "G", nullptr));

        maxAmountForContainerCheckBox->setText(QCoreApplication::translate("scanLimitsTab", "The maximum amount of data to scan for each container file", nullptr));
        maxAmountForContainerComboBox->setItemText(0, QString());
        maxAmountForContainerComboBox->setItemText(1, QCoreApplication::translate("scanLimitsTab", "K", nullptr));
        maxAmountForContainerComboBox->setItemText(2, QCoreApplication::translate("scanLimitsTab", "M", nullptr));
        maxAmountForContainerComboBox->setItemText(3, QCoreApplication::translate("scanLimitsTab", "G", nullptr));

        maxNumberForContainerCheckBox->setText(QCoreApplication::translate("scanLimitsTab", "The maximum number of files to scan for each container file", nullptr));
        maxNumberForContainerComboBox->setItemText(0, QString());
        maxNumberForContainerComboBox->setItemText(1, QCoreApplication::translate("scanLimitsTab", "K", nullptr));
        maxNumberForContainerComboBox->setItemText(2, QCoreApplication::translate("scanLimitsTab", "M", nullptr));
        maxNumberForContainerComboBox->setItemText(3, QCoreApplication::translate("scanLimitsTab", "G", nullptr));

        maxArchiveRecursionForContainerCheckBox->setText(QCoreApplication::translate("scanLimitsTab", "Maximum archive recursion level for container file", nullptr));
        maxArchiveRecursionForContainerComboBox->setItemText(0, QString());
        maxArchiveRecursionForContainerComboBox->setItemText(1, QCoreApplication::translate("scanLimitsTab", "K", nullptr));
        maxArchiveRecursionForContainerComboBox->setItemText(2, QCoreApplication::translate("scanLimitsTab", "M", nullptr));
        maxArchiveRecursionForContainerComboBox->setItemText(3, QCoreApplication::translate("scanLimitsTab", "G", nullptr));

        maxDirRecursionLevelCheckBox->setText(QCoreApplication::translate("scanLimitsTab", "Maximum directory recursion level", nullptr));
        maxDirRecursionLevelComboBox->setItemText(0, QString());
        maxDirRecursionLevelComboBox->setItemText(1, QCoreApplication::translate("scanLimitsTab", "K", nullptr));
        maxDirRecursionLevelComboBox->setItemText(2, QCoreApplication::translate("scanLimitsTab", "M", nullptr));
        maxDirRecursionLevelComboBox->setItemText(3, QCoreApplication::translate("scanLimitsTab", "G", nullptr));

        maxSizeFileForPECheckBox->setText(QCoreApplication::translate("scanLimitsTab", "Maximum size file to check for embedded PE", nullptr));
        maxSizeFileForPEComboBox->setItemText(0, QString());
        maxSizeFileForPEComboBox->setItemText(1, QCoreApplication::translate("scanLimitsTab", "K", nullptr));
        maxSizeFileForPEComboBox->setItemText(2, QCoreApplication::translate("scanLimitsTab", "M", nullptr));
        maxSizeFileForPEComboBox->setItemText(3, QCoreApplication::translate("scanLimitsTab", "G", nullptr));

        maxSizeHTMLFileToNormalizeCheckBox->setText(QCoreApplication::translate("scanLimitsTab", "Maximum size of HTML file to normalize", nullptr));
        maxSizeHTMLFileToNormalizeComboBox->setItemText(0, QString());
        maxSizeHTMLFileToNormalizeComboBox->setItemText(1, QCoreApplication::translate("scanLimitsTab", "K", nullptr));
        maxSizeHTMLFileToNormalizeComboBox->setItemText(2, QCoreApplication::translate("scanLimitsTab", "M", nullptr));
        maxSizeHTMLFileToNormalizeComboBox->setItemText(3, QCoreApplication::translate("scanLimitsTab", "G", nullptr));

        maxSizeOfNormalizedHTMLFileCheckBox->setText(QCoreApplication::translate("scanLimitsTab", "Maximum size of normalized HTML file to scan", nullptr));
        maxSizeOfNormalizedHTMLFileComboBox->setItemText(0, QString());
        maxSizeOfNormalizedHTMLFileComboBox->setItemText(1, QCoreApplication::translate("scanLimitsTab", "K", nullptr));
        maxSizeOfNormalizedHTMLFileComboBox->setItemText(2, QCoreApplication::translate("scanLimitsTab", "M", nullptr));
        maxSizeOfNormalizedHTMLFileComboBox->setItemText(3, QCoreApplication::translate("scanLimitsTab", "G", nullptr));

        maxSizeOfScriptFileToNormalizeCheckBox->setText(QCoreApplication::translate("scanLimitsTab", "Maximum size of script file to normalize", nullptr));
        maxSizeOfScriptFileToNormalizeComboBox->setItemText(0, QString());
        maxSizeOfScriptFileToNormalizeComboBox->setItemText(1, QCoreApplication::translate("scanLimitsTab", "K", nullptr));
        maxSizeOfScriptFileToNormalizeComboBox->setItemText(2, QCoreApplication::translate("scanLimitsTab", "M", nullptr));
        maxSizeOfScriptFileToNormalizeComboBox->setItemText(3, QCoreApplication::translate("scanLimitsTab", "G", nullptr));

        maxSizeZipToTypeReanalzeCheckBox->setText(QCoreApplication::translate("scanLimitsTab", "Maximum size zip to type reanalyze", nullptr));
        maxSizeZipToTypeReanalzeComboBox->setItemText(0, QString());
        maxSizeZipToTypeReanalzeComboBox->setItemText(1, QCoreApplication::translate("scanLimitsTab", "K", nullptr));
        maxSizeZipToTypeReanalzeComboBox->setItemText(2, QCoreApplication::translate("scanLimitsTab", "M", nullptr));
        maxSizeZipToTypeReanalzeComboBox->setItemText(3, QCoreApplication::translate("scanLimitsTab", "G", nullptr));

        maxNumberOfPartitionsInDiskImageCheckBox->setText(QCoreApplication::translate("scanLimitsTab", "Maximum number of partitions in disk image to be scanned", nullptr));
        maxNumberOfPartitionsInDiskImageComboBox->setItemText(0, QString());
        maxNumberOfPartitionsInDiskImageComboBox->setItemText(1, QCoreApplication::translate("scanLimitsTab", "K", nullptr));
        maxNumberOfPartitionsInDiskImageComboBox->setItemText(2, QCoreApplication::translate("scanLimitsTab", "M", nullptr));
        maxNumberOfPartitionsInDiskImageComboBox->setItemText(3, QCoreApplication::translate("scanLimitsTab", "G", nullptr));

        maxNumberOfIconsInPEFileCheckBox->setText(QCoreApplication::translate("scanLimitsTab", "Maximum number of icons in PE file to be scanned", nullptr));
        maxNumberOfIconsInPEFileComboBox->setItemText(0, QString());
        maxNumberOfIconsInPEFileComboBox->setItemText(1, QCoreApplication::translate("scanLimitsTab", "K", nullptr));
        maxNumberOfIconsInPEFileComboBox->setItemText(2, QCoreApplication::translate("scanLimitsTab", "M", nullptr));
        maxNumberOfIconsInPEFileComboBox->setItemText(3, QCoreApplication::translate("scanLimitsTab", "G", nullptr));

        numberOfSecondsToWaitForResponseCheckBox->setText(QCoreApplication::translate("scanLimitsTab", "Number of seconds to wait for waiting a response back from the stats server", nullptr));
    } // retranslateUi

};

namespace Ui {
    class scanLimitsTab: public Ui_scanLimitsTab {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_SCANLIMITSTAB_H
