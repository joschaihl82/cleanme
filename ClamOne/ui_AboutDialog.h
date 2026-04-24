/********************************************************************************
** Form generated from reading UI file 'AboutDialog.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_ABOUTDIALOG_H
#define UI_ABOUTDIALOG_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_AboutDialog
{
public:
    QVBoxLayout *verticalLayout;
    QLabel *label;
    QLabel *labelAbout;
    QHBoxLayout *horizontalLayout_2;
    QLabel *labelVersionName;
    QLabel *labelVersionVal;
    QHBoxLayout *horizontalLayout;
    QSpacerItem *horizontalSpacer;
    QPushButton *pushButtonOk;

    void setupUi(QWidget *AboutDialog)
    {
        if (AboutDialog->objectName().isEmpty())
            AboutDialog->setObjectName(QString::fromUtf8("AboutDialog"));
        AboutDialog->resize(400, 180);
        verticalLayout = new QVBoxLayout(AboutDialog);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        label = new QLabel(AboutDialog);
        label->setObjectName(QString::fromUtf8("label"));
        QFont font;
        font.setPointSize(20);
        font.setBold(true);
        font.setWeight(75);
        label->setFont(font);
        label->setAlignment(Qt::AlignCenter);

        verticalLayout->addWidget(label);

        labelAbout = new QLabel(AboutDialog);
        labelAbout->setObjectName(QString::fromUtf8("labelAbout"));
        QSizePolicy sizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(labelAbout->sizePolicy().hasHeightForWidth());
        labelAbout->setSizePolicy(sizePolicy);
        labelAbout->setAlignment(Qt::AlignCenter);

        verticalLayout->addWidget(labelAbout);

        horizontalLayout_2 = new QHBoxLayout();
        horizontalLayout_2->setObjectName(QString::fromUtf8("horizontalLayout_2"));
        labelVersionName = new QLabel(AboutDialog);
        labelVersionName->setObjectName(QString::fromUtf8("labelVersionName"));
        labelVersionName->setAlignment(Qt::AlignCenter);

        horizontalLayout_2->addWidget(labelVersionName);

        labelVersionVal = new QLabel(AboutDialog);
        labelVersionVal->setObjectName(QString::fromUtf8("labelVersionVal"));
        QFont font1;
        font1.setBold(true);
        font1.setWeight(75);
        labelVersionVal->setFont(font1);

        horizontalLayout_2->addWidget(labelVersionVal);


        verticalLayout->addLayout(horizontalLayout_2);

        horizontalLayout = new QHBoxLayout();
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout->addItem(horizontalSpacer);

        pushButtonOk = new QPushButton(AboutDialog);
        pushButtonOk->setObjectName(QString::fromUtf8("pushButtonOk"));

        horizontalLayout->addWidget(pushButtonOk);


        verticalLayout->addLayout(horizontalLayout);


        retranslateUi(AboutDialog);

        QMetaObject::connectSlotsByName(AboutDialog);
    } // setupUi

    void retranslateUi(QWidget *AboutDialog)
    {
        AboutDialog->setWindowTitle(QCoreApplication::translate("AboutDialog", "Clam One - About", nullptr));
        label->setText(QCoreApplication::translate("AboutDialog", "CLAM ONE", nullptr));
        labelAbout->setText(QCoreApplication::translate("AboutDialog", "The frontend desktop application to the Clam Anti-Virus Engine<br /><br />For Unix and Linux Operation Systems", nullptr));
        labelVersionName->setText(QCoreApplication::translate("AboutDialog", "Clam One Version: ", nullptr));
        labelVersionVal->setText(QCoreApplication::translate("AboutDialog", "0", nullptr));
        pushButtonOk->setText(QCoreApplication::translate("AboutDialog", "Ok", nullptr));
    } // retranslateUi

};

namespace Ui {
    class AboutDialog: public Ui_AboutDialog {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_ABOUTDIALOG_H
