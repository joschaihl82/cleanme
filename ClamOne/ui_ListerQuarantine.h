/********************************************************************************
** Form generated from reading UI file 'ListerQuarantine.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_LISTERQUARANTINE_H
#define UI_LISTERQUARANTINE_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QDialog>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QVBoxLayout>

QT_BEGIN_NAMESPACE

class Ui_ListerQuarantine
{
public:
    QVBoxLayout *verticalLayout;
    QLabel *label;
    QListWidget *listWidget;
    QHBoxLayout *horizontalLayout;
    QSpacerItem *horizontalSpacer;
    QPushButton *pushButtonYesAll;
    QPushButton *pushButtonNoAll;
    QPushButton *pushButtonYes;
    QPushButton *pushButtonNo;

    void setupUi(QDialog *ListerQuarantine)
    {
        if (ListerQuarantine->objectName().isEmpty())
            ListerQuarantine->setObjectName(QString::fromUtf8("ListerQuarantine"));
        ListerQuarantine->resize(400, 300);
        verticalLayout = new QVBoxLayout(ListerQuarantine);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        label = new QLabel(ListerQuarantine);
        label->setObjectName(QString::fromUtf8("label"));

        verticalLayout->addWidget(label);

        listWidget = new QListWidget(ListerQuarantine);
        listWidget->setObjectName(QString::fromUtf8("listWidget"));
        listWidget->setAlternatingRowColors(true);
        listWidget->setSelectionMode(QAbstractItemView::SingleSelection);
        listWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
        listWidget->setTextElideMode(Qt::ElideNone);
        listWidget->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
        listWidget->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);

        verticalLayout->addWidget(listWidget);

        horizontalLayout = new QHBoxLayout();
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout->addItem(horizontalSpacer);

        pushButtonYesAll = new QPushButton(ListerQuarantine);
        pushButtonYesAll->setObjectName(QString::fromUtf8("pushButtonYesAll"));

        horizontalLayout->addWidget(pushButtonYesAll);

        pushButtonNoAll = new QPushButton(ListerQuarantine);
        pushButtonNoAll->setObjectName(QString::fromUtf8("pushButtonNoAll"));

        horizontalLayout->addWidget(pushButtonNoAll);

        pushButtonYes = new QPushButton(ListerQuarantine);
        pushButtonYes->setObjectName(QString::fromUtf8("pushButtonYes"));

        horizontalLayout->addWidget(pushButtonYes);

        pushButtonNo = new QPushButton(ListerQuarantine);
        pushButtonNo->setObjectName(QString::fromUtf8("pushButtonNo"));

        horizontalLayout->addWidget(pushButtonNo);


        verticalLayout->addLayout(horizontalLayout);


        retranslateUi(ListerQuarantine);

        QMetaObject::connectSlotsByName(ListerQuarantine);
    } // setupUi

    void retranslateUi(QDialog *ListerQuarantine)
    {
        ListerQuarantine->setWindowTitle(QCoreApplication::translate("ListerQuarantine", "Dialog", nullptr));
        label->setText(QCoreApplication::translate("ListerQuarantine", "<h1><b>Quarantine</b></h1>\n"
"Do you want to quarantine?<br />", nullptr));
        pushButtonYesAll->setText(QCoreApplication::translate("ListerQuarantine", "Yes All", nullptr));
        pushButtonNoAll->setText(QCoreApplication::translate("ListerQuarantine", "No All", nullptr));
        pushButtonYes->setText(QCoreApplication::translate("ListerQuarantine", "Yes", nullptr));
        pushButtonNo->setText(QCoreApplication::translate("ListerQuarantine", "No", nullptr));
    } // retranslateUi

};

namespace Ui {
    class ListerQuarantine: public Ui_ListerQuarantine {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_LISTERQUARANTINE_H
