/********************************************************************************
** Form generated from reading UI file 'logviewobject.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_LOGVIEWOBJECT_H
#define UI_LOGVIEWOBJECT_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QDialog>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_logViewObject
{
public:
    QGridLayout *gridLayout;
    QTabWidget *logTab;
    QWidget *tab;
    QPushButton *clearLogButton;
    QSpacerItem *horizontalSpacer;
    QPushButton *closeButton;

    void setupUi(QDialog *logViewObject)
    {
        if (logViewObject->objectName().isEmpty())
            logViewObject->setObjectName(QString::fromUtf8("logViewObject"));
        logViewObject->resize(657, 429);
        gridLayout = new QGridLayout(logViewObject);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        logTab = new QTabWidget(logViewObject);
        logTab->setObjectName(QString::fromUtf8("logTab"));
        tab = new QWidget();
        tab->setObjectName(QString::fromUtf8("tab"));
        logTab->addTab(tab, QString());

        gridLayout->addWidget(logTab, 0, 0, 1, 3);

        clearLogButton = new QPushButton(logViewObject);
        clearLogButton->setObjectName(QString::fromUtf8("clearLogButton"));
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/icons/icons/trash-can.png"), QSize(), QIcon::Normal, QIcon::Off);
        clearLogButton->setIcon(icon);
        clearLogButton->setIconSize(QSize(22, 22));

        gridLayout->addWidget(clearLogButton, 1, 0, 1, 1);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout->addItem(horizontalSpacer, 1, 1, 1, 1);

        closeButton = new QPushButton(logViewObject);
        closeButton->setObjectName(QString::fromUtf8("closeButton"));
        QIcon icon1;
        icon1.addFile(QString::fromUtf8(":/icons/icons/application-exit.png"), QSize(), QIcon::Normal, QIcon::Off);
        closeButton->setIcon(icon1);
        closeButton->setIconSize(QSize(22, 22));

        gridLayout->addWidget(closeButton, 1, 2, 1, 1);


        retranslateUi(logViewObject);
        QObject::connect(clearLogButton, SIGNAL(clicked()), logViewObject, SLOT(slot_clearLogButtonClicked()));
        QObject::connect(closeButton, SIGNAL(clicked()), logViewObject, SLOT(slot_closeButtonClicked()));

        logTab->setCurrentIndex(0);


        QMetaObject::connectSlotsByName(logViewObject);
    } // setupUi

    void retranslateUi(QDialog *logViewObject)
    {
        logViewObject->setWindowTitle(QCoreApplication::translate("logViewObject", "Dialog", nullptr));
        logTab->setTabText(logTab->indexOf(tab), QCoreApplication::translate("logViewObject", "Tab 1", nullptr));
        clearLogButton->setText(QCoreApplication::translate("logViewObject", "clear log", nullptr));
        closeButton->setText(QCoreApplication::translate("logViewObject", "close", nullptr));
    } // retranslateUi

};

namespace Ui {
    class logViewObject: public Ui_logViewObject {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_LOGVIEWOBJECT_H
