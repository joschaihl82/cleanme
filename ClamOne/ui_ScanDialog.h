/********************************************************************************
** Form generated from reading UI file 'ScanDialog.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_SCANDIALOG_H
#define UI_SCANDIALOG_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QDialog>
#include <QtWidgets/QFrame>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QPlainTextEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QStackedWidget>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_ScanDialog
{
public:
    QVBoxLayout *verticalLayout;
    QHBoxLayout *horizontalLayout;
    QLabel *labelTL;
    QLabel *labelTM;
    QLabel *labelTR;
    QHBoxLayout *horizontalLayout_3;
    QLabel *labelML;
    QStackedWidget *stackedWidget;
    QWidget *pageError;
    QVBoxLayout *verticalLayout_6;
    QLabel *labelErrorMessage;
    QSpacerItem *verticalSpacer_2;
    QHBoxLayout *horizontalLayout_10;
    QSpacerItem *horizontalSpacer_3;
    QPushButton *pushButtonErrorClose;
    QWidget *pageStartQuick;
    QVBoxLayout *verticalLayout_2;
    QHBoxLayout *horizontalLayout_4;
    QLabel *labelTitleQuick;
    QHBoxLayout *horizontalLayout_6;
    QFrame *frameQuick;
    QVBoxLayout *verticalLayout_4;
    QListWidget *listWidgetQuick;
    QHBoxLayout *horizontalLayout_5;
    QSpacerItem *horizontalSpacer;
    QPushButton *pushButtonAddFiles;
    QPushButton *pushButtonAddDir;
    QPushButton *pushButtonQuickScan;
    QPushButton *pushButtonQuickClose;
    QWidget *pageStartDeep;
    QVBoxLayout *verticalLayout_3;
    QHBoxLayout *horizontalLayout_7;
    QLabel *labelTitleDeep;
    QHBoxLayout *horizontalLayout_8;
    QFrame *frameDeep;
    QListWidget *listWidgetDeep;
    QHBoxLayout *horizontalLayout_9;
    QSpacerItem *horizontalSpacer_2;
    QPushButton *pushButtonDeepScan;
    QPushButton *pushButtonDeepClose;
    QWidget *pageRunning;
    QVBoxLayout *verticalLayout_5;
    QLabel *labelRunningTitle;
    QPlainTextEdit *plainTextEditOutput;
    QLabel *labelRunningBusyGif;
    QHBoxLayout *horizontalLayout_11;
    QSpacerItem *horizontalSpacer_4;
    QPushButton *pushButtonRunningAbort;
    QPushButton *pushButtonRunningClose;
    QHBoxLayout *horizontalLayout_2;
    QLabel *labelBL;
    QLabel *labelBM;
    QLabel *labelBR;

    void setupUi(QDialog *ScanDialog)
    {
        if (ScanDialog->objectName().isEmpty())
            ScanDialog->setObjectName(QString::fromUtf8("ScanDialog"));
        ScanDialog->resize(565, 335);
        ScanDialog->setStyleSheet(QString::fromUtf8(""));
        verticalLayout = new QVBoxLayout(ScanDialog);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        horizontalLayout = new QHBoxLayout();
        horizontalLayout->setSpacing(0);
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        labelTL = new QLabel(ScanDialog);
        labelTL->setObjectName(QString::fromUtf8("labelTL"));
        labelTL->setMinimumSize(QSize(180, 0));
        labelTL->setMaximumSize(QSize(16777215, 45));
        QFont font;
        font.setPointSize(20);
        font.setBold(true);
        font.setUnderline(true);
        font.setWeight(75);
        labelTL->setFont(font);
        labelTL->setStyleSheet(QString::fromUtf8("color: #000; background-color: #999999;"));
        labelTL->setAlignment(Qt::AlignCenter);

        horizontalLayout->addWidget(labelTL);

        labelTM = new QLabel(ScanDialog);
        labelTM->setObjectName(QString::fromUtf8("labelTM"));
        QSizePolicy sizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(labelTM->sizePolicy().hasHeightForWidth());
        labelTM->setSizePolicy(sizePolicy);
        labelTM->setStyleSheet(QString::fromUtf8("background-color: #999999;"));
        labelTM->setScaledContents(true);

        horizontalLayout->addWidget(labelTM);

        labelTR = new QLabel(ScanDialog);
        labelTR->setObjectName(QString::fromUtf8("labelTR"));
        labelTR->setStyleSheet(QString::fromUtf8("background-color: #999999;"));
        labelTR->setPixmap(QPixmap(QString::fromUtf8(":/images/banner_topr.png")));

        horizontalLayout->addWidget(labelTR);


        verticalLayout->addLayout(horizontalLayout);

        horizontalLayout_3 = new QHBoxLayout();
        horizontalLayout_3->setObjectName(QString::fromUtf8("horizontalLayout_3"));
        labelML = new QLabel(ScanDialog);
        labelML->setObjectName(QString::fromUtf8("labelML"));
        labelML->setMinimumSize(QSize(114, 0));
        QFont font1;
        font1.setPointSize(17);
        font1.setBold(true);
        font1.setWeight(75);
        labelML->setFont(font1);
        labelML->setStyleSheet(QString::fromUtf8("* {color: qlineargradient(spread:pad, x1:0 y1:0, x2:1 y2:0, stop:0 rgba(0, 0, 0, 255), stop:1 rgba(255, 255, 255, 255)); background: qlineargradient( x1:-0.5 y1:0, x2:1.5 y2:0, stop:0 #999999, stop:1 #fff);}"));
        labelML->setAlignment(Qt::AlignCenter);

        horizontalLayout_3->addWidget(labelML);

        stackedWidget = new QStackedWidget(ScanDialog);
        stackedWidget->setObjectName(QString::fromUtf8("stackedWidget"));
        stackedWidget->setFrameShape(QFrame::WinPanel);
        pageError = new QWidget();
        pageError->setObjectName(QString::fromUtf8("pageError"));
        verticalLayout_6 = new QVBoxLayout(pageError);
        verticalLayout_6->setObjectName(QString::fromUtf8("verticalLayout_6"));
        labelErrorMessage = new QLabel(pageError);
        labelErrorMessage->setObjectName(QString::fromUtf8("labelErrorMessage"));
        QFont font2;
        font2.setPointSize(12);
        labelErrorMessage->setFont(font2);
        labelErrorMessage->setWordWrap(true);

        verticalLayout_6->addWidget(labelErrorMessage);

        verticalSpacer_2 = new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding);

        verticalLayout_6->addItem(verticalSpacer_2);

        horizontalLayout_10 = new QHBoxLayout();
        horizontalLayout_10->setObjectName(QString::fromUtf8("horizontalLayout_10"));
        horizontalSpacer_3 = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_10->addItem(horizontalSpacer_3);

        pushButtonErrorClose = new QPushButton(pageError);
        pushButtonErrorClose->setObjectName(QString::fromUtf8("pushButtonErrorClose"));

        horizontalLayout_10->addWidget(pushButtonErrorClose);


        verticalLayout_6->addLayout(horizontalLayout_10);

        stackedWidget->addWidget(pageError);
        pageStartQuick = new QWidget();
        pageStartQuick->setObjectName(QString::fromUtf8("pageStartQuick"));
        verticalLayout_2 = new QVBoxLayout(pageStartQuick);
        verticalLayout_2->setObjectName(QString::fromUtf8("verticalLayout_2"));
        horizontalLayout_4 = new QHBoxLayout();
        horizontalLayout_4->setObjectName(QString::fromUtf8("horizontalLayout_4"));
        labelTitleQuick = new QLabel(pageStartQuick);
        labelTitleQuick->setObjectName(QString::fromUtf8("labelTitleQuick"));
        labelTitleQuick->setMinimumSize(QSize(0, 45));
        QFont font3;
        font3.setBold(true);
        font3.setWeight(75);
        labelTitleQuick->setFont(font3);
        labelTitleQuick->setAlignment(Qt::AlignCenter);

        horizontalLayout_4->addWidget(labelTitleQuick);


        verticalLayout_2->addLayout(horizontalLayout_4);

        horizontalLayout_6 = new QHBoxLayout();
        horizontalLayout_6->setObjectName(QString::fromUtf8("horizontalLayout_6"));
        frameQuick = new QFrame(pageStartQuick);
        frameQuick->setObjectName(QString::fromUtf8("frameQuick"));
        QSizePolicy sizePolicy1(QSizePolicy::Preferred, QSizePolicy::Expanding);
        sizePolicy1.setHorizontalStretch(0);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(frameQuick->sizePolicy().hasHeightForWidth());
        frameQuick->setSizePolicy(sizePolicy1);
        frameQuick->setAcceptDrops(true);
        frameQuick->setFrameShape(QFrame::WinPanel);
        frameQuick->setFrameShadow(QFrame::Raised);
        verticalLayout_4 = new QVBoxLayout(frameQuick);
        verticalLayout_4->setObjectName(QString::fromUtf8("verticalLayout_4"));
        listWidgetQuick = new QListWidget(frameQuick);
        listWidgetQuick->setObjectName(QString::fromUtf8("listWidgetQuick"));
        listWidgetQuick->setAcceptDrops(true);

        verticalLayout_4->addWidget(listWidgetQuick);


        horizontalLayout_6->addWidget(frameQuick);


        verticalLayout_2->addLayout(horizontalLayout_6);

        horizontalLayout_5 = new QHBoxLayout();
        horizontalLayout_5->setObjectName(QString::fromUtf8("horizontalLayout_5"));
        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_5->addItem(horizontalSpacer);

        pushButtonAddFiles = new QPushButton(pageStartQuick);
        pushButtonAddFiles->setObjectName(QString::fromUtf8("pushButtonAddFiles"));

        horizontalLayout_5->addWidget(pushButtonAddFiles);

        pushButtonAddDir = new QPushButton(pageStartQuick);
        pushButtonAddDir->setObjectName(QString::fromUtf8("pushButtonAddDir"));

        horizontalLayout_5->addWidget(pushButtonAddDir);

        pushButtonQuickScan = new QPushButton(pageStartQuick);
        pushButtonQuickScan->setObjectName(QString::fromUtf8("pushButtonQuickScan"));

        horizontalLayout_5->addWidget(pushButtonQuickScan);

        pushButtonQuickClose = new QPushButton(pageStartQuick);
        pushButtonQuickClose->setObjectName(QString::fromUtf8("pushButtonQuickClose"));

        horizontalLayout_5->addWidget(pushButtonQuickClose);


        verticalLayout_2->addLayout(horizontalLayout_5);

        stackedWidget->addWidget(pageStartQuick);
        pageStartDeep = new QWidget();
        pageStartDeep->setObjectName(QString::fromUtf8("pageStartDeep"));
        verticalLayout_3 = new QVBoxLayout(pageStartDeep);
        verticalLayout_3->setObjectName(QString::fromUtf8("verticalLayout_3"));
        horizontalLayout_7 = new QHBoxLayout();
        horizontalLayout_7->setObjectName(QString::fromUtf8("horizontalLayout_7"));
        labelTitleDeep = new QLabel(pageStartDeep);
        labelTitleDeep->setObjectName(QString::fromUtf8("labelTitleDeep"));
        labelTitleDeep->setMinimumSize(QSize(0, 45));
        labelTitleDeep->setFont(font3);
        labelTitleDeep->setAlignment(Qt::AlignCenter);

        horizontalLayout_7->addWidget(labelTitleDeep);


        verticalLayout_3->addLayout(horizontalLayout_7);

        horizontalLayout_8 = new QHBoxLayout();
        horizontalLayout_8->setObjectName(QString::fromUtf8("horizontalLayout_8"));
        frameDeep = new QFrame(pageStartDeep);
        frameDeep->setObjectName(QString::fromUtf8("frameDeep"));
        sizePolicy1.setHeightForWidth(frameDeep->sizePolicy().hasHeightForWidth());
        frameDeep->setSizePolicy(sizePolicy1);
        frameDeep->setFrameShape(QFrame::WinPanel);
        frameDeep->setFrameShadow(QFrame::Raised);
        listWidgetDeep = new QListWidget(frameDeep);
        listWidgetDeep->setObjectName(QString::fromUtf8("listWidgetDeep"));
        listWidgetDeep->setGeometry(QRect(30, 10, 256, 192));

        horizontalLayout_8->addWidget(frameDeep);


        verticalLayout_3->addLayout(horizontalLayout_8);

        horizontalLayout_9 = new QHBoxLayout();
        horizontalLayout_9->setObjectName(QString::fromUtf8("horizontalLayout_9"));
        horizontalSpacer_2 = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_9->addItem(horizontalSpacer_2);

        pushButtonDeepScan = new QPushButton(pageStartDeep);
        pushButtonDeepScan->setObjectName(QString::fromUtf8("pushButtonDeepScan"));

        horizontalLayout_9->addWidget(pushButtonDeepScan);

        pushButtonDeepClose = new QPushButton(pageStartDeep);
        pushButtonDeepClose->setObjectName(QString::fromUtf8("pushButtonDeepClose"));

        horizontalLayout_9->addWidget(pushButtonDeepClose);


        verticalLayout_3->addLayout(horizontalLayout_9);

        stackedWidget->addWidget(pageStartDeep);
        pageRunning = new QWidget();
        pageRunning->setObjectName(QString::fromUtf8("pageRunning"));
        verticalLayout_5 = new QVBoxLayout(pageRunning);
        verticalLayout_5->setObjectName(QString::fromUtf8("verticalLayout_5"));
        labelRunningTitle = new QLabel(pageRunning);
        labelRunningTitle->setObjectName(QString::fromUtf8("labelRunningTitle"));

        verticalLayout_5->addWidget(labelRunningTitle);

        plainTextEditOutput = new QPlainTextEdit(pageRunning);
        plainTextEditOutput->setObjectName(QString::fromUtf8("plainTextEditOutput"));
        plainTextEditOutput->setLineWrapMode(QPlainTextEdit::NoWrap);
        plainTextEditOutput->setReadOnly(true);

        verticalLayout_5->addWidget(plainTextEditOutput);

        labelRunningBusyGif = new QLabel(pageRunning);
        labelRunningBusyGif->setObjectName(QString::fromUtf8("labelRunningBusyGif"));
        labelRunningBusyGif->setAlignment(Qt::AlignCenter);

        verticalLayout_5->addWidget(labelRunningBusyGif);

        horizontalLayout_11 = new QHBoxLayout();
        horizontalLayout_11->setObjectName(QString::fromUtf8("horizontalLayout_11"));
        horizontalSpacer_4 = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_11->addItem(horizontalSpacer_4);

        pushButtonRunningAbort = new QPushButton(pageRunning);
        pushButtonRunningAbort->setObjectName(QString::fromUtf8("pushButtonRunningAbort"));

        horizontalLayout_11->addWidget(pushButtonRunningAbort);

        pushButtonRunningClose = new QPushButton(pageRunning);
        pushButtonRunningClose->setObjectName(QString::fromUtf8("pushButtonRunningClose"));

        horizontalLayout_11->addWidget(pushButtonRunningClose);


        verticalLayout_5->addLayout(horizontalLayout_11);

        stackedWidget->addWidget(pageRunning);

        horizontalLayout_3->addWidget(stackedWidget);


        verticalLayout->addLayout(horizontalLayout_3);

        horizontalLayout_2 = new QHBoxLayout();
        horizontalLayout_2->setSpacing(0);
        horizontalLayout_2->setObjectName(QString::fromUtf8("horizontalLayout_2"));
        labelBL = new QLabel(ScanDialog);
        labelBL->setObjectName(QString::fromUtf8("labelBL"));
        labelBL->setMinimumSize(QSize(180, 0));
        labelBL->setMaximumSize(QSize(16777215, 45));
        QFont font4;
        font4.setPointSize(12);
        font4.setBold(true);
        font4.setWeight(75);
        labelBL->setFont(font4);
        labelBL->setStyleSheet(QString::fromUtf8("color: #000; background-color: #999999;"));
        labelBL->setAlignment(Qt::AlignCenter);

        horizontalLayout_2->addWidget(labelBL);

        labelBM = new QLabel(ScanDialog);
        labelBM->setObjectName(QString::fromUtf8("labelBM"));
        labelBM->setStyleSheet(QString::fromUtf8("background-color: #999999;"));

        horizontalLayout_2->addWidget(labelBM);

        labelBR = new QLabel(ScanDialog);
        labelBR->setObjectName(QString::fromUtf8("labelBR"));
        labelBR->setStyleSheet(QString::fromUtf8("background-color: #999999;"));
        labelBR->setPixmap(QPixmap(QString::fromUtf8(":/images/banner_bottomr.png")));

        horizontalLayout_2->addWidget(labelBR);


        verticalLayout->addLayout(horizontalLayout_2);


        retranslateUi(ScanDialog);

        QMetaObject::connectSlotsByName(ScanDialog);
    } // setupUi

    void retranslateUi(QDialog *ScanDialog)
    {
        ScanDialog->setWindowTitle(QCoreApplication::translate("ScanDialog", "Dialog", nullptr));
        labelTL->setText(QCoreApplication::translate("ScanDialog", "Clam One", nullptr));
        labelTM->setText(QString());
        labelTR->setText(QString());
        labelML->setText(QString());
        labelErrorMessage->setText(QCoreApplication::translate("ScanDialog", "This requires \"clamdscan\" in order to function and the executable cannot be found. Please make sure that it is installed and placed in Clam One's PATH directory.", nullptr));
        pushButtonErrorClose->setText(QCoreApplication::translate("ScanDialog", "Close", nullptr));
        labelTitleQuick->setText(QCoreApplication::translate("ScanDialog", "Scan a single file or a whole directory", nullptr));
        pushButtonAddFiles->setText(QCoreApplication::translate("ScanDialog", "Add File(s)..", nullptr));
        pushButtonAddDir->setText(QCoreApplication::translate("ScanDialog", "Add Directory...", nullptr));
        pushButtonQuickScan->setText(QCoreApplication::translate("ScanDialog", "Scan", nullptr));
        pushButtonQuickClose->setText(QCoreApplication::translate("ScanDialog", "Close", nullptr));
        labelTitleDeep->setText(QCoreApplication::translate("ScanDialog", "Scan the whole system", nullptr));
        pushButtonDeepScan->setText(QCoreApplication::translate("ScanDialog", "Scan", nullptr));
        pushButtonDeepClose->setText(QCoreApplication::translate("ScanDialog", "Close", nullptr));
        labelRunningTitle->setText(QCoreApplication::translate("ScanDialog", "Scan Output:", nullptr));
        labelRunningBusyGif->setText(QString());
        pushButtonRunningAbort->setText(QCoreApplication::translate("ScanDialog", "Abort", nullptr));
        pushButtonRunningClose->setText(QCoreApplication::translate("ScanDialog", "Close", nullptr));
        labelBL->setText(QCoreApplication::translate("ScanDialog", "Scan the<br />Local Hard Drives", nullptr));
        labelBM->setText(QString());
        labelBR->setText(QString());
    } // retranslateUi

};

namespace Ui {
    class ScanDialog: public Ui_ScanDialog {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_SCANDIALOG_H
