/********************************************************************************
** Form generated from reading UI file 'progressdialog.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_PROGRESSDIALOG_H
#define UI_PROGRESSDIALOG_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_progressDialog
{
public:
    QGridLayout *gridLayout;
    QFrame *frame;
    QVBoxLayout *verticalLayout;
    QSpacerItem *verticalSpacer;
    QFrame *progressFrame;
    QHBoxLayout *horizontalLayout;
    QLabel *progressText;

    void setupUi(QWidget *progressDialog)
    {
        if (progressDialog->objectName().isEmpty())
            progressDialog->setObjectName(QString::fromUtf8("progressDialog"));
        progressDialog->resize(300, 180);
        progressDialog->setMinimumSize(QSize(300, 180));
        progressDialog->setMaximumSize(QSize(300, 180));
        gridLayout = new QGridLayout(progressDialog);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        frame = new QFrame(progressDialog);
        frame->setObjectName(QString::fromUtf8("frame"));
        frame->setStyleSheet(QString::fromUtf8(""));
        frame->setFrameShape(QFrame::Panel);
        frame->setFrameShadow(QFrame::Raised);
        verticalLayout = new QVBoxLayout(frame);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        verticalSpacer = new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding);

        verticalLayout->addItem(verticalSpacer);

        progressFrame = new QFrame(frame);
        progressFrame->setObjectName(QString::fromUtf8("progressFrame"));
        progressFrame->setMaximumSize(QSize(16777215, 50));
        progressFrame->setFrameShape(QFrame::Panel);
        progressFrame->setFrameShadow(QFrame::Sunken);
        horizontalLayout = new QHBoxLayout(progressFrame);
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        progressText = new QLabel(progressFrame);
        progressText->setObjectName(QString::fromUtf8("progressText"));
        progressText->setAlignment(Qt::AlignCenter);

        horizontalLayout->addWidget(progressText);


        verticalLayout->addWidget(progressFrame);


        gridLayout->addWidget(frame, 0, 0, 1, 1);


        retranslateUi(progressDialog);

        QMetaObject::connectSlotsByName(progressDialog);
    } // setupUi

    void retranslateUi(QWidget *progressDialog)
    {
        progressDialog->setWindowTitle(QCoreApplication::translate("progressDialog", "Form", nullptr));
        progressText->setText(QString());
    } // retranslateUi

};

namespace Ui {
    class progressDialog: public Ui_progressDialog {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_PROGRESSDIALOG_H
