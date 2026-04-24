/********************************************************************************
** Form generated from reading UI file 'scanoptionyn.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_SCANOPTIONYN_H
#define UI_SCANOPTIONYN_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_scanoptionyn
{
public:
    QHBoxLayout *horizontalLayout_2;
    QFrame *frame;
    QHBoxLayout *horizontalLayout;
    QCheckBox *checkBox;
    QSpacerItem *horizontalSpacer;
    QComboBox *comboBox;

    void setupUi(QWidget *scanoptionyn)
    {
        if (scanoptionyn->objectName().isEmpty())
            scanoptionyn->setObjectName(QString::fromUtf8("scanoptionyn"));
        scanoptionyn->resize(877, 30);
        QSizePolicy sizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(scanoptionyn->sizePolicy().hasHeightForWidth());
        scanoptionyn->setSizePolicy(sizePolicy);
        scanoptionyn->setStyleSheet(QString::fromUtf8(""));
        horizontalLayout_2 = new QHBoxLayout(scanoptionyn);
        horizontalLayout_2->setSpacing(0);
        horizontalLayout_2->setObjectName(QString::fromUtf8("horizontalLayout_2"));
        horizontalLayout_2->setContentsMargins(-1, 1, -1, 1);
        frame = new QFrame(scanoptionyn);
        frame->setObjectName(QString::fromUtf8("frame"));
        QSizePolicy sizePolicy1(QSizePolicy::Preferred, QSizePolicy::Preferred);
        sizePolicy1.setHorizontalStretch(0);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(frame->sizePolicy().hasHeightForWidth());
        frame->setSizePolicy(sizePolicy1);
        frame->setFrameShape(QFrame::NoFrame);
        frame->setFrameShadow(QFrame::Raised);
        horizontalLayout = new QHBoxLayout(frame);
        horizontalLayout->setSpacing(0);
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        horizontalLayout->setContentsMargins(-1, 0, -1, 0);
        checkBox = new QCheckBox(frame);
        checkBox->setObjectName(QString::fromUtf8("checkBox"));

        horizontalLayout->addWidget(checkBox);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout->addItem(horizontalSpacer);

        comboBox = new QComboBox(frame);
        comboBox->addItem(QString());
        comboBox->addItem(QString());
        comboBox->setObjectName(QString::fromUtf8("comboBox"));

        horizontalLayout->addWidget(comboBox);


        horizontalLayout_2->addWidget(frame);


        retranslateUi(scanoptionyn);
        QObject::connect(checkBox, SIGNAL(clicked()), scanoptionyn, SLOT(slot_checkboxClicked()));
        QObject::connect(comboBox, SIGNAL(currentTextChanged(QString)), scanoptionyn, SLOT(slot_comboboxChanged(QString)));

        QMetaObject::connectSlotsByName(scanoptionyn);
    } // setupUi

    void retranslateUi(QWidget *scanoptionyn)
    {
        scanoptionyn->setWindowTitle(QCoreApplication::translate("scanoptionyn", "Form", nullptr));
        checkBox->setText(QCoreApplication::translate("scanoptionyn", "CheckBox", nullptr));
        comboBox->setItemText(0, QCoreApplication::translate("scanoptionyn", "yes", nullptr));
        comboBox->setItemText(1, QCoreApplication::translate("scanoptionyn", "no", nullptr));

    } // retranslateUi

};

namespace Ui {
    class scanoptionyn: public Ui_scanoptionyn {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_SCANOPTIONYN_H
