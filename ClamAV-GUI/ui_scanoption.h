/********************************************************************************
** Form generated from reading UI file 'scanoption.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_SCANOPTION_H
#define UI_SCANOPTION_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_scanoption
{
public:
    QVBoxLayout *verticalLayout;
    QFrame *frame;
    QHBoxLayout *horizontalLayout;
    QCheckBox *checkBox;
    QSpacerItem *horizontalSpacer;

    void setupUi(QWidget *scanoption)
    {
        if (scanoption->objectName().isEmpty())
            scanoption->setObjectName(QString::fromUtf8("scanoption"));
        scanoption->resize(701, 28);
        QSizePolicy sizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(scanoption->sizePolicy().hasHeightForWidth());
        scanoption->setSizePolicy(sizePolicy);
        scanoption->setAutoFillBackground(false);
        scanoption->setStyleSheet(QString::fromUtf8(""));
        verticalLayout = new QVBoxLayout(scanoption);
        verticalLayout->setSpacing(0);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        verticalLayout->setContentsMargins(-1, 1, -1, 1);
        frame = new QFrame(scanoption);
        frame->setObjectName(QString::fromUtf8("frame"));
        frame->setFrameShape(QFrame::NoFrame);
        frame->setFrameShadow(QFrame::Raised);
        horizontalLayout = new QHBoxLayout(frame);
        horizontalLayout->setSpacing(0);
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        horizontalLayout->setContentsMargins(9, 0, -1, 0);
        checkBox = new QCheckBox(frame);
        checkBox->setObjectName(QString::fromUtf8("checkBox"));
        QSizePolicy sizePolicy1(QSizePolicy::Minimum, QSizePolicy::Minimum);
        sizePolicy1.setHorizontalStretch(0);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(checkBox->sizePolicy().hasHeightForWidth());
        checkBox->setSizePolicy(sizePolicy1);

        horizontalLayout->addWidget(checkBox);

        horizontalSpacer = new QSpacerItem(469, 17, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout->addItem(horizontalSpacer);


        verticalLayout->addWidget(frame);


        retranslateUi(scanoption);
        QObject::connect(checkBox, SIGNAL(clicked()), scanoption, SLOT(slot_checkboxClicked()));

        QMetaObject::connectSlotsByName(scanoption);
    } // setupUi

    void retranslateUi(QWidget *scanoption)
    {
        scanoption->setWindowTitle(QCoreApplication::translate("scanoption", "Form", nullptr));
        checkBox->setText(QCoreApplication::translate("scanoption", "placeholder for optiontext", nullptr));
    } // retranslateUi

};

namespace Ui {
    class scanoption: public Ui_scanoption {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_SCANOPTION_H
