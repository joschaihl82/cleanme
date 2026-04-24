/********************************************************************************
** Form generated from reading UI file 'myframe.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_MYFRAME_H
#define UI_MYFRAME_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QFrame>
#include <QtWidgets/QLabel>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QVBoxLayout>

QT_BEGIN_NAMESPACE

class Ui_myFrame
{
public:
    QVBoxLayout *verticalLayout;
    QLabel *label_2;
    QLabel *versionLabel;
    QSpacerItem *verticalSpacer;

    void setupUi(QFrame *myFrame)
    {
        if (myFrame->objectName().isEmpty())
            myFrame->setObjectName(QString::fromUtf8("myFrame"));
        myFrame->resize(218, 583);
        myFrame->setStyleSheet(QString::fromUtf8(""));
        myFrame->setFrameShape(QFrame::NoFrame);
        myFrame->setFrameShadow(QFrame::Plain);
        verticalLayout = new QVBoxLayout(myFrame);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        label_2 = new QLabel(myFrame);
        label_2->setObjectName(QString::fromUtf8("label_2"));
        QSizePolicy sizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(label_2->sizePolicy().hasHeightForWidth());
        label_2->setSizePolicy(sizePolicy);
        label_2->setMinimumSize(QSize(150, 205));
        label_2->setMaximumSize(QSize(150, 205));
        label_2->setAutoFillBackground(false);
        label_2->setStyleSheet(QString::fromUtf8("background-color:transparent;padding:5px"));
        label_2->setFrameShape(QFrame::NoFrame);
        label_2->setFrameShadow(QFrame::Plain);

        verticalLayout->addWidget(label_2);

        versionLabel = new QLabel(myFrame);
        versionLabel->setObjectName(QString::fromUtf8("versionLabel"));
        versionLabel->setMinimumSize(QSize(200, 0));
        versionLabel->setMaximumSize(QSize(200, 16777215));
        versionLabel->setStyleSheet(QString::fromUtf8("background-color:lightgrey;padding:5px"));
        versionLabel->setFrameShape(QFrame::Panel);
        versionLabel->setFrameShadow(QFrame::Sunken);

        verticalLayout->addWidget(versionLabel);

        verticalSpacer = new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding);

        verticalLayout->addItem(verticalSpacer);


        retranslateUi(myFrame);

        QMetaObject::connectSlotsByName(myFrame);
    } // setupUi

    void retranslateUi(QFrame *myFrame)
    {
        myFrame->setWindowTitle(QCoreApplication::translate("myFrame", "Frame", nullptr));
        label_2->setText(QString());
        versionLabel->setText(QString());
    } // retranslateUi

};

namespace Ui {
    class myFrame: public Ui_myFrame {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_MYFRAME_H
