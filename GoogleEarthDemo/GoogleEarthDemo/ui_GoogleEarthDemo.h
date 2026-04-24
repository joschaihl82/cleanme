/********************************************************************************
** Form generated from reading UI file 'GoogleEarthDemo.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_GOOGLEEARTHDEMO_H
#define UI_GOOGLEEARTHDEMO_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_GoogleEarthDemoClass
{
public:
    QHBoxLayout *horizontalLayout;
    QWidget *wgtRight;
    QVBoxLayout *verticalLayout;
    QWidget *wgtRTop;
    QPushButton *btnFir;
    QPushButton *btnSec;
    QLabel *label;
    QPushButton *btnGet;
    QPushButton *btnChange;
    QWidget *widget;
    QHBoxLayout *horizontalLayout_4;
    QHBoxLayout *horizontalLayout_3;
    QLabel *label_2;
    QLineEdit *edtx;
    QHBoxLayout *horizontalLayout_2;
    QLabel *label_3;
    QLineEdit *edty;
    QPushButton *btnSave;
    QPushButton *btnKML;
    QWidget *widget_2;
    QVBoxLayout *verticalLayout_2;
    QHBoxLayout *horizontalLayout_6;
    QLabel *label_5;
    QLineEdit *edtAtd;
    QHBoxLayout *horizontalLayout_7;
    QLabel *label_6;
    QLineEdit *edtStd;
    QHBoxLayout *horizontalLayout_5;
    QLabel *label_4;
    QLineEdit *edtLtd;
    QWidget *wgt;

    void setupUi(QWidget *GoogleEarthDemoClass)
    {
        if (GoogleEarthDemoClass->objectName().isEmpty())
            GoogleEarthDemoClass->setObjectName(QString::fromUtf8("GoogleEarthDemoClass"));
        GoogleEarthDemoClass->resize(552, 373);
        horizontalLayout = new QHBoxLayout(GoogleEarthDemoClass);
        horizontalLayout->setSpacing(0);
        horizontalLayout->setContentsMargins(11, 11, 11, 11);
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        horizontalLayout->setContentsMargins(0, 0, 0, 0);
        wgtRight = new QWidget(GoogleEarthDemoClass);
        wgtRight->setObjectName(QString::fromUtf8("wgtRight"));
        QSizePolicy sizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(wgtRight->sizePolicy().hasHeightForWidth());
        wgtRight->setSizePolicy(sizePolicy);
        wgtRight->setMaximumSize(QSize(300, 16777215));
        verticalLayout = new QVBoxLayout(wgtRight);
        verticalLayout->setSpacing(0);
        verticalLayout->setContentsMargins(11, 11, 11, 11);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        verticalLayout->setContentsMargins(0, 0, 0, 0);
        wgtRTop = new QWidget(wgtRight);
        wgtRTop->setObjectName(QString::fromUtf8("wgtRTop"));
        wgtRTop->setMaximumSize(QSize(300, 16777215));
        btnFir = new QPushButton(wgtRTop);
        btnFir->setObjectName(QString::fromUtf8("btnFir"));
        btnFir->setGeometry(QRect(130, 10, 56, 30));
        btnFir->setMinimumSize(QSize(0, 25));
        btnSec = new QPushButton(wgtRTop);
        btnSec->setObjectName(QString::fromUtf8("btnSec"));
        btnSec->setGeometry(QRect(210, 10, 56, 31));
        btnSec->setMinimumSize(QSize(0, 25));
        label = new QLabel(wgtRTop);
        label->setObjectName(QString::fromUtf8("label"));
        label->setGeometry(QRect(10, 10, 100, 20));
        label->setMinimumSize(QSize(100, 20));
        btnGet = new QPushButton(wgtRTop);
        btnGet->setObjectName(QString::fromUtf8("btnGet"));
        btnGet->setGeometry(QRect(10, 50, 100, 30));
        btnGet->setMinimumSize(QSize(100, 25));
        btnChange = new QPushButton(wgtRTop);
        btnChange->setObjectName(QString::fromUtf8("btnChange"));
        btnChange->setGeometry(QRect(10, 90, 56, 30));
        btnChange->setMinimumSize(QSize(0, 25));
        widget = new QWidget(wgtRTop);
        widget->setObjectName(QString::fromUtf8("widget"));
        widget->setGeometry(QRect(80, 90, 146, 29));
        widget->setMinimumSize(QSize(0, 25));
        horizontalLayout_4 = new QHBoxLayout(widget);
        horizontalLayout_4->setSpacing(0);
        horizontalLayout_4->setContentsMargins(11, 11, 11, 11);
        horizontalLayout_4->setObjectName(QString::fromUtf8("horizontalLayout_4"));
        horizontalLayout_4->setContentsMargins(0, 0, 0, 0);
        horizontalLayout_3 = new QHBoxLayout();
        horizontalLayout_3->setSpacing(6);
        horizontalLayout_3->setObjectName(QString::fromUtf8("horizontalLayout_3"));
        label_2 = new QLabel(widget);
        label_2->setObjectName(QString::fromUtf8("label_2"));

        horizontalLayout_3->addWidget(label_2);

        edtx = new QLineEdit(widget);
        edtx->setObjectName(QString::fromUtf8("edtx"));
        edtx->setMinimumSize(QSize(0, 25));
        edtx->setMaximumSize(QSize(50, 16777215));

        horizontalLayout_3->addWidget(edtx);


        horizontalLayout_4->addLayout(horizontalLayout_3);

        horizontalLayout_2 = new QHBoxLayout();
        horizontalLayout_2->setSpacing(6);
        horizontalLayout_2->setObjectName(QString::fromUtf8("horizontalLayout_2"));
        label_3 = new QLabel(widget);
        label_3->setObjectName(QString::fromUtf8("label_3"));

        horizontalLayout_2->addWidget(label_3);

        edty = new QLineEdit(widget);
        edty->setObjectName(QString::fromUtf8("edty"));
        edty->setMinimumSize(QSize(0, 25));
        edty->setMaximumSize(QSize(50, 16777215));

        horizontalLayout_2->addWidget(edty);


        horizontalLayout_4->addLayout(horizontalLayout_2);

        btnSave = new QPushButton(wgtRTop);
        btnSave->setObjectName(QString::fromUtf8("btnSave"));
        btnSave->setGeometry(QRect(0, 280, 56, 30));
        btnSave->setMinimumSize(QSize(0, 25));
        btnKML = new QPushButton(wgtRTop);
        btnKML->setObjectName(QString::fromUtf8("btnKML"));
        btnKML->setGeometry(QRect(70, 280, 56, 30));
        btnKML->setMinimumSize(QSize(0, 25));
        widget_2 = new QWidget(wgtRTop);
        widget_2->setObjectName(QString::fromUtf8("widget_2"));
        widget_2->setGeometry(QRect(10, 130, 231, 121));
        verticalLayout_2 = new QVBoxLayout(widget_2);
        verticalLayout_2->setSpacing(6);
        verticalLayout_2->setContentsMargins(11, 11, 11, 11);
        verticalLayout_2->setObjectName(QString::fromUtf8("verticalLayout_2"));
        horizontalLayout_6 = new QHBoxLayout();
        horizontalLayout_6->setSpacing(6);
        horizontalLayout_6->setObjectName(QString::fromUtf8("horizontalLayout_6"));
        label_5 = new QLabel(widget_2);
        label_5->setObjectName(QString::fromUtf8("label_5"));
        label_5->setMinimumSize(QSize(35, 0));

        horizontalLayout_6->addWidget(label_5);

        edtAtd = new QLineEdit(widget_2);
        edtAtd->setObjectName(QString::fromUtf8("edtAtd"));
        edtAtd->setMinimumSize(QSize(150, 25));
        edtAtd->setMaximumSize(QSize(150, 16777215));

        horizontalLayout_6->addWidget(edtAtd);


        verticalLayout_2->addLayout(horizontalLayout_6);

        horizontalLayout_7 = new QHBoxLayout();
        horizontalLayout_7->setSpacing(6);
        horizontalLayout_7->setObjectName(QString::fromUtf8("horizontalLayout_7"));
        label_6 = new QLabel(widget_2);
        label_6->setObjectName(QString::fromUtf8("label_6"));
        label_6->setMinimumSize(QSize(35, 0));

        horizontalLayout_7->addWidget(label_6);

        edtStd = new QLineEdit(widget_2);
        edtStd->setObjectName(QString::fromUtf8("edtStd"));
        edtStd->setMinimumSize(QSize(150, 27));
        edtStd->setMaximumSize(QSize(150, 16777215));

        horizontalLayout_7->addWidget(edtStd);


        verticalLayout_2->addLayout(horizontalLayout_7);

        horizontalLayout_5 = new QHBoxLayout();
        horizontalLayout_5->setSpacing(6);
        horizontalLayout_5->setObjectName(QString::fromUtf8("horizontalLayout_5"));
        label_4 = new QLabel(widget_2);
        label_4->setObjectName(QString::fromUtf8("label_4"));
        label_4->setMinimumSize(QSize(35, 0));

        horizontalLayout_5->addWidget(label_4);

        edtLtd = new QLineEdit(widget_2);
        edtLtd->setObjectName(QString::fromUtf8("edtLtd"));
        edtLtd->setMinimumSize(QSize(150, 25));
        edtLtd->setMaximumSize(QSize(150, 16777215));

        horizontalLayout_5->addWidget(edtLtd);


        verticalLayout_2->addLayout(horizontalLayout_5);


        verticalLayout->addWidget(wgtRTop);


        horizontalLayout->addWidget(wgtRight);

        wgt = new QWidget(GoogleEarthDemoClass);
        wgt->setObjectName(QString::fromUtf8("wgt"));
        sizePolicy.setHeightForWidth(wgt->sizePolicy().hasHeightForWidth());
        wgt->setSizePolicy(sizePolicy);

        horizontalLayout->addWidget(wgt);


        retranslateUi(GoogleEarthDemoClass);

        QMetaObject::connectSlotsByName(GoogleEarthDemoClass);
    } // setupUi

    void retranslateUi(QWidget *GoogleEarthDemoClass)
    {
        GoogleEarthDemoClass->setWindowTitle(QCoreApplication::translate("GoogleEarthDemoClass", "GoogleEarthDemo", nullptr));
        btnFir->setText(QCoreApplication::translate("GoogleEarthDemoClass", "\346\273\250\346\261\237", nullptr));
        btnSec->setText(QCoreApplication::translate("GoogleEarthDemoClass", "\345\214\227\344\272\254", nullptr));
        label->setText(QCoreApplication::translate("GoogleEarthDemoClass", "\346\224\266\350\227\217\347\202\271\346\265\213\350\257\225\357\274\232", nullptr));
        btnGet->setText(QCoreApplication::translate("GoogleEarthDemoClass", "\350\216\267\345\217\226\345\235\220\346\240\207\344\277\241\346\201\257", nullptr));
        btnChange->setText(QCoreApplication::translate("GoogleEarthDemoClass", "\350\275\254\346\215\242", nullptr));
        label_2->setText(QCoreApplication::translate("GoogleEarthDemoClass", "X:", nullptr));
        label_3->setText(QCoreApplication::translate("GoogleEarthDemoClass", "Y:", nullptr));
        btnSave->setText(QCoreApplication::translate("GoogleEarthDemoClass", "\344\277\235\345\255\230", nullptr));
        btnKML->setText(QCoreApplication::translate("GoogleEarthDemoClass", "KML", nullptr));
        label_5->setText(QCoreApplication::translate("GoogleEarthDemoClass", "\351\253\230\345\272\246\357\274\232", nullptr));
        label_6->setText(QCoreApplication::translate("GoogleEarthDemoClass", "\347\272\254\345\272\246\357\274\232", nullptr));
        label_4->setText(QCoreApplication::translate("GoogleEarthDemoClass", "\347\273\217\345\272\246\357\274\232", nullptr));
    } // retranslateUi

};

namespace Ui {
    class GoogleEarthDemoClass: public Ui_GoogleEarthDemoClass {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_GOOGLEEARTHDEMO_H
