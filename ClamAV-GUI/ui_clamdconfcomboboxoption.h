/********************************************************************************
** Form generated from reading UI file 'clamdconfcomboboxoption.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_CLAMDCONFCOMBOBOXOPTION_H
#define UI_CLAMDCONFCOMBOBOXOPTION_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_clamdconfcomboboxoption
{
public:
    QHBoxLayout *horizontalLayout;
    QFrame *frame;
    QGridLayout *gridLayout;
    QComboBox *comboBox;
    QCheckBox *checkBox;
    QSpacerItem *horizontalSpacer;
    QLabel *label;

    void setupUi(QWidget *clamdconfcomboboxoption)
    {
        if (clamdconfcomboboxoption->objectName().isEmpty())
            clamdconfcomboboxoption->setObjectName(QString::fromUtf8("clamdconfcomboboxoption"));
        clamdconfcomboboxoption->resize(650, 32);
        QSizePolicy sizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(clamdconfcomboboxoption->sizePolicy().hasHeightForWidth());
        clamdconfcomboboxoption->setSizePolicy(sizePolicy);
        horizontalLayout = new QHBoxLayout(clamdconfcomboboxoption);
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        horizontalLayout->setContentsMargins(-1, 2, -1, 2);
        frame = new QFrame(clamdconfcomboboxoption);
        frame->setObjectName(QString::fromUtf8("frame"));
        frame->setFrameShape(QFrame::NoFrame);
        frame->setFrameShadow(QFrame::Raised);
        gridLayout = new QGridLayout(frame);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        gridLayout->setContentsMargins(-1, 1, -1, 1);
        comboBox = new QComboBox(frame);
        comboBox->setObjectName(QString::fromUtf8("comboBox"));
        QSizePolicy sizePolicy1(QSizePolicy::Preferred, QSizePolicy::Fixed);
        sizePolicy1.setHorizontalStretch(1);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(comboBox->sizePolicy().hasHeightForWidth());
        comboBox->setSizePolicy(sizePolicy1);
        comboBox->setMinimumSize(QSize(0, 26));
        comboBox->setAutoFillBackground(true);

        gridLayout->addWidget(comboBox, 0, 2, 1, 1);

        checkBox = new QCheckBox(frame);
        checkBox->setObjectName(QString::fromUtf8("checkBox"));
        QSizePolicy sizePolicy2(QSizePolicy::Expanding, QSizePolicy::Fixed);
        sizePolicy2.setHorizontalStretch(9);
        sizePolicy2.setVerticalStretch(0);
        sizePolicy2.setHeightForWidth(checkBox->sizePolicy().hasHeightForWidth());
        checkBox->setSizePolicy(sizePolicy2);
        checkBox->setMaximumSize(QSize(16777215, 16777215));
        checkBox->setStyleSheet(QString::fromUtf8(""));

        gridLayout->addWidget(checkBox, 0, 0, 1, 1);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout->addItem(horizontalSpacer, 0, 1, 1, 1);

        label = new QLabel(frame);
        label->setObjectName(QString::fromUtf8("label"));
        QSizePolicy sizePolicy3(QSizePolicy::Expanding, QSizePolicy::Fixed);
        sizePolicy3.setHorizontalStretch(1);
        sizePolicy3.setVerticalStretch(0);
        sizePolicy3.setHeightForWidth(label->sizePolicy().hasHeightForWidth());
        label->setSizePolicy(sizePolicy3);
        label->setMinimumSize(QSize(30, 0));
        label->setMaximumSize(QSize(30, 16777215));

        gridLayout->addWidget(label, 0, 3, 1, 1);


        horizontalLayout->addWidget(frame);


        retranslateUi(clamdconfcomboboxoption);
        QObject::connect(checkBox, SIGNAL(clicked()), clamdconfcomboboxoption, SLOT(slot_checkBoxClicked()));
        QObject::connect(comboBox, SIGNAL(currentTextChanged(QString)), clamdconfcomboboxoption, SLOT(slot_comboBoxChanged()));

        QMetaObject::connectSlotsByName(clamdconfcomboboxoption);
    } // setupUi

    void retranslateUi(QWidget *clamdconfcomboboxoption)
    {
        clamdconfcomboboxoption->setWindowTitle(QCoreApplication::translate("clamdconfcomboboxoption", "Form", nullptr));
        checkBox->setText(QString());
        label->setText(QString());
    } // retranslateUi

};

namespace Ui {
    class clamdconfcomboboxoption: public Ui_clamdconfcomboboxoption {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_CLAMDCONFCOMBOBOXOPTION_H
