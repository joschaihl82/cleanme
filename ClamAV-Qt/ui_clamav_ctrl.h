/********************************************************************************
** Form generated from reading UI file 'clamav_ctrl.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_CLAMAV_CTRL_H
#define UI_CLAMAV_CTRL_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_clamav_ctrl
{
public:
    QGridLayout *gridLayout;
    QLabel *label;

    void setupUi(QWidget *clamav_ctrl)
    {
        if (clamav_ctrl->objectName().isEmpty())
            clamav_ctrl->setObjectName(QString::fromUtf8("clamav_ctrl"));
        clamav_ctrl->resize(226, 220);
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/icons/icons/Clam.png"), QSize(), QIcon::Normal, QIcon::Off);
        clamav_ctrl->setWindowIcon(icon);
        clamav_ctrl->setWindowOpacity(1.000000000000000);
        clamav_ctrl->setAutoFillBackground(false);
        gridLayout = new QGridLayout(clamav_ctrl);
        gridLayout->setSpacing(6);
        gridLayout->setContentsMargins(11, 11, 11, 11);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        label = new QLabel(clamav_ctrl);
        label->setObjectName(QString::fromUtf8("label"));
        label->setPixmap(QPixmap(QString::fromUtf8(":/icons/icons/Clam.png")));

        gridLayout->addWidget(label, 0, 0, 1, 1);


        retranslateUi(clamav_ctrl);

        QMetaObject::connectSlotsByName(clamav_ctrl);
    } // setupUi

    void retranslateUi(QWidget *clamav_ctrl)
    {
        clamav_ctrl->setWindowTitle(QCoreApplication::translate("clamav_ctrl", "clamav_ctrl", nullptr));
        label->setText(QString());
    } // retranslateUi

};

namespace Ui {
    class clamav_ctrl: public Ui_clamav_ctrl {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_CLAMAV_CTRL_H
