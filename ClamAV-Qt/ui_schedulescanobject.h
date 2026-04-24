/********************************************************************************
** Form generated from reading UI file 'schedulescanobject.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_SCHEDULESCANOBJECT_H
#define UI_SCHEDULESCANOBJECT_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QDialog>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPlainTextEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpacerItem>

QT_BEGIN_NAMESPACE

class Ui_scheduleScanObject
{
public:
    QGridLayout *gridLayout_2;
    QHBoxLayout *horizontalLayout_3;
    QLabel *picLabel;
    QLabel *headerLabel;
    QSpacerItem *horizontalSpacer_2;
    QLabel *scanJobHeader;
    QGroupBox *groupBox;
    QGridLayout *gridLayout;
    QPlainTextEdit *logMessagePlainTextEdit;
    QHBoxLayout *horizontalLayout_4;
    QLabel *currentFileLabel;
    QHBoxLayout *horizontalLayout_2;
    QSpacerItem *horizontalSpacer;
    QPushButton *stopButton;
    QPushButton *closeButton;
    QFrame *frame;
    QHBoxLayout *horizontalLayout_5;
    QHBoxLayout *horizontalLayout;
    QPushButton *engineVersionLabel;
    QPushButton *scannedDirectoriesLabel;
    QPushButton *scannedFilesLabel;
    QPushButton *errorsLabel;
    QPushButton *infectedFilesLabel;

    void setupUi(QDialog *scheduleScanObject)
    {
        if (scheduleScanObject->objectName().isEmpty())
            scheduleScanObject->setObjectName(QString::fromUtf8("scheduleScanObject"));
        scheduleScanObject->resize(700, 445);
        QSizePolicy sizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(scheduleScanObject->sizePolicy().hasHeightForWidth());
        scheduleScanObject->setSizePolicy(sizePolicy);
        scheduleScanObject->setMinimumSize(QSize(700, 445));
        scheduleScanObject->setMaximumSize(QSize(700, 445));
        gridLayout_2 = new QGridLayout(scheduleScanObject);
        gridLayout_2->setObjectName(QString::fromUtf8("gridLayout_2"));
        horizontalLayout_3 = new QHBoxLayout();
        horizontalLayout_3->setObjectName(QString::fromUtf8("horizontalLayout_3"));
        picLabel = new QLabel(scheduleScanObject);
        picLabel->setObjectName(QString::fromUtf8("picLabel"));
        picLabel->setPixmap(QPixmap(QString::fromUtf8(":/icons/icons/media.png")));
        picLabel->setScaledContents(true);

        horizontalLayout_3->addWidget(picLabel);

        headerLabel = new QLabel(scheduleScanObject);
        headerLabel->setObjectName(QString::fromUtf8("headerLabel"));
        QFont font;
        font.setPointSize(24);
        headerLabel->setFont(font);
        headerLabel->setAlignment(Qt::AlignCenter);

        horizontalLayout_3->addWidget(headerLabel);

        horizontalSpacer_2 = new QSpacerItem(188, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_3->addItem(horizontalSpacer_2);


        gridLayout_2->addLayout(horizontalLayout_3, 0, 0, 1, 1);

        scanJobHeader = new QLabel(scheduleScanObject);
        scanJobHeader->setObjectName(QString::fromUtf8("scanJobHeader"));
        scanJobHeader->setStyleSheet(QString::fromUtf8("padding:5px;background:#c0c0c0"));
        scanJobHeader->setFrameShape(QFrame::Panel);
        scanJobHeader->setFrameShadow(QFrame::Sunken);

        gridLayout_2->addWidget(scanJobHeader, 1, 0, 1, 1);

        groupBox = new QGroupBox(scheduleScanObject);
        groupBox->setObjectName(QString::fromUtf8("groupBox"));
        gridLayout = new QGridLayout(groupBox);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        logMessagePlainTextEdit = new QPlainTextEdit(groupBox);
        logMessagePlainTextEdit->setObjectName(QString::fromUtf8("logMessagePlainTextEdit"));
        logMessagePlainTextEdit->setReadOnly(true);

        gridLayout->addWidget(logMessagePlainTextEdit, 0, 0, 1, 1);


        gridLayout_2->addWidget(groupBox, 2, 0, 1, 1);

        horizontalLayout_4 = new QHBoxLayout();
        horizontalLayout_4->setSpacing(0);
        horizontalLayout_4->setObjectName(QString::fromUtf8("horizontalLayout_4"));
        currentFileLabel = new QLabel(scheduleScanObject);
        currentFileLabel->setObjectName(QString::fromUtf8("currentFileLabel"));
        currentFileLabel->setStyleSheet(QString::fromUtf8("padding:5px;background:yellow"));
        currentFileLabel->setFrameShape(QFrame::Panel);
        currentFileLabel->setFrameShadow(QFrame::Sunken);

        horizontalLayout_4->addWidget(currentFileLabel);


        gridLayout_2->addLayout(horizontalLayout_4, 3, 0, 1, 1);

        horizontalLayout_2 = new QHBoxLayout();
        horizontalLayout_2->setObjectName(QString::fromUtf8("horizontalLayout_2"));
        horizontalSpacer = new QSpacerItem(388, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_2->addItem(horizontalSpacer);

        stopButton = new QPushButton(scheduleScanObject);
        stopButton->setObjectName(QString::fromUtf8("stopButton"));
        stopButton->setMinimumSize(QSize(100, 0));
        stopButton->setMaximumSize(QSize(100, 16777215));
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/icons/icons/stop.png"), QSize(), QIcon::Normal, QIcon::Off);
        stopButton->setIcon(icon);
        stopButton->setIconSize(QSize(22, 22));

        horizontalLayout_2->addWidget(stopButton);

        closeButton = new QPushButton(scheduleScanObject);
        closeButton->setObjectName(QString::fromUtf8("closeButton"));
        closeButton->setEnabled(false);
        closeButton->setMinimumSize(QSize(100, 0));
        closeButton->setMaximumSize(QSize(100, 16777215));
        QIcon icon1;
        icon1.addFile(QString::fromUtf8(":/icons/icons/application-exit.png"), QSize(), QIcon::Normal, QIcon::Off);
        closeButton->setIcon(icon1);
        closeButton->setIconSize(QSize(22, 22));

        horizontalLayout_2->addWidget(closeButton);


        gridLayout_2->addLayout(horizontalLayout_2, 4, 0, 1, 1);

        frame = new QFrame(scheduleScanObject);
        frame->setObjectName(QString::fromUtf8("frame"));
        frame->setFrameShape(QFrame::Box);
        frame->setFrameShadow(QFrame::Raised);
        frame->setLineWidth(1);
        horizontalLayout_5 = new QHBoxLayout(frame);
        horizontalLayout_5->setSpacing(0);
        horizontalLayout_5->setObjectName(QString::fromUtf8("horizontalLayout_5"));
        horizontalLayout_5->setContentsMargins(1, 1, 1, 1);
        horizontalLayout = new QHBoxLayout();
        horizontalLayout->setSpacing(0);
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        engineVersionLabel = new QPushButton(frame);
        engineVersionLabel->setObjectName(QString::fromUtf8("engineVersionLabel"));
        engineVersionLabel->setStyleSheet(QString::fromUtf8("background:#b0b0b0;padding:5px"));
        engineVersionLabel->setFlat(true);

        horizontalLayout->addWidget(engineVersionLabel);

        scannedDirectoriesLabel = new QPushButton(frame);
        scannedDirectoriesLabel->setObjectName(QString::fromUtf8("scannedDirectoriesLabel"));
        scannedDirectoriesLabel->setStyleSheet(QString::fromUtf8("background:#b0b0b0;padding:5px"));
        scannedDirectoriesLabel->setFlat(true);

        horizontalLayout->addWidget(scannedDirectoriesLabel);

        scannedFilesLabel = new QPushButton(frame);
        scannedFilesLabel->setObjectName(QString::fromUtf8("scannedFilesLabel"));
        scannedFilesLabel->setStyleSheet(QString::fromUtf8("background:#b0b0b0;padding:5px"));
        scannedFilesLabel->setFlat(true);

        horizontalLayout->addWidget(scannedFilesLabel);

        errorsLabel = new QPushButton(frame);
        errorsLabel->setObjectName(QString::fromUtf8("errorsLabel"));
        errorsLabel->setStyleSheet(QString::fromUtf8("background:#b0b0b0;padding:5px"));
        errorsLabel->setFlat(true);

        horizontalLayout->addWidget(errorsLabel);

        infectedFilesLabel = new QPushButton(frame);
        infectedFilesLabel->setObjectName(QString::fromUtf8("infectedFilesLabel"));
        infectedFilesLabel->setStyleSheet(QString::fromUtf8("background:#b0b0b0;padding:5px;"));
        infectedFilesLabel->setFlat(true);

        horizontalLayout->addWidget(infectedFilesLabel);


        horizontalLayout_5->addLayout(horizontalLayout);


        gridLayout_2->addWidget(frame, 5, 0, 1, 1);


        retranslateUi(scheduleScanObject);
        QObject::connect(stopButton, SIGNAL(clicked()), scheduleScanObject, SLOT(slot_stopButtonClicked()));
        QObject::connect(closeButton, SIGNAL(clicked()), scheduleScanObject, SLOT(slot_closeButtonClicked()));
        QObject::connect(errorsLabel, SIGNAL(clicked()), scheduleScanObject, SLOT(slot_totalErrorButtonClicked()));
        QObject::connect(infectedFilesLabel, SIGNAL(clicked()), scheduleScanObject, SLOT(slot_infectedFilesButtonClicked()));

        QMetaObject::connectSlotsByName(scheduleScanObject);
    } // setupUi

    void retranslateUi(QDialog *scheduleScanObject)
    {
        scheduleScanObject->setWindowTitle(QCoreApplication::translate("scheduleScanObject", "Scheduled Scan-Job", nullptr));
        picLabel->setText(QString());
        headerLabel->setText(QCoreApplication::translate("scheduleScanObject", ".... scheduled Scan-Job", nullptr));
        scanJobHeader->setText(QCoreApplication::translate("scheduleScanObject", "Scan-Job : ", nullptr));
        groupBox->setTitle(QCoreApplication::translate("scheduleScanObject", "Log-Messages / Status", nullptr));
        currentFileLabel->setText(QCoreApplication::translate("scheduleScanObject", "Status : ", nullptr));
        stopButton->setText(QCoreApplication::translate("scheduleScanObject", "stop", nullptr));
        closeButton->setText(QCoreApplication::translate("scheduleScanObject", "close", nullptr));
        engineVersionLabel->setText(QCoreApplication::translate("scheduleScanObject", "Engine Version : ", nullptr));
        scannedDirectoriesLabel->setText(QCoreApplication::translate("scheduleScanObject", "Scanned Directories : ", nullptr));
        scannedFilesLabel->setText(QCoreApplication::translate("scheduleScanObject", "Scanned Files : ", nullptr));
        errorsLabel->setText(QCoreApplication::translate("scheduleScanObject", "Total Errors : ", nullptr));
        infectedFilesLabel->setText(QCoreApplication::translate("scheduleScanObject", "Infected Files : ", nullptr));
    } // retranslateUi

};

namespace Ui {
    class scheduleScanObject: public Ui_scheduleScanObject {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_SCHEDULESCANOBJECT_H
