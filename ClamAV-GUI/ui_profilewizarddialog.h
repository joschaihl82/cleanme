/********************************************************************************
** Form generated from reading UI file 'profilewizarddialog.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_PROFILEWIZARDDIALOG_H
#define UI_PROFILEWIZARDDIALOG_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDialog>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QRadioButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QStackedWidget>
#include <QtWidgets/QTextEdit>
#include <QtWidgets/QTreeView>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_ProfileWizardDialog
{
public:
    QGridLayout *gridLayout_4;
    QFrame *frame;
    QHBoxLayout *horizontalLayout_2;
    QLabel *label_2;
    QLabel *label_3;
    QSpacerItem *horizontalSpacer_3;
    QPushButton *previousButton;
    QPushButton *nextButton;
    QPushButton *createButton;
    QPushButton *cancelButton;
    QStackedWidget *stackedWidget;
    QWidget *wizardPage_1;
    QGridLayout *gridLayout_2;
    QTextEdit *introductionTextLabel;
    QWidget *wizardPage_2;
    QGridLayout *gridLayout_3;
    QLabel *profileNameLabel;
    QLineEdit *profileNameLineEdit;
    QSpacerItem *verticalSpacer;
    QLabel *descriptionsLabel;
    QWidget *wizardPage_3;
    QGridLayout *gridLayout_14;
    QFrame *frame_2;
    QGridLayout *gridLayout_13;
    QGridLayout *gridLayout_15;
    QLabel *virusFoundLabel;
    QComboBox *virusFoundComboBox;
    QSpacerItem *horizontalSpacer_6;
    QCheckBox *recursivCheckBox;
    QCheckBox *showHiddenDirsCheckBox;
    QTreeView *treeView;
    QFrame *deviceFrame;
    QGridLayout *gridLayout_7;
    QSpacerItem *verticalSpacer_5;
    QFrame *pathFrame;
    QGridLayout *gridLayout_9;
    QPushButton *homePathButton;
    QLabel *pathLabel;
    QPushButton *basePathButton;
    QWidget *wizardPage_4;
    QGridLayout *gridLayout;
    QLabel *availableOptionsLabel;
    QHBoxLayout *horizontalLayout;
    QLabel *label;
    QSpacerItem *horizontalSpacer_2;
    QScrollArea *scrollArea_2;
    QWidget *scrollAreaWidgetContents_2;
    QHBoxLayout *horizontalLayout_6;
    QVBoxLayout *optionLayout;
    QWidget *wizardPage_5;
    QGridLayout *gridLayout_5;
    QSpacerItem *verticalSpacer_2;
    QFrame *ffsFrame;
    QHBoxLayout *horizontalLayout_12;
    QCheckBox *followFileSymlinksCheckBox;
    QComboBox *followFileSymlinksComboBox;
    QFrame *ssrtfFrame;
    QHBoxLayout *horizontalLayout_7;
    QCheckBox *scanReportToFileCheckBox;
    QLineEdit *scanReportToFileLineEdit;
    QPushButton *pwselectSCRFButton;
    QFrame *fdsFrame;
    QHBoxLayout *horizontalLayout_11;
    QCheckBox *followDirectorySymlinksCheckBox;
    QComboBox *followDirectorySymlinksComboBox;
    QFrame *lvdFrame;
    QHBoxLayout *horizontalLayout_5;
    QCheckBox *loadVirusDatabaseCheckBox;
    QLineEdit *loadVirusDatabaseLineEdit;
    QPushButton *pwselectLVDButton;
    QFrame *sfffFrame;
    QHBoxLayout *horizontalLayout_8;
    QCheckBox *scanFilesFromFileCheckBox;
    QLineEdit *scanFilesFromFileLineEdit;
    QPushButton *pwselectSFFButton;
    QFrame *frame_x;
    QHBoxLayout *horizontalLayout_3;
    QLabel *label_4;
    QFrame *ctfidFrame;
    QHBoxLayout *horizontalLayout_9;
    QCheckBox *tempFileCheckBox;
    QLineEdit *tempFilesLineEdit;
    QPushButton *pwselectTFButton;
    QFrame *cifidFrame;
    QHBoxLayout *horizontalLayout_13;
    QCheckBox *copyDirectoryCheckBox;
    QLineEdit *copyDirectoryLineEdit;
    QPushButton *pwselectCFButton;
    QFrame *mifidFrame;
    QHBoxLayout *horizontalLayout_10;
    QCheckBox *moveDirectoryCheckBox;
    QLineEdit *moveDirectoryLineEdit;
    QPushButton *pwselectMDButton;
    QWidget *wizardPage_6;
    QGridLayout *gridLayout_6;
    QHBoxLayout *horizontalLayout_4;
    QLabel *label_5;
    QSpacerItem *horizontalSpacer_5;
    QScrollArea *scrollArea;
    QWidget *scrollAreaWidgetContents;
    QVBoxLayout *verticalLayout;
    QFrame *limitFrame_1;
    QGridLayout *gridLayout_16;
    QCheckBox *pwfilesLargerThanThisCheckBox;
    QSpacerItem *horizontalSpacer_4;
    QSpinBox *pwfilesLargerThanThisSpinBox;
    QComboBox *pwfilesLargerThanThisComboBox;
    QFrame *limitFrame_2;
    QGridLayout *gridLayout_17;
    QComboBox *pwmaxAmountForContainerComboBox;
    QSpinBox *pwmaxAmountForContainerSpinBox;
    QCheckBox *pwmaxAmountForContainerCheckBox;
    QSpacerItem *horizontalSpacer_7;
    QFrame *limitFrame_3;
    QHBoxLayout *horizontalLayout_14;
    QCheckBox *pwmaxNumberForContainerCheckBox;
    QSpacerItem *horizontalSpacer;
    QSpinBox *pwmaxNumberForContainerSpinBox;
    QComboBox *pwmaxNumberForContainerComboBox;
    QFrame *limitFrame_4;
    QHBoxLayout *horizontalLayout_15;
    QCheckBox *pwmaxArchiveRecursionForContainerCheckBox;
    QSpacerItem *horizontalSpacer_8;
    QSpinBox *pwmaxArchiveRecursionForContainerSpinBox;
    QComboBox *pwmaxArchiveRecursionForContainerComboBox;
    QFrame *limitFrame_5;
    QHBoxLayout *horizontalLayout_16;
    QCheckBox *pwmaxDirRecursionLevelCheckBox;
    QSpacerItem *horizontalSpacer_9;
    QSpinBox *pwmaxDirRecursionLevelSpinBox;
    QComboBox *pwmaxDirRecursionLevelComboBox;
    QFrame *limitFrame_6;
    QHBoxLayout *horizontalLayout_17;
    QCheckBox *pwmaxSizeFileForPECheckBox;
    QSpacerItem *horizontalSpacer_10;
    QSpinBox *pwmaxSizeFileForPESpinBox;
    QComboBox *pwmaxSizeFileForPEComboBox;
    QFrame *limitFrame_7;
    QHBoxLayout *horizontalLayout_18;
    QCheckBox *pwmaxSizeHTMLFileToNormalizeCheckBox;
    QSpacerItem *horizontalSpacer_11;
    QSpinBox *pwmaxSizeHTMLFileToNormalizeSpinBox;
    QComboBox *pwmaxSizeHTMLFileToNormalizeComboBox;
    QFrame *limitFrame_8;
    QHBoxLayout *horizontalLayout_19;
    QCheckBox *pwmaxSizeOfNormalizedHTMLFileCheckBox;
    QSpacerItem *horizontalSpacer_12;
    QSpinBox *pwmaxSizeOfNormalizedHTMLFileSpinBox;
    QComboBox *pwmaxSizeOfNormalizedHTMLFileComboBox;
    QFrame *limitFrame_9;
    QHBoxLayout *horizontalLayout_20;
    QCheckBox *pwmaxSizeOfScriptFileToNormalizeCheckBox;
    QSpacerItem *horizontalSpacer_13;
    QSpinBox *pwmaxSizeOfScriptFileToNormalizeSpinBox;
    QComboBox *pwmaxSizeOfScriptFileToNormalizeComboBox;
    QFrame *limitFrame_10;
    QHBoxLayout *horizontalLayout_21;
    QCheckBox *pwmaxSizeZipToTypeReanalzeCheckBox;
    QSpacerItem *horizontalSpacer_14;
    QSpinBox *pwmaxSizeZipToTypeReanalzeSpinBox;
    QComboBox *pwmaxSizeZipToTypeReanalzeComboBox;
    QFrame *limitFrame_11;
    QHBoxLayout *horizontalLayout_22;
    QCheckBox *pwmaxNumberOfPartitionsInDiskImageCheckBox;
    QSpacerItem *horizontalSpacer_15;
    QSpinBox *pwmaxNumberOfPartitionsInDiskImageSpinBox;
    QComboBox *pwmaxNumberOfPartitionsInDiskImageComboBox;
    QFrame *limitFrame_12;
    QHBoxLayout *horizontalLayout_23;
    QCheckBox *pwmaxNumberOfIconsInPEFileCheckBox;
    QSpacerItem *horizontalSpacer_16;
    QSpinBox *pwmaxNumberOfIconsInPEFileSpinBox;
    QComboBox *pwmaxNumberOfIconsInPEFileComboBox;
    QFrame *limitFrame_13;
    QHBoxLayout *horizontalLayout_24;
    QCheckBox *pwnumberOfSecondsForResponseCheckBox;
    QSpacerItem *horizontalSpacer_17;
    QSpinBox *pwnumberOfSecondsForResponseSpinBox;
    QFrame *limitFrame_14;
    QHBoxLayout *horizontalLayout_25;
    QCheckBox *pwBytecodeTimeoutCheckBox;
    QSpacerItem *horizontalSpacer_18;
    QSpinBox *pwBytecodeTimeoutSpinBox;
    QFrame *limitFrame_15;
    QHBoxLayout *horizontalLayout_26;
    QCheckBox *pwExecutionStatisticsCheckBox;
    QSpacerItem *horizontalSpacer_19;
    QComboBox *pwExecutionStatisticsComboBox;
    QFrame *limitFrame_16;
    QHBoxLayout *horizontalLayout_27;
    QCheckBox *pwstructuredSSNFormatCheckBox;
    QSpacerItem *horizontalSpacer_20;
    QComboBox *pwStructuredSSNFormatComboBox;
    QFrame *limitFrame_17;
    QHBoxLayout *horizontalLayout_28;
    QCheckBox *pwStructuredSSNCountCheckBox;
    QSpacerItem *horizontalSpacer_21;
    QSpinBox *pwStructuredSSNCountSpinBox;
    QFrame *limitFrame_18;
    QHBoxLayout *horizontalLayout_29;
    QCheckBox *pwStructuredCCCountCheckBox;
    QSpacerItem *horizontalSpacer_22;
    QSpinBox *pwStructuredCCCountSpinBox;
    QFrame *limitFrame_19;
    QHBoxLayout *horizontalLayout_30;
    QCheckBox *pwStructuredCCModeCheckBox;
    QSpacerItem *horizontalSpacer_23;
    QComboBox *pwStructuredCCModeComboBox;
    QFrame *limitFrame_20;
    QHBoxLayout *horizontalLayout_31;
    QCheckBox *pwMaxScanTimeCheckBox;
    QSpacerItem *horizontalSpacer_24;
    QSpinBox *pwMaxScanTimeSpinBox;
    QFrame *limitFrame_21;
    QHBoxLayout *horizontalLayout_32;
    QCheckBox *pwMaxRecursionHWP3CheckBox;
    QSpacerItem *horizontalSpacer_25;
    QSpinBox *pwMaxRecursionHWP3SpinBox;
    QFrame *limitFrame_22;
    QHBoxLayout *horizontalLayout_33;
    QCheckBox *pwMaxCallsPCREMatchFunctionCheckBox;
    QSpacerItem *horizontalSpacer_26;
    QSpinBox *pwMaxCallsPCREMatchFunctionSpinBox;
    QFrame *limitFrame_23;
    QHBoxLayout *horizontalLayout_34;
    QCheckBox *pwMaxRecursionCallsPCREMatchFunctionCheckBox;
    QSpacerItem *horizontalSpacer_27;
    QSpinBox *pwMaxRecursionCallsPCREMatchFunctionCpinBox;
    QFrame *limitFrame_24;
    QHBoxLayout *horizontalLayout_35;
    QCheckBox *pwMaxPCREFileSizeCheckBox;
    QSpacerItem *horizontalSpacer_28;
    QSpinBox *pwMaxPCREFileSizeSpinBox;
    QComboBox *pwMaxPCREFileSizeComboBox;
    QFrame *limitFrame_25;
    QHBoxLayout *horizontalLayout_36;
    QCheckBox *pwdatabaseOutdatedCheckbox;
    QSpacerItem *horizontalSpacer_29;
    QSpinBox *pwdatabaseOutdatedSpinBox;
    QWidget *wizardPage_7;
    QGridLayout *gridLayout_12;
    QFrame *frame04;
    QHBoxLayout *horizontalLayout_40;
    QCheckBox *pwonlyScanDirCheckBox;
    QLineEdit *pwonlyScanDirLineEdit;
    QFrame *frame03;
    QHBoxLayout *horizontalLayout_39;
    QCheckBox *pwonlyScanFileNameCheckBox;
    QLineEdit *pwonlyScanFileNameLineEdit;
    QFrame *frame_3;
    QGridLayout *gridLayout_10;
    QFrame *pwPUAFrame;
    QGridLayout *gridLayout_11;
    QRadioButton *pwloadPUAPWToolRadioButton;
    QRadioButton *pwloadPUANetToolSpyRadioButton;
    QRadioButton *pwloadPUANetToolRadioButton;
    QRadioButton *pwloadPUAIRCRadioButton;
    QRadioButton *pwloadPUARATRadioButton;
    QRadioButton *pwloadPUAP2PRadioButton;
    QRadioButton *pwloadPUAServerRadioButton;
    QRadioButton *pwloadPUAScriptRadioButton;
    QRadioButton *pwloadPUAPackedRadioButon;
    QRadioButton *pwloadPUAAndrRadioButton;
    QRadioButton *pwloadPUAJavaRadioButton;
    QRadioButton *pwloadPUAOsxRadioButton;
    QRadioButton *pwloadPUAToolRadioButton;
    QRadioButton *pwloadPUAUnixRadioButton;
    QRadioButton *pwloadPUAWinRadioButton;
    QCheckBox *pwenablePUACheckBox;
    QFrame *frame01;
    QHBoxLayout *horizontalLayout_37;
    QCheckBox *pwdontScanFileNameCheckBox;
    QLineEdit *pwdontScanFileNameLineEdit;
    QFrame *frame02;
    QHBoxLayout *horizontalLayout_38;
    QCheckBox *pwdontScanDirCheckBox;
    QLineEdit *pwdontScanDirLineEdit;

    void setupUi(QDialog *ProfileWizardDialog)
    {
        if (ProfileWizardDialog->objectName().isEmpty())
            ProfileWizardDialog->setObjectName(QString::fromUtf8("ProfileWizardDialog"));
        ProfileWizardDialog->resize(828, 706);
        QSizePolicy sizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(ProfileWizardDialog->sizePolicy().hasHeightForWidth());
        ProfileWizardDialog->setSizePolicy(sizePolicy);
        ProfileWizardDialog->setMinimumSize(QSize(0, 0));
        gridLayout_4 = new QGridLayout(ProfileWizardDialog);
        gridLayout_4->setObjectName(QString::fromUtf8("gridLayout_4"));
        frame = new QFrame(ProfileWizardDialog);
        frame->setObjectName(QString::fromUtf8("frame"));
        frame->setMinimumSize(QSize(0, 100));
        frame->setFrameShape(QFrame::WinPanel);
        frame->setFrameShadow(QFrame::Raised);
        horizontalLayout_2 = new QHBoxLayout(frame);
        horizontalLayout_2->setObjectName(QString::fromUtf8("horizontalLayout_2"));
        label_2 = new QLabel(frame);
        label_2->setObjectName(QString::fromUtf8("label_2"));
        label_2->setMinimumSize(QSize(0, 0));
        label_2->setPixmap(QPixmap(QString::fromUtf8(":/icons/icons/wizard.png")));

        horizontalLayout_2->addWidget(label_2);

        label_3 = new QLabel(frame);
        label_3->setObjectName(QString::fromUtf8("label_3"));
        QFont font;
        font.setPointSize(19);
        font.setBold(true);
        label_3->setFont(font);

        horizontalLayout_2->addWidget(label_3);

        horizontalSpacer_3 = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_2->addItem(horizontalSpacer_3);


        gridLayout_4->addWidget(frame, 0, 0, 1, 7);

        previousButton = new QPushButton(ProfileWizardDialog);
        previousButton->setObjectName(QString::fromUtf8("previousButton"));
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/icons/icons/back.png"), QSize(), QIcon::Normal, QIcon::Off);
        previousButton->setIcon(icon);
        previousButton->setIconSize(QSize(22, 22));

        gridLayout_4->addWidget(previousButton, 2, 0, 1, 1);

        nextButton = new QPushButton(ProfileWizardDialog);
        nextButton->setObjectName(QString::fromUtf8("nextButton"));
        nextButton->setLayoutDirection(Qt::LeftToRight);
        QIcon icon1;
        icon1.addFile(QString::fromUtf8(":/icons/icons/next.png"), QSize(), QIcon::Normal, QIcon::Off);
        nextButton->setIcon(icon1);
        nextButton->setIconSize(QSize(22, 22));

        gridLayout_4->addWidget(nextButton, 2, 1, 1, 1);

        createButton = new QPushButton(ProfileWizardDialog);
        createButton->setObjectName(QString::fromUtf8("createButton"));
        createButton->setEnabled(false);
        QIcon icon2;
        icon2.addFile(QString::fromUtf8(":/icons/icons/create.png"), QSize(), QIcon::Normal, QIcon::Off);
        createButton->setIcon(icon2);
        createButton->setIconSize(QSize(22, 22));

        gridLayout_4->addWidget(createButton, 2, 6, 1, 1);

        cancelButton = new QPushButton(ProfileWizardDialog);
        cancelButton->setObjectName(QString::fromUtf8("cancelButton"));
        QIcon icon3;
        icon3.addFile(QString::fromUtf8(":/icons/icons/cancel.png"), QSize(), QIcon::Normal, QIcon::Off);
        cancelButton->setIcon(icon3);
        cancelButton->setIconSize(QSize(22, 22));

        gridLayout_4->addWidget(cancelButton, 2, 5, 1, 1);

        stackedWidget = new QStackedWidget(ProfileWizardDialog);
        stackedWidget->setObjectName(QString::fromUtf8("stackedWidget"));
        wizardPage_1 = new QWidget();
        wizardPage_1->setObjectName(QString::fromUtf8("wizardPage_1"));
        gridLayout_2 = new QGridLayout(wizardPage_1);
        gridLayout_2->setObjectName(QString::fromUtf8("gridLayout_2"));
        introductionTextLabel = new QTextEdit(wizardPage_1);
        introductionTextLabel->setObjectName(QString::fromUtf8("introductionTextLabel"));
        QFont font1;
        font1.setPointSize(13);
        introductionTextLabel->setFont(font1);
        introductionTextLabel->setReadOnly(true);

        gridLayout_2->addWidget(introductionTextLabel, 0, 0, 1, 2);

        stackedWidget->addWidget(wizardPage_1);
        wizardPage_2 = new QWidget();
        wizardPage_2->setObjectName(QString::fromUtf8("wizardPage_2"));
        gridLayout_3 = new QGridLayout(wizardPage_2);
        gridLayout_3->setObjectName(QString::fromUtf8("gridLayout_3"));
        profileNameLabel = new QLabel(wizardPage_2);
        profileNameLabel->setObjectName(QString::fromUtf8("profileNameLabel"));
        profileNameLabel->setMaximumSize(QSize(100, 16777215));
        profileNameLabel->setFont(font1);

        gridLayout_3->addWidget(profileNameLabel, 1, 0, 1, 1);

        profileNameLineEdit = new QLineEdit(wizardPage_2);
        profileNameLineEdit->setObjectName(QString::fromUtf8("profileNameLineEdit"));

        gridLayout_3->addWidget(profileNameLineEdit, 1, 1, 1, 2);

        verticalSpacer = new QSpacerItem(20, 192, QSizePolicy::Minimum, QSizePolicy::Expanding);

        gridLayout_3->addItem(verticalSpacer, 2, 1, 1, 1);

        descriptionsLabel = new QLabel(wizardPage_2);
        descriptionsLabel->setObjectName(QString::fromUtf8("descriptionsLabel"));
        QFont font2;
        font2.setPointSize(13);
        font2.setBold(false);
        font2.setItalic(false);
        descriptionsLabel->setFont(font2);

        gridLayout_3->addWidget(descriptionsLabel, 0, 0, 1, 3);

        stackedWidget->addWidget(wizardPage_2);
        wizardPage_3 = new QWidget();
        wizardPage_3->setObjectName(QString::fromUtf8("wizardPage_3"));
        gridLayout_14 = new QGridLayout(wizardPage_3);
        gridLayout_14->setObjectName(QString::fromUtf8("gridLayout_14"));
        frame_2 = new QFrame(wizardPage_3);
        frame_2->setObjectName(QString::fromUtf8("frame_2"));
        frame_2->setFrameShape(QFrame::StyledPanel);
        frame_2->setFrameShadow(QFrame::Raised);
        gridLayout_13 = new QGridLayout(frame_2);
        gridLayout_13->setObjectName(QString::fromUtf8("gridLayout_13"));
        gridLayout_15 = new QGridLayout();
        gridLayout_15->setObjectName(QString::fromUtf8("gridLayout_15"));
        virusFoundLabel = new QLabel(frame_2);
        virusFoundLabel->setObjectName(QString::fromUtf8("virusFoundLabel"));

        gridLayout_15->addWidget(virusFoundLabel, 0, 0, 1, 1);

        virusFoundComboBox = new QComboBox(frame_2);
        virusFoundComboBox->addItem(QString());
        virusFoundComboBox->addItem(QString());
        virusFoundComboBox->addItem(QString());
        virusFoundComboBox->addItem(QString());
        virusFoundComboBox->setObjectName(QString::fromUtf8("virusFoundComboBox"));

        gridLayout_15->addWidget(virusFoundComboBox, 0, 1, 1, 1);

        horizontalSpacer_6 = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout_15->addItem(horizontalSpacer_6, 0, 3, 1, 1);

        recursivCheckBox = new QCheckBox(frame_2);
        recursivCheckBox->setObjectName(QString::fromUtf8("recursivCheckBox"));

        gridLayout_15->addWidget(recursivCheckBox, 1, 0, 1, 1);

        showHiddenDirsCheckBox = new QCheckBox(frame_2);
        showHiddenDirsCheckBox->setObjectName(QString::fromUtf8("showHiddenDirsCheckBox"));

        gridLayout_15->addWidget(showHiddenDirsCheckBox, 1, 1, 1, 1);


        gridLayout_13->addLayout(gridLayout_15, 0, 0, 2, 3);

        treeView = new QTreeView(frame_2);
        treeView->setObjectName(QString::fromUtf8("treeView"));
        treeView->setStyleSheet(QString::fromUtf8(""));
        treeView->setFrameShape(QFrame::Panel);
        treeView->header()->setVisible(false);

        gridLayout_13->addWidget(treeView, 2, 2, 1, 1);

        deviceFrame = new QFrame(frame_2);
        deviceFrame->setObjectName(QString::fromUtf8("deviceFrame"));
        deviceFrame->setMinimumSize(QSize(150, 0));
        deviceFrame->setMaximumSize(QSize(150, 16777215));
        deviceFrame->setFrameShape(QFrame::WinPanel);
        deviceFrame->setFrameShadow(QFrame::Sunken);
        gridLayout_7 = new QGridLayout(deviceFrame);
        gridLayout_7->setObjectName(QString::fromUtf8("gridLayout_7"));
        verticalSpacer_5 = new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding);

        gridLayout_7->addItem(verticalSpacer_5, 1, 0, 1, 1);

        pathFrame = new QFrame(deviceFrame);
        pathFrame->setObjectName(QString::fromUtf8("pathFrame"));
        pathFrame->setFrameShape(QFrame::NoFrame);
        pathFrame->setFrameShadow(QFrame::Plain);
        gridLayout_9 = new QGridLayout(pathFrame);
        gridLayout_9->setObjectName(QString::fromUtf8("gridLayout_9"));
        homePathButton = new QPushButton(pathFrame);
        homePathButton->setObjectName(QString::fromUtf8("homePathButton"));
        homePathButton->setLayoutDirection(Qt::LeftToRight);
        homePathButton->setStyleSheet(QString::fromUtf8("text-align:left"));
        QIcon icon4;
        icon4.addFile(QString::fromUtf8(":/icons/icons/homefolder.png"), QSize(), QIcon::Normal, QIcon::Off);
        homePathButton->setIcon(icon4);
        homePathButton->setIconSize(QSize(28, 28));
        homePathButton->setFlat(true);

        gridLayout_9->addWidget(homePathButton, 2, 0, 1, 1);

        pathLabel = new QLabel(pathFrame);
        pathLabel->setObjectName(QString::fromUtf8("pathLabel"));
        pathLabel->setMaximumSize(QSize(16777215, 30));
        pathLabel->setStyleSheet(QString::fromUtf8("background:#404040;color:white;padding:2px;border-radius:3px;"));

        gridLayout_9->addWidget(pathLabel, 0, 0, 1, 1);

        basePathButton = new QPushButton(pathFrame);
        basePathButton->setObjectName(QString::fromUtf8("basePathButton"));
        basePathButton->setStyleSheet(QString::fromUtf8("text-align:left"));
        QIcon icon5;
        icon5.addFile(QString::fromUtf8(":/icons/icons/basefolder.png"), QSize(), QIcon::Normal, QIcon::Off);
        basePathButton->setIcon(icon5);
        basePathButton->setIconSize(QSize(28, 28));
        basePathButton->setFlat(true);

        gridLayout_9->addWidget(basePathButton, 1, 0, 1, 1);


        gridLayout_7->addWidget(pathFrame, 0, 0, 1, 1);


        gridLayout_13->addWidget(deviceFrame, 2, 1, 1, 1);


        gridLayout_14->addWidget(frame_2, 0, 0, 1, 1);

        stackedWidget->addWidget(wizardPage_3);
        wizardPage_4 = new QWidget();
        wizardPage_4->setObjectName(QString::fromUtf8("wizardPage_4"));
        gridLayout = new QGridLayout(wizardPage_4);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        availableOptionsLabel = new QLabel(wizardPage_4);
        availableOptionsLabel->setObjectName(QString::fromUtf8("availableOptionsLabel"));

        gridLayout->addWidget(availableOptionsLabel, 1, 0, 1, 1);

        horizontalLayout = new QHBoxLayout();
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        label = new QLabel(wizardPage_4);
        label->setObjectName(QString::fromUtf8("label"));
        label->setMaximumSize(QSize(16777215, 16777215));
        QFont font3;
        font3.setPointSize(11);
        font3.setBold(true);
        label->setFont(font3);
        label->setStyleSheet(QString::fromUtf8("padding:3px"));
        label->setFrameShape(QFrame::NoFrame);
        label->setFrameShadow(QFrame::Sunken);

        horizontalLayout->addWidget(label);

        horizontalSpacer_2 = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout->addItem(horizontalSpacer_2);


        gridLayout->addLayout(horizontalLayout, 0, 0, 1, 2);

        scrollArea_2 = new QScrollArea(wizardPage_4);
        scrollArea_2->setObjectName(QString::fromUtf8("scrollArea_2"));
        scrollArea_2->setWidgetResizable(true);
        scrollAreaWidgetContents_2 = new QWidget();
        scrollAreaWidgetContents_2->setObjectName(QString::fromUtf8("scrollAreaWidgetContents_2"));
        scrollAreaWidgetContents_2->setGeometry(QRect(0, 0, 784, 469));
        horizontalLayout_6 = new QHBoxLayout(scrollAreaWidgetContents_2);
        horizontalLayout_6->setObjectName(QString::fromUtf8("horizontalLayout_6"));
        optionLayout = new QVBoxLayout();
        optionLayout->setObjectName(QString::fromUtf8("optionLayout"));

        horizontalLayout_6->addLayout(optionLayout);

        scrollArea_2->setWidget(scrollAreaWidgetContents_2);

        gridLayout->addWidget(scrollArea_2, 2, 0, 1, 1);

        stackedWidget->addWidget(wizardPage_4);
        wizardPage_5 = new QWidget();
        wizardPage_5->setObjectName(QString::fromUtf8("wizardPage_5"));
        gridLayout_5 = new QGridLayout(wizardPage_5);
        gridLayout_5->setObjectName(QString::fromUtf8("gridLayout_5"));
        verticalSpacer_2 = new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding);

        gridLayout_5->addItem(verticalSpacer_2, 11, 0, 1, 2);

        ffsFrame = new QFrame(wizardPage_5);
        ffsFrame->setObjectName(QString::fromUtf8("ffsFrame"));
        ffsFrame->setFrameShape(QFrame::NoFrame);
        ffsFrame->setFrameShadow(QFrame::Raised);
        horizontalLayout_12 = new QHBoxLayout(ffsFrame);
        horizontalLayout_12->setObjectName(QString::fromUtf8("horizontalLayout_12"));
        horizontalLayout_12->setContentsMargins(-1, 2, -1, 2);
        followFileSymlinksCheckBox = new QCheckBox(ffsFrame);
        followFileSymlinksCheckBox->setObjectName(QString::fromUtf8("followFileSymlinksCheckBox"));

        horizontalLayout_12->addWidget(followFileSymlinksCheckBox);

        followFileSymlinksComboBox = new QComboBox(ffsFrame);
        followFileSymlinksComboBox->addItem(QString());
        followFileSymlinksComboBox->addItem(QString());
        followFileSymlinksComboBox->addItem(QString());
        followFileSymlinksComboBox->setObjectName(QString::fromUtf8("followFileSymlinksComboBox"));
        followFileSymlinksComboBox->setAutoFillBackground(true);

        horizontalLayout_12->addWidget(followFileSymlinksComboBox);


        gridLayout_5->addWidget(ffsFrame, 10, 0, 1, 2);

        ssrtfFrame = new QFrame(wizardPage_5);
        ssrtfFrame->setObjectName(QString::fromUtf8("ssrtfFrame"));
        ssrtfFrame->setFrameShape(QFrame::NoFrame);
        ssrtfFrame->setFrameShadow(QFrame::Raised);
        horizontalLayout_7 = new QHBoxLayout(ssrtfFrame);
        horizontalLayout_7->setObjectName(QString::fromUtf8("horizontalLayout_7"));
        horizontalLayout_7->setContentsMargins(-1, 2, -1, 2);
        scanReportToFileCheckBox = new QCheckBox(ssrtfFrame);
        scanReportToFileCheckBox->setObjectName(QString::fromUtf8("scanReportToFileCheckBox"));

        horizontalLayout_7->addWidget(scanReportToFileCheckBox);

        scanReportToFileLineEdit = new QLineEdit(ssrtfFrame);
        scanReportToFileLineEdit->setObjectName(QString::fromUtf8("scanReportToFileLineEdit"));
        scanReportToFileLineEdit->setAutoFillBackground(true);
        scanReportToFileLineEdit->setStyleSheet(QString::fromUtf8(""));
        scanReportToFileLineEdit->setReadOnly(true);

        horizontalLayout_7->addWidget(scanReportToFileLineEdit);

        pwselectSCRFButton = new QPushButton(ssrtfFrame);
        pwselectSCRFButton->setObjectName(QString::fromUtf8("pwselectSCRFButton"));
        pwselectSCRFButton->setStyleSheet(QString::fromUtf8("background:lightgrey;"));

        horizontalLayout_7->addWidget(pwselectSCRFButton);


        gridLayout_5->addWidget(ssrtfFrame, 2, 0, 1, 2);

        fdsFrame = new QFrame(wizardPage_5);
        fdsFrame->setObjectName(QString::fromUtf8("fdsFrame"));
        fdsFrame->setFrameShape(QFrame::NoFrame);
        fdsFrame->setFrameShadow(QFrame::Raised);
        horizontalLayout_11 = new QHBoxLayout(fdsFrame);
        horizontalLayout_11->setObjectName(QString::fromUtf8("horizontalLayout_11"));
        horizontalLayout_11->setContentsMargins(-1, 2, -1, 2);
        followDirectorySymlinksCheckBox = new QCheckBox(fdsFrame);
        followDirectorySymlinksCheckBox->setObjectName(QString::fromUtf8("followDirectorySymlinksCheckBox"));

        horizontalLayout_11->addWidget(followDirectorySymlinksCheckBox);

        followDirectorySymlinksComboBox = new QComboBox(fdsFrame);
        followDirectorySymlinksComboBox->addItem(QString());
        followDirectorySymlinksComboBox->addItem(QString());
        followDirectorySymlinksComboBox->addItem(QString());
        followDirectorySymlinksComboBox->setObjectName(QString::fromUtf8("followDirectorySymlinksComboBox"));
        followDirectorySymlinksComboBox->setAutoFillBackground(true);

        horizontalLayout_11->addWidget(followDirectorySymlinksComboBox);


        gridLayout_5->addWidget(fdsFrame, 9, 0, 1, 2);

        lvdFrame = new QFrame(wizardPage_5);
        lvdFrame->setObjectName(QString::fromUtf8("lvdFrame"));
        lvdFrame->setFrameShape(QFrame::NoFrame);
        lvdFrame->setFrameShadow(QFrame::Raised);
        horizontalLayout_5 = new QHBoxLayout(lvdFrame);
        horizontalLayout_5->setObjectName(QString::fromUtf8("horizontalLayout_5"));
        horizontalLayout_5->setContentsMargins(-1, 2, -1, 2);
        loadVirusDatabaseCheckBox = new QCheckBox(lvdFrame);
        loadVirusDatabaseCheckBox->setObjectName(QString::fromUtf8("loadVirusDatabaseCheckBox"));

        horizontalLayout_5->addWidget(loadVirusDatabaseCheckBox);

        loadVirusDatabaseLineEdit = new QLineEdit(lvdFrame);
        loadVirusDatabaseLineEdit->setObjectName(QString::fromUtf8("loadVirusDatabaseLineEdit"));
        loadVirusDatabaseLineEdit->setAutoFillBackground(true);
        loadVirusDatabaseLineEdit->setStyleSheet(QString::fromUtf8(""));
        loadVirusDatabaseLineEdit->setReadOnly(true);

        horizontalLayout_5->addWidget(loadVirusDatabaseLineEdit);

        pwselectLVDButton = new QPushButton(lvdFrame);
        pwselectLVDButton->setObjectName(QString::fromUtf8("pwselectLVDButton"));
        pwselectLVDButton->setAutoFillBackground(false);
        pwselectLVDButton->setStyleSheet(QString::fromUtf8("background:lightgrey;"));

        horizontalLayout_5->addWidget(pwselectLVDButton);


        gridLayout_5->addWidget(lvdFrame, 1, 0, 1, 2);

        sfffFrame = new QFrame(wizardPage_5);
        sfffFrame->setObjectName(QString::fromUtf8("sfffFrame"));
        sfffFrame->setFrameShape(QFrame::NoFrame);
        sfffFrame->setFrameShadow(QFrame::Raised);
        horizontalLayout_8 = new QHBoxLayout(sfffFrame);
        horizontalLayout_8->setObjectName(QString::fromUtf8("horizontalLayout_8"));
        horizontalLayout_8->setContentsMargins(-1, 2, -1, 2);
        scanFilesFromFileCheckBox = new QCheckBox(sfffFrame);
        scanFilesFromFileCheckBox->setObjectName(QString::fromUtf8("scanFilesFromFileCheckBox"));

        horizontalLayout_8->addWidget(scanFilesFromFileCheckBox);

        scanFilesFromFileLineEdit = new QLineEdit(sfffFrame);
        scanFilesFromFileLineEdit->setObjectName(QString::fromUtf8("scanFilesFromFileLineEdit"));
        scanFilesFromFileLineEdit->setAutoFillBackground(true);

        horizontalLayout_8->addWidget(scanFilesFromFileLineEdit);

        pwselectSFFButton = new QPushButton(sfffFrame);
        pwselectSFFButton->setObjectName(QString::fromUtf8("pwselectSFFButton"));

        horizontalLayout_8->addWidget(pwselectSFFButton);


        gridLayout_5->addWidget(sfffFrame, 3, 0, 1, 2);

        frame_x = new QFrame(wizardPage_5);
        frame_x->setObjectName(QString::fromUtf8("frame_x"));
        horizontalLayout_3 = new QHBoxLayout(frame_x);
        horizontalLayout_3->setObjectName(QString::fromUtf8("horizontalLayout_3"));
        label_4 = new QLabel(frame_x);
        label_4->setObjectName(QString::fromUtf8("label_4"));
        label_4->setMaximumSize(QSize(16777215, 16777215));
        label_4->setFont(font3);
        label_4->setStyleSheet(QString::fromUtf8("padding:3px"));
        label_4->setFrameShape(QFrame::NoFrame);
        label_4->setFrameShadow(QFrame::Sunken);

        horizontalLayout_3->addWidget(label_4, 0, Qt::AlignLeft);


        gridLayout_5->addWidget(frame_x, 0, 0, 1, 2);

        ctfidFrame = new QFrame(wizardPage_5);
        ctfidFrame->setObjectName(QString::fromUtf8("ctfidFrame"));
        ctfidFrame->setFrameShape(QFrame::NoFrame);
        ctfidFrame->setFrameShadow(QFrame::Raised);
        horizontalLayout_9 = new QHBoxLayout(ctfidFrame);
        horizontalLayout_9->setObjectName(QString::fromUtf8("horizontalLayout_9"));
        horizontalLayout_9->setContentsMargins(-1, 2, -1, 2);
        tempFileCheckBox = new QCheckBox(ctfidFrame);
        tempFileCheckBox->setObjectName(QString::fromUtf8("tempFileCheckBox"));

        horizontalLayout_9->addWidget(tempFileCheckBox);

        tempFilesLineEdit = new QLineEdit(ctfidFrame);
        tempFilesLineEdit->setObjectName(QString::fromUtf8("tempFilesLineEdit"));
        tempFilesLineEdit->setAutoFillBackground(true);
        tempFilesLineEdit->setStyleSheet(QString::fromUtf8(""));
        tempFilesLineEdit->setReadOnly(true);

        horizontalLayout_9->addWidget(tempFilesLineEdit);

        pwselectTFButton = new QPushButton(ctfidFrame);
        pwselectTFButton->setObjectName(QString::fromUtf8("pwselectTFButton"));
        pwselectTFButton->setStyleSheet(QString::fromUtf8("background:lightgrey;"));

        horizontalLayout_9->addWidget(pwselectTFButton);


        gridLayout_5->addWidget(ctfidFrame, 4, 0, 1, 2);

        cifidFrame = new QFrame(wizardPage_5);
        cifidFrame->setObjectName(QString::fromUtf8("cifidFrame"));
        cifidFrame->setFrameShape(QFrame::NoFrame);
        cifidFrame->setFrameShadow(QFrame::Raised);
        horizontalLayout_13 = new QHBoxLayout(cifidFrame);
        horizontalLayout_13->setObjectName(QString::fromUtf8("horizontalLayout_13"));
        horizontalLayout_13->setContentsMargins(-1, 2, -1, 2);
        copyDirectoryCheckBox = new QCheckBox(cifidFrame);
        copyDirectoryCheckBox->setObjectName(QString::fromUtf8("copyDirectoryCheckBox"));

        horizontalLayout_13->addWidget(copyDirectoryCheckBox);

        copyDirectoryLineEdit = new QLineEdit(cifidFrame);
        copyDirectoryLineEdit->setObjectName(QString::fromUtf8("copyDirectoryLineEdit"));
        copyDirectoryLineEdit->setStyleSheet(QString::fromUtf8(""));
        copyDirectoryLineEdit->setReadOnly(true);

        horizontalLayout_13->addWidget(copyDirectoryLineEdit);

        pwselectCFButton = new QPushButton(cifidFrame);
        pwselectCFButton->setObjectName(QString::fromUtf8("pwselectCFButton"));
        pwselectCFButton->setStyleSheet(QString::fromUtf8("background:lightgrey;"));

        horizontalLayout_13->addWidget(pwselectCFButton);


        gridLayout_5->addWidget(cifidFrame, 6, 0, 1, 1);

        mifidFrame = new QFrame(wizardPage_5);
        mifidFrame->setObjectName(QString::fromUtf8("mifidFrame"));
        mifidFrame->setFrameShape(QFrame::NoFrame);
        mifidFrame->setFrameShadow(QFrame::Raised);
        horizontalLayout_10 = new QHBoxLayout(mifidFrame);
        horizontalLayout_10->setObjectName(QString::fromUtf8("horizontalLayout_10"));
        horizontalLayout_10->setContentsMargins(-1, 2, -1, 2);
        moveDirectoryCheckBox = new QCheckBox(mifidFrame);
        moveDirectoryCheckBox->setObjectName(QString::fromUtf8("moveDirectoryCheckBox"));

        horizontalLayout_10->addWidget(moveDirectoryCheckBox);

        moveDirectoryLineEdit = new QLineEdit(mifidFrame);
        moveDirectoryLineEdit->setObjectName(QString::fromUtf8("moveDirectoryLineEdit"));
        moveDirectoryLineEdit->setAutoFillBackground(true);
        moveDirectoryLineEdit->setStyleSheet(QString::fromUtf8(""));
        moveDirectoryLineEdit->setReadOnly(true);

        horizontalLayout_10->addWidget(moveDirectoryLineEdit);

        pwselectMDButton = new QPushButton(mifidFrame);
        pwselectMDButton->setObjectName(QString::fromUtf8("pwselectMDButton"));
        pwselectMDButton->setStyleSheet(QString::fromUtf8("background:lightgrey;"));

        horizontalLayout_10->addWidget(pwselectMDButton);


        gridLayout_5->addWidget(mifidFrame, 5, 0, 1, 1);

        stackedWidget->addWidget(wizardPage_5);
        wizardPage_6 = new QWidget();
        wizardPage_6->setObjectName(QString::fromUtf8("wizardPage_6"));
        gridLayout_6 = new QGridLayout(wizardPage_6);
        gridLayout_6->setObjectName(QString::fromUtf8("gridLayout_6"));
        horizontalLayout_4 = new QHBoxLayout();
        horizontalLayout_4->setObjectName(QString::fromUtf8("horizontalLayout_4"));
        label_5 = new QLabel(wizardPage_6);
        label_5->setObjectName(QString::fromUtf8("label_5"));
        label_5->setMaximumSize(QSize(16777215, 16777215));
        label_5->setFont(font3);
        label_5->setStyleSheet(QString::fromUtf8("padding:3px"));
        label_5->setFrameShape(QFrame::NoFrame);
        label_5->setFrameShadow(QFrame::Sunken);

        horizontalLayout_4->addWidget(label_5);

        horizontalSpacer_5 = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_4->addItem(horizontalSpacer_5);


        gridLayout_6->addLayout(horizontalLayout_4, 0, 0, 1, 2);

        scrollArea = new QScrollArea(wizardPage_6);
        scrollArea->setObjectName(QString::fromUtf8("scrollArea"));
        scrollArea->setWidgetResizable(true);
        scrollAreaWidgetContents = new QWidget();
        scrollAreaWidgetContents->setObjectName(QString::fromUtf8("scrollAreaWidgetContents"));
        scrollAreaWidgetContents->setGeometry(QRect(0, 0, 770, 953));
        verticalLayout = new QVBoxLayout(scrollAreaWidgetContents);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        limitFrame_1 = new QFrame(scrollAreaWidgetContents);
        limitFrame_1->setObjectName(QString::fromUtf8("limitFrame_1"));
        limitFrame_1->setMinimumSize(QSize(0, 0));
        limitFrame_1->setFrameShape(QFrame::NoFrame);
        limitFrame_1->setFrameShadow(QFrame::Raised);
        gridLayout_16 = new QGridLayout(limitFrame_1);
        gridLayout_16->setObjectName(QString::fromUtf8("gridLayout_16"));
        gridLayout_16->setContentsMargins(-1, 2, -1, 2);
        pwfilesLargerThanThisCheckBox = new QCheckBox(limitFrame_1);
        pwfilesLargerThanThisCheckBox->setObjectName(QString::fromUtf8("pwfilesLargerThanThisCheckBox"));

        gridLayout_16->addWidget(pwfilesLargerThanThisCheckBox, 0, 0, 1, 1);

        horizontalSpacer_4 = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout_16->addItem(horizontalSpacer_4, 0, 1, 1, 1);

        pwfilesLargerThanThisSpinBox = new QSpinBox(limitFrame_1);
        pwfilesLargerThanThisSpinBox->setObjectName(QString::fromUtf8("pwfilesLargerThanThisSpinBox"));
        QSizePolicy sizePolicy1(QSizePolicy::Fixed, QSizePolicy::Fixed);
        sizePolicy1.setHorizontalStretch(0);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(pwfilesLargerThanThisSpinBox->sizePolicy().hasHeightForWidth());
        pwfilesLargerThanThisSpinBox->setSizePolicy(sizePolicy1);
        pwfilesLargerThanThisSpinBox->setMinimumSize(QSize(70, 0));
        pwfilesLargerThanThisSpinBox->setMaximumSize(QSize(16777215, 70));
        pwfilesLargerThanThisSpinBox->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        pwfilesLargerThanThisSpinBox->setMinimum(1);
        pwfilesLargerThanThisSpinBox->setMaximum(999);

        gridLayout_16->addWidget(pwfilesLargerThanThisSpinBox, 0, 2, 1, 1);

        pwfilesLargerThanThisComboBox = new QComboBox(limitFrame_1);
        pwfilesLargerThanThisComboBox->addItem(QString());
        pwfilesLargerThanThisComboBox->addItem(QString());
        pwfilesLargerThanThisComboBox->addItem(QString());
        pwfilesLargerThanThisComboBox->setObjectName(QString::fromUtf8("pwfilesLargerThanThisComboBox"));
        sizePolicy1.setHeightForWidth(pwfilesLargerThanThisComboBox->sizePolicy().hasHeightForWidth());
        pwfilesLargerThanThisComboBox->setSizePolicy(sizePolicy1);
        pwfilesLargerThanThisComboBox->setMinimumSize(QSize(70, 0));
        pwfilesLargerThanThisComboBox->setMaximumSize(QSize(70, 16777215));

        gridLayout_16->addWidget(pwfilesLargerThanThisComboBox, 0, 3, 1, 1);


        verticalLayout->addWidget(limitFrame_1);

        limitFrame_2 = new QFrame(scrollAreaWidgetContents);
        limitFrame_2->setObjectName(QString::fromUtf8("limitFrame_2"));
        limitFrame_2->setMinimumSize(QSize(0, 0));
        limitFrame_2->setFrameShape(QFrame::NoFrame);
        limitFrame_2->setFrameShadow(QFrame::Raised);
        gridLayout_17 = new QGridLayout(limitFrame_2);
        gridLayout_17->setObjectName(QString::fromUtf8("gridLayout_17"));
        gridLayout_17->setContentsMargins(-1, 2, -1, 2);
        pwmaxAmountForContainerComboBox = new QComboBox(limitFrame_2);
        pwmaxAmountForContainerComboBox->addItem(QString());
        pwmaxAmountForContainerComboBox->addItem(QString());
        pwmaxAmountForContainerComboBox->addItem(QString());
        pwmaxAmountForContainerComboBox->setObjectName(QString::fromUtf8("pwmaxAmountForContainerComboBox"));
        pwmaxAmountForContainerComboBox->setMinimumSize(QSize(70, 0));
        pwmaxAmountForContainerComboBox->setMaximumSize(QSize(70, 16777215));

        gridLayout_17->addWidget(pwmaxAmountForContainerComboBox, 0, 3, 1, 1);

        pwmaxAmountForContainerSpinBox = new QSpinBox(limitFrame_2);
        pwmaxAmountForContainerSpinBox->setObjectName(QString::fromUtf8("pwmaxAmountForContainerSpinBox"));
        sizePolicy1.setHeightForWidth(pwmaxAmountForContainerSpinBox->sizePolicy().hasHeightForWidth());
        pwmaxAmountForContainerSpinBox->setSizePolicy(sizePolicy1);
        pwmaxAmountForContainerSpinBox->setMinimumSize(QSize(70, 0));
        pwmaxAmountForContainerSpinBox->setMaximumSize(QSize(70, 16777215));
        pwmaxAmountForContainerSpinBox->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        pwmaxAmountForContainerSpinBox->setMinimum(1);
        pwmaxAmountForContainerSpinBox->setMaximum(999);

        gridLayout_17->addWidget(pwmaxAmountForContainerSpinBox, 0, 2, 1, 1);

        pwmaxAmountForContainerCheckBox = new QCheckBox(limitFrame_2);
        pwmaxAmountForContainerCheckBox->setObjectName(QString::fromUtf8("pwmaxAmountForContainerCheckBox"));

        gridLayout_17->addWidget(pwmaxAmountForContainerCheckBox, 0, 0, 1, 1);

        horizontalSpacer_7 = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout_17->addItem(horizontalSpacer_7, 0, 1, 1, 1);


        verticalLayout->addWidget(limitFrame_2);

        limitFrame_3 = new QFrame(scrollAreaWidgetContents);
        limitFrame_3->setObjectName(QString::fromUtf8("limitFrame_3"));
        limitFrame_3->setMinimumSize(QSize(0, 0));
        limitFrame_3->setFrameShape(QFrame::NoFrame);
        limitFrame_3->setFrameShadow(QFrame::Raised);
        horizontalLayout_14 = new QHBoxLayout(limitFrame_3);
        horizontalLayout_14->setObjectName(QString::fromUtf8("horizontalLayout_14"));
        horizontalLayout_14->setContentsMargins(-1, 2, -1, 2);
        pwmaxNumberForContainerCheckBox = new QCheckBox(limitFrame_3);
        pwmaxNumberForContainerCheckBox->setObjectName(QString::fromUtf8("pwmaxNumberForContainerCheckBox"));

        horizontalLayout_14->addWidget(pwmaxNumberForContainerCheckBox);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_14->addItem(horizontalSpacer);

        pwmaxNumberForContainerSpinBox = new QSpinBox(limitFrame_3);
        pwmaxNumberForContainerSpinBox->setObjectName(QString::fromUtf8("pwmaxNumberForContainerSpinBox"));
        pwmaxNumberForContainerSpinBox->setMinimumSize(QSize(70, 0));
        pwmaxNumberForContainerSpinBox->setMaximumSize(QSize(70, 16777215));
        pwmaxNumberForContainerSpinBox->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        pwmaxNumberForContainerSpinBox->setMinimum(1);
        pwmaxNumberForContainerSpinBox->setMaximum(999);

        horizontalLayout_14->addWidget(pwmaxNumberForContainerSpinBox);

        pwmaxNumberForContainerComboBox = new QComboBox(limitFrame_3);
        pwmaxNumberForContainerComboBox->addItem(QString());
        pwmaxNumberForContainerComboBox->addItem(QString());
        pwmaxNumberForContainerComboBox->addItem(QString());
        pwmaxNumberForContainerComboBox->setObjectName(QString::fromUtf8("pwmaxNumberForContainerComboBox"));
        pwmaxNumberForContainerComboBox->setMinimumSize(QSize(70, 0));
        pwmaxNumberForContainerComboBox->setMaximumSize(QSize(70, 16777215));

        horizontalLayout_14->addWidget(pwmaxNumberForContainerComboBox);


        verticalLayout->addWidget(limitFrame_3);

        limitFrame_4 = new QFrame(scrollAreaWidgetContents);
        limitFrame_4->setObjectName(QString::fromUtf8("limitFrame_4"));
        sizePolicy.setHeightForWidth(limitFrame_4->sizePolicy().hasHeightForWidth());
        limitFrame_4->setSizePolicy(sizePolicy);
        limitFrame_4->setMinimumSize(QSize(0, 0));
        limitFrame_4->setFrameShape(QFrame::NoFrame);
        limitFrame_4->setFrameShadow(QFrame::Raised);
        horizontalLayout_15 = new QHBoxLayout(limitFrame_4);
        horizontalLayout_15->setObjectName(QString::fromUtf8("horizontalLayout_15"));
        horizontalLayout_15->setContentsMargins(-1, 2, -1, 2);
        pwmaxArchiveRecursionForContainerCheckBox = new QCheckBox(limitFrame_4);
        pwmaxArchiveRecursionForContainerCheckBox->setObjectName(QString::fromUtf8("pwmaxArchiveRecursionForContainerCheckBox"));

        horizontalLayout_15->addWidget(pwmaxArchiveRecursionForContainerCheckBox);

        horizontalSpacer_8 = new QSpacerItem(242, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_15->addItem(horizontalSpacer_8);

        pwmaxArchiveRecursionForContainerSpinBox = new QSpinBox(limitFrame_4);
        pwmaxArchiveRecursionForContainerSpinBox->setObjectName(QString::fromUtf8("pwmaxArchiveRecursionForContainerSpinBox"));
        sizePolicy1.setHeightForWidth(pwmaxArchiveRecursionForContainerSpinBox->sizePolicy().hasHeightForWidth());
        pwmaxArchiveRecursionForContainerSpinBox->setSizePolicy(sizePolicy1);
        pwmaxArchiveRecursionForContainerSpinBox->setMinimumSize(QSize(70, 0));
        pwmaxArchiveRecursionForContainerSpinBox->setMaximumSize(QSize(70, 16777215));
        pwmaxArchiveRecursionForContainerSpinBox->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        pwmaxArchiveRecursionForContainerSpinBox->setMinimum(1);
        pwmaxArchiveRecursionForContainerSpinBox->setMaximum(999);

        horizontalLayout_15->addWidget(pwmaxArchiveRecursionForContainerSpinBox);

        pwmaxArchiveRecursionForContainerComboBox = new QComboBox(limitFrame_4);
        pwmaxArchiveRecursionForContainerComboBox->addItem(QString());
        pwmaxArchiveRecursionForContainerComboBox->addItem(QString());
        pwmaxArchiveRecursionForContainerComboBox->addItem(QString());
        pwmaxArchiveRecursionForContainerComboBox->setObjectName(QString::fromUtf8("pwmaxArchiveRecursionForContainerComboBox"));
        sizePolicy1.setHeightForWidth(pwmaxArchiveRecursionForContainerComboBox->sizePolicy().hasHeightForWidth());
        pwmaxArchiveRecursionForContainerComboBox->setSizePolicy(sizePolicy1);
        pwmaxArchiveRecursionForContainerComboBox->setMinimumSize(QSize(70, 0));
        pwmaxArchiveRecursionForContainerComboBox->setMaximumSize(QSize(70, 16777215));

        horizontalLayout_15->addWidget(pwmaxArchiveRecursionForContainerComboBox);


        verticalLayout->addWidget(limitFrame_4);

        limitFrame_5 = new QFrame(scrollAreaWidgetContents);
        limitFrame_5->setObjectName(QString::fromUtf8("limitFrame_5"));
        limitFrame_5->setMinimumSize(QSize(0, 0));
        limitFrame_5->setFrameShape(QFrame::NoFrame);
        limitFrame_5->setFrameShadow(QFrame::Raised);
        horizontalLayout_16 = new QHBoxLayout(limitFrame_5);
        horizontalLayout_16->setObjectName(QString::fromUtf8("horizontalLayout_16"));
        horizontalLayout_16->setContentsMargins(-1, 2, -1, 2);
        pwmaxDirRecursionLevelCheckBox = new QCheckBox(limitFrame_5);
        pwmaxDirRecursionLevelCheckBox->setObjectName(QString::fromUtf8("pwmaxDirRecursionLevelCheckBox"));

        horizontalLayout_16->addWidget(pwmaxDirRecursionLevelCheckBox);

        horizontalSpacer_9 = new QSpacerItem(336, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_16->addItem(horizontalSpacer_9);

        pwmaxDirRecursionLevelSpinBox = new QSpinBox(limitFrame_5);
        pwmaxDirRecursionLevelSpinBox->setObjectName(QString::fromUtf8("pwmaxDirRecursionLevelSpinBox"));
        pwmaxDirRecursionLevelSpinBox->setMinimumSize(QSize(70, 0));
        pwmaxDirRecursionLevelSpinBox->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        pwmaxDirRecursionLevelSpinBox->setMinimum(1);
        pwmaxDirRecursionLevelSpinBox->setMaximum(999);

        horizontalLayout_16->addWidget(pwmaxDirRecursionLevelSpinBox);

        pwmaxDirRecursionLevelComboBox = new QComboBox(limitFrame_5);
        pwmaxDirRecursionLevelComboBox->addItem(QString());
        pwmaxDirRecursionLevelComboBox->addItem(QString());
        pwmaxDirRecursionLevelComboBox->addItem(QString());
        pwmaxDirRecursionLevelComboBox->setObjectName(QString::fromUtf8("pwmaxDirRecursionLevelComboBox"));
        pwmaxDirRecursionLevelComboBox->setMinimumSize(QSize(70, 0));

        horizontalLayout_16->addWidget(pwmaxDirRecursionLevelComboBox);


        verticalLayout->addWidget(limitFrame_5);

        limitFrame_6 = new QFrame(scrollAreaWidgetContents);
        limitFrame_6->setObjectName(QString::fromUtf8("limitFrame_6"));
        limitFrame_6->setMinimumSize(QSize(0, 0));
        limitFrame_6->setFrameShape(QFrame::NoFrame);
        limitFrame_6->setFrameShadow(QFrame::Raised);
        horizontalLayout_17 = new QHBoxLayout(limitFrame_6);
        horizontalLayout_17->setObjectName(QString::fromUtf8("horizontalLayout_17"));
        horizontalLayout_17->setContentsMargins(-1, 2, -1, 2);
        pwmaxSizeFileForPECheckBox = new QCheckBox(limitFrame_6);
        pwmaxSizeFileForPECheckBox->setObjectName(QString::fromUtf8("pwmaxSizeFileForPECheckBox"));

        horizontalLayout_17->addWidget(pwmaxSizeFileForPECheckBox);

        horizontalSpacer_10 = new QSpacerItem(275, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_17->addItem(horizontalSpacer_10);

        pwmaxSizeFileForPESpinBox = new QSpinBox(limitFrame_6);
        pwmaxSizeFileForPESpinBox->setObjectName(QString::fromUtf8("pwmaxSizeFileForPESpinBox"));
        pwmaxSizeFileForPESpinBox->setMinimumSize(QSize(70, 0));
        pwmaxSizeFileForPESpinBox->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        pwmaxSizeFileForPESpinBox->setMinimum(1);
        pwmaxSizeFileForPESpinBox->setMaximum(999);

        horizontalLayout_17->addWidget(pwmaxSizeFileForPESpinBox);

        pwmaxSizeFileForPEComboBox = new QComboBox(limitFrame_6);
        pwmaxSizeFileForPEComboBox->addItem(QString());
        pwmaxSizeFileForPEComboBox->addItem(QString());
        pwmaxSizeFileForPEComboBox->addItem(QString());
        pwmaxSizeFileForPEComboBox->setObjectName(QString::fromUtf8("pwmaxSizeFileForPEComboBox"));
        pwmaxSizeFileForPEComboBox->setMinimumSize(QSize(70, 0));

        horizontalLayout_17->addWidget(pwmaxSizeFileForPEComboBox);


        verticalLayout->addWidget(limitFrame_6);

        limitFrame_7 = new QFrame(scrollAreaWidgetContents);
        limitFrame_7->setObjectName(QString::fromUtf8("limitFrame_7"));
        limitFrame_7->setMinimumSize(QSize(0, 0));
        limitFrame_7->setFrameShape(QFrame::NoFrame);
        limitFrame_7->setFrameShadow(QFrame::Raised);
        horizontalLayout_18 = new QHBoxLayout(limitFrame_7);
        horizontalLayout_18->setObjectName(QString::fromUtf8("horizontalLayout_18"));
        horizontalLayout_18->setContentsMargins(-1, 2, 9, 2);
        pwmaxSizeHTMLFileToNormalizeCheckBox = new QCheckBox(limitFrame_7);
        pwmaxSizeHTMLFileToNormalizeCheckBox->setObjectName(QString::fromUtf8("pwmaxSizeHTMLFileToNormalizeCheckBox"));

        horizontalLayout_18->addWidget(pwmaxSizeHTMLFileToNormalizeCheckBox);

        horizontalSpacer_11 = new QSpacerItem(303, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_18->addItem(horizontalSpacer_11);

        pwmaxSizeHTMLFileToNormalizeSpinBox = new QSpinBox(limitFrame_7);
        pwmaxSizeHTMLFileToNormalizeSpinBox->setObjectName(QString::fromUtf8("pwmaxSizeHTMLFileToNormalizeSpinBox"));
        pwmaxSizeHTMLFileToNormalizeSpinBox->setMinimumSize(QSize(70, 0));
        pwmaxSizeHTMLFileToNormalizeSpinBox->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        pwmaxSizeHTMLFileToNormalizeSpinBox->setMinimum(1);
        pwmaxSizeHTMLFileToNormalizeSpinBox->setMaximum(999);

        horizontalLayout_18->addWidget(pwmaxSizeHTMLFileToNormalizeSpinBox);

        pwmaxSizeHTMLFileToNormalizeComboBox = new QComboBox(limitFrame_7);
        pwmaxSizeHTMLFileToNormalizeComboBox->addItem(QString());
        pwmaxSizeHTMLFileToNormalizeComboBox->addItem(QString());
        pwmaxSizeHTMLFileToNormalizeComboBox->addItem(QString());
        pwmaxSizeHTMLFileToNormalizeComboBox->setObjectName(QString::fromUtf8("pwmaxSizeHTMLFileToNormalizeComboBox"));
        pwmaxSizeHTMLFileToNormalizeComboBox->setMinimumSize(QSize(70, 0));

        horizontalLayout_18->addWidget(pwmaxSizeHTMLFileToNormalizeComboBox);


        verticalLayout->addWidget(limitFrame_7);

        limitFrame_8 = new QFrame(scrollAreaWidgetContents);
        limitFrame_8->setObjectName(QString::fromUtf8("limitFrame_8"));
        limitFrame_8->setMinimumSize(QSize(0, 0));
        limitFrame_8->setFrameShape(QFrame::NoFrame);
        limitFrame_8->setFrameShadow(QFrame::Raised);
        horizontalLayout_19 = new QHBoxLayout(limitFrame_8);
        horizontalLayout_19->setObjectName(QString::fromUtf8("horizontalLayout_19"));
        horizontalLayout_19->setContentsMargins(-1, 2, -1, 2);
        pwmaxSizeOfNormalizedHTMLFileCheckBox = new QCheckBox(limitFrame_8);
        pwmaxSizeOfNormalizedHTMLFileCheckBox->setObjectName(QString::fromUtf8("pwmaxSizeOfNormalizedHTMLFileCheckBox"));

        horizontalLayout_19->addWidget(pwmaxSizeOfNormalizedHTMLFileCheckBox);

        horizontalSpacer_12 = new QSpacerItem(264, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_19->addItem(horizontalSpacer_12);

        pwmaxSizeOfNormalizedHTMLFileSpinBox = new QSpinBox(limitFrame_8);
        pwmaxSizeOfNormalizedHTMLFileSpinBox->setObjectName(QString::fromUtf8("pwmaxSizeOfNormalizedHTMLFileSpinBox"));
        pwmaxSizeOfNormalizedHTMLFileSpinBox->setMinimumSize(QSize(70, 0));
        pwmaxSizeOfNormalizedHTMLFileSpinBox->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        pwmaxSizeOfNormalizedHTMLFileSpinBox->setMinimum(1);
        pwmaxSizeOfNormalizedHTMLFileSpinBox->setMaximum(999);

        horizontalLayout_19->addWidget(pwmaxSizeOfNormalizedHTMLFileSpinBox);

        pwmaxSizeOfNormalizedHTMLFileComboBox = new QComboBox(limitFrame_8);
        pwmaxSizeOfNormalizedHTMLFileComboBox->addItem(QString());
        pwmaxSizeOfNormalizedHTMLFileComboBox->addItem(QString());
        pwmaxSizeOfNormalizedHTMLFileComboBox->addItem(QString());
        pwmaxSizeOfNormalizedHTMLFileComboBox->setObjectName(QString::fromUtf8("pwmaxSizeOfNormalizedHTMLFileComboBox"));
        pwmaxSizeOfNormalizedHTMLFileComboBox->setMinimumSize(QSize(70, 0));

        horizontalLayout_19->addWidget(pwmaxSizeOfNormalizedHTMLFileComboBox);


        verticalLayout->addWidget(limitFrame_8);

        limitFrame_9 = new QFrame(scrollAreaWidgetContents);
        limitFrame_9->setObjectName(QString::fromUtf8("limitFrame_9"));
        limitFrame_9->setMinimumSize(QSize(0, 0));
        limitFrame_9->setFrameShape(QFrame::NoFrame);
        limitFrame_9->setFrameShadow(QFrame::Raised);
        horizontalLayout_20 = new QHBoxLayout(limitFrame_9);
        horizontalLayout_20->setObjectName(QString::fromUtf8("horizontalLayout_20"));
        horizontalLayout_20->setContentsMargins(-1, 2, -1, 2);
        pwmaxSizeOfScriptFileToNormalizeCheckBox = new QCheckBox(limitFrame_9);
        pwmaxSizeOfScriptFileToNormalizeCheckBox->setObjectName(QString::fromUtf8("pwmaxSizeOfScriptFileToNormalizeCheckBox"));

        horizontalLayout_20->addWidget(pwmaxSizeOfScriptFileToNormalizeCheckBox);

        horizontalSpacer_13 = new QSpacerItem(305, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_20->addItem(horizontalSpacer_13);

        pwmaxSizeOfScriptFileToNormalizeSpinBox = new QSpinBox(limitFrame_9);
        pwmaxSizeOfScriptFileToNormalizeSpinBox->setObjectName(QString::fromUtf8("pwmaxSizeOfScriptFileToNormalizeSpinBox"));
        pwmaxSizeOfScriptFileToNormalizeSpinBox->setMinimumSize(QSize(70, 0));
        pwmaxSizeOfScriptFileToNormalizeSpinBox->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        pwmaxSizeOfScriptFileToNormalizeSpinBox->setMinimum(1);
        pwmaxSizeOfScriptFileToNormalizeSpinBox->setMaximum(999);

        horizontalLayout_20->addWidget(pwmaxSizeOfScriptFileToNormalizeSpinBox);

        pwmaxSizeOfScriptFileToNormalizeComboBox = new QComboBox(limitFrame_9);
        pwmaxSizeOfScriptFileToNormalizeComboBox->addItem(QString());
        pwmaxSizeOfScriptFileToNormalizeComboBox->addItem(QString());
        pwmaxSizeOfScriptFileToNormalizeComboBox->addItem(QString());
        pwmaxSizeOfScriptFileToNormalizeComboBox->setObjectName(QString::fromUtf8("pwmaxSizeOfScriptFileToNormalizeComboBox"));
        pwmaxSizeOfScriptFileToNormalizeComboBox->setMinimumSize(QSize(70, 0));

        horizontalLayout_20->addWidget(pwmaxSizeOfScriptFileToNormalizeComboBox);


        verticalLayout->addWidget(limitFrame_9);

        limitFrame_10 = new QFrame(scrollAreaWidgetContents);
        limitFrame_10->setObjectName(QString::fromUtf8("limitFrame_10"));
        limitFrame_10->setMinimumSize(QSize(0, 0));
        limitFrame_10->setFrameShape(QFrame::NoFrame);
        limitFrame_10->setFrameShadow(QFrame::Raised);
        horizontalLayout_21 = new QHBoxLayout(limitFrame_10);
        horizontalLayout_21->setObjectName(QString::fromUtf8("horizontalLayout_21"));
        horizontalLayout_21->setContentsMargins(-1, 2, -1, 2);
        pwmaxSizeZipToTypeReanalzeCheckBox = new QCheckBox(limitFrame_10);
        pwmaxSizeZipToTypeReanalzeCheckBox->setObjectName(QString::fromUtf8("pwmaxSizeZipToTypeReanalzeCheckBox"));

        horizontalLayout_21->addWidget(pwmaxSizeZipToTypeReanalzeCheckBox);

        horizontalSpacer_14 = new QSpacerItem(331, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_21->addItem(horizontalSpacer_14);

        pwmaxSizeZipToTypeReanalzeSpinBox = new QSpinBox(limitFrame_10);
        pwmaxSizeZipToTypeReanalzeSpinBox->setObjectName(QString::fromUtf8("pwmaxSizeZipToTypeReanalzeSpinBox"));
        pwmaxSizeZipToTypeReanalzeSpinBox->setMinimumSize(QSize(70, 0));
        pwmaxSizeZipToTypeReanalzeSpinBox->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        pwmaxSizeZipToTypeReanalzeSpinBox->setMinimum(1);
        pwmaxSizeZipToTypeReanalzeSpinBox->setMaximum(999);

        horizontalLayout_21->addWidget(pwmaxSizeZipToTypeReanalzeSpinBox);

        pwmaxSizeZipToTypeReanalzeComboBox = new QComboBox(limitFrame_10);
        pwmaxSizeZipToTypeReanalzeComboBox->addItem(QString());
        pwmaxSizeZipToTypeReanalzeComboBox->addItem(QString());
        pwmaxSizeZipToTypeReanalzeComboBox->addItem(QString());
        pwmaxSizeZipToTypeReanalzeComboBox->setObjectName(QString::fromUtf8("pwmaxSizeZipToTypeReanalzeComboBox"));
        pwmaxSizeZipToTypeReanalzeComboBox->setMinimumSize(QSize(70, 0));

        horizontalLayout_21->addWidget(pwmaxSizeZipToTypeReanalzeComboBox);


        verticalLayout->addWidget(limitFrame_10);

        limitFrame_11 = new QFrame(scrollAreaWidgetContents);
        limitFrame_11->setObjectName(QString::fromUtf8("limitFrame_11"));
        limitFrame_11->setMinimumSize(QSize(0, 0));
        limitFrame_11->setFrameShape(QFrame::NoFrame);
        limitFrame_11->setFrameShadow(QFrame::Raised);
        horizontalLayout_22 = new QHBoxLayout(limitFrame_11);
        horizontalLayout_22->setObjectName(QString::fromUtf8("horizontalLayout_22"));
        horizontalLayout_22->setContentsMargins(-1, 2, -1, 2);
        pwmaxNumberOfPartitionsInDiskImageCheckBox = new QCheckBox(limitFrame_11);
        pwmaxNumberOfPartitionsInDiskImageCheckBox->setObjectName(QString::fromUtf8("pwmaxNumberOfPartitionsInDiskImageCheckBox"));

        horizontalLayout_22->addWidget(pwmaxNumberOfPartitionsInDiskImageCheckBox);

        horizontalSpacer_15 = new QSpacerItem(183, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_22->addItem(horizontalSpacer_15);

        pwmaxNumberOfPartitionsInDiskImageSpinBox = new QSpinBox(limitFrame_11);
        pwmaxNumberOfPartitionsInDiskImageSpinBox->setObjectName(QString::fromUtf8("pwmaxNumberOfPartitionsInDiskImageSpinBox"));
        pwmaxNumberOfPartitionsInDiskImageSpinBox->setMinimumSize(QSize(70, 0));
        pwmaxNumberOfPartitionsInDiskImageSpinBox->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        pwmaxNumberOfPartitionsInDiskImageSpinBox->setMinimum(1);
        pwmaxNumberOfPartitionsInDiskImageSpinBox->setMaximum(999);

        horizontalLayout_22->addWidget(pwmaxNumberOfPartitionsInDiskImageSpinBox);

        pwmaxNumberOfPartitionsInDiskImageComboBox = new QComboBox(limitFrame_11);
        pwmaxNumberOfPartitionsInDiskImageComboBox->addItem(QString());
        pwmaxNumberOfPartitionsInDiskImageComboBox->addItem(QString());
        pwmaxNumberOfPartitionsInDiskImageComboBox->addItem(QString());
        pwmaxNumberOfPartitionsInDiskImageComboBox->setObjectName(QString::fromUtf8("pwmaxNumberOfPartitionsInDiskImageComboBox"));
        pwmaxNumberOfPartitionsInDiskImageComboBox->setMinimumSize(QSize(70, 0));

        horizontalLayout_22->addWidget(pwmaxNumberOfPartitionsInDiskImageComboBox);


        verticalLayout->addWidget(limitFrame_11);

        limitFrame_12 = new QFrame(scrollAreaWidgetContents);
        limitFrame_12->setObjectName(QString::fromUtf8("limitFrame_12"));
        limitFrame_12->setMinimumSize(QSize(0, 0));
        limitFrame_12->setFrameShape(QFrame::NoFrame);
        limitFrame_12->setFrameShadow(QFrame::Raised);
        horizontalLayout_23 = new QHBoxLayout(limitFrame_12);
        horizontalLayout_23->setObjectName(QString::fromUtf8("horizontalLayout_23"));
        horizontalLayout_23->setContentsMargins(-1, 2, -1, 2);
        pwmaxNumberOfIconsInPEFileCheckBox = new QCheckBox(limitFrame_12);
        pwmaxNumberOfIconsInPEFileCheckBox->setObjectName(QString::fromUtf8("pwmaxNumberOfIconsInPEFileCheckBox"));

        horizontalLayout_23->addWidget(pwmaxNumberOfIconsInPEFileCheckBox);

        horizontalSpacer_16 = new QSpacerItem(239, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_23->addItem(horizontalSpacer_16);

        pwmaxNumberOfIconsInPEFileSpinBox = new QSpinBox(limitFrame_12);
        pwmaxNumberOfIconsInPEFileSpinBox->setObjectName(QString::fromUtf8("pwmaxNumberOfIconsInPEFileSpinBox"));
        pwmaxNumberOfIconsInPEFileSpinBox->setMinimumSize(QSize(70, 0));
        pwmaxNumberOfIconsInPEFileSpinBox->setButtonSymbols(QAbstractSpinBox::PlusMinus);
        pwmaxNumberOfIconsInPEFileSpinBox->setMinimum(1);
        pwmaxNumberOfIconsInPEFileSpinBox->setMaximum(999);

        horizontalLayout_23->addWidget(pwmaxNumberOfIconsInPEFileSpinBox);

        pwmaxNumberOfIconsInPEFileComboBox = new QComboBox(limitFrame_12);
        pwmaxNumberOfIconsInPEFileComboBox->addItem(QString());
        pwmaxNumberOfIconsInPEFileComboBox->addItem(QString());
        pwmaxNumberOfIconsInPEFileComboBox->addItem(QString());
        pwmaxNumberOfIconsInPEFileComboBox->setObjectName(QString::fromUtf8("pwmaxNumberOfIconsInPEFileComboBox"));
        pwmaxNumberOfIconsInPEFileComboBox->setMinimumSize(QSize(70, 0));

        horizontalLayout_23->addWidget(pwmaxNumberOfIconsInPEFileComboBox);


        verticalLayout->addWidget(limitFrame_12);

        limitFrame_13 = new QFrame(scrollAreaWidgetContents);
        limitFrame_13->setObjectName(QString::fromUtf8("limitFrame_13"));
        limitFrame_13->setMinimumSize(QSize(0, 50));
        limitFrame_13->setFrameShape(QFrame::NoFrame);
        limitFrame_13->setFrameShadow(QFrame::Raised);
        horizontalLayout_24 = new QHBoxLayout(limitFrame_13);
        horizontalLayout_24->setObjectName(QString::fromUtf8("horizontalLayout_24"));
        horizontalLayout_24->setContentsMargins(-1, 2, -1, 2);
        pwnumberOfSecondsForResponseCheckBox = new QCheckBox(limitFrame_13);
        pwnumberOfSecondsForResponseCheckBox->setObjectName(QString::fromUtf8("pwnumberOfSecondsForResponseCheckBox"));

        horizontalLayout_24->addWidget(pwnumberOfSecondsForResponseCheckBox);

        horizontalSpacer_17 = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_24->addItem(horizontalSpacer_17);

        pwnumberOfSecondsForResponseSpinBox = new QSpinBox(limitFrame_13);
        pwnumberOfSecondsForResponseSpinBox->setObjectName(QString::fromUtf8("pwnumberOfSecondsForResponseSpinBox"));
        pwnumberOfSecondsForResponseSpinBox->setMinimumSize(QSize(70, 0));
        pwnumberOfSecondsForResponseSpinBox->setAutoFillBackground(true);

        horizontalLayout_24->addWidget(pwnumberOfSecondsForResponseSpinBox);


        verticalLayout->addWidget(limitFrame_13);

        limitFrame_14 = new QFrame(scrollAreaWidgetContents);
        limitFrame_14->setObjectName(QString::fromUtf8("limitFrame_14"));
        limitFrame_14->setMinimumSize(QSize(0, 0));
        limitFrame_14->setFrameShape(QFrame::NoFrame);
        limitFrame_14->setFrameShadow(QFrame::Raised);
        horizontalLayout_25 = new QHBoxLayout(limitFrame_14);
        horizontalLayout_25->setObjectName(QString::fromUtf8("horizontalLayout_25"));
        horizontalLayout_25->setContentsMargins(-1, 2, -1, 2);
        pwBytecodeTimeoutCheckBox = new QCheckBox(limitFrame_14);
        pwBytecodeTimeoutCheckBox->setObjectName(QString::fromUtf8("pwBytecodeTimeoutCheckBox"));

        horizontalLayout_25->addWidget(pwBytecodeTimeoutCheckBox);

        horizontalSpacer_18 = new QSpacerItem(422, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_25->addItem(horizontalSpacer_18);

        pwBytecodeTimeoutSpinBox = new QSpinBox(limitFrame_14);
        pwBytecodeTimeoutSpinBox->setObjectName(QString::fromUtf8("pwBytecodeTimeoutSpinBox"));
        pwBytecodeTimeoutSpinBox->setMinimumSize(QSize(70, 0));
        pwBytecodeTimeoutSpinBox->setMaximum(999);

        horizontalLayout_25->addWidget(pwBytecodeTimeoutSpinBox);


        verticalLayout->addWidget(limitFrame_14);

        limitFrame_15 = new QFrame(scrollAreaWidgetContents);
        limitFrame_15->setObjectName(QString::fromUtf8("limitFrame_15"));
        limitFrame_15->setMinimumSize(QSize(0, 0));
        limitFrame_15->setFrameShape(QFrame::NoFrame);
        limitFrame_15->setFrameShadow(QFrame::Raised);
        horizontalLayout_26 = new QHBoxLayout(limitFrame_15);
        horizontalLayout_26->setObjectName(QString::fromUtf8("horizontalLayout_26"));
        horizontalLayout_26->setContentsMargins(-1, 2, -1, 2);
        pwExecutionStatisticsCheckBox = new QCheckBox(limitFrame_15);
        pwExecutionStatisticsCheckBox->setObjectName(QString::fromUtf8("pwExecutionStatisticsCheckBox"));

        horizontalLayout_26->addWidget(pwExecutionStatisticsCheckBox);

        horizontalSpacer_19 = new QSpacerItem(389, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_26->addItem(horizontalSpacer_19);

        pwExecutionStatisticsComboBox = new QComboBox(limitFrame_15);
        pwExecutionStatisticsComboBox->addItem(QString());
        pwExecutionStatisticsComboBox->addItem(QString());
        pwExecutionStatisticsComboBox->addItem(QString());
        pwExecutionStatisticsComboBox->setObjectName(QString::fromUtf8("pwExecutionStatisticsComboBox"));
        pwExecutionStatisticsComboBox->setMinimumSize(QSize(70, 0));

        horizontalLayout_26->addWidget(pwExecutionStatisticsComboBox);


        verticalLayout->addWidget(limitFrame_15);

        limitFrame_16 = new QFrame(scrollAreaWidgetContents);
        limitFrame_16->setObjectName(QString::fromUtf8("limitFrame_16"));
        limitFrame_16->setMinimumSize(QSize(0, 0));
        limitFrame_16->setFrameShape(QFrame::NoFrame);
        limitFrame_16->setFrameShadow(QFrame::Raised);
        horizontalLayout_27 = new QHBoxLayout(limitFrame_16);
        horizontalLayout_27->setObjectName(QString::fromUtf8("horizontalLayout_27"));
        horizontalLayout_27->setContentsMargins(-1, 2, -1, 2);
        pwstructuredSSNFormatCheckBox = new QCheckBox(limitFrame_16);
        pwstructuredSSNFormatCheckBox->setObjectName(QString::fromUtf8("pwstructuredSSNFormatCheckBox"));

        horizontalLayout_27->addWidget(pwstructuredSSNFormatCheckBox);

        horizontalSpacer_20 = new QSpacerItem(474, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_27->addItem(horizontalSpacer_20);

        pwStructuredSSNFormatComboBox = new QComboBox(limitFrame_16);
        pwStructuredSSNFormatComboBox->addItem(QString());
        pwStructuredSSNFormatComboBox->addItem(QString());
        pwStructuredSSNFormatComboBox->addItem(QString());
        pwStructuredSSNFormatComboBox->setObjectName(QString::fromUtf8("pwStructuredSSNFormatComboBox"));
        pwStructuredSSNFormatComboBox->setMinimumSize(QSize(70, 0));

        horizontalLayout_27->addWidget(pwStructuredSSNFormatComboBox);


        verticalLayout->addWidget(limitFrame_16);

        limitFrame_17 = new QFrame(scrollAreaWidgetContents);
        limitFrame_17->setObjectName(QString::fromUtf8("limitFrame_17"));
        limitFrame_17->setMinimumSize(QSize(0, 0));
        limitFrame_17->setFrameShape(QFrame::NoFrame);
        limitFrame_17->setFrameShadow(QFrame::Raised);
        horizontalLayout_28 = new QHBoxLayout(limitFrame_17);
        horizontalLayout_28->setObjectName(QString::fromUtf8("horizontalLayout_28"));
        horizontalLayout_28->setContentsMargins(-1, 2, -1, 2);
        pwStructuredSSNCountCheckBox = new QCheckBox(limitFrame_17);
        pwStructuredSSNCountCheckBox->setObjectName(QString::fromUtf8("pwStructuredSSNCountCheckBox"));

        horizontalLayout_28->addWidget(pwStructuredSSNCountCheckBox);

        horizontalSpacer_21 = new QSpacerItem(491, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_28->addItem(horizontalSpacer_21);

        pwStructuredSSNCountSpinBox = new QSpinBox(limitFrame_17);
        pwStructuredSSNCountSpinBox->setObjectName(QString::fromUtf8("pwStructuredSSNCountSpinBox"));
        pwStructuredSSNCountSpinBox->setMinimumSize(QSize(70, 0));
        pwStructuredSSNCountSpinBox->setMaximum(999);

        horizontalLayout_28->addWidget(pwStructuredSSNCountSpinBox);


        verticalLayout->addWidget(limitFrame_17);

        limitFrame_18 = new QFrame(scrollAreaWidgetContents);
        limitFrame_18->setObjectName(QString::fromUtf8("limitFrame_18"));
        limitFrame_18->setMinimumSize(QSize(0, 0));
        limitFrame_18->setFrameShape(QFrame::NoFrame);
        limitFrame_18->setFrameShadow(QFrame::Raised);
        horizontalLayout_29 = new QHBoxLayout(limitFrame_18);
        horizontalLayout_29->setObjectName(QString::fromUtf8("horizontalLayout_29"));
        horizontalLayout_29->setContentsMargins(-1, 2, -1, 2);
        pwStructuredCCCountCheckBox = new QCheckBox(limitFrame_18);
        pwStructuredCCCountCheckBox->setObjectName(QString::fromUtf8("pwStructuredCCCountCheckBox"));

        horizontalLayout_29->addWidget(pwStructuredCCCountCheckBox);

        horizontalSpacer_22 = new QSpacerItem(499, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_29->addItem(horizontalSpacer_22);

        pwStructuredCCCountSpinBox = new QSpinBox(limitFrame_18);
        pwStructuredCCCountSpinBox->setObjectName(QString::fromUtf8("pwStructuredCCCountSpinBox"));
        pwStructuredCCCountSpinBox->setMinimumSize(QSize(70, 0));
        pwStructuredCCCountSpinBox->setMaximum(999);

        horizontalLayout_29->addWidget(pwStructuredCCCountSpinBox);


        verticalLayout->addWidget(limitFrame_18);

        limitFrame_19 = new QFrame(scrollAreaWidgetContents);
        limitFrame_19->setObjectName(QString::fromUtf8("limitFrame_19"));
        limitFrame_19->setMinimumSize(QSize(0, 0));
        limitFrame_19->setFrameShape(QFrame::NoFrame);
        limitFrame_19->setFrameShadow(QFrame::Raised);
        horizontalLayout_30 = new QHBoxLayout(limitFrame_19);
        horizontalLayout_30->setObjectName(QString::fromUtf8("horizontalLayout_30"));
        horizontalLayout_30->setContentsMargins(-1, 2, -1, 2);
        pwStructuredCCModeCheckBox = new QCheckBox(limitFrame_19);
        pwStructuredCCModeCheckBox->setObjectName(QString::fromUtf8("pwStructuredCCModeCheckBox"));

        horizontalLayout_30->addWidget(pwStructuredCCModeCheckBox);

        horizontalSpacer_23 = new QSpacerItem(366, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_30->addItem(horizontalSpacer_23);

        pwStructuredCCModeComboBox = new QComboBox(limitFrame_19);
        pwStructuredCCModeComboBox->addItem(QString());
        pwStructuredCCModeComboBox->addItem(QString());
        pwStructuredCCModeComboBox->setObjectName(QString::fromUtf8("pwStructuredCCModeComboBox"));

        horizontalLayout_30->addWidget(pwStructuredCCModeComboBox);


        verticalLayout->addWidget(limitFrame_19);

        limitFrame_20 = new QFrame(scrollAreaWidgetContents);
        limitFrame_20->setObjectName(QString::fromUtf8("limitFrame_20"));
        limitFrame_20->setMinimumSize(QSize(0, 0));
        limitFrame_20->setFrameShape(QFrame::NoFrame);
        limitFrame_20->setFrameShadow(QFrame::Raised);
        horizontalLayout_31 = new QHBoxLayout(limitFrame_20);
        horizontalLayout_31->setObjectName(QString::fromUtf8("horizontalLayout_31"));
        horizontalLayout_31->setContentsMargins(-1, 2, -1, 2);
        pwMaxScanTimeCheckBox = new QCheckBox(limitFrame_20);
        pwMaxScanTimeCheckBox->setObjectName(QString::fromUtf8("pwMaxScanTimeCheckBox"));

        horizontalLayout_31->addWidget(pwMaxScanTimeCheckBox);

        horizontalSpacer_24 = new QSpacerItem(460, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_31->addItem(horizontalSpacer_24);

        pwMaxScanTimeSpinBox = new QSpinBox(limitFrame_20);
        pwMaxScanTimeSpinBox->setObjectName(QString::fromUtf8("pwMaxScanTimeSpinBox"));
        pwMaxScanTimeSpinBox->setMinimumSize(QSize(70, 0));
        pwMaxScanTimeSpinBox->setMaximum(999);

        horizontalLayout_31->addWidget(pwMaxScanTimeSpinBox);


        verticalLayout->addWidget(limitFrame_20);

        limitFrame_21 = new QFrame(scrollAreaWidgetContents);
        limitFrame_21->setObjectName(QString::fromUtf8("limitFrame_21"));
        limitFrame_21->setMinimumSize(QSize(0, 0));
        limitFrame_21->setFrameShape(QFrame::NoFrame);
        limitFrame_21->setFrameShadow(QFrame::Raised);
        horizontalLayout_32 = new QHBoxLayout(limitFrame_21);
        horizontalLayout_32->setObjectName(QString::fromUtf8("horizontalLayout_32"));
        horizontalLayout_32->setContentsMargins(-1, 2, -1, 2);
        pwMaxRecursionHWP3CheckBox = new QCheckBox(limitFrame_21);
        pwMaxRecursionHWP3CheckBox->setObjectName(QString::fromUtf8("pwMaxRecursionHWP3CheckBox"));

        horizontalLayout_32->addWidget(pwMaxRecursionHWP3CheckBox);

        horizontalSpacer_25 = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_32->addItem(horizontalSpacer_25);

        pwMaxRecursionHWP3SpinBox = new QSpinBox(limitFrame_21);
        pwMaxRecursionHWP3SpinBox->setObjectName(QString::fromUtf8("pwMaxRecursionHWP3SpinBox"));
        pwMaxRecursionHWP3SpinBox->setMinimumSize(QSize(70, 0));
        pwMaxRecursionHWP3SpinBox->setMaximum(999);

        horizontalLayout_32->addWidget(pwMaxRecursionHWP3SpinBox);


        verticalLayout->addWidget(limitFrame_21);

        limitFrame_22 = new QFrame(scrollAreaWidgetContents);
        limitFrame_22->setObjectName(QString::fromUtf8("limitFrame_22"));
        limitFrame_22->setMinimumSize(QSize(0, 0));
        limitFrame_22->setFrameShape(QFrame::NoFrame);
        limitFrame_22->setFrameShadow(QFrame::Raised);
        horizontalLayout_33 = new QHBoxLayout(limitFrame_22);
        horizontalLayout_33->setObjectName(QString::fromUtf8("horizontalLayout_33"));
        horizontalLayout_33->setContentsMargins(-1, 2, -1, 2);
        pwMaxCallsPCREMatchFunctionCheckBox = new QCheckBox(limitFrame_22);
        pwMaxCallsPCREMatchFunctionCheckBox->setObjectName(QString::fromUtf8("pwMaxCallsPCREMatchFunctionCheckBox"));

        horizontalLayout_33->addWidget(pwMaxCallsPCREMatchFunctionCheckBox);

        horizontalSpacer_26 = new QSpacerItem(386, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_33->addItem(horizontalSpacer_26);

        pwMaxCallsPCREMatchFunctionSpinBox = new QSpinBox(limitFrame_22);
        pwMaxCallsPCREMatchFunctionSpinBox->setObjectName(QString::fromUtf8("pwMaxCallsPCREMatchFunctionSpinBox"));
        pwMaxCallsPCREMatchFunctionSpinBox->setMinimumSize(QSize(70, 0));

        horizontalLayout_33->addWidget(pwMaxCallsPCREMatchFunctionSpinBox);


        verticalLayout->addWidget(limitFrame_22);

        limitFrame_23 = new QFrame(scrollAreaWidgetContents);
        limitFrame_23->setObjectName(QString::fromUtf8("limitFrame_23"));
        limitFrame_23->setMinimumSize(QSize(0, 0));
        limitFrame_23->setFrameShape(QFrame::NoFrame);
        limitFrame_23->setFrameShadow(QFrame::Raised);
        horizontalLayout_34 = new QHBoxLayout(limitFrame_23);
        horizontalLayout_34->setObjectName(QString::fromUtf8("horizontalLayout_34"));
        horizontalLayout_34->setContentsMargins(-1, 2, -1, 2);
        pwMaxRecursionCallsPCREMatchFunctionCheckBox = new QCheckBox(limitFrame_23);
        pwMaxRecursionCallsPCREMatchFunctionCheckBox->setObjectName(QString::fromUtf8("pwMaxRecursionCallsPCREMatchFunctionCheckBox"));

        horizontalLayout_34->addWidget(pwMaxRecursionCallsPCREMatchFunctionCheckBox);

        horizontalSpacer_27 = new QSpacerItem(325, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_34->addItem(horizontalSpacer_27);

        pwMaxRecursionCallsPCREMatchFunctionCpinBox = new QSpinBox(limitFrame_23);
        pwMaxRecursionCallsPCREMatchFunctionCpinBox->setObjectName(QString::fromUtf8("pwMaxRecursionCallsPCREMatchFunctionCpinBox"));
        pwMaxRecursionCallsPCREMatchFunctionCpinBox->setMinimumSize(QSize(70, 0));

        horizontalLayout_34->addWidget(pwMaxRecursionCallsPCREMatchFunctionCpinBox);


        verticalLayout->addWidget(limitFrame_23);

        limitFrame_24 = new QFrame(scrollAreaWidgetContents);
        limitFrame_24->setObjectName(QString::fromUtf8("limitFrame_24"));
        limitFrame_24->setMinimumSize(QSize(0, 0));
        limitFrame_24->setFrameShape(QFrame::NoFrame);
        limitFrame_24->setFrameShadow(QFrame::Raised);
        horizontalLayout_35 = new QHBoxLayout(limitFrame_24);
        horizontalLayout_35->setObjectName(QString::fromUtf8("horizontalLayout_35"));
        horizontalLayout_35->setContentsMargins(-1, 2, -1, 2);
        pwMaxPCREFileSizeCheckBox = new QCheckBox(limitFrame_24);
        pwMaxPCREFileSizeCheckBox->setObjectName(QString::fromUtf8("pwMaxPCREFileSizeCheckBox"));

        horizontalLayout_35->addWidget(pwMaxPCREFileSizeCheckBox);

        horizontalSpacer_28 = new QSpacerItem(403, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_35->addItem(horizontalSpacer_28);

        pwMaxPCREFileSizeSpinBox = new QSpinBox(limitFrame_24);
        pwMaxPCREFileSizeSpinBox->setObjectName(QString::fromUtf8("pwMaxPCREFileSizeSpinBox"));
        pwMaxPCREFileSizeSpinBox->setMinimumSize(QSize(70, 0));

        horizontalLayout_35->addWidget(pwMaxPCREFileSizeSpinBox);

        pwMaxPCREFileSizeComboBox = new QComboBox(limitFrame_24);
        pwMaxPCREFileSizeComboBox->addItem(QString());
        pwMaxPCREFileSizeComboBox->addItem(QString());
        pwMaxPCREFileSizeComboBox->addItem(QString());
        pwMaxPCREFileSizeComboBox->setObjectName(QString::fromUtf8("pwMaxPCREFileSizeComboBox"));
        pwMaxPCREFileSizeComboBox->setMinimumSize(QSize(70, 0));

        horizontalLayout_35->addWidget(pwMaxPCREFileSizeComboBox);


        verticalLayout->addWidget(limitFrame_24);

        limitFrame_25 = new QFrame(scrollAreaWidgetContents);
        limitFrame_25->setObjectName(QString::fromUtf8("limitFrame_25"));
        limitFrame_25->setMinimumSize(QSize(0, 0));
        limitFrame_25->setFrameShape(QFrame::NoFrame);
        limitFrame_25->setFrameShadow(QFrame::Raised);
        horizontalLayout_36 = new QHBoxLayout(limitFrame_25);
        horizontalLayout_36->setObjectName(QString::fromUtf8("horizontalLayout_36"));
        horizontalLayout_36->setContentsMargins(-1, 2, -1, 2);
        pwdatabaseOutdatedCheckbox = new QCheckBox(limitFrame_25);
        pwdatabaseOutdatedCheckbox->setObjectName(QString::fromUtf8("pwdatabaseOutdatedCheckbox"));

        horizontalLayout_36->addWidget(pwdatabaseOutdatedCheckbox);

        horizontalSpacer_29 = new QSpacerItem(388, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_36->addItem(horizontalSpacer_29);

        pwdatabaseOutdatedSpinBox = new QSpinBox(limitFrame_25);
        pwdatabaseOutdatedSpinBox->setObjectName(QString::fromUtf8("pwdatabaseOutdatedSpinBox"));
        pwdatabaseOutdatedSpinBox->setMinimumSize(QSize(70, 0));
        pwdatabaseOutdatedSpinBox->setMinimum(1);

        horizontalLayout_36->addWidget(pwdatabaseOutdatedSpinBox);


        verticalLayout->addWidget(limitFrame_25);

        scrollArea->setWidget(scrollAreaWidgetContents);

        gridLayout_6->addWidget(scrollArea, 1, 0, 1, 1);

        stackedWidget->addWidget(wizardPage_6);
        wizardPage_7 = new QWidget();
        wizardPage_7->setObjectName(QString::fromUtf8("wizardPage_7"));
        gridLayout_12 = new QGridLayout(wizardPage_7);
        gridLayout_12->setObjectName(QString::fromUtf8("gridLayout_12"));
        frame04 = new QFrame(wizardPage_7);
        frame04->setObjectName(QString::fromUtf8("frame04"));
        frame04->setMinimumSize(QSize(0, 0));
        frame04->setFrameShape(QFrame::NoFrame);
        frame04->setFrameShadow(QFrame::Raised);
        horizontalLayout_40 = new QHBoxLayout(frame04);
        horizontalLayout_40->setObjectName(QString::fromUtf8("horizontalLayout_40"));
        horizontalLayout_40->setContentsMargins(-1, 2, -1, 2);
        pwonlyScanDirCheckBox = new QCheckBox(frame04);
        pwonlyScanDirCheckBox->setObjectName(QString::fromUtf8("pwonlyScanDirCheckBox"));

        horizontalLayout_40->addWidget(pwonlyScanDirCheckBox);

        pwonlyScanDirLineEdit = new QLineEdit(frame04);
        pwonlyScanDirLineEdit->setObjectName(QString::fromUtf8("pwonlyScanDirLineEdit"));

        horizontalLayout_40->addWidget(pwonlyScanDirLineEdit);


        gridLayout_12->addWidget(frame04, 3, 0, 1, 2);

        frame03 = new QFrame(wizardPage_7);
        frame03->setObjectName(QString::fromUtf8("frame03"));
        frame03->setFrameShape(QFrame::NoFrame);
        frame03->setFrameShadow(QFrame::Raised);
        horizontalLayout_39 = new QHBoxLayout(frame03);
        horizontalLayout_39->setObjectName(QString::fromUtf8("horizontalLayout_39"));
        horizontalLayout_39->setContentsMargins(-1, 2, -1, 2);
        pwonlyScanFileNameCheckBox = new QCheckBox(frame03);
        pwonlyScanFileNameCheckBox->setObjectName(QString::fromUtf8("pwonlyScanFileNameCheckBox"));

        horizontalLayout_39->addWidget(pwonlyScanFileNameCheckBox);

        pwonlyScanFileNameLineEdit = new QLineEdit(frame03);
        pwonlyScanFileNameLineEdit->setObjectName(QString::fromUtf8("pwonlyScanFileNameLineEdit"));

        horizontalLayout_39->addWidget(pwonlyScanFileNameLineEdit);


        gridLayout_12->addWidget(frame03, 2, 0, 1, 2);

        frame_3 = new QFrame(wizardPage_7);
        frame_3->setObjectName(QString::fromUtf8("frame_3"));
        frame_3->setFrameShape(QFrame::Panel);
        frame_3->setFrameShadow(QFrame::Sunken);
        gridLayout_10 = new QGridLayout(frame_3);
        gridLayout_10->setObjectName(QString::fromUtf8("gridLayout_10"));
        pwPUAFrame = new QFrame(frame_3);
        pwPUAFrame->setObjectName(QString::fromUtf8("pwPUAFrame"));
        pwPUAFrame->setEnabled(false);
        pwPUAFrame->setFrameShape(QFrame::StyledPanel);
        pwPUAFrame->setFrameShadow(QFrame::Raised);
        gridLayout_11 = new QGridLayout(pwPUAFrame);
        gridLayout_11->setObjectName(QString::fromUtf8("gridLayout_11"));
        pwloadPUAPWToolRadioButton = new QRadioButton(pwPUAFrame);
        pwloadPUAPWToolRadioButton->setObjectName(QString::fromUtf8("pwloadPUAPWToolRadioButton"));
        pwloadPUAPWToolRadioButton->setAutoExclusive(false);

        gridLayout_11->addWidget(pwloadPUAPWToolRadioButton, 1, 0, 1, 1);

        pwloadPUANetToolSpyRadioButton = new QRadioButton(pwPUAFrame);
        pwloadPUANetToolSpyRadioButton->setObjectName(QString::fromUtf8("pwloadPUANetToolSpyRadioButton"));
        pwloadPUANetToolSpyRadioButton->setAutoExclusive(false);

        gridLayout_11->addWidget(pwloadPUANetToolSpyRadioButton, 6, 0, 1, 1);

        pwloadPUANetToolRadioButton = new QRadioButton(pwPUAFrame);
        pwloadPUANetToolRadioButton->setObjectName(QString::fromUtf8("pwloadPUANetToolRadioButton"));
        pwloadPUANetToolRadioButton->setChecked(false);
        pwloadPUANetToolRadioButton->setAutoExclusive(false);

        gridLayout_11->addWidget(pwloadPUANetToolRadioButton, 2, 0, 1, 1);

        pwloadPUAIRCRadioButton = new QRadioButton(pwPUAFrame);
        pwloadPUAIRCRadioButton->setObjectName(QString::fromUtf8("pwloadPUAIRCRadioButton"));
        pwloadPUAIRCRadioButton->setAutoExclusive(false);

        gridLayout_11->addWidget(pwloadPUAIRCRadioButton, 4, 0, 1, 1);

        pwloadPUARATRadioButton = new QRadioButton(pwPUAFrame);
        pwloadPUARATRadioButton->setObjectName(QString::fromUtf8("pwloadPUARATRadioButton"));
        pwloadPUARATRadioButton->setAutoExclusive(false);

        gridLayout_11->addWidget(pwloadPUARATRadioButton, 5, 0, 1, 1);

        pwloadPUAP2PRadioButton = new QRadioButton(pwPUAFrame);
        pwloadPUAP2PRadioButton->setObjectName(QString::fromUtf8("pwloadPUAP2PRadioButton"));
        pwloadPUAP2PRadioButton->setAutoExclusive(false);

        gridLayout_11->addWidget(pwloadPUAP2PRadioButton, 3, 0, 1, 1);

        pwloadPUAServerRadioButton = new QRadioButton(pwPUAFrame);
        pwloadPUAServerRadioButton->setObjectName(QString::fromUtf8("pwloadPUAServerRadioButton"));
        pwloadPUAServerRadioButton->setAutoExclusive(false);

        gridLayout_11->addWidget(pwloadPUAServerRadioButton, 7, 0, 1, 1);

        pwloadPUAScriptRadioButton = new QRadioButton(pwPUAFrame);
        pwloadPUAScriptRadioButton->setObjectName(QString::fromUtf8("pwloadPUAScriptRadioButton"));
        pwloadPUAScriptRadioButton->setChecked(false);
        pwloadPUAScriptRadioButton->setAutoExclusive(false);

        gridLayout_11->addWidget(pwloadPUAScriptRadioButton, 8, 0, 1, 1);

        pwloadPUAPackedRadioButon = new QRadioButton(pwPUAFrame);
        pwloadPUAPackedRadioButon->setObjectName(QString::fromUtf8("pwloadPUAPackedRadioButon"));
        pwloadPUAPackedRadioButon->setChecked(false);
        pwloadPUAPackedRadioButon->setAutoExclusive(false);

        gridLayout_11->addWidget(pwloadPUAPackedRadioButon, 0, 0, 1, 1);

        pwloadPUAAndrRadioButton = new QRadioButton(pwPUAFrame);
        pwloadPUAAndrRadioButton->setObjectName(QString::fromUtf8("pwloadPUAAndrRadioButton"));
        pwloadPUAAndrRadioButton->setAutoExclusive(false);

        gridLayout_11->addWidget(pwloadPUAAndrRadioButton, 0, 1, 1, 1);

        pwloadPUAJavaRadioButton = new QRadioButton(pwPUAFrame);
        pwloadPUAJavaRadioButton->setObjectName(QString::fromUtf8("pwloadPUAJavaRadioButton"));
        pwloadPUAJavaRadioButton->setAutoExclusive(false);

        gridLayout_11->addWidget(pwloadPUAJavaRadioButton, 1, 1, 1, 1);

        pwloadPUAOsxRadioButton = new QRadioButton(pwPUAFrame);
        pwloadPUAOsxRadioButton->setObjectName(QString::fromUtf8("pwloadPUAOsxRadioButton"));
        pwloadPUAOsxRadioButton->setAutoExclusive(false);

        gridLayout_11->addWidget(pwloadPUAOsxRadioButton, 2, 1, 1, 1);

        pwloadPUAToolRadioButton = new QRadioButton(pwPUAFrame);
        pwloadPUAToolRadioButton->setObjectName(QString::fromUtf8("pwloadPUAToolRadioButton"));
        pwloadPUAToolRadioButton->setAutoExclusive(false);

        gridLayout_11->addWidget(pwloadPUAToolRadioButton, 3, 1, 1, 1);

        pwloadPUAUnixRadioButton = new QRadioButton(pwPUAFrame);
        pwloadPUAUnixRadioButton->setObjectName(QString::fromUtf8("pwloadPUAUnixRadioButton"));
        pwloadPUAUnixRadioButton->setAutoExclusive(false);

        gridLayout_11->addWidget(pwloadPUAUnixRadioButton, 4, 1, 1, 1);

        pwloadPUAWinRadioButton = new QRadioButton(pwPUAFrame);
        pwloadPUAWinRadioButton->setObjectName(QString::fromUtf8("pwloadPUAWinRadioButton"));
        pwloadPUAWinRadioButton->setAutoExclusive(false);

        gridLayout_11->addWidget(pwloadPUAWinRadioButton, 5, 1, 1, 1);


        gridLayout_10->addWidget(pwPUAFrame, 1, 0, 1, 1);

        pwenablePUACheckBox = new QCheckBox(frame_3);
        pwenablePUACheckBox->setObjectName(QString::fromUtf8("pwenablePUACheckBox"));

        gridLayout_10->addWidget(pwenablePUACheckBox, 0, 0, 1, 1);


        gridLayout_12->addWidget(frame_3, 4, 0, 1, 2);

        frame01 = new QFrame(wizardPage_7);
        frame01->setObjectName(QString::fromUtf8("frame01"));
        frame01->setFrameShape(QFrame::NoFrame);
        frame01->setFrameShadow(QFrame::Raised);
        horizontalLayout_37 = new QHBoxLayout(frame01);
        horizontalLayout_37->setObjectName(QString::fromUtf8("horizontalLayout_37"));
        horizontalLayout_37->setContentsMargins(-1, 2, -1, 2);
        pwdontScanFileNameCheckBox = new QCheckBox(frame01);
        pwdontScanFileNameCheckBox->setObjectName(QString::fromUtf8("pwdontScanFileNameCheckBox"));

        horizontalLayout_37->addWidget(pwdontScanFileNameCheckBox);

        pwdontScanFileNameLineEdit = new QLineEdit(frame01);
        pwdontScanFileNameLineEdit->setObjectName(QString::fromUtf8("pwdontScanFileNameLineEdit"));

        horizontalLayout_37->addWidget(pwdontScanFileNameLineEdit);


        gridLayout_12->addWidget(frame01, 0, 0, 1, 2);

        frame02 = new QFrame(wizardPage_7);
        frame02->setObjectName(QString::fromUtf8("frame02"));
        frame02->setFrameShape(QFrame::NoFrame);
        frame02->setFrameShadow(QFrame::Raised);
        horizontalLayout_38 = new QHBoxLayout(frame02);
        horizontalLayout_38->setObjectName(QString::fromUtf8("horizontalLayout_38"));
        horizontalLayout_38->setContentsMargins(-1, 2, -1, 2);
        pwdontScanDirCheckBox = new QCheckBox(frame02);
        pwdontScanDirCheckBox->setObjectName(QString::fromUtf8("pwdontScanDirCheckBox"));

        horizontalLayout_38->addWidget(pwdontScanDirCheckBox);

        pwdontScanDirLineEdit = new QLineEdit(frame02);
        pwdontScanDirLineEdit->setObjectName(QString::fromUtf8("pwdontScanDirLineEdit"));

        horizontalLayout_38->addWidget(pwdontScanDirLineEdit);


        gridLayout_12->addWidget(frame02, 1, 0, 1, 2);

        stackedWidget->addWidget(wizardPage_7);

        gridLayout_4->addWidget(stackedWidget, 1, 0, 1, 7);

        stackedWidget->raise();
        frame->raise();
        previousButton->raise();
        nextButton->raise();
        createButton->raise();
        cancelButton->raise();

        retranslateUi(ProfileWizardDialog);
        QObject::connect(cancelButton, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_cancleButtonClicked()));
        QObject::connect(previousButton, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_previousButtonClicked()));
        QObject::connect(nextButton, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_nextButtonClicked()));
        QObject::connect(profileNameLineEdit, SIGNAL(textChanged(QString)), ProfileWizardDialog, SLOT(slot_checkNavigationButtons()));
        QObject::connect(pwenablePUACheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_enablePUACheckBoxActivated()));
        QObject::connect(basePathButton, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_rootButtonClicked()));
        QObject::connect(homePathButton, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_homeButtonClicked()));
        QObject::connect(treeView, SIGNAL(clicked(QModelIndex)), ProfileWizardDialog, SLOT(slot_listChanged()));
        QObject::connect(pwselectLVDButton, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_loadAllSupportedDBButtonClicked()));
        QObject::connect(pwselectSCRFButton, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_saveScanReportToFileButtonClicked()));
        QObject::connect(pwselectSFFButton, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_scanFromFileButtonClicked()));
        QObject::connect(pwselectTFButton, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_createTempFilesButtonClicked()));
        QObject::connect(pwselectMDButton, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_moveInfectedFilesButtonClicked()));
        QObject::connect(pwselectCFButton, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_copyInfectedFilesButtonClicked()));
        QObject::connect(createButton, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_createButtonClicked()));
        QObject::connect(showHiddenDirsCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_hiddenDirsCheckBoxClicked()));
        QObject::connect(loadVirusDatabaseCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_directoryCheckBoxesClicked()));
        QObject::connect(scanReportToFileCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_directoryCheckBoxesClicked()));
        QObject::connect(scanFilesFromFileCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_directoryCheckBoxesClicked()));
        QObject::connect(tempFileCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_directoryCheckBoxesClicked()));
        QObject::connect(moveDirectoryCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_directoryCheckBoxesClicked()));
        QObject::connect(followDirectorySymlinksCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_directoryCheckBoxesClicked()));
        QObject::connect(followFileSymlinksCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_directoryCheckBoxesClicked()));
        QObject::connect(copyDirectoryCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_directoryCheckBoxesClicked()));
        QObject::connect(pwfilesLargerThanThisCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_scanLimitsCheckBoxClicked()));
        QObject::connect(pwmaxAmountForContainerCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_scanLimitsCheckBoxClicked()));
        QObject::connect(pwmaxNumberForContainerCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_scanLimitsCheckBoxClicked()));
        QObject::connect(pwmaxArchiveRecursionForContainerCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_scanLimitsCheckBoxClicked()));
        QObject::connect(pwmaxDirRecursionLevelCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_scanLimitsCheckBoxClicked()));
        QObject::connect(pwmaxSizeFileForPECheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_scanLimitsCheckBoxClicked()));
        QObject::connect(pwmaxSizeHTMLFileToNormalizeCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_scanLimitsCheckBoxClicked()));
        QObject::connect(pwmaxSizeOfNormalizedHTMLFileCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_scanLimitsCheckBoxClicked()));
        QObject::connect(pwmaxSizeOfScriptFileToNormalizeCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_scanLimitsCheckBoxClicked()));
        QObject::connect(pwmaxSizeZipToTypeReanalzeCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_scanLimitsCheckBoxClicked()));
        QObject::connect(pwmaxNumberOfPartitionsInDiskImageCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_scanLimitsCheckBoxClicked()));
        QObject::connect(pwmaxNumberOfIconsInPEFileCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_scanLimitsCheckBoxClicked()));
        QObject::connect(pwnumberOfSecondsForResponseCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_scanLimitsCheckBoxClicked()));
        QObject::connect(pwBytecodeTimeoutCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_scanLimitsCheckBoxClicked()));
        QObject::connect(pwExecutionStatisticsCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_scanLimitsCheckBoxClicked()));
        QObject::connect(pwstructuredSSNFormatCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_scanLimitsCheckBoxClicked()));
        QObject::connect(pwStructuredSSNCountCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_scanLimitsCheckBoxClicked()));
        QObject::connect(pwStructuredCCCountCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_scanLimitsCheckBoxClicked()));
        QObject::connect(pwStructuredCCModeCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_scanLimitsCheckBoxClicked()));
        QObject::connect(pwMaxScanTimeCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_scanLimitsCheckBoxClicked()));
        QObject::connect(pwMaxRecursionHWP3CheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_scanLimitsCheckBoxClicked()));
        QObject::connect(pwMaxCallsPCREMatchFunctionCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_scanLimitsCheckBoxClicked()));
        QObject::connect(pwMaxRecursionCallsPCREMatchFunctionCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_scanLimitsCheckBoxClicked()));
        QObject::connect(pwMaxPCREFileSizeCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_scanLimitsCheckBoxClicked()));
        QObject::connect(pwdatabaseOutdatedCheckbox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_scanLimitsCheckBoxClicked()));
        QObject::connect(pwdontScanFileNameCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_highlightSettings()));
        QObject::connect(pwdontScanDirCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_highlightSettings()));
        QObject::connect(pwonlyScanFileNameCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_highlightSettings()));
        QObject::connect(pwonlyScanDirCheckBox, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_highlightSettings()));
        QObject::connect(pwloadPUAPackedRadioButon, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_highlightSettings()));
        QObject::connect(pwloadPUAPWToolRadioButton, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_highlightSettings()));
        QObject::connect(pwloadPUANetToolRadioButton, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_highlightSettings()));
        QObject::connect(pwloadPUAP2PRadioButton, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_highlightSettings()));
        QObject::connect(pwloadPUAIRCRadioButton, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_highlightSettings()));
        QObject::connect(pwloadPUARATRadioButton, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_highlightSettings()));
        QObject::connect(pwloadPUANetToolSpyRadioButton, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_highlightSettings()));
        QObject::connect(pwloadPUAServerRadioButton, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_highlightSettings()));
        QObject::connect(pwloadPUAScriptRadioButton, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_highlightSettings()));
        QObject::connect(pwloadPUAAndrRadioButton, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_highlightSettings()));
        QObject::connect(pwloadPUAJavaRadioButton, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_highlightSettings()));
        QObject::connect(pwloadPUAOsxRadioButton, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_highlightSettings()));
        QObject::connect(pwloadPUAToolRadioButton, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_highlightSettings()));
        QObject::connect(pwloadPUAUnixRadioButton, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_highlightSettings()));
        QObject::connect(pwloadPUAWinRadioButton, SIGNAL(clicked()), ProfileWizardDialog, SLOT(slot_highlightSettings()));

        stackedWidget->setCurrentIndex(0);


        QMetaObject::connectSlotsByName(ProfileWizardDialog);
    } // setupUi

    void retranslateUi(QDialog *ProfileWizardDialog)
    {
        ProfileWizardDialog->setWindowTitle(QCoreApplication::translate("ProfileWizardDialog", "Form", nullptr));
        label_2->setText(QString());
        label_3->setText(QCoreApplication::translate("ProfileWizardDialog", "Profile Wizard", nullptr));
        previousButton->setText(QCoreApplication::translate("ProfileWizardDialog", "Back", nullptr));
        nextButton->setText(QCoreApplication::translate("ProfileWizardDialog", "Next", nullptr));
        createButton->setText(QCoreApplication::translate("ProfileWizardDialog", "Create", nullptr));
        cancelButton->setText(QCoreApplication::translate("ProfileWizardDialog", "Cancel", nullptr));
        introductionTextLabel->setHtml(QCoreApplication::translate("ProfileWizardDialog", "<!DOCTYPE HTML PUBLIC \"-//W3C//DTD HTML 4.0//EN\" \"http://www.w3.org/TR/REC-html40/strict.dtd\">\n"
"<html><head><meta name=\"qrichtext\" content=\"1\" /><meta charset=\"utf-8\" /><style type=\"text/css\">\n"
"p, li { white-space: pre-wrap; }\n"
"hr { height: 1px; border-width: 0; }\n"
"li.unchecked::marker { content: \"\\2610\"; }\n"
"li.checked::marker { content: \"\\2612\"; }\n"
"</style></head><body style=\" font-family:'Noto Sans'; font-size:13pt; font-weight:400; font-style:normal;\">\n"
"<p align=\"justify\" style=\" margin-top:12px; margin-bottom:12px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\"><span style=\" font-family:'Adobe Helvetica'; font-size:12pt;\">Welcom to the Profile Wizard.</span></p>\n"
"<p align=\"justify\" style=\" margin-top:12px; margin-bottom:12px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\"><span style=\" font-family:'Adobe Helvetica'; font-size:12pt;\">This Wizard will guide you through the steps to create a new profile"
                        ".</span></p>\n"
"<p align=\"justify\" style=\" margin-top:12px; margin-bottom:12px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\"><span style=\" font-family:'Adobe Helvetica'; font-size:12pt;\">What is a profile? A profile is a set of settings for the virus scanner</span></p>\n"
"<p align=\"justify\" style=\" margin-top:12px; margin-bottom:12px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\"><span style=\" font-family:'Adobe Helvetica'; font-size:12pt;\">to control the behaviour and the actions the virus scanner takes.</span></p>\n"
"<p align=\"justify\" style=\" margin-top:12px; margin-bottom:12px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\"><span style=\" font-family:'Adobe Helvetica'; font-size:12pt;\">Here you set up the log behaviour, log file to use, whether to scan</span></p>\n"
"<p align=\"justify\" style=\" margin-top:12px; margin-bottom:12px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\"><"
                        "span style=\" font-family:'Adobe Helvetica'; font-size:12pt;\">recursively and what to do if a virus was found.</span></p></body></html>", nullptr));
        profileNameLabel->setText(QCoreApplication::translate("ProfileWizardDialog", "Profile name:", nullptr));
        descriptionsLabel->setText(QCoreApplication::translate("ProfileWizardDialog", "First of all please enter a unique name for the profile.", nullptr));
        virusFoundLabel->setText(QCoreApplication::translate("ProfileWizardDialog", "When a virus is found", nullptr));
        virusFoundComboBox->setItemText(0, QCoreApplication::translate("ProfileWizardDialog", "just report", nullptr));
        virusFoundComboBox->setItemText(1, QCoreApplication::translate("ProfileWizardDialog", "remove file (be careful)", nullptr));
        virusFoundComboBox->setItemText(2, QCoreApplication::translate("ProfileWizardDialog", "move file to qurantine folder", nullptr));
        virusFoundComboBox->setItemText(3, QCoreApplication::translate("ProfileWizardDialog", "copy file to quarantine folder", nullptr));

        recursivCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "scan recursive", nullptr));
        showHiddenDirsCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "show hidden folders", nullptr));
        homePathButton->setText(QCoreApplication::translate("ProfileWizardDialog", "Home", nullptr));
        pathLabel->setText(QCoreApplication::translate("ProfileWizardDialog", "Pathes", nullptr));
        basePathButton->setText(QCoreApplication::translate("ProfileWizardDialog", "Root", nullptr));
        availableOptionsLabel->setText(QCoreApplication::translate("ProfileWizardDialog", "Options", nullptr));
        label->setText(QCoreApplication::translate("ProfileWizardDialog", "Select Scan Options", nullptr));
        followFileSymlinksCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Follow file symlinks", nullptr));
        followFileSymlinksComboBox->setItemText(0, QCoreApplication::translate("ProfileWizardDialog", "never", nullptr));
        followFileSymlinksComboBox->setItemText(1, QCoreApplication::translate("ProfileWizardDialog", "direct", nullptr));
        followFileSymlinksComboBox->setItemText(2, QCoreApplication::translate("ProfileWizardDialog", "always", nullptr));

        scanReportToFileCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Save scan report to FILE", nullptr));
        pwselectSCRFButton->setText(QCoreApplication::translate("ProfileWizardDialog", "...", nullptr));
        followDirectorySymlinksCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Follow directory symlinks", nullptr));
        followDirectorySymlinksComboBox->setItemText(0, QCoreApplication::translate("ProfileWizardDialog", "never", nullptr));
        followDirectorySymlinksComboBox->setItemText(1, QCoreApplication::translate("ProfileWizardDialog", "direct", nullptr));
        followDirectorySymlinksComboBox->setItemText(2, QCoreApplication::translate("ProfileWizardDialog", "always", nullptr));

        loadVirusDatabaseCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Load all supported db files from DIR", nullptr));
        pwselectLVDButton->setText(QCoreApplication::translate("ProfileWizardDialog", "...", nullptr));
        scanFilesFromFileCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Scan files from file", nullptr));
        pwselectSFFButton->setText(QCoreApplication::translate("ProfileWizardDialog", "...", nullptr));
        label_4->setText(QCoreApplication::translate("ProfileWizardDialog", "Select  additional Options", nullptr));
        tempFileCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Create temporary files in DIRECTORY", nullptr));
        pwselectTFButton->setText(QCoreApplication::translate("ProfileWizardDialog", "...", nullptr));
        copyDirectoryCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Copy infected files into DIRECTORY", nullptr));
        pwselectCFButton->setText(QCoreApplication::translate("ProfileWizardDialog", "...", nullptr));
        moveDirectoryCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Move infected files into DIRECTORY", nullptr));
        pwselectMDButton->setText(QCoreApplication::translate("ProfileWizardDialog", "...", nullptr));
        label_5->setText(QCoreApplication::translate("ProfileWizardDialog", "Select  Limitation Options", nullptr));
        pwfilesLargerThanThisCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Files larger than this will be skipped and assumed clean", nullptr));
        pwfilesLargerThanThisComboBox->setItemText(0, QString());
        pwfilesLargerThanThisComboBox->setItemText(1, QCoreApplication::translate("ProfileWizardDialog", "K", nullptr));
        pwfilesLargerThanThisComboBox->setItemText(2, QCoreApplication::translate("ProfileWizardDialog", "M", nullptr));

        pwmaxAmountForContainerComboBox->setItemText(0, QString());
        pwmaxAmountForContainerComboBox->setItemText(1, QCoreApplication::translate("ProfileWizardDialog", "K", nullptr));
        pwmaxAmountForContainerComboBox->setItemText(2, QCoreApplication::translate("ProfileWizardDialog", "M", nullptr));

        pwmaxAmountForContainerCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "The maximum amount of data to scan for each container file", nullptr));
        pwmaxNumberForContainerCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "The maximum number of files to scan for each container file", nullptr));
        pwmaxNumberForContainerComboBox->setItemText(0, QString());
        pwmaxNumberForContainerComboBox->setItemText(1, QCoreApplication::translate("ProfileWizardDialog", "K", nullptr));
        pwmaxNumberForContainerComboBox->setItemText(2, QCoreApplication::translate("ProfileWizardDialog", "M", nullptr));

        pwmaxArchiveRecursionForContainerCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Maximum archive recursion level for container file", nullptr));
        pwmaxArchiveRecursionForContainerComboBox->setItemText(0, QString());
        pwmaxArchiveRecursionForContainerComboBox->setItemText(1, QCoreApplication::translate("ProfileWizardDialog", "K", nullptr));
        pwmaxArchiveRecursionForContainerComboBox->setItemText(2, QCoreApplication::translate("ProfileWizardDialog", "M", nullptr));

        pwmaxDirRecursionLevelCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Maximum directory recursion level", nullptr));
        pwmaxDirRecursionLevelComboBox->setItemText(0, QString());
        pwmaxDirRecursionLevelComboBox->setItemText(1, QCoreApplication::translate("ProfileWizardDialog", "K", nullptr));
        pwmaxDirRecursionLevelComboBox->setItemText(2, QCoreApplication::translate("ProfileWizardDialog", "M", nullptr));

        pwmaxSizeFileForPECheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Maximum size file to check for embedded PE", nullptr));
        pwmaxSizeFileForPEComboBox->setItemText(0, QString());
        pwmaxSizeFileForPEComboBox->setItemText(1, QCoreApplication::translate("ProfileWizardDialog", "K", nullptr));
        pwmaxSizeFileForPEComboBox->setItemText(2, QCoreApplication::translate("ProfileWizardDialog", "M", nullptr));

        pwmaxSizeHTMLFileToNormalizeCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Maximum size of HTML file to normalize", nullptr));
        pwmaxSizeHTMLFileToNormalizeComboBox->setItemText(0, QString());
        pwmaxSizeHTMLFileToNormalizeComboBox->setItemText(1, QCoreApplication::translate("ProfileWizardDialog", "K", nullptr));
        pwmaxSizeHTMLFileToNormalizeComboBox->setItemText(2, QCoreApplication::translate("ProfileWizardDialog", "M", nullptr));

        pwmaxSizeOfNormalizedHTMLFileCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Maximum size of normalized HTML file to scan", nullptr));
        pwmaxSizeOfNormalizedHTMLFileComboBox->setItemText(0, QString());
        pwmaxSizeOfNormalizedHTMLFileComboBox->setItemText(1, QCoreApplication::translate("ProfileWizardDialog", "K", nullptr));
        pwmaxSizeOfNormalizedHTMLFileComboBox->setItemText(2, QCoreApplication::translate("ProfileWizardDialog", "M", nullptr));

        pwmaxSizeOfScriptFileToNormalizeCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Maximum size of script file to normalize", nullptr));
        pwmaxSizeOfScriptFileToNormalizeComboBox->setItemText(0, QString());
        pwmaxSizeOfScriptFileToNormalizeComboBox->setItemText(1, QCoreApplication::translate("ProfileWizardDialog", "K", nullptr));
        pwmaxSizeOfScriptFileToNormalizeComboBox->setItemText(2, QCoreApplication::translate("ProfileWizardDialog", "M", nullptr));

        pwmaxSizeZipToTypeReanalzeCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Maximum size zip to type reanalyze", nullptr));
        pwmaxSizeZipToTypeReanalzeComboBox->setItemText(0, QString());
        pwmaxSizeZipToTypeReanalzeComboBox->setItemText(1, QCoreApplication::translate("ProfileWizardDialog", "K", nullptr));
        pwmaxSizeZipToTypeReanalzeComboBox->setItemText(2, QCoreApplication::translate("ProfileWizardDialog", "M", nullptr));

        pwmaxNumberOfPartitionsInDiskImageCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Maximum number of partitions in disk image to be scanned", nullptr));
        pwmaxNumberOfPartitionsInDiskImageComboBox->setItemText(0, QString());
        pwmaxNumberOfPartitionsInDiskImageComboBox->setItemText(1, QCoreApplication::translate("ProfileWizardDialog", "K", nullptr));
        pwmaxNumberOfPartitionsInDiskImageComboBox->setItemText(2, QCoreApplication::translate("ProfileWizardDialog", "M", nullptr));

        pwmaxNumberOfIconsInPEFileCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Maximum number of icons in PE file to be scanned", nullptr));
        pwmaxNumberOfIconsInPEFileComboBox->setItemText(0, QString());
        pwmaxNumberOfIconsInPEFileComboBox->setItemText(1, QCoreApplication::translate("ProfileWizardDialog", "K", nullptr));
        pwmaxNumberOfIconsInPEFileComboBox->setItemText(2, QCoreApplication::translate("ProfileWizardDialog", "M", nullptr));

        pwnumberOfSecondsForResponseCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Minimum number of seconds to Wait for Response", nullptr));
        pwBytecodeTimeoutCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Bytecode timeout in milliseconds", nullptr));
        pwExecutionStatisticsCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Collect and print execution statistics", nullptr));
        pwExecutionStatisticsComboBox->setItemText(0, QCoreApplication::translate("ProfileWizardDialog", "none", nullptr));
        pwExecutionStatisticsComboBox->setItemText(1, QCoreApplication::translate("ProfileWizardDialog", "bytecode", nullptr));
        pwExecutionStatisticsComboBox->setItemText(2, QCoreApplication::translate("ProfileWizardDialog", "pcre", nullptr));

        pwstructuredSSNFormatCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Structured SSN Format", nullptr));
        pwStructuredSSNFormatComboBox->setItemText(0, QCoreApplication::translate("ProfileWizardDialog", "normal", nullptr));
        pwStructuredSSNFormatComboBox->setItemText(1, QCoreApplication::translate("ProfileWizardDialog", "stripped", nullptr));
        pwStructuredSSNFormatComboBox->setItemText(2, QCoreApplication::translate("ProfileWizardDialog", "both", nullptr));

        pwStructuredSSNCountCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Structured SSN Count", nullptr));
        pwStructuredCCCountCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Structured CC Count", nullptr));
        pwStructuredCCModeCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Structured CC Mode", nullptr));
        pwStructuredCCModeComboBox->setItemText(0, QCoreApplication::translate("ProfileWizardDialog", "credit debit and private label", nullptr));
        pwStructuredCCModeComboBox->setItemText(1, QCoreApplication::translate("ProfileWizardDialog", "credit cards only", nullptr));

        pwMaxScanTimeCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Maximum Scan Time in ms", nullptr));
        pwMaxRecursionHWP3CheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Maximum recursion HWP3 parsing function", nullptr));
        pwMaxCallsPCREMatchFunctionCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Maximum calls to PCRE match function", nullptr));
        pwMaxRecursionCallsPCREMatchFunctionCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Maximum recursion calls to PCRE match function", nullptr));
        pwMaxPCREFileSizeCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Maximum PCRE file size", nullptr));
        pwMaxPCREFileSizeComboBox->setItemText(0, QString());
        pwMaxPCREFileSizeComboBox->setItemText(1, QCoreApplication::translate("ProfileWizardDialog", "K", nullptr));
        pwMaxPCREFileSizeComboBox->setItemText(2, QCoreApplication::translate("ProfileWizardDialog", "M", nullptr));

        pwdatabaseOutdatedCheckbox->setText(QCoreApplication::translate("ProfileWizardDialog", "Fail if virus database is older than days", nullptr));
        pwonlyScanDirCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Only scan directories matching REGEX", nullptr));
        pwonlyScanFileNameCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Only scan file names matching REGEX", nullptr));
        pwloadPUAPWToolRadioButton->setText(QCoreApplication::translate("ProfileWizardDialog", "Load PUA sigs of category PWTool", nullptr));
        pwloadPUANetToolSpyRadioButton->setText(QCoreApplication::translate("ProfileWizardDialog", "Load PUA sigs of category NetToolSpy", nullptr));
        pwloadPUANetToolRadioButton->setText(QCoreApplication::translate("ProfileWizardDialog", "Load PUA sigs of category NetTool", nullptr));
        pwloadPUAIRCRadioButton->setText(QCoreApplication::translate("ProfileWizardDialog", "Load PUA sigs of category IRC", nullptr));
        pwloadPUARATRadioButton->setText(QCoreApplication::translate("ProfileWizardDialog", "Load PUA sigs of category RAT", nullptr));
        pwloadPUAP2PRadioButton->setText(QCoreApplication::translate("ProfileWizardDialog", "Load PUA sigs of category P2P", nullptr));
        pwloadPUAServerRadioButton->setText(QCoreApplication::translate("ProfileWizardDialog", "Load PUA sigs of category Server", nullptr));
        pwloadPUAScriptRadioButton->setText(QCoreApplication::translate("ProfileWizardDialog", "Load PUA sigs of category Script", nullptr));
        pwloadPUAPackedRadioButon->setText(QCoreApplication::translate("ProfileWizardDialog", "Load PUA sigs of category Packed", nullptr));
        pwloadPUAAndrRadioButton->setText(QCoreApplication::translate("ProfileWizardDialog", "Load PUA sigs of category Andr", nullptr));
        pwloadPUAJavaRadioButton->setText(QCoreApplication::translate("ProfileWizardDialog", "Load PUA sigs of category Java", nullptr));
        pwloadPUAOsxRadioButton->setText(QCoreApplication::translate("ProfileWizardDialog", "Load PUA sigs of category Osx", nullptr));
        pwloadPUAToolRadioButton->setText(QCoreApplication::translate("ProfileWizardDialog", "Load PUA sigs of category Tool", nullptr));
        pwloadPUAUnixRadioButton->setText(QCoreApplication::translate("ProfileWizardDialog", "Load PUA sigs of category Unix", nullptr));
        pwloadPUAWinRadioButton->setText(QCoreApplication::translate("ProfileWizardDialog", "Load PUA sigs of category Win", nullptr));
        pwenablePUACheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Use Signatures for Potentially Unwanted Applications", nullptr));
        pwdontScanFileNameCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Don't scan file names matching REGEX", nullptr));
        pwdontScanDirCheckBox->setText(QCoreApplication::translate("ProfileWizardDialog", "Don't scan directories matching REGEX", nullptr));
    } // retranslateUi

};

namespace Ui {
    class ProfileWizardDialog: public Ui_ProfileWizardDialog {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_PROFILEWIZARDDIALOG_H
