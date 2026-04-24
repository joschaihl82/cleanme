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
#include <QtWidgets/QLabel>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_clamav_gui
{
public:
    QGridLayout *gridLayout;
    QTabWidget *tabWidget;
    QWidget *tab;
    QLabel *label;

    void setupUi(QWidget *clamav_gui)
    {
        if (clamav_gui->objectName().isEmpty())
            clamav_gui->setObjectName(QString::fromUtf8("clamav_gui"));
        clamav_gui->resize(672, 652);
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/icons/icons/Clam.png"), QSize(), QIcon::Normal, QIcon::Off);
        clamav_gui->setWindowIcon(icon);
        gridLayout = new QGridLayout(clamav_gui);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        tabWidget = new QTabWidget(clamav_gui);
        tabWidget->setObjectName(QString::fromUtf8("tabWidget"));
        tabWidget->setTabShape(QTabWidget::Triangular);
        tab = new QWidget();
        tab->setObjectName(QString::fromUtf8("tab"));
        tab->setMaximumSize(QSize(16777215, 450));
        tabWidget->addTab(tab, QString());

        gridLayout->addWidget(tabWidget, 0, 1, 2, 1);

        label = new QLabel(clamav_gui);
        label->setObjectName(QString::fromUtf8("label"));
        label->setPixmap(QPixmap(QString::fromUtf8(":/icons/icons/logo.png")));
        label->setScaledContents(true);

        gridLayout->addWidget(label, 0, 0, 2, 1);


        retranslateUi(clamav_gui);
        QObject::connect(clamav_gui, SIGNAL(destroyed()), clamav_gui, SLOT(slot_hideWindow()));

        tabWidget->setCurrentIndex(0);


        QMetaObject::connectSlotsByName(clamav_gui);
    } // setupUi

    void retranslateUi(QWidget *clamav_gui)
    {
        clamav_gui->setWindowTitle(QCoreApplication::translate("clamav_gui", "ClamAV-GUI", nullptr));
        tabWidget->setTabText(tabWidget->indexOf(tab), QCoreApplication::translate("clamav_gui", "Scan", nullptr));
        label->setText(QString());
    } // retranslateUi

};

namespace Ui {
    class clamav_gui: public Ui_clamav_gui {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_CLAMAV_GUI_H
