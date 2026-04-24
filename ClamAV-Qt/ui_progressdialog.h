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
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_progressDialog
{
public:
    QGridLayout *gridLayout;
    QLabel *movieLabel;
    QFrame *progressFrame;
    QHBoxLayout *horizontalLayout;
    QLabel *progressText;

    void setupUi(QWidget *progressDialog)
    {
        if (progressDialog->objectName().isEmpty())
            progressDialog->setObjectName(QString::fromUtf8("progressDialog"));
        progressDialog->resize(300, 160);
        progressDialog->setMinimumSize(QSize(300, 160));
        progressDialog->setMaximumSize(QSize(16777215, 220));
        gridLayout = new QGridLayout(progressDialog);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        movieLabel = new QLabel(progressDialog);
        movieLabel->setObjectName(QString::fromUtf8("movieLabel"));
        movieLabel->setAlignment(Qt::AlignCenter);

        gridLayout->addWidget(movieLabel, 0, 0, 1, 1);

        progressFrame = new QFrame(progressDialog);
        progressFrame->setObjectName(QString::fromUtf8("progressFrame"));
        progressFrame->setMaximumSize(QSize(16777215, 50));
        progressFrame->setFrameShape(QFrame::NoFrame);
        progressFrame->setFrameShadow(QFrame::Raised);
        horizontalLayout = new QHBoxLayout(progressFrame);
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        progressText = new QLabel(progressFrame);
        progressText->setObjectName(QString::fromUtf8("progressText"));
        progressText->setAlignment(Qt::AlignCenter);

        horizontalLayout->addWidget(progressText);


        gridLayout->addWidget(progressFrame, 1, 0, 1, 1);


        retranslateUi(progressDialog);

        QMetaObject::connectSlotsByName(progressDialog);
    } // setupUi

    void retranslateUi(QWidget *progressDialog)
    {
        progressDialog->setWindowTitle(QCoreApplication::translate("progressDialog", "Form", nullptr));
        movieLabel->setText(QString());
        progressText->setText(QString());
    } // retranslateUi

};

namespace Ui {
    class progressDialog: public Ui_progressDialog {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_PROGRESSDIALOG_H
