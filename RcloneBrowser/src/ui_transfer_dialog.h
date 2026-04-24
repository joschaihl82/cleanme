/********************************************************************************
** Form generated from reading UI file 'transfer_dialog.ui'
**
** Created by: Qt User Interface Compiler version 5.15.18
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_TRANSFER_DIALOG_H
#define UI_TRANSFER_DIALOG_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDialog>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPlainTextEdit>
#include <QtWidgets/QRadioButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_TransferDialog
{
public:
    QGridLayout *gridLayout;
    QWidget *pathGroup;
    QGridLayout *gridLayout_3;
    QLabel *label_14;
    QToolButton *buttonSourceFolder;
    QToolButton *buttonDefaultSource;
    QLineEdit *textSource;
    QToolButton *buttonSourceFile;
    QLabel *label_13;
    QToolButton *buttonDest;
    QToolButton *buttonDefaultDest;
    QLineEdit *textDest;
    QTabWidget *tabWidget;
    QWidget *tab1;
    QGridLayout *gridLayout_2;
    QGroupBox *groupBox;
    QVBoxLayout *verticalLayout;
    QCheckBox *checkisDriveSharedWithMe;
    QCheckBox *checkSameFilesystem;
    QCheckBox *checkDontUpdateModified;
    QLabel *label_12;
    QLineEdit *textExtra;
    QLabel *label_15;
    QLineEdit *textDescription;
    QGroupBox *skipFilesGroup;
    QGridLayout *gridLayout_4;
    QCheckBox *checkSkipExisting;
    QSpacerItem *verticalSpacer_3;
    QCheckBox *checkSkipNewer;
    QSpacerItem *horizontalSpacer;
    QComboBox *cbCompare;
    QCheckBox *checkCompare;
    QGroupBox *modeGroup;
    QGridLayout *gridLayout_5;
    QRadioButton *rbCopy;
    QRadioButton *rbMove;
    QRadioButton *rbSync;
    QComboBox *cbSyncDelete;
    QSpacerItem *verticalSpacer;
    QSpacerItem *horizontalSpacer_2;
    QSpacerItem *verticalSpacer_2;
    QWidget *tab3;
    QGridLayout *gridLayout_6;
    QLabel *label_9;
    QLabel *label_7;
    QLabel *label_4;
    QSpinBox *spinIdleTimeout;
    QLabel *label_8;
    QLineEdit *textMinAge;
    QLabel *label_3;
    QSpinBox *spinMaxDepth;
    QLabel *label_5;
    QLineEdit *textMinSize;
    QLabel *label_2;
    QLabel *label_11;
    QSpacerItem *verticalSpacer_4;
    QLabel *label_6;
    QLabel *label_10;
    QSpinBox *spinCheckers;
    QSpinBox *spinTransfers;
    QLineEdit *textMaxAge;
    QLabel *label;
    QLineEdit *textBandwidth;
    QSpinBox *spinRetries;
    QSpinBox *spinLowLevelRetries;
    QSpacerItem *horizontalSpacer_3;
    QSpinBox *spinConnectTimeout;
    QSpacerItem *horizontalSpacer_4;
    QWidget *tab4;
    QVBoxLayout *verticalLayout_3;
    QCheckBox *checkDeleteExcluded;
    QPlainTextEdit *textExclude;
    QDialogButtonBox *buttonBox;

    void setupUi(QDialog *TransferDialog)
    {
        if (TransferDialog->objectName().isEmpty())
            TransferDialog->setObjectName(QString::fromUtf8("TransferDialog"));
        TransferDialog->resize(771, 558);
        QSizePolicy sizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(TransferDialog->sizePolicy().hasHeightForWidth());
        TransferDialog->setSizePolicy(sizePolicy);
        gridLayout = new QGridLayout(TransferDialog);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        gridLayout->setSizeConstraint(QLayout::SetFixedSize);
        pathGroup = new QWidget(TransferDialog);
        pathGroup->setObjectName(QString::fromUtf8("pathGroup"));
        QSizePolicy sizePolicy1(QSizePolicy::Preferred, QSizePolicy::Preferred);
        sizePolicy1.setHorizontalStretch(0);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(pathGroup->sizePolicy().hasHeightForWidth());
        pathGroup->setSizePolicy(sizePolicy1);
        pathGroup->setMinimumSize(QSize(747, 0));
        gridLayout_3 = new QGridLayout(pathGroup);
        gridLayout_3->setObjectName(QString::fromUtf8("gridLayout_3"));
        label_14 = new QLabel(pathGroup);
        label_14->setObjectName(QString::fromUtf8("label_14"));
        QSizePolicy sizePolicy2(QSizePolicy::Fixed, QSizePolicy::Preferred);
        sizePolicy2.setHorizontalStretch(0);
        sizePolicy2.setVerticalStretch(0);
        sizePolicy2.setHeightForWidth(label_14->sizePolicy().hasHeightForWidth());
        label_14->setSizePolicy(sizePolicy2);

        gridLayout_3->addWidget(label_14, 1, 0, 1, 1);

        buttonSourceFolder = new QToolButton(pathGroup);
        buttonSourceFolder->setObjectName(QString::fromUtf8("buttonSourceFolder"));
        buttonSourceFolder->setStyleSheet(QString::fromUtf8("QToolButton { border: 0; }"));

        gridLayout_3->addWidget(buttonSourceFolder, 0, 4, 1, 1);

        buttonDefaultSource = new QToolButton(pathGroup);
        buttonDefaultSource->setObjectName(QString::fromUtf8("buttonDefaultSource"));
        buttonDefaultSource->setStyleSheet(QString::fromUtf8("QToolButton { border: 0; }"));

        gridLayout_3->addWidget(buttonDefaultSource, 0, 5, 1, 1);

        textSource = new QLineEdit(pathGroup);
        textSource->setObjectName(QString::fromUtf8("textSource"));

        gridLayout_3->addWidget(textSource, 0, 1, 1, 2);

        buttonSourceFile = new QToolButton(pathGroup);
        buttonSourceFile->setObjectName(QString::fromUtf8("buttonSourceFile"));
        buttonSourceFile->setStyleSheet(QString::fromUtf8("QToolButton { border: 0; }"));

        gridLayout_3->addWidget(buttonSourceFile, 0, 3, 1, 1);

        label_13 = new QLabel(pathGroup);
        label_13->setObjectName(QString::fromUtf8("label_13"));
        sizePolicy2.setHeightForWidth(label_13->sizePolicy().hasHeightForWidth());
        label_13->setSizePolicy(sizePolicy2);

        gridLayout_3->addWidget(label_13, 0, 0, 1, 1);

        buttonDest = new QToolButton(pathGroup);
        buttonDest->setObjectName(QString::fromUtf8("buttonDest"));
        buttonDest->setStyleSheet(QString::fromUtf8("QToolButton { border: 0; }"));

        gridLayout_3->addWidget(buttonDest, 1, 3, 1, 1);

        buttonDefaultDest = new QToolButton(pathGroup);
        buttonDefaultDest->setObjectName(QString::fromUtf8("buttonDefaultDest"));
        buttonDefaultDest->setStyleSheet(QString::fromUtf8("QToolButton { border: 0; }"));

        gridLayout_3->addWidget(buttonDefaultDest, 1, 4, 1, 1);

        textDest = new QLineEdit(pathGroup);
        textDest->setObjectName(QString::fromUtf8("textDest"));

        gridLayout_3->addWidget(textDest, 1, 1, 1, 2);


        gridLayout->addWidget(pathGroup, 1, 0, 1, 2);

        tabWidget = new QTabWidget(TransferDialog);
        tabWidget->setObjectName(QString::fromUtf8("tabWidget"));
        tab1 = new QWidget();
        tab1->setObjectName(QString::fromUtf8("tab1"));
        gridLayout_2 = new QGridLayout(tab1);
        gridLayout_2->setObjectName(QString::fromUtf8("gridLayout_2"));
        groupBox = new QGroupBox(tab1);
        groupBox->setObjectName(QString::fromUtf8("groupBox"));
        verticalLayout = new QVBoxLayout(groupBox);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        checkisDriveSharedWithMe = new QCheckBox(groupBox);
        checkisDriveSharedWithMe->setObjectName(QString::fromUtf8("checkisDriveSharedWithMe"));
        checkisDriveSharedWithMe->setEnabled(true);
        checkisDriveSharedWithMe->setChecked(false);

        verticalLayout->addWidget(checkisDriveSharedWithMe);

        checkSameFilesystem = new QCheckBox(groupBox);
        checkSameFilesystem->setObjectName(QString::fromUtf8("checkSameFilesystem"));

        verticalLayout->addWidget(checkSameFilesystem);

        checkDontUpdateModified = new QCheckBox(groupBox);
        checkDontUpdateModified->setObjectName(QString::fromUtf8("checkDontUpdateModified"));

        verticalLayout->addWidget(checkDontUpdateModified);

        label_12 = new QLabel(groupBox);
        label_12->setObjectName(QString::fromUtf8("label_12"));

        verticalLayout->addWidget(label_12);

        textExtra = new QLineEdit(groupBox);
        textExtra->setObjectName(QString::fromUtf8("textExtra"));

        verticalLayout->addWidget(textExtra);

        label_15 = new QLabel(groupBox);
        label_15->setObjectName(QString::fromUtf8("label_15"));

        verticalLayout->addWidget(label_15);

        textDescription = new QLineEdit(groupBox);
        textDescription->setObjectName(QString::fromUtf8("textDescription"));

        verticalLayout->addWidget(textDescription);


        gridLayout_2->addWidget(groupBox, 1, 0, 1, 2);

        skipFilesGroup = new QGroupBox(tab1);
        skipFilesGroup->setObjectName(QString::fromUtf8("skipFilesGroup"));
        gridLayout_4 = new QGridLayout(skipFilesGroup);
        gridLayout_4->setObjectName(QString::fromUtf8("gridLayout_4"));
        gridLayout_4->setContentsMargins(-1, -1, -1, 0);
        checkSkipExisting = new QCheckBox(skipFilesGroup);
        checkSkipExisting->setObjectName(QString::fromUtf8("checkSkipExisting"));

        gridLayout_4->addWidget(checkSkipExisting, 2, 0, 1, 3);

        verticalSpacer_3 = new QSpacerItem(0, 10, QSizePolicy::Minimum, QSizePolicy::Expanding);

        gridLayout_4->addItem(verticalSpacer_3, 4, 0, 1, 1);

        checkSkipNewer = new QCheckBox(skipFilesGroup);
        checkSkipNewer->setObjectName(QString::fromUtf8("checkSkipNewer"));

        gridLayout_4->addWidget(checkSkipNewer, 1, 0, 1, 3);

        horizontalSpacer = new QSpacerItem(0, 0, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout_4->addItem(horizontalSpacer, 3, 3, 1, 1);

        cbCompare = new QComboBox(skipFilesGroup);
        cbCompare->addItem(QString());
        cbCompare->addItem(QString());
        cbCompare->addItem(QString());
        cbCompare->addItem(QString());
        cbCompare->addItem(QString());
        cbCompare->setObjectName(QString::fromUtf8("cbCompare"));
        sizePolicy.setHeightForWidth(cbCompare->sizePolicy().hasHeightForWidth());
        cbCompare->setSizePolicy(sizePolicy);

        gridLayout_4->addWidget(cbCompare, 3, 2, 1, 1, Qt::AlignVCenter);

        checkCompare = new QCheckBox(skipFilesGroup);
        checkCompare->setObjectName(QString::fromUtf8("checkCompare"));
        checkCompare->setChecked(true);

        gridLayout_4->addWidget(checkCompare, 3, 0, 1, 2);


        gridLayout_2->addWidget(skipFilesGroup, 0, 1, 1, 1);

        modeGroup = new QGroupBox(tab1);
        modeGroup->setObjectName(QString::fromUtf8("modeGroup"));
        gridLayout_5 = new QGridLayout(modeGroup);
        gridLayout_5->setObjectName(QString::fromUtf8("gridLayout_5"));
        gridLayout_5->setContentsMargins(-1, -1, -1, 0);
        rbCopy = new QRadioButton(modeGroup);
        rbCopy->setObjectName(QString::fromUtf8("rbCopy"));
        sizePolicy.setHeightForWidth(rbCopy->sizePolicy().hasHeightForWidth());
        rbCopy->setSizePolicy(sizePolicy);
        rbCopy->setChecked(true);

        gridLayout_5->addWidget(rbCopy, 0, 0, 1, 1);

        rbMove = new QRadioButton(modeGroup);
        rbMove->setObjectName(QString::fromUtf8("rbMove"));
        sizePolicy.setHeightForWidth(rbMove->sizePolicy().hasHeightForWidth());
        rbMove->setSizePolicy(sizePolicy);

        gridLayout_5->addWidget(rbMove, 1, 0, 1, 1);

        rbSync = new QRadioButton(modeGroup);
        rbSync->setObjectName(QString::fromUtf8("rbSync"));
        sizePolicy.setHeightForWidth(rbSync->sizePolicy().hasHeightForWidth());
        rbSync->setSizePolicy(sizePolicy);

        gridLayout_5->addWidget(rbSync, 2, 0, 1, 1);

        cbSyncDelete = new QComboBox(modeGroup);
        cbSyncDelete->addItem(QString());
        cbSyncDelete->addItem(QString());
        cbSyncDelete->addItem(QString());
        cbSyncDelete->setObjectName(QString::fromUtf8("cbSyncDelete"));
        cbSyncDelete->setEnabled(false);
        sizePolicy.setHeightForWidth(cbSyncDelete->sizePolicy().hasHeightForWidth());
        cbSyncDelete->setSizePolicy(sizePolicy);

        gridLayout_5->addWidget(cbSyncDelete, 2, 1, 1, 1);

        verticalSpacer = new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding);

        gridLayout_5->addItem(verticalSpacer, 3, 1, 1, 1);

        horizontalSpacer_2 = new QSpacerItem(0, 0, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout_5->addItem(horizontalSpacer_2, 4, 1, 1, 1);


        gridLayout_2->addWidget(modeGroup, 0, 0, 1, 1);

        verticalSpacer_2 = new QSpacerItem(20, 0, QSizePolicy::Minimum, QSizePolicy::Expanding);

        gridLayout_2->addItem(verticalSpacer_2, 2, 0, 1, 1);

        tabWidget->addTab(tab1, QString());
        tab3 = new QWidget();
        tab3->setObjectName(QString::fromUtf8("tab3"));
        gridLayout_6 = new QGridLayout(tab3);
        gridLayout_6->setObjectName(QString::fromUtf8("gridLayout_6"));
        label_9 = new QLabel(tab3);
        label_9->setObjectName(QString::fromUtf8("label_9"));

        gridLayout_6->addWidget(label_9, 9, 0, 1, 1);

        label_7 = new QLabel(tab3);
        label_7->setObjectName(QString::fromUtf8("label_7"));

        gridLayout_6->addWidget(label_7, 8, 0, 1, 1);

        label_4 = new QLabel(tab3);
        label_4->setObjectName(QString::fromUtf8("label_4"));

        gridLayout_6->addWidget(label_4, 6, 0, 1, 1);

        spinIdleTimeout = new QSpinBox(tab3);
        spinIdleTimeout->setObjectName(QString::fromUtf8("spinIdleTimeout"));
        sizePolicy.setHeightForWidth(spinIdleTimeout->sizePolicy().hasHeightForWidth());
        spinIdleTimeout->setSizePolicy(sizePolicy);
        spinIdleTimeout->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);
        spinIdleTimeout->setMaximum(999999);
        spinIdleTimeout->setValue(300);

        gridLayout_6->addWidget(spinIdleTimeout, 8, 2, 1, 1);

        label_8 = new QLabel(tab3);
        label_8->setObjectName(QString::fromUtf8("label_8"));

        gridLayout_6->addWidget(label_8, 7, 0, 1, 1);

        textMinAge = new QLineEdit(tab3);
        textMinAge->setObjectName(QString::fromUtf8("textMinAge"));
        sizePolicy.setHeightForWidth(textMinAge->sizePolicy().hasHeightForWidth());
        textMinAge->setSizePolicy(sizePolicy);

        gridLayout_6->addWidget(textMinAge, 4, 2, 1, 1);

        label_3 = new QLabel(tab3);
        label_3->setObjectName(QString::fromUtf8("label_3"));

        gridLayout_6->addWidget(label_3, 5, 0, 1, 1);

        spinMaxDepth = new QSpinBox(tab3);
        spinMaxDepth->setObjectName(QString::fromUtf8("spinMaxDepth"));
        sizePolicy.setHeightForWidth(spinMaxDepth->sizePolicy().hasHeightForWidth());
        spinMaxDepth->setSizePolicy(sizePolicy);
        spinMaxDepth->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);
        spinMaxDepth->setMaximum(999999);

        gridLayout_6->addWidget(spinMaxDepth, 6, 2, 1, 1);

        label_5 = new QLabel(tab3);
        label_5->setObjectName(QString::fromUtf8("label_5"));

        gridLayout_6->addWidget(label_5, 1, 0, 1, 1);

        textMinSize = new QLineEdit(tab3);
        textMinSize->setObjectName(QString::fromUtf8("textMinSize"));
        sizePolicy.setHeightForWidth(textMinSize->sizePolicy().hasHeightForWidth());
        textMinSize->setSizePolicy(sizePolicy);

        gridLayout_6->addWidget(textMinSize, 3, 2, 1, 1);

        label_2 = new QLabel(tab3);
        label_2->setObjectName(QString::fromUtf8("label_2"));

        gridLayout_6->addWidget(label_2, 3, 0, 1, 1);

        label_11 = new QLabel(tab3);
        label_11->setObjectName(QString::fromUtf8("label_11"));

        gridLayout_6->addWidget(label_11, 0, 0, 1, 1);

        verticalSpacer_4 = new QSpacerItem(20, 3, QSizePolicy::Minimum, QSizePolicy::Expanding);

        gridLayout_6->addItem(verticalSpacer_4, 11, 4, 1, 1);

        label_6 = new QLabel(tab3);
        label_6->setObjectName(QString::fromUtf8("label_6"));

        gridLayout_6->addWidget(label_6, 4, 0, 1, 1);

        label_10 = new QLabel(tab3);
        label_10->setObjectName(QString::fromUtf8("label_10"));

        gridLayout_6->addWidget(label_10, 10, 0, 1, 1);

        spinCheckers = new QSpinBox(tab3);
        spinCheckers->setObjectName(QString::fromUtf8("spinCheckers"));
        sizePolicy.setHeightForWidth(spinCheckers->sizePolicy().hasHeightForWidth());
        spinCheckers->setSizePolicy(sizePolicy);
        spinCheckers->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);
        spinCheckers->setMinimum(1);
        spinCheckers->setMaximum(999);
        spinCheckers->setValue(8);

        gridLayout_6->addWidget(spinCheckers, 1, 2, 1, 1);

        spinTransfers = new QSpinBox(tab3);
        spinTransfers->setObjectName(QString::fromUtf8("spinTransfers"));
        sizePolicy.setHeightForWidth(spinTransfers->sizePolicy().hasHeightForWidth());
        spinTransfers->setSizePolicy(sizePolicy);
        spinTransfers->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);
        spinTransfers->setMinimum(1);
        spinTransfers->setMaximum(999);
        spinTransfers->setValue(4);

        gridLayout_6->addWidget(spinTransfers, 0, 2, 1, 1);

        textMaxAge = new QLineEdit(tab3);
        textMaxAge->setObjectName(QString::fromUtf8("textMaxAge"));
        sizePolicy.setHeightForWidth(textMaxAge->sizePolicy().hasHeightForWidth());
        textMaxAge->setSizePolicy(sizePolicy);

        gridLayout_6->addWidget(textMaxAge, 5, 2, 1, 1);

        label = new QLabel(tab3);
        label->setObjectName(QString::fromUtf8("label"));

        gridLayout_6->addWidget(label, 2, 0, 1, 1);

        textBandwidth = new QLineEdit(tab3);
        textBandwidth->setObjectName(QString::fromUtf8("textBandwidth"));
        sizePolicy.setHeightForWidth(textBandwidth->sizePolicy().hasHeightForWidth());
        textBandwidth->setSizePolicy(sizePolicy);

        gridLayout_6->addWidget(textBandwidth, 2, 2, 1, 1);

        spinRetries = new QSpinBox(tab3);
        spinRetries->setObjectName(QString::fromUtf8("spinRetries"));
        sizePolicy.setHeightForWidth(spinRetries->sizePolicy().hasHeightForWidth());
        spinRetries->setSizePolicy(sizePolicy);
        spinRetries->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);
        spinRetries->setMinimum(1);
        spinRetries->setMaximum(999999);
        spinRetries->setValue(3);

        gridLayout_6->addWidget(spinRetries, 9, 2, 1, 1);

        spinLowLevelRetries = new QSpinBox(tab3);
        spinLowLevelRetries->setObjectName(QString::fromUtf8("spinLowLevelRetries"));
        sizePolicy.setHeightForWidth(spinLowLevelRetries->sizePolicy().hasHeightForWidth());
        spinLowLevelRetries->setSizePolicy(sizePolicy);
        spinLowLevelRetries->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);
        spinLowLevelRetries->setMinimum(1);
        spinLowLevelRetries->setMaximum(999999);
        spinLowLevelRetries->setValue(10);

        gridLayout_6->addWidget(spinLowLevelRetries, 10, 2, 1, 1);

        horizontalSpacer_3 = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout_6->addItem(horizontalSpacer_3, 3, 3, 1, 1);

        spinConnectTimeout = new QSpinBox(tab3);
        spinConnectTimeout->setObjectName(QString::fromUtf8("spinConnectTimeout"));
        sizePolicy.setHeightForWidth(spinConnectTimeout->sizePolicy().hasHeightForWidth());
        spinConnectTimeout->setSizePolicy(sizePolicy);
        spinConnectTimeout->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);
        spinConnectTimeout->setMinimum(1);
        spinConnectTimeout->setMaximum(999999);
        spinConnectTimeout->setValue(60);

        gridLayout_6->addWidget(spinConnectTimeout, 7, 2, 1, 1);

        horizontalSpacer_4 = new QSpacerItem(20, 20, QSizePolicy::Fixed, QSizePolicy::Minimum);

        gridLayout_6->addItem(horizontalSpacer_4, 3, 1, 1, 1);

        tabWidget->addTab(tab3, QString());
        tab4 = new QWidget();
        tab4->setObjectName(QString::fromUtf8("tab4"));
        verticalLayout_3 = new QVBoxLayout(tab4);
        verticalLayout_3->setObjectName(QString::fromUtf8("verticalLayout_3"));
        checkDeleteExcluded = new QCheckBox(tab4);
        checkDeleteExcluded->setObjectName(QString::fromUtf8("checkDeleteExcluded"));

        verticalLayout_3->addWidget(checkDeleteExcluded);

        textExclude = new QPlainTextEdit(tab4);
        textExclude->setObjectName(QString::fromUtf8("textExclude"));
        textExclude->setLineWrapMode(QPlainTextEdit::NoWrap);

        verticalLayout_3->addWidget(textExclude);

        tabWidget->addTab(tab4, QString());

        gridLayout->addWidget(tabWidget, 3, 0, 1, 1);

        buttonBox = new QDialogButtonBox(TransferDialog);
        buttonBox->setObjectName(QString::fromUtf8("buttonBox"));
        buttonBox->setStandardButtons(QDialogButtonBox::Cancel|QDialogButtonBox::RestoreDefaults);

        gridLayout->addWidget(buttonBox, 9, 0, 1, 2);

#if QT_CONFIG(shortcut)
        label_14->setBuddy(textDest);
        label_13->setBuddy(textSource);
        label_9->setBuddy(spinRetries);
        label_7->setBuddy(spinIdleTimeout);
        label_4->setBuddy(spinMaxDepth);
        label_8->setBuddy(spinConnectTimeout);
        label_3->setBuddy(textMaxAge);
        label_5->setBuddy(spinCheckers);
        label_2->setBuddy(textMinSize);
        label_11->setBuddy(spinTransfers);
        label_6->setBuddy(textMinAge);
        label_10->setBuddy(spinLowLevelRetries);
        label->setBuddy(textBandwidth);
#endif // QT_CONFIG(shortcut)
        QWidget::setTabOrder(textSource, buttonSourceFile);
        QWidget::setTabOrder(buttonSourceFile, buttonSourceFolder);
        QWidget::setTabOrder(buttonSourceFolder, buttonDefaultSource);
        QWidget::setTabOrder(buttonDefaultSource, textDest);
        QWidget::setTabOrder(textDest, buttonDest);
        QWidget::setTabOrder(buttonDest, buttonDefaultDest);
        QWidget::setTabOrder(buttonDefaultDest, tabWidget);
        QWidget::setTabOrder(tabWidget, rbCopy);
        QWidget::setTabOrder(rbCopy, rbMove);
        QWidget::setTabOrder(rbMove, rbSync);
        QWidget::setTabOrder(rbSync, cbSyncDelete);
        QWidget::setTabOrder(cbSyncDelete, checkSkipNewer);
        QWidget::setTabOrder(checkSkipNewer, checkSkipExisting);
        QWidget::setTabOrder(checkSkipExisting, checkCompare);
        QWidget::setTabOrder(checkCompare, cbCompare);
        QWidget::setTabOrder(cbCompare, checkisDriveSharedWithMe);
        QWidget::setTabOrder(checkisDriveSharedWithMe, checkSameFilesystem);
        QWidget::setTabOrder(checkSameFilesystem, checkDontUpdateModified);
        QWidget::setTabOrder(checkDontUpdateModified, spinTransfers);
        QWidget::setTabOrder(spinTransfers, spinCheckers);
        QWidget::setTabOrder(spinCheckers, textBandwidth);
        QWidget::setTabOrder(textBandwidth, textMinSize);
        QWidget::setTabOrder(textMinSize, textMinAge);
        QWidget::setTabOrder(textMinAge, textMaxAge);
        QWidget::setTabOrder(textMaxAge, spinMaxDepth);
        QWidget::setTabOrder(spinMaxDepth, spinConnectTimeout);
        QWidget::setTabOrder(spinConnectTimeout, spinIdleTimeout);
        QWidget::setTabOrder(spinIdleTimeout, spinRetries);
        QWidget::setTabOrder(spinRetries, spinLowLevelRetries);
        QWidget::setTabOrder(spinLowLevelRetries, checkDeleteExcluded);
        QWidget::setTabOrder(checkDeleteExcluded, textExclude);

        retranslateUi(TransferDialog);
        QObject::connect(rbSync, SIGNAL(toggled(bool)), cbSyncDelete, SLOT(setEnabled(bool)));
        QObject::connect(checkCompare, SIGNAL(toggled(bool)), cbCompare, SLOT(setEnabled(bool)));

        tabWidget->setCurrentIndex(0);


        QMetaObject::connectSlotsByName(TransferDialog);
    } // setupUi

    void retranslateUi(QDialog *TransferDialog)
    {
        label_14->setText(QCoreApplication::translate("TransferDialog", "Destination:", nullptr));
#if QT_CONFIG(tooltip)
        buttonSourceFolder->setToolTip(QCoreApplication::translate("TransferDialog", "Choose folder", nullptr));
#endif // QT_CONFIG(tooltip)
#if QT_CONFIG(tooltip)
        buttonDefaultSource->setToolTip(QCoreApplication::translate("TransferDialog", "Restore default upload folder", nullptr));
#endif // QT_CONFIG(tooltip)
#if QT_CONFIG(tooltip)
        buttonSourceFile->setToolTip(QCoreApplication::translate("TransferDialog", "Choose file", nullptr));
#endif // QT_CONFIG(tooltip)
        label_13->setText(QCoreApplication::translate("TransferDialog", "Source:", nullptr));
#if QT_CONFIG(tooltip)
        buttonDest->setToolTip(QCoreApplication::translate("TransferDialog", "Choose folder", nullptr));
#endif // QT_CONFIG(tooltip)
#if QT_CONFIG(tooltip)
        buttonDefaultDest->setToolTip(QCoreApplication::translate("TransferDialog", "Restore default download folder", nullptr));
#endif // QT_CONFIG(tooltip)
        groupBox->setTitle(QString());
#if QT_CONFIG(tooltip)
        checkisDriveSharedWithMe->setToolTip(QCoreApplication::translate("TransferDialog", "--drive-shared-with-me", nullptr));
#endif // QT_CONFIG(tooltip)
        checkisDriveSharedWithMe->setText(QCoreApplication::translate("TransferDialog", "Drive shared with me", nullptr));
#if QT_CONFIG(tooltip)
        checkSameFilesystem->setToolTip(QCoreApplication::translate("TransferDialog", "--one-file-system", nullptr));
#endif // QT_CONFIG(tooltip)
        checkSameFilesystem->setText(QCoreApplication::translate("TransferDialog", "Don't cross filesystem boundaries", nullptr));
#if QT_CONFIG(tooltip)
        checkDontUpdateModified->setToolTip(QCoreApplication::translate("TransferDialog", "--no-update-modtime", nullptr));
#endif // QT_CONFIG(tooltip)
        checkDontUpdateModified->setText(QCoreApplication::translate("TransferDialog", "Don't update mod-time if files are identical", nullptr));
        label_12->setText(QCoreApplication::translate("TransferDialog", "Extra options:", nullptr));
        label_15->setText(QCoreApplication::translate("TransferDialog", "Task description", nullptr));
        skipFilesGroup->setTitle(QCoreApplication::translate("TransferDialog", "Skip files", nullptr));
#if QT_CONFIG(tooltip)
        checkSkipExisting->setToolTip(QCoreApplication::translate("TransferDialog", "--ignore-existing", nullptr));
#endif // QT_CONFIG(tooltip)
        checkSkipExisting->setText(QCoreApplication::translate("TransferDialog", "Skip all files that exist", nullptr));
#if QT_CONFIG(tooltip)
        checkSkipNewer->setToolTip(QCoreApplication::translate("TransferDialog", "--update", nullptr));
#endif // QT_CONFIG(tooltip)
        checkSkipNewer->setText(QCoreApplication::translate("TransferDialog", "Skip files that are newer on the destination", nullptr));
        cbCompare->setItemText(0, QCoreApplication::translate("TransferDialog", "Size & mod-time", nullptr));
        cbCompare->setItemText(1, QCoreApplication::translate("TransferDialog", "Size & checksum", nullptr));
        cbCompare->setItemText(2, QCoreApplication::translate("TransferDialog", "Only mod-time", nullptr));
        cbCompare->setItemText(3, QCoreApplication::translate("TransferDialog", "Only size", nullptr));
        cbCompare->setItemText(4, QCoreApplication::translate("TransferDialog", "Only checksum", nullptr));

        cbCompare->setCurrentText(QCoreApplication::translate("TransferDialog", "Size & mod-time", nullptr));
#if QT_CONFIG(tooltip)
        checkCompare->setToolTip(QCoreApplication::translate("TransferDialog", "compare logic", nullptr));
#endif // QT_CONFIG(tooltip)
        checkCompare->setText(QCoreApplication::translate("TransferDialog", "Compare", nullptr));
        modeGroup->setTitle(QCoreApplication::translate("TransferDialog", "Mode", nullptr));
#if QT_CONFIG(tooltip)
        rbCopy->setToolTip(QCoreApplication::translate("TransferDialog", "copy", nullptr));
#endif // QT_CONFIG(tooltip)
        rbCopy->setText(QCoreApplication::translate("TransferDialog", "Copy", nullptr));
#if QT_CONFIG(tooltip)
        rbMove->setToolTip(QCoreApplication::translate("TransferDialog", "move", nullptr));
#endif // QT_CONFIG(tooltip)
        rbMove->setText(QCoreApplication::translate("TransferDialog", "Move", nullptr));
#if QT_CONFIG(tooltip)
        rbSync->setToolTip(QCoreApplication::translate("TransferDialog", "sync", nullptr));
#endif // QT_CONFIG(tooltip)
        rbSync->setText(QCoreApplication::translate("TransferDialog", "Sync", nullptr));
        cbSyncDelete->setItemText(0, QCoreApplication::translate("TransferDialog", "Delete during transfer", nullptr));
        cbSyncDelete->setItemText(1, QCoreApplication::translate("TransferDialog", "Delete after transfering", nullptr));
        cbSyncDelete->setItemText(2, QCoreApplication::translate("TransferDialog", "Delete before transfering", nullptr));

        tabWidget->setTabText(tabWidget->indexOf(tab1), QCoreApplication::translate("TransferDialog", "Settings", nullptr));
        label_9->setText(QCoreApplication::translate("TransferDialog", "Retries", nullptr));
        label_7->setText(QCoreApplication::translate("TransferDialog", "IO idle timeout", nullptr));
        label_4->setText(QCoreApplication::translate("TransferDialog", "Maximum depth", nullptr));
#if QT_CONFIG(tooltip)
        spinIdleTimeout->setToolTip(QCoreApplication::translate("TransferDialog", "--timeout", nullptr));
#endif // QT_CONFIG(tooltip)
        label_8->setText(QCoreApplication::translate("TransferDialog", "Connect timeout", nullptr));
#if QT_CONFIG(tooltip)
        textMinAge->setToolTip(QCoreApplication::translate("TransferDialog", "--min-age", nullptr));
#endif // QT_CONFIG(tooltip)
        label_3->setText(QCoreApplication::translate("TransferDialog", "Maximum age (s or ms|s|m|h|d|w|M|y suffix)", nullptr));
#if QT_CONFIG(tooltip)
        spinMaxDepth->setToolTip(QCoreApplication::translate("TransferDialog", "--max-depth", nullptr));
#endif // QT_CONFIG(tooltip)
        label_5->setText(QCoreApplication::translate("TransferDialog", "Checkers", nullptr));
#if QT_CONFIG(tooltip)
        textMinSize->setToolTip(QCoreApplication::translate("TransferDialog", "--min-size", nullptr));
#endif // QT_CONFIG(tooltip)
        label_2->setText(QCoreApplication::translate("TransferDialog", "Minimum size (KiB or b|k|M|G suffix)", nullptr));
        label_11->setText(QCoreApplication::translate("TransferDialog", "Transfers", nullptr));
        label_6->setText(QCoreApplication::translate("TransferDialog", "Minimum age (s or ms|s|m|h|d|w|M|y suffix)", nullptr));
        label_10->setText(QCoreApplication::translate("TransferDialog", "Low level retries", nullptr));
#if QT_CONFIG(tooltip)
        spinCheckers->setToolTip(QCoreApplication::translate("TransferDialog", "--checkers", nullptr));
#endif // QT_CONFIG(tooltip)
#if QT_CONFIG(tooltip)
        spinTransfers->setToolTip(QCoreApplication::translate("TransferDialog", "--transfers", nullptr));
#endif // QT_CONFIG(tooltip)
#if QT_CONFIG(tooltip)
        textMaxAge->setToolTip(QCoreApplication::translate("TransferDialog", "--max-age", nullptr));
#endif // QT_CONFIG(tooltip)
        label->setText(QCoreApplication::translate("TransferDialog", "Bandwidth (KiB/s or b|k|M|G suffix)", nullptr));
#if QT_CONFIG(tooltip)
        textBandwidth->setToolTip(QCoreApplication::translate("TransferDialog", "--bwlimit", nullptr));
#endif // QT_CONFIG(tooltip)
#if QT_CONFIG(tooltip)
        spinRetries->setToolTip(QCoreApplication::translate("TransferDialog", "--retries", nullptr));
#endif // QT_CONFIG(tooltip)
#if QT_CONFIG(tooltip)
        spinLowLevelRetries->setToolTip(QCoreApplication::translate("TransferDialog", "--low-level-retries", nullptr));
#endif // QT_CONFIG(tooltip)
#if QT_CONFIG(tooltip)
        spinConnectTimeout->setToolTip(QCoreApplication::translate("TransferDialog", "--contimeout", nullptr));
#endif // QT_CONFIG(tooltip)
        tabWidget->setTabText(tabWidget->indexOf(tab3), QCoreApplication::translate("TransferDialog", "Transfer", nullptr));
#if QT_CONFIG(tooltip)
        checkDeleteExcluded->setToolTip(QCoreApplication::translate("TransferDialog", "--delete-excluded", nullptr));
#endif // QT_CONFIG(tooltip)
        checkDeleteExcluded->setText(QCoreApplication::translate("TransferDialog", "Delete excluded files from destination", nullptr));
#if QT_CONFIG(tooltip)
        textExclude->setToolTip(QCoreApplication::translate("TransferDialog", "<html><head/><body><p>every line represents --exclude pattern</p><p>example patterns:</p><p>file.jpg<br/>/pictures/new/*.png<br/>/dir1/dir2/**<br/>&quot;/directory with spaces&quot;</p><p>check rclone online documentation for details.</p><p><br/></p></body></html>", nullptr));
#endif // QT_CONFIG(tooltip)
        tabWidget->setTabText(tabWidget->indexOf(tab4), QCoreApplication::translate("TransferDialog", "Exclude", nullptr));
        (void)TransferDialog;
    } // retranslateUi

};

namespace Ui {
    class TransferDialog: public Ui_TransferDialog {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_TRANSFER_DIALOG_H
