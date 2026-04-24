/********************************************************************************
** Form generated from reading UI file 'clamdconfstringoption.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_CLAMDCONFSTRINGOPTION_H
#define UI_CLAMDCONFSTRINGOPTION_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_clamdConfStringOption
{
public:
    QHBoxLayout *horizontalLayout;
    QFrame *frame;
    QGridLayout *gridLayout;
    QCheckBox *checkBox;
    QLineEdit *lineEdit;
    QSpacerItem *horizontalSpacer;
    QLabel *label;

    void setupUi(QWidget *clamdConfStringOption)
    {
        if (clamdConfStringOption->objectName().isEmpty())
            clamdConfStringOption->setObjectName(QString::fromUtf8("clamdConfStringOption"));
        clamdConfStringOption->resize(650, 32);
        QSizePolicy sizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(clamdConfStringOption->sizePolicy().hasHeightForWidth());
        clamdConfStringOption->setSizePolicy(sizePolicy);
        horizontalLayout = new QHBoxLayout(clamdConfStringOption);
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        horizontalLayout->setContentsMargins(-1, 2, -1, 2);
        frame = new QFrame(clamdConfStringOption);
        frame->setObjectName(QString::fromUtf8("frame"));
        frame->setFrameShape(QFrame::NoFrame);
        frame->setFrameShadow(QFrame::Raised);
        gridLayout = new QGridLayout(frame);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        gridLayout->setContentsMargins(-1, 1, -1, 1);
        checkBox = new QCheckBox(frame);
        checkBox->setObjectName(QString::fromUtf8("checkBox"));
        QSizePolicy sizePolicy1(QSizePolicy::Expanding, QSizePolicy::Fixed);
        sizePolicy1.setHorizontalStretch(3);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(checkBox->sizePolicy().hasHeightForWidth());
        checkBox->setSizePolicy(sizePolicy1);
        checkBox->setStyleSheet(QString::fromUtf8(""));

        gridLayout->addWidget(checkBox, 0, 0, 1, 1);

        lineEdit = new QLineEdit(frame);
        lineEdit->setObjectName(QString::fromUtf8("lineEdit"));
        QSizePolicy sizePolicy2(QSizePolicy::Expanding, QSizePolicy::Fixed);
        sizePolicy2.setHorizontalStretch(1);
        sizePolicy2.setVerticalStretch(0);
        sizePolicy2.setHeightForWidth(lineEdit->sizePolicy().hasHeightForWidth());
        lineEdit->setSizePolicy(sizePolicy2);
        lineEdit->setMinimumSize(QSize(0, 26));
        lineEdit->setMaximumSize(QSize(16777215, 16777215));

        gridLayout->addWidget(lineEdit, 0, 2, 1, 1);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout->addItem(horizontalSpacer, 0, 1, 1, 1);

        label = new QLabel(frame);
        label->setObjectName(QString::fromUtf8("label"));
        QSizePolicy sizePolicy3(QSizePolicy::Expanding, QSizePolicy::Fixed);
        sizePolicy3.setHorizontalStretch(0);
        sizePolicy3.setVerticalStretch(0);
        sizePolicy3.setHeightForWidth(label->sizePolicy().hasHeightForWidth());
        label->setSizePolicy(sizePolicy3);
        label->setMinimumSize(QSize(30, 0));
        label->setMaximumSize(QSize(30, 16777215));

        gridLayout->addWidget(label, 0, 3, 1, 1);


        horizontalLayout->addWidget(frame);


        retranslateUi(clamdConfStringOption);
        QObject::connect(checkBox, SIGNAL(clicked()), clamdConfStringOption, SLOT(slot_checkBoxClicked()));
        QObject::connect(lineEdit, SIGNAL(textChanged(QString)), clamdConfStringOption, SLOT(slot_lineEditChanged()));

        QMetaObject::connectSlotsByName(clamdConfStringOption);
    } // setupUi

    void retranslateUi(QWidget *clamdConfStringOption)
    {
        clamdConfStringOption->setWindowTitle(QCoreApplication::translate("clamdConfStringOption", "Form", nullptr));
        checkBox->setText(QCoreApplication::translate("clamdConfStringOption", "CheckBox", nullptr));
        label->setText(QString());
    } // retranslateUi

};

namespace Ui {
    class clamdConfStringOption: public Ui_clamdConfStringOption {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_CLAMDCONFSTRINGOPTION_H
