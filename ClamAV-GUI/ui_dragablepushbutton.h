/********************************************************************************
** Form generated from reading UI file 'dragablepushbutton.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_DRAGABLEPUSHBUTTON_H
#define UI_DRAGABLEPUSHBUTTON_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QPushButton>

QT_BEGIN_NAMESPACE

class Ui_dragablePushButton
{
public:

    void setupUi(QPushButton *dragablePushButton)
    {
        if (dragablePushButton->objectName().isEmpty())
            dragablePushButton->setObjectName(QString::fromUtf8("dragablePushButton"));
        dragablePushButton->resize(214, 42);

        retranslateUi(dragablePushButton);

        QMetaObject::connectSlotsByName(dragablePushButton);
    } // setupUi

    void retranslateUi(QPushButton *dragablePushButton)
    {
        dragablePushButton->setWindowTitle(QCoreApplication::translate("dragablePushButton", "Frame", nullptr));
    } // retranslateUi

};

namespace Ui {
    class dragablePushButton: public Ui_dragablePushButton {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_DRAGABLEPUSHBUTTON_H
