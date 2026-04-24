/********************************************************************************
** Form generated from reading UI file 'oglwgt.ui'
**
** Created by: Qt User Interface Compiler version 5.15.17
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_OGLWGT_H
#define UI_OGLWGT_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_OGLWgt
{
public:

    void setupUi(QWidget *OGLWgt)
    {
        if (OGLWgt->objectName().isEmpty())
            OGLWgt->setObjectName(QString::fromUtf8("OGLWgt"));
        OGLWgt->resize(400, 300);

        retranslateUi(OGLWgt);

        QMetaObject::connectSlotsByName(OGLWgt);
    } // setupUi

    void retranslateUi(QWidget *OGLWgt)
    {
        OGLWgt->setWindowTitle(QCoreApplication::translate("OGLWgt", "Form", nullptr));
    } // retranslateUi

};

namespace Ui {
    class OGLWgt: public Ui_OGLWgt {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_OGLWGT_H
