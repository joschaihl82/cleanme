/********************************************************************************
** Form generated from reading UI file 'clamdconfspinboxoption.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_CLAMDCONFSPINBOXOPTION_H
#define UI_CLAMDCONFSPINBOXOPTION_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_clamdconfspinboxoption
{
public:
    QHBoxLayout *horizontalLayout;
    QFrame *frame;
    QGridLayout *gridLayout;
    QCheckBox *checkBox;
    QLabel *label;
    QSpinBox *spinBox;
    QSpacerItem *horizontalSpacer;

    void setupUi(QWidget *clamdconfspinboxoption)
    {
        if (clamdconfspinboxoption->objectName().isEmpty())
            clamdconfspinboxoption->setObjectName(QString::fromUtf8("clamdconfspinboxoption"));
        clamdconfspinboxoption->resize(825, 35);
        QSizePolicy sizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(clamdconfspinboxoption->sizePolicy().hasHeightForWidth());
        clamdconfspinboxoption->setSizePolicy(sizePolicy);
        clamdconfspinboxoption->setAutoFillBackground(true);
        horizontalLayout = new QHBoxLayout(clamdconfspinboxoption);
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        horizontalLayout->setContentsMargins(-1, 2, -1, 2);
        frame = new QFrame(clamdconfspinboxoption);
        frame->setObjectName(QString::fromUtf8("frame"));
        frame->setFrameShape(QFrame::NoFrame);
        frame->setFrameShadow(QFrame::Raised);
        gridLayout = new QGridLayout(frame);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        gridLayout->setContentsMargins(-1, 2, -1, 2);
        checkBox = new QCheckBox(frame);
        checkBox->setObjectName(QString::fromUtf8("checkBox"));
        QSizePolicy sizePolicy1(QSizePolicy::Expanding, QSizePolicy::Fixed);
        sizePolicy1.setHorizontalStretch(9);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(checkBox->sizePolicy().hasHeightForWidth());
        checkBox->setSizePolicy(sizePolicy1);
        checkBox->setMaximumSize(QSize(16777215, 16777215));

        gridLayout->addWidget(checkBox, 0, 0, 1, 1);

        label = new QLabel(frame);
        label->setObjectName(QString::fromUtf8("label"));
        QSizePolicy sizePolicy2(QSizePolicy::Expanding, QSizePolicy::Fixed);
        sizePolicy2.setHorizontalStretch(1);
        sizePolicy2.setVerticalStretch(0);
        sizePolicy2.setHeightForWidth(label->sizePolicy().hasHeightForWidth());
        label->setSizePolicy(sizePolicy2);
        label->setMinimumSize(QSize(30, 0));
        label->setMaximumSize(QSize(30, 16777215));

        gridLayout->addWidget(label, 0, 3, 1, 1);

        spinBox = new QSpinBox(frame);
        spinBox->setObjectName(QString::fromUtf8("spinBox"));
        sizePolicy2.setHeightForWidth(spinBox->sizePolicy().hasHeightForWidth());
        spinBox->setSizePolicy(sizePolicy2);
        spinBox->setMinimumSize(QSize(0, 27));
        spinBox->setAutoFillBackground(true);

        gridLayout->addWidget(spinBox, 0, 2, 1, 1);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout->addItem(horizontalSpacer, 0, 1, 1, 1);


        horizontalLayout->addWidget(frame);


        retranslateUi(clamdconfspinboxoption);
        QObject::connect(checkBox, SIGNAL(clicked()), clamdconfspinboxoption, SLOT(slot_checkboxClicked()));
        QObject::connect(spinBox, SIGNAL(valueChanged(int)), clamdconfspinboxoption, SLOT(slot_spinboxChanged()));

        QMetaObject::connectSlotsByName(clamdconfspinboxoption);
    } // setupUi

    void retranslateUi(QWidget *clamdconfspinboxoption)
    {
        clamdconfspinboxoption->setWindowTitle(QCoreApplication::translate("clamdconfspinboxoption", "Form", nullptr));
        checkBox->setText(QCoreApplication::translate("clamdconfspinboxoption", "CheckBox", nullptr));
        label->setText(QString());
    } // retranslateUi

};

namespace Ui {
    class clamdconfspinboxoption: public Ui_clamdconfspinboxoption {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_CLAMDCONFSPINBOXOPTION_H
