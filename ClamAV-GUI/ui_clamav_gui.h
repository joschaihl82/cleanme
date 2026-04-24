/********************************************************************************
** Form generated from reading UI file 'clamav_gui.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_CLAMAV_GUI_H
#define UI_CLAMAV_GUI_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QWidget>
#include "src/myframe.h"

QT_BEGIN_NAMESPACE

class Ui_clamav_gui
{
public:
    QGridLayout *gridLayout;
    QTabWidget *tabWidget;
    QWidget *tab;
    myFrame *frame;

    void setupUi(QWidget *clamav_gui)
    {
        if (clamav_gui->objectName().isEmpty())
            clamav_gui->setObjectName(QString::fromUtf8("clamav_gui"));
        clamav_gui->resize(914, 652);
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/icons/icons/Clam.png"), QSize(), QIcon::Normal, QIcon::Off);
        clamav_gui->setWindowIcon(icon);
        gridLayout = new QGridLayout(clamav_gui);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        tabWidget = new QTabWidget(clamav_gui);
        tabWidget->setObjectName(QString::fromUtf8("tabWidget"));
        tabWidget->setTabShape(QTabWidget::Triangular);
        tabWidget->setIconSize(QSize(28, 28));
        tab = new QWidget();
        tab->setObjectName(QString::fromUtf8("tab"));
        tab->setMaximumSize(QSize(16777215, 450));
        tabWidget->addTab(tab, QString());

        gridLayout->addWidget(tabWidget, 0, 1, 1, 1);

        frame = new myFrame(clamav_gui);
        frame->setObjectName(QString::fromUtf8("frame"));
        frame->setMinimumSize(QSize(225, 0));
        frame->setStyleSheet(QString::fromUtf8("background-color:#35eae6;"));
        frame->setFrameShape(QFrame::StyledPanel);
        frame->setFrameShadow(QFrame::Raised);

        gridLayout->addWidget(frame, 0, 0, 1, 1);


        retranslateUi(clamav_gui);
        QObject::connect(clamav_gui, SIGNAL(destroyed()), clamav_gui, SLOT(slot_hideWindow()));

        tabWidget->setCurrentIndex(0);


        QMetaObject::connectSlotsByName(clamav_gui);
    } // setupUi

    void retranslateUi(QWidget *clamav_gui)
    {
        clamav_gui->setWindowTitle(QCoreApplication::translate("clamav_gui", "ClamAV-GUI", nullptr));
        tabWidget->setTabText(tabWidget->indexOf(tab), QCoreApplication::translate("clamav_gui", "Scan", nullptr));
    } // retranslateUi

};

namespace Ui {
    class clamav_gui: public Ui_clamav_gui {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_CLAMAV_GUI_H
